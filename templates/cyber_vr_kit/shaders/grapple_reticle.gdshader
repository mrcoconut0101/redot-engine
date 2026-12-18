shader_type canvas_item;

uniform float lock_strength : hint_range(0.0, 1.0) = 0.0;
uniform float charge_ratio : hint_range(0.0, 1.0) = 1.0;
uniform vec4 idle_color : source_color = vec4(0.0, 0.92, 1.0, 0.85);
uniform vec4 lock_color : source_color = vec4(1.0, 0.2, 0.65, 1.0);

void fragment() {
	vec2 p = UV - vec2(0.5);
	float d = length(p);
	float angle = atan(p.y, p.x);

	float outer_r = mix(0.34, 0.22, lock_strength);
	float ring = 1.0 - smoothstep(0.015, 0.032, abs(d - outer_r));

	float arc_norm = (angle + PI) / TAU;
	float charge_mask = step(arc_norm, charge_ratio);
	float center_dot = 1.0 - smoothstep(0.035, 0.055, d);

	float rot = angle + TIME * (1.2 + lock_strength * 4.5);
	float tick = step(0.92, abs(cos(rot * 2.0))) * (1.0 - smoothstep(0.02, 0.045, abs(d - (outer_r + 0.075))));

	vec4 col = mix(idle_color, lock_color, lock_strength);
	float alpha = clamp(ring * charge_mask + center_dot + tick * lock_strength, 0.0, 1.0) * col.a;
	COLOR = vec4(col.rgb, alpha);
}
