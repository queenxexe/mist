#pragma once
#include "types/Octree.hpp"

#define CHUNK_SIZE 32
#define CHUNK_VOLUME (CHUNK_SIZE * CHUNK_SIZE * CHUNK_SIZE)
#define WORLD_VOXEL_SIZE float(0.5)
#define WORLD_CHUNK_SIZE (WORLD_VOXEL_SIZE * CHUNK_SIZE)

namespace V {
	struct Chunk {
	public:
		Chunk() = delete;
		Chunk(const glm::ivec3 coord);
		~Chunk() {}
		
		glm::ivec3 coord;
		Octree chunkData;
		std::vector<uint8_t> lightData;
		uint version;
	};

	struct ChunkHelper {
	public:
		static glm::ivec3 PositionToChunk(const glm::vec3 position);
		static uint GetFlattenedIndex(const glm::ivec3 voxel);
		static bool WithinRange(const glm::ivec3 a, const glm::ivec3 b, const int range);
	};
}