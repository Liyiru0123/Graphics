#include "river_profile.h"
#include "outdoor_water.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace
{
constexpr float Pi = 3.14159265358979323846f;


}

void OutdoorWater::regenerate(const OutdoorTerrain& terrain)
{
	vertices_.clear();
	constexpr int segmentCount = 360;
    vertices_.reserve((segmentCount+1)*2);
    for(int i=0;i<=segmentCount;i++){
        float x=-90.f+i*.5f;
        for(float side:{-1.f,1.f}){
            float z=river::centre(x,terrain.seed())+side*river::width(x,terrain.seed());
            float tone=.92f+.08f*std::sin(x*.19f);
            vertices_.push_back({glm::vec3(x,.014f,z),glm::vec4(.055f*tone,.30f*tone,.46f*tone,1.f),
                glm::vec3(0,1,0),glm::vec2(.5f+.5f*side,x*.26f)});
        }
    }
    vertexCount_=static_cast<GLsizei>(vertices_.size());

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
