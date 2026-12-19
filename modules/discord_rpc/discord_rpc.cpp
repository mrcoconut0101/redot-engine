/**************************************************************************/
/*  discord_rpc.cpp                                                       */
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

#include "discord_rpc.h"

#include "core/config/project_settings.h"
#include "core/io/json.h"
#include "core/io/marshalls.h"
#include "core/os/os.h"

#include <cstring>

#ifdef WINDOWS_ENABLED
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif
#elif defined(UNIX_ENABLED)
#include <cerrno>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#endif

DiscordRPC *DiscordRPC::singleton = nullptr;

DiscordRPC::DiscordRPC() {
	singleton = this;
}

DiscordRPC::~DiscordRPC() {
	shutdown();
	singleton = nullptr;
}

void DiscordRPC::_bind_methods() {
	ClassDB::bind_method(D_METHOD("initialize", "application_id"), &DiscordRPC::initialize, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("shutdown"), &DiscordRPC::shutdown);
	ClassDB::bind_method(D_METHOD("poll"), &DiscordRPC::poll);

	ClassDB::bind_method(D_METHOD("is_discord_connected"), &DiscordRPC::is_discord_connected);
	ClassDB::bind_method(D_METHOD("get_application_id"), &DiscordRPC::get_application_id);
	ClassDB::bind_method(D_METHOD("get_current_user"), &DiscordRPC::get_current_user);

	ClassDB::bind_method(D_METHOD("set_details", "details"), &DiscordRPC::set_details);
	ClassDB::bind_method(D_METHOD("get_details"), &DiscordRPC::get_details);
	ClassDB::bind_method(D_METHOD("set_state", "state"), &DiscordRPC::set_state);
	ClassDB::bind_method(D_METHOD("get_state"), &DiscordRPC::get_state);

	ClassDB::bind_method(D_METHOD("set_large_image", "key", "text"), &DiscordRPC::set_large_image, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("set_small_image", "key", "text"), &DiscordRPC::set_small_image, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("set_timestamps", "start_unix", "end_unix"), &DiscordRPC::set_timestamps, DEFVAL(int64_t(0)));
	ClassDB::bind_method(D_METHOD("set_party", "party_id", "current_size", "max_size", "join_secret"), &DiscordRPC::set_party, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("set_buttons", "buttons"), &DiscordRPC::set_buttons);

	ClassDB::bind_method(D_METHOD("update_presence"), &DiscordRPC::update_presence);
	ClassDB::bind_method(D_METHOD("clear_presence"), &DiscordRPC::clear_presence);
	ClassDB::bind_method(D_METHOD("get_presence_snapshot"), &DiscordRPC::get_presence_snapshot);

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "details"), "set_details", "get_details");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "state"), "set_state", "get_state");

	ADD_SIGNAL(MethodInfo("connected", PropertyInfo(Variant::DICTIONARY, "user_info")));
	ADD_SIGNAL(MethodInfo("disconnected", PropertyInfo(Variant::INT, "code"), PropertyInfo(Variant::STRING, "message")));
	ADD_SIGNAL(MethodInfo("join_requested", PropertyInfo(Variant::STRING, "join_secret")));
	ADD_SIGNAL(MethodInfo("activity_updated"));
}

bool DiscordRPC::_open_ipc() {
#ifdef WINDOWS_ENABLED
	for (int i = 0; i < 10; i++) {
		String pipe_name = "\\\\.\\pipe\\discord-ipc-" + itos(i);
		Char16String wide = pipe_name.utf16();
		HANDLE h = CreateFileW(
				reinterpret_cast<LPCWSTR>(wide.get_data()),
				GENERIC_READ | GENERIC_WRITE,
				0,
				nullptr,
				OPEN_EXISTING,
				0,
				nullptr);
		if (h != INVALID_HANDLE_VALUE) {
			pipe_handle = h;
			ipc_open = true;
			return true;
		}
	}
	return false;
#elif defined(UNIX_ENABLED)
	const char *env_vars[] = { "XDG_RUNTIME_DIR", "TMPDIR", "TMP", "TEMP", nullptr };
	Vector<String> base_dirs;
	for (int i = 0; env_vars[i] != nullptr; i++) {
		String val = OS::get_singleton()->get_environment(env_vars[i]);
		if (!val.is_empty()) {
			base_dirs.push_back(val);
		}
	}
	base_dirs.push_back("/tmp");

	for (const String &dir : base_dirs) {
		for (int i = 0; i < 10; i++) {
			String sock_path = dir.path_join("discord-ipc-" + itos(i));
			CharString utf8 = sock_path.utf8();
			struct sockaddr_un addr;
			memset(&addr, 0, sizeof(addr));
			if (static_cast<size_t>(utf8.length()) >= sizeof(addr.sun_path)) {
				continue;
			}
			int fd = socket(AF_UNIX, SOCK_STREAM, 0);
			if (fd < 0) {
				continue;
			}
			addr.sun_family = AF_UNIX;
			memcpy(addr.sun_path, utf8.get_data(), static_cast<size_t>(utf8.length()));
			if (::connect(fd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) == 0) {
				int flags = fcntl(fd, F_GETFL, 0);
				if (flags >= 0) {
					fcntl(fd, F_SETFL, flags | O_NONBLOCK);
				}
				socket_fd = fd;
				ipc_open = true;
				return true;
			}
			::close(fd);
		}
	}
	return false;
#else
	return false;
#endif
}

