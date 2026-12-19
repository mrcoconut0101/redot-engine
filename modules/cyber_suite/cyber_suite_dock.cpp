/**************************************************************************/
/*  cyber_suite_dock.cpp                                                  */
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

#include "cyber_suite_dock.h"

#ifdef TOOLS_ENABLED

#include "core/config/project_settings.h"
#include "core/object/callable_method_pointer.h"
#include "editor/settings/editor_settings.h"
#include "modules/modules_enabled.gen.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/check_box.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/scroll_container.h"
#include "scene/gui/separator.h"
#include "scene/gui/spin_box.h"
#include "scene/gui/tab_container.h"
#include "scene/gui/text_edit.h"
#include "servers/display/display_server.h"
#include "servers/text/text_server.h"

#ifdef MODULE_MCP_ENABLED
#include "modules/mcp/mcp_http_server.h"
#endif

#ifdef MODULE_EOS_BRIDGE_ENABLED
#include "modules/eos_bridge/eos_bridge.h"
#endif

#ifdef MODULE_DISCORD_RPC_ENABLED
#include "modules/discord_rpc/discord_rpc.h"
#endif

#ifdef MODULE_EASY_MULTIPLAYER_ENABLED
#include "modules/easy_multiplayer/easy_multiplayer.h"
#endif

CyberSuiteDock::CyberSuiteDock() {
	set_title("Cyber Suite");
	set_layout_key("CyberSuite");
	set_icon_name("Node");
	set_default_slot(EditorDockManager::DOCK_SLOT_RIGHT_UL);
	set_available_layouts(EditorDock::DOCK_LAYOUT_VERTICAL);

	VBoxContainer *root = memnew(VBoxContainer);
	root->set_h_size_flags(SIZE_EXPAND_FILL);
	root->set_v_size_flags(SIZE_EXPAND_FILL);
	add_child(root);

	tabs = memnew(TabContainer);
	tabs->set_h_size_flags(SIZE_EXPAND_FILL);
	tabs->set_v_size_flags(SIZE_EXPAND_FILL);
	root->add_child(tabs);

	_build_mcp_tab();
	_build_eos_tab();
	_build_discord_tab();
	_build_mp_vr_tab();

	feedback_label = memnew(Label);
	feedback_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	feedback_label->set_text("Cyber VR Edition ready.");
	root->add_child(feedback_label);

	_load_settings();
	refresh_status(1.0);
}

void CyberSuiteDock::_bind_methods() {
}

void CyberSuiteDock::_build_mcp_tab() {
	VBoxContainer *vb = memnew(VBoxContainer);
	vb->set_name("MCP AI");
	tabs->add_child(vb);

	mcp_status_label = memnew(Label);
	mcp_status_label->set_text("HTTP MCP: Stopped");
	vb->add_child(mcp_status_label);

	HBoxContainer *port_row = memnew(HBoxContainer);
	vb->add_child(port_row);
	Label *port_lbl = memnew(Label);
	port_lbl->set_text("Port:");
	port_row->add_child(port_lbl);

	mcp_port_spin = memnew(SpinBox);
	mcp_port_spin->set_min(1024);
	mcp_port_spin->set_max(65535);
	mcp_port_spin->set_step(1);
	mcp_port_spin->set_value(6570);
	mcp_port_spin->set_h_size_flags(SIZE_EXPAND_FILL);
	port_row->add_child(mcp_port_spin);

	mcp_toggle_btn = memnew(Button);
	mcp_toggle_btn->set_text("Start HTTP MCP Server");
	mcp_toggle_btn->connect("pressed", callable_mp(this, &CyberSuiteDock::_on_mcp_toggle));
	vb->add_child(mcp_toggle_btn);

	HBoxContainer *action_row = memnew(HBoxContainer);
	vb->add_child(action_row);

	mcp_copy_cfg_btn = memnew(Button);
	mcp_copy_cfg_btn->set_text("Copy MCP JSON");
	mcp_copy_cfg_btn->set_h_size_flags(SIZE_EXPAND_FILL);
	mcp_copy_cfg_btn->connect("pressed", callable_mp(this, &CyberSuiteDock::_on_mcp_copy_config));
	action_row->add_child(mcp_copy_cfg_btn);

	mcp_refresh_btn = memnew(Button);
	mcp_refresh_btn->set_text("Refresh");
	mcp_refresh_btn->connect("pressed", callable_mp(this, &CyberSuiteDock::refresh_status).bind(1.0));
	action_row->add_child(mcp_refresh_btn);

	Label *log_lbl = memnew(Label);
	log_lbl->set_text("Recent Requests:");
	vb->add_child(log_lbl);

	mcp_log_view = memnew(TextEdit);
	mcp_log_view->set_editable(false);
	mcp_log_view->set_v_size_flags(SIZE_EXPAND_FILL);
	mcp_log_view->set_custom_minimum_size(Size2(0, 120));
	vb->add_child(mcp_log_view);
}

