/**************************************************************************/
/*  eos_bridge.h                                                          */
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

#pragma once

#include "core/object/class_db.h"
#include "core/object/object.h"
#include "core/variant/array.h"
#include "core/variant/dictionary.h"
#include "core/variant/typed_array.h"

class EOSBridge : public Object {
	GDCLASS(EOSBridge, Object);

public:
	enum BackendMode {
		BACKEND_NONE = 0,
		BACKEND_MOCK = 1,
		BACKEND_EOSG_GDEXTENSION = 2,
		BACKEND_NATIVE_DLL = 3,
	};

private:
	static EOSBridge *singleton;

	bool initialized = false;
	BackendMode backend_mode = BACKEND_NONE;
	void *native_dll_handle = nullptr;

	Dictionary egs_launch_args;
	bool logged_in = false;
	String local_user_id;
	String local_display_name;

	Dictionary current_lobby;
	Array mock_lobbies;
	PackedStringArray unlocked_achievements;
	Dictionary stats;
	String current_presence;

	void _parse_egs_launch_args();
	String _generate_code(int p_len = 6) const;

protected:
	static void _bind_methods();

public:
	static EOSBridge *get_singleton() { return singleton; }

	Error initialize();
	void shutdown();
	void tick();

	bool is_initialized() const { return initialized; }
	BackendMode get_backend_mode() const { return backend_mode; }
	String get_backend_mode_name() const;

	Dictionary get_egs_launch_args() const { return egs_launch_args.duplicate(); }
	bool is_launched_from_egs() const;

	Error login_auto();
	Error login_device_id(const String &p_display_name);
	void logout();

	bool is_logged_in() const { return logged_in; }
	String get_local_user_id() const { return local_user_id; }
	String get_local_display_name() const { return local_display_name; }

	Dictionary create_lobby(int p_max_players = 8, const String &p_bucket_id = "default", const Dictionary &p_attributes = Dictionary());
	Error join_lobby(const String &p_lobby_id);
	Error join_lobby_by_code(const String &p_join_code);
	void leave_lobby();
	Array search_lobbies(const String &p_bucket_id = "default", int p_max_results = 20);
	Dictionary get_current_lobby() const { return current_lobby.duplicate(); }
	Error set_lobby_attribute(const String &p_key, const Variant &p_value);

	Error unlock_achievement(const String &p_achievement_id);
	PackedStringArray get_unlocked_achievements() const { return unlocked_achievements; }
	Error set_stat(const String &p_stat_name, int p_value);
	Dictionary get_stats() const { return stats.duplicate(); }
	Error set_presence(const String &p_status_text);

	Dictionary get_config_summary() const;

	EOSBridge();
	~EOSBridge();
};

VARIANT_ENUM_CAST(EOSBridge::BackendMode);
