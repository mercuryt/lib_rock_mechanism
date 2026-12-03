#include "shape.h"
#include "space/space.h"
#include "geometry/cuboidSet.h"
#include "deserializationMemo.h"
#include "numericTypes/types.h"
#include "util.h"
#include "geometry/point3D.h"
#include "space/adjacentOffsets.h"
#include <string>
#include <sys/types.h>
//TODO: radial symetry for 2x2 and 3x3, etc.
ShapeId Shape::create(std::string name, MapWithOffsetCuboidKeys<CollisionVolume>&& positions, int displayScale)
{
	g_shapeData.m_name.add(name);
	g_shapeData.m_displayScale.add(displayScale);
	g_shapeData.m_isMultiTile.add(positions.volume() != 1);
	g_shapeData.m_isRadiallySymetrical.add(positions.size() == 1);
	g_shapeData.m_positions.add(std::move(positions));
	g_shapeData.m_occupiedOffsetsCache.add();
	g_shapeData.m_adjacentOffsetsCache.add();
	g_shapeData.m_boundryOffsetCache.add();
	ShapeId id = ShapeId::create(g_shapeData.m_name.size() - 1);
	for(Facing4 i = Facing4::North; i != Facing4::Null; i = Facing4((int)i + 1))
	{
		g_shapeData.m_occupiedOffsetsCache[id][(int)i] = g_shapeData.m_positions[id].rotated2D(i);
		g_shapeData.m_adjacentOffsetsCache[id][(int)i] = makeAdjacentCuboidsWithFacing(id, i);
		g_shapeData.m_boundryOffsetCache[id][(int)i] = makeOffsetCuboidBoundryWithFacing(id, i);
	}
	return id;
}
int Shape::size() { return g_shapeData.m_name.size(); }
OffsetCuboid Shape::getBoundry(ShapeId id, Facing4 facing) { return g_shapeData.m_boundryOffsetCache[id][(int)facing]; }
const MapWithOffsetCuboidKeys<CollisionVolume>& Shape::positionsWithFacing(ShapeId id, Facing4 facing) { return g_shapeData.m_occupiedOffsetsCache[id][(int)facing]; }
const OffsetCuboidSet& Shape::adjacentCuboidsWithFacing(ShapeId id, Facing4 facing) { return g_shapeData.m_adjacentOffsetsCache[id][(int)facing]; }
OffsetCuboidSet Shape::makeAdjacentCuboidsWithFacing(ShapeId id, Facing4 facing)
{
	OffsetCuboidSet output;
	const auto& occupiedOffsets = g_shapeData.m_occupiedOffsetsCache[id][(int)facing];
	for(const auto& [offsetCuboid, volume] : occupiedOffsets)
	{
		OffsetCuboid inflated = offsetCuboid;
		inflated.inflate({1});
		output.maybeAdd(inflated);
	}
	for(const auto& [offsetCuboid, volume] : occupiedOffsets)
		output.maybeRemove(offsetCuboid);
	return output;
}
MapWithOffsetCuboidKeys<CollisionVolume> Shape::getCuboidsWithVolumeByZLevel(ShapeId id, Distance z)
{
	MapWithOffsetCuboidKeys<CollisionVolume> output;
	const OffsetCuboid plane{Offset3D(Offset::max(), Offset::max(), Offset::create(z.get())), Offset3D(Offset::min(), Offset::min(), Offset::create(z.get()))};
	for(const auto& [offsetCuboid, volume] : g_shapeData.m_positions[id])
		if(plane.intersects(offsetCuboid))
			output.insertOrMerge(plane.intersection(offsetCuboid), volume);
	return output;
}
CuboidSet Shape::getCuboidsOccupiedAt(ShapeId id, const Space& space, Point3D location, Facing4 facing)
{
	CuboidSet output;
	output.reserve(g_shapeData.m_positions[id].size());
	const OffsetCuboid offsetBoundry = space.offsetBoundry();
	for(const auto& [offsetCuboid, volume] : g_shapeData.m_occupiedOffsetsCache[id][(int)facing])
	{
		const OffsetCuboid relativeOffsetCuboid = offsetCuboid.relativeToPoint(location);
		assert(offsetBoundry.contains(relativeOffsetCuboid));
		const Cuboid cuboid = Cuboid::create(relativeOffsetCuboid);
		output.maybeAdd(cuboid);
	}
	return output;
}
OffsetCuboid Shape::makeOffsetCuboidBoundryWithFacing(ShapeId id, Facing4 facing)
{
	OffsetCuboid output;
	for(const auto& [offsetCuboid, volume] : g_shapeData.m_occupiedOffsetsCache[id][(int)facing])
		if(!output.exists())
			output = offsetCuboid;
		else
			output.maybeExpand(offsetCuboid);
	return output;
}
CuboidSet Shape::getCuboidsOccupiedAndAdjacentAt(ShapeId id, const Space& space, Point3D location, Facing4 facing)
{
	CuboidSet output;
	const OffsetCuboid offsetBoundry = space.offsetBoundry();
	for(const auto& [offsetCuboid, volume] : g_shapeData.m_occupiedOffsetsCache[id][(int)facing])
	{
		OffsetCuboid relativeOffsetCuboid = offsetCuboid.relativeToPoint(location);
		relativeOffsetCuboid.inflate({1});
		const Cuboid cuboid = Cuboid::create(offsetBoundry.intersection(relativeOffsetCuboid));
		output.maybeAdd(cuboid);
	}
	return output;
}
MapWithCuboidKeys<CollisionVolume> Shape::getCuboidsOccupiedAtWithVolume(ShapeId id, const Space& space, Point3D location, Facing4 facing)
{
	assert(location.exists());
	assert(space.boundry().contains(location));
	assert(facing != Facing4::Null);
	MapWithCuboidKeys<CollisionVolume> output;
	output.reserve(g_shapeData.m_positions[id].size());
	const OffsetCuboid offsetBoundry = space.offsetBoundry();
	for(const auto& [offsetCuboid, volume] : positionsWithFacing(id, facing))
	{
		const OffsetCuboid relativeOffsetCuboid = offsetCuboid.relativeToPoint(location);
		assert(offsetBoundry.contains(relativeOffsetCuboid));
		const Cuboid cuboid = Cuboid::create(relativeOffsetCuboid);
		output.insert(cuboid, volume);
	}
	return output;
}
CuboidSet Shape::getCuboidsWhichWouldBeAdjacentAt(ShapeId id, const Space& space, Point3D location, Facing4 facing)
{
	CuboidSet output;
	output.reserve(g_shapeData.m_positions[id].size());
	const OffsetCuboid offsetBoundry = space.offsetBoundry();
	for(const OffsetCuboid& offsetCuboid : g_shapeData.m_adjacentOffsetsCache[id][(int)facing])
	{
		OffsetCuboid relativeOffsetCuboid = offsetCuboid.relativeToPoint(location);
		if(!offsetBoundry.intersects(relativeOffsetCuboid))
			continue;
		const Cuboid cuboid = Cuboid::create(offsetBoundry.intersection(relativeOffsetCuboid));
		output.maybeAdd(cuboid);
	}
	return output;
}
Point3D Shape::getPointWhichWouldBeOccupiedAtWithPredicate(ShapeId id, const Space& space, Point3D location, Facing4 facing, std::function<bool(const Point3D)> predicate)
{
	const OffsetCuboid offsetBoundry = space.offsetBoundry();
	for(const auto& [offsetCuboid, volume] : g_shapeData.m_occupiedOffsetsCache[id][(int)facing])
	{
		OffsetCuboid relativeOffsetCuboid = offsetCuboid.relativeToPoint(location);
		assert(offsetBoundry.contains(relativeOffsetCuboid));
		const Cuboid cuboid = Cuboid::create(relativeOffsetCuboid);
		for(Point3D point : cuboid)
			if(predicate(point))
				return point;
	}
	return Point3D::null();
}
Point3D Shape::getPointWhichWouldBeAdjacentAtWithPredicate(ShapeId id, const Space& space, Point3D location, Facing4 facing, std::function<bool(const Point3D)> predicate)
{
	const OffsetCuboid offsetBoundry = space.offsetBoundry();
	for(const OffsetCuboid& offsetCuboid : g_shapeData.m_adjacentOffsetsCache[id][(int)facing])
	{
		OffsetCuboid relativeOffsetCuboid = offsetCuboid.relativeToPoint(location);
		if(!offsetBoundry.intersects(relativeOffsetCuboid))
			continue;
		const Cuboid cuboid = Cuboid::create(offsetBoundry.intersection(relativeOffsetCuboid));
		for(Point3D point : cuboid)
			if(predicate(point))
				return point;
	}
	return Point3D::null();
}
CollisionVolume Shape::getCollisionVolumeAtLocation(ShapeId id)
{
	return g_shapeData.m_positions[id].query(Offset3D::create(0,0,0))->second;
}
CollisionVolume Shape::getTotalCollisionVolume(ShapeId id)
{
	CollisionVolume output = CollisionVolume::create(0);
	for(const auto& [offset, volume] : getOffsetCuboidsWithVolume(id))
		output += volume * offset.volume().get();
	return output;
}
int Shape::getCuboidsCount(ShapeId id)
{
	return getOffsetCuboidsWithVolume(id).size();
}
const MapWithOffsetCuboidKeys<CollisionVolume>& Shape::getOffsetCuboidsWithVolume(ShapeId id)
{
	return g_shapeData.m_positions[id];
}
const OffsetCuboid Shape::getOffsetCuboidBoundryWithFacing(ShapeId id, Facing4 facing)
{
	return g_shapeData.m_boundryOffsetCache[id][(int)facing];
}
const Cuboid Shape::getBoundryAtWithFacing(ShapeId id, const Space& space, Point3D location, Facing4 facing)
{
	OffsetCuboid offset = getOffsetCuboidBoundryWithFacing(id, facing).relativeToPoint(location);
	assert(space.offsetBoundry().contains(offset));
	return Cuboid::create(offset);
}
ShapeId Shape::byName(const std::string& name)
{
	auto found = g_shapeData.m_name.find(name);
	if(found == g_shapeData.m_name.end())
		return loadFromName(name);
	return ShapeId::create(found - g_shapeData.m_name.begin());
}
std::string Shape::getName(ShapeId id) { return g_shapeData.m_name[id]; }
int Shape::getDisplayScale(ShapeId id) { return g_shapeData.m_displayScale[id]; }
bool Shape::getIsMultiTile(ShapeId id) { return g_shapeData.m_isMultiTile[id]; }
bool Shape::getIsRadiallySymetrical(ShapeId id) { return g_shapeData.m_isRadiallySymetrical[id]; }
// TODO: cache this.
Offset Shape::getZSize(ShapeId id)
{
	assert(!g_shapeData.m_positions[id].empty());
	//TODO: why aren't the type of high and low OffsetWidth?
	Offset high = Offset::min();
	Offset low = Offset::max();
	for(const auto& [offsetCuboid, volume] : g_shapeData.m_positions[id])
	{
		high = std::max(high, offsetCuboid.m_high.z);
		low = std::min(low, offsetCuboid.m_low.z);
	}
	return high - low + 1;
}
Distance Shape::getDistanceFromBack(ShapeId id)
{
	OffsetCuboid boundry = g_shapeData.m_boundryOffsetCache[id][0];
	// Default shapes face north. A negitive y value in the low point of the boundry indicates length behind location point.
	if(boundry.m_low.y == 0)
		return {0};
	assert(boundry.m_low.y < 0);
	return Distance::create((boundry.m_low.y * - 1).get());
}
Distance Shape::getDistanceFromFront(ShapeId id)
{
	OffsetCuboid boundry = g_shapeData.m_boundryOffsetCache[id][0];
	// Default shapes face north. A position y value in the high point of the boundry indicates length in front of location point.
	if(boundry.m_high.y == 0)
		return {0};
	assert(boundry.m_high.y > 0);
	return Distance::create((boundry.m_high.y).get());
}
Distance Shape::getHeight(ShapeId id)
{
	OffsetCuboid boundry = g_shapeData.m_boundryOffsetCache[id][0];
	return Distance::create(boundry.sizeZ().get());
	// Default shapes face north. 1).get()};
}
PointVolume Shape::getNumberOfPointsOnLeadingFaceAtOrBelowLevel(ShapeId id, Offset zLevel)
{
	// TODO: could be optimized to run in fewer loops.
	auto positions = g_shapeData.m_positions[id].toCuboidSet();
	positions.maybeRemove(OffsetCuboid{Offset3D::max(), Offset3D{Offset::min(), Offset::min(), zLevel}});
	auto face = positions.getFaceNorth();
	face.shift(Facing6::North);
	face.maybeRemove(positions);
	return face.volume();
}
bool Shape::isInBoundsAt(ShapeId id, const Space& space, Point3D location, Facing4 facing)
{
	OffsetCuboid bounds = space.offsetBoundry();
	OffsetCuboid offsetBounds = getOffsetCuboidBoundryWithFacing(id, facing);
	return !(
		((offsetBounds.m_high.toCoordinates() + location.toCoordinates().cast<OffsetWidth>()) > bounds.m_high.toCoordinates()).any() ||
		((offsetBounds.m_low.toCoordinates() + location.toCoordinates().cast<OffsetWidth>()) < 0).any()
	);
}
bool Shape::hasShape(const std::string& name)
{
	auto found = g_shapeData.m_name.find(name);
	return found != g_shapeData.m_name.end();
}
MapWithOffsetCuboidKeys<CollisionVolume> Shape::applyOffsetAndRotationAndSubtractOriginal(ShapeId shape, Offset3D offset, Facing4 initialFacing, Facing4 newFacing)
{
	const MapWithOffsetCuboidKeys<CollisionVolume>& positionsWithinitialFacing = g_shapeData.m_occupiedOffsetsCache[shape][(int)initialFacing];
	const MapWithOffsetCuboidKeys<CollisionVolume>& positionsWithNewFacing = g_shapeData.m_occupiedOffsetsCache[shape][(int)newFacing];
	MapWithOffsetCuboidKeys<CollisionVolume> positionsWithNewFacingOffset = positionsWithNewFacing.applyOffset(offset);
	// TODO: Make difference in volumes instead of treating the initial facing positions as full volume?
	positionsWithNewFacingOffset.maybeRemoveAll(positionsWithinitialFacing.toCuboidSet());
	return positionsWithNewFacingOffset;
}
ShapeId Shape::loadFromName(std::string name)
{
	Json data = Json::parse(name);
	MapWithOffsetCuboidKeys<CollisionVolume> positions;
	data.get_to(positions);
	// Runtime shapes always have display scale = 1
	return Shape::create(name, std::move(positions), 1);
}
ShapeId Shape::mutateAdd(ShapeId id, std::pair<OffsetCuboid, CollisionVolume> position)
{
	MapWithOffsetCuboidKeys<CollisionVolume> positions;
	positions.insert(position);
	return mutateAddMultiple(id, positions);
}
ShapeId Shape::mutateAddMultiple(ShapeId shape, const MapWithOffsetCuboidKeys<CollisionVolume>& positions)
{
	// Make a copy.
	MapWithOffsetCuboidKeys<CollisionVolume> merged = g_shapeData.m_positions[shape];
	merged.insertAll(positions);
	// TODO: merge cuboids.
	return createCustom(std::move(merged));
}
ShapeId Shape::mutateRemove(ShapeId id, std::pair<OffsetCuboid, CollisionVolume> pair)
{
	MapWithOffsetCuboidKeys<CollisionVolume> cuboids;
	cuboids.insert(pair);
	return mutateRemoveMultiple(id, cuboids);
}
ShapeId Shape::mutateRemoveMultiple(ShapeId id, const MapWithOffsetCuboidKeys<CollisionVolume>& cuboids)
{
	// Make a copy.
	MapWithOffsetCuboidKeys<CollisionVolume> purged = g_shapeData.m_positions[id];
	purged.maybeSubtractOrRemove(cuboids);
	purged.sort();
	return createCustom(std::move(purged));
}
ShapeId Shape::mutateMultiplyVolume(ShapeId id, const Quantity quantity)
{
	// Make a copy.
	MapWithOffsetCuboidKeys<CollisionVolume> copy = g_shapeData.m_positions[id];
	for(auto& [offsetCuboid, volume] : copy)
		volume *= quantity.get();
	return createCustom(std::move(copy));
}
Distance Shape::getRadius(ShapeId id)
{
	// TODO:(optimization) cache this.
	OffsetCuboid boundry = getOffsetCuboidBoundryWithFacing(id, Facing4::North);
	int maxDimension = std::max({boundry.sizeX().get(), boundry.sizeY().get(), boundry.sizeZ().get()});
	return Distance::create(maxDimension / 2);
}
std::string Shape::makeName(const MapWithOffsetCuboidKeys<CollisionVolume>& positions)
{
	Json data(positions);
	return data.dump();
}
ShapeId Shape::createCustom(MapWithOffsetCuboidKeys<CollisionVolume>&& positions)
{
	positions.sort();
	std::string name = makeName(positions);
	ShapeId output = Shape::byName(name);
	if(output.exists())
		return output;
	// Runtime shapes always have display scale = 1
	return Shape::create(name, std::move(positions), 1);
}