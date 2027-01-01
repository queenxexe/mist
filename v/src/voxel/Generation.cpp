#include "voxel/Generation.hpp"
#include <Log.hpp>

namespace V {
	TerrainShape::TerrainShape(
		const NoiseSpline& continentalness, 
		const NoiseSpline& erosion, 
		const NoiseSpline& peaksValleys, 
		const VoxelID surfaceVoxel, 
		const VoxelID undergroundVoxel,
		const int surfaceHeight,
		const int surfaceThickness,
		const int seaLevel,
		const float isoLevel) : 
		continentalness(continentalness),
		erosion(erosion),
		peaksValleys(peaksValleys),
		surfaceVoxel(surfaceVoxel),
		undergroundVoxel(undergroundVoxel),
		surfaceHeight(surfaceHeight),
		surfaceThickness(surfaceThickness),
		seaLevel(seaLevel),
		isoLevel(isoLevel) {
	}

	Generation::Generation(const GenerationSettings& settings) : settings(settings) {}

	Chunk Generation::GenerateChunk(const glm::ivec3& chunkCoord) {
		Chunk chunk = Chunk(chunkCoord);
		for (int x = 0; x < CHUNK_SIZE; ++x) {
			for (int y = 0; y < CHUNK_SIZE; ++y) {
				for (int z = 0; z < CHUNK_SIZE; ++z) {
					glm::ivec3 localVoxel = {x,y,z};
					glm::vec3 position = ChunkHelper::LocalVoxelToPosition(chunkCoord, localVoxel);
					VoxelID id = GetTerrainShapeValue(position);
					chunk.chunkData.Insert(localVoxel, id);
				}
			}
		}

		return chunk;
	}

	VoxelID Generation::GetTerrainShapeValue(const glm::vec3& position) {
		const glm::vec2 pos = glm::vec2(position.x, position.z);
		
		// CONTINENTALNESS

		// Takes voronoi cells and morphs them with simplex to create more natural continent shapes
		// But also more expensive to compute
		float worley = settings.shape.continentalness.noise.WorleyVoronoi(pos * 0.001f);
		worley = glm::clamp(worley, 0.0f, 1.0f);
		float continentalness = Noise::RemapMinusOneToOne(worley);
		float sample = settings.shape.continentalness.noise.SampleSimplex(pos * 10.0f);
		continentalness += sample + 0.5f;
		float continentalnessValue = settings.shape.continentalness.spline.Evaluate(Noise::RemapZeroToOne(continentalness));
		
		// Simple but good results, more rolling hills
		// float continentalness = settings.shape.continentalness.noise.SampleSimplex(pos * 10.0f);
		// float continentalnessValue = settings.shape.continentalness.spline.Evaluate(Noise::RemapZeroToOne(continentalness));
		
		// EROSION
		float erosion = settings.shape.erosion.noise.SampleSimplex(pos);
		float erosionValue = settings.shape.erosion.spline.Evaluate(Noise::RemapZeroToOne(erosion));

		// PEAKS AND VALLEYS
		float pv = settings.shape.peaksValleys.noise.SampleSimplex(pos);
		float pvValue = settings.shape.erosion.spline.Evaluate(pv);

		// Final calculation
		float height = settings.shape.surfaceHeight + continentalnessValue + erosionValue + pvValue;

		if (position.y > height) {
			if (position.y < settings.shape.seaLevel)
				return VoxelID::WATER;
			
			return VoxelID::AIR;
		}

		float depth = height - position.y;
		if (depth < settings.shape.surfaceThickness)
			return settings.shape.surfaceVoxel;
		return settings.shape.undergroundVoxel;
	}
}