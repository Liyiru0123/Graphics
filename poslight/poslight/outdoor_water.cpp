#include "outdoor_water.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace
{
constexpr float Pi = 3.14159265358979323846f;

float riverCenterX(float z)
{
	return 35.0f + 7.0f * std::sin(z * 0.045f) + 2.5f * std::sin(z * 0.13f + 1.1f);
}
}

void OutdoorWater::regenerate(const OutdoorTerrain& terrain)
{
	vertices_.clear();
	constexpr int segmentCount = 90;
	constexpr float halfWidth = 1.9f;
	vertices_.reserve(static_cast<std::size_t>(segmentCount + 1) * 2);

	for (int segment = 0; segment <= segmentCount; ++segment)
	{
		const float z = -90.0f + 180.0f * static_cast<float>(segment) / segmentCount;
		const float x = riverCenterX(z);
		const float nextX = riverCenterX(std::min(90.0f, z + 1.0f));
		const glm::vec3 tangent(nextX - x, 0.0f, 1.0f);
		const glm::vec3 side = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), tangent));
		const float leftX = x - side.x * halfWidth;
		const float leftZ = z - side.z * halfWidth;
		const float rightX = x + side.x * halfWidth;
		const float rightZ = z + side.z * halfWidth;
		const float leftY = terrain.getGroundHeight(leftX, leftZ) + 0.10f;
		const float rightY = terrain.getGroundHeight(rightX, rightZ) + 0.10f;
		const float v = static_cast<float>(segment) * 0.18f;
		vertices_.push_back({
			glm::vec3(leftX, leftY, leftZ),
			glm::vec4(0.08f, 0.38f, 0.52f, 1.0f),
			glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.0f, v) });
		vertices_.push_back({
			glm::vec3(rightX, rightY, rightZ),
			glm::vec4(0.08f, 0.38f, 0.52f, 1.0f),
			glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(1.0f, v) });
	}
	vertexCount_ = static_cast<GLsizei>(vertices_.size());

	if (glInitialised_)
	{
		glBindVertexArray(vao_);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
		glBufferData(GL_ARRAY_BUFFER,
			static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)),
			vertices_.data(), GL_DYNAMIC_DRAW);
	}
}

void OutdoorWater::initialiseGL()
{
	if (glInitialised_) return;
	glGenVertexArrays(1, &vao_);
	glGenBuffers(1, &vertexBuffer_);
	glBindVertexArray(vao_);
	glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
	glBufferData(GL_ARRAY_BUFFER,
		static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)),
		vertices_.data(), GL_DYNAMIC_DRAW);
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

	rebuildTexture();
	glBindVertexArray(0);
	glInitialised_ = true;
}

void OutdoorWater::rebuildTexture()
{
	constexpr int textureSize = 32;
	std::vector<unsigned char> pixels(textureSize * textureSize * 3);
	for (int y = 0; y < textureSize; ++y)
	{
		for (int x = 0; x < textureSize; ++x)
		{
			const float wave = 0.5f + 0.5f * std::sin((x + y * 2) * Pi / 8.0f);
			const std::size_t index = static_cast<std::size_t>(y * textureSize + x) * 3;
			pixels[index + 0] = static_cast<unsigned char>(12.0f + wave * 12.0f);
			pixels[index + 1] = static_cast<unsigned char>(80.0f + wave * 35.0f);
			pixels[index + 2] = static_cast<unsigned char>(125.0f + wave * 45.0f);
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
}

void OutdoorWater::draw() const
{
	if (!glInitialised_ || vertexCount_ == 0) return;
	glBindVertexArray(vao_);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture_);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, vertexCount_);
	glBindTexture(GL_TEXTURE_2D, 0);
	glBindVertexArray(0);
}
