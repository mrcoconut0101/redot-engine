/**************************************************************************/
/*  cyber_suite_plugin.cpp                                                */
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

#include "cyber_suite_plugin.h"

#ifdef TOOLS_ENABLED

#include "cyber_suite_dock.h"
#include "modules/modules_enabled.gen.h"

#ifdef MODULE_MCP_ENABLED
#include "modules/mcp/mcp_http_server.h"
#endif

#ifdef MODULE_DISCORD_RPC_ENABLED
#include "modules/discord_rpc/discord_rpc.h"
#endif

CyberSuitePlugin::CyberSuitePlugin() {
}

CyberSuitePlugin::~CyberSuitePlugin() {
}

void CyberSuitePlugin::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (!dock) {
				dock = memnew(CyberSuiteDock);
				add_dock(dock);
			}
			set_process(true);
		} break;
		case NOTIFICATION_EXIT_TREE: {
			set_process(false);
			if (dock) {
				remove_dock(dock);
				memdelete(dock);
				dock = nullptr;
			}
		} break;
		case NOTIFICATION_PROCESS: {
#ifdef MODULE_MCP_ENABLED
			if (MCPHttpServer::get_singleton()) {
				MCPHttpServer::get_singleton()->poll();
			}
#endif
#ifdef MODULE_DISCORD_RPC_ENABLED
			if (DiscordRPC::get_singleton()) {
				DiscordRPC::get_singleton()->poll();
			}
#endif
			if (dock) {
				dock->refresh_status(get_process_delta_time());
			}
		} break;
	}
}

#endif // TOOLS_ENABLED
