#subpass 1
#cullmode off
#depthtest false
#type vertex
#version 460 core

layout(location = 0) out vec2 inUV;

void main() {
	vec2 positions[3] = vec2[](
		vec2(-1.0, -1.0),
		vec2( 3.0, -1.0),
		vec2(-1.0,  3.0)
	);

	vec2 p = positions[gl_VertexIndex];
	gl_Position = vec4(p, 0.0, 1.0);
	inUV = p * 0.5 + 0.5;
}

#type fragment
#version 460 core
#include engine/colorData.glsl
#include engine/cameraData.glsl
#include includes/voxel.glsl

#extension GL_NV_explicit_typecast : require

#define CHUNK_SIZE uint(32)
#define VOXEL_SIZE float(0.5)
#define CHUNK_BITS uint(5)	// log2(CHUNK_SIZE)
#define CHUNK_MASK uint(31)	// CHUNK_SIZE - 1

// Test colors for now
const vec3 voxelColors[6] = vec3[6](
	vec3(0.8,0.6,0.3),	// DIRT
	vec3(0.4,0.4,0.4),	// STONE
	vec3(0,0,0.6),		// WATER
	vec3(0,0.5,0),		// GRASS
	vec3(0.9,0.8,0.0),	// SAND
	vec3(0.9,0.9,0.9)	// SNOW
);

layout(location = 0) in vec2 inUV;

layout(location = 0) out vec4 color;

layout(std140, set = 1, binding = 0) uniform Settings {
	uniform float MaxDistance;
	uniform uint ChunkHashSize;
} settings;

layout(std430, set = 1, binding = 1) readonly buffer VoxelData { Voxel Data[]; } voxels;
layout(std430, set = 1, binding = 2) readonly buffer LightData { Light Data[]; } lights;
layout(std430, set = 1, binding = 3) readonly buffer Chunks { ivec4 Data[]; } chunks;
layout(std430, set = 1, binding = 4) readonly buffer ChunkHash { ivec4 Data[]; } chunkHash;

ivec3 worldPositionToVoxel(vec3 position) {
	return (ivec3)floor(position);
}

ivec3 worldVoxelToChunk(ivec3 voxel) {
	return voxel >> CHUNK_BITS;
}

ivec3 worldVoxelToLocalVoxel(ivec3 voxel) {
	return ivec3(
		voxel.x & CHUNK_MASK,
		voxel.y & CHUNK_MASK,
		voxel.z & CHUNK_MASK
	);
}

uint getFlattenedIndex(ivec3 v) {
	return v.x + v.y * CHUNK_SIZE + v.z * CHUNK_SIZE * CHUNK_SIZE;
}

Voxel getVoxel(ivec3 worldVoxel, int voxelOffset) {
	if (voxelOffset < 0)
		return NONE_VOXEL;

	ivec3 localVoxel = worldVoxelToLocalVoxel(worldVoxel);
	uint index = getFlattenedIndex(localVoxel);
	return voxels.Data[voxelOffset + index];
}

uint hash(ivec3 c) {
	return
		c.x * 73856093u ^
		c.y * 19349663u ^
		c.z * 83492791u;
}

int findChunk(ivec3 chunk) {
	uint slot = hash(chunk) & (settings.ChunkHashSize - 1);

	// Reduced from 32 to 8 probes and seems to function fine if render 
	// range is increased and start seeing issues try raising this again
	// to 16 or even 32 again as that is the trade off
	for(uint i = 0; i < 16; i++) {
		ivec4 entry = chunkHash.Data[slot];

		if(entry.w == -1)
			return -1;
		
		if(entry.xyz == chunk)
			return entry.w;

		slot = (slot + 1) & (settings.ChunkHashSize - 1);
	}

	return -1;
}

int getVoxelOffset(ivec3 chunk) {
	int chunkIndex = findChunk(chunk);
	if (chunkIndex < 0)
		return -1;
	return chunks.Data[chunkIndex].w;
}

