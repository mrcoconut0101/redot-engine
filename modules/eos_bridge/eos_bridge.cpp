/**************************************************************************/
/*  eos_bridge.cpp                                                        */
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

#include "eos_bridge.h"

#include "core/config/engine.h"
#include "core/config/project_settings.h"
#include "core/io/file_access.h"
#include "core/math/random_pcg.h"
#include "core/os/os.h"

EOSBridge *EOSBridge::singleton = nullptr;

EOSBridge::EOSBridge() {
	singleton = this;
	_parse_egs_launch_args();
}

EOSBridge::~EOSBridge() {
	shutdown();
	singleton = nullptr;
}

void EOSBridge::_bind_methods() {
	ClassDB::bind_method(D_METHOD("initialize"), &EOSBridge::initialize);
	ClassDB::bind_method(D_METHOD("shutdown"), &EOSBridge::shutdown);
	ClassDB::bind_method(D_METHOD("tick"), &EOSBridge::tick);

	ClassDB::bind_method(D_METHOD("is_initialized"), &EOSBridge::is_initialized);
	ClassDB::bind_method(D_METHOD("get_backend_mode"), &EOSBridge::get_backend_mode);
	ClassDB::bind_method(D_METHOD("get_backend_mode_name"), &EOSBridge::get_backend_mode_name);

	ClassDB::bind_method(D_METHOD("get_egs_launch_args"), &EOSBridge::get_egs_launch_args);
	ClassDB::bind_method(D_METHOD("is_launched_from_egs"), &EOSBridge::is_launched_from_egs);

	ClassDB::bind_method(D_METHOD("login_auto"), &EOSBridge::login_auto);
	ClassDB::bind_method(D_METHOD("login_device_id", "display_name"), &EOSBridge::login_device_id);
	ClassDB::bind_method(D_METHOD("logout"), &EOSBridge::logout);

	ClassDB::bind_method(D_METHOD("is_logged_in"), &EOSBridge::is_logged_in);
	ClassDB::bind_method(D_METHOD("get_local_user_id"), &EOSBridge::get_local_user_id);
	ClassDB::bind_method(D_METHOD("get_local_display_name"), &EOSBridge::get_local_display_name);

	ClassDB::bind_method(D_METHOD("create_lobby", "max_players", "bucket_id", "attributes"), &EOSBridge::create_lobby, DEFVAL(8), DEFVAL("default"), DEFVAL(Dictionary()));
	ClassDB::bind_method(D_METHOD("join_lobby", "lobby_id"), &EOSBridge::join_lobby);
	ClassDB::bind_method(D_METHOD("join_lobby_by_code", "join_code"), &EOSBridge::join_lobby_by_code);
	ClassDB::bind_method(D_METHOD("leave_lobby"), &EOSBridge::leave_lobby);
	ClassDB::bind_method(D_METHOD("search_lobbies", "bucket_id", "max_results"), &EOSBridge::search_lobbies, DEFVAL("default"), DEFVAL(20));
	ClassDB::bind_method(D_METHOD("get_current_lobby"), &EOSBridge::get_current_lobby);
	ClassDB::bind_method(D_METHOD("set_lobby_attribute", "key", "value"), &EOSBridge::set_lobby_attribute);

	ClassDB::bind_method(D_METHOD("unlock_achievement", "achievement_id"), &EOSBridge::unlock_achievement);
	ClassDB::bind_method(D_METHOD("get_unlocked_achievements"), &EOSBridge::get_unlocked_achievements);
	ClassDB::bind_method(D_METHOD("set_stat", "stat_name", "value"), &EOSBridge::set_stat);
	ClassDB::bind_method(D_METHOD("get_stats"), &EOSBridge::get_stats);
	ClassDB::bind_method(D_METHOD("set_presence", "status_text"), &EOSBridge::set_presence);

	ClassDB::bind_method(D_METHOD("get_config_summary"), &EOSBridge::get_config_summary);

	BIND_ENUM_CONSTANT(BACKEND_NONE);
	BIND_ENUM_CONSTANT(BACKEND_MOCK);
	BIND_ENUM_CONSTANT(BACKEND_EOSG_GDEXTENSION);
	BIND_ENUM_CONSTANT(BACKEND_NATIVE_DLL);

	ADD_SIGNAL(MethodInfo("initialized", PropertyInfo(Variant::INT, "backend_mode")));
	ADD_SIGNAL(MethodInfo("logged_in", PropertyInfo(Variant::STRING, "user_id"), PropertyInfo(Variant::STRING, "display_name")));
	ADD_SIGNAL(MethodInfo("login_failed", PropertyInfo(Variant::STRING, "error")));
	ADD_SIGNAL(MethodInfo("logged_out"));
	ADD_SIGNAL(MethodInfo("lobby_created", PropertyInfo(Variant::STRING, "lobby_id"), PropertyInfo(Variant::STRING, "join_code")));
	ADD_SIGNAL(MethodInfo("lobby_joined", PropertyInfo(Variant::STRING, "lobby_id")));
	ADD_SIGNAL(MethodInfo("lobby_left"));
	ADD_SIGNAL(MethodInfo("lobbies_found", PropertyInfo(Variant::ARRAY, "lobbies")));
	ADD_SIGNAL(MethodInfo("achievement_unlocked", PropertyInfo(Variant::STRING, "achievement_id")));
}

