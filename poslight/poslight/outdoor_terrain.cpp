#include "river_profile.h"
#include "outdoor_terrain.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <random>

namespace
{
	float clamp01(float value)
	{
		return std::max(0.0f, std::min(1.0f, value));
	}

	float smoothStep(float value)
	{
		value = clamp01(value);
		return value * value * (3.0f - 2.0f * value);
	}

	float mixFloat(float a, float b, float t)
	{
		return a + (b - a) * t;
	}

	float rectangleBlend(float x, float z, float minX, float maxX,
		float minZ, float maxZ, float blendDistance)
	{
		const float distanceX = std::max(std::max(minX - x, 0.0f), x - maxX);
		const float distanceZ = std::max(std::max(minZ - z, 0.0f), z - maxZ);
		const float outsideDistance = std::sqrt(distanceX * distanceX + distanceZ * distanceZ);
		if (outsideDistance <= 0.0f) return 1.0f;
		return 1.0f - smoothStep(outsideDistance / blendDistance);
	}
}

OutdoorTerrain::OutdoorTerrain()
{
	regenerate();
}

OutdoorTerrain::~OutdoorTerrain()
{
	// GLWrapper destroys the context inside eventLoop before global objects are
	// destroyed. The context therefore owns cleanup for these small buffers.
}

std::uint32_t OutdoorTerrain::regenerate(std::uint32_t seed)
{
	if (seed == 0)
	{
		std::random_device device;
		const std::uint32_t timeValue = static_cast<std::uint32_t>(
			std::chrono::high_resolution_clock::now().time_since_epoch().count());
		seed = device() ^ timeValue;
	}

	seed_ = seed;
	noiseSeed_ = seed ^ 0x9e3779b9u;
	rebuildMesh();

	if (glInitialised_)
	{
		glBindVertexArray(vao_);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
		glBufferData(GL_ARRAY_BUFFER,
			static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)),
			vertices_.data(), GL_DYNAMIC_DRAW);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer_);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER,
			static_cast<GLsizeiptr>(indices_.size() * sizeof(GLuint)),
			indices_.data(), GL_STATIC_DRAW);
	}

	return seed_;
}

void OutdoorTerrain::initialiseGL()
{
	if (glInitialised_) return;

	glGenVertexArrays(1, &vao_);
	glGenBuffers(1, &vertexBuffer_);
	glGenBuffers(1, &indexBuffer_);

	glBindVertexArray(vao_);
	glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
	glBufferData(GL_ARRAY_BUFFER,
		static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)),
		vertices_.data(), GL_DYNAMIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer_);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER,
		static_cast<GLsizeiptr>(indices_.size() * sizeof(GLuint)),
		indices_.data(), GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<const void*>(offsetof(Vertex, position)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<const void*>(offsetof(Vertex, colour)));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<const void*>(offsetof(Vertex, normal)));
	glEnableVertexAttribArray(3);
	glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<const void*>(offsetof(Vertex, texcoord)));

	// Generate a small procedural grass texture at runtime. This keeps the
	// outdoor module self-contained while avoiding a distracting checkerboard.
	const int textureSize = 64;
	std::vector<unsigned char> pixels(textureSize * textureSize * 3);
	for (int y = 0; y < textureSize; ++y)
	{
		for (int x = 0; x < textureSize; ++x)
		{
			std::uint32_t hash = static_cast<std::uint32_t>(x * 374761393 + y * 668265263);
			hash = (hash ^ (hash >> 13u)) * 1274126177u;
			hash ^= hash >> 16u;
			const float noise = static_cast<float>(hash & 0xffu) / 255.0f;
			const unsigned char shade = static_cast<unsigned char>(noise * 18.0f);
			const std::size_t index = static_cast<std::size_t>(y * textureSize + x) * 3;
			pixels[index + 0] = static_cast<unsigned char>(34 + shade);
			pixels[index + 1] = static_cast<unsigned char>(102 + shade);
			pixels[index + 2] = static_cast<unsigned char>(26 + shade / 2);
		}
	}
	glGenTextures(1, &texture_);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture_);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, textureSize, textureSize, 0,
		GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	glGenerateMipmap(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, 0);

	glBindVertexArray(0);
	glInitialised_ = true;
}

void OutdoorTerrain::draw() const
{
	if (!glInitialised_ || indexCount_ == 0) return;
	glBindVertexArray(vao_);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture_);
	glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
	glBindTexture(GL_TEXTURE_2D, 0);
	glBindVertexArray(0);
}

float OutdoorTerrain::getGroundHeight(float x, float z) const
{
	return sampleHeight(x, z);
}

