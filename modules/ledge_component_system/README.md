# Ledge component system

A Godot module for Ledge's component system: a component is a node holding one
slice of behavior for its parent node, the entity, and registers itself in that
parent so it can be looked up by class.

`ledge_gdscript_patch` is an **optional** dependency: with it you get the typed
`HealthComponent.get_from(...)` forms; without it there are no `get_from`/
`get_all_from` methods at all, and `find`/`find_all` remain.

## Usage

```gdscript
# health_component.gd
class_name HealthComponent
extends Component

@export var health := 100
```

```gdscript
# anywhere
var health := HealthComponent.get_from(entity)       # first, typed
var every := HealthComponent.get_all_from(entity)    # all of them

health.health -= 10
```

Because the type is per class, a component class can be added to any `Node`
without that node having a base class.

Without `ledge_gdscript_patch`, pass the class explicitly:

```gdscript
var health := Component.find(entity, HealthComponent) as HealthComponent
var every := Component.find_all(entity, HealthComponent)
```

Both also accept the class name as a `StringName` (`&"HealthComponent"`), which
is useful for classes without a `class_name`.

## Multiple components of the same class

A node can hold any number of components of a class. They are returned in
registration order — the order their `_enter_tree()` ran:

- `get_from(node)` / `find(node, class)` → the first one, or `null`.
- `get_all_from(node)` / `find_all(node, class)` → every one, or an empty `Array`.

Removing one (freed, reparented, disabled by leaving the tree) leaves the
others intact; the first one then becomes the next registered component.

## How it works

A component registers in its parent's metadata on `NOTIFICATION_ENTER_TREE` and
removes itself on `NOTIFICATION_EXIT_TREE`/`NOTIFICATION_PREDELETE`, so a freed
or reparented component never leaves a stale entry.

The metadata key is `_ledge_component_<name>`, where `<name>` is the component's
`class_name` (its script path when it has none), and the value is an `Array` of
that class's components on the node. The key starts with `_`, so it stays out of
the editor's metadata inspector, and it is stable across GDScript hot reloads,
unlike a `Script *`.

`get_from(node)` / `get_all_from(node)` ask `ledge_gdscript_patch` which class
the static call was made on: the patched `GDScript::callp()` exposes the
receiving script for the duration of the call, and the key is derived from it
exactly as at registration time. `ledge_component_system` registers `get_from`
as a typed static method with the patch at CORE initialization, which is what
makes `HealthComponent.get_from` return a `HealthComponent`.
