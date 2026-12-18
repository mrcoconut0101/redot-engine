/**************************************************************************/
/*  mcp_http_server.h                                                     */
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

#include "mcp_protocol.h"

#include "core/io/stream_peer_tcp.h"
#include "core/io/tcp_server.h"
#include "core/object/class_db.h"
#include "core/object/object.h"
#include "core/templates/vector.h"
#include "core/variant/typed_array.h"

class MCPHttpServer : public Object {
	GDCLASS(MCPHttpServer, Object);

private:
	static constexpr int MAX_LOG_ENTRIES = 50;

	struct ClientConn {
		Ref<StreamPeerTCP> peer;
		Vector<uint8_t> buffer;
	};

	static MCPHttpServer *singleton;

	Ref<TCPServer> server;
	Vector<ClientConn> clients;
	MCPProtocol *protocol = nullptr;

	bool listening = false;
	int port = 6570;
	String bind_host = "127.0.0.1";
	int requests_handled = 0;
	PackedStringArray recent_logs;

	void _log_event(const String &p_method, const String &p_summary);
	bool _try_handle_client(ClientConn &p_client);
	void _send_http_response(const Ref<StreamPeerTCP> &p_peer, int p_status_code, const String &p_status_text, const String &p_content_type, const String &p_body);

protected:
	static void _bind_methods();

public:
	static MCPHttpServer *get_singleton() { return singleton; }

	Error start(int p_port = 6570, const String &p_bind_host = "127.0.0.1");
	void stop();
	void poll();

	bool is_listening() const { return listening; }
	int get_port() const { return port; }
	int get_requests_handled() const { return requests_handled; }
	PackedStringArray get_recent_logs() const { return recent_logs; }
	String get_client_config_json() const;

	MCPHttpServer();
	~MCPHttpServer();
};
