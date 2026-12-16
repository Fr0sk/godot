"""Build hook: compiles patched copies of two GDScript sources.

Installed from this module's config.py, which the SConstruct runs before any
module SCsub. `add_source_files` is wrapped on the environment class, so when
gdscript globs its sources the two patched files are generated (from the
upstream text, see patcher.py) and substituted in. The upstream files are only
read; the generated copies live under bin/obj.
"""

import os
from typing import Any

import patcher

GENERATED_DIR = "bin/obj/modules/ledge_gdscript_patch"

_installed = False
_generated: dict[str, Any] = {}


def install(env):
    global _installed
    if _installed:
        return
    _installed = True

    original = env.__class__.add_source_files

    def add_source_files(self, sources, files, allow_gen=False):
        if isinstance(files, str) and "*" in files and _is_gdscript_dir(self):
            expanded = list(self.Glob(files))
            swapped = [_swap(self, node) for node in expanded]
            if any(a is not b for a, b in zip(expanded, swapped)):
                # The generated files live outside their module, so their quoted
                # includes need the source directories on the include path.
                self.Prepend(CPPPATH=["#modules/gdscript", "#modules/ledge_gdscript_patch"])
                return original(self, sources, swapped, allow_gen)
        return original(self, sources, files, allow_gen)

    env.__class__.add_source_files = add_source_files


def _is_gdscript_dir(env):
    root = os.path.normcase(os.path.abspath(str(env.Dir("#"))))
    current = os.path.normcase(os.path.abspath(str(env.Dir("."))))
    return current == os.path.join(root, "modules", "gdscript")


def _relative(env, node):
    root = os.path.abspath(str(env.Dir("#")))
    path = os.path.abspath(str(node))
    return os.path.relpath(path, root).replace("\\", "/")


def _swap(env, node):
    key = _relative(env, node)
    if key not in patcher.PATCHES:
        return node
    return _generated_target(env, key)


def _generated_target(env, key):
    if key in _generated:
        return _generated[key]

    name, patch = patcher.PATCHES[key]
    generated = env.File(f"#{GENERATED_DIR}/{name}")
    upstream = env.File(f"#{key}")
    output_root = os.path.abspath(os.path.join(env.Dir("#").abspath, "bin", "obj"))

    def build(target, source, env):
        destination = os.path.abspath(str(target[0]))
        if not destination.startswith(output_root + os.sep):
            raise RuntimeError(f"ledge_gdscript_patch: refusing to write outside bin/obj: {destination}")

        source_path = str(source[0])
        with open(source_path, encoding="utf-8") as file:
            text = file.read()

        os.makedirs(os.path.dirname(destination), exist_ok=True)
        with open(destination, "w", encoding="utf-8", newline="\n") as file:
            file.write(patch(text, key))

    env.CommandNoCache(generated, upstream, env.Run(build, "Patching $TARGET"))
    for dependency in ("patcher.py", "scsub_hooks.py"):
        env.Depends(generated, env.File(f"#modules/ledge_gdscript_patch/{dependency}"))

    _generated[key] = generated
    return generated