void CyberSuiteDock::_build_eos_tab() {
	ScrollContainer *scroll = memnew(ScrollContainer);
	scroll->set_name("EOS / EGS");
	scroll->set_horizontal_scroll_mode(ScrollContainer::SCROLL_MODE_DISABLED);
	tabs->add_child(scroll);

	VBoxContainer *vb = memnew(VBoxContainer);
	vb->set_h_size_flags(SIZE_EXPAND_FILL);
	scroll->add_child(vb);

	eos_status_label = memnew(Label);
	eos_status_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	eos_status_label->set_text("Backend: Uninitialized");
	vb->add_child(eos_status_label);

	auto make_field = [&](const String &p_label) -> LineEdit * {
		Label *lbl = memnew(Label);
		lbl->set_text(p_label);
		vb->add_child(lbl);
		LineEdit *le = memnew(LineEdit);
		le->set_h_size_flags(SIZE_EXPAND_FILL);
		vb->add_child(le);
		return le;
	};

	eos_product_id = make_field("Product ID:");
	eos_sandbox_id = make_field("Sandbox ID:");
	eos_deployment_id = make_field("Deployment ID:");
	eos_client_id = make_field("Client ID:");

	eos_mock_check = memnew(CheckBox);
	eos_mock_check->set_text("Enable Dev Mock Mode");
	vb->add_child(eos_mock_check);

	eos_save_btn = memnew(Button);
	eos_save_btn->set_text("Save EOS Settings");
	eos_save_btn->connect("pressed", callable_mp(this, &CyberSuiteDock::_on_eos_save));
	vb->add_child(eos_save_btn);

	eos_test_login_btn = memnew(Button);
	eos_test_login_btn->set_text("Test Login");
	eos_test_login_btn->connect("pressed", callable_mp(this, &CyberSuiteDock::_on_eos_test_login));
	vb->add_child(eos_test_login_btn);
}

void CyberSuiteDock::_build_discord_tab() {
	ScrollContainer *scroll = memnew(ScrollContainer);
	scroll->set_name("Discord");
	scroll->set_horizontal_scroll_mode(ScrollContainer::SCROLL_MODE_DISABLED);
	tabs->add_child(scroll);

	VBoxContainer *vb = memnew(VBoxContainer);
	vb->set_h_size_flags(SIZE_EXPAND_FILL);
	scroll->add_child(vb);

	discord_status_label = memnew(Label);
	discord_status_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	discord_status_label->set_text("Discord IPC: Disconnected");
	vb->add_child(discord_status_label);

	Label *app_lbl = memnew(Label);
	app_lbl->set_text("Application ID:");
	vb->add_child(app_lbl);
	discord_app_id = memnew(LineEdit);
	vb->add_child(discord_app_id);

	discord_auto_init = memnew(CheckBox);
	discord_auto_init->set_text("Auto Initialize on Game Launch");
	vb->add_child(discord_auto_init);

	Label *det_lbl = memnew(Label);
	det_lbl->set_text("Test Details:");
	vb->add_child(det_lbl);
	discord_details = memnew(LineEdit);
	discord_details->set_text("Testing Neon Arena");
	vb->add_child(discord_details);

	Label *st_lbl = memnew(Label);
	st_lbl->set_text("Test State:");
	vb->add_child(st_lbl);
	discord_state = memnew(LineEdit);
	discord_state->set_text("In Redot Editor");
	vb->add_child(discord_state);

	discord_connect_btn = memnew(Button);
	discord_connect_btn->set_text("Connect & Test Presence");
	discord_connect_btn->connect("pressed", callable_mp(this, &CyberSuiteDock::_on_discord_connect));
	vb->add_child(discord_connect_btn);

	discord_disconnect_btn = memnew(Button);
	discord_disconnect_btn->set_text("Disconnect");
	discord_disconnect_btn->connect("pressed", callable_mp(this, &CyberSuiteDock::_on_discord_disconnect));
	vb->add_child(discord_disconnect_btn);
}

