#include "river_profile.h"
#include "outdoor_vegetation.h"

#include <chrono>
#include <cmath>
#include <random>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace
{
constexpr float Pi = 3.14159265358979323846f;



void addVertex(std::vector<float>& vertices, const glm::vec3& position,
	const glm::vec4& colour, const glm::vec3& normal)
{
	vertices.insert(vertices.end(), { position.x, position.y, position.z,
		colour.r, colour.g, colour.b, colour.a,
		normal.x, normal.y, normal.z });
}

void addTriangle(std::vector<float>& vertices, const glm::vec3& a,
	const glm::vec3& b, const glm::vec3& c, const glm::vec4& colour)
{
	const glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));
	addVertex(vertices, a, colour, normal);
	addVertex(vertices, b, colour, normal);
	addVertex(vertices, c, colour, normal);
}

std::vector<float> makeCylinder(float radius, float height, int segments,
	const glm::vec4& colour)
{
	std::vector<float> vertices;
	const glm::vec3 bottom(0.0f, 0.0f, 0.0f);
	const glm::vec3 top(0.0f, height, 0.0f);
	for (int i = 0; i < segments; ++i)
	{
		const float a0 = 2.0f * Pi * static_cast<float>(i) / segments;
		const float a1 = 2.0f * Pi * static_cast<float>(i + 1) / segments;
		const glm::vec3 p0(radius * std::cos(a0), 0.0f, radius * std::sin(a0));
		const glm::vec3 p1(radius * std::cos(a1), 0.0f, radius * std::sin(a1));
		const glm::vec3 q0(radius * std::cos(a0), height, radius * std::sin(a0));
		const glm::vec3 q1(radius * std::cos(a1), height, radius * std::sin(a1));
		addTriangle(vertices, p0, p1, q1, colour);
		addTriangle(vertices, p0, q1, q0, colour);
		addTriangle(vertices, bottom, p1, p0, colour);
		addTriangle(vertices, top, q0, q1, colour);
	}
	return vertices;
}

std::vector<float> makeLowPolyEllipsoid(const glm::vec3& radii, int rings,
	int segments, const glm::vec4& colour)
{
	std::vector<float> vertices;
	for (int ring = 0; ring < rings; ++ring)
	{
		const float phi0 = -0.5f * Pi + Pi * static_cast<float>(ring) / rings;
		const float phi1 = -0.5f * Pi + Pi * static_cast<float>(ring + 1) / rings;
		for (int segment = 0; segment < segments; ++segment)
		{
			const float t0 = 2.0f * Pi * static_cast<float>(segment) / segments;
			const float t1 = 2.0f * Pi * static_cast<float>(segment + 1) / segments;
			auto point = [&](float phi, float theta)
			{
				return glm::vec3(radii.x * std::cos(phi) * std::cos(theta),
					radii.y * std::sin(phi),
					radii.z * std::cos(phi) * std::sin(theta));
			};
			const glm::vec3 a = point(phi0, t0);
			const glm::vec3 b = point(phi0, t1);
			const glm::vec3 c = point(phi1, t1);
			const glm::vec3 d = point(phi1, t0);
			addTriangle(vertices, a, b, c, colour);
			addTriangle(vertices, a, c, d, colour);
		}
	}
	return vertices;
}

