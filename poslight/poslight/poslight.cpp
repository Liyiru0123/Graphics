/*
 poslight.cpp
 Demonstrates a positional light with attenuation
 with per-vertex lighting (Gouraud shading) coded in the vertex shader.
 Displays four animated mechanisms and a small sphere marking the light position
 Includes controls to move the light source and rotate the view
 Iain Martin October 2018
*/

/* Link to static libraries, could define these as linker inputs in the project settings instead
if you prefer */
#ifdef _DEBUG
#pragma comment(lib, "glfw3D.lib")
#else
#pragma comment(lib, "glfw3.lib")
#endif
#pragma comment(lib, "opengl32.lib")

/* Include the header to the GLFW wrapper class which
   also includes the OpenGL extension initialisation*/
#define NOMINMAX
#include <windows.h>
#include "wrapper_glfw.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stack>

/* Include GLM core and matrix extensions*/
#include <glm/glm.hpp>
#include "glm/gtc/matrix_transform.hpp"
#include <glm/gtc/type_ptr.hpp>

// Include headers for our objects
#include "sphere.h"
#include "cube.h"
#include "wedge.h"
#include "outdoor_terrain.h"
#include "outdoor_vegetation.h"
#include "outdoor_water.h"

/* Define buffer object indices */
GLuint elementbuffer;

GLuint program;		/* Identifier for the shader prgoram */
GLuint outdoorProgram = 0;	/* Separate per-fragment material program for the Assignment 2 scene */
GLuint vao;			/* Vertex array (Containor) object. This is the index of the VAO that will be the container for
					   our buffer objects */

GLuint colourmode;	/* Index of a uniform to switch the colour mode in the vertex shader
					  I've included this to show you how to pass in an unsigned integer into
					  your vertex shader. */
GLuint emitmode;
GLuint attenuationmode;

/* Position and view globals */
GLfloat angle_x, angle_inc_x, x, model_scale, z, y, vx, vy, vz;
GLfloat angle_y, angle_inc_y, angle_z, angle_inc_z;
GLuint drawmode;			// Defines drawing mode of sphere as points, lines or filled polygons
GLuint numlats, numlongs;	//Define the resolution of the sphere object
GLfloat speed;				// movement increment

GLfloat light_x, light_y, light_z;

static double mechanismTime = 0.0;
static double lastFrameTime = 0.0;
static double animationSpeed = 1.0;
static int animationDirection = 1;
static bool animationPaused = false;
static float cameraDistance = 4.0f;

/* Uniforms*/
GLuint modelID, viewID, projectionID, lightposID, normalmatrixID;
GLuint colourmodeID, emitmodeID, attenuationmodeID;
GLuint fogmodeID, fogdensityID, fogcolorID, texturemodeID, terrainTextureID, tintID;
GLuint textureOffsetID;

/* Uniforms for the outdoor material program.  Keeping these separate from the
   original workcell program lets the indoor scene retain its reference shader. */
GLuint outdoorModelID, outdoorViewID, outdoorProjectionID;
GLuint outdoorLightposID, outdoorNormalmatrixID;
GLuint outdoorFogmodeID, outdoorFogdensityID, outdoorFogcolorID;
GLuint outdoorTexturemodeID, outdoorTerrainTextureID, outdoorTintID;
GLuint outdoorTextureOffsetID, outdoorMaterialID, outdoorTimeID;

GLfloat aspect_ratio;		/* Aspect ratio of the window defined in the reshape callback*/
bool framebufferDrawable = true;
GLuint numspherevertices;

/* Global instances of our objects */
Sphere aSphere;
Cube aCube;
Wedge aWedge;
#include "cabin.h"
OutdoorTerrain aTerrain;
OutdoorVegetation aVegetation;
OutdoorWater aWater;
bool outdoorPreview = true;
bool outdoorTextureEnabled = true;
enum class Weather : unsigned { Clear, Mist, Night };
Weather weather=Weather::Clear;
const char* weatherNames[]={"Clear","Mist","Night"};
glm::vec3 outdoorCameraPosition(0.0f, 1.7f, -18.0f);
float outdoorYaw = 3.14159265f;
float outdoorPitch = -0.08f;

static glm::vec3 outdoorForward()
{
	return glm::normalize(glm::vec3(
		std::sin(outdoorYaw) * std::cos(outdoorPitch),
		std::sin(outdoorPitch),
		std::cos(outdoorYaw) * std::cos(outdoorPitch)));
}

