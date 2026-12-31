#pragma once
#include<Math.hpp>

namespace V {
	struct Noise {
	public:
		float Simplex2D(const glm::vec2& pos);
		float Simplex3D(const glm::vec3& pos);
		float WorleyVoronoi(const glm::vec2& p);
		float WorleyVoronoi(const glm::vec3& p);

		float SampleSimplex(const glm::vec2& p);
		float SampleSimplex(const glm::vec3& p);

		uint seed;
		uint octaves;
		float persistence;
		float lacunarity;
		float scale;
	};
}