// A single, slightly irregular crown reads more naturally than several
// overlapping spheres.  The ring radii vary gently around the crown so the
// silhouette remains low-poly while avoiding a perfect geometric ball.
std::vector<float> makeTreeCanopy(const glm::vec4& colour)
{
	struct Ring { float y; float rx; float rz; };
	const Ring rings[] = {
		{ -1.02f, 0.18f, 0.16f },
		{ -0.76f, 0.58f, 0.52f },
		{ -0.30f, 0.88f, 0.78f },
		{  0.22f, 0.98f, 0.84f },
		{  0.66f, 0.72f, 0.62f },
		{  0.94f, 0.30f, 0.26f }
	};
	constexpr int segments = 9;
	std::vector<float> vertices;
	for (int ring = 0; ring < 5; ++ring)
	{
		for (int segment = 0; segment < segments; ++segment)
		{
			const float a0 = 2.0f * Pi * static_cast<float>(segment) / segments
				+ 0.09f * static_cast<float>(ring);
			const float a1 = 2.0f * Pi * static_cast<float>(segment + 1) / segments
				+ 0.09f * static_cast<float>(ring + 1);
			auto point = [&](const Ring& r, float angle)
			{
				const float wobble = 0.94f + 0.07f *
					std::sin(angle * 2.0f + static_cast<float>(ring) * 0.8f);
				return glm::vec3(r.rx * wobble * std::cos(angle), r.y,
					r.rz * wobble * std::sin(angle));
			};
			const glm::vec3 a = point(rings[ring], a0);
			const glm::vec3 b = point(rings[ring], a1);
			const glm::vec3 c = point(rings[ring + 1], a1);
			const glm::vec3 d = point(rings[ring + 1], a0);
			addTriangle(vertices, a, b, c, colour);
			addTriangle(vertices, a, c, d, colour);
		}
	}
	const glm::vec3 bottom(0.0f, rings[0].y, 0.0f);
	const glm::vec3 top(0.0f, rings[5].y, 0.0f);
	for (int segment = 0; segment < segments; ++segment)
	{
		const float a0 = 2.0f * Pi * static_cast<float>(segment) / segments;
		const float a1 = 2.0f * Pi * static_cast<float>(segment + 1) / segments;
		const glm::vec3 p0 = glm::vec3(rings[0].rx * std::cos(a0), rings[0].y,
			rings[0].rz * std::sin(a0));
		const glm::vec3 p1 = glm::vec3(rings[0].rx * std::cos(a1), rings[0].y,
			rings[0].rz * std::sin(a1));
		const glm::vec3 q0 = glm::vec3(rings[5].rx * std::cos(a0), rings[5].y,
			rings[5].rz * std::sin(a0));
		const glm::vec3 q1 = glm::vec3(rings[5].rx * std::cos(a1), rings[5].y,
			rings[5].rz * std::sin(a1));
		addTriangle(vertices, bottom, p1, p0, colour);
		addTriangle(vertices, top, q0, q1, colour);
	}
	return vertices;
}
}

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
	addPlants(terrain, random, PlantKind::Tree, 45, 1.0f, 2.0f);
	addPlants(terrain, random, PlantKind::Bush, 55, 0.55f, 1.25f);
	addPlants(terrain, random, PlantKind::Flower, 120, 0.20f, 0.48f);
	addPlants(terrain, random, PlantKind::Grass, 420, 0.42f, 0.90f);
	// Small drifts framing the approach and the river. Leave the path open.
    std::uniform_real_distribution<float> offset(-1.f,1.f);
    for(int i=0;i<54;i++){
        float x=offset(random)*21.f;
        float z=river::centre(x,seed_)+ (i%2?1.f:-1.f)*(river::width(x,seed_)+1.5f);
        if(i<16){x=-7.f-i*1.27f;z=(i%2?1.f:-1.f)*5.3f;}
        else if(i<31){x=offset(random)*12.f;z=-12.5f+offset(random)*1.65f;}
        for(int j=0;j<4;j++){
            float px=x+offset(random)*1.25f,pz=z+offset(random)*.84f;
            if(isReserved(px,pz)) continue;
            instances_.push_back({PlantKind::Flower,{px,terrain.getGroundHeight(px,pz),pz},
                .56f+.19f*offset(random),offset(random)*3.14f});
        }
    }
    return seed_;
}

bool OutdoorVegetation::isReserved(float x, float z) const
{
	// Cabin footprint around the origin.
	if (x >= -11.0f && x <= 11.0f && z >= -9.0f && z <= 9.0f) return true;

	// The path leaves the left-hand door towards -X.
	if (x >= -32.0f && x <= -4.0f && z >= -3.5f && z <= 3.5f) return true;

	// Keep the player spawn area clear even if the cabin is later resized.
	const float spawnDistanceSquared = x * x + (z + 14.0f) * (z + 14.0f);
	if (spawnDistanceSquared < 25.0f) return true;

	// Leave a clear channel for the procedural stream in front of the window.
	return std::abs(z-river::centre(x,seed_)) < river::width(x,seed_)+1.6f;
}

