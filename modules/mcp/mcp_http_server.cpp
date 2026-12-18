/**************************************************************************/
/*  mcp_http_server.cpp                                                   */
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

#include "mcp_http_server.h"

#include "core/io/json.h"
#include "core/os/time.h"

#include <cstring>

MCPHttpServer *MCPHttpServer::singleton = nullptr;

MCPHttpServer::MCPHttpServer() {
	singleton = this;
	server.instantiate();
	protocol = memnew(MCPProtocol);
}

MCPHttpServer::~MCPHttpServer() {
	stop();
	if (protocol) {
		memdelete(protocol);
		protocol = nullptr;
	}
	singleton = nullptr;
}

void MCPHttpServer::_bind_methods() {
	ClassDB::bind_method(D_METHOD("start", "port", "bind_host"), &MCPHttpServer::start, DEFVAL(6570), DEFVAL("127.0.0.1"));
	ClassDB::bind_method(D_METHOD("stop"), &MCPHttpServer::stop);
	ClassDB::bind_method(D_METHOD("poll"), &MCPHttpServer::poll);

	ClassDB::bind_method(D_METHOD("is_listening"), &MCPHttpServer::is_listening);
	ClassDB::bind_method(D_METHOD("get_port"), &MCPHttpServer::get_port);
	ClassDB::bind_method(D_METHOD("get_requests_handled"), &MCPHttpServer::get_requests_handled);
	ClassDB::bind_method(D_METHOD("get_recent_logs"), &MCPHttpServer::get_recent_logs);
	ClassDB::bind_method(D_METHOD("get_client_config_json"), &MCPHttpServer::get_client_config_json);

	ADD_SIGNAL(MethodInfo("server_started", PropertyInfo(Variant::INT, "port")));
	ADD_SIGNAL(MethodInfo("server_stopped"));
	ADD_SIGNAL(MethodInfo("request_handled", PropertyInfo(Variant::STRING, "method"), PropertyInfo(Variant::STRING, "summary")));
}

void MCPHttpServer::_log_event(const String &p_method, const String &p_summary) {
	String stamp = Time::get_singleton() ? Time::get_singleton()->get_time_string_from_system() : String("00:00:00");
	String entry = "[" + stamp + "] " + p_method + " — " + p_summary;
	recent_logs.push_back(entry);
	if (recent_logs.size() > MAX_LOG_ENTRIES) {
		recent_logs.remove_at(0);
	}
	emit_signal(SNAME("request_handled"), p_method, p_summary);
}

Error MCPHttpServer::start(int p_port, const String &p_bind_host) {
	stop();
	ERR_FAIL_COND_V_MSG(p_port < 1 || p_port > 65535, ERR_INVALID_PARAMETER, "MCPHttpServer: Port must be between 1 and 65535.");

	String host = p_bind_host.strip_edges();
	if (host.is_empty()) {
		host = "127.0.0.1";
	}
	Error err = server->listen(static_cast<uint16_t>(p_port), IPAddress(host));
	if (err != OK) {
		return err;
	}

	listening = true;
	port = p_port;
	bind_host = host;
	_log_event("START", "Listening on http://" + bind_host + ":" + itos(port) + "/mcp");
	emit_signal(SNAME("server_started"), port);
	return OK;
}

void MCPHttpServer::stop() {
	bool was_listening = listening;
	for (int i = 0; i < clients.size(); i++) {
		if (clients[i].peer.is_valid()) {
			clients[i].peer->disconnect_from_host();
		}
	}
	clients.clear();
	if (server.is_valid() && server->is_listening()) {
		server->stop();
	}
	listening = false;
	if (was_listening) {
		_log_event("STOP", "HTTP MCP server stopped");
		emit_signal(SNAME("server_stopped"));
	}
}

void MCPHttpServer::_send_http_response(const Ref<StreamPeerTCP> &p_peer, int p_status_code, const String &p_status_text, const String &p_content_type, const String &p_body) {
	if (p_peer.is_null()) {
		return;
	}
	CharString body_utf8 = p_body.utf8();
	String headers = "HTTP/1.1 " + itos(p_status_code) + " " + p_status_text + "\r\n";
	headers += "Content-Type: " + p_content_type + "\r\n";
	headers += "Content-Length: " + itos(body_utf8.length()) + "\r\n";
	headers += "Access-Control-Allow-Origin: *\r\n";
	headers += "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
	headers += "Access-Control-Allow-Headers: Content-Type, Mcp-Session-Id\r\n";
	headers += "Connection: close\r\n\r\n";

	CharString header_utf8 = headers.utf8();
	p_peer->put_data(reinterpret_cast<const uint8_t *>(header_utf8.get_data()), header_utf8.length());
	if (body_utf8.length() > 0) {
		p_peer->put_data(reinterpret_cast<const uint8_t *>(body_utf8.get_data()), body_utf8.length());
	}
}