static void keepOutdoorCameraOnGround()
{
	outdoorCameraPosition.x = std::max(-94.0f, std::min(94.0f, outdoorCameraPosition.x));
	outdoorCameraPosition.z = std::max(-94.0f, std::min(94.0f, outdoorCameraPosition.z));
	outdoorCameraPosition.y = aTerrain.getGroundHeight(
		outdoorCameraPosition.x, outdoorCameraPosition.z) + 1.65f;
}

static void showCabinStatus(GLFWwindow* window){
    std::string title=std::string("Mountain Cabin | L: Light ")+(cabin::ceilingOn?"ON":"OFF")
        +" | G: Window "+(cabin::windowOpen?"open":"closed")+" | Y: "+weatherNames[unsigned(weather)]+" | R: Seed "+std::to_string(aTerrain.seed());
    glfwSetWindowTitle(window,title.c_str());
}

static void resetOutdoorCamera()
{
	outdoorCameraPosition = glm::vec3(0.0f, 0.0f, 0.0f);
	outdoorYaw = 3.14159265f;
	outdoorPitch = -0.08f;
	keepOutdoorCameraOnGround();
}

using namespace std;
using namespace glm;

/*
This function is called before entering the main rendering loop.
Use it for all your initialisation stuff
*/
void init(GLWrapper *glw)
{
	/* Set the object transformation controls to their initial values */
	speed = 0.05f;
	x = 0.05f;
	y = 0;
	z = 0;
	vx = 0; vy = 0; vz = 0;
	light_x = 0; light_y = 0; light_z = 0;
	angle_x = angle_y = angle_z = 0;
	angle_inc_x = angle_inc_y = angle_inc_z = 0;
	model_scale = 1.f;
	aspect_ratio = 1.3333f;
	colourmode = 0; emitmode = 0;
	attenuationmode = 1; // Attenuation is on by default
	numlats = 40;		// Number of latitudes in our sphere
	numlongs = 40;		// Number of longitudes in our sphere

	// Generate index (name) for one vertex array object
	glGenVertexArrays(1, &vao);

	// Create the vertex array object and make it current
	glBindVertexArray(vao);

	/* Load and build the vertex and fragment shaders */
	try
	{
		program = glw->LoadShader("poslight.vert", "poslight.frag");
		outdoorProgram = glw->LoadShader("outdoor.vert", "outdoor.frag");
	}
	catch (exception &e)
	{
		cout << "Caught exception: " << e.what() << endl;
		cin.ignore();
		exit(0);
	}

	/* Define uniforms to send to vertex shader */
	modelID = glGetUniformLocation(program, "model");
	colourmodeID = glGetUniformLocation(program, "colourmode");
	emitmodeID = glGetUniformLocation(program, "emitmode");
	attenuationmodeID = glGetUniformLocation(program, "attenuationmode");
	fogmodeID = glGetUniformLocation(program, "fogmode");
	fogdensityID = glGetUniformLocation(program, "fogdensity");
	fogcolorID = glGetUniformLocation(program, "fogcolor");
	texturemodeID = glGetUniformLocation(program, "texturemode");
	tintID = glGetUniformLocation(program, "objectTint");
	terrainTextureID = glGetUniformLocation(program, "terrainTexture");
	textureOffsetID = glGetUniformLocation(program, "textureOffset");
	viewID = glGetUniformLocation(program, "view");
	projectionID = glGetUniformLocation(program, "projection");
	lightposID = glGetUniformLocation(program, "lightpos");
	normalmatrixID = glGetUniformLocation(program, "normalmatrix");

	/* The outdoor program uses the same vertex layout, but performs material and
	   lighting work per fragment for terrain, water and vegetation. */
	outdoorModelID = glGetUniformLocation(outdoorProgram, "model");
	outdoorViewID = glGetUniformLocation(outdoorProgram, "view");
	outdoorProjectionID = glGetUniformLocation(outdoorProgram, "projection");
	outdoorLightposID = glGetUniformLocation(outdoorProgram, "lightpos");
	outdoorNormalmatrixID = glGetUniformLocation(outdoorProgram, "normalmatrix");
	outdoorFogmodeID = glGetUniformLocation(outdoorProgram, "fogmode");
	outdoorFogdensityID = glGetUniformLocation(outdoorProgram, "fogdensity");
	outdoorFogcolorID = glGetUniformLocation(outdoorProgram, "fogcolor");
	outdoorTexturemodeID = glGetUniformLocation(outdoorProgram, "texturemode");
	outdoorTerrainTextureID = glGetUniformLocation(outdoorProgram, "terrainTexture");
	outdoorTintID = glGetUniformLocation(outdoorProgram, "objectTint");
	outdoorTextureOffsetID = glGetUniformLocation(outdoorProgram, "textureOffset");
	outdoorMaterialID = glGetUniformLocation(outdoorProgram, "materialMode");
	outdoorTimeID = glGetUniformLocation(outdoorProgram, "time");

	/* create our sphere and cube objects */
	aSphere.makeSphere(numlats, numlongs);
	aCube.makeCube();
	aWedge.makeWedge();
	aTerrain.initialiseGL();
    cabin::init();
	aVegetation.initialiseGL();
	aVegetation.generate(aTerrain, aTerrain.seed());
	aWater.regenerate(aTerrain);
	aWater.initialiseGL();
		// Start with a readable clear view. Y still enables the mist mode, and R
		// can select a different weather state for a procedural demonstration.
		weather=Weather::Clear;
	resetOutdoorCamera();
    showCabinStatus(glfwGetCurrentContext());
	cout << "Outdoor terrain seed: " << aTerrain.seed() << endl;
}

