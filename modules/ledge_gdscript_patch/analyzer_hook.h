/**************************************************************************/
/*  analyzer_hook.h                                                       */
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

#include "modules/gdscript/gdscript_parser.h"
#include "modules/ledge_gdscript_patch/typed_static_methods.h"

// Injected into GDScriptAnalyzer::reduce_call() by ledge_gdscript_patch.
namespace ledge_gdscript_patch {

// Resolves the instance type of the class a static call was made on, for a
// registered method. Returns false when the call is not one we have to retype.
inline bool _typed_element_type(const GDScriptParser::CallNode *p_call,
		const GDScriptParser::DataType &p_base_type, GDScriptParser::DataType &r_element_type) {
	// Only classes, not instances: `SomeClass.some_static_func()`, never on an instance.
	if (!p_base_type.is_meta_type) {
		return false;
	}
	if (p_base_type.kind != GDScriptParser::DataType::SCRIPT && p_base_type.kind != GDScriptParser::DataType::CLASS) {
		return false;
	}
	// A method declared in the script already carries its own return type.
	if (p_base_type.script_type.is_valid() && p_base_type.script_type->has_method(p_call->function_name)) {
		return false;
	}

	r_element_type = p_base_type;
	r_element_type.is_meta_type = false;
	r_element_type.is_constant = false;
	r_element_type.type_source = GDScriptParser::DataType::ANNOTATED_INFERRED;
	return true;
}

// `SomeClass.some_static_func(...)` returns a `SomeClass`.
inline void type_static_method_call(const GDScriptParser::CallNode *p_call,
		const GDScriptParser::DataType &p_base_type, GDScriptParser::DataType &r_return_type) {
	if (!p_call->is_static || !is_typed_static_method(p_call->function_name)) {
		return;
	}

	GDScriptParser::DataType element_type;
	if (_typed_element_type(p_call, p_base_type, element_type)) {
		r_return_type = element_type;
	}
}

// `SomeClass.some_static_func(...)` returns an `Array[SomeClass]`.
inline void type_static_method_array_call(const GDScriptParser::CallNode *p_call,
		const GDScriptParser::DataType &p_base_type, GDScriptParser::DataType &r_return_type) {
	if (!p_call->is_static || !is_typed_static_method_array(p_call->function_name)) {
		return;
	}

	GDScriptParser::DataType element_type;
	if (!_typed_element_type(p_call, p_base_type, element_type)) {
		return;
	}

	r_return_type = GDScriptParser::DataType();
	r_return_type.kind = GDScriptParser::DataType::BUILTIN;
	r_return_type.builtin_type = Variant::ARRAY;
	r_return_type.type_source = GDScriptParser::DataType::ANNOTATED_INFERRED;
	r_return_type.set_container_element_type(0, element_type);
}

// Called by the injected line in reduce_call().
inline void type_static_call(const GDScriptParser::CallNode *p_call,
		const GDScriptParser::DataType &p_base_type, GDScriptParser::DataType &r_return_type) {
	type_static_method_call(p_call, p_base_type, r_return_type);
	type_static_method_array_call(p_call, p_base_type, r_return_type);
}

} // namespace ledge_gdscript_patch
