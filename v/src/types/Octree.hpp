#pragma once
#include "voxel/VoxelData.hpp"

// This attempts to place a value at the maximum depth
// unlike a more typical octree that will place in first free slot

namespace V {
	struct Node {
	public:
		Node();
		Node(const VoxelID value);

		uint32_t GetFirstChild() const;
		uint8_t GetChildMask() const;
		bool IsLeaf() const;
		bool IsEqual(const VoxelID value) const;
		VoxelID GetValue() const;

		void SetBranch(const uint8_t mask, const uint32_t firstChild);
		void SetValue(const VoxelID value);
	private:
		uint32_t data;
	};

	struct Octree {
	public:
		Octree(const uint32_t size);
		~Octree();

		Octree(Octree&& other) noexcept;
		Octree& operator=(Octree&& other) noexcept;

		Octree(const Octree& other);
		Octree& operator=(const Octree& other);

		bool Insert(const glm::ivec3 voxel, const VoxelID value);
		bool InsertBox(const glm::ivec3 min, const glm::ivec3 max, const VoxelID value);
		bool InsertSphere(const glm::ivec3 centerVoxel, const uint32_t radius, const VoxelID value);

		VoxelID Get(const glm::ivec3 voxel) const;

		uint32_t GetNodeCount() const;
		uint32_t GetMaxDepth() const;

		std::vector<Node> nodes;
	private:
		bool InsertBoxRecursive(const uint32_t nodeIndex, const glm::ivec3 nodeMin, const uint32_t nodeSize, const glm::ivec3 min, const glm::ivec3 max, const VoxelID value);
		bool InsertSphereRecursive(const uint32_t nodeIndex, const glm::ivec3 centerVoxel, const glm::ivec3 nodeMin, const uint32_t nodeSize, const uint32_t radiusSquared, const VoxelID value);

		bool SphereIntersectsBox(const glm::ivec3 center, const uint32_t radiusSq, const glm::ivec3 boxMin, const glm::ivec3 boxMax);
		bool SphereContainsBox(const glm::ivec3 center, const uint32_t radiusSq, const glm::ivec3 boxMin, const glm::ivec3 boxMax);
		bool BoxIntersectsBox(const glm::ivec3 aMin, const glm::ivec3 aMax, const glm::ivec3 bMin, const glm::ivec3 bMax);
		bool BoxContainsBox(const glm::ivec3 aMin, const glm::ivec3 aMax, const glm::ivec3 bMin, const glm::ivec3 bMax);

		bool CanCollapse(const uint32_t nodeIndex);
		void Compress();
		bool CompressNode(const uint32_t nodeIndex);

		void Expand();
		uint32_t AllocateChildren();
		
		uint32_t GetChildIndex(const glm::ivec3 voxel, const int bit) const;

		uint32_t nodeCount;
		uint32_t size;
	};
}