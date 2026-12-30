#include "voxel/GenSys.hpp"
#include <Application.hpp>
#include "voxel/VoxelData.hpp"

namespace V {
	GenSys::GenSys() {}

	void GenSys::LoadShader() {
		mist::ResourceManager* rm = mist::Application::Get().GetResourceManager();
		raymarchShader = rm->CreateShader("assets/shaders/raymarcher.glsl");
		raymarchMat = rm->CreateMaterial(raymarchShader);
	}

	void GenSys::InitializeSlots(const int chunkRenderDistance) {
		int playerRenderDistance = chunkRenderDistance * 2;
		int playerRenderVolume = playerRenderDistance * playerRenderDistance * playerRenderDistance;

		activeSlots.reserve(playerRenderVolume);
		for (int i = 0; i < playerRenderVolume; ++i)
			freeSlots.push(i);

		slotIndexes.resize(playerRenderVolume);
		for (int i = 0; i < playerRenderVolume; ++i)
			slotIndexes[i] = i * CHUNK_VOLUME;

		voxelData.resize(CHUNK_VOLUME * playerRenderVolume);
		lightData.resize(CHUNK_VOLUME * playerRenderVolume);

		this->chunkRenderDistance = chunkRenderDistance;
	}

	void GenSys::Update(const glm::vec3 cameraPosition) {
		if (updateRunning) {
			if (update.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
				return;

			updateRunning = false;
			update.get();
			// Must be done here instead of in async as needs to happen before next render
			UpdateRaymarcher();
		} else {
			updateRunning = true;
			update = std::async(std::launch::async, [this, cameraPosition] {
				RunUpdate(cameraPosition);
			});
		}
	}

	void GenSys::RunUpdate(const glm::vec3 cameraPosition) {
		glm::ivec3 cameraChunkCoord = ChunkHelper::PositionToChunk(cameraPosition);
		bool updateBuffers = TryClearBadChunks(cameraChunkCoord);
		for (int x = cameraChunkCoord.x - chunkRenderDistance; x < cameraChunkCoord.x + chunkRenderDistance; ++x) {
			for (int y = cameraChunkCoord.y - chunkRenderDistance; y < cameraChunkCoord.y + chunkRenderDistance; ++y) {
				for (int z = cameraChunkCoord.z - chunkRenderDistance; z < cameraChunkCoord.z + chunkRenderDistance; ++z) {
					glm::ivec3 coord = glm::ivec3(x,y,z);

					if (activeSlots.contains(coord)) {
						updateBuffers |= TryUpdateChunk(coord);
						continue;
					}

					updateBuffers |= TryAddChunk(coord, cameraChunkCoord);
				}
			}
		}

		for (std::thread& t : updateRenderDataThreads)
			t.join();
		updateRenderDataThreads.clear();

		if (updateBuffers)
			RegenerateRaymarcherData();
	}

	void GenSys::RegenerateRaymarcherData() {
		GenerateGPUChunks();
		GenerateHashEntries();
		settings.chunkHashSize = hashEntries.size();
		settings.maxDistance = chunkRenderDistance * WORLD_CHUNK_SIZE;
		needUpdateRaymarcher = true;
	}

	void GenSys::UpdateRaymarcher() {
		if (!needUpdateRaymarcher)
			return;

		needUpdateRaymarcher = false;
		mist::ResourceManager* rm = mist::Application::Get().GetResourceManager();
		rm->SetBuffer(renderDataID, raymarchMat, "VoxelData", sizeof(VoxelID) * voxelData.size(), voxelData.data());
		rm->SetBuffer(renderDataID, raymarchMat, "LightData", sizeof(uint8_t) * lightData.size(), lightData.data());
		rm->SetBuffer(renderDataID, raymarchMat, "Chunks", sizeof(glm::ivec4) * gpuChunks.size(), gpuChunks.data());
		rm->SetBuffer(renderDataID, raymarchMat, "ChunkHash", sizeof(glm::ivec4) * hashEntries.size(), hashEntries.data());
		rm->SetUniformBuffer(renderDataID, raymarchMat, "Settings", sizeof(RaymarchSettings), &settings);
	}

	void GenSys::GenerateGPUChunks() {
		gpuChunks.clear();
		if(gpuChunks.size() < activeSlots.size())
			gpuChunks.resize(activeSlots.size());

		int index = 0;
		for (const std::pair<glm::ivec3, Slot>& slot : activeSlots) {
			gpuChunks[index] = glm::ivec4(slot.first, slot.second.slotIndex * CHUNK_VOLUME);
			index++;
		}
	}

	uint GenSys::Hash(glm::uvec3 c) {
		return 
			c.x * 73856093u ^
			c.y * 19349663u ^
			c.z * 83492791u;
	}

	void GenSys::GenerateHashEntries() {
		int hashSize = mist::Math::CeilPow2(activeSlots.size() * 2);
		hashEntries.clear();
		if (hashEntries.size() < hashSize)
			hashEntries.resize(hashSize);
		
		int min = std::numeric_limits<int>::min();
		glm::ivec4 empty = glm::ivec4(min, min, min, -1);
		uint hashMinus = (uint)(hashSize - 1);

		for (int i = 0; i < hashSize; ++i)
			hashEntries[i] = empty;

		for (int i = 0; i < gpuChunks.size(); ++i) {
			glm::ivec4 chunk = gpuChunks[i];
			glm::ivec3 chunkCoord = glm::ivec3(chunk.x, chunk.y, chunk.z);
			uint slot = Hash((glm::uvec3)chunk) & hashMinus;

			while (true) {
				if (hashEntries[slot].w == -1) {
					hashEntries[slot] = glm::ivec4(chunkCoord, i);
					break;
				}

				slot = (slot + 1) & hashMinus;
			}
		}
	}

	void GenSys::LoadAnyChunksAroundPosition(const glm::vec3 position, const int chunkRadius) {
		glm::ivec3 coord = ChunkHelper::PositionToChunk(position);
		for (int x = coord.x - chunkRadius; x < coord.x + chunkRadius; ++x) {
			for (int y = coord.y - chunkRadius; y < coord.y + chunkRadius; ++y) {
				for (int z = coord.z - chunkRadius; z < coord.z + chunkRadius; ++z) {
					glm::ivec3 newCoord = glm::ivec3(x, y, z);
					if (!loadedChunks.contains(newCoord)) {
						loadedChunks.emplace(newCoord, Chunk(newCoord));
						if (newCoord.x % 2 == 0 && newCoord.y == -1 && newCoord.z % 2 == 0)
							loadedChunks.at(newCoord).chunkData.InsertBox(glm::ivec3(0), glm::ivec3(CHUNK_SIZE), VoxelID::DIRT);
							// loadedChunks.at(newCoord).chunkData.InsertSphere(glm::ivec3(16, 16, 16), 8, VoxelID::DIRT);	Sphere insert is broken lol
						// if (newCoord.y == -1)
						// 	loadedChunks.at(newCoord).chunkData.InsertBox(glm::ivec3(0), glm::ivec3(CHUNK_SIZE), VoxelID::DIRT);
					}
				}
			}
		}
	}

	bool GenSys::TryUpdateChunk(const glm::ivec3 chunkCoord) {
		Chunk& chunk = loadedChunks.at(chunkCoord);
		Slot& slot = activeSlots.at(chunkCoord);
		if (chunk.version != slot.version) {
			UpdateRenderData(chunkCoord, slot.slotIndex);
			slot.version = chunk.version;
			return true;
		}

		return false;
	}

	bool GenSys::TryAddChunk(const glm::ivec3 chunkCoord, const glm::ivec3 cameraChunkCoord) {
		float dist = glm::distance((glm::vec3)chunkCoord, (glm::vec3)cameraChunkCoord);
		if (freeSlots.size() == 0 || dist > chunkRenderDistance)
			return false;

		Chunk& chunk = loadedChunks.at(chunkCoord);
		uint slotIndex = freeSlots.front();
		freeSlots.pop();
		activeSlots[chunkCoord] = Slot(slotIndex, chunk.version);
		UpdateRenderData(chunkCoord, slotIndex);
		return true;
	}

	void GenSys::UpdateRenderData(const glm::ivec3 chunkCoord, const int slot) {
		int startIndex = slotIndexes.at(slot);
		Chunk& chunk = loadedChunks.at(chunkCoord);

		std::span<VoxelID> voxelDataSpan(voxelData.data() + startIndex, CHUNK_VOLUME);
		std::span<uint8_t> lightDataSpan(lightData.data() + startIndex, CHUNK_VOLUME);

		updateRenderDataThreads.emplace_back([voxelDataSpan, lightDataSpan, &chunk] {
			for (int x = 0; x < CHUNK_SIZE; ++x) {
				for (int y = 0; y < CHUNK_SIZE; ++y) {
					for (int z = 0; z < CHUNK_SIZE; ++z) {
						glm::ivec3 voxel = glm::ivec3(x,y,z);
						int index = ChunkHelper::GetFlattenedIndex(voxel);
						voxelDataSpan[index] = chunk.chunkData.Get(voxel);
						lightDataSpan[index] = chunk.lightData[index];
					}
				}
			}
		});
	}

	void GenSys::ClearSlot(const glm::ivec3 chunkCoord) {
		freeSlots.push(activeSlots[chunkCoord].slotIndex);
		activeSlots.erase(chunkCoord);
	}

	bool GenSys::TryClearBadChunks(const glm::ivec3 cameraChunkCoord) {
		std::vector<glm::ivec3> toRemove;

		for (const std::pair<glm::ivec3, Slot>& slot : activeSlots) {
			float dist = glm::distance((glm::vec3)slot.first, (glm::vec3)cameraChunkCoord);
			if (dist > chunkRenderDistance) {
				toRemove.push_back(slot.first);
				continue;
			}

			if (!loadedChunks.contains(slot.first))
				toRemove.push_back(slot.first);
		}

		for (const glm::ivec3& chunkCoord : toRemove)
			ClearSlot(chunkCoord);

		return toRemove.size() > 0;
	}
}