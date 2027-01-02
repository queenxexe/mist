#include "voxel/GenSys.hpp"
#include <Application.hpp>
#include "voxel/VoxelData.hpp"
#include <Log.hpp>

namespace V {
	GenSys::GenSys() {
		NoiseSpline continentalness;
		continentalness.noise.seed = 420;
		continentalness.noise.octaves = 1;
		continentalness.noise.lacunarity = 0.4f;
		continentalness.noise.persistence = 0.6f;
		continentalness.noise.scale = 0.00008f;
		continentalness.spline.points = { 
			15,
			-11,
			-10,
			-8,
			-6, 
			0,
			0,
			7,
			8,
			8,
			10,
			12,
			15
		};
		NoiseSpline erosion;
		erosion.noise.seed = 67;
		erosion.noise.octaves = 2;
		erosion.noise.lacunarity = 1.0f;
		erosion.noise.persistence = 0.5f;
		erosion.noise.scale = 0.005f;
		erosion.spline.points = { 
			20,
			12,
			6,
			7,
			-1,
			-4, 
			-5, 
			0, 
			0, 
			-5, 
			-8, 
			-10
		};
		NoiseSpline peaksValleys;
		peaksValleys.noise.seed = 69;
		peaksValleys.noise.octaves = 3;
		peaksValleys.noise.lacunarity = 0.8f;
		peaksValleys.noise.persistence = 0.6f;
		peaksValleys.noise.scale = 0.001f;
		peaksValleys.spline.points = { 
			-200,
			-140,
			-60,
			-30,
			0,
			0,
			0,
			0,
			20,
			60,
			80,
			150
		};
		Noise terrain;
		terrain.seed = 6767;
		terrain.octaves = 1;
		terrain.lacunarity = 2.0f;
		terrain.persistence = 0.5f;
		terrain.scale = 0.001f;
		Noise caves;
		caves.seed = 67;
		caves.octaves = 1;
		caves.lacunarity = 1.0f;
		caves.persistence = 1.0f;
		caves.scale = 0.035f;
		Noise tunnels;
		tunnels.seed = 128;
		tunnels.octaves = 1;
		tunnels.lacunarity = 4.0f;
		tunnels.persistence = 0.8f;
		tunnels.scale = 2.0f;
		Noise humidity;
		humidity.seed = 6969;
		humidity.octaves = 1;
		humidity.lacunarity = 2.0f;
		humidity.persistence = 0.5f;
		humidity.scale = 0.001f;
		Noise temperature;
		temperature.seed = 9898;
		temperature.octaves = 1;
		temperature.lacunarity = 2.0f;
		temperature.persistence = 0.5f;
		temperature.scale = 0.001f;

		TerrainShape shape = TerrainShape(
			continentalness, 
			erosion, 
			peaksValleys,
			temperature,
			humidity,
			terrain,
			caves,
			tunnels,
			VoxelID::STONE, 
			7.0f,
			0,
			5,
			5,
			0.0f
		);

		BiomeTables biomeTables;
		// Continentalness + Erosion (1 level * 4 levels)
		biomeTables.biomeTypeTable = {
			PEAK,	// Any continentalness + low erosion
			MIDDLE,	// Any continentalness + med erosion	
			MIDDLE,	// Any continentalness + med erosion
			MIDDLE	// Any continentalness + high erosion
		};
		biomeTables.biomeTypeContinentalnessLevels = 1;
		biomeTables.biomeTypeErosionLevels = 4;
		// Temperature + Humidity (3 levels * 3 levels)
		BiomeDefinition middle;
		middle.biomeTable = {
			SNOWY,			// Low temp + low humidity
			SNOWY_FOREST,	// Low temp + med humidity
			MOUNTAIN,		// Low temp + high humidity
			PLAINS,			// Med temp + low humidity 
			FOREST,			// Med temp + med humidity 
			FOREST,			// Med temp + high humidity 
			DESERT,			// High temp + low humidity 
			DESERT,			// High temp + med humidity 
			DESERT			// High temp + high humidity 
		};
		middle.aLevels = 3;
		middle.bLevels = 3;
		biomeTables.middleBiomeTable = middle;
		// Temperature + Humidity (2 levels * 1 levels)
		BiomeDefinition peak;
		peak.biomeTable = {
			SNOW,		// Low temp + Any humidity
			MOUNTAIN	// High temp + Any humidity
		};
		peak.aLevels = 2;
		peak.bLevels = 1;
		biomeTables.peakBiomeTable = peak;

		GenerationSettings genSettings;
		genSettings.shape = shape;
		genSettings.biomeTables = biomeTables;
		gen = Generation(genSettings);
	}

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
		if (renderDataUpdateRunning) {
			if (renderDataUpdate.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
				return;

			renderDataUpdateRunning = false;
			renderDataUpdate.get();
			// Must be done here instead of in async as needs to happen before next render
			UpdateRaymarcher();
		} else {
			renderDataUpdateRunning = true;
			renderDataUpdate = std::async(std::launch::async, [this, cameraPosition] {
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

	void GenSys::LoadChunks(const glm::vec3 cameraPosition, const int chunkRadius) {
		if (chunkGenRunning) {
			if (chunkGenUpdate.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
				return;

			chunkGenRunning = false;
			chunkGenUpdate.get();
		} else {
			chunkGenRunning = true;
			chunkGenUpdate = std::async(std::launch::async, [this, cameraPosition, chunkRadius] {
				LoadAnyChunksAroundPosition(cameraPosition, chunkRadius);
			});
		}
	}

	std::shared_future<std::vector<HeightMapData>> GenSys::GetOrComputeHeightMap(const glm::ivec2& chunkXZ) {
		std::lock_guard lock(heightMapCacheMutex);
		if (heightMapCache.contains(chunkXZ))
			return heightMapCache.at(chunkXZ);

		std::shared_future<std::vector<HeightMapData>> heightMap = pool.Enqueue([this, chunkXZ] {
			return gen.GenerateChunkHeightMap(chunkXZ);
		}).share();

		heightMapCache.emplace(chunkXZ, heightMap);
		return heightMap;
	}

	void GenSys::LoadAnyChunksAroundPosition(const glm::vec3 position, const int chunkRadius) {
		std::vector<std::future<void>> chunkJobs;
		glm::ivec3 coord = ChunkHelper::PositionToChunk(position);

		for (int x = coord.x - chunkRadius; x < coord.x + chunkRadius; ++x) {
			for (int z = coord.z - chunkRadius; z < coord.z + chunkRadius; ++z) {
				glm::ivec2 newXZ = {x,z};
				
				auto heightMap = GetOrComputeHeightMap(newXZ);
				for (int y = coord.y - chunkRadius; y < coord.y + chunkRadius; ++y) {
					const glm::ivec3 newCoord = {x,y,z};
					std::lock_guard lock(loadedChunksMutex);
					if (loadedChunks.contains(newCoord))
						continue;

					chunkJobs.push_back(pool.Enqueue([this, newCoord, heightMap] {
						const auto& heightMapValue = heightMap.get();
						Chunk newChunk = gen.GenerateChunk(newCoord, heightMapValue);
						std::lock_guard lock(loadedChunksMutex);
						loadedChunks.emplace(newCoord, std::move(newChunk));
					}));
				}
			}
		}

		for (std::future<void>& j : chunkJobs)
			j.get();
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

		std::lock_guard<std::mutex> lock(loadedChunksMutex);
		if (freeSlots.size() == 0 || dist > chunkRenderDistance || !loadedChunks.contains(chunkCoord))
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