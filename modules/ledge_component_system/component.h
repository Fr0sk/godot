/**************************************************************************/
/*  component.h                                                           */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

#include "scene/main/node.h"

#include "modules/modules_enabled.gen.h" // For the optional ledge_gdscript_patch module.

class Script;

// Base class of the Ledge component system.
//
// A component is a node that holds one slice of behavior for its parent, the
// entity. While it is in the tree it registers itself in its parent's metadata
// under a key derived from its class, so a lookup is a single metadata hash
// lookup instead of a child scan.
//
// A parent can hold any number of components of the same class. Lookups return
// them in registration order (the order their _enter_tree() ran):
//
//   var health := HealthComponent.get_from(entity)      # first, typed
//   var all := HealthComponent.get_all_from(entity)     # every one
//   var other := Component.find(entity, HealthComponent)
//   var others := Component.find_all(entity, HealthComponent)
class Component : public Node {
	GDCLASS(Component, Node);

	StringName registered_key;
	Node *registered_parent = nullptr;

	static StringName _script_key(const Script *p_script);
	static StringName _key_for_class(const Variant &p_component_class);
	StringName _own_key() const;

	static Variant _find_first(Node *p_node, const StringName &p_key);
	static Array _find_all(Node *p_node, const StringName &p_key, Script *p_class_script);

	void _register_to_parent();
	void _unregister_from_parent();

protected:
	static void _bind_methods();

	void _notification(int p_what);

public:
	static const char *META_PREFIX;

#ifdef MODULE_LEDGE_GDSCRIPT_PATCH_ENABLED
	// First component of the calling class attached to p_node, or null. Call it
	// on a component class: `HealthComponent.get_from(node)`; the result is
	// typed as that class by ledge_gdscript_patch.
	static Variant get_from(Node *p_node);

	// Every component of the calling class attached to p_node, in registration
	// order.
	static Array get_all_from(Node *p_node);
#endif

	// First component of the given class attached to p_node, or null.
	// p_component_class is the component's class: a Script (as a GDScript class
	// name is used in an expression) or a StringName of its class name.
	static Variant find(Node *p_node, const Variant &p_component_class);

	// Every component of the given class attached to p_node, in registration
	// order.
	static Array find_all(Node *p_node, const Variant &p_component_class);

	// Parent node this component is registered on, if any.
	Node *get_component_owner() const;

	// Class name this component registers under, without the metadata prefix.
	StringName get_component_type() const;

	bool is_registered() const;
};
