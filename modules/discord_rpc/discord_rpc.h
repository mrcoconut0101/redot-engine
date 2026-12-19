/**************************************************************************/
/*  discord_rpc.h                                                         */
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
#include "core/templates/vector.h"
#include "core/variant/array.h"
#include "core/variant/dictionary.h"

class DiscordRPC : public Object {
	GDCLASS(DiscordRPC, Object);

public:
	enum Opcode {
		OPCODE_HANDSHAKE = 0,
		OPCODE_FRAME = 1,
		OPCODE_CLOSE = 2,
		OPCODE_PING = 3,
		OPCODE_PONG = 4,
	};

private:
	static DiscordRPC *singleton;

	String application_id;
	bool ipc_open = false;
	bool ready = false;
	uint64_t nonce_counter = 0;

	Dictionary current_user;

	// Presence fields.
	String details;
	String state;
	String large_image_key;
	String large_image_text;
	String small_image_key;
	String small_image_text;
	int64_t start_timestamp = 0;
	int64_t end_timestamp = 0;
	String party_id;
	int party_size = 0;
	int party_max = 0;
	String join_secret;
	Array buttons;

#ifdef WINDOWS_ENABLED
	void *pipe_handle = nullptr;
#elif defined(UNIX_ENABLED)
	int socket_fd = -1;
#endif
	Vector<uint8_t> read_buffer;

	bool _open_ipc();
	void _close_ipc(int p_code, const String &p_reason, bool p_emit_signal);
	bool _write_frame(uint32_t p_opcode, const String &p_json);
	int _read_available();
	void _handle_frame(uint32_t p_opcode, const String &p_json);
	Dictionary _build_activity_dict() const;
	String _next_nonce();

protected:
	static void _bind_methods();

public:
	static DiscordRPC *get_singleton() { return singleton; }

	Error initialize(const String &p_application_id = String());
	void shutdown();
	void poll();

	bool is_discord_connected() const { return ready && ipc_open; }
	String get_application_id() const { return application_id; }
	Dictionary get_current_user() const { return current_user; }

	void set_details(const String &p_details);
	String get_details() const { return details; }

	void set_state(const String &p_state);
	String get_state() const { return state; }

	void set_large_image(const String &p_key, const String &p_text = String());
	void set_small_image(const String &p_key, const String &p_text = String());
	void set_timestamps(int64_t p_start_unix, int64_t p_end_unix = 0);
	void set_party(const String &p_party_id, int p_current_size, int p_max_size, const String &p_join_secret = String());
	void set_buttons(const Array &p_buttons);

	Error update_presence();
	Error clear_presence();
	Dictionary get_presence_snapshot() const;

	DiscordRPC();
	~DiscordRPC();
};
