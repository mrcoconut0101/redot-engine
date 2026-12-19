/**************************************************************************/
/*  easy_multiplayer.cpp                                                  */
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

#include "easy_multiplayer.h"

#include "core/config/project_settings.h"
#include "core/math/random_pcg.h"
#include "core/object/callable_method_pointer.h"
#include "core/os/os.h"
#include "modules/modules_enabled.gen.h"
#include "scene/main/scene_tree.h"

#ifdef MODULE_DISCORD_RPC_ENABLED
#include "modules/discord_rpc/discord_rpc.h"
#endif

#ifdef MODULE_EOS_BRIDGE_ENABLED
#include "modules/eos_bridge/eos_bridge.h"
#endif

EasyMultiplayer *EasyMultiplayer::singleton = nullptr;

EasyMultiplayer::EasyMultiplayer() {
	singleton = this;
	local_profile["display_name"] = "Runner";
	local_profile["is_vr"] = false;
	local_profile["platform"] = OS::get_singleton() ? OS::get_singleton()->get_name() : String("Unknown");
}

EasyMultiplayer::~EasyMultiplayer() {
	quick_disconnect();
	singleton = nullptr;
}

void EasyMultiplayer::_bind_methods() {
	ClassDB::bind_method(D_METHOD("quick_host", "lobby_name", "max_players", "port", "transport"), &EasyMultiplayer::quick_host, DEFVAL("Cyber Arena"), DEFVAL(8), DEFVAL(7777), DEFVAL(TRANSPORT_AUTO));
	ClassDB::bind_method(D_METHOD("quick_join", "address_or_code", "port", "transport"), &EasyMultiplayer::quick_join, DEFVAL(7777), DEFVAL(TRANSPORT_AUTO));
	ClassDB::bind_method(D_METHOD("quick_disconnect"), &EasyMultiplayer::quick_disconnect);
	ClassDB::bind_method(D_METHOD("set_custom_peer", "peer"), &EasyMultiplayer::set_custom_peer);

	ClassDB::bind_method(D_METHOD("set_local_player_profile", "display_name", "is_vr", "extra"), &EasyMultiplayer::set_local_player_profile, DEFVAL(Dictionary()));
	ClassDB::bind_method(D_METHOD("get_local_player_profile"), &EasyMultiplayer::get_local_player_profile);
	ClassDB::bind_method(D_METHOD("register_peer_profile", "peer_id", "profile"), &EasyMultiplayer::register_peer_profile);
	ClassDB::bind_method(D_METHOD("get_peer_profile", "peer_id"), &EasyMultiplayer::get_peer_profile);
	ClassDB::bind_method(D_METHOD("get_all_peers_info"), &EasyMultiplayer::get_all_peers_info);

	ClassDB::bind_method(D_METHOD("is_online"), &EasyMultiplayer::is_online);
	ClassDB::bind_method(D_METHOD("is_host"), &EasyMultiplayer::is_host);
	ClassDB::bind_method(D_METHOD("get_room_code"), &EasyMultiplayer::get_room_code);
	ClassDB::bind_method(D_METHOD("get_lobby_name"), &EasyMultiplayer::get_lobby_name);
	ClassDB::bind_method(D_METHOD("get_max_players"), &EasyMultiplayer::get_max_players);
	ClassDB::bind_method(D_METHOD("get_peer_count"), &EasyMultiplayer::get_peer_count);
	ClassDB::bind_method(D_METHOD("get_active_transport"), &EasyMultiplayer::get_active_transport);

	BIND_ENUM_CONSTANT(TRANSPORT_AUTO);
	BIND_ENUM_CONSTANT(TRANSPORT_ENET);
	BIND_ENUM_CONSTANT(TRANSPORT_EOS_P2P);
	BIND_ENUM_CONSTANT(TRANSPORT_CUSTOM);

	ADD_SIGNAL(MethodInfo("session_started", PropertyInfo(Variant::BOOL, "is_host"), PropertyInfo(Variant::STRING, "room_code")));
	ADD_SIGNAL(MethodInfo("session_ended"));
	ADD_SIGNAL(MethodInfo("player_joined", PropertyInfo(Variant::INT, "peer_id"), PropertyInfo(Variant::DICTIONARY, "profile")));
	ADD_SIGNAL(MethodInfo("player_left", PropertyInfo(Variant::INT, "peer_id")));
	ADD_SIGNAL(MethodInfo("player_profile_updated", PropertyInfo(Variant::INT, "peer_id"), PropertyInfo(Variant::DICTIONARY, "profile")));
	ADD_SIGNAL(MethodInfo("connection_failed", PropertyInfo(Variant::STRING, "reason")));
}

