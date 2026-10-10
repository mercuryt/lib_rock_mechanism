#pragma once
#include "../numericTypes/types.h"
#include "../reference.h"
#include "../geometry/point3D.h"
#include "../geometry/pointSet.h"
#include <vector>
#include <memory_resource>

using LocationBucketContentsIndexWidth = int;
class LocationBucketContentsIndex : public StrongInteger<LocationBucketContentsIndex, LocationBucketContentsIndexWidth, INT32_MAX, 0>
{
public:
	LocationBucketContentsIndex() = default;
	struct Hash { [[nodiscard]] size_t operator()(LocationBucketContentsIndex index) const { return index.get(); } };
};

class LocationBucket
{
	Point3DSet m_points;
	Eigen::Array<int, 1, Eigen::Dynamic> m_visionRangeSquared;
	Eigen::Array<Facing4, 1, Eigen::Dynamic> m_facing;
	StrongVector<ActorReference, LocationBucketContentsIndex> m_actors;
	void sort() { /* todo. */}
	void remove(LocationBucketContentsIndex index);
	[[nodiscard]] Eigen::Array<bool, 2, Eigen::Dynamic> canSeeAndCanBeSeenByDistanceAndFacingFilter(Point3D location, Facing4 facing, DistanceSquared visionRangeSquared) const;
	[[nodiscard]] Eigen::Array<bool, 1, Eigen::Dynamic> canBeSeenByDistanceAndFacingFilter(Point3D location) const;
public:
	void insert(ActorReference actor, Point3D point, DistanceSquared visionRangeSquared, Facing4 facing);
	void remove(ActorReference actor);
	void copyIndex(const LocationBucket& other, LocationBucketContentsIndex otherIndex);
	void updateVisionRangeSquared(ActorReference actor, Point3D point, DistanceSquared visionRangeSquared);
	void prefetch() const;
	void reserve(int size);
	// TODO: prevent checking line of sight to multi tile creaters straddling location bucket boundry.
	[[nodiscard]] const std::pair<const std::vector<ActorReference>*, Eigen::Array<bool, 2, Eigen::Dynamic>>
	visionRequestQuery(const Area& area, Point3D position, Facing4 facing, DistanceSquared getVisionRangeSquared, const CuboidSet& occupied, Distance largestVisionRange) const;
	[[nodiscard]] const std::pair<const StrongVector<ActorReference, LocationBucketContentsIndex>*, Eigen::Array<bool, 1, Eigen::Dynamic>>
	anyCanBeSeenQuery(const Area& area, Cuboid cuboid, const Point3DSet& points) const;
	[[nodiscard]] const std::pair<const StrongVector<ActorReference, LocationBucketContentsIndex>*, Eigen::Array<bool, 1, Eigen::Dynamic>>
	anyCanBeSeenQuery(const Area& area, Cuboid cuboid, const Point3DSet& points, const Eigen::Array<bool, 1, Eigen::Dynamic>& alreadyConfirmed) const;
	[[nodiscard]] const Point3DSet& getPoints() const { return m_points; }
	[[nodiscard]] int size() const { return m_actors.size(); }
	[[nodiscard]] bool empty() const { return m_actors.empty(); }
	[[nodiscard]] bool contains(ActorReference actor, Point3D coordinates) const;
	[[nodiscard]] Eigen::Array<bool, 1, Eigen::Dynamic> indicesWhichIntersectShape(const auto& queryShape) const;
	[[nodiscard]] Point3D getPosition(LocationBucketContentsIndex index) const { return m_points[index.get()]; }
	[[nodiscard]] DistanceSquared getVisionRangeSquared(LocationBucketContentsIndex index) const { return DistanceSquared::create(m_visionRangeSquared[index.get()]); }
	[[nodiscard]] Facing4 getFacing(LocationBucketContentsIndex index) const { return m_facing[index.get()]; }
};