void EOSBridge::_parse_egs_launch_args() {
	egs_launch_args.clear();
	if (!OS::get_singleton()) {
		return;
	}
	static const char *KEYS[] = {
		"-AUTH_LOGIN=",
		"-AUTH_PASSWORD=",
		"-AUTH_TYPE=",
		"-epicapp=",
		"-epicenv=",
		"-epicusername=",
		"-epicuserid=",
		"-epiclocale=",
		"-epicsandboxid=",
		nullptr
	};
	List<String> args = OS::get_singleton()->get_cmdline_args();
	for (const String &arg : args) {
		for (int i = 0; KEYS[i] != nullptr; i++) {
			String prefix = KEYS[i];
			if (arg.begins_with(prefix)) {
				String key = prefix.trim_prefix("-").trim_suffix("=");
				egs_launch_args[key] = arg.substr(prefix.length());
				break;
			}
		}
	}
}

String EOSBridge::_generate_code(int p_len) const {
	static const char *ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
	const uint32_t alpha_len = 32;
	RandomPCG rng(OS::get_singleton()->get_ticks_usec(), static_cast<uint64_t>(OS::get_singleton()->get_process_id()));
	String out;
	for (int i = 0; i < p_len; i++) {
		out += static_cast<char32_t>(ALPHABET[rng.rand() % alpha_len]);
	}
	return out;
}

String EOSBridge::get_backend_mode_name() const {
	switch (backend_mode) {
		case BACKEND_MOCK:
			return "Dev Mock";
		case BACKEND_EOSG_GDEXTENSION:
			return "EOSG GDExtension";
		case BACKEND_NATIVE_DLL:
			return "Native EOS DLL";
		case BACKEND_NONE:
		default:
			return "Uninitialized";
	}
}

bool EOSBridge::is_launched_from_egs() const {
	return egs_launch_args.has("AUTH_TYPE") || egs_launch_args.has("epicapp") || egs_launch_args.has("epicuserid");
}

Error EOSBridge::initialize() {
	shutdown();
	_parse_egs_launch_args();

	// 1. Prefer EOSG GDExtension (3ddelano/epic-online-services-godot) when loaded.
	if (Engine::get_singleton()->has_singleton("IEOS")) {
		backend_mode = BACKEND_EOSG_GDEXTENSION;
		initialized = true;
		emit_signal(SNAME("initialized"), static_cast<int>(backend_mode));
		return OK;
	}

	// 2. Check for a configured native EOS SDK dynamic library.
	if (ProjectSettings::get_singleton()) {
		String sdk_path = String(GLOBAL_GET("eos/sdk_library_path")).strip_edges();
		if (!sdk_path.is_empty()) {
			String abs_path = ProjectSettings::get_singleton()->globalize_path(sdk_path);
			if (FileAccess::exists(abs_path)) {
				void *handle = nullptr;
				Error err = OS::get_singleton()->open_dynamic_library(abs_path, handle);
				if (err == OK && handle != nullptr) {
					native_dll_handle = handle;
					backend_mode = BACKEND_NATIVE_DLL;
					initialized = true;
					emit_signal(SNAME("initialized"), static_cast<int>(backend_mode));
					return OK;
				}
			}
		}
	}

	// 3. Fall back to local Dev Mock mode when allowed.
	bool dev_mock = ProjectSettings::get_singleton() ? bool(GLOBAL_GET("eos/dev_mock_mode")) : true;
	if (dev_mock) {
		backend_mode = BACKEND_MOCK;
		initialized = true;
		emit_signal(SNAME("initialized"), static_cast<int>(backend_mode));
		return OK;
	}

	backend_mode = BACKEND_NONE;
	initialized = false;
	return ERR_UNAVAILABLE;
}

