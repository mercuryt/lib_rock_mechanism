#pragma once

#include "mapWithCuboidKeys.h"
#include "cuboidSet.h"
template<typename T, typename CuboidType, typename CuboidSetType>
void MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::insertOrMerge(CuboidType cuboid, const T& value)
{
	for(auto& [existingCuboid, existingValue] : data)
		if (existingValue == value && existingCuboid != cuboid)
		{
			if(existingCuboid == cuboid)
				return;
			if(cuboid.isTouching(existingCuboid) && cuboid.canMerge(existingCuboid))
			{
				existingCuboid.maybeExpand(cuboid);
				return;
			}
		}
	data.insert({cuboid, value});
}
template<typename T, typename CuboidType, typename CuboidSetType>
void MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::insertOrMerge(const Pair& pair) { insertOrMerge(pair.first, pair.second); }
template<typename T, typename CuboidType, typename CuboidSetType>
void MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::insert(CuboidType cuboid, const T& value) { data.insert({cuboid, value}); }
template<typename T, typename CuboidType, typename CuboidSetType>
void MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::insert(const Pair& pair) { data.insert(pair); }
template<typename T, typename CuboidType, typename CuboidSetType>
void MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::insertAll(const This& other)
{
	for(const auto& pair : other)
		insert(pair);
}
template<typename T, typename CuboidType, typename CuboidSetType>
void MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::maybeRemove(CuboidType cuboid)
{
	auto copy = data;
	data.clear();
	for(auto& [existingCuboid, existingValue] : copy)
	{
		if(!cuboid.intersects(existingCuboid))
			data.insert({existingCuboid, existingValue});
		else if(cuboid.contains(existingCuboid))
			continue;
		else
			for(CuboidType fragment : existingCuboid.getChildrenWhenSplitBy(cuboid))
				data.insert({fragment, existingValue});
	}
}
template<typename T, typename CuboidType, typename CuboidSetType>
void MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::maybeRemoveAll(const CuboidSetType& cuboids)
{
	for(CuboidType cuboid : cuboids)
		maybeRemove(cuboid);
}
template<typename T, typename CuboidType, typename CuboidSetType>
void MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::clear() { data.clear(); }
template<typename T, typename CuboidType, typename CuboidSetType>
void MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::sort()
{
	data.sort([](const Pair& a, const Pair& b){ return a.first == b.first ? a.second < b.second : a.first < b.first; });
}
template<typename T, typename CuboidType, typename CuboidSetType>
void MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::maybeAddOrInsert(const This& other) requires AddableSubtractable<T>
{
	This copy = other;
	while(!copy.empty())
	{
		This leftoverChunks;
		for(auto [otherKey, otherValue] : copy)
		{
			bool handled = false;
			const auto end = data.end();
			for(auto iter = data.begin(); iter != end; ++iter)
			{
				CuboidType key = iter->first;
				T value = iter->second;
				if(key.intersects(otherKey))
				{
					// Intersection is summed, remainder is added to leftovers.
					for(CuboidType fragment : otherKey.getChildrenWhenSplitBy(key))
						leftoverChunks.insert(fragment, otherValue);
					if(key == otherKey)
						iter->second += otherValue;
					else
					{
						CuboidType intersection = key.intersection(otherKey);
						auto fragments = key.getChildrenWhenSplitBy(intersection);
						data.erase(iter);
						for(CuboidType fragmentKey : fragments)
							insertOrMerge(fragmentKey, value);
						insertOrMerge(intersection, otherValue + value);
					}
					handled = true;
					break;
				}
			}
			if(!handled)
				// No intersection, insert normally.
				insertOrMerge(otherKey, otherValue);
		}
		copy = std::move(leftoverChunks);
	}
}
template<typename T, typename CuboidType, typename CuboidSetType>
void MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::maybeSubtractOrRemove(const This& other) requires AddableSubtractable<T>
{
	This copy = other;
	while(!copy.empty())
	{
		This leftoverChunks;
		for(auto [otherKey, otherValue] : copy)
		{
			const auto end = data.end();
			for(auto iter = data.begin(); iter != end; ++iter)
			{
				CuboidType key = iter->first;
				T value = iter->second;
				if(key.intersects(otherKey))
				{
					assert(value >= otherValue);
					// Intersection is subtracted, remainder is added to leftovers.
					for(CuboidType fragment : otherKey.getChildrenWhenSplitBy(key))
						leftoverChunks.insert(fragment, otherValue);
					CuboidType intersection = key.intersection(otherKey);
					auto fragments = key.getChildrenWhenSplitBy(intersection);
					data.erase(iter);
					for(CuboidType fragmentKey : fragments)
						insertOrMerge(fragmentKey, value);
					if(otherValue != value)
						insertOrMerge(intersection, value - otherValue);
					break;
				}
			}
		}
		copy = std::move(leftoverChunks);
	}
}
template<typename T, typename CuboidType, typename CuboidSetType>
T& MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::operator[](CuboidType cuboid)
{
	auto found = find(cuboid); assert(found != data.end()); return found->second;
}
template<typename T, typename CuboidType, typename CuboidSetType>
MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::Iterator MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::find(CuboidType cuboid)
{
	return std::ranges::find(data.m_data, cuboid, &std::pair<CuboidType, T>::first);
}
template<typename T, typename CuboidType, typename CuboidSetType>
MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::Iterator MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::query(PointType point)
{
	return std::ranges::find_if(data.m_data, [point](const auto& pair){ return pair.first.contains(point); });
}
template<typename T, typename CuboidType, typename CuboidSetType>
CuboidType MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::boundry() const
{
	assert(!empty());
	PointType high = PointType::min();
	PointType low = PointType::max();
	for(const auto& [cuboid, value] : data)
	{
		high = high.max(cuboid.m_high);
		low = low.min(cuboid.m_low);
	}
	return {high, low};
}
template<typename T, typename CuboidType, typename CuboidSetType>
CuboidSetType MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::toCuboidSet() const
{
	CuboidSetType output;
	output.reserve(data.size());
	for(const auto& pair : data)
		output.add(pair.first);
	return output;
}
template<typename T, typename CuboidType, typename CuboidSetType>
bool MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::contains(Point3D point) const
{
	for(const Pair& pair : data)
		if(pair.first.contains(point))
			return true;
	return false;
}
template<typename T, typename CuboidType, typename CuboidSetType>
bool MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::contains(Offset3D point) const
{
	for(const Pair& pair : data)
		if(pair.first.contains(point))
			return true;
	return false;
}
template<typename T, typename CuboidType, typename CuboidSetType>
PointVolume MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::volume() const
{
	PointVolume output{0};
	for(const auto& pair : data)
		output += pair.first.volume();
	return output;
}
template<typename T, typename CuboidType, typename CuboidSetType>
std::string MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>::toS() const
{
	std::string output;
	for(const auto& [cuboid, value] : data)
	{
		output += cuboid.toS() + " : ";
		if constexpr(HastoSMethod<T>)
			output += value.toS() + ", ";
		else if constexpr(std::is_pointer<T>())
			output += std::to_string((uintptr_t)value) + ", ";
		else if constexpr(Numeric<T>)
			output += std::to_string(value) + ", ";
		else
			assert(false);
	}
	return output;
}
template<typename T>
void MapWithOffsetCuboidKeys<T>::rotate2D(Facing4 facing)
{
	for(auto& [key, value] : this->data)
		key.rotate2D(facing);
}
template<typename T>
MapWithOffsetCuboidKeys<T>MapWithOffsetCuboidKeys<T>::rotated2D(Facing4 facing) const
{
	auto output = *this;
	output.rotate2D(facing);
	return output;
}
template<typename T>
MapWithOffsetCuboidKeys<T> MapWithOffsetCuboidKeys<T>::applyOffset(Offset3D offset) const
{
	auto output = *this;
	for(auto& [cuboid, value] : output)
		cuboid.shift(offset, {1});
	return output;
}
template<typename T>
MapWithOffsetCuboidKeys<T> MapWithOffsetCuboidKeys<T>::shiftAndRotateAndRemoveIntersectionWithOriginal(Offset3D offset, Facing4 previousRotation, Facing4 newRotation) const
{
	MapWithOffsetCuboidKeys<T> output;
	for(const auto& [cuboid, value] : this->data)
	{
		OffsetCuboid shifted = cuboid;
		shifted.rotate2D(previousRotation, newRotation);
		shifted.shift(offset, {1});
		output.insert({shifted, value});
	}
	for(const auto& [cuboid, value] : this->data)
		output.maybeRemove(cuboid);
	return output;
}
template<typename T>
MapWithCuboidKeys<T> MapWithOffsetCuboidKeys<T>::relativeTo(Point3D location) const
{
	MapWithCuboidKeys<T> output;
	for(const auto& [cuboid, value] : this->data)
		output.insert(Cuboid::create(cuboid.relativeToPoint(location)), value);
	return output;
}