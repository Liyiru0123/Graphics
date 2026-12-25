#version 420 core

in vec3 vNormal;
in vec3 vViewPosition;
in vec3 vWorldPosition;
in vec4 vColour;
in vec2 vTexcoord;

out vec4 outputColor;

uniform vec4 lightpos;
uniform uint materialMode;
uniform uint texturemode;
uniform uint fogmode;
uniform float fogdensity;
uniform vec3 fogcolor;
uniform vec3 objectTint;
uniform sampler2D terrainTexture;

void main()
{
	vec3 albedo = max(vColour.rgb * objectTint, vec3(0.002));
	float roughness = 0.82;
	float specularStrength = 0.10;

	if (materialMode == 0u)
	{
		// Keep the broad terrain colour zones visible while using the generated
		// texture only as a fine-scale breakup.
		vec3 textureDetail = texture(terrainTexture, vTexcoord * 0.75).rgb;
		albedo *= mix(vec3(0.82), textureDetail * 1.55, 0.34);
		roughness = 0.94;
		specularStrength = 0.045;
	}
	else if (materialMode == 1u)
	{
		vec3 waterDetail = texture(terrainTexture, vTexcoord * 1.8).rgb;
		albedo = mix(vec3(0.018, 0.18, 0.28),
			vec3(0.035, 0.38, 0.50), waterDetail.g);
		roughness = 0.20;
		specularStrength = 0.72;
	}
	else
	{
		roughness = 0.78;
		specularStrength = 0.08;
	}

	vec3 N = normalize(vNormal);
	if (materialMode == 1u)
	{
		vec3 ripple = texture(terrainTexture, vTexcoord * 3.2).rgb - 0.5;
		N = normalize(N + vec3(ripple.r * 0.22, ripple.g * 0.08,
			ripple.b * 0.22));
	}
	vec3 L = normalize(lightpos.xyz - vViewPosition);
	vec3 V = normalize(-vViewPosition);
	vec3 H = normalize(L + V);
	float diffuseFactor = max(dot(N, L), 0.0);
	float shininess = mix(64.0, 18.0, roughness);
	float specularFactor = pow(max(dot(N, H), 0.0), shininess)
		* specularStrength;

	vec3 ambient = albedo * (0.18 + 0.12 * (1.0 - roughness));
	vec3 lit = ambient + albedo * (0.42 + 0.58 * diffuseFactor)
		+ vec3(specularFactor);

	if (fogmode == 1u)
	{
		float fogFactor = exp(-pow(length(vViewPosition) * fogdensity, 2.0));
		lit = mix(fogcolor, lit, fogFactor);
	}
	outputColor = vec4(max(lit, vec3(0.0)), 1.0);
}