/* Called to update the display. Note that this function is called in the event loop in the wrapper
   class because we registered display as a callback function */
void display()
{
	// Minimized windows can have a zero-sized framebuffer. Keep polling events,
	// but do not construct a projection or draw until a valid size returns.
	if (!framebufferDrawable) return;
	/* Define the background colour */
	if (outdoorPreview && weather==Weather::Mist)
		// Daytime mist uses a pale sky so it reads as atmosphere rather than night.
		glClearColor(0.40f, 0.57f, 0.73f, 1.0f);
	else if (outdoorPreview)
		glClearColor(0.30f, 0.52f, 0.78f, 1.0f);
	else
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	/* Clear the colour and frame buffers */
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	/* Enable depth test  */
	glEnable(GL_DEPTH_TEST);

	/* Make the compiled shader program current */
	glUseProgram(program);

	// Define our model transformation in a stack and 
	// push the identity matrix onto the stack
	stack<mat4> model;
	model.push(mat4(1.0f));

	// Define the normal matrix
	mat3 normalmatrix;

	// Projection matrix : 45? Field of View, 4:3 ratio, display range : 0.1 unit <-> 100 units
	mat4 projection = perspective(radians(30.0f), aspect_ratio, 0.1f, 300.0f);

	// Camera matrix
	mat4 view = lookAt(
		vec3(0, 0, cameraDistance), // Camera distance from the scene centre
		vec3(0, 0, 0), // and looks at the origin
		vec3(0, 1, 0)  // Head is up (set to 0,-1,0 to look upside-down)
		);

	// Apply rotations to the view position. This wil get appleid to the whole scene
	view = rotate(view, -radians(vx), vec3(1, 0, 0)); //rotating in clockwise direction around x-axis
	view = rotate(view, -radians(vy), vec3(0, 1, 0)); //rotating in clockwise direction around y-axis
	view = rotate(view, -radians(vz), vec3(0, 0, 1));

	// Define the light position and transform by the view matrix
	vec4 lightpos = view *  vec4(light_x, light_y, light_z, 1.0);

	// Send our projection and view uniforms to the currently bound shader
	// I do that here because they are the same for all objects
	glUniform1ui(colourmodeID, colourmode);
	glUniform1ui(attenuationmodeID, attenuationmode);
	glUniform1ui(fogmodeID, 0);
	glUniform1f(fogdensityID, 0.015f);
	glUniform3f(fogcolorID, 0.78f, 0.85f, 0.89f);
	glUniform1ui(texturemodeID, 0);
	glUniform3f(tintID, 1.0f, 1.0f, 1.0f);
	glUniform1i(terrainTextureID, 0);
	glUniformMatrix4fv(viewID, 1, GL_FALSE, &view[0][0]);
	glUniformMatrix4fv(projectionID, 1, GL_FALSE, &projection[0][0]);
	glUniform4fv(lightposID, 1, value_ptr(lightpos));

	// Assignment 2 preview. Press O to switch between the workcell and the
	// generated outdoor terrain without removing the Assignment 1 scene.
	if (outdoorPreview)
	{
		glDisable(GL_CULL_FACE);
		static double previous = glfwGetTime();
        const double current = glfwGetTime();
        const float dt = std::min(.05f,float(current-previous));
        previous = current;
        GLFWwindow* activeWindow=glfwGetCurrentContext();
        static double lastX,lastY;
        if(glfwGetInputMode(activeWindow,GLFW_CURSOR)!=GLFW_CURSOR_DISABLED){
            glfwSetInputMode(activeWindow,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
            glfwGetCursorPos(activeWindow,&lastX,&lastY);
        }
        double mouseX,mouseY;
        glfwGetCursorPos(activeWindow,&mouseX,&mouseY);
        outdoorYaw-=float(mouseX-lastX)*.002f;
        outdoorPitch=std::max(-1.5f,std::min(1.5f,outdoorPitch+float(lastY-mouseY)*.002f));
        lastX=mouseX;
        lastY=mouseY;
        cabin::updateDoor(outdoorCameraPosition,dt);
        auto held = [](int k){ return glfwGetKey(glfwGetCurrentContext(),k)==GLFW_PRESS; };
        const vec3 forward(std::sin(outdoorYaw),0,std::cos(outdoorYaw));
        const vec3 right(-forward.z,0,forward.x);
        vec3 delta = forward*float(held('W')-held('S')) + right*float(held('D')-held('A'));
        if(length(delta)>0) delta=normalize(delta)*dt*3.f;
        for(int axis : {0,2}){
            vec3 next=outdoorCameraPosition;
            next[axis]+=delta[axis];
            if(!cabin::blocked(next,cabin::angle)) outdoorCameraPosition=next;
        }
        keepOutdoorCameraOnGround();
        const vec3 cameraForward = outdoorForward();
		const mat4 outdoorView = lookAt(
			outdoorCameraPosition,
			outdoorCameraPosition + cameraForward,
			vec3(0.0f, 1.0f, 0.0f));
		const mat4 outdoorProjection = perspective(
			radians(70.0f), aspect_ratio, 0.1f, 300.0f);
		const vec4 outdoorLight = outdoorView * vec4(42.0f, 68.0f, -100.0f, 0.0f);
		const mat4 outdoorModel(1.0f);
		const mat3 outdoorNormals = transpose(inverse(mat3(outdoorView * outdoorModel)));

		glUniformMatrix4fv(viewID, 1, GL_FALSE, value_ptr(outdoorView));
		glUniformMatrix4fv(projectionID, 1, GL_FALSE, value_ptr(outdoorProjection));
		glUniform4fv(lightposID, 1, value_ptr(outdoorLight));
		glUniformMatrix4fv(modelID, 1, GL_FALSE, value_ptr(outdoorModel));
		glUniformMatrix3fv(normalmatrixID, 1, GL_FALSE, value_ptr(outdoorNormals));
		glUniform1ui(colourmodeID, 1);
		glUniform1ui(attenuationmodeID, 0);
		glUniform1ui(fogmodeID, unsigned(weather));
		glUniform1f(fogdensityID, weather==Weather::Mist ? 0.012f : 0.0f);
		glUniform3f(fogcolorID, 0.78f, 0.85f, 0.89f);
		// Full-screen sky, reconstructed from the current camera ray.
        glUniform1f(glGetUniformLocation(program,"sceneTime"),float(glfwGetTime()));
        glUniform1ui(texturemodeID,3u);
        glBindVertexArray(cabin::vao);
        glDisable(GL_DEPTH_TEST);
        glDrawArrays(GL_TRIANGLES,0,3);
        glEnable(GL_DEPTH_TEST);
        glUniform1ui(texturemodeID,0u);
		glUniform1i(terrainTextureID, 0);
		glUniform2f(textureOffsetID, 0.0f, 0.0f);
		/* Switch only the outdoor objects to the richer per-fragment material
		   program.  The original program remains active for the workcell path. */
		glUseProgram(outdoorProgram);
		glUniformMatrix4fv(outdoorViewID, 1, GL_FALSE, value_ptr(outdoorView));
		glUniformMatrix4fv(outdoorProjectionID, 1, GL_FALSE, value_ptr(outdoorProjection));
		glUniform4fv(outdoorLightposID, 1, value_ptr(outdoorLight));
		glUniformMatrix4fv(outdoorModelID, 1, GL_FALSE, value_ptr(outdoorModel));
		glUniformMatrix3fv(outdoorNormalmatrixID, 1, GL_FALSE, value_ptr(outdoorNormals));
		glUniform1ui(outdoorFogmodeID, unsigned(weather));
		glUniform1f(outdoorFogdensityID, weather==Weather::Mist ? 0.010f : 0.0f);
		glUniform3f(outdoorFogcolorID, 0.48f, 0.64f, 0.74f);
		glUniform1i(outdoorTerrainTextureID, 0);
		glUniform2f(outdoorTextureOffsetID, 0.0f, 0.0f);
		glUniform3f(outdoorTintID, 1.0f, 1.0f, 1.0f);
		glUniform1f(outdoorTimeID, static_cast<float>(glfwGetTime()));

		/* Terrain uses the broad colour zones generated by OutdoorTerrain and a
		   subtle procedural texture breakup. */
		glUniform1ui(outdoorMaterialID, 0u);
		glUniform1ui(outdoorTexturemodeID, outdoorTextureEnabled ? 1u : 0u);
		aTerrain.draw();

		// The stream uses the same shader and a separate mipmapped texture. Its
		// texture coordinates scroll slowly to suggest flowing water.
		// Texture mode 2 is reserved for the water texture. Mode 1 is grass.
		glUniform1ui(outdoorMaterialID, 1u);
		glUniform1ui(outdoorTexturemodeID, 2u);
		glUniform2f(outdoorTextureOffsetID, 0.0f,
			static_cast<float>(std::fmod(glfwGetTime() * 0.035, 1.0)));
		aWater.draw(outdoorTexturemodeID);
		glUniform2f(outdoorTextureOffsetID, 0.0f, 0.0f);

		glUniform1ui(outdoorMaterialID, 2u);
		glUniform1ui(outdoorTexturemodeID, 0u);
		for (const PlantInstance& plant : aVegetation.instances())
			aVegetation.drawPlant(plant, outdoorView, outdoorModelID, outdoorNormalmatrixID, outdoorTintID);

        glUseProgram(program);
        cabin::drawRoom(outdoorProjection * outdoorView, float(glfwGetTime()),outdoorCameraPosition,unsigned(weather));

		glUseProgram(program);
        glUniform1ui(colourmodeID, colourmode);
		glUniform1ui(attenuationmodeID, attenuationmode);
		glUniform1ui(fogmodeID, 0);
		glUniform1ui(texturemodeID, 0);
		glUseProgram(0);
		return;
	}

	/* Draw a small sphere in the lightsource position to visually represent the light source */
	model.push(model.top());
	{
		model.top() = translate(model.top(), vec3(light_x, light_y, light_z));
		model.top() = scale(model.top(), vec3(0.05f, 0.05f, 0.05f)); // make a small sphere
																	 // Recalculate the normal matrix and send the model and normal matrices to the vertex shader																							// Recalculate the normal matrix and send to the vertex shader																								// Recalculate the normal matrix and send to the vertex shader																								// Recalculate the normal matrix and send to the vertex shader																						// Recalculate the normal matrix and send to the vertex shader
		glUniformMatrix4fv(modelID, 1, GL_FALSE, &(model.top()[0][0]));
		normalmatrix = transpose(inverse(mat3(view * model.top())));
		glUniformMatrix3fv(normalmatrixID, 1, GL_FALSE, &normalmatrix[0][0]);

		/* Draw our lightposition sphere  with emit mode on*/
		emitmode = 1;
		glUniform1ui(emitmodeID, emitmode);
		aSphere.drawSphere(drawmode);
		emitmode = 0;
		glUniform1ui(emitmodeID, emitmode);
	}
	model.pop();

	// Define the global model transformations (rotate and scale). Note, we're not modifying thel ight source position
	model.top() = scale(model.top(), vec3(model_scale, model_scale, model_scale));//scale equally in all axis
	model.top() = rotate(model.top(), -radians(angle_x), glm::vec3(1, 0, 0)); //rotating in clockwise direction around x-axis
	model.top() = rotate(model.top(), -radians(angle_y), glm::vec3(0, 1, 0)); //rotating in clockwise direction around y-axis
	model.top() = rotate(model.top(), -radians(angle_z), glm::vec3(0, 0, 1)); //rotating in clockwise direction around z-axis

	// Draw each component with the existing lighting shader.
	const auto drawBox = [&](const mat4& frame, const vec3& center, const vec3& size)
	{
		const mat4 transform = scale(translate(frame, center), 2.0f * size);
		const mat3 normals = transpose(inverse(mat3(view * transform)));
		glUniformMatrix4fv(modelID, 1, GL_FALSE, value_ptr(transform));
		glUniformMatrix3fv(normalmatrixID, 1, GL_FALSE, value_ptr(normals));
		aCube.drawCube(drawmode);
	};

	const mat4 station = translate(model.top(), vec3(x - 0.05f, y, z));
	const double now = glfwGetTime();
	if (!animationPaused)
		mechanismTime += (now - lastFrameTime) * animationSpeed * animationDirection;
	lastFrameTime = now;
	const float time = static_cast<float>(mechanismTime);
	const vec3 zAxis(0, 0, 1);

	// Robotic arm in the upper-left corner.
	const mat4 arm = translate(station, vec3(-0.78f, 0.25f, 0));
	drawBox(arm, vec3(0, -0.13f, 0), vec3(0.32f, 0.11f, 0.18f));
	const mat4 shoulder = rotate(arm, 0.3f + 0.55f * std::sin(time), zAxis);
	drawBox(shoulder, vec3(0, 0.16f, 0), vec3(0.10f, 0.32f, 0.12f));
	const mat4 elbow = rotate(translate(shoulder, vec3(0, 0.32f, 0)),
		-0.9f + 0.4f * std::sin(1.4f * time), zAxis);
	drawBox(elbow, vec3(0, 0.13f, 0), vec3(0.08f, 0.26f, 0.10f));

	// Feed table with a tray sliding along two stationary rails.
	const mat4 feeder = translate(station, vec3(-0.70f, -0.50f, 0));
	drawBox(feeder, vec3(0, 0, -0.12f), vec3(0.70f, 0.07f, 0.07f));
	drawBox(feeder, vec3(0, 0, 0.12f), vec3(0.70f, 0.07f, 0.07f));
	const float trayOffset = 0.23f * std::sin(1.7f * time);
	drawBox(feeder, vec3(trayOffset, 0.08f, 0),
		vec3(0.23f, 0.10f, 0.33f));

    // The workpiece inherits the feeder frame and the tray's displacement.
    const mat4 wedgeModel = translate(feeder, vec3(trayOffset, 0.13f, 0));
    const mat3 wedgeNormals = transpose(inverse(mat3(view * wedgeModel)));
    glUniformMatrix4fv(modelID, 1, GL_FALSE, value_ptr(wedgeModel));
    glUniformMatrix3fv(normalmatrixID, 1, GL_FALSE, value_ptr(wedgeNormals));
    // Show the workpiece's gold vertex colour without changing other objects.
    glUniform1ui(colourmodeID, 1);
    aWedge.drawWedge(drawmode);
    glUniform1ui(colourmodeID, colourmode);
	// Rotary fixture with an offset jaw that makes rotation visible.
	const mat4 fixture = translate(station, vec3(0.68f, 0.37f, 0));
	drawBox(fixture, vec3(0), vec3(0.38f, 0.38f, 0.12f));
	const mat4 chuck = rotate(translate(fixture, vec3(0, 0, 0.10f)), 1.7f * time, zAxis);
	drawBox(chuck, vec3(0), vec3(0.34f, 0.12f, 0.10f));
	drawBox(chuck, vec3(0.12f, 0.07f, 0.03f), vec3(0.10f, 0.10f, 0.10f));

	// Press with a fixed frame and reciprocating ram.
	const mat4 press = translate(station, vec3(0.70f, -0.48f, 0));
	drawBox(press, vec3(0, -0.18f, 0), vec3(0.48f, 0.08f, 0.22f));
	drawBox(press, vec3(-0.19f, 0, 0), vec3(0.08f, 0.38f, 0.16f));
	drawBox(press, vec3(0, 0.19f, 0), vec3(0.48f, 0.08f, 0.22f));
	const float ramHeight = 0.035f + 0.095f * std::sin(2.3f * time);
	drawBox(press, vec3(0.09f, ramHeight, 0.04f), vec3(0.13f, 0.16f, 0.14f));

	glDisableVertexAttribArray(0);
	glUseProgram(0);

	/* Modify our animation variables */
	angle_x += angle_inc_x;
	angle_y += angle_inc_y;
	angle_z += angle_inc_z;
}

/* Called whenever the window is resized. The new window size is given, in pixels. */
static void reshape(GLFWwindow* window, int w, int h)
{
	framebufferDrawable = w > 0 && h > 0;
	if (!framebufferDrawable) return; // Preserve the last valid aspect ratio.
	glViewport(0, 0, (GLsizei)w, (GLsizei)h);
	aspect_ratio = static_cast<float>(w) / static_cast<float>(h);
}

/* change view angle, exit upon ESC */
static void keyCallback(GLFWwindow* window, int key, int s, int action, int mods)
{
	/* Enable this call if you want to disable key responses to a held down key*/
	static bool lightHeld=false;
    if(key==GLFW_KEY_L){
        if(action==GLFW_RELEASE) lightHeld=false;
        else if(action==GLFW_PRESS && !lightHeld && outdoorPreview){
            lightHeld=true;
            cabin::ceilingOn=!cabin::ceilingOn;
            showCabinStatus(window);
        }
        return;
    }
    if (action == GLFW_RELEASE) return;

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);

	// Change the rate of the animation clock without resetting its position.
	if (action == GLFW_PRESS)
	{
		switch (key)
		{
        case GLFW_KEY_G:
            if(outdoorPreview && std::abs(outdoorCameraPosition.x)<3.4f &&
               std::abs(outdoorCameraPosition.z+4.9f)<5.1f){
                cabin::windowOpen=!cabin::windowOpen;
                showCabinStatus(window);
            }
            break;
		case GLFW_KEY_E:
            if(outdoorPreview)
            {
                const glm::vec2 doorDelta(outdoorCameraPosition.x + 5.9f,
                    outdoorCameraPosition.z + 1.0f);
                if(glm::length(doorDelta) < 3.0f)
                {
                    cabin::open=!cabin::open;
                    cout << "Cabin door: " << (cabin::open ? "open" : "closed") << endl;
                }
            }
            break;
        case GLFW_KEY_EQUAL:
			animationSpeed = std::min(3.0, animationSpeed + 0.25);
			cout << "Animation speed: " << animationSpeed << "x" << endl;
			break;
		case GLFW_KEY_MINUS:
			animationSpeed = std::max(0.25, animationSpeed - 0.25);
			cout << "Animation speed: " << animationSpeed << "x" << endl;
			break;
		case GLFW_KEY_HOME:
			vx = vy = vz = 0.0f;
			cameraDistance = 4.0f;
			light_x = light_y = light_z = 0.0f;
			if (outdoorPreview) resetOutdoorCamera();
			break;
		case GLFW_KEY_SPACE:
			animationPaused = !animationPaused;
			cout << (animationPaused ? "Paused" : "Playing") << endl;
			break;
		case GLFW_KEY_F:
			animationDirection = -animationDirection;
			cout << "Animation direction: " << (animationDirection > 0 ? "forward" : "reverse") << endl;
			break;
		case GLFW_KEY_O:
			outdoorPreview = !outdoorPreview;
            if(!outdoorPreview) glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_NORMAL);
			cout << "Outdoor preview: " << (outdoorPreview ? "on" : "off") << endl;
			break;
		case GLFW_KEY_R:
			if (outdoorPreview)
			{
				const std::uint32_t newSeed = aTerrain.regenerate();
				aVegetation.generate(aTerrain, newSeed);
				aWater.regenerate(aTerrain);
				showCabinStatus(window);
				keepOutdoorCameraOnGround();
				cout << "Outdoor terrain seed: " << newSeed << endl;
			}
			break;
		case GLFW_KEY_T:
			if (outdoorPreview)
			{
				outdoorTextureEnabled = !outdoorTextureEnabled;
				cout << "Outdoor grass texture: "
					<< (outdoorTextureEnabled ? "on" : "off") << endl;
			}
			break;
		case GLFW_KEY_Y:
			if (outdoorPreview)
			{
				weather=static_cast<Weather>((unsigned(weather)+1)%3);
                showCabinStatus(window);
				cout << "Outdoor weather: "
					<< weatherNames[unsigned(weather)] << endl;
			}
			break;
		}
	}

	// Held keys use GLFW repeat. Bound travel so the light and camera remain usable.
	switch (key)
	{
	case GLFW_KEY_A:
		if (!outdoorPreview) light_x = std::max(-3.0f, light_x - speed);
		break;
	case GLFW_KEY_D:
		if (!outdoorPreview) light_x = std::min(3.0f, light_x + speed);
		break;
	case GLFW_KEY_S:
		if (!outdoorPreview) light_y = std::max(-3.0f, light_y - speed);
		break;
	case GLFW_KEY_W:
		if (!outdoorPreview) light_y = std::min(3.0f, light_y + speed);
		break;
	case GLFW_KEY_Q: light_z = std::max(-3.0f, light_z - speed); break;
	case GLFW_KEY_E: if(!outdoorPreview) light_z = std::min(3.0f, light_z + speed); break;
	case GLFW_KEY_LEFT:
		if (outdoorPreview) outdoorYaw += 0.08f;
		else vy -= 3.0f;
		break;
	case GLFW_KEY_RIGHT:
		if (outdoorPreview) outdoorYaw -= 0.08f;
		else vy += 3.0f;
		break;
	case GLFW_KEY_UP:
		if (outdoorPreview) outdoorPitch = std::min(1.2f, outdoorPitch + 0.06f);
		else vx = std::min(75.0f, vx + 3.0f);
		break;
	case GLFW_KEY_DOWN:
		if (outdoorPreview) outdoorPitch = std::max(-1.2f, outdoorPitch - 0.06f);
		else vx = std::max(-75.0f, vx - 3.0f);
		break;
	case GLFW_KEY_PAGE_UP: cameraDistance = std::max(2.2f, cameraDistance - 0.15f); break;
	case GLFW_KEY_PAGE_DOWN: cameraDistance = std::min(9.0f, cameraDistance + 0.15f); break;
	}

	if (key == 'M' && action == GLFW_PRESS)
	{
		colourmode = !colourmode;
		cout << "colourmode=" << colourmode << endl;
	}

	/* Turn attenuation on and off */
	if (key == '.' && action == GLFW_PRESS)
	{
		attenuationmode = !attenuationmode;
	}

	/* Cycle between drawing vertices, mesh and filled polygons */
	if (key == ',' && action == GLFW_PRESS)
	{
		drawmode ++;
		if (drawmode > 2) drawmode = 0;
	}
}


