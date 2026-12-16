"""Text patcher for the GDScript sources compiled with hooks.

The injections are deliberately tiny and anchored by function: each anchor must
appear exactly once inside the target function, so an upstream edit either
patches cleanly or fails the build with a message naming the file and anchor.
Nothing here is line-number based; anchors move with the code.
"""

import re


class PatchError(RuntimeError):
    pass


# File scope member definitions, used to prove an anchor still belongs to the
# function we found it after (and did not drift into a later one).
_ANALYZER_DEFINITION = re.compile(r"(?m)^[A-Za-z_][^\n;{}]*\bGDScriptAnalyzer::[A-Za-z_]\w*\s*\(")
_GDSCRIPT_DEFINITION = re.compile(r"(?m)^[A-Za-z_][^\n;{}]*\bGDScript::[A-Za-z_]\w*\s*\(")


def _line_number(text, index):
    return text.count("\n", 0, index) + 1


def _find_unique(text, pattern, what):
    matches = list(re.finditer(pattern, text))
    if len(matches) != 1:
        raise PatchError(
            f"expected exactly one match for {pattern!r} {what}, found {len(matches)}. "
            "Upstream GDScript changed; update modules/ledge_gdscript_patch/patcher.py."
        )
    return matches[0]


def _find_in_function(text, signature, anchor, definition, what):
    """Returns (function_start, anchor_match) with the anchor proven to be inside."""
    function = _find_unique(text, signature, f"({what} definition)")
    anchor_match = _find_unique(text, anchor, f"({what} anchor)")
    if anchor_match.start() < function.start():
        raise PatchError(f"{what}: the anchor now sits before the function definition.")

    between = text[function.end() : anchor_match.start()]
    if definition.search(between):
        raise PatchError(
            f"{what}: the anchor is no longer inside the function, it is past another member. "
            "Upstream GDScript changed; update modules/ledge_gdscript_patch/patcher.py."
        )
    return function.start(), anchor_match


def _insert_before_function(text, start, include, path):
    """Adds the include plus a #line restoring the original numbering."""
    return text[:start] + f'#include "{include}"\n#line {_line_number(text, start)} "{path}"\n' + text[start:]


def patch_analyzer(text, path):
    """Types a registered static method call on a script class as that class."""
    start, anchor = _find_in_function(
        text,
        r"void\s+GDScriptAnalyzer::reduce_call\s*\(",
        r"call_type\s*=\s*return_type\s*;",
        _ANALYZER_DEFINITION,
        "GDScriptAnalyzer::reduce_call",
    )

    patched = (
        text[: anchor.start()]
        + ("ledge_gdscript_patch::type_static_call(p_call, base_type, return_type); " + anchor.group(0))
        + text[anchor.end() :]
    )
    patched = _insert_before_function(patched, start, "modules/ledge_gdscript_patch/analyzer_hook.h", path)
    return patched


def patch_gdscript(text, path):
    """Makes the receiving script visible to native static methods in GDScript::callp."""
    start, anchor = _find_in_function(
        text,
        r"Variant\s+GDScript::callp\s*\(",
        r"return\s+native->callp\s*\(\s*p_method\s*,\s*p_args\s*,\s*p_argcount\s*,\s*r_error\s*\)\s*;",
        _GDSCRIPT_DEFINITION,
        "GDScript::callp",
    )

    patched = (
        text[: anchor.start()]
        + ("return ledge_gdscript_patch::call_native_static(this, native, p_method, p_args, p_argcount, r_error);")
        + text[anchor.end() :]
    )
    patched = _insert_before_function(patched, start, "modules/ledge_gdscript_patch/callp_hook.h", path)
    return patched


def patch_editor(text, path):
    """Uses the analyzed call type for chained completion in _guess_expression_type()."""
    function = _find_unique(text, r"static\s+bool\s+_guess_expression_type\s*\(", "(_guess_expression_type definition)")
    anchor = _find_unique(
        text,
        r"const\s+GDScriptParser::CallNode\s*\*call\s*=\s*static_cast<const\s+GDScriptParser::CallNode\s*\*>\(p_expression\);",
        "(_guess_expression_type call anchor)",
    )
    if anchor.start() < function.start():
        raise PatchError("_guess_expression_type: the anchor now sits before the function definition.")

    line_start = text.rfind("\n", 0, anchor.start()) + 1
    indent = text[line_start : anchor.start()]
    injected = (
        anchor.group(0)
        + "\n"
        + indent
        + "if (ledge_gdscript_patch::completion_type_for_call(call, r_type.type)) { found = true; break; }"
    )

    patched = text[: anchor.start()] + injected + text[anchor.end() :]
    patched = _insert_before_function(patched, function.start(), "modules/ledge_gdscript_patch/completion_hook.h", path)
    return patched


PATCHES = {
    "modules/gdscript/gdscript_analyzer.cpp": ("gdscript_analyzer.patched.cpp", patch_analyzer),
    "modules/gdscript/gdscript.cpp": ("gdscript.patched.cpp", patch_gdscript),
    "modules/gdscript/gdscript_editor.cpp": ("gdscript_editor.patched.cpp", patch_editor),
}
