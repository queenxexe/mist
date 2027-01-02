#pragma once
#include "voxel/Chunk.hpp"
#include "types/Spline.hpp"
#include "types/Noise.hpp"

namespace V {
	struct NoiseSpline {
	public:
		NoiseSpline() {}

		Noise noise;
		Spline<float> spline;
	};

	struct TerrainShape {
	public:
		TerrainShape() {}
		TerrainShape(
			const NoiseSpline& continentalness, 
			const NoiseSpline& erosion, 
			const NoiseSpline& peaksValleys,
			const Noise& terrain,
			const Noise& caves,
			const Noise& tunnels,
			const VoxelID surfaceVoxel, 
			const VoxelID undergroundVoxel,
			const float squashFactor,
			const int surfaceHeight,
			const int surfaceThickness,
			const int seaLevel,
			const float isoLevel
		);

		NoiseSpline continentalness;
		NoiseSpline erosion;
		NoiseSpline peaksValleys;
		Noise terrain;
		Noise caves;
		Noise tunnels;
		VoxelID surfaceVoxel;
		VoxelID undergroundVoxel;
		float squashFactor;
		int surfaceHeight;			// World voxel height
		int surfaceThickness;		// World voxel height
		int seaLevel;				// World voxel height
		float isoLevel;
	};

	struct GenerationSettings {
	public:
		GenerationSettings() {}

		TerrainShape shape;			// Terrain pass 0
	};
	
	class Generation {
	public:
		Generation() {}
		Generation(const GenerationSettings& settings);

		const std::vector<float> GenerateChunkHeightMap(const glm::ivec2& chunkCoord);
		Chunk GenerateChunk(const glm::ivec3& chunkCoord, const std::vector<float>& heightMap);

		GenerationSettings settings;
	private:
		const float GetTerrainShapeHeight(const glm::vec2& positionXZ);
		VoxelID GetTerrainShapeValue(const float terrainHeight, const glm::vec3& position);
	};
}