
#extension GL_EXT_shader_explicit_arithmetic_types : require

#define Voxel uint8_t	// Typedefs dont exist? so this is a work around

#define NONE_VOXEL	Voxel(255)
#define AIR_VOXEL	Voxel(254)
#define DIRT_VOXEL	Voxel(0)

bool inBounds(ivec3 p, int chunkSize) {
	return all(greaterThanEqual(p, ivec3(0))) && all(lessThan(p, ivec3(chunkSize)));
}

bool isVisible(Voxel v) {
	return v < AIR_VOXEL;  // This would include NONE as its 255 and air is 254
}

uint getFlattenedIndex(ivec3 p, uint chunkSize) {
	return p.x + p.y * chunkSize + p.z * chunkSize * chunkSize;
}