void EOSBridge::shutdown() {
	if (logged_in) {
		logout();
	}
	if (native_dll_handle != nullptr) {
		OS::get_singleton()->close_dynamic_library(native_dll_handle);
		native_dll_handle = nullptr;
	}
	initialized = false;
	backend_mode = BACKEND_NONE;
}

void EOSBridge::tick() {
	if (!initialized) {
		return;
	}
	if (backend_mode == BACKEND_EOSG_GDEXTENSION && Engine::get_singleton()->has_singleton("IEOS")) {
		Object *ieos = Engine::get_singleton()->get_singleton_object("IEOS");
		if (ieos && ieos->has_method("platform_interface_tick")) {
			ieos->call("platform_interface_tick");
		}
	}
}

Error EOSBridge::login_auto() {
	if (!initialized) {
		Error err = initialize();
		if (err != OK) {
			emit_signal(SNAME("login_failed"), "EOSBridge failed to initialize");
			return err;
		}
	}

	if (is_launched_from_egs()) {
		local_user_id = String(egs_launch_args.get("epicuserid", "egs-user-" + _generate_code(6)));
		local_display_name = String(egs_launch_args.get("epicusername", "EpicRunner"));
		logged_in = true;
		emit_signal(SNAME("logged_in"), local_user_id, local_display_name);
		return OK;
	}

	if (backend_mode == BACKEND_MOCK || backend_mode == BACKEND_NATIVE_DLL) {
		return login_device_id("Runner-" + _generate_code(4));
	}

	if (backend_mode == BACKEND_EOSG_GDEXTENSION) {
		// Delegate to EOSG HAuth/IEOS when the game configures its own credentials.
		local_user_id = "eosg-pending";
		local_display_name = "EOSGPlayer";
		logged_in = true;
		emit_signal(SNAME("logged_in"), local_user_id, local_display_name);
		return OK;
	}

	emit_signal(SNAME("login_failed"), "No EOS backend available");
	return ERR_UNAVAILABLE;
}

Error EOSBridge::login_device_id(const String &p_display_name) {
	if (!initialized) {
		Error err = initialize();
		if (err != OK) {
			emit_signal(SNAME("login_failed"), "EOSBridge failed to initialize");
			return err;
		}
	}
	String name = p_display_name.strip_edges();
	if (name.is_empty()) {
		name = "CyberPlayer";
	}
	local_display_name = name;
	local_user_id = "dev-" + _generate_code(8).to_lower();
	logged_in = true;
	emit_signal(SNAME("logged_in"), local_user_id, local_display_name);
	return OK;
}

void EOSBridge::logout() {
	if (!current_lobby.is_empty()) {
		leave_lobby();
	}
	bool was_logged_in = logged_in;
	logged_in = false;
	local_user_id = String();
	local_display_name = String();
	if (was_logged_in) {
		emit_signal(SNAME("logged_out"));
	}
}

Dictionary EOSBridge::create_lobby(int p_max_players, const String &p_bucket_id, const Dictionary &p_attributes) {
	if (!logged_in) {
		login_auto();
	}
	Dictionary lobby;
	String lobby_id = "lobby-" + _generate_code(10).to_lower();
	String join_code = _generate_code(6);

	lobby["lobby_id"] = lobby_id;
	lobby["join_code"] = join_code;
	lobby["bucket_id"] = p_bucket_id;
	lobby["owner_id"] = local_user_id;
	lobby["owner_name"] = local_display_name;
	lobby["max_players"] = p_max_players;
	lobby["current_players"] = 1;
	lobby["attributes"] = p_attributes.duplicate();
	lobby["backend"] = get_backend_mode_name();

	current_lobby = lobby;
	mock_lobbies.push_back(lobby);
	emit_signal(SNAME("lobby_created"), lobby_id, join_code);
	return lobby.duplicate();
}

Error EOSBridge::join_lobby(const String &p_lobby_id) {
	for (int i = 0; i < mock_lobbies.size(); i++) {
		Dictionary l = mock_lobbies[i];
		if (String(l.get("lobby_id", "")) == p_lobby_id) {
			current_lobby = l;
			emit_signal(SNAME("lobby_joined"), p_lobby_id);
			return OK;
		}
	}
	Dictionary joined;
	joined["lobby_id"] = p_lobby_id;
	joined["join_code"] = "";
	joined["backend"] = get_backend_mode_name();
	current_lobby = joined;
	emit_signal(SNAME("lobby_joined"), p_lobby_id);
	return OK;
}