void CyberSuiteDock::_build_mp_vr_tab() {
	VBoxContainer *vb = memnew(VBoxContainer);
	vb->set_name("MP & VR");
	tabs->add_child(vb);

	theme_apply_btn = memnew(Button);
	theme_apply_btn->set_text("Apply Cyber Neon Editor Theme");
	theme_apply_btn->connect("pressed", callable_mp(this, &CyberSuiteDock::_on_apply_cyber_theme));
	vb->add_child(theme_apply_btn);

	vr_configure_btn = memnew(Button);
	vr_configure_btn->set_text("Configure VR + Jolt 3D Defaults");
	vr_configure_btn->connect("pressed", callable_mp(this, &CyberSuiteDock::_on_configure_vr_jolt));
	vb->add_child(vr_configure_btn);

	vb->add_child(memnew(HSeparator));

	mp_status_label = memnew(Label);
	mp_status_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	mp_status_label->set_text("Multiplayer: Offline");
	vb->add_child(mp_status_label);

	mp_host_btn = memnew(Button);
	mp_host_btn->set_text("Quick Host Local Test");
	mp_host_btn->connect("pressed", callable_mp(this, &CyberSuiteDock::_on_mp_quick_host));
	vb->add_child(mp_host_btn);

	mp_stop_btn = memnew(Button);
	mp_stop_btn->set_text("Disconnect");
	mp_stop_btn->connect("pressed", callable_mp(this, &CyberSuiteDock::_on_mp_stop));
	vb->add_child(mp_stop_btn);
}

void CyberSuiteDock::_load_settings() {
	ProjectSettings *ps = ProjectSettings::get_singleton();
	if (!ps) {
		return;
	}
	if (ps->has_setting("eos/product_id")) {
		eos_product_id->set_text(String(ps->get_setting("eos/product_id")));
	}
	if (ps->has_setting("eos/sandbox_id")) {
		eos_sandbox_id->set_text(String(ps->get_setting("eos/sandbox_id")));
	}
	if (ps->has_setting("eos/deployment_id")) {
		eos_deployment_id->set_text(String(ps->get_setting("eos/deployment_id")));
	}
	if (ps->has_setting("eos/client_id")) {
		eos_client_id->set_text(String(ps->get_setting("eos/client_id")));
	}
	if (ps->has_setting("eos/dev_mock_mode")) {
		eos_mock_check->set_pressed(bool(ps->get_setting("eos/dev_mock_mode")));
	}
	if (ps->has_setting("discord_rpc/application_id")) {
		discord_app_id->set_text(String(ps->get_setting("discord_rpc/application_id")));
	}
	if (ps->has_setting("discord_rpc/auto_initialize")) {
		discord_auto_init->set_pressed(bool(ps->get_setting("discord_rpc/auto_initialize")));
	}
}

void CyberSuiteDock::_set_feedback(const String &p_msg) {
	if (feedback_label) {
		feedback_label->set_text(p_msg);
	}
}

void CyberSuiteDock::_on_mcp_toggle() {
#ifdef MODULE_MCP_ENABLED
	MCPHttpServer *srv = MCPHttpServer::get_singleton();
	if (!srv) {
		_set_feedback("MCPHttpServer singleton unavailable.");
		return;
	}
	if (srv->is_listening()) {
		srv->stop();
		_set_feedback("HTTP MCP server stopped.");
	} else {
		int p = static_cast<int>(mcp_port_spin->get_value());
		Error err = srv->start(p);
		if (err == OK) {
			_set_feedback("HTTP MCP listening on http://127.0.0.1:" + itos(p) + "/mcp");
		} else {
			_set_feedback("Failed to start HTTP MCP server (error " + itos(err) + ").");
		}
	}
	refresh_status(1.0);
#else
	_set_feedback("MCP module is disabled in this build.");
#endif
}

