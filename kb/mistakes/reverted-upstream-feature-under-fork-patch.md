---
type: Mistake
title: A conflicted fork feature was kept while the upstream refactor it sat on was reverted
description: Merging `dev` hit a conflict in `scene/resources/resource_format_text.cpp`; `dev` had reverted upstream's text-scene metadata refactor, so the fork's exposed-node code had to be re-applied onto the reverted shape, not kept verbatim.
tags: [mistake, merge, conflicts, text-scenes, exposed-nodes]
status: stable
generated: { by: opencode/deepseek-v4.1-flash, at: 2026-12-06T00:00:00Z }
sources:
  - id: sync-log
    resource: ../../CUSTOM_BUILD.md
    title: CUSTOM_BUILD.md, conflict rules
  - id: reverties
    resource: https://github.com/godotengine/godot/pull/126014
    title: godotengine/godot#126014, the upstream revert family
---

# What happened

Merging `diginaat/dev` into the working branch conflicted in
`scene/resources/resource_format_text.cpp`. The fork side (HEAD) had a
custom `[exposed ...]` tag in two places:

- parsing, added to `ResourceLoaderText::_parse_node_tag`, next to the
  `editable` tag, using `p_current_scene` and `p_parser`;
- saving, appended after `editable_instances` inside
  `ResourceFormatSaverTextInstance::save()`.

`dev` had no `exposed` support at all, because that branch had reverted
upstream's "Add support for metadata in text scenes" family
(`50c856279c`, `de1183eb09`, `d20f09a7b4`, `e6de95ff77`, `9212719be6`).
That revert also removed the refactor the fork's code was written
against[^reverties]: `_parse_node_tag(const Ref<PackedScene> &p_current_scene, ...)`
became `_parse_node_tag(VariantParser::ResourceParser &parser)` with a
local `packed_scene`, and the `_parse_nodes()` helper was folded back into
`save()`.

Resolving by taking HEAD for the conflicted hunks would have reintroduced
`p_current_scene`, `p_parser` and `_parse_nodes`, none of which exist on
`dev`'s side, and the build would fail. Resolving by taking `dev` would
have silently dropped the fork feature.

# Rule

- When a fork feature conflicts with a branch that **reverted** the
  upstream feature it was based on, check the base: `git log
  --oneline -S"<symbol>"` on both sides and `git show <revert-commit>`.
  A revert is not "dev has no changes here"; it changed the code shape.
- Re-apply the fork hunks onto the reverted shape, renaming the symbols
  to whatever the reverted code uses (here `packed_scene`, `parser`), and
  drop helpers the revert removed. Keep both sides' intent, not their
  text.
- Verify the resolution with the feature's own round trip, not just a
  build: load a scene with `[exposed path=...]`, check the instantiated
  root gets `_contains_exposed_nodes`, then save it again and grep the
  file for the tag (see the "Conflict rules" in
  [CUSTOM_BUILD.md](../../CUSTOM_BUILD.md)).[^sync-log]

[^reverties]: godotengine/godot#126014, the revert family that removed the
    text-scene metadata refactor.
[^sync-log]: [CUSTOM_BUILD.md](../../CUSTOM_BUILD.md), "Conflict rules".