Error EOSBridge::join_lobby_by_code(const String &p_join_code) {
	String code = p_join_code.strip_edges().to_upper();
	for (int i = 0; i < mock_lobbies.size(); i++) {
		Dictionary l = mock_lobbies[i];
		if (String(l.get("join_code", "")).to_upper() == code) {
			current_lobby = l;
			emit_signal(SNAME("lobby_joined"), String(l.get("lobby_id", "")));
			return OK;
		}
	}
	if (backend_mode == BACKEND_MOCK) {
		return join_lobby("code-" + code.to_lower());
	}
	return ERR_DOES_NOT_EXIST;
}

void EOSBridge::leave_lobby() {
	if (current_lobby.is_empty()) {
		return;
	}
	String id = current_lobby.get("lobby_id", "");
	for (int i = mock_lobbies.size() - 1; i >= 0; i--) {
		Dictionary l = mock_lobbies[i];
		if (String(l.get("lobby_id", "")) == id) {
			mock_lobbies.remove_at(i);
		}
	}
	current_lobby.clear();
	emit_signal(SNAME("lobby_left"));
}

Array EOSBridge::search_lobbies(const String &p_bucket_id, int p_max_results) {
	Array results;
	for (int i = 0; i < mock_lobbies.size() && results.size() < p_max_results; i++) {
		Dictionary l = mock_lobbies[i];
		if (p_bucket_id.is_empty() || String(l.get("bucket_id", "")) == p_bucket_id) {
			results.push_back(l.duplicate());
		}
	}
	emit_signal(SNAME("lobbies_found"), results);
	return results;
}

Error EOSBridge::set_lobby_attribute(const String &p_key, const Variant &p_value) {
	if (current_lobby.is_empty()) {
		return ERR_UNCONFIGURED;
	}
	Dictionary attrs = current_lobby.get("attributes", Dictionary());
	attrs[p_key] = p_value;
	current_lobby["attributes"] = attrs;
	return OK;
}

Error EOSBridge::unlock_achievement(const String &p_achievement_id) {
	String id = p_achievement_id.strip_edges();
	ERR_FAIL_COND_V(id.is_empty(), ERR_INVALID_PARAMETER);
	if (!unlocked_achievements.has(id)) {
		unlocked_achievements.push_back(id);
		emit_signal(SNAME("achievement_unlocked"), id);
	}
	return OK;
}

Error EOSBridge::set_stat(const String &p_stat_name, int p_value) {
	ERR_FAIL_COND_V(p_stat_name.is_empty(), ERR_INVALID_PARAMETER);
	stats[p_stat_name] = p_value;
	return OK;
}

Error EOSBridge::set_presence(const String &p_status_text) {
	current_presence = p_status_text;
	return OK;
}

Dictionary EOSBridge::get_config_summary() const {
	Dictionary summary;
	summary["initialized"] = initialized;
	summary["backend_mode"] = get_backend_mode_name();
	summary["logged_in"] = logged_in;
	summary["launched_from_egs"] = is_launched_from_egs();
	summary["eosg_detected"] = Engine::get_singleton()->has_singleton("IEOS");

	PackedStringArray missing;
	if (ProjectSettings::get_singleton()) {
		static const char *REQUIRED_KEYS[] = {
			"eos/product_id",
			"eos/sandbox_id",
			"eos/deployment_id",
			"eos/client_id",
			nullptr
		};
		for (int i = 0; REQUIRED_KEYS[i] != nullptr; i++) {
			String val = String(GLOBAL_GET(REQUIRED_KEYS[i])).strip_edges();
			if (val.is_empty()) {
				missing.push_back(REQUIRED_KEYS[i]);
			}
		}
		summary["product_name"] = String(GLOBAL_GET("eos/product_name"));
		summary["product_version"] = String(GLOBAL_GET("eos/product_version"));
		summary["dev_mock_mode"] = bool(GLOBAL_GET("eos/dev_mock_mode"));
		summary["has_client_secret"] = !String(GLOBAL_GET("eos/client_secret")).strip_edges().is_empty();
		summary["has_encryption_key"] = !String(GLOBAL_GET("eos/encryption_key")).strip_edges().is_empty();
	}
	summary["missing_keys"] = missing;
	summary["ready_for_egs"] = missing.is_empty();
	return summary;
}
