#include "voxel/Generation.hpp"
#include <Log.hpp>

namespace V {
	int BiomeTables::Quantize(const float v, const int levels) {
		float t = (v + 1.0f) * 0.5f;
		int q = (int)glm::floor(t * levels);
		return glm::clamp(q, 0, levels - 1);
	}

	int BiomeTables::Quantize2D(const float a, const float b, const int aLevels, const int bLevels) {
		int qa = Quantize(a, aLevels);
		int qb = Quantize(b, bLevels);
		return qb * aLevels + qa;
	}

	TerrainShape::TerrainShape(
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
		const float isoLevel) : 
		continentalness(continentalness),
		erosion(erosion),
		peaksValleys(peaksValleys),
		temperature(temperature),
		humidity(humidity),
		terrain(terrain),
		caves(caves),
		tunnels(tunnels),
		undergroundVoxel(undergroundVoxel),
		squashFactor(squashFactor),
		surfaceHeight(surfaceHeight),
		surfaceThickness(surfaceThickness),
		seaLevel(seaLevel),
		isoLevel(isoLevel) {
	}

	Generation::Generation(const GenerationSettings& settings) : settings(settings) {}

	const std::vector<HeightMapData> Generation::GenerateChunkHeightMap(const glm::ivec2& chunkCoordXZ) {
		const glm::ivec3 chunkCoord = {chunkCoordXZ.x, 0, chunkCoordXZ.y};

		std::vector<HeightMapData> chunkHeightMap;
		chunkHeightMap.resize(CHUNK_SIZE * CHUNK_SIZE);

		for (int x = 0; x < CHUNK_SIZE; ++x) {
			for (int z = 0; z < CHUNK_SIZE; ++z) {
				glm::vec3 position = ChunkHelper::LocalVoxelToPosition(chunkCoord, {x, 0, z});
				int index = x + z * CHUNK_SIZE;
				chunkHeightMap[index] = GetTerrainHeightData({position.x, position.z});
			}
		}

		return chunkHeightMap;
	}

	Chunk Generation::GenerateChunk(const glm::ivec3& chunkCoord, const std::vector<HeightMapData>& heightMap) {
		Chunk chunk = Chunk(chunkCoord);

		for (int x = 0; x < CHUNK_SIZE; ++x) {
			for (int z = 0; z < CHUNK_SIZE; ++z) {
				glm::ivec3 localVoxelXZ = {x, 0, z};
				glm::vec3 position = ChunkHelper::LocalVoxelToPosition(chunkCoord, localVoxelXZ);
				int index = x + z * CHUNK_SIZE;
				const HeightMapData heightData = heightMap[index];

				for (int y = 0; y < CHUNK_SIZE; ++y) {
					position.y += WORLD_VOXEL_SIZE;
					VoxelID id = GetTerrainShapeValue(heightData, position);
					chunk.chunkData.Insert({x,y,z}, id);
				}
			}
		}

		return chunk;
	}

	const HeightMapData Generation::GetTerrainHeightData(const glm::vec2& positionXZ) {		
		// CONTINENTALNESS

		// Takes voronoi cells and morphs them with simplex to create more natural continent shapes
		// But also more expensive to compute
		float worley = settings.shape.continentalness.noise.WorleyVoronoi(positionXZ * 0.001f);
		worley = glm::clamp(worley, 0.0f, 1.0f);
		float continentalness = Noise::RemapMinusOneToOne(worley);
		float sample = settings.shape.continentalness.noise.SampleSimplex(positionXZ * 10.0f);
		continentalness += sample + 0.5f;
		float continentalnessValue = settings.shape.continentalness.spline.Evaluate(Noise::RemapZeroToOne(continentalness));
		
		// Simple but good results, more rolling hills
		// float continentalness = settings.shape.continentalness.noise.SampleSimplex(voxelXZ * 10.0f);
		// float continentalnessValue = settings.shape.continentalness.spline.Evaluate(Noise::RemapZeroToOne(continentalness));
		
		// EROSION
		float erosion = settings.shape.erosion.noise.SampleSimplex(positionXZ);
		float erosionValue = settings.shape.erosion.spline.Evaluate(Noise::RemapZeroToOne(erosion));

		// PEAKS AND VALLEYS
		float pv = settings.shape.peaksValleys.noise.SampleSimplex(positionXZ);
		float pvValue = settings.shape.erosion.spline.Evaluate(Noise::RemapZeroToOne(pv));

		// Final height calculation
		float height = settings.shape.surfaceHeight + continentalnessValue + erosionValue + pvValue;

		// Temperature
		float temperature = settings.shape.temperature.SampleSimplex(positionXZ);

		// Humidity
		float humidity = settings.shape.humidity.SampleSimplex(positionXZ);

		HeightMapData data;
		data.terrainHeight = height;
		data.continentalness = continentalness;
		data.erosion = erosion;
		data.pv = pv;
		data.temperature = temperature;
		data.humidity = humidity;
		return data;
	}

