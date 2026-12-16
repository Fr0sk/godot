/**************************************************************************/
/*  component.cpp                                                         */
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

#include "component.h"

#include "core/object/class_db.h"
#include "core/object/script_language.h"

#include "modules/modules_enabled.gen.h" // For the optional ledge_gdscript_patch module.

#ifdef MODULE_LEDGE_GDSCRIPT_PATCH_ENABLED
#include "modules/ledge_gdscript_patch/static_receiver.h"
#endif

const char *Component::META_PREFIX = "_ledge_component_";

// Metadata names have to be identifiers (and a leading "_" keeps them out of the
// inspector), so class names and script paths are folded into one.
static String _sanitize_key_name(const String &p_name) {
	String result;
	for (int i = 0; i < p_name.length(); i++) {
		const char32_t c = p_name[i];
		const bool valid = c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
		result += valid ? String::chr(c) : String("_");
	}
	if (result.is_empty() || (result[0] >= '0' && result[0] <= '9')) {
		result = "_" + result;
	}
	return result;
}

static StringName _meta_key(const String &p_name) {
	return StringName(String(Component::META_PREFIX) + _sanitize_key_name(p_name));
}

StringName Component::_script_key(const Script *p_script) {
	if (!p_script) {
		return StringName();
	}

	const StringName global_name = p_script->get_global_name();
	if (!global_name.is_empty()) {
		return _meta_key(String(global_name));
	}

	const String path = p_script->get_path();
	if (!path.is_empty()) {
		return _meta_key(path);
	}

	return StringName();
}

StringName Component::_key_for_class(const Variant &p_component_class) {
	if (const Script *script = Object::cast_to<Script>(p_component_class.get_validated_object())) {
		return _script_key(script);
	}

	const StringName class_name = p_component_class;
	if (!class_name.is_empty()) {
		return _meta_key(String(class_name));
	}

	return StringName();
}

StringName Component::_own_key() const {
	Ref<Script> script = get_script();
	if (script.is_valid()) {
		return _script_key(script.ptr());
	}
	return _meta_key(String(get_class()));
}

Variant Component::_find_first(Node *p_node, const StringName &p_key) {
	if (p_key == StringName() || !p_node->has_meta(p_key)) {
		return Variant();
	}

	const Array components = p_node->get_meta(p_key);
	for (int i = 0; i < components.size(); i++) {
		if (Component *component = Object::cast_to<Component>(components[i].get_validated_object())) {
			return component;
		}
	}
	return Variant();
}

// An array of the given component class, so callers get typed elements at run
// time as well as in the analyzer. Untyped when the class is only a name.
static Array _typed_array(Script *p_script) {
	Array result;
	if (p_script) {
		const StringName base = p_script->get_instance_base_type();
		if (!base.is_empty()) {
			result.set_typed(Variant::OBJECT, base, Ref<Script>(p_script));
		}
	}
	return result;
}

Array Component::_find_all(Node *p_node, const StringName &p_key, Script *p_class_script) {
	Array result = _typed_array(p_class_script);
	if (p_key == StringName() || !p_node->has_meta(p_key)) {
		return result;
	}

	const Array components = p_node->get_meta(p_key);
	for (int i = 0; i < components.size(); i++) {
		if (Component *component = Object::cast_to<Component>(components[i].get_validated_object())) {
			result.push_back(component);
		}
	}
	return result;
}

void Component::_register_to_parent() {
	Node *parent = get_parent();
	if (!parent) {
		return;
	}

	const StringName key = _own_key();
	if (key == StringName()) {
		return;
	}

	Array components;
	if (parent->has_meta(key)) {
		const Variant existing = parent->get_meta(key);
		if (existing.get_type() == Variant::ARRAY) {
			components = existing;
		}
	}

	if (components.find(this) == -1) {
		components.push_back(this);
	}
	parent->set_meta(key, components);

	registered_key = key;
	registered_parent = parent;
}

