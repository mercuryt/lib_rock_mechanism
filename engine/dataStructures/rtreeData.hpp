#pragma once
#include "rtreeData.h"
#include "../geometry/mapWithCuboidKeys.hpp"
#include "../geometry/sphere.h"
#include<iostream>
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
RTreeArrayIndex RTreeData<T, config_, nullPrimitive>::Node::offsetFor(const RTreeNodeIndex index) const
{
	const auto begin = m_dataAndChildIndices.begin();
	auto found = std::ranges::find(begin + m_childBegin.get(), m_dataAndChildIndices.end(), index.get(), &DataOrChild::child);
	assert(found != m_dataAndChildIndices.end());
	const auto output = RTreeArrayIndex::create(found - begin);
	assert(output >= m_childBegin);
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
PointVolume RTreeData<T, config_, nullPrimitive>::Node::getLeafVolume() const
{
	PointVolume output{0};
	for(auto i = RTreeArrayIndex::create(0); i < m_leafEnd; ++i)
		output += m_cuboids[i.get()].volume();
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
PointVolume RTreeData<T, config_, nullPrimitive>::Node::getNodeVolume() const
{
	PointVolume output{0};
	for(auto i = m_childBegin; i < nodeSize; ++i)
		output += m_cuboids[i.get()].volume();
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
Json RTreeData<T, config_, nullPrimitive>::Node::toJson() const
{
	if constexpr(HasToJsonMethod<T>)
	{
		Json output{
			{"cuboids", m_cuboids},
			{"dataAndChildIndices", Json::array()},
			{"parent", m_parent},
			{"leafEnd", m_leafEnd},
			{"childBegin", m_childBegin}
		};
		Json& dataAndChildIndices = output["dataAndChildIndices"];
		dataAndChildIndices.get_ref<Json::array_t&>().resize(nodeSize);
		for(RTreeArrayIndex i{0}; i < m_leafEnd; ++i)
			dataAndChildIndices[i.get()] = m_dataAndChildIndices[i].data;
		for(RTreeArrayIndex i = m_childBegin; i < nodeSize; ++i)
			dataAndChildIndices[i.get()] = m_dataAndChildIndices[i].child;
		return output;
	}
	else
	{
		assert(false);
		std::unreachable();
	}
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
bool RTreeData<T, config_, nullPrimitive>::Node::containsLeaf(const Cuboid cuboid, const T& value) const
{
	assert(value != T::create(nullPrimitive));
	int index = m_cuboids.indexOfCuboid(cuboid);
	if(index >= (int)m_leafEnd.get())
		return false;
	return m_dataAndChildIndices[RTreeArrayIndex::create(index)].data == value.get();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
bool RTreeData<T, config_, nullPrimitive>::Node::hasChildren() const
{
	return m_childBegin != nodeSize;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::load(const Json& data)
{
	if constexpr(HasFromJsonMethod<T>)
	{
		data["cuboids"].get_to(m_cuboids);
		data["parent"].get_to(m_parent);
		data["leafEnd"].get_to(m_leafEnd);
		data["childBegin"].get_to(m_childBegin);
		for(RTreeArrayIndex i{0}; i < nodeSize; ++i)
		{
			if(i < m_leafEnd)
				data["dataAndChildIndices"][i.get()].get_to(m_dataAndChildIndices[i].data);
			if(i >= m_childBegin)
				data["dataAndChildIndices"][i.get()].get_to(m_dataAndChildIndices[i].child);
		}
	}
	else
	{
		assert(false);
		std::unreachable();
	}
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::updateChildIndex(const RTreeNodeIndex oldIndex, const RTreeNodeIndex newIndex)
{
	RTreeArrayIndex offset = offsetFor(oldIndex);
	m_dataAndChildIndices[offset].child = newIndex.get();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::insertLeaf(const Cuboid cuboid, const T& value)
{
	assert(value != T::create(nullPrimitive));
	assert(m_leafEnd != m_childBegin);
	assert(!containsLeaf(cuboid, value));
	m_cuboids.insert(m_leafEnd.get(), cuboid);
	m_dataAndChildIndices[m_leafEnd].data = value.get();
	++m_leafEnd;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::maybeInsertLeaf(const Cuboid cuboid, const T& value)
{
	if(!containsLeaf(cuboid, value))
		insertLeaf(cuboid, value);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::insertBranch(const Cuboid cuboid, const RTreeNodeIndex index)
{
	assert(m_leafEnd != m_childBegin);
	RTreeArrayIndex toInsertAt{(uint)m_childBegin.get() - 1u};
	m_dataAndChildIndices[toInsertAt].child = index.get();
	m_cuboids.insert(toInsertAt.get(), cuboid);
	--m_childBegin;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::eraseBranch(const RTreeArrayIndex offset)
{
	assert(offset < nodeSize);
	assert(offset >= m_childBegin);
	if(offset != m_childBegin)
	{
		m_cuboids.insert(offset.get(), m_cuboids[m_childBegin.get()]);
		m_dataAndChildIndices[offset].child = m_dataAndChildIndices[m_childBegin].child;
	}
	m_cuboids.erase(m_childBegin.get());
	m_dataAndChildIndices[m_childBegin].child = RTreeNodeIndex::null().get();
	++m_childBegin;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::eraseLeaf(const RTreeArrayIndex offset)
{
	assert(offset < m_leafEnd);
	const RTreeArrayIndex lastLeaf = m_leafEnd - 1;
	if(offset != lastLeaf)
	{
		m_cuboids.insert(offset.get(), m_cuboids[lastLeaf.get()]);
		m_dataAndChildIndices[offset].data = m_dataAndChildIndices[lastLeaf].data;
	}
	m_cuboids.erase(lastLeaf.get());
	m_dataAndChildIndices[lastLeaf].data = T::null().get();
	--m_leafEnd;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::eraseByMask(const Eigen::Array<bool, 1, Eigen::Dynamic>& mask)
{
	const RTreeArrayIndex leafEnd = m_leafEnd;
	const RTreeArrayIndex childBegin = m_childBegin;
	const auto copyCuboids = m_cuboids;
	const auto copyChildren = m_dataAndChildIndices;
	clear();
	for(RTreeArrayIndex i = RTreeArrayIndex::create(0); i < leafEnd; ++i)
		if(!mask[i.get()])
			insertLeaf(copyCuboids[i.get()], T::create(copyChildren[i].data));
	for(RTreeArrayIndex i = childBegin; i < nodeSize; ++i)
		if(!mask[i.get()])
			insertBranch(copyCuboids[i.get()], RTreeNodeIndex::create(copyChildren[i].child));
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::eraseByMask(BitSet mask)
{
	RTreeArrayIndex leafEnd = m_leafEnd;
	RTreeArrayIndex childBegin = m_childBegin;
	const auto copyCuboids = m_cuboids;
	const auto copyDataAndChildIndices = m_dataAndChildIndices;
	// Flip list of indices to remove into list to keep.
	mask.flip();
	clear();
	if(leafEnd != 0)
	{
		BitSet leafMask = mask;
		if(leafEnd != nodeSize)
			leafMask.clearAllAfterInclusive(leafEnd.get());
		while(leafMask.any())
		{
			const RTreeArrayIndex arrayIndex{leafMask.getNextAndClear()};
			insertLeaf(copyCuboids[arrayIndex.get()], T::create(copyDataAndChildIndices[arrayIndex].data));
		}
	}
	if(hasChildren())
	{
		if(childBegin != 0)
			mask.clearAllBefore(childBegin.get());
		while(mask.any())
		{
			const RTreeArrayIndex arrayIndex{mask.getNextAndClear()};
			insertBranch(copyCuboids[arrayIndex.get()], RTreeNodeIndex::create(copyDataAndChildIndices[arrayIndex].child));
		}
	}
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::eraseLeavesByMask(const Eigen::Array<bool, 1, Eigen::Dynamic>& mask)
{
	RTreeArrayIndex leafEnd = m_leafEnd;
	const auto copyCuboids = m_cuboids;
	const auto copyDataAndChildIndices = m_dataAndChildIndices;
	// Overwrite from copy.
	m_leafEnd = RTreeArrayIndex::create(0);
	for(RTreeArrayIndex i = RTreeArrayIndex::create(0); i < leafEnd; ++i)
		if(!mask[i.get()])
			insertLeaf(copyCuboids[i.get()], T::create(copyDataAndChildIndices[i].data));
	// Clear any remaning leaves.
	for(auto i = m_leafEnd; i < leafEnd; ++i)
	{
		m_cuboids.erase(i.get());
		m_dataAndChildIndices[i].data = T::null().get();
	}
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::eraseLeavesByMask(BitSet mask)
{
	RTreeArrayIndex leafEnd = m_leafEnd;
	const auto copyCuboids = m_cuboids;
	const auto copyDataAndChildIndices = m_dataAndChildIndices;
	// Overwrite from copy.
	m_leafEnd = RTreeArrayIndex::create(0);
	// Flip from a list to remove into a list to keep.
	mask.flip();
	if(leafEnd != nodeSize)
		mask.clearAllAfterInclusive(leafEnd.get());
	while(mask.any())
	{
		const RTreeArrayIndex arrayIndex{mask.getNextAndClear()};
		maybeInsertLeaf(copyCuboids[arrayIndex.get()], T::create(copyDataAndChildIndices[arrayIndex].data));
	}
	// Clear any remaning leaves.
	for(auto i = m_leafEnd; i < leafEnd; ++i)
		m_cuboids.erase(i.get());
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::clear()
{
	m_cuboids.clear();
	for(RTreeArrayIndex i = RTreeArrayIndex::create(0); i < m_leafEnd; ++i)
		m_dataAndChildIndices[i].data = T::null().get();
	for(RTreeArrayIndex i = m_childBegin; i < nodeSize; ++i)
		m_dataAndChildIndices[i].child = RTreeNodeIndex::null().get();
	m_leafEnd = RTreeArrayIndex::create(0);
	m_childBegin = RTreeArrayIndex::create(nodeSize);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::updateLeaf(const RTreeArrayIndex offset, const Cuboid cuboid)
{
	assert(offset < m_leafEnd);
	assert(!m_cuboids[offset.get()].empty());
	[[maybe_unused]] const auto value = T::create(m_dataAndChildIndices[offset].data);
	assert(!containsLeaf(cuboid, value));
	m_cuboids.insert(offset.get(), cuboid);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::updateLeafWithoutValidation(const RTreeArrayIndex offset, const Cuboid cuboid)
{
	assert(offset < m_leafEnd);
	assert(!m_cuboids[offset.get()].empty());
	m_cuboids.insert(offset.get(), cuboid);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::updateValue(const RTreeArrayIndex offset, const T& value)
{
	assert(offset < m_leafEnd);
	assert(value != T::create(nullPrimitive));
	[[maybe_unused]] const auto cuboid = m_cuboids[offset.get()];
	assert(!cuboid.empty());
	m_dataAndChildIndices[offset].data = value.get();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::updateLeafWithValue(const RTreeArrayIndex offset, const Cuboid cuboid, const T& value)
{
	assert(value != T::create(nullPrimitive));
	assert(offset < m_leafEnd);
	assert(!m_cuboids[offset.get()].empty());
	assert(!containsLeaf(cuboid, value));
	m_cuboids.insert(offset.get(), cuboid);
	m_dataAndChildIndices[offset].data = value.get();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::maybeUpdateLeafWithValue(const RTreeArrayIndex offset, const Cuboid cuboid, const T& value)
{
	assert(value != T::create(nullPrimitive));
	assert(offset < m_leafEnd);
	assert(!m_cuboids[offset.get()].empty());
	if(m_cuboids[offset.get()] == cuboid && m_dataAndChildIndices[offset].data == value.get())
		return;
	assert(!containsLeaf(cuboid, value));
	m_cuboids.insert(offset.get(), cuboid);
	m_dataAndChildIndices[offset].data = value.get();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::updateBranchBoundry(const RTreeArrayIndex offset, const Cuboid cuboid)
{
	assert(offset >= m_childBegin);
	assert(!m_cuboids[offset.get()].empty());
	m_cuboids.insert(offset.get(), cuboid);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
std::string RTreeData<T, config_, nullPrimitive>::Node::toS() const
{
	std::string output = "parent: " + m_parent.toS() + "; ";
	if(m_leafEnd != 0)
	{
		output += "leaves: {";
		for(RTreeArrayIndex i = RTreeArrayIndex::create(0); i < m_leafEnd; ++i)
			if constexpr(HastoSMethod<T>)
				output += "(" + m_cuboids[i.get()].toS() + ":" + T::create(m_dataAndChildIndices[i].data).toS() + "), ";
			else if constexpr(std::is_pointer_v<typename T::Primitive>)
				output += "(" + m_cuboids[i.get()].toS() + ":" + std::to_string((intptr_t)m_dataAndChildIndices[i].data) + "), ";
			else
				output += "(" + m_cuboids[i.get()].toS() + ":" + std::to_string(m_dataAndChildIndices[i].data) + "), ";
		output += "}; ";
	}
	if(m_childBegin != nodeSize)
	{
		output += "children: {";
		for(RTreeArrayIndex i = m_childBegin; i < nodeSize; ++i)
			output += "(" + m_cuboids[i.get()].toS() + ":" + std::to_string(m_dataAndChildIndices[i].child) + "), ";
		output += "}; ";
	}
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::Node::log() const
{
	std::cout << "parent: " << m_parent.toS() << "; ";
	if(m_leafEnd != 0)
	{
		std::cout << "leaves: {";
		for(RTreeArrayIndex i = RTreeArrayIndex::create(0); i < m_leafEnd; ++i)
			if constexpr(HastoSMethod<T>)
				std::cout << "(" << m_cuboids[i.get()].toS() << ":" << T::create(m_dataAndChildIndices[i].data).toS() << "), ";
			else if constexpr(std::is_pointer_v<typename T::Primitive>)
				std::cout << "(" << m_cuboids[i.get()].toS() << ":" << std::to_string((intptr_t)m_dataAndChildIndices[i].data) << "), ";
			else
				std::cout << "(" << m_cuboids[i.get()].toS() << ":" << std::to_string(m_dataAndChildIndices[i].data) << "), ";
		std::cout << "}; ";
	}
	if(m_childBegin != nodeSize)
	{
		std::cout << "children: {";
		for(RTreeArrayIndex i = m_childBegin; i < nodeSize; ++i)
			std::cout << "(" << m_cuboids[i.get()].toS() << ":" << std::to_string(m_dataAndChildIndices[i].child) << "), ";
		std::cout << "}; ";
	}
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
std::tuple<Cuboid, RTreeArrayIndex, RTreeArrayIndex> RTreeData<T, config_, nullPrimitive>::findPairWithLeastNewVolumeWhenExtended(const CuboidArray<nodeSize + 1>& cuboids) const
{
	// May be negitive because resulting cuboids may intersect.
	PointVolume resultEmptySpace = PointVolume::max();
	PointVolume resultSize =  PointVolume::max();
	std::tuple<Cuboid, RTreeArrayIndex, RTreeArrayIndex> output;
	auto endInner = nodeSize + 1;
	// Skip the final iteration of the outer loop, it would be redundant.
	auto endOuter = nodeSize;
	for(RTreeArrayIndex firstResultIndex = RTreeArrayIndex::create(0); firstResultIndex < endOuter; ++firstResultIndex)
	{
		for(RTreeArrayIndex secondResultIndex = firstResultIndex + 1; secondResultIndex < endInner; ++secondResultIndex)
		{
			Cuboid firstCuboid = cuboids[firstResultIndex.get()];
			Cuboid secondCuboid = cuboids[secondResultIndex.get()];
			Cuboid sum = firstCuboid;
			sum.maybeExpand(secondCuboid);
			PointVolume size = sum.volume();
			PointVolume emptySpace = size - firstCuboid.totalVolume(secondCuboid);
			// If empty space is equal then prefer the smaller result.
			// TODO: This may be counter productive.
			if(resultEmptySpace > emptySpace || (resultEmptySpace == emptySpace && resultSize > size))
			{
				resultEmptySpace = emptySpace;
				resultSize = size;
				output = std::make_tuple(sum, firstResultIndex, secondResultIndex);
			}
		}
	}
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
SmallSet<std::pair<Cuboid, T>> RTreeData<T, config_, nullPrimitive>::gatherLeavesRecursive(const RTreeNodeIndex parent) const
{
	SmallSet<std::pair<Cuboid, T>> output;
	OpenList openList;
	openList.insert(parent);
	while(!openList.empty())
	{
		const Node& node = m_nodes[openList.back()];
		openList.popBack();
		const auto endLeaf = node.getLeafCount();
		const auto& nodeCuboids = node.getCuboids();
		const auto& dataAndChildren = node.getDataAndChildIndices();
		for(RTreeArrayIndex i{0}; i != endLeaf; ++i)
			// Identical leaves may exist temperorily, they will be merged during next pass of prepare().
			output.maybeEmplace(nodeCuboids[i.get()], T::create(dataAndChildren[i].data));
		for(RTreeArrayIndex i = node.offsetOfFirstChild(); i != nodeSize; ++i)
			openList.insert(RTreeNodeIndex::create(dataAndChildren[i].child));
	}
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::destroyWithChildren(const RTreeNodeIndex index)
{
	OpenList openList;
	openList.insert(index);
	while(!openList.empty())
	{
		RTreeNodeIndex current = openList.back();
		openList.popBack();
		m_emptySlots.insert(current);
		Node& node = m_nodes[current];
		const auto& dataAndChildren = node.getDataAndChildIndices();
		for(RTreeArrayIndex i = node.offsetOfFirstChild(); i != nodeSize; ++i)
		{
			const auto& childIndex = RTreeNodeIndex::create(dataAndChildren[i].child);
			assert(childIndex.exists());
			openList.insert(childIndex);
		}
	}
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::tryToMergeLeaves(Node& parent)
{
	// Iterate through leaves
	RTreeArrayIndex offset = RTreeArrayIndex::create(0);
	const auto& parentDataAndChildIndices = parent.getDataAndChildIndices();
	const auto& parentCuboids = parent.getCuboids();
	while(offset != parent.getLeafCount())
	{
		const auto& mergeMask = parentCuboids.indicesOfMergeableCuboids(parentCuboids[offset.get()]);
		if(!mergeMask.any())
		{
			++offset;
			continue;
		}
		bool found = false;
		const int leafCount = parent.getLeafCount();
		for(RTreeArrayIndex i = RTreeArrayIndex::create(0); i < leafCount; ++i)
		{
			if(
				mergeMask[i.get()] &&
				(
					Mergable<T> ||
					parentDataAndChildIndices[i].data == parentDataAndChildIndices[offset].data
				) &&
				this->canMerge(parentCuboids[i.get()], parentCuboids[offset.get()])
			)
			{
				// Found a leaf to merge with.
				auto merged = parentCuboids[i.get()];
				merged.maybeExpand(parentCuboids[offset.get()]);
				if constexpr(Mergable<T>)
				{
					T valueAtI = T::create(parentDataAndChildIndices[i].data);
					T valueAtOffset = T::create(parentDataAndChildIndices[offset].data);
					if(valueAtI != valueAtOffset)
						parent.updateLeafWithValue(i, merged, valueAtI.merge(valueAtOffset));
					else
						parent.updateLeaf(i, merged);
				}
				else
				{
					// T doesn't provide a 'merge' method so the values must be equal.
					assert(parentDataAndChildIndices[i].data == parentDataAndChildIndices[offset].data);
					// If offset already contained i or vice versa then updating i with merge would result in duplicate leaves. Since the offset leaf is about to be removed anyway just skip the validation. Presumably this branch will be optimized out since without asserts the two methods are identical.
					if(parentCuboids[offset.get()] == merged || parentCuboids[i.get()] == merged)
						parent.updateLeafWithoutValidation(i, merged);
					else
						parent.updateLeaf(i, merged);
				}
				parent.eraseLeaf(offset);
				// Eraseing offset invalidates mergeMask. Break for now and return with next outer loop iteration.
				found = true;
				break;
			}
		}
		if(found)
			// When a merge is made start over at offset 0.
			offset = RTreeArrayIndex::create(0);
		else
			// If no merge is made increment the offset
			++offset;
	}
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::clearAllContained(const RTreeNodeIndex index, const Cuboid cuboid)
{
	OpenList openList;
	openList.insert(index);
	while(!openList.empty())
	{
		Node& node = m_nodes[openList.back()];
		openList.popBack();
		const auto& nodeCuboids = node.getCuboids();
		const auto containsMask = nodeCuboids.indicesOfContainedCuboids(cuboid);
		removeFromNodeByMask(node, containsMask);
		// Gather branches intercepted with to add to openList.
		const auto interceptMask = nodeCuboids.indicesOfIntersectingCuboids(cuboid);
		if(interceptMask.any())
		{
			const auto& nodeDataAndChildIndices = node.getDataAndChildIndices();
			const auto begin = interceptMask.begin();
			const auto end = interceptMask.end();
			for(auto iter = begin + node.offsetOfFirstChild().get(); iter != end; ++iter)
				if(*iter)
				{
					RTreeArrayIndex iterIndex = RTreeArrayIndex::create(iter - begin);
					openList.insert(RTreeNodeIndex::create(nodeDataAndChildIndices[iterIndex].child));
				}
		}
		m_toComb.maybeInsert(index);
	}
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::clearAllContainedWithValueRecursive(Node& parent, const Cuboid cuboid, const T& value)
{
	assert(value != T::create(nullPrimitive));
	const auto& parentCuboids = parent.getCuboids();
	const auto& parentDataAndChildIndices = parent.getDataAndChildIndices();
	auto containsMask = parentCuboids.indicesOfContainedCuboids(cuboid);
	const int leafCount = parent.getLeafCount();
	if(!containsMask.any())
		return;
	for(RTreeArrayIndex i = RTreeArrayIndex::create(0); i < leafCount; ++i)
		if(parentDataAndChildIndices[i].data != value.get())
			containsMask[i.get()] = false;
	for(RTreeArrayIndex i = parent.offsetOfFirstChild(); i < nodeSize; ++i)
	{
		const RTreeNodeIndex childIndex = RTreeNodeIndex::create(parentDataAndChildIndices[i].child);
		Node& child = m_nodes[childIndex];
		clearAllContainedWithValueRecursive(child, cuboid, value);
		if(!child.empty())
		{
			m_toComb.maybeInsert(childIndex);
			containsMask[i.get()] = false;
		}
	}
	parent.eraseByMask(containsMask);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::addToNodeRecursive(const RTreeNodeIndex index, const Cuboid cuboid, const T& value)
{
	assert(value != T::create(nullPrimitive));
	m_toComb.maybeInsert(index);
	Node& parent = m_nodes[index];
	const auto& parentCuboids = parent.getCuboids();
	const auto& parentDataAndChildIndices = parent.getDataAndChildIndices();
	if(parent.unusedCapacity() == 0)
	{
		// Node is full, find two cuboids to merge.
		CuboidArray<nodeSize + 1> extended;
		for(RTreeArrayIndex i = RTreeArrayIndex::create(0); i < nodeSize; ++i)
			extended.insert(i.get(), parentCuboids[i.get()]);
		extended.insert(nodeSize, cuboid);
		auto [mergedCuboid, firstArrayIndex, secondArrayIndex] = findPairWithLeastNewVolumeWhenExtended(extended);
		assert(firstArrayIndex >= 0);
		assert(firstArrayIndex < nodeSize);
		assert(firstArrayIndex < parent.getLeafCount() || firstArrayIndex >= parent.offsetOfFirstChild());
		assert(secondArrayIndex >= 1);
		assert(secondArrayIndex <= nodeSize);
		assert(secondArrayIndex < parent.getLeafCount() || secondArrayIndex >= parent.offsetOfFirstChild());
		const int leafCount = parent.getLeafCount();
		const bool secondArrayIndexIsNewCuboid = secondArrayIndex == nodeSize;
		if(firstArrayIndex < leafCount)
		{
			if(secondArrayIndex == nodeSize || secondArrayIndex < leafCount)
			{
				// Both first and second cuboids are leaves.
				bool merge = false;
				Cuboid firstCuboid = extended[firstArrayIndex.get()];
				Cuboid secondCuboid = extended[secondArrayIndex.get()];
				if constexpr (config_.splitAndMerge)
				{
					merge = (
						mergedCuboid.volume() == firstCuboid.volume() + secondCuboid.volume() &&
						(
							// If T provides a merge method then values are always mergeable. Otherwise they must evaluate equal.
							Mergable<T> ||
							(
								// Can merge if second index is the newly added cuboid and first index has the same value.
								(parentDataAndChildIndices[firstArrayIndex].data == value.get() && secondArrayIndexIsNewCuboid) ||
								// Can merge if first and second array indices have the same value.
								(!secondArrayIndexIsNewCuboid && parentDataAndChildIndices[firstArrayIndex].data == parentDataAndChildIndices[secondArrayIndex].data)
							)
						) &&
						this->canMerge(firstCuboid, secondCuboid)
					);
				}
				if(merge)
				{
					// Can merge into a single leaf.
					if constexpr(Mergable<T>)
					{
						// T is mergable, check if values are equal and insert merged if not.
						T existing = T::create(parentDataAndChildIndices[firstArrayIndex].data);
						if(existing == value)
							parent.updateLeaf(firstArrayIndex, mergedCuboid);
						else
							parent.updateLeafWithValue(firstArrayIndex, mergedCuboid, existing.merge(value));
					}
					else
					{
						// T is not mergable so values must be equal.
						parent.updateLeaf(firstArrayIndex, mergedCuboid);
					}
					if(secondArrayIndex != nodeSize)
						// The newly inserted cuboid was not merged. Store it in now avalible second offset, overwriting the leaf which was merged.
						parent.updateLeafWithValue(secondArrayIndex, cuboid, value);
				}
				else
				{
					// Cannot merge into a single leaf, create a branch to hold both, with mergedCuboid as its boundry.
					const RTreeNodeIndex indexCopy = index;
					// create a new node to hold first and second. Invalidates parent and index.
					m_nodes.add();
					Node& newNode = m_nodes.back();
					newNode.setParent(indexCopy);
					Node& parent2 = m_nodes[indexCopy];
					const auto& parentDataAndChildIndices2 = parent2.getDataAndChildIndices();
					const RTreeNodeIndex newIndex = RTreeNodeIndex::create(m_nodes.size() - 1);
					assert(!m_emptySlots.contains(newIndex));
					newNode.insertLeaf(extended[firstArrayIndex.get()], T::create(parentDataAndChildIndices2[firstArrayIndex].data));
					const T& valueToInsertForSecondIndex = secondArrayIndexIsNewCuboid ? value : T::create(parentDataAndChildIndices2[secondArrayIndex].data);
					newNode.insertLeaf(extended[secondArrayIndex.get()], valueToInsertForSecondIndex);
					if(!secondArrayIndexIsNewCuboid)
						// The newly inserted cuboid was not merged into newNode. Store it in parent.
						parent2.updateLeafWithValue(secondArrayIndex, cuboid, value);
					parent2.eraseLeaf(firstArrayIndex);
					parent2.insertBranch(mergedCuboid, newIndex);

				}
			}
			else
			{
				// Merge leaf at first offset location with branch at second.
				// Update the boundry for the branch.
				parent.updateBranchBoundry(secondArrayIndex, mergedCuboid);
				const RTreeNodeIndex index2 = index;
				// Invalidates parent and index.
				addToNodeRecursive(
					RTreeNodeIndex::create(parentDataAndChildIndices[secondArrayIndex].child),
					extended[firstArrayIndex.get()],
					T::create(parentDataAndChildIndices[firstArrayIndex].data)
				);
				Node& parent2 = m_nodes[index2];
				// Store the new cuboid in the now avalible first offset, overwriting the leaf which was merged.
				parent2.updateLeafWithValue(firstArrayIndex, cuboid, value);
			}
		}
		else
		{
			// First index is a branch. Second RTreeNodeIndex must either be another branch or the new leaf.
			if(secondArrayIndex == nodeSize)
			{
				RTreeNodeIndex index2 = index;
				// Add the new leaf to branch at first index.
				// Invalidates parent and index.
				addToNodeRecursive(
					RTreeNodeIndex::create(parentDataAndChildIndices[firstArrayIndex].child),
					cuboid,
					value
				);
				Node& parent2 = m_nodes[index2];
				// Update the boundry for the branch.
				parent2.updateBranchBoundry(firstArrayIndex, mergedCuboid);
			}
			else
			{
				// Both first and second offsets are branches, merge second into first.
				const RTreeNodeIndex firstIndex = RTreeNodeIndex::create(parentDataAndChildIndices[firstArrayIndex].child);
				const RTreeNodeIndex secondIndex = RTreeNodeIndex::create(parentDataAndChildIndices[secondArrayIndex].child);
				const RTreeNodeIndex indexCopy = index;
				// Invalidates parent and index.
				merge(firstIndex, secondIndex);
				Node& parent2 = m_nodes[indexCopy];
				// Update the boundry for the first branch.
				parent2.updateBranchBoundry(firstArrayIndex, mergedCuboid);
				// Erase the second branch and insert the leaf.
				parent2.eraseBranch(secondArrayIndex);
				// Mark second branch node and all children for removal.
				destroyWithChildren(secondIndex);
				// Use now open slot to store new leaf.
				parent2.insertLeaf(cuboid, value);
			}
		}
	}
	else
		parent.insertLeaf(cuboid, value);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::removeFromNode(const RTreeNodeIndex index, const Cuboid cuboid, auto& openList)
{
	RTreeNodeIndex indexCopy = index;
	// These node references are going to be invalidated by inserting fragments, which may generate a new node.
	// A scope is used to ensure they are not used after they are invalidated.
	{
		Node& parent = m_nodes[indexCopy];
		const auto& parentCuboids = parent.getCuboids();
		const auto& parentDataAndChildIndices = parent.getDataAndChildIndices();
		CuboidArray<nodeSize>::BoolArray interceptMask = parentCuboids.indicesOfIntersectingCuboids(cuboid);
		BitSet interceptBitSet = BitSet::create(interceptMask);
		const int leafCount = parent.getLeafCount();
		if(leafCount != 0)
		{
			SmallSet<std::pair<Cuboid, T>> fragments;
			BitSet interceptBitSetLeaves = interceptBitSet;
			if(leafCount != nodeSize)
				interceptBitSetLeaves.clearAllAfterInclusive(leafCount);
			// Make a copy before destructively iterating the original.
			// TODO: combine two iterations.
			BitSet interceptBitSetLeaves2 = interceptBitSetLeaves;
			while(interceptBitSetLeaves.any())
			{
				const RTreeArrayIndex arrayIndex{interceptBitSetLeaves.getNextAndClear()};
				for(const Cuboid fragment : parentCuboids[arrayIndex.get()].getChildrenWhenSplitByCuboid(cuboid))
					fragments.emplace(fragment, T::create(parentDataAndChildIndices[arrayIndex].data));
			}
			// TODO: this could probably be better in regards to avoiding fragment generation rather then checking for empty. Will have to add more complex DEBUG logic.
			if constexpr(!config_.splitAndMerge)
				assert(fragments.empty());
			// Erase all intercepted leaves.
			parent.eraseLeavesByMask(interceptBitSetLeaves2);
			// Insert fragments. Invalidates parent and cuboids, etc. as well as index.
			for(const auto& [fragment, value] : fragments)
				addToNodeRecursive(indexCopy, fragment, value);
		}
	}
	Node& parent = m_nodes[indexCopy];
	const auto offsetOfFirstChild = parent.offsetOfFirstChild();
	if(parent.hasChildren())
	{
		BitSet interceptBitSet = BitSet::create(parent.getCuboids().indicesOfIntersectingCuboids(cuboid));
		interceptBitSet.clearAllBefore(offsetOfFirstChild.get());
		addIntersectedChildrenToOpenList(parent, interceptBitSet, openList);
	}
	m_toComb.maybeInsert(index);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::removeFromNodeWithValue(const RTreeNodeIndex index, const Cuboid cuboid, auto& openList, const T& value)
{
	assert(value != T::create(nullPrimitive));
	const RTreeNodeIndex indexCopy = index;
	// These node references are going to be invalidated by inserting fragments, which may generate a new node.
	// A scope is used to ensure they are not used after they are invalidated.
	{
		Node& parent = m_nodes[indexCopy];
		const int leafCount = parent.getLeafCount();
		if(leafCount != 0)
		{
			const auto& parentCuboids = parent.getCuboids();
			const auto& parentDataAndChildIndices = parent.getDataAndChildIndices();
			CuboidArray<nodeSize>::BoolArray interceptMask = parentCuboids.indicesOfIntersectingCuboids(cuboid);
			if(!interceptMask.any())
				return;
			BitSet interceptBitSet = BitSet::create(interceptMask);
			// Fragment all intercepted leaves.
			BitSet leafBitSet = interceptBitSet;
			if(leafCount != nodeSize)
				leafBitSet.clearAllAfterInclusive(leafCount);
			// Copy bit set to destructively iterate twice.
			// TODO: combine theses two iterations.
			BitSet leafBitSet2 = leafBitSet;
			SmallSet<Cuboid> fragments;
			while(leafBitSet.any())
			{
				const RTreeArrayIndex arrayIndex{leafBitSet.getNextAndClear()};
				// Only remove leaves with the same value. Remove others from intercept mask so they aren't destroyed.
				if(parentDataAndChildIndices[arrayIndex].data == value.get())
					fragments.insertAll(parentCuboids[arrayIndex.get()].getChildrenWhenSplitByCuboid(cuboid));
				else
					leafBitSet2.unset(arrayIndex.get());
			}
			// erase all intercepted leaves with the same value.
			parent.eraseByMask(leafBitSet2);
			// insert fragments. Invalidates parent and cuboids, as well as indexCopy.
			const auto end = fragments.end();
			for(auto i = fragments.begin(); i < end; ++i)
				addToNodeRecursive(indexCopy, *i, value);
		}
	}
	Node& parent = m_nodes[indexCopy];
	if(parent.hasChildren())
	{
		const auto& parentCuboids = parent.getCuboids();
		BitSet interceptBitSet = BitSet::create(parentCuboids.indicesOfIntersectingCuboids(cuboid));
		interceptBitSet.clearAllBefore(parent.offsetOfFirstChild().get());
		addIntersectedChildrenToOpenList(parent, interceptBitSet, openList);
	}
	m_toComb.maybeInsert(indexCopy);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::removeFromNodeByMask(Node& node, const Eigen::Array<bool, 1, Eigen::Dynamic>& mask)
{
		const auto& nodeDataAndChildIndices = node.getDataAndChildIndices();
		// Mark branches in m_node destroyed.
		for(RTreeArrayIndex i = node.offsetOfFirstChild(); i < nodeSize; ++i)
			if(mask[i.get()])
				destroyWithChildren(RTreeNodeIndex::create(nodeDataAndChildIndices[i].child));
		// Erase branches and leaves from node.
		node.eraseByMask(mask);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::removeFromNodeByMask(Node& node, BitSet mask)
{
		const auto& nodeDataAndChildIndices = node.getDataAndChildIndices();
		// Mark branches in m_node destroyed.
		// Make copy to destructively iterate.
		BitSet mask2 = mask;
		while(mask2.any())
		{
			const RTreeArrayIndex arrayIndex{mask2.getNextAndClear()};
			destroyWithChildren(RTreeNodeIndex::create(nodeDataAndChildIndices[arrayIndex].child));
		}
		// Erase branches and leaves from node.
		node.eraseByMask(mask);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::updateBoundriesMaybe(const SmallSet<RTreeNodeIndex>& nodeIndices)
{
	for(const RTreeNodeIndex index : nodeIndices)
	{
		assert(index != 0);
		Node& node = m_nodes[index];
		const RTreeNodeIndex parentIndex = node.getParent();
		Node& parent = m_nodes[parentIndex];
		const RTreeArrayIndex offset = parent.offsetFor(index);
		if(node.empty())
		{
			parent.eraseBranch(offset);
			m_toComb.maybeInsert(parentIndex);
			m_emptySlots.insert(index);
		}
		else
			parent.updateBranchBoundry(offset, node.getCuboids().boundry());
	}
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::merge(const RTreeNodeIndex destination, const RTreeNodeIndex source)
{
	// TODO: maybe leave source nodes intact instead of striping out leaves?
	const auto leaves = gatherLeavesRecursive(source);
	for(const auto& [leaf, value] : leaves)
		addToNodeRecursive(destination, leaf, value);
}
// This method is identical to the one in rTreeBoolean, other then calling a different tryToMergeLeaves
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::comb()
{
	// Attempt to merge leaves and child nodes.
	// Don't comb empty slots.
	m_toComb.sort();
	m_emptySlots.sort();
	m_toComb.maybeEraseAllWhereBothSetsAreSorted(m_emptySlots);
	// Repeat untill there are no more mergers found, then repeat with parent if it has space to merge child.
	while(!m_toComb.empty())
	{
		auto copy = std::move(m_toComb);
		m_toComb.clear();
		for(const RTreeNodeIndex index : copy)
		{
			Node& node = m_nodes[index];
			if constexpr(config_.splitAndMerge)
				tryToMergeLeaves(node);
			// Try to merge child branches into this branch.
			bool merged = false;
			// plus one because we are removing one as well as adding.
			int capacity = node.unusedCapacity() + 1;
			const auto& nodeDataAndChildIndices = node.getDataAndChildIndices();
			for(RTreeArrayIndex i = node.offsetOfFirstChild(); i < nodeSize; ++i)
			{
				// Take copy rather then reference because the original may be erased.
				const RTreeNodeIndex childIndex = RTreeNodeIndex::create(nodeDataAndChildIndices[i].child);
				Node& childNode = m_nodes[childIndex];
				int childSize = childNode.getChildCount() + childNode.getLeafCount();
				if(childSize <= capacity)
				{
					// Child can fit into parent, copy the elements and discard.
					capacity -= childSize;
					m_emptySlots.insert(childIndex);
					node.eraseBranch(i);
					merge(index, childIndex);
					merged = true;
					// Erasing the branch invalidates i.
					// Since merged is set to true this node will be reinserted into toComb, to find any further mergers.
					break;
				}
			}
			if(merged)
				// If any node merger is found then go for another round of mergers.
				m_toComb.maybeInsert(index);
			else if(index != 0)
			{
				// If no node merger happens check if the parent can merge with this node.
				// If so add it to m_toComb to be checked next iteration.
				const RTreeNodeIndex parentIndex = node.getParent();
				// Add one to capacity because merging will remove this branch.
				if((m_nodes[parentIndex].unusedCapacity() + 1) >= node.getChildCount() + node.getLeafCount())
					m_toComb.maybeInsert(parentIndex);
			}
		}
	}
	validate();
}
// This method is identical to the one in rTreeBoolean.
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::defragment()
{
	// Copy nodes from then end of m_nodes over empty slots.
	// Update parent and child indices.
	assert(m_toComb.empty());
	while(!m_emptySlots.empty())
	{
		const RTreeNodeIndex last = RTreeNodeIndex::create(m_nodes.size() - 1);
		auto found = m_emptySlots.find(last);
		if(found != m_emptySlots.end())
		{
			// Last node in m_nodes is in m_emptySlots.
			m_nodes.popBack();
			m_emptySlots.erase(found);
			continue;
		}
		const RTreeNodeIndex parentIndex = m_nodes[last].getParent();
		// Copy over the last slot in m_emptySlots.
		const RTreeNodeIndex empty = m_emptySlots.back();
		m_emptySlots.popBack();
		const auto& newNode = m_nodes[empty] = m_nodes[last];
		// Discard now copied from node.
		m_nodes.popBack();
		if(parentIndex.exists())
			// Update stored index in parent
			m_nodes[parentIndex].updateChildIndex(last, empty);

		const auto& newNodeChildren = newNode.getDataAndChildIndices();
		for(RTreeArrayIndex i = newNode.offsetOfFirstChild(); i < nodeSize; ++i)
		{
			const RTreeNodeIndex childIndex = RTreeNodeIndex::create(newNodeChildren[i].child);
			assert(childIndex.exists());
			assert(m_nodes[childIndex].getParent() == last);
			m_nodes[childIndex].setParent(empty);
		}
	}
}
// This method is identical to the one in rTreeBoolean.
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::sort()
{
	assert(m_emptySlots.empty());
	assert(m_toComb.empty());
	StrongVector<RTreeNodeIndex, RTreeNodeIndex> indices;
	StrongVector<Node, RTreeNodeIndex> sortedNodes;
	indices.resize(m_nodes.size());
	sortedNodes.resize(m_nodes.size());
	std::iota(indices.begin(), indices.end(), RTreeNodeIndex::create(0));
	// Don't sort the first element, it is always root.
	std::ranges::sort(indices.begin() + 1, indices.end(), std::less{}, [&](const RTreeNodeIndex index) { return m_nodes[index].sortOrder(); });
	sortedNodes[RTreeNodeIndex::create(0)] = m_nodes.front();
	const auto end = m_nodes.size();
	// Copy nodes into new order.
	for(RTreeNodeIndex oldIndex = RTreeNodeIndex::create(1); oldIndex < end; ++oldIndex)
	{
		const RTreeNodeIndex newIndex = indices[oldIndex];
		assert(newIndex != 0);
		sortedNodes[newIndex] = m_nodes[oldIndex];
	}
	// Update copied nodes' parents and children.
	for(RTreeNodeIndex oldIndex{0}; oldIndex < end; ++oldIndex)
	{
		const RTreeNodeIndex newIndex = indices[oldIndex];
		Node& newNode = sortedNodes[newIndex];
		auto& dataAndChildren = newNode.getDataAndChildIndices();
		for(RTreeArrayIndex i = newNode.offsetOfFirstChild(); i != nodeSize; ++i)
		{
			const RTreeNodeIndex oldChildIndex = {dataAndChildren[i].child};
			const RTreeNodeIndex newChildIndex = indices[oldChildIndex];
			dataAndChildren[i].child = newChildIndex.get();
			sortedNodes[newChildIndex].setParent(newIndex);
		}
	}
	// validate.
	for(RTreeNodeIndex index{0}; index < sortedNodes.size(); ++index)
	{
		const Node& node = sortedNodes[index];
		if(index != 0)
		{
			const Node& parent = sortedNodes[node.getParent()];
			const RTreeArrayIndex offset = parent.offsetFor(index);;
			const auto& parentCuboids = parent.getCuboids();
			// Check that cuboid recorded in parent matches boundry of cuboids recorded in child.
			assert(parentCuboids[offset.get()] == node.getCuboids().boundry());
			const int leafCount = node.getLeafCount();
			const RTreeNodeIndex oldIndex = indices.indexFor(index);
			const auto& oldDataAndChildren = m_nodes[oldIndex].getDataAndChildIndices();
			const auto& newDataAndChildren = node.getDataAndChildIndices();
			for(RTreeArrayIndex i{0}; i != leafCount; ++i)
				assert(newDataAndChildren[i].data == oldDataAndChildren[i].data);
			assert(node.getCuboids() == m_nodes[oldIndex].getCuboids());
		}
	}
	m_nodes = std::move(sortedNodes);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::addIntersectedChildrenToOpenList(const Node& node, BitSet interceptMask, auto& openList)
{
	assert(interceptMask.getNext() >= node.offsetOfFirstChild());
	const auto& nodeDataAndChildIndices = node.getDataAndChildIndices();
	while(interceptMask.any())
	{
		const RTreeArrayIndex arrayIndex{interceptMask.getNextAndClear()};
		openList.insert(RTreeNodeIndex::create(nodeDataAndChildIndices[arrayIndex].child));
	}
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
RTreeData<T, config_, nullPrimitive>::RTreeData()
{
	m_nodes.add();
	m_nodes.back().setParent(RTreeNodeIndex::null());
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::beforeJsonLoad() { m_nodes.clear(); }
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::maybeInsert(Cuboid cuboid, const T& value)
{
	assert(value != T::create(nullPrimitive));
	if constexpr(!config_.leavesCanOverlap)
		assert(!queryAnyEqual(cuboid, value));
	else
		for(const T& v : queryGetAll(cuboid))
			assert(this->canOverlap(v, value));
	constexpr RTreeNodeIndex zeroIndex{0};
	addToNodeRecursive(zeroIndex, cuboid, value);
	validate();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::maybeRemove(const Cuboid cuboid)
{
	// Erase all contained branches and leaves.
	constexpr RTreeNodeIndex rootIndex{0};
	clearAllContained(rootIndex, cuboid);
	if constexpr (!config_.leavesCanOverlap && !config_.splitAndMerge)
	{
		assert(!queryAny(cuboid));
		validate();
		return;
	}
	OpenList openList;
	SmallSet<RTreeNodeIndex> toUpdateBoundryMaybe;
	openList.insert(rootIndex);
	while(!openList.empty())
	{
		auto index = openList.back();
		openList.popBack();
		removeFromNode(index, cuboid, openList);
		if(index != 0)
			toUpdateBoundryMaybe.maybeInsert(index);
	}
	updateBoundriesMaybe(toUpdateBoundryMaybe);
	validate();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::maybeRemove(const CuboidSet& cuboids)
{
	//TODO: optimize this like batch queries.
	for(const Cuboid cuboid : cuboids)
		maybeRemove(cuboid);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::maybeInsert(const CuboidSet& cuboids, const T& value)
{
	//TODO: optimize this like batch queries.
	for(const Cuboid cuboid : cuboids)
		maybeInsert(cuboid, value);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::maybeRemove(const Cuboid cuboid, const T& value)
{
	assert(value != T::create(nullPrimitive));
	// Erase all contained branches and leaves.
	constexpr RTreeNodeIndex rootIndex{0};
	clearAllContainedWithValueRecursive(m_nodes[rootIndex], cuboid, value);
	OpenList openList;
	SmallSet<RTreeNodeIndex> toUpdateBoundryMaybe;
	openList.insert(rootIndex);
	while(!openList.empty())
	{
		auto index = openList.back();
		openList.popBack();
		removeFromNodeWithValue(index, cuboid, openList, value);
		//TODO: Check if cuboid is touching the boundry of the node at index from the inside. If not then no need to update the boundry.
		if(index != 0)
			toUpdateBoundryMaybe.maybeInsert(index);
	}
	updateBoundriesMaybe(toUpdateBoundryMaybe);
	validate();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::maybeInsertOrOverwrite(const Cuboid cuboid, const T& value)
{
	// TODO: turn this into a call to updateOrInsert?
	maybeRemove(cuboid);
	maybeInsert(cuboid, value);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::maybeInsertOrOverwrite(const Point3D point, const T& value) { maybeInsertOrOverwrite({point, point}, value); }
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::prepare()
{
	bool toSort = false;
	if(!m_toComb.empty())
	{
		toSort = true;
		comb();
	}
	if(!m_emptySlots.empty())
	{
		toSort = true;
		defragment();
	}
	if(toSort)
		sort();
	validate();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::clear()
{
	m_nodes.resize(1);
	m_nodes[RTreeNodeIndex::create(0)].clear();
	m_emptySlots.clear();
	m_toComb.clear();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
bool RTreeData<T, config_, nullPrimitive>::anyLeafOverlapsAnother() const
{
	CuboidSet seen;
	for(const Cuboid cuboid : getLeafCuboids())
	{
		if(seen.intersects(cuboid))
			return true;
		seen.maybeAdd(cuboid);
	}
	return false;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
Json RTreeData<T, config_, nullPrimitive>::toJson() const
{
	if(empty())
		return Json(nullptr);
	Json output;
	output["nodes"] = Json::array();
	output["nodes"].get_ref<Json::array_t&>().reserve(m_nodes.size());
	for(const Node& node : m_nodes)
			output["nodes"].push_back(node.toJson());
	output["emptySlots"] = m_emptySlots;
	output["toComb"] = m_toComb;
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
CuboidSet RTreeData<T, config_, nullPrimitive>::getLeafCuboids() const
{
	CuboidSet output;
	for(const Node& node : m_nodes)
	{
		int leafCount{node.getLeafCount()};
		const auto& cuboids{node.getCuboids()};
		for(RTreeArrayIndex i{0}; i < leafCount; ++i)
			output.maybeAdd(cuboids[i.get()]);
	}
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
bool RTreeData<T, config_, nullPrimitive>::canPrepare() const
{
	return !m_toComb.empty() || !m_emptySlots.empty();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::validate() const
{
	if(!config_.validate)
		return;
	assert(m_emptySlots.size() <= m_nodes.size());
	for(const RTreeNodeIndex index : m_emptySlots)
		assert(index < m_nodes.size());
	SmallSet<RTreeNodeIndex> childIndices;
	for(RTreeNodeIndex index{0}; index < m_nodes.size(); ++index)
	{
		if(m_emptySlots.contains(index))
			return;
		const Node& node{m_nodes[index]};
		const auto cuboids{node.getCuboids()};
		// Check that cuboid recorded in parent matches boundry of cuboids recorded in child.
		if(index != 0)
		{
			if(m_emptySlots.contains(index))
				continue;
			const Node& parent{m_nodes[node.getParent()]};
			const RTreeArrayIndex offset{parent.offsetFor(index)};
			const auto& parentCuboids{parent.getCuboids()};
			assert(parentCuboids[offset.get()] == cuboids.boundry());
		}
		// Check that leaves don't overlap unless allowed.
		int leafCount{node.getLeafCount()};
		if constexpr(!config_.leavesCanOverlap)
			for(RTreeArrayIndex i{0}; i < leafCount; ++i)
				assert(queryCount(cuboids[i.get()]) == 1);
		const auto dataOrChildIndices = node.getDataAndChildIndices();
		// Check that leaf values are not null.
		for(RTreeArrayIndex i{0}; i < leafCount; ++i)
			assert(T::create(dataOrChildIndices[i].data) != T::create(nullPrimitive));
		// Check that child indices aren't in m_emptySlots and are unique.
		const auto nodeCount = m_nodes.size();
		for(RTreeArrayIndex i{node.offsetOfFirstChild()}; i != nodeSize; ++i)
		{
			RTreeNodeIndex childIndex{dataOrChildIndices[i].child};
			childIndices.insert(childIndex);
			assert(!m_emptySlots.contains(childIndex));
			assert(nodeCount > childIndex);
		}
	}
	// Check that indices in toComb are not also in m_emptySlots.
	for(const RTreeNodeIndex index : m_toComb)
		assert(!m_emptySlots.contains(index));
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::load(const Json& data)
{
	if(data.is_null())
	{
		m_nodes.add();
		m_nodes.back().setParent(RTreeNodeIndex::null());
		return;
	}
	m_nodes.reserve(data["nodes"].size());
	for(const Json& nodeData : data["nodes"])
	{
		Node node;
		node.load(nodeData);
		m_nodes.add(node);
	}
	data["emptySlots"].get_to(m_emptySlots);
	data["toComb"].get_to(m_toComb);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
int RTreeData<T, config_, nullPrimitive>::nodeCount() const
{
	return m_nodes.size() - m_emptySlots.size();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
int RTreeData<T, config_, nullPrimitive>::leafCount() const
{
	int output{0};
	for(RTreeNodeIndex i{0}; i < m_nodes.size(); ++i)
	{
		if(m_emptySlots.contains(i))
			continue;
		const Node& node{m_nodes[i]};
		output += node.getLeafCount();
	}
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
const RTreeData<T, config_, nullPrimitive>::Node& RTreeData<T, config_, nullPrimitive>::getNode(int i) const { return m_nodes[RTreeNodeIndex::create(i)]; }
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
const Cuboid RTreeData<T, config_, nullPrimitive>::getNodeCuboid(int i, int o) const { return m_nodes[RTreeNodeIndex::create(i)].getCuboids()[o]; }
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
RTreeNodeIndex RTreeData<T, config_, nullPrimitive>::getNodeChild(int i, int o) const { return RTreeNodeIndex::create(m_nodes[RTreeNodeIndex::create(i)].getDataAndChildIndices()[RTreeArrayIndex::create(o)].child); }
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
T RTreeData<T, config_, nullPrimitive>::queryPointOne(int x, int y, int z) const { return queryGetOne(Point3D::create(x,y,z)); }
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
T RTreeData<T, config_, nullPrimitive>::queryPointFirst(int x, int y, int z) const
{
	const auto found{queryGetAll(Point3D::create(x,y,z))};
	if(found.empty())
		return T();
	return found.front();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
SmallSet<T> RTreeData<T, config_, nullPrimitive>::queryPointAll(int x, int y, int z) const { return queryGetAll(Point3D::create(x,y,z)); }
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
int RTreeData<T, config_, nullPrimitive>::queryPointCount(int x, int y, int z) const { return queryCount(Point3D::create(x,y,z)); }
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
Cuboid RTreeData<T, config_, nullPrimitive>::queryPointCuboid(int x, int y, int z) const
{
	static const Cuboid null;
	const CuboidSet& result{queryGetAllCuboids(Point3D::create(x,y,z))};
	if(result.empty())
		return null;
	return result.front();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
PointVolumeWidth RTreeData<T, config_, nullPrimitive>::totalNodeVolume() const
{
	PointVolumeWidth output{0};
	const auto end = m_nodes.size();
	for(RTreeNodeIndex index{0}; index < end; ++index)
		if(!m_emptySlots.contains(index))
			output += m_nodes[index].getNodeVolume().get();
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
PointVolumeWidth RTreeData<T, config_, nullPrimitive>::totalLeafVolume() const
{
	PointVolumeWidth output = 0;
	const auto end = m_nodes.size();
	for(RTreeNodeIndex index{0}; index < end; ++index)
		if(!m_emptySlots.contains(index))
			output += m_nodes[index].getLeafVolume().get();
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
int RTreeData<T, config_, nullPrimitive>::getNodeSize() { return nodeSize; }
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
std::string RTreeData<T, config_, nullPrimitive>::toS(int x, int y, int z) const
{
	if constexpr(HastoSMethod<T>)
	{
		std::string output;
		for(const T& value : queryGetAll(Point3D::create(x, y, z)))
			output += value.toS();
		return output;
	}
	else
		assert(false);
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
std::string RTreeData<T, config_, nullPrimitive>::toS() const
{
	std::string output;
	for(const Node& node : m_nodes)
		output += node.toS();
	return output;
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
std::string RTreeData<T, config_, nullPrimitive>::operator()() const { return toS(); }
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
void RTreeData<T, config_, nullPrimitive>::log() const
{
	 for(const Node& node : m_nodes)
	 	node.log();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
Distance RTreeData<T, config_, nullPrimitive>::distanceWithCondition(Point3D point, Distance maxRange, auto&& condition) const
{
	Sphere shape{point, maxRange.toFloat()};
	OpenListMaybeRecursive openList;
	openList.insert(RTreeNodeIndex::create(0));
	while(!openList.empty())
	{
		RTreeNodeIndex index{openList.back()};
		openList.popBack();
		const Node& node = m_nodes[index];
		const CuboidArray<nodeSize>& nodeCuboids = node.getCuboids();
		const StrongArray<DataOrChild, RTreeArrayIndex, nodeSize>& nodeDataAndChildIndices = node.getDataAndChildIndices();
		// If the point query intersects any leaf that passes condition then return 0;
		int leafCount{node.getLeafCount()};
		BitSet pointIntersectMask = BitSet::create(nodeCuboids.indicesOfIntersectingCuboids(point));
		pointIntersectMask.clearAllAfterInclusive(leafCount);
		while(!pointIntersectMask.empty())
		{
			RTreeArrayIndex i{pointIntersectMask.getNextAndClear()};
			T value = T::create(nodeDataAndChildIndices[i].data);
			if(condition(nodeCuboids[i.get()], value))
				return {0};
		}
		auto sphereIntersect{nodeCuboids.indicesOfIntersectingCuboids(shape)};
		BitSet sphereIntersectMask = BitSet::create(sphereIntersect);
		if(!sphereIntersectMask.any())
			continue;
		BitSet leafIntersectMask = sphereIntersectMask;
		leafIntersectMask.clearAllAfterInclusive(leafCount);
		if(leafCount != 0 && !leafIntersectMask.empty())
		{
			float nearestDistanceInNode = nodeCuboids.squaredDistancesTo(point).head(leafCount).minCoeff();
			// Reduce query radius to nearest leaf.
			DistanceFractional nearest{std::min(shape.radius, {std::sqrt(nearestDistanceInNode)})};
			if(nearest < shape.radius)
			{
				shape.radius = nearest;
				// Redo intersect check for children with new radius.
				sphereIntersectMask = BitSet::create(nodeCuboids.indicesOfIntersectingCuboids(shape));
			}
		}
		if(node.hasChildren())
		{
			sphereIntersectMask.clearAllBefore(leafCount);
			if(sphereIntersectMask.any())
				addIntersectedChildrenToOpenList(node, sphereIntersectMask, openList);
		}
	}
	// Radius is the shortest encountered distance.
	return shape.radius.toInt();
}
template<Sortable T, RTreeDataConfig config_, T::Primitive nullPrimitive>
std::vector<int> RTreeData<T, config_, nullPrimitive>::getUniqueHighZ() const
{
	SmallSet<int> output;
	forEachCuboid([&output](Cuboid cuboid){
		output.maybeInsert(cuboid.m_high.z.get());
	});
	output.sort();
	return output.getVector();
}