void CyberSuiteDock::_on_mcp_copy_config() {
#ifdef MODULE_MCP_ENABLED
	MCPHttpServer *srv = MCPHttpServer::get_singleton();
	if (srv && DisplayServer::get_singleton()) {
		DisplayServer::get_singleton()->clipboard_set(srv->get_client_config_json());
		_set_feedback("Copied MCP client JSON to clipboard.");
	}
#endif
}

void CyberSuiteDock::_on_eos_save() {
	ProjectSettings *ps = ProjectSettings::get_singleton();
	if (!ps) {
		return;
	}
	ps->set_setting("eos/product_id", eos_product_id->get_text().strip_edges());
	ps->set_setting("eos/sandbox_id", eos_sandbox_id->get_text().strip_edges());
	ps->set_setting("eos/deployment_id", eos_deployment_id->get_text().strip_edges());
	ps->set_setting("eos/client_id", eos_client_id->get_text().strip_edges());
	ps->set_setting("eos/dev_mock_mode", eos_mock_check->is_pressed());
	Error err = ps->save();
	_set_feedback(err == OK ? "Saved EOS settings to project.godot." : "Failed to save project.godot (error " + itos(err) + ").");
	refresh_status(1.0);
}

void CyberSuiteDock::_on_eos_test_login() {
#ifdef MODULE_EOS_BRIDGE_ENABLED
	EOSBridge *eos = EOSBridge::get_singleton();
	if (!eos) {
		_set_feedback("EOSBridge singleton unavailable.");
		return;
	}
	Error err = eos->initialize();
	if (err != OK) {
		_set_feedback("EOS init failed (error " + itos(err) + ").");
		return;
	}
	err = eos->login_auto();
	if (err == OK) {
		_set_feedback("EOS logged in as " + eos->get_local_display_name() + " (" + eos->get_backend_mode_name() + ").");
	} else {
		_set_feedback("EOS login failed (error " + itos(err) + ").");
	}
	refresh_status(1.0);
#else
	_set_feedback("EOSBridge module is disabled in this build.");
#endif
}

void CyberSuiteDock::_on_discord_connect() {
	ProjectSettings *ps = ProjectSettings::get_singleton();
	if (ps) {
		ps->set_setting("discord_rpc/application_id", discord_app_id->get_text().strip_edges());
		ps->set_setting("discord_rpc/auto_initialize", discord_auto_init->is_pressed());
		ps->save();
	}
#ifdef MODULE_DISCORD_RPC_ENABLED
	DiscordRPC *rpc = DiscordRPC::get_singleton();
	if (!rpc) {
		_set_feedback("DiscordRPC singleton unavailable.");
		return;
	}
	Error err = rpc->initialize(discord_app_id->get_text().strip_edges());
	if (err != OK) {
		_set_feedback("Discord IPC connect failed (is Discord running? err " + itos(err) + ").");
		return;
	}
	rpc->set_details(discord_details->get_text());
	rpc->set_state(discord_state->get_text());
	rpc->update_presence();
	_set_feedback("Discord IPC connected; sent test Rich Presence.");
	refresh_status(1.0);
#else
	_set_feedback("DiscordRPC module is disabled in this build.");
#endif
}

void CyberSuiteDock::_on_discord_disconnect() {
#ifdef MODULE_DISCORD_RPC_ENABLED
	DiscordRPC *rpc = DiscordRPC::get_singleton();
	if (rpc) {
		rpc->shutdown();
		_set_feedback("Discord IPC disconnected.");
	}
	refresh_status(1.0);
#endif
}

void CyberSuiteDock::_on_apply_cyber_theme() {
	EditorSettings *es = EditorSettings::get_singleton();
	if (!es) {
		return;
	}
	es->set_setting("interface/theme/preset", "Cyber Neon");
	EditorSettings::save();
	_set_feedback("Applied 'Cyber Neon' editor theme preset.");
}