void DiscordRPC::_close_ipc(int p_code, const String &p_reason, bool p_emit_signal) {
	bool was_open = ipc_open;
#ifdef WINDOWS_ENABLED
	if (pipe_handle != nullptr) {
		CloseHandle(static_cast<HANDLE>(pipe_handle));
		pipe_handle = nullptr;
	}
#elif defined(UNIX_ENABLED)
	if (socket_fd >= 0) {
		::close(socket_fd);
		socket_fd = -1;
	}
#endif
	ipc_open = false;
	ready = false;
	read_buffer.clear();
	current_user.clear();

	if (p_emit_signal && was_open) {
		emit_signal(SNAME("disconnected"), p_code, p_reason);
	}
}

bool DiscordRPC::_write_frame(uint32_t p_opcode, const String &p_json) {
	if (!ipc_open) {
		return false;
	}
	CharString payload = p_json.utf8();
	uint32_t payload_len = static_cast<uint32_t>(payload.length());

	Vector<uint8_t> packet;
	packet.resize(8 + static_cast<int64_t>(payload_len));
	uint8_t *dst = packet.ptrw();
	encode_uint32(p_opcode, dst);
	encode_uint32(payload_len, dst + 4);
	if (payload_len > 0) {
		memcpy(dst + 8, payload.get_data(), payload_len);
	}

#ifdef WINDOWS_ENABLED
	DWORD total = static_cast<DWORD>(packet.size());
	DWORD written = 0;
	if (!WriteFile(static_cast<HANDLE>(pipe_handle), packet.ptr(), total, &written, nullptr) || written != total) {
		_close_ipc(-1, "Discord IPC write failed", true);
		return false;
	}
	return true;
#elif defined(UNIX_ENABLED)
	const uint8_t *ptr = packet.ptr();
	size_t remaining = static_cast<size_t>(packet.size());
	while (remaining > 0) {
		ssize_t sent = ::send(socket_fd, ptr, remaining, 0);
		if (sent < 0) {
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				break;
			}
			_close_ipc(-1, "Discord IPC send failed", true);
			return false;
		}
		ptr += sent;
		remaining -= static_cast<size_t>(sent);
	}
	return remaining == 0;
#else
	return false;
#endif
}

int DiscordRPC::_read_available() {
	if (!ipc_open) {
		return 0;
	}
	int total_read = 0;
	uint8_t tmp[4096];

#ifdef WINDOWS_ENABLED
	while (ipc_open) {
		DWORD avail = 0;
		if (!PeekNamedPipe(static_cast<HANDLE>(pipe_handle), nullptr, 0, nullptr, &avail, nullptr)) {
			_close_ipc(-1, "Discord IPC pipe closed", true);
			return total_read;
		}
		if (avail == 0) {
			break;
		}
		DWORD to_read = avail < sizeof(tmp) ? avail : static_cast<DWORD>(sizeof(tmp));
		DWORD got = 0;
		if (!ReadFile(static_cast<HANDLE>(pipe_handle), tmp, to_read, &got, nullptr) || got == 0) {
			_close_ipc(-1, "Discord IPC read failed", true);
			return total_read;
		}
		int64_t old_size = read_buffer.size();
		read_buffer.resize(old_size + static_cast<int64_t>(got));
		memcpy(read_buffer.ptrw() + old_size, tmp, got);
		total_read += static_cast<int>(got);
	}
#elif defined(UNIX_ENABLED)
	while (ipc_open) {
		ssize_t got = ::recv(socket_fd, tmp, sizeof(tmp), 0);
		if (got > 0) {
			int64_t old_size = read_buffer.size();
			read_buffer.resize(old_size + static_cast<int64_t>(got));
			memcpy(read_buffer.ptrw() + old_size, tmp, static_cast<size_t>(got));
			total_read += static_cast<int>(got);
		} else if (got == 0) {
			_close_ipc(0, "Discord IPC closed by peer", true);
			return total_read;
		} else {
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				break;
			}
			_close_ipc(-1, "Discord IPC recv failed", true);
			return total_read;
		}
	}
