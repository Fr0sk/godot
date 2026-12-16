/**************************************************************************/
/*  completion_hook.h                                                     */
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

// Injected into GDScriptEditorLanguage's _guess_expression_type().
namespace ledge_gdscript_patch {

// Code completion re-derives a call's type from the method declaration, which
// for a typed static method is only `Variant`. Use the type the analyzer
// computed instead, so `SomeClass.some_static_func(node).` completes on
// SomeClass.
inline bool completion_type_for_call(const GDScriptParser::CallNode *p_call, GDScriptParser::DataType &r_type) {
	if (!p_call->is_static) {
		return false;
	}
	if (!is_typed_static_method(p_call->function_name) && !is_typed_static_method_array(p_call->function_name)) {
		return false;
	}
	if (!p_call->type_constraint.is_set() || p_call->type_constraint.is_variant()) {
		return false;
	}

	r_type = p_call->type_constraint;
	return true;
}

} // namespace ledge_gdscript_patch