	const BiomeID Generation::GetBiome(const HeightMapData& heightData) {
		int typeIndex = BiomeTables::Quantize2D(heightData.continentalness, heightData.erosion, settings.biomeTables.biomeTypeContinentalnessLevels, settings.biomeTables.biomeTypeErosionLevels);
		BiomeType biomeType = settings.biomeTables.biomeTypeTable[typeIndex];

		switch (biomeType) {
		case BiomeType::MIDDLE: {
			int middleIndex = BiomeTables::Quantize2D(heightData.temperature, heightData.humidity, settings.biomeTables.middleBiomeTable.aLevels, settings.biomeTables.middleBiomeTable.bLevels);	
			return settings.biomeTables.middleBiomeTable.biomeTable[middleIndex];	
		}
		case BiomeType::PEAK: {
			int peakIndex = BiomeTables::Quantize2D(heightData.temperature, heightData.humidity, settings.biomeTables.peakBiomeTable.aLevels, settings.biomeTables.peakBiomeTable.bLevels);	
			return settings.biomeTables.peakBiomeTable.biomeTable[peakIndex];
		}
		default: {
			APP_ERROR("Failed to get biome id");
			return BiomeID::PLAINS;
		}
		}
	}

	const VoxelID Generation::GetSurfaceFromBiome(const BiomeID id) {
		switch (id) {
		case BiomeID::PLAINS:
			return VoxelID::GRASS;
		case BiomeID::FOREST:
			return VoxelID::GRASS;
		case BiomeID::SNOWY:
			return VoxelID::SNOW;
		case BiomeID::SNOWY_FOREST:
			return VoxelID::SNOW;
		case BiomeID::DESERT:
			return VoxelID::SAND;
		case BiomeID::MOUNTAIN:
			return VoxelID::STONE;
		default: {
			APP_ERROR("Failed to get voxel id");
			return VoxelID::DIRT;
		}
		}
	}

	VoxelID Generation::GetTerrainShapeValue(const HeightMapData& heightData, const glm::vec3& position) {
		float t;
		if (heightData.terrainHeight == 0.0f) {
			// Incase any divides by zero
			t = 1.0f - position.y;
		} else if (heightData.terrainHeight < 0.0f) {
			// If height is negative it causes t to explode
			float positiveHeight = glm::abs(heightData.terrainHeight);
			float newPosY = position.y - heightData.terrainHeight;
			t = 1.0f - (newPosY / positiveHeight);
		} else {
			// When normal
			t = 1.0f - (position.y / heightData.terrainHeight);
		}

		float density = settings.shape.terrain.Simplex3D(position * 0.1f);
		density += t * settings.shape.squashFactor;

		if (settings.shape.isoLevel > density) {
			if (position.y < settings.shape.seaLevel)
				return VoxelID::WATER;
			
			return VoxelID::AIR;
		}

		const float depth = heightData.terrainHeight - position.y;
		const float caveDepth = glm::clamp((depth / settings.shape.surfaceThickness), 0.0f, 1.0f);

		// CAVES
		float caves = settings.shape.caves.SampleSimplex(position) * caveDepth;
		if (caves > 0.65f)
			return VoxelID::AIR;

		const float tunnelDepth = glm::clamp((depth / settings.shape.surfaceThickness), 0.75f, 1.0f);

		// TUNNELS
		float a = settings.shape.tunnels.SampleSimplex(position * 0.02f) * tunnelDepth;
		float b = settings.shape.tunnels.SampleSimplex(position * 0.05f) * tunnelDepth;
		a = Noise::RemapZeroToOne(a);
		b = Noise::RemapZeroToOne(b);
		float combined = a * 0.75f + b * 0.25f;
		if (combined > 0.7f)
			return VoxelID::AIR;

		if (depth < settings.shape.surfaceThickness) {
			BiomeID id = GetBiome(heightData);
			return GetSurfaceFromBiome(id);
		}
		return settings.shape.undergroundVoxel;
	}
}