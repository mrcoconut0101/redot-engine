shader_type canvas_item;

uniform vec4 bg_color : source_color = vec4(0.03, 0.05, 0.11, 0.78);
uniform vec4 edge_color_primary : source_color = vec4(0.0, 0.90, 1.0, 1.0);
uniform vec4 edge_color_secondary : source_color = vec4(1.0, 0.16, 0.68, 1.0);
uniform float border_thickness : hint_range(0.002, 0.08) = 0.014;
uniform float glow_intensity : hint_range(0.0, 3.0) = 1.25;
uniform float scanline_strength : hint_range(0.0, 0.3) = 0.08;
uniform float pulse_speed : hint_range(0.0, 6.0) = 1.4;

void fragment() {
	vec2 uv = UV;
	float edge_x = min(uv.x, 1.0 - uv.x);
	float edge_y = min(uv.y, 1.0 - uv.y);
	float edge_dist = min(edge_x, edge_y);

	float border_mask = 1.0 - smoothstep(border_thickness * 0.6, border_thickness * 1.4, edge_dist);
	float inner_glow = exp(-edge_dist * 26.0) * 0.45 * glow_intensity;

	float gradient_mix = clamp(uv.x * 0.65 + uv.y * 0.35 + sin(TIME * pulse_speed) * 0.15, 0.0, 1.0);
	vec4 edge_col = mix(edge_color_primary, edge_color_secondary, gradient_mix);

	float scanline = sin(uv.y * 220.0 + TIME * 4.0) * 0.5 + 0.5;
	vec3 panel_rgb = bg_color.rgb * (1.0 - scanline * scanline_strength);

	vec3 final_rgb = panel_rgb + edge_col.rgb * (border_mask * glow_intensity + inner_glow);
	float corner_bevel = smoothstep(0.0, 0.025, uv.x + uv.y) * smoothstep(0.0, 0.025, (1.0 - uv.x) + (1.0 - uv.y));
	float alpha = clamp(bg_color.a + border_mask * 0.65 + inner_glow * 0.35, 0.0, 1.0) * corner_bevel;

	COLOR = vec4(final_rgb, alpha);
}