#endif
	return total_read;
}

void DiscordRPC::_handle_frame(uint32_t p_opcode, const String &p_json) {
	if (p_opcode == OPCODE_PING) {
		_write_frame(OPCODE_PONG, p_json);
		return;
	}
	if (p_opcode == OPCODE_CLOSE) {
		int code = 0;
		String msg = "Closed by Discord";
		Variant parsed = JSON::parse_string(p_json);
		if (parsed.get_type() == Variant::DICTIONARY) {
			Dictionary d = parsed;
			code = d.get("code", 0);
			msg = d.get("message", msg);
		}
		_close_ipc(code, msg, true);
		return;
	}
	if (p_opcode != OPCODE_FRAME) {
		return;
	}

	Variant parsed = JSON::parse_string(p_json);
	if (parsed.get_type() != Variant::DICTIONARY) {
		return;
	}
	Dictionary msg = parsed;
	String evt = msg.get("evt", "");
	String cmd = msg.get("cmd", "");

	if (evt == "READY") {
		Dictionary data = msg.get("data", Dictionary());
		current_user = data.get("user", Dictionary());
		ready = true;
		emit_signal(SNAME("connected"), current_user);
	} else if (evt == "ACTIVITY_JOIN") {
		Dictionary data = msg.get("data", Dictionary());
		String secret = data.get("secret", "");
		if (!secret.is_empty()) {
			emit_signal(SNAME("join_requested"), secret);
		}
	} else if (cmd == "SET_ACTIVITY" && evt.is_empty()) {
		emit_signal(SNAME("activity_updated"));
	}
}

String DiscordRPC::_next_nonce() {
	nonce_counter++;
	return "redot-" + itos(static_cast<int64_t>(nonce_counter));
}

Dictionary DiscordRPC::_build_activity_dict() const {
	Dictionary activity;
	if (!details.is_empty()) {
		activity["details"] = details;
	}
	if (!state.is_empty()) {
		activity["state"] = state;
	}

	Dictionary assets;
	if (!large_image_key.is_empty()) {
		assets["large_image"] = large_image_key;
		if (!large_image_text.is_empty()) {
			assets["large_text"] = large_image_text;
		}
	}
	if (!small_image_key.is_empty()) {
		assets["small_image"] = small_image_key;
		if (!small_image_text.is_empty()) {
			assets["small_text"] = small_image_text;
		}
	}
	if (!assets.is_empty()) {
		activity["assets"] = assets;
	}

	Dictionary timestamps;
	if (start_timestamp > 0) {
		timestamps["start"] = start_timestamp;
	}
	if (end_timestamp > 0) {
		timestamps["end"] = end_timestamp;
	}
	if (!timestamps.is_empty()) {
		activity["timestamps"] = timestamps;
	}

	if (!party_id.is_empty() && party_max > 0) {
		Dictionary party;
		party["id"] = party_id;
		Array size_arr;
		size_arr.push_back(party_size);
		size_arr.push_back(party_max);
		party["size"] = size_arr;
		activity["party"] = party;
	}

	if (!join_secret.is_empty()) {
		Dictionary secrets;
		secrets["join"] = join_secret;
		activity["secrets"] = secrets;
	}

	if (!buttons.is_empty()) {
		activity["buttons"] = buttons.duplicate();
	}

	return activity;
}

Error DiscordRPC::initialize(const String &p_application_id) {
	String target_id = p_application_id.strip_edges();
	if (target_id.is_empty() && ProjectSettings::get_singleton()) {
		target_id = String(GLOBAL_GET("discord_rpc/application_id")).strip_edges();
	}
	ERR_FAIL_COND_V_MSG(target_id.is_empty(), ERR_INVALID_PARAMETER, "DiscordRPC: application_id is empty. Set discord_rpc/application_id in Project Settings or pass it to initialize().");

	shutdown();
	application_id = target_id;

	if (!_open_ipc()) {
		return ERR_CANT_CONNECT;
	}

	Dictionary handshake;
	handshake["v"] = 1;
	handshake["client_id"] = application_id;
	if (!_write_frame(OPCODE_HANDSHAKE, JSON::stringify(handshake))) {
		return ERR_CANT_CONNECT;
	}

	if (ProjectSettings::get_singleton() && large_image_key.is_empty()) {
		large_image_key = String(GLOBAL_GET("discord_rpc/default_large_image"));
	}

	return OK;
}

