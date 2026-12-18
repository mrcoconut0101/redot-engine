extends CharacterBody3D
class_name DualModeParkourRig

## Unified VR (OpenXR) and PC (FPS) parkour shooter controller with Cyber Hook-style
## grapple momentum, wall-running, and EasyMultiplayer transform/pose RPC sync.

@export var move_speed: float = 11.5
@export var jump_velocity: float = 8.5
@export var mouse_sensitivity: float = 0.0022
@export var grapple_range: float = 55.0
@export var grapple_pull_accel: float = 34.0
@export var wallrun_gravity_scale: float = 0.22
@export var network_sync_rate_hz: float = 20.0

@export var xr_origin: XROrigin3D
@export var xr_camera: XRCamera3D
@export var left_hand: XRController3D
@export var right_hand: XRController3D
@export var pc_camera: Camera3D
@export var grapple_ray: RayCast3D

var is_vr_mode: bool = false
var is_grappling: bool = false
var grapple_anchor: Vector3 = Vector3.ZERO
var _sync_timer: float = 0.0


func _ready() -> void:
	var xr := XRServer.find_interface("OpenXR")
	if xr and xr.is_initialized():
		is_vr_mode = true
		get_viewport().use_xr = true
	else:
		is_vr_mode = false
		if pc_camera:
			pc_camera.current = true
		Input.mouse_mode = Input.MOUSE_MODE_CAPTURED

	if Engine.has_singleton("EasyMultiplayer") and is_multiplayer_authority():
		EasyMultiplayer.set_local_player_profile(name, is_vr_mode)


func _unhandled_input(event: InputEvent) -> void:
	if not is_multiplayer_authority() or is_vr_mode:
		return
	if event is InputEventMouseMotion and pc_camera:
		rotate_y(-event.relative.x * mouse_sensitivity)
		pc_camera.rotation.x = clampf(pc_camera.rotation.x - event.relative.y * mouse_sensitivity, -1.45, 1.45)
	elif event.is_action_pressed("ui_cancel"):
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if Input.mouse_mode == Input.MOUSE_MODE_CAPTURED else Input.MOUSE_MODE_CAPTURED


func _physics_process(delta: float) -> void:
	if not is_multiplayer_authority():
		return

	var input_dir := Input.get_vector("move_left", "move_right", "move_forward", "move_back")
	var basis_ref := xr_camera.global_transform.basis if (is_vr_mode and xr_camera) else global_transform.basis
	var forward := -basis_ref.z
	forward.y = 0.0
	forward = forward.normalized()
	var right := basis_ref.x
	right.y = 0.0
	right = right.normalized()
	var wish_dir := (right * input_dir.x - forward * input_dir.y).normalized()

	var on_wall := is_on_wall() and not is_on_floor()
	var grav := get_gravity().y * (wallrun_gravity_scale if on_wall else 1.0)
	if not is_on_floor():
		velocity.y += grav * delta

	if Input.is_action_just_pressed("jump") and (is_on_floor() or on_wall):
		velocity.y = jump_velocity
		if on_wall:
			velocity += get_wall_normal() * 7.5

	if Input.is_action_pressed("grapple"):
		if not is_grappling:
			_try_start_grapple()
		if is_grappling:
			var to_anchor := (grapple_anchor - global_position).normalized()
			velocity += to_anchor * grapple_pull_accel * delta
	else:
		is_grappling = false

	if not is_grappling:
		var accel := 12.0 if is_on_floor() else 4.2
		velocity.x = move_toward(velocity.x, wish_dir.x * move_speed, accel * delta * move_speed * 0.25)
		velocity.z = move_toward(velocity.z, wish_dir.z * move_speed, accel * delta * move_speed * 0.25)

	move_and_slide()

	_sync_timer += delta
	if multiplayer.has_multiplayer_peer() and _sync_timer >= (1.0 / maxf(network_sync_rate_hz, 1.0)):
		_sync_timer = 0.0
		var l_xform := left_hand.global_transform if left_hand else Transform3D.IDENTITY
		var r_xform := right_hand.global_transform if right_hand else Transform3D.IDENTITY
		rpc("_sync_pose", global_transform, is_vr_mode, l_xform, r_xform)


func _try_start_grapple() -> void:
	if grapple_ray == null:
		return
	grapple_ray.target_position = Vector3(0, 0, -grapple_range)
	grapple_ray.force_raycast_update()
	if grapple_ray.is_colliding():
		grapple_anchor = grapple_ray.get_collision_point()
		is_grappling = true


@rpc("unreliable_ordered")
func _sync_pose(body_xform: Transform3D, remote_vr: bool, l_hand: Transform3D, r_hand: Transform3D) -> void:
	global_transform = global_transform.interpolate_with(body_xform, 0.35)
	if remote_vr:
		if left_hand:
			left_hand.global_transform = l_hand
		if right_hand:
			right_hand.global_transform = r_hand
