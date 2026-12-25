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
uniform float time;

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
		vec3 dampSoil = vec3(0.22, 0.24, 0.12);
		albedo = mix(albedo, dampSoil, vColour.a * 0.42);
		roughness = 0.94;
		specularStrength = 0.045;
	}
	else if (materialMode == 1u)
	{
		/* Two oblique wave trains and a smaller cross-current create a
		   continuous river flow without the visible tiled stripes from a
		   single scrolling texture. */
		vec2 waterPosition = vWorldPosition.xz;
		float flowPhase = dot(waterPosition, vec2(0.18, 1.0)) * 1.35
			+ time * 0.72;
		float crossPhase = dot(waterPosition, vec2(1.0, -0.20)) * 0.52;
		float waveA = sin(flowPhase + 0.65 * sin(crossPhase));
		float waveB = sin(flowPhase * 1.85 + 0.85 * cos(crossPhase * 1.45)
			- time * 0.24);
		float ripple = 0.5 + 0.5 * (0.72 * waveA + 0.28 * waveB);
		albedo = mix(vec3(0.012, 0.16, 0.25),
			vec3(0.028, 0.30, 0.43), 0.35 + ripple * 0.45);
		roughness = 0.28;
		specularStrength = 0.22;
	}
	else
	{
		roughness = 0.78;
		specularStrength = 0.08;
	}

	vec3 N = normalize(vNormal);
	if (materialMode == 1u)
	{
		vec2 waterPosition = vWorldPosition.xz;
		float flowPhase = dot(waterPosition, vec2(0.18, 1.0)) * 1.35
			+ time * 0.72;
		float crossPhase = dot(waterPosition, vec2(1.0, -0.20)) * 0.52;
		float slopeX = 0.72 * cos(flowPhase + 0.65 * sin(crossPhase))
			* (0.18 - 0.65 * 0.52 * cos(crossPhase));
		float slopeZ = 0.72 * cos(flowPhase + 0.65 * sin(crossPhase))
			* (1.0 + 0.65 * -0.20 * cos(crossPhase));
		N = normalize(N + vec3(slopeX * 0.020, 0.0, slopeZ * 0.020));
	}
	vec3 L = normalize(lightpos.xyz - vViewPosition);
	vec3 V = normalize(-vViewPosition);
	vec3 H = normalize(L + V);
	float diffuseFactor = max(dot(N, L), 0.0);
	float shininess = mix(64.0, 18.0, roughness);
	float specularFactor = pow(max(dot(N, H), 0.0), shininess)
		* specularStrength;
	if (materialMode == 1u)
	{
		float fresnel = pow(1.0 - max(dot(N, V), 0.0), 3.0);
		specularFactor *= 0.65 + fresnel * 1.2;
	}

	vec3 ambient = albedo * (0.18 + 0.12 * (1.0 - roughness));
	vec3 lit = ambient + albedo * (0.42 + 0.58 * diffuseFactor)
		+ vec3(specularFactor);

	if (fogmode == 1u)
	{
		float fogFactor = exp(-pow(length(vViewPosition) * fogdensity, 2.0));
		lit = mix(fogcolor, lit, fogFactor);
	}
	if(fogmode==2u){
        lit*=materialMode==1u?vec3(.27,.47,.73):vec3(.135,.205,.37);
        lit=mix(lit,vec3(.119,.168,.251),smoothstep(14.,110.,length(vViewPosition))*.75);
    }
    outputColor = vec4(max(lit, vec3(0.0)), 1.0);
}
