#include "types/Octree.hpp"
#include <bit>

#define INITIAL_EDIT_SIZE 64u
#define MASK_SHIFT 24
#define POINTER_MASK 0x00FFFFFF

namespace V {
	// NODES

	Node::Node() {
		SetValue(VoxelID::NONE);
	}

	Node::Node(const VoxelID value) {
		SetValue(value);
	}

	uint32_t Node::GetFirstChild() const {
		return (uint32_t)(data & POINTER_MASK);
	}

	uint8_t Node::GetChildMask() const {
		return (uint32_t)(data >> MASK_SHIFT);
	}

	bool Node::IsLeaf() const {
		return GetChildMask() == 0;
	}

	bool Node::IsEqual(const VoxelID value) const {
		if (!IsLeaf())
			return false;
		return GetValue() == value;
	}

	void Node::SetBranch(const uint8_t mask, const uint32_t firstChild) {
		data = ((uint32_t)mask << MASK_SHIFT) | (firstChild & POINTER_MASK);
	}

	VoxelID Node::GetValue() const {
		return (VoxelID)data;
	}

	void Node::SetValue(const VoxelID value) {
		data = (uint32_t)value;
	}

	// OCTREE

	Octree::Octree(const uint32_t size) : size(size), nodeCount(1), nodes({ Node(VoxelID::NONE) }) {}

	Octree::~Octree() {}

	Octree::Octree(Octree&& other) noexcept {
		nodeCount = other.nodeCount;
		size = other.size;
		nodes = std::move(other.nodes);

		other.nodes.clear();
		other.size = 0;
		other.nodeCount = 0;
	}

	Octree& Octree::operator=(Octree&& other) noexcept {
		if (this == &other)
			return *this;

		nodeCount = other.nodeCount;
		size = other.size;
		nodes = std::move(other.nodes);

		other.nodes.clear();
		other.size = 0;
		other.nodeCount = 0;
		return *this;
	}

	Octree::Octree(const Octree& other) {
		size = other.size;
		nodes = other.nodes;
		nodeCount = other.nodeCount;
	}

	Octree& Octree::operator=(const Octree& other) {
		if (this == &other)
			return *this;

		size = other.size;
		nodes = other.nodes;
		nodeCount = other.nodeCount;
		return *this;
	}

	uint32_t Octree::GetNodeCount() const {
		return nodeCount;
	}

	uint32_t Octree::GetMaxDepth() const {
		return std::countr_zero(size);
	}

	bool Octree::Insert(const glm::ivec3 voxel, const VoxelID value) {
		if (mist::Math::AnyLess(voxel, 0) || mist::Math::AnyGreaterOrEqual(voxel, size))
			return false;

		uint32_t nodeIndex = 0;
		for (int bit = GetMaxDepth() - 1; bit >= 0; bit--) {
			Node& node = nodes.at(nodeIndex);

			if (node.IsLeaf()) {
				const VoxelID old = node.GetValue();
				const uint32_t firstChild = AllocateChildren();
				for (uint32_t i = 0; i < 8; i++)
					nodes.at(firstChild + i).SetValue(old);

				nodes.at(nodeIndex).SetBranch(0xFF, firstChild);
			}

			uint32_t child = GetChildIndex(voxel, bit);
			nodeIndex = nodes.at(nodeIndex).GetFirstChild() + child;
		}

		nodes.at(nodeIndex).SetValue(value);
		return true;
	}

	bool Octree::InsertBox(const glm::ivec3 min, const glm::ivec3 max, const VoxelID value) {
		glm::ivec3 trueMin = glm::max(min, glm::ivec3(0));
		glm::ivec3 trueMax = glm::min(max, glm::ivec3(size));
		return InsertBoxRecursive(0, glm::ivec3(0), size, trueMin, trueMax, value);
	}
	
