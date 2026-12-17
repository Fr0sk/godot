# Ledge branding

Names the built engine and its binaries `ledge` / `Ledge` instead of
`godot` / `Godot Engine`, without editing any upstream Godot file.

Everything happens in `SCsub`, which the build processes after `core/` (where
the version header is queued) and before `platform/<os>/SCsub` (where the
binary target is created):

- `add_program`, `add_library` and `add_shared_library` are wrapped on the SCons
  environment class so the platform SCsubs' `#bin/godot` target becomes
  `#bin/ledge`. This covers Windows, Linux and macOS, including the Windows
  GUI/console pair.
- Each program also gets a compatibility hardlink under the stock name
  (`bin/godot.<os>.<target>.<arch>`) when the `CI` environment variable is set,
  because upstream scripts and CI workflows invoke that path. Local builds only
  produce the `ledge` name; the action gets the `godot` alias it expects.
- The version dict that `core_builders.version_info_builder` turns into
  `core/version_generated.gen.h` is edited in place, so the version banner,
  window title, `Engine.get_version_info()` and crash reports say `Ledge`.
- `CommandNoCache` is wrapped so `main/SCsub`'s splash and app icon builders read
  PNGs from `assets/` instead of `main/*.png`. A present `splash_editor.png`
  also flips `no_editor_splash` on, since upstream ships no editor splash.
- The Windows resource object is rebuilt from a copy of
  `platform/windows/godot_res*.rc` whose icon paths point into `assets/`, and is
  substituted for the stock one in the program's sources.

Nothing is registered at run time; `register_types.cpp` is empty on purpose.
Each asset is optional: see [assets/README.md](assets/README.md) for the file
names and what each one changes.

Keeping the rename here rather than in `platform/*/SCsub` and `version.py`
means pulling from upstream never conflicts with it, at the cost of the build
system doing slightly unusual work.
