// Vertex shader demonstrating a positional light
// source with attenuation
// Iain Martin 2018

// Specify minimum OpenGL version
#version 420 core

// Define the vertex attributes
layout(location = 0) in vec3 position;
layout(location = 1) in vec4 colour;
layout(location = 2) in vec3 normal;
layout(location = 3) in vec2 texcoord;

// This is the output vertex colour sent to the rasterizer
out vec4 fcolour;
out float fogfactor;
out vec2 ftexcoord;
out vec3 worldRay;

// These are the uniforms that are defined in the application
uniform mat4 model, view, projection;
uniform mat3 normalmatrix;
uniform uint colourmode, emitmode;
uniform vec4 lightpos;

uniform uint attenuationmode;
uniform uint fogmode;
uniform float fogdensity;
uniform uint texturemode;
uniform sampler2D terrainTexture;
uniform vec2 textureOffset;
uniform vec3 objectTint;

// Global constants (for this vertex shader)
vec3 specular_albedo = vec3(0.28, 0.24, 0.16);
vec3 global_ambient = vec3(0.10, 0.11, 0.09);
int  shininess = 18;

void main()
{
	if(texturemode==3u){
        vec2 screen=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);
        worldRay=transpose(mat3(view))*(inverse(projection)*vec4(screen,1,1)).xyz;
        gl_Position=vec4(screen,0,1);
        return;
    }
    worldRay=(model*vec4(position,1.)).xyz-inverse(view)[3].xyz;
    vec3 emissive = vec3(0);				// Create a vec3(0, 0, 0) for our emmissive light
	vec4 position_h = vec4(position, 1.0);	// Convert the (x,y,z) position to homogeneous coords (x,y,z,w)
	vec4 diffuse_albedo;					// This is the vertex colour, used to handle the colourmode change
	vec3 light_pos3 = lightpos.xyz;			

	// Switch the vertex colour based on the colourmode
	if (colourmode == 1)
		diffuse_albedo = colour;
	else
		diffuse_albedo = vec4(1.0, 0, 0, 1.0);
	ftexcoord = texcoord + textureOffset;
	if (texturemode == 1)
	{
		diffuse_albedo.xyz *= .7+.65*texture(terrainTexture, texcoord + textureOffset).xyz;
	}
	else if (texturemode == 2)
	{
		diffuse_albedo.xyz *= texture(terrainTexture, texcoord + textureOffset).xyz;
	}
	diffuse_albedo.xyz *= objectTint;

	vec3 ambient = diffuse_albedo.xyz *(lightpos.w==0.?.51:.2);

	// Define our vectors to calculate diffuse and specular lighting
	mat4 mv_matrix = view * model;		// Calculate the model-view transformation
	vec4 P = mv_matrix * position_h;	// Modify the vertex position (x, y, z, w) by the model-view transformation
	vec3 N = normalize(normalmatrix * normal);		// Modify the normals by the normal-matrix (i.e. to model-view (or eye) coordinates )
	vec3 L = light_pos3 - lightpos.w*P.xyz;		// Calculate the vector from the light position to the vertex in eye space
	float distanceToLight = length(L);	// For attenuation
	L = normalize(L);					// Normalise our light vector
	
	// Calculate the diffuse component
	vec3 diffuse = max(dot(N, L), 0.0) * diffuse_albedo.xyz;

	// Calculate the specular component using Phong specular reflection
	vec3 V = normalize(-P.xyz);	
	vec3 R = reflect(-L, N);
	vec3 specular = (lightpos.w==0.?.055:1.) * pow(max(dot(R, V), 0.0), shininess) * specular_albedo;

	// Calculate the attenuation factor;
	float attenuation;
	if (attenuationmode != 1)
	{
		attenuation = 1.0;
	}
	else
	{
		// Define attenuation constants. These could be uniforms for greater flexibility
		float attenuation_k1 = 0.5;
		float attenuation_k2 = 0.5;
		float attenuation_k3 = 0.5;
		attenuation = 1.0 / (attenuation_k1 + attenuation_k2*distanceToLight + 
								   attenuation_k3 * pow(distanceToLight, 2));
	}

	// If emitmode is 1 then we enable emmissive lighting
	if (emitmode == 1) emissive = vec3(1.0, 1.0, 0.8); 

	// Calculate the output colour, includung attenuation on the diffuse and specular components
	// Note that you may want to exclude the ambient form the attenuation factor so objects
	// are always visible, or include a global ambient
	fcolour = vec4(attenuation*(ambient + diffuse + specular) + emissive + global_ambient, 1.0);
	if (fogmode == 1)
		fogfactor = exp(-pow(length(P.xyz) * fogdensity, 2.0));
	else
		fogfactor = 1.0;

	gl_Position = (projection * view * model) * position_h;
}
