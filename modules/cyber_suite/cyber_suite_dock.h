/**************************************************************************/
/*  cyber_suite_dock.h                                                    */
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

#ifdef TOOLS_ENABLED

#include "core/input/shortcut.h"
#include "core/io/config_file.h"
#include "editor/docks/editor_dock.h"

class Button;
class CheckBox;
class Label;
class LineEdit;
class SpinBox;
class TabContainer;
class TextEdit;

class CyberSuiteDock : public EditorDock {
	GDCLASS(CyberSuiteDock, EditorDock);

private:
	TabContainer *tabs = nullptr;

	// MCP tab.
	Label *mcp_status_label = nullptr;
	SpinBox *mcp_port_spin = nullptr;
	Button *mcp_toggle_btn = nullptr;
	Button *mcp_copy_cfg_btn = nullptr;
	Button *mcp_refresh_btn = nullptr;
	TextEdit *mcp_log_view = nullptr;

	// EOS tab.
	Label *eos_status_label = nullptr;
	LineEdit *eos_product_id = nullptr;
	LineEdit *eos_sandbox_id = nullptr;
	LineEdit *eos_deployment_id = nullptr;
	LineEdit *eos_client_id = nullptr;
	CheckBox *eos_mock_check = nullptr;
	Button *eos_save_btn = nullptr;
	Button *eos_test_login_btn = nullptr;

	// Discord tab.
	Label *discord_status_label = nullptr;
	LineEdit *discord_app_id = nullptr;
	CheckBox *discord_auto_init = nullptr;
	LineEdit *discord_details = nullptr;
	LineEdit *discord_state = nullptr;
	Button *discord_connect_btn = nullptr;
	Button *discord_disconnect_btn = nullptr;

	// MP & VR tab.
	Label *mp_status_label = nullptr;
	Button *theme_apply_btn = nullptr;
	Button *vr_configure_btn = nullptr;
	Button *mp_host_btn = nullptr;
	Button *mp_stop_btn = nullptr;
	Label *feedback_label = nullptr;

	double refresh_accum = 0.0;

	void _build_mcp_tab();
	void _build_eos_tab();
	void _build_discord_tab();
	void _build_mp_vr_tab();

	void _on_mcp_toggle();
	void _on_mcp_copy_config();
	void _on_eos_save();
	void _on_eos_test_login();
	void _on_discord_connect();
	void _on_discord_disconnect();
	void _on_apply_cyber_theme();
	void _on_configure_vr_jolt();
	void _on_mp_quick_host();
	void _on_mp_stop();

	void _load_settings();
	void _set_feedback(const String &p_msg);

protected:
	static void _bind_methods();

public:
	void refresh_status(double p_delta = 0.0);

	CyberSuiteDock();
};

#endif // TOOLS_ENABLED