String EasyMultiplayer::_generate_room_code() const {
	static const char *ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
	const uint32_t alpha_len = 32;
	RandomPCG rng(OS::get_singleton()->get_ticks_usec(), static_cast<uint64_t>(OS::get_singleton()->get_process_id()));
	String out;
	for (int i = 0; i < 6; i++) {
		if (i == 3) {
			out += U'-';
		}
		out += static_cast<char32_t>(ALPHABET[rng.rand() % alpha_len]);
	}
	return out;
}

Ref<MultiplayerAPI> EasyMultiplayer::_get_multiplayer_api() const {
	SceneTree *tree = SceneTree::get_singleton();
	if (!tree) {
		return Ref<MultiplayerAPI>();
	}
	return tree->get_multiplayer();
}

void EasyMultiplayer::_bind_api_signals(const Ref<MultiplayerAPI> &p_api) {
	_unbind_api_signals();
	if (p_api.is_null()) {
		return;
	}
	bound_api = p_api;
	bound_api->connect("peer_connected", callable_mp(this, &EasyMultiplayer::_on_peer_connected));
	bound_api->connect("peer_disconnected", callable_mp(this, &EasyMultiplayer::_on_peer_disconnected));
	bound_api->connect("connected_to_server", callable_mp(this, &EasyMultiplayer::_on_connected_to_server));
	bound_api->connect("connection_failed", callable_mp(this, &EasyMultiplayer::_on_connection_failed));
	bound_api->connect("server_disconnected", callable_mp(this, &EasyMultiplayer::_on_server_disconnected));
}

void EasyMultiplayer::_unbind_api_signals() {
	if (bound_api.is_null()) {
		return;
	}
	if (bound_api->is_connected("peer_connected", callable_mp(this, &EasyMultiplayer::_on_peer_connected))) {
		bound_api->disconnect("peer_connected", callable_mp(this, &EasyMultiplayer::_on_peer_connected));
	}
	if (bound_api->is_connected("peer_disconnected", callable_mp(this, &EasyMultiplayer::_on_peer_disconnected))) {
		bound_api->disconnect("peer_disconnected", callable_mp(this, &EasyMultiplayer::_on_peer_disconnected));
	}
	if (bound_api->is_connected("connected_to_server", callable_mp(this, &EasyMultiplayer::_on_connected_to_server))) {
		bound_api->disconnect("connected_to_server", callable_mp(this, &EasyMultiplayer::_on_connected_to_server));
	}
	if (bound_api->is_connected("connection_failed", callable_mp(this, &EasyMultiplayer::_on_connection_failed))) {
		bound_api->disconnect("connection_failed", callable_mp(this, &EasyMultiplayer::_on_connection_failed));
	}
	if (bound_api->is_connected("server_disconnected", callable_mp(this, &EasyMultiplayer::_on_server_disconnected))) {
		bound_api->disconnect("server_disconnected", callable_mp(this, &EasyMultiplayer::_on_server_disconnected));
	}
	bound_api.unref();
}

void EasyMultiplayer::_sync_discord_party() {
#ifdef MODULE_DISCORD_RPC_ENABLED
	if (!ProjectSettings::get_singleton() || !bool(GLOBAL_GET("easy_multiplayer/auto_sync_discord_rpc"))) {
		return;
	}
	DiscordRPC *rpc = DiscordRPC::get_singleton();
	if (!rpc || !rpc->is_discord_connected()) {
		return;
	}
	if (online) {
		rpc->set_details(lobby_name.is_empty() ? String("In Multiplayer Match") : lobby_name);
		rpc->set_state("Room: " + room_code);
		rpc->set_party(room_code, get_peer_count(), max_players, room_code);
		rpc->update_presence();
	} else {
		rpc->set_party(String(), 0, 0, String());
		rpc->update_presence();
	}
#endif
}

