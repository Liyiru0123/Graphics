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
	bankVertices_.clear();
	constexpr int segmentCount = 90;
	constexpr float bankWidth = 1.08f;
	vertices_.reserve(static_cast<std::size_t>(segmentCount + 1) * 2);
	bankVertices_.reserve(static_cast<std::size_t>(segmentCount + 1) * 4);
	std::vector<Vertex> leftBankVertices;
	std::vector<Vertex> rightBankVertices;
	leftBankVertices.reserve(static_cast<std::size_t>(segmentCount + 1));
	rightBankVertices.reserve(static_cast<std::size_t>(segmentCount + 1));

	for (int segment = 0; segment <= segmentCount; ++segment)
	{
		const float z = -90.0f + 180.0f * static_cast<float>(segment) / segmentCount;
		const float x = riverCenterX(z);
		const float nextX = riverCenterX(std::min(90.0f, z + 1.0f));
		const glm::vec3 tangent(nextX - x, 0.0f, 1.0f);
		const glm::vec3 side = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), tangent));
		const float leftWidth = 1.25f + 0.32f * std::sin(z * 0.085f + 0.6f)
			+ 0.16f * std::sin(z * 0.21f);
		const float rightWidth = 1.55f + 0.42f * std::sin(z * 0.067f + 2.1f)
			+ 0.12f * std::sin(z * 0.18f + 0.4f);
		const float leftX = x - side.x * leftWidth;
		const float leftZ = z - side.z * leftWidth;
		const float rightX = x + side.x * rightWidth;
		const float rightZ = z + side.z * rightWidth;
		const float leftY = terrain.getGroundHeight(leftX, leftZ) + 0.10f;
		const float rightY = terrain.getGroundHeight(rightX, rightZ) + 0.10f;
		const float v = static_cast<float>(segment) * 0.18f;
		const float waterTone = 0.92f + 0.08f * std::sin(z * 0.19f);
		vertices_.push_back({
			glm::vec3(leftX, leftY, leftZ),
			glm::vec4(0.055f * waterTone, 0.30f * waterTone,
				0.46f * waterTone, 1.0f),
			glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.0f, v) });
		vertices_.push_back({
			glm::vec3(rightX, rightY, rightZ),
			glm::vec4(0.055f * waterTone, 0.30f * waterTone,
				0.46f * waterTone, 1.0f),
			glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(1.0f, v) });

		const float outerLeftWidth = leftWidth + bankWidth;
		const float outerRightWidth = rightWidth + bankWidth;
		const float outerLeftX = x - side.x * outerLeftWidth;
		const float outerLeftZ = z - side.z * outerLeftWidth;
		const float outerRightX = x + side.x * outerRightWidth;
		const float outerRightZ = z + side.z * outerRightWidth;
		const float innerLeftWidth = leftWidth + 0.12f;
		const float innerRightWidth = rightWidth + 0.12f;
		const float innerLeftX = x - side.x * innerLeftWidth;
		const float innerLeftZ = z - side.z * innerLeftWidth;
		const float innerRightX = x + side.x * innerRightWidth;
		const float innerRightZ = z + side.z * innerRightWidth;
		const float bankLeftY = terrain.getGroundHeight(outerLeftX, outerLeftZ) + 0.075f;
		const float bankRightY = terrain.getGroundHeight(outerRightX, outerRightZ) + 0.075f;
		const float innerLeftY = terrain.getGroundHeight(innerLeftX, innerLeftZ) + 0.055f;
		const float innerRightY = terrain.getGroundHeight(innerRightX, innerRightZ) + 0.055f;
		const glm::vec4 innerBankColour(0.16f, 0.22f, 0.09f, 1.0f);
		const glm::vec4 outerBankColour(0.31f, 0.27f, 0.13f, 1.0f);
		leftBankVertices.push_back({
			glm::vec3(innerLeftX, innerLeftY, innerLeftZ), innerBankColour,
			glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.0f, v) });
		leftBankVertices.push_back({
			glm::vec3(outerLeftX, bankLeftY, outerLeftZ), outerBankColour,
			glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.0f, v) });
		rightBankVertices.push_back({
			glm::vec3(innerRightX, innerRightY, innerRightZ), innerBankColour,
			glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(1.0f, v) });
		rightBankVertices.push_back({
			glm::vec3(outerRightX, bankRightY, outerRightZ), outerBankColour,
			glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(1.0f, v) });
	}
	bankVertices_.insert(bankVertices_.end(), leftBankVertices.begin(), leftBankVertices.end());
	bankVertices_.insert(bankVertices_.end(), rightBankVertices.begin(), rightBankVertices.end());
	vertexCount_ = static_cast<GLsizei>(vertices_.size());
	bankVertexCount_ = static_cast<GLsizei>(bankVertices_.size());

	if (glInitialised_)
	{
		glBindVertexArray(vao_);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
		glBufferData(GL_ARRAY_BUFFER,
			static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)),
			vertices_.data(), GL_DYNAMIC_DRAW);
		glBindVertexArray(bankVao_);
		glBindBuffer(GL_ARRAY_BUFFER, bankVertexBuffer_);
		glBufferData(GL_ARRAY_BUFFER,
			static_cast<GLsizeiptr>(bankVertices_.size() * sizeof(Vertex)),
			bankVertices_.data(), GL_DYNAMIC_DRAW);
	}
}

void OutdoorWater::initialiseGL()
{
	if (glInitialised_) return;
	glGenVertexArrays(1, &vao_);
	glGenBuffers(1, &vertexBuffer_);
	glGenVertexArrays(1, &bankVao_);
	glGenBuffers(1, &bankVertexBuffer_);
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
	glBindVertexArray(bankVao_);
	glBindBuffer(GL_ARRAY_BUFFER, bankVertexBuffer_);
	glBufferData(GL_ARRAY_BUFFER,
		static_cast<GLsizeiptr>(bankVertices_.size() * sizeof(Vertex)),
		bankVertices_.data(), GL_DYNAMIC_DRAW);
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

void OutdoorWater::draw(GLuint texturemodeID) const
{
	if (!glInitialised_ || vertexCount_ == 0) return;
	// The terrain now supplies the recessed river banks. Drawing the old
	// detached bank ribbons made the stream read as a painted road.
	glUniform1ui(texturemodeID, 2u);
	glBindVertexArray(vao_);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture_);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, vertexCount_);
	glBindTexture(GL_TEXTURE_2D, 0);
	glUniform1ui(texturemodeID, 0u);
	glBindVertexArray(0);
}