	bool Octree::InsertBoxRecursive(const uint32_t nodeIndex, const glm::ivec3 nodeMin, const uint32_t nodeSize, const glm::ivec3 min, const glm::ivec3 max, const VoxelID value) {
		const glm::ivec3 nodeMax = nodeMin + glm::ivec3(nodeSize);
		if (!BoxIntersectsBox(min, max, nodeMin, nodeMax))
			return false;

		Node& node = nodes.at(nodeIndex);
		if (node.IsLeaf()) {
			if (node.IsEqual(value))
				return false;

			if (nodeSize == 1 || BoxContainsBox(min, max, nodeMin, nodeMax)) {
				node.SetValue(value);
				return true;
			}

			const VoxelID old = node.GetValue();
			const uint32_t firstChild = AllocateChildren();
			for (uint32_t i = 0; i < 8; i++)
				nodes.at(firstChild + i).SetValue(old);

			nodes.at(nodeIndex).SetBranch(0xFF, firstChild);
		}

		bool changed = false;
		const uint32_t childSize = nodeSize >> 1;
		const glm::ivec3 childSizeVec = glm::ivec3(childSize);
		const uint32_t firstChildIndex = nodes.at(nodeIndex).GetFirstChild();
		for (uint32_t i = 0; i < 8; i++) {
			glm::ivec3 childMin = nodeMin + childSizeVec * glm::ivec3(
				(i >> 0) & 1,
				(i >> 1) & 1,
				(i >> 2) & 1
			);

			changed |= InsertBoxRecursive(firstChildIndex + i, childMin, childSize, min, max, value);
		}

		if (changed && CanCollapse(nodeIndex))
			CompressNode(nodeIndex);

		return changed;
	}

	bool Octree::InsertSphere(const glm::ivec3 centerVoxel, const uint32_t radius, const VoxelID value) {
		uint32_t radiusSq = radius * radius;
		return InsertSphereRecursive(0, centerVoxel, glm::ivec3(0), size, radiusSq, value);
	}

	bool Octree::InsertSphereRecursive(const uint32_t nodeIndex, const glm::ivec3 centerVoxel, const glm::ivec3 nodeMin, const uint32_t nodeSize, const uint32_t radiusSquared, const VoxelID value) {
		const glm::ivec3 nodeMax = nodeMin + glm::ivec3(nodeSize);
		if (!SphereIntersectsBox(centerVoxel, radiusSquared, nodeMin, nodeMax))
			return false;

		Node& node = nodes.at(nodeIndex);
		if (node.IsLeaf()) {
			if (node.IsEqual(value))
				return false;

			if (SphereContainsBox(centerVoxel, radiusSquared, nodeMin, nodeMax)) {
				node.SetValue(value);
				return true;
			}

			if (nodeSize == 1) {
				if (glm::distance2((glm::vec3)nodeMin, (glm::vec3)centerVoxel) <= radiusSquared) {
					node.SetValue(value);
					return true;
				}
				return false;
			}

			const VoxelID old = node.GetValue();
			const uint32_t firstChild = AllocateChildren();
			for (uint32_t i = 0; i < 8; i++)
				nodes.at(firstChild + i).SetValue(old);

			nodes.at(nodeIndex).SetBranch(0xFF, firstChild);
		}

		bool changed = false;
		const uint32_t childSize = nodeSize >> 1;
		const glm::ivec3 childSizeVec = glm::ivec3(childSize);
		const uint32_t firstChildIndex = nodes.at(nodeIndex).GetFirstChild();
		for (uint32_t i = 0; i < 8; i++) {
			glm::ivec3 childMin = nodeMin + childSizeVec * glm::ivec3(
				(i >> 0) & 1,
				(i >> 1) & 1,
				(i >> 2) & 1
			);

			changed |= InsertSphereRecursive(firstChildIndex + i, centerVoxel, childMin, childSize, radiusSquared, value);
		}

		if (changed && CanCollapse(nodeIndex))
			CompressNode(nodeIndex);

		return changed;
	}

	VoxelID Octree::Get(const glm::ivec3 voxel) const {
		if (mist::Math::AnyLess(voxel, 0) || mist::Math::AnyGreaterOrEqual(voxel, size))
			return VoxelID::NONE;

		uint32_t nodeIndex = 0;
		for (uint32_t bit = GetMaxDepth() - 1; bit >= 0; bit--) {
			const Node& node = nodes.at(nodeIndex);

			if (node.IsLeaf())
				return node.GetValue();

			const int child = GetChildIndex(voxel, bit);
			nodeIndex = node.GetFirstChild() + child;
		}

		return nodes.at(nodeIndex).GetValue();
	}

