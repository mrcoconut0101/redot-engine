shader_type canvas_item;

uniform float speed_ratio : hint_range(0.0, 1.0) = 0.0;
uniform vec4 line_color : source_color = vec4(0.15, 0.94, 1.0, 0.85);
uniform float density : hint_range(8.0, 80.0) = 42.0;

float hash11(float p) {
	p = fract(p * 0.1031);
	p *= p + 33.33;
	p *= p + p;
	return fract(p);
}

void fragment() {
	vec2 centered = UV - vec2(0.5);
	float radius = length(centered);
	float angle = atan(centered.y, centered.x);

	float spoke = floor((angle + PI) / (TAU / density));
	float seed = hash11(spoke);
	float streak = abs(sin((angle + seed * 10.0) * density * 0.5));
	streak = pow(streak, 18.0);

	float pulse = fract(radius * 2.4 - TIME * (4.0 + speed_ratio * 8.0) + seed);
	float radial_mask = smoothstep(0.28 - speed_ratio * 0.08, 0.68, radius);
	float alpha = streak * smoothstep(0.35, 0.95, pulse) * radial_mask * speed_ratio * line_color.a;

	COLOR = vec4(line_color.rgb, alpha);
}
