#type vertex
#version 460 core
#include engine/cameraData.glsl

layout(location = 0) in vec3 Position;
layout(location = 1) in vec3 Normal;
layout(location = 2) in vec2 Texcoord;

layout(location = 0) out vec3 fragNormal;
layout(location = 1) out vec2 uv;

layout(push_constant) uniform PushConstants {
	mat4 ModelMatrix;
} constants;

void main() {
	gl_Position = VPMatrix * constants.ModelMatrix * vec4(Position, 1);
    fragNormal = mat3(transpose(inverse(constants.ModelMatrix))) * Normal;
    uv = Texcoord;
}

#type fragment
#version 460 core
#include engine/lightData.glsl

layout(location = 0) in vec3 fragNormal;
layout(location = 1) in vec2 uv;

layout(location = 0) out vec4 color;

layout(set = 2, binding = 0) uniform sampler2D albedo;

void main() {
    float lambert = max(dot(normalize(fragNormal), normalize(directionalLightData.LightDir)), 0.0);
    vec4 texCol = texture(albedo, uv);
    vec3 diffuse = texCol.rgb * directionalLightData.LightColor * lambert;
    color = vec4(diffuse, 1.0);
}