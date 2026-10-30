#include voxel.glsl

#extension GL_EXT_scalar_block_layout : require
#extension GL_NV_explicit_typecast : require

// Voxels are stored in a big contiguous buffer
// use chunk data to tell data between

layout(std140, set = 1, binding = 3) uniform RaymarchSettings {
	uniform float voxelSize;
	uniform float maxDistance;
	uniform uint hashSize;
	uniform int chunkBits;
	uniform int chunkMask;
} raySettings;

layout(std430, set = 1, binding = 0) readonly buffer ChunkHash {
	ivec4 hashes[];
} chunkHash;

layout(std430, set = 1, binding = 1) readonly buffer Chunks {
	int voxelOffsets[];
} chunks;

layout(std430, set = 1, binding = 2) readonly buffer VoxelData {
	Voxel voxels[];
} voxelData;

ivec3 convertWorldPosToVoxelCoord(vec3 pos) {
	return (ivec3)floor(pos);
}

ivec3 convertWorldVoxelCoordToChunkCoord(ivec3 voxelCoord) {
	return voxelCoord >> raySettings.chunkBits;
}

ivec3 convertWorldVoxelCoordToLocalVoxelCoord(ivec3 voxelCoord) {
	return voxelCoord & raySettings.chunkMask;
}

uint hash(ivec3 c) {
	return
		c.x * 73856093u ^
		c.y * 19349663u ^
		c.z * 83492791u;
}

int findChunk(ivec3 chunkCoord) {
	uint slot = hash(chunkCoord) & (raySettings.hashSize - 1);

	// Reduced from 32 to 8 probes and seems to function fine if render 
	// range is increased and start seeing issues try raising this again
	// to 16 or even 32 again as that is the trade off
	for(int i = 0; i < 8; i++) {
		ivec4 entry = chunkHash.hashes[slot];
	
		if(entry.w == -1)
			return -1;
	
		if(all(equal(entry.xyz, chunkCoord)))
			return entry.w;
	
		slot = (slot + 1) & (raySettings.hashSize - 1);
	}

	return -1;
}

int getVoxelOffset(ivec3 chunkCoord) {
	int chunkIndex = findChunk(chunkCoord);
	if (chunkIndex < 0)
		return -1;

	return chunks.voxelOffsets[chunkIndex];
}

Voxel getVoxel(ivec3 worldVoxelCoord, int voxelOffset) {
	if (voxelOffset < 0)
		return NONE_VOXEL;

	ivec3 localVoxelCoord = convertWorldVoxelCoordToLocalVoxelCoord(worldVoxelCoord);
	uint localIndex = getFlattenedIndex(localVoxelCoord, raySettings.chunkMask + 1); // Chunk mask is chunksize - 1 so to get chunksize I do reverse
	return voxelData.voxels[localIndex + voxelOffset];
}