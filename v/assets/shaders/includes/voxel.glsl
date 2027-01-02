
#extension GL_EXT_shader_explicit_arithmetic_types : require

#define Voxel uint8_t
#define Light uint8_t

#define NONE_VOXEL	Voxel(255)
#define AIR_VOXEL	Voxel(254)
#define DIRT_VOXEL	Voxel(0)
#define STONE_VOXEL	Voxel(1)
#define WATER_VOXEL	Voxel(2)
#define GRASS_VOXEL	Voxel(3)
#define SAND_VOXEL	Voxel(4)
#define SNOW_VOXEL	Voxel(5)

bool isVisible(Voxel v) {
	return v < AIR_VOXEL;  // This would include NONE as its 255 and air is 254
}