glm::vec3 OutdoorTerrain::getGroundNormal(float x, float z) const
{
	const float spacing = (2.0f * extent_) / static_cast<float>(gridResolution_);
	const float sampleStep = std::max(0.05f, spacing * 0.5f);
	const float heightLeft = sampleHeight(x - sampleStep, z);
	const float heightRight = sampleHeight(x + sampleStep, z);
	const float heightBack = sampleHeight(x, z - sampleStep);
	const float heightFront = sampleHeight(x, z + sampleStep);
	return glm::normalize(glm::vec3(
		heightLeft - heightRight,
		2.0f * sampleStep,
		heightBack - heightFront));
}

float OutdoorTerrain::sampleRawHeight(float x, float z) const
{
	const float broad = valueNoise(x * 0.025f, z * 0.025f);
	const float hills = valueNoise(x * 0.060f, z * 0.060f);
	const float detail = valueNoise(x * 0.16f, z * 0.16f);
	const float mountainRidge = std::pow(std::max(0.0f, broad - 0.48f) * 2.0f, 1.7f);
	const float distance = std::sqrt(x * x + z * z);
	// Centre meadow undulations around the floor, reserving stronger relief for
	// the middle distance and the skyline.
	const float meadow = 1.15f * (broad - 0.5f) + 0.75f * (hills - 0.5f)
		+ 0.20f * (detail - 0.5f);
	// Bring the skyline into the player's walking range while leaving the
	// cabin platform and the end of the doorway path in the meadow.
	const float mountains = smoothStep((distance - 26.0f) / 24.0f);
    // Vary the silhouette from the window and west door, leaving a valley between peaks.
    float skyline=0.f;
    for(unsigned i=0;i<7;i++){
        const unsigned bits=(noiseSeed_+i*0x9e3779b9u)*0x85ebca6bu;
        const float angle=i*.897598f+float(bits&255u)*.0029f-.37f;
        const float range=51.f+float((bits>>8)&255u)*.081f;
        const float dx=x-range*std::sin(angle),dz=z+range*std::cos(angle);
        const float radius=15.f+float((bits>>16)&255u)*.048f;
        const float peak=6.f+float(bits>>24)*.061f;
        skyline=std::max(skyline,peak*smoothStep(1.f-std::sqrt(dx*dx+dz*dz)/radius));
    }
	const float ridgeBand = std::exp(-((z + 78.0f) * (z + 78.0f)) / 720.0f);
	const float ridgeProfile = 0.5f + 0.5f * std::sin(x * 0.105f
		+ noiseSeed_ * 0.0000017f);
	const float distantRidge = ridgeBand * (3.0f + 17.0f * ridgeProfile * ridgeProfile);
	return cabinFloorY_ + meadow + mountains *
        (skyline + 1.8f * broad + 8.0f * mountainRidge + 1.2f * hills) + distantRidge;
}

float OutdoorTerrain::sampleHeight(float x, float z) const
{
	const float rawHeight = sampleRawHeight(x, z);
	const float flatBlend = flatAreaBlend(x, z);
	const float meadow = mixFloat(rawHeight, cabinFloorY_, flatBlend);
    const float bank = std::abs(z-river::centre(x,seed_))-river::width(x,seed_);
    // Submerge the channel and raise a narrow lip above the waterline.
    float bed = mixFloat(-.48f,.14f,smoothStep((bank+2.f)/2.55f));
    return mixFloat(bed,meadow,smoothStep((bank-.55f)/6.f));
}

float OutdoorTerrain::valueNoise(float x, float z) const
{
	const int x0 = static_cast<int>(std::floor(x));
	const int z0 = static_cast<int>(std::floor(z));
	const float tx = x - static_cast<float>(x0);
	const float tz = z - static_cast<float>(z0);
	const float sx = smoothStep(tx);
	const float sz = smoothStep(tz);
	const float bottom = mixFloat(latticeValue(x0, z0), latticeValue(x0 + 1, z0), sx);
	const float top = mixFloat(latticeValue(x0, z0 + 1), latticeValue(x0 + 1, z0 + 1), sx);
	return mixFloat(bottom, top, sz);
}

float OutdoorTerrain::latticeValue(int x, int z) const
{
	std::uint32_t value = static_cast<std::uint32_t>(x) * 374761393u;
	value ^= static_cast<std::uint32_t>(z) * 668265263u;
	value ^= noiseSeed_ * 2246822519u;
	value = (value ^ (value >> 13u)) * 1274126177u;
	value ^= value >> 16u;
	return static_cast<float>(value & 0x00ffffffu) / static_cast<float>(0x00ffffffu);
}

float OutdoorTerrain::flatAreaBlend(float x, float z) const
{
	// The cabin is centred at the origin. The left-hand door is at -X.
	const float cabin = rectangleBlend(x, z, -14.0f, 14.0f, -13.0f, 13.0f, 14.0f);
	const float path = rectangleBlend(x, z, -32.0f, -5.0f, -5.0f, 5.0f, 10.0f);
	return std::max(cabin, path);
}