void CyberSuiteDock::_on_configure_vr_jolt() {
	ProjectSettings *ps = ProjectSettings::get_singleton();
	if (!ps) {
		return;
	}
	ps->set_setting("xr/openxr/enabled", true);
	ps->set_setting("xr/shaders/enabled", true);
	ps->set_setting("physics/3d/physics_engine", "Jolt Physics");
	Error err = ps->save();
	_set_feedback(err == OK ? "Configured OpenXR + Jolt Physics 3D defaults." : "Failed to save VR defaults (error " + itos(err) + ").");
}

void CyberSuiteDock::_on_mp_quick_host() {
#ifdef MODULE_EASY_MULTIPLAYER_ENABLED
	EasyMultiplayer *mp = EasyMultiplayer::get_singleton();
	if (!mp) {
		_set_feedback("EasyMultiplayer singleton unavailable.");
		return;
	}
	Error err = mp->quick_host("Editor Test Arena", 8, 7777);
	if (err == OK) {
		_set_feedback("Hosting room " + mp->get_room_code() + " on port 7777.");
	} else {
		_set_feedback("Quick Host failed (error " + itos(err) + ").");
	}
	refresh_status(1.0);
#else
	_set_feedback("EasyMultiplayer module is disabled in this build.");
#endif
}

void CyberSuiteDock::_on_mp_stop() {
#ifdef MODULE_EASY_MULTIPLAYER_ENABLED
	EasyMultiplayer *mp = EasyMultiplayer::get_singleton();
	if (mp) {
		mp->quick_disconnect();
		_set_feedback("Multiplayer session stopped.");
	}
	refresh_status(1.0);
#endif
}

void CyberSuiteDock::refresh_status(double p_delta) {
	refresh_accum += p_delta;
	if (refresh_accum < 0.5) {
		return;
	}
	refresh_accum = 0.0;

#ifdef MODULE_MCP_ENABLED
	MCPHttpServer *srv = MCPHttpServer::get_singleton();
	if (srv && mcp_status_label && mcp_toggle_btn && mcp_log_view) {
		bool up = srv->is_listening();
		mcp_status_label->set_text(up
						? "HTTP MCP: Listening (:" + itos(srv->get_port()) + ", " + itos(srv->get_requests_handled()) + " reqs)"
						: "HTTP MCP: Stopped");
		mcp_toggle_btn->set_text(up ? "Stop HTTP MCP Server" : "Start HTTP MCP Server");
		PackedStringArray logs = srv->get_recent_logs();
		String joined;
		for (int i = 0; i < logs.size(); i++) {
			joined += logs[i] + "\n";
		}
		if (mcp_log_view->get_text() != joined) {
			mcp_log_view->set_text(joined);
		}
	}
#endif

#ifdef MODULE_EOS_BRIDGE_ENABLED
	EOSBridge *eos = EOSBridge::get_singleton();
	if (eos && eos_status_label) {
		String s = "Backend: " + eos->get_backend_mode_name();
		s += eos->is_logged_in() ? " | User: " + eos->get_local_display_name() : " | Logged out";
		eos_status_label->set_text(s);
	}
#endif

#ifdef MODULE_DISCORD_RPC_ENABLED
	DiscordRPC *rpc = DiscordRPC::get_singleton();
	if (rpc && discord_status_label) {
		discord_status_label->set_text(rpc->is_discord_connected() ? "Discord IPC: Connected" : "Discord IPC: Disconnected");
	}
#endif

#ifdef MODULE_EASY_MULTIPLAYER_ENABLED
	EasyMultiplayer *mp = EasyMultiplayer::get_singleton();
	if (mp && mp_status_label) {
		if (mp->is_online()) {
			mp_status_label->set_text("Multiplayer: Online | Room " + mp->get_room_code() + " | Peers: " + itos(mp->get_peer_count()));
		} else {
			mp_status_label->set_text("Multiplayer: Offline");
		}
	}
#endif
}

#endif // TOOLS_ENABLED
