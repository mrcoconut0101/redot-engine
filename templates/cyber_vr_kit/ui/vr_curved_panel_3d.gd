extends Node3D
class_name VRCurvedPanel3D

## Diegetic VR UI panel rendering a 2D SubViewport onto a 3D mesh surface.
## Supports RayCast3D laser pointer UV hit forwarding and automatic 2D HUD fallback on PC.

@export var panel_size: Vector2 = Vector2(1.8, 1.0)
@export var viewport_size: Vector2i = Vector2i(1280, 720)
@export var auto_flat_fallback: bool = true
@export var pointer_ray: RayCast3D

@onready var sub_viewport: SubViewport = _ensure_viewport()
@onready var screen_mesh: MeshInstance3D = _ensure_screen_mesh()
@onready var hit_body: StaticBody3D = _ensure_collider()

var _last_uv: Vector2 = Vector2.ZERO
var _is_pressed: bool = false


func _ready() -> void:
	var xr := XRServer.primary_interface
	var vr_active := xr != null and xr.is_initialized()
	if not vr_active and auto_flat_fallback:
		visible = false
		sub_viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS
		return
	sub_viewport.render_target_update_mode = SubViewport.UPDATE_WHEN_VISIBLE


func set_ui_scene(ui_node: Control) -> void:
	for child in sub_viewport.get_children():
		child.queue_free()
	sub_viewport.add_child(ui_node)


func forward_pointer_hit(world_pos: Vector3, pressed: bool) -> void:
	var local_pos := to_local(world_pos)
	var u := clampf((local_pos.x / panel_size.x) + 0.5, 0.0, 1.0)
	var v := clampf(0.5 - (local_pos.y / panel_size.y), 0.0, 1.0)
	var vp_pos := Vector2(u * viewport_size.x, v * viewport_size.y)

	var motion := InputEventMouseMotion.new()
	motion.position = vp_pos
	motion.global_position = vp_pos
	motion.relative = vp_pos - _last_uv
	sub_viewport.push_input(motion)
	_last_uv = vp_pos

	if pressed != _is_pressed:
		var btn := InputEventMouseButton.new()
		btn.button_index = MOUSE_BUTTON_LEFT
		btn.pressed = pressed
		btn.position = vp_pos
		btn.global_position = vp_pos
		sub_viewport.push_input(btn)
		_is_pressed = pressed


func _physics_process(_delta: float) -> void:
	if pointer_ray == null or not pointer_ray.is_colliding():
		return
	if pointer_ray.get_collider() == hit_body:
		var triggered := Input.is_action_pressed("ui_accept")
		forward_pointer_hit(pointer_ray.get_collision_point(), triggered)


func _ensure_viewport() -> SubViewport:
	var existing := get_node_or_null("SubViewport") as SubViewport
	if existing:
		return existing
	var vp := SubViewport.new()
	vp.name = "SubViewport"
	vp.size = viewport_size
	vp.transparent_bg = true
	vp.gui_embed_subwindows = true
	add_child(vp)
	return vp


func _ensure_screen_mesh() -> MeshInstance3D:
	var existing := get_node_or_null("ScreenMesh") as MeshInstance3D
	if existing:
		return existing
	var mi := MeshInstance3D.new()
	mi.name = "ScreenMesh"
	var quad := QuadMesh.new()
	quad.size = panel_size
	mi.mesh = quad
	var mat := StandardMaterial3D.new()
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	mat.cull_mode = BaseMaterial3D.CULL_DISABLED
	mat.albedo_texture = sub_viewport.get_texture()
	mi.material_override = mat
	add_child(mi)
	return mi


func _ensure_collider() -> StaticBody3D:
	var existing := get_node_or_null("HitBody") as StaticBody3D
	if existing:
		return existing
	var sb := StaticBody3D.new()
	sb.name = "HitBody"
	var cs := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = Vector3(panel_size.x, panel_size.y, 0.04)
	cs.shape = box
	sb.add_child(cs)
	add_child(sb)
	return sb