glm::vec4 OutdoorTerrain::colourForVertex(float x, float z, float height,
	const glm::vec3& normal) const
{
	const float slope = 1.0f - clamp01(normal.y);
	const glm::vec4 grass(0.12f, 0.32f, 0.09f, 1.0f);
	const glm::vec4 meadow(0.20f, 0.46f, 0.13f, 1.0f);
	const glm::vec4 dryGrass(0.34f, 0.40f, 0.16f, 1.0f);
	const glm::vec4 rock(0.34f, 0.32f, 0.27f, 1.0f);
	const glm::vec4 highRock(0.40f, 0.39f, 0.34f, 1.0f);
	const float heightMix = smoothStep((height - 5.0f) / 7.0f);
	const float slopeMix = smoothStep((slope - 0.18f) / 0.35f);
	const float broadVariation = 0.5f + 0.5f * std::sin(x * 0.045f
		+ z * 0.032f + noiseSeed_ * 0.000002f);
	const float dryMix = smoothStep((broadVariation - 0.48f) / 0.42f) * 0.34f;
	const float riverDistance = std::abs(z-river::centre(x,seed_));
	const float riverMeadowMix = 1.0f - smoothStep(riverDistance / 10.0f);
	glm::vec4 colour = grass * (1.0f - heightMix) + meadow * heightMix;
	colour = colour * (1.0f - dryMix) + dryGrass * dryMix;
	colour = colour * (1.0f - riverMeadowMix * 0.20f)
		+ meadow * (riverMeadowMix * 0.20f);
	const float mountainRockMix = smoothStep((height - 9.0f) / 6.0f);
	colour = colour * (1.0f - mountainRockMix * 0.38f)
		+ highRock * (mountainRockMix * 0.38f);
	colour = colour * (1.0f - slopeMix) + rock * slopeMix;

	// Store a smooth wet-bank mask in the otherwise unused vertex alpha. The
	// outdoor fragment shader uses this to blend damp soil into the grass near
	// the recessed stream, while the water surface itself remains independent.
	const float bankDistance = std::abs(z-river::centre(x,seed_));
	const float wetBank = 1.0f - smoothStep((bankDistance - river::width(x,seed_)) / 4.8f);
	colour.a = wetBank;
	return colour;
}

void OutdoorTerrain::rebuildMesh()
{
	vertices_.clear();
	indices_.clear();
	vertices_.reserve((gridResolution_ + 1) * (gridResolution_ + 1));
	indices_.reserve(gridResolution_ * gridResolution_ * 6);

	const float spacing = (2.0f * extent_) / static_cast<float>(gridResolution_);
	const float sampleStep = std::max(0.05f, spacing * 0.5f);

	for (int zIndex = 0; zIndex <= gridResolution_; ++zIndex)
	{
		const float z = -extent_ + static_cast<float>(zIndex) * spacing;
		for (int xIndex = 0; xIndex <= gridResolution_; ++xIndex)
		{
			const float x = -extent_ + static_cast<float>(xIndex) * spacing;
			const float height = sampleHeight(x, z);
			const float heightLeft = sampleHeight(x - sampleStep, z);
			const float heightRight = sampleHeight(x + sampleStep, z);
			const float heightBack = sampleHeight(x, z - sampleStep);
			const float heightFront = sampleHeight(x, z + sampleStep);
			const glm::vec3 normal = glm::normalize(glm::vec3(
				heightLeft - heightRight,
				2.0f * sampleStep,
				heightBack - heightFront));

			const glm::vec2 texcoord(x * 0.06f, z * 0.06f);
			glm::vec4 colour = colourForVertex(x, z, height, normal);
            const float margin=std::abs(z-river::centre(x,seed_))-river::width(x,seed_);
            const float shore=1.f-smoothStep((margin+.32f)/1.85f);
            colour=glm::mix(colour,glm::vec4(.57f,.48f,.32f,1.f),shore);
			vertices_.push_back({ glm::vec3(x, height, z), colour, normal, texcoord });
		}
	}

	for (int zIndex = 0; zIndex < gridResolution_; ++zIndex)
	{
		for (int xIndex = 0; xIndex < gridResolution_; ++xIndex)
		{
			const GLuint row = static_cast<GLuint>(gridResolution_ + 1);
			const GLuint current = static_cast<GLuint>(zIndex) * row + static_cast<GLuint>(xIndex);
			const GLuint next = current + row;
			indices_.push_back(current);
			indices_.push_back(next);
			indices_.push_back(current + 1);
			indices_.push_back(current + 1);
			indices_.push_back(next);
			indices_.push_back(next + 1);
		}
	}

	indexCount_ = static_cast<GLsizei>(indices_.size());
}
