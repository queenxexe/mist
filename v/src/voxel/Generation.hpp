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

	struct BiomeDefinition {
	public:
		BiomeDefinition() {}

		std::vector<BiomeID> biomeTable;
		int aLevels;
		int bLevels;
	};

	struct BiomeTables {
	public:
		BiomeTables() {}

		std::vector<BiomeType> biomeTypeTable;	// 2D table that takes continentalness and erosion
		int biomeTypeContinentalnessLevels;
		int biomeTypeErosionLevels;

		BiomeDefinition middleBiomeTable;		// 2D table that takes temperature and humidity
		BiomeDefinition peakBiomeTable;			// 2D table that takes temperature and humidity

		static int Quantize(const float v, const int levels);
		static int Quantize2D(const float a, const float b, const int aLevels, const int bLevels);
	};

	struct HeightMapData {
	public:
		float terrainHeight;
		float continentalness;
		float erosion;
		float pv;
		float temperature;
		float humidity;
	};

	struct TerrainShape {
	public:
		TerrainShape() {}
		TerrainShape(
			const NoiseSpline& continentalness, 
			const NoiseSpline& erosion, 
			const NoiseSpline& peaksValleys,
			const Noise& temperature,
			const Noise& humidity,
			const Noise& terrain,
			const Noise& caves,
			const Noise& tunnels,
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
		Noise temperature;
		Noise humidity;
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

		BiomeTables biomeTables;
		TerrainShape shape;			// Terrain pass 0
	};
	
	class Generation {
	public:
		Generation() {}
		Generation(const GenerationSettings& settings);

		const std::vector<HeightMapData> GenerateChunkHeightMap(const glm::ivec2& chunkCoord);
		Chunk GenerateChunk(const glm::ivec3& chunkCoord, const std::vector<HeightMapData>& heightMap);

		GenerationSettings settings;
	private:
		const HeightMapData GetTerrainHeightData(const glm::vec2& positionXZ);
		const BiomeID GetBiome(const HeightMapData& heightData);
		const VoxelID GetSurfaceFromBiome(const BiomeID id);
		VoxelID GetTerrainShapeValue(const HeightMapData& heightData, const glm::vec3& position);
	};
}