void Component::_unregister_from_parent() {
	if (!registered_parent) {
		return;
	}

	if (registered_parent->has_meta(registered_key)) {
		const Variant existing = registered_parent->get_meta(registered_key);
		if (existing.get_type() == Variant::ARRAY) {
			Array components = existing;
			const int index = components.find(this);
			if (index != -1) {
				components.remove_at(index);
			}
			if (components.is_empty()) {
				registered_parent->remove_meta(registered_key);
			} else {
				registered_parent->set_meta(registered_key, components);
			}
		} else if (existing.get_validated_object() == this) {
			// A single component registered before this format.
			registered_parent->remove_meta(registered_key);
		}
	}

	registered_parent = nullptr;
	registered_key = StringName();
}

void Component::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE:
			_register_to_parent();
			break;
		case NOTIFICATION_EXIT_TREE:
		case NOTIFICATION_PREDELETE:
			_unregister_from_parent();
			break;
		default:
			break;
	}

	Node::_notification(p_what);
}

void Component::_bind_methods() {
#ifdef MODULE_LEDGE_GDSCRIPT_PATCH_ENABLED
	ClassDB::bind_static_method(get_class_static(), D_METHOD("get_from", "node"), &Component::get_from);
	ClassDB::bind_static_method(get_class_static(), D_METHOD("get_all_from", "node"), &Component::get_all_from);
#endif

	ClassDB::bind_static_method(get_class_static(), D_METHOD("find", "node", "component_class"), &Component::find);
	ClassDB::bind_static_method(get_class_static(), D_METHOD("find_all", "node", "component_class"), &Component::find_all);

	ClassDB::bind_method(D_METHOD("get_component_owner"), &Component::get_component_owner);
	ClassDB::bind_method(D_METHOD("get_component_type"), &Component::get_component_type);
	ClassDB::bind_method(D_METHOD("is_registered"), &Component::is_registered);
}

#ifdef MODULE_LEDGE_GDSCRIPT_PATCH_ENABLED
Variant Component::get_from(Node *p_node) {
	ERR_FAIL_NULL_V(p_node, Variant());

	Script *caller = ledge_gdscript_patch::static_call_receiver();
	if (!caller) {
		ERR_PRINT("Component.get_from(node) has to be called on a component class, e.g. HealthComponent.get_from(node). This needs the ledge_gdscript_patch module; use Component.find(node, class) otherwise.");
		return Variant();
	}

	return _find_first(p_node, _script_key(caller));
}

Array Component::get_all_from(Node *p_node) {
	ERR_FAIL_NULL_V(p_node, Array());

	Script *caller = ledge_gdscript_patch::static_call_receiver();
	if (!caller) {
		ERR_PRINT("Component.get_all_from(node) has to be called on a component class, e.g. HealthComponent.get_all_from(node). This needs the ledge_gdscript_patch module; use Component.find_all(node, class) otherwise.");
		return Array();
	}

	return _find_all(p_node, _script_key(caller), caller);
}
#endif

Variant Component::find(Node *p_node, const Variant &p_component_class) {
	ERR_FAIL_NULL_V(p_node, Variant());
	return _find_first(p_node, _key_for_class(p_component_class));
}

Array Component::find_all(Node *p_node, const Variant &p_component_class) {
	ERR_FAIL_NULL_V(p_node, Array());
	Script *script = Object::cast_to<Script>(p_component_class.get_validated_object());
	return _find_all(p_node, _key_for_class(p_component_class), script);
}

Node *Component::get_component_owner() const {
	return registered_parent;
}

StringName Component::get_component_type() const {
	const String prefixed = _own_key();
	if (prefixed.is_empty()) {
		return StringName();
	}
	return StringName(String(prefixed).substr(String(META_PREFIX).length()));
}

bool Component::is_registered() const {
	return registered_parent != nullptr;
}
