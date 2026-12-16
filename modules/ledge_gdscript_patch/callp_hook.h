/**************************************************************************/
/*  callp_hook.h                                                          */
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

#include "modules/gdscript/gdscript.h"
#include "modules/ledge_gdscript_patch/static_receiver.h"

// Injected into GDScript::callp() by ledge_gdscript_patch.
namespace ledge_gdscript_patch {

// GDScriptNativeClass::callp() has no instance to pass, so the script the
// static call was made on is made available for the duration of the call.
// Native static methods read it with static_call_receiver().
inline Variant call_native_static(GDScript *p_script, const Ref<GDScriptNativeClass> &p_native,
		const StringName &p_method, const Variant **p_args, int p_argcount, Callable::CallError &r_error) {
	Script *previous = static_call_receiver();
	static_call_receiver() = p_script;
	Variant result = p_native->callp(p_method, p_args, p_argcount, r_error);
	static_call_receiver() = previous;
	return result;
}

} // namespace ledge_gdscript_patch
