#include "voxel/Generation.hpp"

namespace V {
	TerrainShape::TerrainShape(
		const NoiseSpline& continentalness, 
		const NoiseSpline& erosion, 
		const NoiseSpline& peaksValleys, 
		const VoxelID surfaceVoxel, 
		const VoxelID undergroundVoxel,
		const int surfaceThickness,
		const float isoLevel) : 
		continentalness(continentalness),
		erosion(erosion),
		peaksValleys(peaksValleys),
		surfaceVoxel(surfaceVoxel),
		undergroundVoxel(undergroundVoxel),
		surfaceThickness(surfaceThickness),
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
		const glm::vec2 continentalnessPos = pos * 0.01f;	// This stops continentalness being too jumpy
		float continentalness = settings.shape.continentalness.noise.WorleyVoronoi(continentalnessPos);
		float sample = settings.shape.continentalness.noise.SampleSimplex(continentalnessPos);
		continentalness = 1.0f - continentalness;
		continentalness = continentalness * 2.0f - 1.0f;
		continentalness += sample * 0.5f;
		continentalness = glm::clamp(continentalness * 0.5f + 0.5f, 0.0f, 1.0f);
		glm::vec2 continentalnessValue = settings.shape.continentalness.spline.Evaluate(continentalness);
		// EROSION
		float erosion = settings.shape.erosion.noise.SampleSimplex(pos);
		erosion = glm::clamp(erosion * 0.5f + 0.5f, 0.0f, 1.0f);
		glm::vec2 erosionValue = settings.shape.erosion.spline.Evaluate(erosion);
		// PEAKS AND VALLEYS
		float pv = settings.shape.peaksValleys.noise.SampleSimplex(pos);
		pv = glm::clamp(pv * 0.5f + 0.5f, 0.0f, 1.0f);
		glm::vec2 pvValue = settings.shape.erosion.spline.Evaluate(pv);

		float height = continentalnessValue.y + erosionValue.y + pvValue.y;
		float v = position.y - height;
		if (v > settings.shape.isoLevel)
			return VoxelID::AIR;

		float depth = height - position.y;
		if (depth < settings.shape.surfaceThickness)
			return settings.shape.surfaceVoxel;
		return settings.shape.undergroundVoxel;
	}
}