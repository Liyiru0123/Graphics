#pragma once

#include <cstdint>
#include <random>
#include <vector>

#include <glm/glm.hpp>

#include "outdoor_terrain.h"

enum class PlantKind
{
	Tree,
	Bush,
	Flower
};

struct PlantInstance
{
	PlantKind kind = PlantKind::Tree;
	glm::vec3 position{ 0.0f };
	float scale = 1.0f;
	float rotationY = 0.0f;
};

// Deterministic placement data for the outdoor vegetation. Rendering can use
// these transforms with imported models or procedural plant geometry.
class OutdoorVegetation
{
public:
	std::uint32_t generate(const OutdoorTerrain& terrain, std::uint32_t seed = 0);

	const std::vector<PlantInstance>& instances() const { return instances_; }
	std::uint32_t seed() const { return seed_; }

private:
	std::uint32_t seed_ = 0;
	std::vector<PlantInstance> instances_;

	bool isReserved(float x, float z) const;
	void addPlants(const OutdoorTerrain& terrain, std::mt19937& random,
		PlantKind kind, int count, float minScale, float maxScale);
};
