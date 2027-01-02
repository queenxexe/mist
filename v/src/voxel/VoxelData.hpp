#pragma once
#include <Math.hpp>

namespace V {
	enum VoxelID : uint8_t {
		DIRT = 0,
		STONE = 1,
		WATER = 2,
		GRASS = 3,
		SAND = 4,
		SNOW = 5,
		AIR = 254,
		NONE = 255
	};

	enum BiomeID : uint8_t {
		PLAINS = 0,
		FOREST = 1,
		SNOWY = 2,
		SNOWY_FOREST = 3,
		DESERT = 4,
		MOUNTAIN = 5
	};

	enum BiomeType : uint8_t {
		MIDDLE = 0,
		PEAK = 1
	};
}