void DiscordRPC::shutdown() {
	if (ipc_open) {
		_close_ipc(0, "Shutdown requested", true);
	}
}

void DiscordRPC::poll() {
	if (!ipc_open) {
		return;
	}
	_read_available();

	while (ipc_open && read_buffer.size() >= 8) {
		const uint8_t *ptr = read_buffer.ptr();
		uint32_t opcode = decode_uint32(ptr);
		uint32_t length = decode_uint32(ptr + 4);
		int64_t frame_total = 8 + static_cast<int64_t>(length);
		if (read_buffer.size() < frame_total) {
			break;
		}
		String json;
		if (length > 0) {
			json.append_utf8(reinterpret_cast<const char *>(ptr + 8), static_cast<int>(length));
		}
		int64_t remaining = read_buffer.size() - frame_total;
		if (remaining > 0) {
			memmove(read_buffer.ptrw(), read_buffer.ptr() + frame_total, static_cast<size_t>(remaining));
		}
		read_buffer.resize(remaining);
		_handle_frame(opcode, json);
	}
}

void DiscordRPC::set_details(const String &p_details) {
	details = p_details;
}

void DiscordRPC::set_state(const String &p_state) {
	state = p_state;
}

void DiscordRPC::set_large_image(const String &p_key, const String &p_text) {
	large_image_key = p_key;
	large_image_text = p_text;
}

void DiscordRPC::set_small_image(const String &p_key, const String &p_text) {
	small_image_key = p_key;
	small_image_text = p_text;
}

void DiscordRPC::set_timestamps(int64_t p_start_unix, int64_t p_end_unix) {
	start_timestamp = p_start_unix;
	end_timestamp = p_end_unix;
}

void DiscordRPC::set_party(const String &p_party_id, int p_current_size, int p_max_size, const String &p_join_secret) {
	party_id = p_party_id;
	party_size = p_current_size;
	party_max = p_max_size;
	join_secret = p_join_secret;
}

void DiscordRPC::set_buttons(const Array &p_buttons) {
	buttons.clear();
	int count = p_buttons.size() < 2 ? p_buttons.size() : 2;
	for (int i = 0; i < count; i++) {
		if (p_buttons[i].get_type() == Variant::DICTIONARY) {
			Dictionary src = p_buttons[i];
			String label = src.get("label", "");
			String url = src.get("url", "");
			if (!label.is_empty() && !url.is_empty()) {
				Dictionary entry;
				entry["label"] = label;
				entry["url"] = url;
				buttons.push_back(entry);
			}
		}
	}
}

Error DiscordRPC::update_presence() {
	if (!ipc_open) {
		return ERR_UNCONFIGURED;
	}
	Dictionary args;
	args["pid"] = OS::get_singleton()->get_process_id();
	args["activity"] = _build_activity_dict();

	Dictionary payload;
	payload["cmd"] = "SET_ACTIVITY";
	payload["args"] = args;
	payload["nonce"] = _next_nonce();

	return _write_frame(OPCODE_FRAME, JSON::stringify(payload)) ? OK : ERR_CANT_CONNECT;
}

Error DiscordRPC::clear_presence() {
	details = String();
	state = String();
	party_id = String();
	party_size = 0;
	party_max = 0;
	join_secret = String();
	buttons.clear();
	if (!ipc_open) {
		return OK;
	}
	Dictionary args;
	args["pid"] = OS::get_singleton()->get_process_id();
	args["activity"] = Variant();

	Dictionary payload;
	payload["cmd"] = "SET_ACTIVITY";
	payload["args"] = args;
	payload["nonce"] = _next_nonce();

	return _write_frame(OPCODE_FRAME, JSON::stringify(payload)) ? OK : ERR_CANT_CONNECT;
}

Dictionary DiscordRPC::get_presence_snapshot() const {
	Dictionary snap = _build_activity_dict();
	snap["connected"] = is_discord_connected();
	snap["application_id"] = application_id;
	return snap;
}