void OutdoorVegetation::addPlants(const OutdoorTerrain& terrain, std::mt19937& random,
	PlantKind kind, int count, float minScale, float maxScale)
{
	std::uniform_real_distribution<float> coordinate(-88.0f, 88.0f);
	std::uniform_real_distribution<float> scale(minScale, maxScale);
	std::uniform_real_distribution<float> rotation(0.0f, 6.28318530718f);
	const int clusterCount = kind == PlantKind::Tree ? 9
		: (kind == PlantKind::Bush ? 14 : (kind == PlantKind::Flower ? 18 : 30));
	const float clusterSpread = kind == PlantKind::Tree ? 17.0f
		: (kind == PlantKind::Bush ? 8.0f : (kind == PlantKind::Flower ? 6.0f : 4.5f));
	std::normal_distribution<float> clusterOffset(0.0f, clusterSpread);
	std::uniform_int_distribution<int> clusterIndex(0, clusterCount - 1);
	std::vector<glm::vec2> clusterCentres;
	clusterCentres.reserve(clusterCount);
	for (int cluster = 0; cluster < clusterCount; ++cluster)
	{
		for (int attempt = 0; attempt < 40; ++attempt)
		{
			const float x = coordinate(random);
			const float z = coordinate(random);
			if (!isReserved(x, z))
			{
				clusterCentres.emplace_back(x, z);
				break;
			}
		}
	}

	int accepted = 0;
	int attempts = 0;
	while (accepted < count && attempts < count * 30)
	{
		++attempts;
		float x = coordinate(random);
		float z = coordinate(random);
		// Most samples come from a nearby cluster, with occasional free samples
		// preserving a natural transition between groups.
		if (!clusterCentres.empty() && attempts % 5 != 0)
		{
			const glm::vec2& centre = clusterCentres[clusterIndex(random)];
			x = centre.x + clusterOffset(random);
			z = centre.y + clusterOffset(random);
		}
		if (x < -88.0f || x > 88.0f || z < -88.0f || z > 88.0f) continue;
		if (isReserved(x, z)) continue;

		const float groundHeight = terrain.getGroundHeight(x, z);
		const float slopeUp = terrain.getGroundNormal(x, z).y;
		// Avoid placing low vegetation on the steepest high mountain areas. The
		// terrain module still owns the final height query.
		if (kind != PlantKind::Tree && groundHeight > 13.0f) continue;
		if (kind == PlantKind::Tree && slopeUp < 0.62f) continue;
		if (kind != PlantKind::Tree && slopeUp < 0.78f) continue;

		instances_.push_back({ kind, glm::vec3(x, groundHeight, z), scale(random), rotation(random) });
		++accepted;
	}
}

void OutdoorVegetation::createMesh(Mesh& mesh, const std::vector<float>& vertices)
{
	if (vertices.empty()) return;
	glGenVertexArrays(1, &mesh.vao);
	glGenBuffers(1, &mesh.vbo);
	glBindVertexArray(mesh.vao);
	glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
	glBufferData(GL_ARRAY_BUFFER,
		static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
		vertices.data(), GL_STATIC_DRAW);
	const GLsizei stride = static_cast<GLsizei>(10 * sizeof(float));
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, stride,
		reinterpret_cast<void*>(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride,
		reinterpret_cast<void*>(7 * sizeof(float)));
	glEnableVertexAttribArray(2);
	mesh.vertexCount = static_cast<GLsizei>(vertices.size() / 10);
	glBindVertexArray(0);
}