vec2 calculateUV(vec3 position, vec3 normal) {
	vec3 n = abs(normal);
	return 
		fract(position.yz) * n.x +
		fract(position.xz) * n.y +
		fract(position.xy) * n.z;
}

float calculateBorder(vec2 uv) {
	vec2 distToEdge = min(uv, 1.0 - uv);
	return 1.0 - step(0.1, distToEdge.x) * step(0.1, distToEdge.y);
}

vec3 getSideDist(vec3 origin, ivec3 coord, vec3 direction, vec3 deltaDist) {
	return vec3(
		direction.x > 0
			? (coord.x + 1 - origin.x) * deltaDist.x
			: (origin.x - coord.x) * deltaDist.x,
		direction.y > 0
			? (coord.y + 1 - origin.y) * deltaDist.y
			: (origin.y - coord.y) * deltaDist.y,
		direction.z > 0
			? (coord.z + 1 - origin.z) * deltaDist.z
			: (origin.z - coord.z) * deltaDist.z
	);
}

void stepDDA(inout ivec3 voxel, inout vec3 sideDist, inout float dist, inout vec3 normal, vec3 deltaDist, ivec3 vStep) {
	float nextDist = min(sideDist.x, min(sideDist.y, sideDist.z));
	ivec3 m = ivec3(
		sideDist.x <= nextDist ? 1 : 0,
		sideDist.y <= nextDist ? 1 : 0,
		sideDist.z <= nextDist ? 1 : 0
	);

	sideDist += deltaDist * m;
	voxel += vStep * m;
	dist = nextDist;
	normal = -vStep * m;
}

bool isEqual(ivec3 a, ivec3 b) {
	return 
		a.x == b.x &&
		a.y == b.y &&
		a.z == b.z;
}

bool DDA(vec3 origin, vec3 direction, out vec4 hitColor) {
	ivec3 voxel = worldPositionToVoxel(origin);
	ivec3 vStep = (ivec3)sign(direction);
	vec3 deltaDist = abs(1.0 / abs(direction));
	vec3 sideDist = getSideDist(origin, voxel, direction, deltaDist);

	float dist = 0.0;
	ivec3 chunk = worldVoxelToChunk(voxel);
	int voxelOffset = getVoxelOffset(chunk);
	vec3 normal = vec3(0,0,0);

	while (dist < settings.MaxDistance) {
		if (voxelOffset >= 0) {
			Voxel v = getVoxel(voxel, voxelOffset);
			if (isVisible(v)) {
				vec3 hitPosition = origin + direction * dist;
				vec2 uv = calculateUV(hitPosition, normal);
				float border = calculateBorder(uv);
				vec3 diffuse = voxelColors[v] * border;

				hitColor = vec4(diffuse,1);
				return true;
			}
		}

		stepDDA(voxel, sideDist, dist, normal, deltaDist, vStep);
		ivec3 newChunk = worldVoxelToChunk(voxel);
		bool diff = !isEqual(newChunk, chunk);
		if (diff) {
			chunk = newChunk;
			voxelOffset = getVoxelOffset(chunk);
		}
	}

	hitColor = vec4(0,0,0,0);
	return false;
}

void main() {
	vec2 uv = inUV;
	uv = uv * 2 - 1;
	vec4 clipPos = vec4(uv, 0, 1);
	vec4 viewPos = IPMatrix * clipPos;
	viewPos /= viewPos.w;
	
	vec3 viewDir = normalize(viewPos.xyz);
	vec3 dir = (mat3x3)IVMatrix * viewDir;

	vec3 origin = cameraData.CameraPosition / VOXEL_SIZE;

	vec4 hitColor;
	if (DDA(origin, dir, hitColor)) {
		color = hitColor;
		return;
	}

	vec4 col = subpassLoad(colorInput);
	color = col;
}