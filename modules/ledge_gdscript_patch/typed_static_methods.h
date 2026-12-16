/**************************************************************************/
/*  typed_static_methods.h                                                */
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

#include "core/string/string_name.h"
#include "core/templates/hash_set.h"

namespace ledge_gdscript_patch {

// Names of static methods that return an instance of the class they are called
// on, so `SomeClass.some_static_func(node)` can be typed as `SomeClass` instead
// of whatever the native declaration returns.
//
// Empty until a module registers one, which it does during module
// initialization, e.g. from its `initialize_*_module()`:
//
//     ledge_gdscript_patch::register_typed_static_method("some_static_func");
//
// The registry is read by the patched GDScript analyzer, so register before
// scripts are loaded (CORE or SCENE initialization level).
inline HashSet<StringName> &typed_static_methods() {
	static HashSet<StringName> names;
	return names;
}

inline void register_typed_static_method(const StringName &p_name) {
	typed_static_methods().insert(p_name);
}

inline bool is_typed_static_method(const StringName &p_name) {
	return typed_static_methods().has(p_name);
}

// Names of static methods that return an array of instances of the class they
// are called on, typed as `Array[SomeClass]`:
//
//     ledge_gdscript_patch::register_typed_static_method_array("some_static_func");
inline HashSet<StringName> &typed_static_method_arrays() {
	static HashSet<StringName> names;
	return names;
}

inline void register_typed_static_method_array(const StringName &p_name) {
	typed_static_method_arrays().insert(p_name);
}

inline bool is_typed_static_method_array(const StringName &p_name) {
	return typed_static_method_arrays().has(p_name);
}

} // namespace ledge_gdscript_patch
