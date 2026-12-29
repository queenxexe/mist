#include "voxel/Chunk.hpp"
#include <Math.hpp>

namespace V {
	Chunk::Chunk(const glm::ivec3 coord) : coord(coord), chunkData(Octree(CHUNK_SIZE)), version(0) {
		lightData.resize(CHUNK_VOLUME);
	}

	glm::ivec3 ChunkHelper::PositionToChunk(const glm::vec3 position) {
		return static_cast<glm::ivec3>(glm::floor(position / WORLD_CHUNK_SIZE));
	}

	uint ChunkHelper::GetFlattenedIndex(const glm::ivec3 voxel) {
		return voxel.x + voxel.y * CHUNK_SIZE + voxel.z * CHUNK_SIZE * CHUNK_SIZE;
	}

	bool ChunkHelper::WithinRange(const glm::ivec3 a, const glm::ivec3 b, int range) {
		glm::ivec3 offset = b - a;
		return 
			offset.x < range &&
			offset.y < range &&
			offset.z < range;
	}
}