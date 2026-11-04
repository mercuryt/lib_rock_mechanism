#pragma once

#include "cuboidSet.h"
#include "../dataStructures/smallSet.h"
#include "../concepts.h"
#include "../json.h"

template<typename T, typename CuboidType, typename CuboidSetType>
struct MapWithCuboidKeysBase
{
	using PointType = typename CuboidType::PointType;
	using This = MapWithCuboidKeysBase<T, CuboidType, CuboidSetType>;
	using Pair = std::pair<CuboidType, T>;
	SmallSet<Pair> data;
	using ConstIterator = SmallSet<Pair>::const_iterator;
	using Iterator = SmallSet<Pair>::iterator;
	// If the cuboid is adjacent to another such that they can merge with the resulting cuboid having a volume equal to the sum of the two merged cuboid's volumes and where the two cuboids have the same value then overwrite the existing cuboid with the merged cuboid. Otherwise add to end.
	void insertOrMerge(CuboidType cuboid, const T& value);
	void insertOrMerge(const Pair& pair);
	void insert(CuboidType cuboid, const T& value);
	void insert(const Pair& pair);
	void insertAll(const This& other);
	void maybeRemove(CuboidType cuboid);
	void maybeRemoveAll(const CuboidSetType& cuboids);
	void clear();
	void reserve(int capacity) { data.reserve(capacity); }
	void sort();
	// Only valid if T is a numeric type.
	void maybeSubtractOrRemove(const This& other) requires AddableSubtractable<T>;
	void maybeAddOrInsert(const This& other) requires AddableSubtractable<T>;

	[[nodiscard]] ConstIterator begin() const { return data.begin(); }
	[[nodiscard]] ConstIterator end() const { return data.end(); }
	[[nodiscard]] Iterator begin() { return data.begin(); }
	[[nodiscard]] Iterator end() { return data.end(); }
	[[nodiscard]] auto size() const { return data.size(); }
	[[nodiscard]] bool empty() const { return data.empty(); }
	[[nodiscard]] T& operator[](CuboidType cuboid);
	[[nodiscard]] Iterator find(CuboidType cuboid);
	[[nodiscard]] Iterator query(PointType point);
	[[nodiscard]] CuboidType boundry() const;
	[[nodiscard]] bool contains(Point3D point) const;
	[[nodiscard]] bool contains(Offset3D point) const;
	[[nodiscard]] Pair front() const { assert(!empty()); return data.front(); }
	[[nodiscard]] CuboidSetType toCuboidSet() const;
	[[nodiscard]] PointVolume volume() const;
	[[nodiscard]] std::string toS() const;
};

template<typename T>
struct MapWithCuboidKeys final : public MapWithCuboidKeysBase<T, Cuboid, CuboidSet> { };
template<typename T>
struct MapWithOffsetCuboidKeys final : public MapWithCuboidKeysBase<T, OffsetCuboid, OffsetCuboidSet>
{
	void rotate2D(Facing4 facing);
	[[nodiscard]] MapWithOffsetCuboidKeys<T> rotated2D(Facing4 facing) const;
	//TODO: this is defined here rather then the base class to simplify returning the derived type, but the logic could be useful for the non offset variant as well.
	[[nodiscard]] MapWithOffsetCuboidKeys<T> shiftAndRotateAndRemoveIntersectionWithOriginal(Offset3D offset, Facing4 previousRotation, Facing4 newRotation) const;
	[[nodiscard]] MapWithOffsetCuboidKeys<T> applyOffset(Offset3D offset) const;
	[[nodiscard]] MapWithCuboidKeys<T> relativeTo(Point3D location) const;
};
// Custom json serialization is used here because OffsetCuboid is loaded from config/shapes.json.
template<typename T>
void to_json(Json& data, const MapWithCuboidKeys<T>& map)
{
	for(const auto& [cuboid, value] : map)
		data.push_back({{cuboid.m_high, cuboid.m_low}, value});
}
template<typename T>
void from_json(const Json& data, MapWithCuboidKeys<T>& map)
{
	map.clear();
	for(const Json& pair : data)
	{
		Point3D high;
		Point3D low;
		if(pair[0].size() == 2)
		{
			high = pair[0][0].get<Point3D>();
			low = pair[0][1].get<Point3D>();
		}
		else
			high = low = pair[0].get<Point3D>();
		Cuboid cuboid = Cuboid::create(high, low);
		T value = pair[1].get<T>();
		map.insert(cuboid, value);
	}
}
template<typename T>
void to_json(Json& data, const MapWithOffsetCuboidKeys<T>& map)
{
	for(const auto& [cuboid, value] : map)
		data.push_back({{cuboid.m_high, cuboid.m_low}, value});
}
template<typename T>
void from_json(const Json& data, MapWithOffsetCuboidKeys<T>& map)
{
	map.clear();
	for(const Json& pair : data)
	{
		Offset3D high;
		Offset3D low;
		if(pair[0].size() == 2)
		{
			high = pair[0][0].get<Offset3D>();
			low = pair[0][1].get<Offset3D>();
		}
		else
			high = low = pair[0].get<Offset3D>();
		OffsetCuboid cuboid = OffsetCuboid::create(high, low);
		T value = pair[1].get<T>();
		map.insert(cuboid, value);
	}
}