void EasyMultiplayer::_sync_eos_host() {
#ifdef MODULE_EOS_BRIDGE_ENABLED
	if (!ProjectSettings::get_singleton() || !bool(GLOBAL_GET("easy_multiplayer/auto_sync_eos_lobby"))) {
		return;
	}
	EOSBridge *eos = EOSBridge::get_singleton();
	if (!eos || !eos->is_logged_in()) {
		return;
	}
	Dictionary attrs;
	attrs["lobby_name"] = lobby_name;
	attrs["room_code"] = room_code;
	Dictionary created = eos->create_lobby(max_players, "default", attrs);
	String eos_code = created.get("join_code", "");
	if (!eos_code.is_empty()) {
		room_code = eos_code;
	}
#endif
}

void EasyMultiplayer::_sync_eos_join(const String &p_code) {
#ifdef MODULE_EOS_BRIDGE_ENABLED
	if (!ProjectSettings::get_singleton() || !bool(GLOBAL_GET("easy_multiplayer/auto_sync_eos_lobby"))) {
		return;
	}
	EOSBridge *eos = EOSBridge::get_singleton();
	if (eos && eos->is_logged_in()) {
		eos->join_lobby_by_code(p_code);
	}
#else
	(void)p_code;
#endif
}

void EasyMultiplayer::_sync_eos_leave() {
#ifdef MODULE_EOS_BRIDGE_ENABLED
	if (!ProjectSettings::get_singleton() || !bool(GLOBAL_GET("easy_multiplayer/auto_sync_eos_lobby"))) {
		return;
	}
	EOSBridge *eos = EOSBridge::get_singleton();
	if (eos && eos->is_logged_in()) {
		eos->leave_lobby();
	}
#endif
}

void EasyMultiplayer::_on_peer_connected(int64_t p_id) {
	int peer_id = static_cast<int>(p_id);
	Dictionary profile;
	if (peer_profiles.has(peer_id)) {
		profile = peer_profiles[peer_id];
	} else {
		profile["peer_id"] = peer_id;
		profile["display_name"] = "Player-" + itos(peer_id);
		profile["is_vr"] = false;
		peer_profiles[peer_id] = profile;
	}
	_sync_discord_party();
	emit_signal(SNAME("player_joined"), peer_id, profile.duplicate());
}

void EasyMultiplayer::_on_peer_disconnected(int64_t p_id) {
	int peer_id = static_cast<int>(p_id);
	peer_profiles.erase(peer_id);
	_sync_discord_party();
	emit_signal(SNAME("player_left"), peer_id);
}

void EasyMultiplayer::_on_connected_to_server() {
	online = true;
	hosting = false;
	Ref<MultiplayerAPI> api = _get_multiplayer_api();
	if (api.is_valid()) {
		int my_id = api->get_unique_id();
		Dictionary mine = local_profile.duplicate();
		mine["peer_id"] = my_id;
		peer_profiles[my_id] = mine;
	}
	_sync_discord_party();
	emit_signal(SNAME("session_started"), false, room_code);
}

void EasyMultiplayer::_on_connection_failed() {
	online = false;
	hosting = false;
	emit_signal(SNAME("connection_failed"), "Failed to connect to multiplayer host.");
}

void EasyMultiplayer::_on_server_disconnected() {
	quick_disconnect();
}

void EasyMultiplayer::set_custom_peer(const Ref<MultiplayerPeer> &p_peer) {
	custom_peer = p_peer;
}

