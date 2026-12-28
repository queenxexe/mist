#subpass 1
#cullmode off
#depthtest false
#type vertex
#version 460 core

void main() {
	vec2 positions[3] = vec2[](
		vec2(-1.0, -1.0),
		vec2( 3.0, -1.0),
		vec2(-1.0,  3.0)
	);

	gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
}

#type fragment
#version 460 core
#include engine/depthData.glsl

layout(location = 0) out vec4 color;

void main() {
	float d = subpassLoad(depthInput).r;
	d = pow(d, 50.0);
	d = 1.0 - d;
	color = vec4(d, d, d, 1);
}