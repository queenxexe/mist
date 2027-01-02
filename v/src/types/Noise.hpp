#pragma once
#include<Math.hpp>

namespace V {
	struct Noise {
	public:
		// Returns a determistic value based on position (-1 to 1) 
		float Simplex1D(const float x);
		// Returns a determistic value based on position (-1 to 1) 
		float Simplex2D(const glm::vec2& pos);
		// Returns a determistic value based on position (-1 to 1) 
		float Simplex3D(const glm::vec3& pos);
		// Returns a determistic value based on position (0 to 1) 
		float WorleyVoronoi(const glm::vec2& p);
		// Returns a determistic value based on position (0 to 1) 
		float WorleyVoronoi(const glm::vec3& p);
		// Returns a determistic value based on position (0 to 1) 
		float CellValueVoronoi(const glm::vec2& p);
		// Returns a determistic value based on position (0 to 1) 
		float CellValueVoronoi(const glm::vec3& p);
		
		// Returns a determistic value based on position (-1 to 1) 
		float SampleSimplex(const glm::vec2& p);
		// Returns a determistic value based on position (-1 to 1) 
		float SampleSimplex(const glm::vec3& p);
		// Returns a determistic value based on position (-1 to 1) 
		float SampleWarpedSimplex(const glm::vec2& p, const float warpStrength);
		// Returns a determistic value based on position (-1 to 1) 
		float SampleWarpedSimplex(const glm::vec3& p, const float warpStrength);

		// Remaps (0 to 1) into (-1 to 1)
		inline static float RemapMinusOneToOne(const float value) { return value * 2.0f - 1.0f; }
		// Remaps (-1 to 1) into (0 to 1) 
		inline static float RemapZeroToOne(const float value) { return (value + 1.0f) * 0.5f; }

		// Determines the noise pattern
		uint seed;
		// How many layers of noise which add more detail to the result at cost being more expensive to compute
		uint octaves;
		// How much each octave influences the last
		float persistence;
		// The frequency between each octave
		float lacunarity;
		// Noise scaling
		float scale;
	};
}