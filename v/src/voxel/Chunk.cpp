#include "voxel/Chunk.hpp"
#include <Math.hpp>

namespace V {
	Chunk::Chunk(const glm::ivec3 coord) : coord(coord), chunkData(Octree(CHUNK_SIZE)), version(0) {
		lightData.resize(CHUNK_VOLUME);
	}

	glm::ivec3 ChunkHelper::PositionToChunk(const glm::vec3 position) {
		return static_cast<glm::ivec3>(glm::floor(position / WORLD_CHUNK_SIZE));
	}

	glm::vec3 ChunkHelper::ChunkToPosition(const glm::ivec3 chunkCoord) {
		return (glm::vec3)chunkCoord * WORLD_CHUNK_SIZE;
	}

	glm::vec3 ChunkHelper::LocalVoxelToPosition(const glm::ivec3 chunkCoord, const glm::ivec3 voxel) {
		glm::vec3 chunkPosition = ChunkToPosition(chunkCoord);
		return chunkPosition + ((glm::vec3)voxel * WORLD_VOXEL_SIZE);
	}

	glm::vec3 ChunkHelper::WorldVoxelToPosition(const glm::ivec3 voxel) {
		return (glm::vec3)voxel * WORLD_VOXEL_SIZE;
	}

	uint ChunkHelper::GetFlattenedIndex(const glm::ivec3 voxel) {
		return voxel.x + voxel.y * CHUNK_SIZE + voxel.z * CHUNK_SIZE * CHUNK_SIZE;
	}
}