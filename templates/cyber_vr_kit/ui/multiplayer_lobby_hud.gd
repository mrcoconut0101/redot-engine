extends PanelContainer
class_name MultiplayerLobbyHUD

## Drop-in VR/PC multiplayer lobby UI wired directly to EasyMultiplayer, EOSBridge, and DiscordRPC.

@export var default_port: int = 7777
@export var max_players: int = 8

var name_input: LineEdit
var vr_toggle: CheckBox
var code_input: LineEdit
var status_label: Label
var roster_list: ItemList


func _ready() -> void:
	_build_ui()
	if Engine.has_singleton("EasyMultiplayer"):
		EasyMultiplayer.session_started.connect(_on_session_started)
		EasyMultiplayer.session_ended.connect(_refresh_roster)
		EasyMultiplayer.player_joined.connect(func(_id, _p): _refresh_roster())
		EasyMultiplayer.player_left.connect(func(_id): _refresh_roster())
		EasyMultiplayer.connection_failed.connect(func(r): status_label.text = "Failed: " + r)
	_refresh_roster()


func _build_ui() -> void:
	var vb := VBoxContainer.new()
	add_child(vb)

	var title := Label.new()
	title.text = "CYBER ARENA // MULTIPLAYER"
	vb.add_child(title)

	name_input = LineEdit.new()
	name_input.placeholder_text = "Callsign"
	name_input.text = "Runner"
	vb.add_child(name_input)

	vr_toggle = CheckBox.new()
	vr_toggle.text = "VR Mode Enabled"
	var xr := XRServer.primary_interface
	vr_toggle.button_pressed = xr != null and xr.is_initialized()
	vb.add_child(vr_toggle)

	var host_btn := Button.new()
	host_btn.text = "QUICK HOST ARENA"
	host_btn.pressed.connect(_on_host_pressed)
	vb.add_child(host_btn)

	var join_row := HBoxContainer.new()
	vb.add_child(join_row)
	code_input = LineEdit.new()
	code_input.placeholder_text = "Room Code or IP (127.0.0.1)"
	code_input.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	join_row.add_child(code_input)

	var join_btn := Button.new()
	join_btn.text = "JOIN"
	join_btn.pressed.connect(_on_join_pressed)
	join_row.add_child(join_btn)

	var leave_btn := Button.new()
	leave_btn.text = "DISCONNECT"
	leave_btn.pressed.connect(_on_leave_pressed)
	vb.add_child(leave_btn)

	status_label = Label.new()
	status_label.text = "Offline"
	vb.add_child(status_label)

	roster_list = ItemList.new()
	roster_list.custom_minimum_size = Vector2(0, 120)
	vb.add_child(roster_list)


func _apply_profile() -> void:
	if Engine.has_singleton("EasyMultiplayer"):
		EasyMultiplayer.set_local_player_profile(name_input.text.strip_edges(), vr_toggle.button_pressed)


func _on_host_pressed() -> void:
	_apply_profile()
	if Engine.has_singleton("EOSBridge") and not EOSBridge.is_logged_in():
		EOSBridge.login_auto()
	if Engine.has_singleton("EasyMultiplayer"):
		var err := EasyMultiplayer.quick_host("Cyber Arena", max_players, default_port)
		if err != OK:
			status_label.text = "Host error: %d" % err


func _on_join_pressed() -> void:
	_apply_profile()
	if Engine.has_singleton("EasyMultiplayer"):
		var target := code_input.text.strip_edges()
		var err := EasyMultiplayer.quick_join(target, default_port)
		if err != OK:
			status_label.text = "Join error: %d" % err


func _on_leave_pressed() -> void:
	if Engine.has_singleton("EasyMultiplayer"):
		EasyMultiplayer.quick_disconnect()


func _on_session_started(is_host: bool, room_code: String) -> void:
	status_label.text = "%s | Room: %s" % ["HOSTING" if is_host else "CONNECTED", room_code]
	if Engine.has_singleton("DiscordRPC") and DiscordRPC.is_discord_connected():
		DiscordRPC.details = "Cyber Arena Parkour"
		DiscordRPC.state = "Room %s" % room_code
		DiscordRPC.update_presence()
	_refresh_roster()


func _refresh_roster() -> void:
	if roster_list == null:
		return
	roster_list.clear()
	if not Engine.has_singleton("EasyMultiplayer") or not EasyMultiplayer.is_online():
		status_label.text = "Offline"
		return
	for info in EasyMultiplayer.get_all_peers_info():
		var badge := "[VR]" if info.get("is_vr", false) else "[PC]"
		roster_list.add_item("%s %s" % [badge, info.get("display_name", "Player")])
