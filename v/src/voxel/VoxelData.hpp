#pragma once
#include <Math.hpp>

namespace V {
	enum VoxelID : uint8_t {
		DIRT = 0,
		STONE = 1,
		WATER = 2,
		AIR = 254,
		NONE = 255
	};
}