void OutdoorVegetation::initialiseGL()
{
	if (trunkMesh_.vao != 0) return;
	createMesh(trunkMesh_, makeCylinder(0.32f, 1.0f, 8,
		glm::vec4(0.30f, 0.14f, 0.05f, 1.0f)));
	createMesh(stemMesh_, makeCylinder(0.10f, 1.0f, 6,
		glm::vec4(0.16f, 0.48f, 0.08f, 1.0f)));
	createMesh(canopyMesh_, makeTreeCanopy(glm::vec4(0.08f, 0.38f, 0.06f, 1.0f)));
	createMesh(bushMesh_, makeLowPolyEllipsoid(glm::vec3(0.82f, 0.72f, 0.82f), 5, 10,
		glm::vec4(0.14f, 0.45f, 0.07f, 1.0f)));
	createMesh(flowerMesh_, makeLowPolyEllipsoid(glm::vec3(0.24f, 0.16f, 0.24f), 3, 8,
		glm::vec4(0.92f, 0.40f, 0.08f, 1.0f)));
    // Batch an entire tuft into one draw, including blades, stems and petals.
    for(bool reed:{false,true}){
        std::vector<float> tuft;
        for(int i=0;i<19;i++){
            float a=i*2.4f;
            glm::vec3 dir(std::cos(a),0,std::sin(a)), right(-dir.z,0,dir.x);
            glm::vec3 foot=dir*(i*.023f);
            glm::vec3 tip=foot+dir*.24f+glm::vec3(0,(reed?1.1f:.49f)*(.68f+.32f*std::cos(a*3)),0);
            glm::vec4 leaf(.27f+.1f*std::sin(a),.57f+.16f*std::cos(a),.13f,1);
            addTriangle(tuft,foot-right*.056f,foot+right*.056f,tip,leaf);
            addTriangle(tuft,foot+right*.056f,foot-right*.056f,tip,leaf);
            if(i%4) continue;
            glm::vec3 top=foot+glm::vec3(0,reed?1.28f:.58f+.16f*std::sin(a),0);
            auto part=[&](glm::vec3 centre,glm::vec3 radii,glm::vec4 colour){
                auto mesh=makeLowPolyEllipsoid(radii,3,6,colour);
                for(size_t k=0;k<mesh.size();k+=10){
                    mesh[k]+=centre.x;mesh[k+1]+=centre.y;mesh[k+2]+=centre.z;
                }
                tuft.insert(tuft.end(),mesh.begin(),mesh.end());
            };
            part((foot+top)*.5f,{.017f,top.y*.56f,.017f},leaf);
            if(reed) part(top,{.054f,.19f,.054f},{.44,.22,.075,1});
            else {
                glm::vec4 petals=i%3==0?glm::vec4(.98,.94,.81,1):glm::vec4(.86,.39,.73,1);
                for(int j=0;j<5;j++){
                    float t=j*1.256637f;
                    part(top+glm::vec3(.082f*cos(t),0,.082f*sin(t)),{.067,.046,.067},petals);
                }
                part(top+glm::vec3(0,.036,0),{.065,.042,.065},{1,.68,.06,1});
            }
        }
        createMesh(reed?reedMesh_:meadowMesh_,tuft);
    }

	std::vector<float> grassVertices;
	const glm::vec4 grassColour(0.16f, 0.52f, 0.08f, 1.0f);
	for (int blade = 0; blade < 4; ++blade)
	{
		const float a = 1.5707963f * static_cast<float>(blade);
		const glm::vec3 side(std::cos(a) * 0.045f, 0.0f, std::sin(a) * 0.045f);
		const glm::vec3 base(0.0f, 0.0f, 0.0f);
		const glm::vec3 tip(std::cos(a + 0.25f) * 0.10f, 0.78f,
			std::sin(a + 0.25f) * 0.10f);
		addTriangle(grassVertices, base - side, base + side, tip, grassColour);
		addTriangle(grassVertices, base + side, base - side, tip, grassColour);
	}
	createMesh(grassMesh_, grassVertices);
}

