/**************************************************************************/
/*  easy_multiplayer.h                                                    */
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
#include "core/templates/hash_map.h"
#include "core/variant/array.h"
#include "core/variant/dictionary.h"
#include "scene/main/multiplayer_api.h"
#include "scene/main/multiplayer_peer.h"

class EasyMultiplayer : public Object {
	GDCLASS(EasyMultiplayer, Object);

public:
	enum TransportMode {
		TRANSPORT_AUTO = 0,
		TRANSPORT_ENET = 1,
		TRANSPORT_EOS_P2P = 2,
		TRANSPORT_CUSTOM = 3,
	};

private:
	static EasyMultiplayer *singleton;

	bool online = false;
	bool hosting = false;
	String room_code;
	String lobby_name;
	int max_players = 8;
	TransportMode active_transport = TRANSPORT_AUTO;
	Ref<MultiplayerPeer> custom_peer;
	Ref<MultiplayerAPI> bound_api;

	Dictionary local_profile;
	HashMap<int, Dictionary> peer_profiles;

	String _generate_room_code() const;
	Ref<MultiplayerAPI> _get_multiplayer_api() const;
	void _bind_api_signals(const Ref<MultiplayerAPI> &p_api);
	void _unbind_api_signals();
	void _sync_discord_party();
	void _sync_eos_host();
	void _sync_eos_join(const String &p_code);
	void _sync_eos_leave();

	void _on_peer_connected(int64_t p_id);
	void _on_peer_disconnected(int64_t p_id);
	void _on_connected_to_server();
	void _on_connection_failed();
	void _on_server_disconnected();

protected:
	static void _bind_methods();

public:
	static EasyMultiplayer *get_singleton() { return singleton; }

	Error quick_host(const String &p_lobby_name = "Cyber Arena", int p_max_players = 8, int p_port = 7777, TransportMode p_transport = TRANSPORT_AUTO);
	Error quick_join(const String &p_address_or_code, int p_port = 7777, TransportMode p_transport = TRANSPORT_AUTO);
	void quick_disconnect();
	void set_custom_peer(const Ref<MultiplayerPeer> &p_peer);

	void set_local_player_profile(const String &p_display_name, bool p_is_vr, const Dictionary &p_extra = Dictionary());
	Dictionary get_local_player_profile() const { return local_profile.duplicate(); }
	void register_peer_profile(int p_peer_id, const Dictionary &p_profile);
	Dictionary get_peer_profile(int p_peer_id) const;
	Array get_all_peers_info() const;

	bool is_online() const { return online; }
	bool is_host() const { return hosting; }
	String get_room_code() const { return room_code; }
	String get_lobby_name() const { return lobby_name; }
	int get_max_players() const { return max_players; }
	int get_peer_count() const;
	TransportMode get_active_transport() const { return active_transport; }

	EasyMultiplayer();
	~EasyMultiplayer();
};

VARIANT_ENUM_CAST(EasyMultiplayer::TransportMode);
