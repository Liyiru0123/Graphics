#pragma once

#include <cstdint>
#include <vector>

#include <glad/glad.h>
#include <glm/glm.hpp>

// Runtime-generated outdoor terrain for Assignment 2.
// It uses the existing position/colour/normal vertex layout so it can be
// drawn with the current positional-light shader while textures are integrated.
class OutdoorTerrain
{
public:
	OutdoorTerrain();
	~OutdoorTerrain();

	OutdoorTerrain(const OutdoorTerrain&) = delete;
	OutdoorTerrain& operator=(const OutdoorTerrain&) = delete;

	// A zero seed selects a new seed from the system. The selected seed is
	// returned so it can be printed and recorded for a demonstration run.
	std::uint32_t regenerate(std::uint32_t seed = 0);

	// Call this after a valid OpenGL context exists.
	void initialiseGL();
	void draw() const;

	// Includes the flat cabin and doorway path areas.
	float getGroundHeight(float x, float z) const;
	glm::vec3 getGroundNormal(float x, float z) const;

	std::uint32_t seed() const { return seed_; }
	float extent() const { return extent_; }

private:
	struct Vertex
	{
		glm::vec3 position;
		glm::vec4 colour;
		glm::vec3 normal;
		glm::vec2 texcoord;
	};

	static constexpr int gridResolution_ = 120;
	static constexpr float extent_ = 100.0f;
	static constexpr float cabinFloorY_ = 0.0f;

	std::uint32_t seed_ = 0;
	std::uint32_t noiseSeed_ = 0;
	GLuint vao_ = 0;
	GLuint vertexBuffer_ = 0;
	GLuint indexBuffer_ = 0;
	GLuint texture_ = 0;
	GLsizei indexCount_ = 0;
	bool glInitialised_ = false;

	std::vector<Vertex> vertices_;
	std::vector<GLuint> indices_;

	float sampleRawHeight(float x, float z) const;
	float sampleHeight(float x, float z) const;
	float valueNoise(float x, float z) const;
	float latticeValue(int x, int z) const;
	float flatAreaBlend(float x, float z) const;
	glm::vec4 colourForVertex(float x, float z, float height,
		const glm::vec3& normal) const;
	void rebuildMesh();
};
