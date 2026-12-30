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
		Slot(int slotIndex, uint version) : slotIndex(slotIndex), version(version) {}

		int slotIndex;
		uint version;
	};

	class GenSys {
	public:
		GenSys();

		void LoadShader();
		void InitializeSlots(const int chunkRenderDistance);
		void Update(const glm::vec3 cameraPosition);
		void LoadAnyChunksAroundPosition(const glm::vec3 position, const int chunkRadius);

		uint8_t renderDataID;
		mist::ShaderRef raymarchShader;
		mist::MaterialRef raymarchMat;
		RaymarchSettings settings;
	private:
		bool TryUpdateChunk(const glm::ivec3 chunkCoord);
		bool TryAddChunk(const glm::ivec3 chunkCoord, const glm::ivec3 cameraChunkCoord);
		void UpdateRenderData(const glm::ivec3 chunkCoord, const int slot);
		void ClearSlot(const glm::ivec3 chunkCoord);
		bool TryClearBadChunks(const glm::ivec3 cameraChunkCoord);
		
		void UpdateRaymarcher();
		uint Hash(glm::uvec3 c);
		std::vector<glm::ivec4> GenerateGPUChunks();
		std::vector<glm::ivec4> GenerateHashEntries(const std::vector<glm::ivec4>& gpuChunks);

		int chunkRenderDistance;
		std::unordered_map<glm::ivec3, Chunk> loadedChunks;
		
		std::unordered_map<glm::ivec3, Slot> activeSlots;
		std::queue<int> freeSlots;
		std::vector<int> slotIndexes;

		std::vector<VoxelID> voxelData;
		std::vector<uint8_t> lightData;
	};
}