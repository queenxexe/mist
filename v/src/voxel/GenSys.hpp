#pragma once
#include <queue>
#include <unordered_map>
#include "voxel/Chunk.hpp"
#include <data/RefTypes.hpp>

namespace V {
	struct RaymarchSettings {
	public:
		RaymarchSettings() {}
		RaymarchSettings(float maxDistance, uint chunkHashSize) : maxDistance(maxDistance), chunkHashSize(chunkHashSize) {}
		
		float maxDistance;
		uint chunkHashSize;
	};

	struct Slot {
	public:
		Slot() {}
		Slot(uint slotIndex, uint version) : slotIndex(slotIndex), version(version) {}

		uint slotIndex;
		uint version;
	};

	class GenSys {
	public:
		GenSys();

		void LoadShader();
		void InitializeSlots(const int chunkRenderDistance);
		void Update(const glm::vec3 cameraPosition, const int chunkRenderDistance);
		void LoadAnyChunksAroundPosition(const glm::vec3 position, const int chunkRadius);

		uint8_t renderDataID;
		mist::ShaderRef raymarchShader;
		mist::MaterialRef raymarchMat;
		RaymarchSettings settings;
	private:
		bool TryUpdateChunk(const glm::ivec3 chunkCoord);
		bool TryAddChunk(const glm::ivec3 chunkCoord, const glm::ivec3 cameraChunkCoord, const int chunkRenderDistance);
		void UpdateRenderData(const glm::ivec3 chunkCoord, const int slot);
		void ClearSlot(const glm::ivec3 chunkCoord);
		bool TryClearBadChunks(const glm::ivec3 cameraChunkCoord, const int chunkRenderDistance);
		
		void UpdateRaymarcher(const int chunkRenderDistance);
		uint Hash(glm::ivec3 c);
		std::vector<glm::ivec4> GenerateGPUChunks();
		std::vector<glm::ivec4> GenerateHashEntries(const std::vector<glm::ivec4>& gpuChunks);

		std::unordered_map<glm::ivec3, Chunk> loadedChunks;
		
		std::unordered_map<glm::ivec3, Slot> activeSlots;
		std::queue<uint> freeSlots;
		std::vector<int> slotIndexes;

		std::vector<VoxelID> voxelData;
		std::vector<uint8_t> lightData;
	};
}