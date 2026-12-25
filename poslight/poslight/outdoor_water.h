#pragma once

#include <vector>

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "outdoor_terrain.h"

// A small procedural stream placed beside the cabin area. The centre line,
// bank width and water height are regenerated from the current terrain seed.
class OutdoorWater
{
public:
	void regenerate(const OutdoorTerrain& terrain);
	void initialiseGL();
	void draw(GLuint texturemodeID) const;

private:
	struct Vertex
	{
		glm::vec3 position;
		glm::vec4 colour;
		glm::vec3 normal;
		glm::vec2 texcoord;
	};

	GLuint vao_ = 0;
	GLuint vertexBuffer_ = 0;
	GLuint bankVao_ = 0;
	GLuint bankVertexBuffer_ = 0;
	GLuint texture_ = 0;
	GLsizei vertexCount_ = 0;
	GLsizei bankVertexCount_ = 0;
	bool glInitialised_ = false;
	std::vector<Vertex> vertices_;
	std::vector<Vertex> bankVertices_;

	void rebuildTexture();
};
