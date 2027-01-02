#pragma once
#include <queue>
#include <unordered_map>
#include <thread>
#include <future>
#include <data/RefTypes.hpp>
#include "voxel/Chunk.hpp"
#include "voxel/Generation.hpp"
#include "types/ThreadPool.hpp"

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
		void LoadChunks(const glm::vec3 cameraPosition, const int chunkRadius);
		
		Generation gen;
		uint8_t renderDataID;
		mist::ShaderRef raymarchShader;
		mist::MaterialRef raymarchMat;
		private:
		std::shared_future<std::vector<HeightMapData>> GetOrComputeHeightMap(const glm::ivec2& chunkXZ);
		void LoadAnyChunksAroundPosition(const glm::vec3 position, const int chunkRadius);
		void RunUpdate(const glm::vec3 cameraPosition);
		bool TryUpdateChunk(const glm::ivec3 chunkCoord);
		bool TryAddChunk(const glm::ivec3 chunkCoord, const glm::ivec3 cameraChunkCoord);
		void UpdateRenderData(const glm::ivec3 chunkCoord, const int slot);
		void ClearSlot(const glm::ivec3 chunkCoord);
		bool TryClearBadChunks(const glm::ivec3 cameraChunkCoord);
		void RegenerateRaymarcherData();
		void UpdateRaymarcher();

		uint Hash(glm::uvec3 c);
		void GenerateGPUChunks();
		void GenerateHashEntries();

		int chunkRenderDistance;

		ThreadPool pool;
		std::mutex loadedChunksMutex;
		std::mutex heightMapCacheMutex;
		std::unordered_map<glm::ivec3, Chunk> loadedChunks;
		std::unordered_map<glm::ivec2, std::shared_future<std::vector<HeightMapData>>> heightMapCache;
		
		std::unordered_map<glm::ivec3, Slot> activeSlots;
		std::queue<int> freeSlots;
		std::vector<int> slotIndexes;

		RaymarchSettings settings;
		std::vector<VoxelID> voxelData;
		std::vector<uint8_t> lightData;
		std::vector<glm::ivec4> gpuChunks;
		std::vector<glm::ivec4> hashEntries;

		std::future<void> renderDataUpdate;
		std::vector<std::thread> updateRenderDataThreads;
		bool renderDataUpdateRunning = false;
		bool needUpdateRaymarcher = false;

		std::future<void> chunkGenUpdate;
		bool chunkGenRunning = false;
	};
}