/* Entry point of program */
int main(int argc, char* argv[])
{
	// Resolve shader files relative to the executable, even when launched from another folder.
	wchar_t executablePath[32768];
	const DWORD length = GetModuleFileNameW(nullptr, executablePath, 32768);
	if (length == 0 || length == 32768)
	{
		cerr << "Cannot locate the executable directory." << endl;
		return 1;
	}
	std::wstring directory(executablePath, length);
	directory.resize(directory.find_last_of(L'\\') + 1);
	if (!SetCurrentDirectoryW(directory.c_str()))
	{
		cerr << "Cannot open the executable directory." << endl;
		return 1;
	}

	GLWrapper *glw = new GLWrapper(1024, 768, "Assignment 2 - Mountain Cabin");

	// glad: load all OpenGL function pointers
	// ---------------------------------------
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		cout << "Failed to initialize GLAD. Exiting." << endl;
		return -1;
	}

	glw->setRenderer(display);
	glw->setKeyCallback(keyCallback);
	glw->setReshapeCallback(reshape);

	/* Output the OpenGL vendor and version */
	glw->DisplayVersion();

	init(glw);

	cout << "Assignment 2 - Mountain Cabin\n"
	     << "Light: A/D left/right, W/S up/down, Q/E depth\n"
	     << "Camera: arrows orbit, Page Up/Down zoom, Home reset camera and light\n"
	     << "Animation: =/+ faster, - slower, F reverse, Space pause/resume\n"
         << "O outdoor preview, R new terrain, T texture, Y clear/mist/night, Esc exit\n"
         << "Cabin: WASD move, E door, G window, L ceiling light, mouse or arrows look, Home reset camera" << endl;
    lastFrameTime = glfwGetTime();
	glw->eventLoop();

	// GLWrapper::eventLoop destroys the context and its buffers before returning.
	delete(glw);
	return 0;
}
