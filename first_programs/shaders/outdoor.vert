#version 420 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec4 colour;
layout(location = 2) in vec3 normal;
layout(location = 3) in vec2 texcoord;

out vec3 vNormal;
out vec3 vViewPosition;
out vec3 vWorldPosition;
out vec4 vColour;
out vec2 vTexcoord;

uniform mat4 model, view, projection;
uniform mat3 normalmatrix;
uniform vec2 textureOffset;

void main()
{
	vec4 worldPosition = model * vec4(position, 1.0);
	vec4 viewPosition = view * worldPosition;
	vWorldPosition = worldPosition.xyz;
	vViewPosition = viewPosition.xyz;
	vNormal = normalize(normalmatrix * normal);
	vColour = colour;
	vTexcoord = texcoord + textureOffset;
	gl_Position = projection * viewPosition;
}