void OutdoorVegetation::drawPlant(const PlantInstance& plant, const glm::mat4& view,
	GLuint modelID, GLuint normalmatrixID, GLuint tintID) const
{
	if (trunkMesh_.vao == 0) return;
	const glm::mat4 base = glm::rotate(glm::translate(glm::mat4(1.0f), plant.position),
		plant.rotationY, glm::vec3(0.0f, 1.0f, 0.0f));
	const float s = plant.scale;
	const float tone = 0.5f + 0.5f * std::sin(plant.position.x * 0.17f
		+ plant.position.z * 0.11f + plant.rotationY * 1.7f);
	auto setTint = [&](const glm::vec3& tint)
	{
		glUniform3fv(tintID, 1, glm::value_ptr(tint));
	};
	auto drawMesh = [&](const Mesh& mesh, const glm::mat4& transform)
	{
		const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(view * transform)));
		glUniformMatrix4fv(modelID, 1, GL_FALSE, glm::value_ptr(transform));
		glUniformMatrix3fv(normalmatrixID, 1, GL_FALSE, glm::value_ptr(normalMatrix));
		glBindVertexArray(mesh.vao);
		glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
	};

	if(plant.kind==PlantKind::Flower && s>.48f){
        float distance=std::abs(plant.position.z-river::centre(plant.position.x,seed_));
        bool reed=distance<river::width(plant.position.x,seed_)+2.42f;
        drawMesh(reed?reedMesh_:meadowMesh_,glm::scale(base,glm::vec3(s)));
    }
    else if (plant.kind == PlantKind::Tree)
	{
		const glm::vec3 branchAxis(0.0f, 0.0f, 1.0f);
		setTint(glm::vec3(0.92f, 0.78f, 0.62f));
		drawMesh(trunkMesh_, glm::scale(glm::translate(base, glm::vec3(0.0f, 0.0f, 0.0f)),
			glm::vec3(0.16f * s, 1.45f * s, 0.16f * s)));
		// Two angled limbs break the single-stick silhouette and support the
		// separate foliage lobes.
		drawMesh(trunkMesh_, glm::scale(glm::rotate(glm::translate(base,
			glm::vec3(0.0f, 0.72f * s, 0.0f)), -0.55f, branchAxis),
			glm::vec3(0.075f * s, 0.78f * s, 0.075f * s)));
		drawMesh(trunkMesh_, glm::scale(glm::rotate(glm::translate(base,
			glm::vec3(0.0f, 0.98f * s, 0.0f)), 0.48f, branchAxis),
			glm::vec3(0.07f * s, 0.68f * s, 0.07f * s)));
		setTint(glm::vec3(0.56f + 0.16f * tone, 0.72f + 0.14f * tone,
			0.38f + 0.10f * tone));
		drawMesh(canopyMesh_, glm::scale(glm::translate(base,
			glm::vec3(0.0f, 1.72f * s, 0.0f)),
			glm::vec3(0.88f * s, 0.98f * s, 0.88f * s)));
	}
	else if (plant.kind == PlantKind::Bush)
	{
		setTint(glm::vec3(0.42f + 0.14f * tone, 0.64f + 0.16f * tone,
			0.22f + 0.10f * tone));
		// A low central dome and one offset lobe give the shrub a readable
		// silhouette without creating a pile of disconnected rocks.
		drawMesh(bushMesh_, glm::scale(glm::translate(base,
			glm::vec3(0.0f, 0.50f * s, 0.0f)), glm::vec3(s, s, s)));
		drawMesh(bushMesh_, glm::scale(glm::translate(base,
			glm::vec3(0.34f * s, 0.68f * s, 0.12f * s)),
			glm::vec3(0.64f * s, 0.78f * s, 0.64f * s)));
	}
	else
	{
		if (plant.kind == PlantKind::Flower)
		{
			setTint(glm::vec3(0.82f + 0.18f * tone, 0.72f + 0.28f * tone,
				0.62f + 0.30f * tone));
			drawMesh(stemMesh_, glm::scale(glm::translate(base, glm::vec3(0.0f, 0.0f, 0.0f)),
				glm::vec3(0.06f * s, 0.6f * s, 0.06f * s)));
			drawMesh(flowerMesh_, glm::scale(glm::translate(base, glm::vec3(0.0f, 0.6f * s, 0.0f)),
				glm::vec3(s, s, s)));
		}
		else
		{
			setTint(glm::vec3(0.72f + 0.18f * tone, 0.90f + 0.14f * tone,
				0.46f + 0.24f * tone));
			drawMesh(grassMesh_, glm::scale(base, glm::vec3(s, s, s)));
		}
	}
	setTint(glm::vec3(1.0f));
	glBindVertexArray(0);
}