bool MCPHttpServer::_try_handle_client(ClientConn &p_client) {
	if (p_client.peer.is_null()) {
		return true;
	}
	p_client.peer->poll();
	StreamPeerTCP::Status st = p_client.peer->get_status();
	if (st == StreamPeerTCP::STATUS_NONE || st == StreamPeerTCP::STATUS_ERROR) {
		return true;
	}

	int avail = p_client.peer->get_available_bytes();
	if (avail > 0) {
		Vector<uint8_t> chunk;
		chunk.resize(avail);
		int received = 0;
		Error err = p_client.peer->get_partial_data(chunk.ptrw(), avail, received);
		if (err == OK && received > 0) {
			int64_t old_len = p_client.buffer.size();
			p_client.buffer.resize(old_len + received);
			memcpy(p_client.buffer.ptrw() + old_len, chunk.ptr(), static_cast<size_t>(received));
		}
	}

	if (p_client.buffer.is_empty()) {
		return false;
	}

	// Find end of HTTP headers ("\r\n\r\n").
	const uint8_t *raw = p_client.buffer.ptr();
	int64_t buf_len = p_client.buffer.size();
	int64_t header_end = -1;
	for (int64_t i = 0; i + 3 < buf_len; i++) {
		if (raw[i] == '\r' && raw[i + 1] == '\n' && raw[i + 2] == '\r' && raw[i + 3] == '\n') {
			header_end = i;
			break;
		}
	}
	if (header_end < 0) {
		// Safety cap: drop malformed oversized headers (>64 KB).
		return buf_len > 65536;
	}

	String header_text;
	header_text.append_utf8(reinterpret_cast<const char *>(raw), static_cast<int>(header_end));
	Vector<String> lines = header_text.split("\r\n");
	if (lines.is_empty()) {
		_send_http_response(p_client.peer, 400, "Bad Request", "application/json", "{\"error\":\"Empty HTTP request\"}");
		p_client.peer->disconnect_from_host();
		return true;
	}

	Vector<String> req_parts = lines[0].split(" ");
	if (req_parts.size() < 2) {
		_send_http_response(p_client.peer, 400, "Bad Request", "application/json", "{\"error\":\"Malformed request line\"}");
		p_client.peer->disconnect_from_host();
		return true;
	}
	String method = req_parts[0].strip_edges().to_upper();
	String path = req_parts[1].strip_edges();

	int content_length = 0;
	for (int i = 1; i < lines.size(); i++) {
		int colon = lines[i].find(":");
		if (colon > 0) {
			String name = lines[i].substr(0, colon).strip_edges().to_lower();
			if (name == "content-length") {
				content_length = lines[i].substr(colon + 1).strip_edges().to_int();
			}
		}
	}

	int64_t body_offset = header_end + 4;
	if (content_length < 0) {
		content_length = 0;
	}
	if (buf_len - body_offset < content_length) {
		// Wait for the rest of the body.
		return false;
	}

	if (method == "OPTIONS") {
		_send_http_response(p_client.peer, 204, "No Content", "text/plain", String());
		p_client.peer->disconnect_from_host();
		return true;
	}

	if (method == "GET" && (path == "/health" || path == "/")) {
		Dictionary health;
		health["status"] = "ok";
		health["engine"] = "Redot Cyber VR Edition";
		health["port"] = port;
		health["requests_handled"] = requests_handled;
		_send_http_response(p_client.peer, 200, "OK", "application/json", JSON::stringify(health));
		p_client.peer->disconnect_from_host();
		return true;
	}

	if (method == "POST" && (path == "/mcp" || path == "/")) {
		String body;
		if (content_length > 0) {
			body.append_utf8(reinterpret_cast<const char *>(raw + body_offset), content_length);
		}
		String rpc_method = "jsonrpc";
		Variant parsed = JSON::parse_string(body);
		if (parsed.get_type() == Variant::DICTIONARY) {
			Dictionary req = parsed;
			rpc_method = String(req.get("method", "unknown"));
		}

		String response = protocol->process_string(body);
		requests_handled++;
		_log_event("POST " + path, rpc_method);

		if (response.is_empty()) {
			_send_http_response(p_client.peer, 202, "Accepted", "application/json", String());
		} else {
			_send_http_response(p_client.peer, 200, "OK", "application/json", response);
		}
		p_client.peer->disconnect_from_host();
		return true;
	}

	_send_http_response(p_client.peer, 404, "Not Found", "application/json", "{\"error\":\"Not found. Use POST /mcp or GET /health.\"}");
	p_client.peer->disconnect_from_host();
	return true;
}

void MCPHttpServer::poll() {
	if (!listening || server.is_null()) {
		return;
	}

	while (server->is_connection_available()) {
		Ref<StreamPeerTCP> peer = server->take_connection();
		if (peer.is_valid()) {
			ClientConn conn;
			conn.peer = peer;
			clients.push_back(conn);
		}
	}

	for (int i = clients.size() - 1; i >= 0; i--) {
		if (_try_handle_client(clients.write[i])) {
			clients.remove_at(i);
		}
	}
}

String MCPHttpServer::get_client_config_json() const {
	Dictionary server_cfg;
	server_cfg["type"] = "http";
	server_cfg["url"] = "http://" + bind_host + ":" + itos(port) + "/mcp";

	Dictionary servers;
	servers["redot-cyber-vr"] = server_cfg;

	Dictionary root;
	root["mcpServers"] = servers;
	return JSON::stringify(root, "  ");
}
