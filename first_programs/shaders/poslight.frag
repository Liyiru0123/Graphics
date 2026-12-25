// Minimal fragment shader
// Iain Martin 2018

#version 420 core

in vec4 fcolour;
in float fogfactor;
out vec4 outputColor;
uniform uint fogmode;
uniform vec3 fogcolor;
void main()
{
	if (fogmode == 1)
		outputColor = mix(vec4(fogcolor, 1.0), fcolour, fogfactor);
	else
		outputColor = fcolour;
}