Error EasyMultiplayer::quick_host(const String &p_lobby_name, int p_max_players, int p_port, TransportMode p_transport) {
	quick_disconnect();

	Ref<MultiplayerAPI> api = _get_multiplayer_api();
	ERR_FAIL_COND_V_MSG(api.is_null(), ERR_UNCONFIGURED, "EasyMultiplayer: No active SceneTree MultiplayerAPI found.");

	lobby_name = p_lobby_name.is_empty() ? String("Cyber Arena") : p_lobby_name;
	max_players = p_max_players > 0 ? p_max_players : 8;
	room_code = _generate_room_code();

	Ref<MultiplayerPeer> peer;
	TransportMode chosen = p_transport;

	if (chosen == TRANSPORT_AUTO) {
		if (custom_peer.is_valid()) {
			chosen = TRANSPORT_CUSTOM;
		} else if (ClassDB::class_exists("EOSGMultiplayerPeer")) {
			chosen = TRANSPORT_EOS_P2P;
		} else {
			chosen = TRANSPORT_ENET;
		}
	}

	if (chosen == TRANSPORT_CUSTOM) {
		ERR_FAIL_COND_V_MSG(custom_peer.is_null(), ERR_UNCONFIGURED, "EasyMultiplayer: custom_peer is null.");
		peer = custom_peer;
	} else if (chosen == TRANSPORT_EOS_P2P) {
		Variant inst = ClassDB::instantiate("EOSGMultiplayerPeer");
		peer = inst;
		if (peer.is_valid()) {
			_sync_eos_host();
			peer->call("create_server", room_code);
		} else {
			ERR_FAIL_V_MSG(ERR_UNAVAILABLE, "EasyMultiplayer: EOSGMultiplayerPeer class not found. Install epic-online-services-godot or use TRANSPORT_ENET.");
		}
	} else {
		ERR_FAIL_COND_V_MSG(!ClassDB::class_exists("ENetMultiplayerPeer"), ERR_UNAVAILABLE, "EasyMultiplayer: ENetMultiplayerPeer is not available in this build.");
		Variant inst = ClassDB::instantiate("ENetMultiplayerPeer");
		peer = inst;
		ERR_FAIL_COND_V_MSG(peer.is_null(), ERR_CANT_CREATE, "EasyMultiplayer: Failed to instantiate ENetMultiplayerPeer.");
		Error err = static_cast<Error>(int(peer->call("create_server", p_port, max_players)));
		if (err != OK) {
			return err;
		}
		_sync_eos_host();
	}

	_bind_api_signals(api);
	api->set_multiplayer_peer(peer);

	active_transport = chosen;
	online = true;
	hosting = true;

	Dictionary mine = local_profile.duplicate();
	mine["peer_id"] = MultiplayerPeer::TARGET_PEER_SERVER;
	peer_profiles[MultiplayerPeer::TARGET_PEER_SERVER] = mine;

	_sync_discord_party();
	emit_signal(SNAME("session_started"), true, room_code);
	return OK;
}