	bool Octree::SphereIntersectsBox(const glm::ivec3 center, const uint32_t radiusSq, const glm::ivec3 boxMin, const glm::ivec3 boxMax) {
		glm::ivec3 closest = glm::clamp(center, boxMin, boxMax);
		return glm::distance2((glm::vec3)closest, (glm::vec3)center) <= radiusSq;
	}

	bool Octree::SphereContainsBox(const glm::ivec3 center, const uint32_t radiusSq, const glm::ivec3 boxMin, const glm::ivec3 boxMax) {
		for (uint32_t x = 0; x <= 1; x++) {
			for (uint32_t y = 0; y <= 1; y++) {
				for (uint32_t z = 0; z <= 1; z++) {
					glm::ivec3 corner = glm::ivec3(
						x == 0 ? boxMin.x : boxMax.x,
						y == 0 ? boxMin.y : boxMax.y,
						z == 0 ? boxMin.z : boxMax.z
					);
					if (glm::distance2((glm::vec3)corner, (glm::vec3)center) > radiusSq)
						return false;
				}
			}
		}
		return true;
	}
	
	bool Octree::BoxIntersectsBox(const glm::ivec3 aMin, const glm::ivec3 aMax, const glm::ivec3 bMin, const glm::ivec3 bMax) {
		return mist::Math::AllLessOrEqual(aMin, bMax) && mist::Math::AllGreaterOrEqual(aMax, bMin); 
	}
	
	bool Octree::BoxContainsBox(const glm::ivec3 aMin, const glm::ivec3 aMax, const glm::ivec3 bMin, const glm::ivec3 bMax) {
		return mist::Math::AllLessOrEqual(aMin, bMin) && mist::Math::AllGreaterOrEqual(aMax, bMax);
	}

	bool Octree::CanCollapse(const uint32_t nodeIndex) {
		Node& node = nodes.at(nodeIndex);
		if (node.IsLeaf())
			return true;

		const VoxelID firstValue = nodes.at(node.GetFirstChild()).GetValue();
		for (uint32_t i = 1; i < 8; i++) {
			Node& child = nodes.at(node.GetFirstChild() + i);
			if (!child.IsLeaf() || !child.IsEqual(firstValue))
				return false;
		}
		return true;
	}
	
	void Octree::Compress() {
		CompressNode(0);
	}
	
	bool Octree::CompressNode(const uint32_t nodeIndex) {
		Node& node = nodes.at(nodeIndex);

		if (node.IsLeaf())
			return true;

		const uint32_t firstChildIndex = node.GetFirstChild();
		bool canCollapse = true;
		VoxelID firstValue = VoxelID::NONE;
		for (int i = 0; i < 8; i++) {
			int childIndex = firstChildIndex + i;

			if (!CompressNode(childIndex))
				canCollapse = false;

			Node& child = nodes.at(childIndex);

			if (!child.IsLeaf())
				canCollapse = false;

			if (i == 0) {
				firstValue = child.GetValue();
			} else if (!child.IsEqual(firstValue)) {
				canCollapse = false;
			}
		}

		if (canCollapse) {
			nodes.at(nodeIndex).SetValue(firstValue);
			return true;
		}

		return false;
	}

	void Octree::Expand() {
		const uint32_t required = nodeCount + 8;
		uint32_t newSize = glm::max(required, INITIAL_EDIT_SIZE * 2, (uint32_t)nodes.size() * 2);
		nodes.resize(newSize);
	}

	uint32_t Octree::AllocateChildren() {
		if (nodeCount + 8 > nodes.size())
			Expand();

		uint32_t firstChild = nodeCount;
		nodeCount += 8;
		return firstChild;
	}

	uint32_t Octree::GetChildIndex(const glm::ivec3 voxel, const int bit) const {
		return 
			(((voxel.x >> bit) & 1) << 0) |
			(((voxel.y >> bit) & 1) << 1) |
			(((voxel.z >> bit) & 1) << 2);
	}
}