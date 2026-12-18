/**************************************************************************/
/*  register_types.cpp                                                    */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             REDOT ENGINE                               */
/*                        https://redotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2024-present Redot Engine contributors                   */
/*                                          (see REDOT_AUTHORS.md)        */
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

#include "register_types.h"

#include "discord_rpc.h"

#include "core/config/engine.h"
#include "core/config/project_settings.h"
#include "core/object/class_db.h"

static DiscordRPC *discord_rpc_singleton = nullptr;

void initialize_discord_rpc_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

	GLOBAL_DEF_BASIC("discord_rpc/application_id", "");
	GLOBAL_DEF_BASIC("discord_rpc/auto_initialize", false);
	GLOBAL_DEF("discord_rpc/default_large_image", "game_icon");

	GDREGISTER_CLASS(DiscordRPC);

	discord_rpc_singleton = memnew(DiscordRPC);
	Engine::get_singleton()->add_singleton(
			Engine::Singleton("DiscordRPC", DiscordRPC::get_singleton()));

	if (!Engine::get_singleton()->is_editor_hint() && GLOBAL_GET("discord_rpc/auto_initialize")) {
		String app_id = GLOBAL_GET("discord_rpc/application_id");
		if (!app_id.is_empty()) {
			discord_rpc_singleton->initialize(app_id);
		}
	}
}

void uninitialize_discord_rpc_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

	if (discord_rpc_singleton) {
		discord_rpc_singleton->shutdown();
		Engine::get_singleton()->remove_singleton("DiscordRPC");
		memdelete(discord_rpc_singleton);
		discord_rpc_singleton = nullptr;
	}
}