Error EasyMultiplayer::quick_join(const String &p_address_or_code, int p_port, TransportMode p_transport) {
	quick_disconnect();

	Ref<MultiplayerAPI> api = _get_multiplayer_api();
	ERR_FAIL_COND_V_MSG(api.is_null(), ERR_UNCONFIGURED, "EasyMultiplayer: No active SceneTree MultiplayerAPI found.");

	String target = p_address_or_code.strip_edges();
	ERR_FAIL_COND_V_MSG(target.is_empty(), ERR_INVALID_PARAMETER, "EasyMultiplayer: address or room code is empty.");

	TransportMode chosen = p_transport;
	if (chosen == TRANSPORT_AUTO) {
		if (custom_peer.is_valid()) {
			chosen = TRANSPORT_CUSTOM;
		} else if (!target.contains(".") && !target.contains(":") && target != "localhost" && ClassDB::class_exists("EOSGMultiplayerPeer")) {
			chosen = TRANSPORT_EOS_P2P;
		} else {
			chosen = TRANSPORT_ENET;
		}
	}

	Ref<MultiplayerPeer> peer;
	if (chosen == TRANSPORT_CUSTOM) {
		ERR_FAIL_COND_V_MSG(custom_peer.is_null(), ERR_UNCONFIGURED, "EasyMultiplayer: custom_peer is null.");
		peer = custom_peer;
		room_code = target;
	} else if (chosen == TRANSPORT_EOS_P2P) {
		Variant inst = ClassDB::instantiate("EOSGMultiplayerPeer");
		peer = inst;
		if (peer.is_null()) {
			return ERR_UNAVAILABLE;
		}
		room_code = target.to_upper();
		_sync_eos_join(room_code);
		peer->call("create_client", room_code);
	} else {
		ERR_FAIL_COND_V_MSG(!ClassDB::class_exists("ENetMultiplayerPeer"), ERR_UNAVAILABLE, "EasyMultiplayer: ENetMultiplayerPeer is not available in this build.");
		String host = target;
		int port = p_port;
		int colon = target.rfind(":");
		if (colon > 0) {
			host = target.substr(0, colon);
			int parsed_port = target.substr(colon + 1).to_int();
			if (parsed_port > 0 && parsed_port <= 65535) {
				port = parsed_port;
			}
		}
		Variant inst = ClassDB::instantiate("ENetMultiplayerPeer");
		peer = inst;
		ERR_FAIL_COND_V_MSG(peer.is_null(), ERR_CANT_CREATE, "EasyMultiplayer: Failed to instantiate ENetMultiplayerPeer.");
		Error err = static_cast<Error>(int(peer->call("create_client", host, port)));
		if (err != OK) {
			emit_signal(SNAME("connection_failed"), "ENet create_client failed with error " + itos(err));
			return err;
		}
		room_code = host + ":" + itos(port);
	}

	_bind_api_signals(api);
	api->set_multiplayer_peer(peer);
	active_transport = chosen;
	return OK;
}

void EasyMultiplayer::quick_disconnect() {
	bool was_online = online || bound_api.is_valid();
	_unbind_api_signals();

	Ref<MultiplayerAPI> api = _get_multiplayer_api();
	if (api.is_valid() && api->has_multiplayer_peer()) {
		Ref<MultiplayerPeer> peer = api->get_multiplayer_peer();
		if (peer.is_valid()) {
			peer->close();
		}
		api->set_multiplayer_peer(Ref<MultiplayerPeer>());
	}

	online = false;
	hosting = false;
	peer_profiles.clear();
	_sync_eos_leave();
	_sync_discord_party();

	if (was_online) {
		emit_signal(SNAME("session_ended"));
	}
}

void EasyMultiplayer::set_local_player_profile(const String &p_display_name, bool p_is_vr, const Dictionary &p_extra) {
	local_profile = p_extra.duplicate();
	local_profile["display_name"] = p_display_name;
	local_profile["is_vr"] = p_is_vr;
	local_profile["platform"] = OS::get_singleton() ? OS::get_singleton()->get_name() : String("Unknown");

	Ref<MultiplayerAPI> api = _get_multiplayer_api();
	if (online && api.is_valid()) {
		int my_id = api->get_unique_id();
		Dictionary mine = local_profile.duplicate();
		mine["peer_id"] = my_id;
		peer_profiles[my_id] = mine;
		emit_signal(SNAME("player_profile_updated"), my_id, mine);
	}
}

void EasyMultiplayer::register_peer_profile(int p_peer_id, const Dictionary &p_profile) {
	Dictionary stored = p_profile.duplicate();
	stored["peer_id"] = p_peer_id;
	peer_profiles[p_peer_id] = stored;
	emit_signal(SNAME("player_profile_updated"), p_peer_id, stored);
}

Dictionary EasyMultiplayer::get_peer_profile(int p_peer_id) const {
	if (peer_profiles.has(p_peer_id)) {
		return peer_profiles[p_peer_id].duplicate();
	}
	return Dictionary();
}

Array EasyMultiplayer::get_all_peers_info() const {
	Array out;
	for (const KeyValue<int, Dictionary> &E : peer_profiles) {
		out.push_back(E.value.duplicate());
	}
	return out;
}

int EasyMultiplayer::get_peer_count() const {
	if (!online) {
		return 0;
	}
	Ref<MultiplayerAPI> api = _get_multiplayer_api();
	if (api.is_null() || !api->has_multiplayer_peer()) {
		return static_cast<int>(peer_profiles.size());
	}
	return api->get_peer_ids().size() + 1;
}
