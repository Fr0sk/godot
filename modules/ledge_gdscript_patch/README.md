# Ledge GDScript patch

A build-time module that adds two small, reusable hooks to GDScript without
editing any upstream Godot file:

- **Typed static methods.** A module registers static method names that return
  an instance of the class they are called on; a call to one of them is then
  typed as that class. Registering `some_static_func`, for instance, makes
  `SomeClass.some_static_func(node)` yield a `SomeClass` and not an untyped
  `Variant`. Only calls on the class (not on an instance) are affected, and the
  method has to be declared outside the script (a script-defined one keeps its
  own return type).
- **Receiving class of a static call.** Native static methods can ask which
  script class the call was made on, through
  `ledge_gdscript_patch::static_call_receiver()`. `SomeClass.some_static_func()`
  therefore reaches native code that can tell `SomeClass` from `OtherClass`,
  which GDScript does not pass otherwise.

Everything here is generic: the patch module knows no names of its own. A
module opts in during initialization:

```cpp
// initialize_<module>_module(), MODULE_INITIALIZATION_LEVEL_CORE
ledge_gdscript_patch::register_typed_static_method(StringName("some_static_func"));

// Or, for one returning an array of them:
ledge_gdscript_patch::register_typed_static_method_array(StringName("some_array_func"));
```

The set is empty by default, so with no module registering anything the analyzer
behaves like stock GDScript.

## How the build works

`config.py` runs before any module `SCsub` and wraps
`env.__class__.add_source_files`. When gdscript globs its sources, two files are
replaced by generated copies:

```
bin/obj/modules/ledge_gdscript_patch/gdscript_analyzer.patched.cpp
bin/obj/modules/ledge_gdscript_patch/gdscript.patched.cpp
```

The generated copies are compiled with gdscript's own environment (the module
adds `#modules/gdscript` and `#modules/ledge_gdscript_patch` to its include
path); the originals get no object file. Upstream files are only read, and the
patched copies are build artifacts (the whole `bin/` tree is gitignored).

## What is injected

Two one-line changes, plus an include and a `#line` per file:

```cpp
ledge_gdscript_patch::type_static_method_call(p_call, base_type, return_type); call_type = return_type;
return ledge_gdscript_patch::call_native_static(this, native, p_method, p_args, p_argcount, r_error);
```

The helpers are header-only (`analyzer_hook.h`, `callp_hook.h`,
`static_receiver.h`), so the module builds no library of its own and there is no
link order to worry about.

Each injection is followed by a `#line` directive restoring the upstream file
and line numbering, so compiler diagnostics, debugger breakpoints, stepping and
error messages point at `modules/gdscript/...` as if nothing was patched.

## When upstream changes

Anchors are patterns scoped to a function, never line numbers, and they are
asserted:

- the function definition must match exactly once;
- the anchor must match exactly once, *inside* that function (no other member
  definition may appear between the two);
- a duplicated or renamed anchor, or a renamed function, fails the build with a
  message naming the file and the expected pattern.

Nothing is silently skipped. When that happens, open
`modules/ledge_gdscript_patch/patcher.py`, update the anchor, rebuild.

## Turning it off

`module_ledge_gdscript_patch_enabled=no` compiles the stock GDScript sources and
neither hook is available. Modules that can live without them should offer a
fallback, e.g. an explicit class argument instead of the caller being inferred.
