#include "outdoor_vegetation.h"

#include <chrono>
#include <cmath>
#include <random>

std::uint32_t OutdoorVegetation::generate(const OutdoorTerrain& terrain, std::uint32_t seed)
{
	if (seed == 0)
	{
		std::random_device device;
		const std::uint32_t timeValue = static_cast<std::uint32_t>(
			std::chrono::high_resolution_clock::now().time_since_epoch().count());
		seed = device() ^ timeValue;
	}

	seed_ = seed;
	instances_.clear();
	std::mt19937 random(seed_);

	// Keep the numbers moderate while the renderer is being integrated. They
	// can later be replaced by instanced drawing without changing this API.
	addPlants(terrain, random, PlantKind::Tree, 45, 1.6f, 3.2f);
	addPlants(terrain, random, PlantKind::Bush, 70, 0.45f, 1.0f);
	addPlants(terrain, random, PlantKind::Flower, 110, 0.18f, 0.42f);
	return seed_;
}

bool OutdoorVegetation::isReserved(float x, float z) const
{
	// Cabin footprint around the origin.
	if (x >= -9.0f && x <= 9.0f && z >= -7.0f && z <= 7.0f) return true;

	// The path leaves the left-hand door towards -X.
	if (x >= -32.0f && x <= -4.0f && z >= -3.0f && z <= 3.0f) return true;

	// Keep the player spawn area clear even if the cabin is later resized.
	const float spawnDistanceSquared = x * x + (z + 14.0f) * (z + 14.0f);
	return spawnDistanceSquared < 25.0f;
}

void OutdoorVegetation::addPlants(const OutdoorTerrain& terrain, std::mt19937& random,
	PlantKind kind, int count, float minScale, float maxScale)
{
	std::uniform_real_distribution<float> coordinate(-88.0f, 88.0f);
	std::uniform_real_distribution<float> scale(minScale, maxScale);
	std::uniform_real_distribution<float> rotation(0.0f, 6.28318530718f);

	int accepted = 0;
	int attempts = 0;
	while (accepted < count && attempts < count * 20)
	{
		++attempts;
		const float x = coordinate(random);
		const float z = coordinate(random);
		if (isReserved(x, z)) continue;

		const float groundHeight = terrain.getGroundHeight(x, z);
		// Avoid placing low vegetation on the steepest high mountain areas. The
		// terrain module still owns the final height query.
		if (kind != PlantKind::Tree && groundHeight > 13.0f) continue;

		instances_.push_back({ kind, glm::vec3(x, groundHeight, z), scale(random), rotation(random) });
		++accepted;
	}
}
