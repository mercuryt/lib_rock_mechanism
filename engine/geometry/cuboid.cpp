#include "cuboid.h"
#include "sphere.h"
#include "offsetCuboid.h"
#include "cuboidSet.h"
#include "paramaterizedLine.h"
#include "../area/area.h"
#include "../numericTypes/types.h"
#include "../space/space.h"
#include "../space/adjacentOffsets.h"

#include <cassert>
Cuboid::Cuboid(Point3D highest, Point3D lowest) : m_high(highest), m_low(lowest)
{
	if(!m_high.exists())
	{
		assert(!m_low.exists());
		return;
	}
	assert((m_high.toCoordinates() >= m_low.toCoordinates()).all());
}
CuboidSet Cuboid::toSet() const
{
	return CuboidSet::create(*this);
}
bool Cuboid::contains(Point3D point) const
{
	if(!m_high.exists())
	{
		assert(!m_low.exists());
		return false;
	}
	assert(m_low.exists());
	const bool highResult = m_high >= point;
	const bool lowResult = m_low <= point;
	return highResult && lowResult;
}
bool Cuboid::contains(Cuboid cuboid) const
{
	return contains(cuboid.m_high) && contains(cuboid.m_low);
}
bool Cuboid::contains(Offset3D offset) const
{
	assert(offset.exists());
	return offset >= m_low.toOffset() && offset <= m_high.toOffset();
}
bool Cuboid::contains(const OffsetCuboid cuboid) const
{
	return contains(cuboid.m_high) && contains(cuboid.m_low);
}
bool Cuboid::contains(const CuboidSet& cuboids) const { return contains(cuboids.boundry()); }
bool Cuboid::canMerge(Cuboid other) const
{
	if(!isTouching(other))
		return false;
	// Can merge requires that the two cuboids share 2 out of 3 axies of symetry.
	int sum =
		(int)(other.m_high.x == m_high.x && other.m_low.x == m_low.x) +
		(int)(other.m_high.y == m_high.y && other.m_low.y == m_low.y) +
		(int)(other.m_high.z == m_high.z && other.m_low.z == m_low.z);
	assert(sum != 3);
	return sum == 2;
}
Cuboid Cuboid::canMergeSteal(Cuboid other) const
{
	// Can merge requires that the two cuboids share 2 out of 3 axies of symetry.
	// can merge steal allows the stolen from cuboid (other) to be larger then the face presented to it by the expanding cuboid.
	Facing6 facing = getFacing6TwordsOtherCuboid(other);
	// Get face adjacent to other.
	Cuboid face = getFace(facing);
	// Shift the face one unit into other.
	face.shift(facing, Distance::create(0));
	assert(canMerge(face));
	// If other does not fully contain the face then we cannot steal.
	if(!other.contains(face))
		return {};
	// Find another face on the opposite side of other by copying face and shifting it by other's width.
	Distance depth = other.dimensionForFacing(facing);
	if(depth == 1)
		return face;
	auto face2 = face;
	// Subtract 1 because face is already inside other.
	face2.shift(facing, depth - 1);
	// Combine the two faces and return.
	Cuboid output;
	if(face.m_high >= face2.m_high)
	{
		assert(face2.m_low <= face.m_low);
		output = {face.m_high, face2.m_low};
	}
	else
	{
		assert(face.m_low <= face2.m_low);
		output = {face2.m_high, face.m_low};
	}
	assert(canMerge(output));
	return output;
}
Cuboid Cuboid::sum(Cuboid other) const
{
	assert(canMerge(other));
	return {m_high.max(other.m_high), m_low.min(other.m_low)};
}
OffsetCuboid Cuboid::difference(Point3D other) const
{
	return OffsetCuboid::create(m_high.toOffset() - other, m_low.toOffset() - other);
}
Cuboid Cuboid::intersection(Cuboid other) const
{
	assert(intersects(other));
	return { m_high.min(other.m_high), m_low.max(other.m_low) };
}
Cuboid Cuboid::intersection(const OffsetCuboid other) const
{
	return Cuboid::create(other.intersection(OffsetCuboid::create(*this)));
}
Cuboid Cuboid::intersection(Point3D point) const
{
	if(contains(point))
		return {point, point};
	else
		return {};
}
CuboidSet Cuboid::intersection(const CuboidSet& cuboids) const { return cuboids.intersection(*this); }
Point3D Cuboid::intersectionPoint(Point3D point) const { return contains(point) ? point : Point3D::null(); }
Point3D Cuboid::intersectionPoint(Cuboid cuboid) const
{
	assert(intersects(cuboid));
	return intersection(cuboid).m_high;
}
Point3D Cuboid::intersectionPoint(const CuboidSet& cuboids) const
{
	assert(cuboids.intersects(*this));
	for(Cuboid other : cuboids)
		if(intersects(other))
			return intersection(other).m_high;
	std::unreachable();
}
std::pair<Point3D, Point3D> Cuboid::intersectionPoints(const ParamaterizedLine& line) const
{
	std::pair<Point3D, Point3D> output;
	for(Facing6 facing = Facing6::Below; facing != Facing6::Null; facing = (Facing6)((int)facing + 1))
	{
		Point3D point = intersectionPointForFace(line, facing);
		if(point.exists())
		{
			if(output.first.exists())
			{
				output.second = point;
				return output;
			}
			else
				output.first = point;
		}
	}
	std::unreachable();
}
Point3D Cuboid::intersectionPointForFace(const ParamaterizedLine& line, Facing6 face) const
{
	switch(face)
	{
		case Facing6::Above:
		{
			Offset plane = Offset::create(m_high.z.get());
			Offset delta = plane - Offset::create(line.begin.z.get());
			auto offsetData = (line.slope * delta.get()).cast<OffsetWidth>();
			Offset3D offset = Offset3D::create(offsetData[0], offsetData[1], offsetData[2]);
			Point3D intersectionWithPlane = Point3D::create(line.begin.applyOffset(offset));
			if(
				intersectionWithPlane.x >= m_low.x && intersectionWithPlane.x <= m_high.x &&
				intersectionWithPlane.y >= m_low.y && intersectionWithPlane.y <= m_high.y
			)
				return intersectionWithPlane;
			else
				return Point3D::null();
		}
		case Facing6::North:
		{
			Offset plane = Offset::create(m_high.y.get());
			Offset delta = plane - Offset::create(line.begin.y.get());
			auto offsetData = (line.slope * delta.get()).cast<OffsetWidth>();
			Offset3D offset = Offset3D::create(offsetData[0], offsetData[1], offsetData[2]);
			Point3D intersectionWithPlane = Point3D::create(line.begin.applyOffset(offset));
			if(
				intersectionWithPlane.x >= m_low.x && intersectionWithPlane.x <= m_high.x &&
				intersectionWithPlane.z >= m_low.z && intersectionWithPlane.z <= m_high.z
			)
				return intersectionWithPlane;
			else
				return Point3D::null();
		}
		case Facing6::East:
		{
			Offset plane = Offset::create(m_high.x.get());
			Offset delta = plane - Offset::create(line.begin.x.get());
			auto offsetData = (line.slope * delta.get()).cast<OffsetWidth>();
			Offset3D offset = Offset3D::create(offsetData[0], offsetData[1], offsetData[2]);
			Point3D intersectionWithPlane = Point3D::create(line.begin.applyOffset(offset));
			if(
				intersectionWithPlane.y >= m_low.y && intersectionWithPlane.y <= m_high.y &&
				intersectionWithPlane.z >= m_low.z && intersectionWithPlane.z <= m_high.z
			)
				return intersectionWithPlane;
			else
				return Point3D::null();
		}
		case Facing6::Below:
		{
			Offset plane = Offset::create(m_low.z.get());
			Offset delta = plane - Offset::create(line.begin.z.get());
			auto offsetData = (line.slope * delta.get()).cast<OffsetWidth>();
			Offset3D offset = Offset3D::create(offsetData[0], offsetData[1], offsetData[2]);
			Point3D intersectionWithPlane = Point3D::create(line.begin.applyOffset(offset));
			if(
				intersectionWithPlane.x >= m_low.x && intersectionWithPlane.x <= m_high.x &&
				intersectionWithPlane.y >= m_low.y && intersectionWithPlane.y <= m_high.y
			)
				return intersectionWithPlane;
			else
				return Point3D::null();
		}
		case Facing6::South:
		{
			Offset plane = Offset::create(m_low.y.get());
			Offset delta = plane - Offset::create(line.begin.y.get());
			auto offsetData = (line.slope * delta.get()).cast<OffsetWidth>();
			Offset3D offset = Offset3D::create(offsetData[0], offsetData[1], offsetData[2]);
			Point3D intersectionWithPlane = Point3D::create(line.begin.applyOffset(offset));
			if(
				intersectionWithPlane.x >= m_low.x && intersectionWithPlane.x <= m_high.x &&
				intersectionWithPlane.z >= m_low.z && intersectionWithPlane.z <= m_high.z
			)
				return intersectionWithPlane;
			else
				return Point3D::null();
		}
		case Facing6::West:
		{
			Offset plane = Offset::create(m_low.x.get());
			Offset delta = plane - Offset::create(line.begin.x.get());
			auto offsetData = (line.slope * delta.get()).cast<OffsetWidth>();
			Offset3D offset = Offset3D::create(offsetData[0], offsetData[1], offsetData[2]);
			Point3D intersectionWithPlane = Point3D::create(line.begin.applyOffset(offset));
			if(
				intersectionWithPlane.y >= m_low.y && intersectionWithPlane.y <= m_high.y &&
				intersectionWithPlane.z >= m_low.z && intersectionWithPlane.z <= m_high.z
			)
				return intersectionWithPlane;
			else
				return Point3D::null();
		}
		default:
			std::unreachable();
	};
}
OffsetCuboid Cuboid::above() const
{
	return {m_high.above().toOffset(), Offset3D::create(m_low.x.get(), m_low.y.get(), m_high.z.get() + 1) };
}
void Cuboid::merge(Cuboid cuboid)
{
	Cuboid sum = cuboid.sum(*this);
	m_high = sum.m_high;
	m_low = sum.m_low;
}
void Cuboid::setFrom(Point3D point)
{
	m_high = m_low = point;
}
void Cuboid::setFrom(Point3D a, Point3D b)
{
	Cuboid result = fromPointPair(a, b);
	m_high = result.m_high;
	m_low = result.m_low;
}
void Cuboid::setFrom(Offset3D high, Offset3D low)
{
	assert((low.toCoordinates() >= 0).all());
	(*this) = fromPointPair(Point3D::create(high), Point3D::create(low));
}
void Cuboid::shift(Facing6 direction, Distance distance)
{
	// TODO: make offsetsListDirectlyAdjacent return an Offset3D.
	Offset3D offset = adjacentOffsets::direct[(int)direction];
	shift(offset, distance);
}
void Cuboid::shift(Offset3D offset, Distance distance)
{
	assert(distance != 0);
	auto offsetModified = offset;
	offsetModified *= distance.get();
	assert(m_low.toOffset() + offsetModified >= 0);
	m_high += offsetModified;
	m_low += offsetModified;
}
void Cuboid::maybeShift(Facing6 direction, Distance distance)
{
	// TODO: make offsetsListDirectlyAdjacent return an Offset3D.
	Offset3D offset = adjacentOffsets::direct[(int)direction];
	maybeShift(offset, distance);
}
void Cuboid::maybeShift(Offset3D offset, Distance distance)
{
	assert(distance != 0);
	auto offsetModified = offset;
	offsetModified *= distance.get();
	if(((m_low.toOffset() + offsetModified).toCoordinates() < 0).any())
		return;
	m_high += offsetModified;
	m_low += offsetModified;
}
void Cuboid::rotateAroundPoint(Point3D point, Facing4 facing)
{
	// Make a copy to normalize z;
	Point3D copyOfPoint = point;
	copyOfPoint.z = Distance::create(m_low.z.get());
	Offset3D lowOffset = copyOfPoint.toOffset() - m_low;
	Offset3D newLow = copyOfPoint.offsetRotated(lowOffset, facing);
	copyOfPoint.z = Distance::create(m_high.z.get());
	Offset3D highOffset = copyOfPoint.toOffset() - m_high;
	Offset3D newHigh = copyOfPoint.offsetRotated(highOffset, facing);
	setFrom(newLow, newHigh);
}
void Cuboid::setMaxZ(Distance distance)
{
	if(m_high.z > distance)
		m_high.z = {distance.get()};
}
void Cuboid::maybeExpand(Cuboid other)
{
	m_high = m_high.max(other.m_high);
	m_low = m_low.min(other.m_low);
}
void Cuboid::maybeExpand(Point3D other)
{
	m_high = m_high.max(other);
	m_low = m_low.min(other);
}
void Cuboid::inflate(Distance distance)
{
	m_high += distance;
	m_low = m_low.subtractWithMinimum(distance);
}
void Cuboid::inflateHorizontal(Distance distance)
{
	Distance highZ = m_high.z;
	Distance lowZ = m_low.z;
	inflate(distance);
	m_high.z = highZ;
	m_low.z = lowZ;
}
void Cuboid::inflateHorizontalAndBelow(Distance distance)
{
	Distance highZ = m_high.z;
	inflate(distance);
	m_high.z = highZ;
}
void Cuboid::inflateVertical(Distance distance)
{
	m_high.z = m_high.z.addWithMaximum(distance);
	m_low.z = m_low.z.subtractWithMinimum(distance);
}
void Cuboid::inflateDirection(Facing6 facing, Distance distance)
{
	switch(facing)
	{
		case Facing6::Above: m_high.z = m_high.z + distance; break;
		case Facing6::Below: m_high.z = m_high.z - distance; break;
		case Facing6::North: m_high.y = m_high.y + distance; break;
		case Facing6::South: m_high.y = m_high.y - distance; break;
		case Facing6::East: m_high.x = m_high.x + distance; break;
		case Facing6::West: m_high.x = m_high.x - distance; break;
		default: std::unreachable();
	}
}
void Cuboid::deflate(Distance distance)
{
	if(sizeX() > distance * 2)
	{
		m_high.x = m_high.x - distance;
		m_low.x = m_low.x + distance;
	}
	if(sizeY() > distance * 2)
	{
		m_high.y = m_high.y - distance;
		m_low.y = m_low.y + distance;
	}
	if(sizeZ() > distance * 2)
	{
		m_high.z = m_high.z - distance;
		m_low.z = m_low.z + distance;
	}
}
void Cuboid::deflateDirection(Facing6 facing, Distance distance)
{
	switch(facing)
	{
		case Facing6::Above: m_high.z = m_high.z - distance; break;
		case Facing6::Below: m_low.z = m_low.z + distance; break;
		case Facing6::North: m_high.y = m_high.y - distance; break;
		case Facing6::South: m_low.y = m_low.y + distance; break;
		case Facing6::East: m_high.x = m_high.x - distance; break;
		case Facing6::West: m_low.x = m_low.x + distance; break;
		default: std::unreachable();
	}
}
void Cuboid::maximizeDirection(Facing6 facing)
{
	switch(facing)
	{
		case Facing6::Above: m_high.z = Distance::max(); break;
		case Facing6::Below: m_high.z = Distance::min(); break;
		case Facing6::North: m_high.y = Distance::max(); break;
		case Facing6::South: m_high.y = Distance::min(); break;
		case Facing6::East: m_high.x = Distance::max(); break;
		case Facing6::West: m_high.x = Distance::min(); break;
		default: std::unreachable();
	}
}
Cuboid Cuboid::maybeExpanded(Point3D point) const
{
	Cuboid output = *this;
	output.maybeExpand(point);
	return output;
}
Cuboid Cuboid::shifted(Facing6 facing, Distance distance) const
{
	Cuboid output = *this;
	output.shift(facing, distance);
	return output;
}
Cuboid Cuboid::maybeShifted(Facing6 facing, Distance distance) const
{
	Cuboid output = *this;
	output.maybeShift(facing, distance);
	return output;
}
Cuboid Cuboid::inflated(Distance distance) const
{
	Cuboid output = *this;
	output.inflate(distance);
	return output;
}
Cuboid Cuboid::inflatedHorizontal(Distance distance) const
{
	Cuboid output = *this;
	output.inflateHorizontal(distance);
	return output;
}
Cuboid Cuboid::inflatedDirection(Facing6 facing, Distance distance) const
{
	Cuboid output = *this;
	output.inflateDirection(facing, distance);
	return output;
}
Cuboid Cuboid::deflated(Distance distance) const
{
	Cuboid output = *this;
	output.deflate(distance);
	return output;
}
void Cuboid::clear() { m_low.clear(); m_high.clear(); }
Cuboid Cuboid::getFace(Facing6 facing) const
{
	switch(facing)
	{
		case(Facing6::East):
			return getFaceEast();
		case(Facing6::West):
			return getFaceWest();
		case(Facing6::South):
			return getFaceSouth();
		case(Facing6::North):
			return getFaceNorth();
		case(Facing6::Above):
			return getFaceAbove();
		case(Facing6::Below):
			return getFaceBelow();
		default:
			assert(false);
			std::unreachable();
	}
}
Cuboid Cuboid::getFace(Facing4 facing) const
{
	switch(facing)
	{
		case(Facing4::East):
			return getFaceEast();
		case(Facing4::West):
			return getFaceWest();
		case(Facing4::South):
			return getFaceSouth();
		case(Facing4::North):
			return getFaceNorth();
		default:
			assert(false);
			std::unreachable();
	}
}
Cuboid Cuboid::getFaceNorth() const { return Cuboid(m_high, {m_low.x, m_high.y, m_low.z}); }
Cuboid Cuboid::getFaceSouth() const { return Cuboid({m_high.x, m_low.y, m_high.z}, m_low); }
Cuboid Cuboid::getFaceEast() const { return Cuboid(m_high, {m_high.x, m_low.y, m_low.z});}
Cuboid Cuboid::getFaceWest() const { return Cuboid({m_low.x, m_high.y, m_high.z}, m_low); }
Cuboid Cuboid::getFaceAbove() const { return Cuboid(m_high, {m_low.x, m_low.y, m_high.z}); }
Cuboid Cuboid::getFaceBelow() const { return Cuboid({m_high.x, m_high.y, m_low.z}, m_low);}
bool Cuboid::intersects(Point3D point) const
{
	return m_low.x <= point.x && m_high.x >= point.x
		&& m_low.y <= point.y && m_high.y >= point.y
		&& m_low.z <= point.z && m_high.z >= point.z;
}
bool Cuboid::intersects(Cuboid other) const
{
	return m_low.x <= other.m_high.x && m_high.x >= other.m_low.x
		&& m_low.y <= other.m_high.y && m_high.y >= other.m_low.y
		&& m_low.z <= other.m_high.z && m_high.z >= other.m_low.z;
}
bool Cuboid::intersects(const CuboidSet& other) const
{
	return other.intersects(*this);
}
bool Cuboid::overlapsWithSphere(const Sphere& sphere) const
{
	return sphere.intersects(*this);
}
bool Cuboid::overlapX(Cuboid other) const
{
	return m_low.x <= other.m_high.x && m_high.x >= other.m_high.x;
}
bool Cuboid::overlapY(Cuboid other) const
{
	return m_low.y <= other.m_high.y && m_high.y >= other.m_high.y;
}
bool Cuboid::overlapZ(Cuboid other) const
{
	return m_low.z <= other.m_high.z && m_high.z >= other.m_high.z;
}
int Cuboid::volume() const
{
	return sizeX().get() * sizeY().get() * sizeZ().get();
}
// static method
Cuboid Cuboid::fromPoint(Point3D point)
{
	return {point, point};
}
Cuboid Cuboid::fromPointPair(Point3D a, Point3D b)
{
	return { {a.max(b)}, {a.min(b)} };
}
Cuboid fromPointSet(const SmallSet<Point3D>& set)
{
	Point3DSet points = Point3DSet::fromPointSet(set);
	return points.boundry();
}
Cuboid Cuboid::createCube(Point3D center, Distance width)
{
	return {{center + width.get()}, {center - width.get()}};
}
Cuboid Cuboid::create(const OffsetCuboid cuboid)
{
	assert((cuboid.m_low >= 0));
	return {Point3D(cuboid.m_high.toCoordinates().cast<DistanceWidth>()), Point3D(cuboid.m_low.toCoordinates().cast<DistanceWidth>())};
}
Cuboid Cuboid::create(Primitive primitive)
{
	return Cuboid::create(Point3D::create(primitive.data[0], primitive.data[1], primitive.data[2]), Point3D::create(primitive.data[3], primitive.data[4], primitive.data[5]));
}
bool Cuboid::operator==(Cuboid cuboid) const
{
	return m_low == cuboid.m_low && m_high == cuboid.m_high;
}
Point3D Cuboid::getCenter() const
{
	return (m_low + m_high) / 2;
}
Distance Cuboid::dimensionForFacing(Facing6 facing) const
{
	switch(facing)
	{
		case Facing6::Below:
		case Facing6::Above:
			return sizeZ();
		case Facing6::North:
		case Facing6::South:
			return sizeY();
		case Facing6::West:
		case Facing6::East:
			return sizeX();
		default:
			std::unreachable();
	}
}
Facing6 Cuboid::getFacing6TwordsOtherCuboid(Cuboid other) const
{
	assert(!intersects(other));
	if(other.m_high.z < m_low.z)
		return Facing6::Below;
	if(other.m_low.z > m_high.z)
		return Facing6::Above;
	if(other.m_high.y < m_low.y)
		return Facing6::North;
	if(other.m_low.y > m_high.y)
		return Facing6::South;
	if(other.m_high.x < m_low.x)
		return Facing6::West;
	assert(other.m_low.x > m_high.x);
	return Facing6::East;
}
Facing4 Cuboid::getFacing4TwordsOtherCuboid(Cuboid other) const
{
	return getCenter().getFacingTwords(other.getCenter());
}
bool Cuboid::isSomeWhatInFrontOf(Point3D point, Facing4 facing) const
{
	return m_high.isInFrontOf(point, facing) || m_low.isInFrontOf(point, facing);
}
bool Cuboid::isTouchingFace(Cuboid cuboid) const
{
	assert(isTouching(cuboid));
	assert(!contains(cuboid));
	// Check for overlap along each axis
	bool overlapX = (cuboid.m_low.x <= m_high.x && cuboid.m_high.x >= m_low.x);
	bool overlapY = (cuboid.m_low.y <= m_high.y && cuboid.m_high.y >= m_low.y);
	bool overlapZ = (cuboid.m_low.z <= m_high.z && cuboid.m_high.z >= m_low.z);
	return (int)overlapX + (int)overlapY + (int)overlapZ > 1;
}
bool Cuboid::isTouchingFaceFromInside(Cuboid cuboid) const
{
	return
		m_high.x == cuboid.m_high.x || m_low.x == cuboid.m_low.x ||
		m_high.y == cuboid.m_high.y || m_low.y == cuboid.m_low.y ||
		m_high.z == cuboid.m_high.z || m_low.z == cuboid.m_low.z;
}
SmallSet<Cuboid> Cuboid::getChildrenWhenSplitByCuboid(Cuboid cuboid) const
{
	assert(intersects(cuboid));
	Point3D splitHighest = cuboid.m_high;
	Point3D splitLowest = cuboid.m_low;
	// Clamp split high and low to this so split highest cannot be higher then m_high and split lowest cannot be lower then m_low.
	splitHighest.clampHigh(m_high);
	splitLowest.clampLow(m_low);
	SmallSet<Cuboid> output(6);
	// Split off group above.
	if(m_high.z > splitHighest.z)
		output.emplace(m_high, Point3D(m_low.x, m_low.y, splitHighest.z + 1));
	// Split off group below.
	if(m_low.z < splitLowest.z)
		output.emplace(Point3D(m_high.x, m_high.y, splitLowest.z - 1), m_low);
	// Split off group with higher y
	if(m_high.y > splitHighest.y)
		output.emplace(Point3D(m_high.x, m_high.y, splitHighest.z), Point3D(m_low.x, splitHighest.y + 1, splitLowest.z));
	// Split off group with lower y
	if(m_low.y < splitLowest.y)
		output.emplace(Point3D(m_high.x, splitLowest.y - 1, splitHighest.z), Point3D(m_low.x, m_low.y, splitLowest.z));
	// Split off group with higher x
	if(m_high.x > splitHighest.x)
		output.emplace(Point3D(m_high.x, splitHighest.y, splitHighest.z), Point3D(splitHighest.x + 1, splitLowest.y, splitLowest.z));
	// Split off group with lower x
	if(m_low.x < splitLowest.x)
		output.emplace(Point3D(splitLowest.x - 1, splitHighest.y, splitHighest.z), Point3D(m_low.x, splitLowest.y, splitLowest.z));
	return output;
}
std::pair<Cuboid, Cuboid> Cuboid::getChildrenWhenSplitBelowCuboid(Cuboid cuboid) const
{
	Point3D splitHighest = cuboid.m_high;
	Point3D splitLowest = cuboid.m_low;
	// Clamp split high and low to this so split highest cannot be higher then m_high and split lowest cannot be lower then m_low.
	splitHighest.clampHigh(m_high);
	splitLowest.clampLow(m_low);
	std::pair<Cuboid, Cuboid> output;
	// Split off group above.
	if(m_high.z >= splitHighest.z)
		output.first = Cuboid(m_high, Point3D(m_low.x, m_low.y, splitHighest.z));
	// Split off group below.
	if (m_low.z < splitLowest.z)
		output.second = Cuboid(Point3D(m_high.x, m_high.y, splitLowest.z - 1), m_low);
	return output;
}
bool Cuboid::isTouching(Cuboid other) const
{
	return inflated().intersects(other);
}
bool Cuboid::isTouching(Point3D point) const
{
	return inflated().contains(point);
}
OffsetCuboid Cuboid::translate(Point3D previousPivot, Point3D nextPivot, Facing4 previousFacing, Facing4 nextFacing) const
{
	return OffsetCuboid::create(m_high.translate(previousPivot, nextPivot, previousFacing, nextFacing), m_low.translate(previousPivot, nextPivot, previousFacing, nextFacing));
}
OffsetCuboid Cuboid::offsetTo(Point3D point) const
{
	Offset3D offsetPoint = point.toOffset();
	return OffsetCuboid::create(m_high.toOffset() - offsetPoint, m_low.toOffset() - offsetPoint);
}
SmallSet<Cuboid> Cuboid::sliceAtEachZ() const
{
	SmallSet<Cuboid> output;
	output.reserve(m_high.z.get() - m_low.z.get() + 1);
	for (Distance z = m_low.z; z <= m_high.z; ++z)
	{
		Point3D lowCopy = m_low;
		Point3D highCopy = m_high;
		lowCopy.z = z;
		highCopy.z = z;
		output.emplace(highCopy, lowCopy);
	}
	return output;
}
Cuboid Cuboid::slicedAtZ(Distance z) const
{
	Point3D high = m_high;
	high.z = z;
	Point3D low = m_low;
	low.z = z;
	return {high, low};
}
Distance Cuboid::sizeX() const { return m_high.x - m_low.x + 1; }
Distance Cuboid::sizeY() const { return m_high.y - m_low.y + 1; }
Distance Cuboid::sizeZ() const { return m_high.z - m_low.z + 1; }
Point3D Cuboid::clamp(Point3D point) const
{
	return {
		std::clamp(point.x, m_low.x, m_high.x),
		std::clamp(point.y, m_low.y, m_high.y),
		std::clamp(point.z, m_low.z, m_high.z)
	};
}
Point3D Cuboid::nearestPointTo(Cuboid other) const
{
	// Any point in other would work, there is no significance to using m_high in particular.
	return clamp(other.m_high);
}
Point3D Cuboid::furthestPointFrom(Point3D point) const
{
	int pointx = point.x.get();
	int pointy = point.y.get();
	int pointz = point.z.get();
	int highx = m_high.x.get();
	int highy = m_high.y.get();
	int highz = m_high.z.get();
	int lowx = m_low.x.get();
	int lowy = m_low.y.get();
	int lowz = m_low.z.get();
	return Point3D::create(
		std::abs(pointx - lowx) > std::abs(pointx - highx) ? lowx : highx,
		std::abs(pointy - lowy) > std::abs(pointy - highy) ? lowy : highy,
		std::abs(pointz - lowz) > std::abs(pointz - highz) ? lowz : highz
	);
}
Point3D Cuboid::furthestPointFrom(Cuboid other) const
{

	return {
		(
			std::max(std::abs(other.m_low.x.get() - m_low.x.get()), std::abs(other.m_high.x.get() - m_low.x.get())) >
		 	std::max(std::abs(other.m_low.x.get() - m_high.x.get()), std::abs(other.m_high.x.get() - m_high.x.get()))
		)
			? m_low.x : m_high.x,
		(
			std::max(std::abs(other.m_low.y.get() - m_low.y.get()), std::abs(other.m_high.y.get() - m_low.y.get())) >
		 	std::max(std::abs(other.m_low.y.get() - m_high.y.get()), std::abs(other.m_high.y.get() - m_high.y.get()))
		)
			? m_low.y : m_high.y,
		(
			std::max(std::abs(other.m_low.z.get() - m_low.z.get()), std::abs(other.m_high.z.get() - m_low.z.get())) >
		 	std::max(std::abs(other.m_low.z.get() - m_high.z.get()), std::abs(other.m_high.z.get() - m_high.z.get()))
		)
			? m_low.z : m_high.z
	};
}
Distance Cuboid::distanceTo(Cuboid other) const
{
	return nearestPointTo(other).distanceTo(*this);
}
Distance Cuboid::distanceTo(Point3D point) const
{
	return point.distanceTo(*this);
}
std::pair<Cuboid, Cuboid> Cuboid::splitByLongestDimension() const
{
	Dimensions dimension = Dimensions::X;
	Distance longest{sizeX()};
	if(sizeY() > longest)
	{
		dimension = Dimensions::Y;
		longest = sizeY();
	}
	if(sizeZ() > longest)
		dimension = Dimensions::Z;
	switch(dimension)
	{
		case Dimensions::X:
		{
			Cuboid highHalf = getFaceEast();
			highHalf.inflateDirection(Facing6::West, longest / 2);
			Cuboid lowHalf = getFaceWest();
			highHalf.inflateDirection(Facing6::East, sizeX() - longest / 2);
			return { highHalf, lowHalf };
		}
		case Dimensions::Y:
		{
			Cuboid highHalf = getFaceNorth();
			highHalf.inflateDirection(Facing6::South, longest / 2);
			Cuboid lowHalf = getFaceSouth();
			highHalf.inflateDirection(Facing6::North, sizeX() - longest / 2);
			return { highHalf, lowHalf };
		}
		case Dimensions::Z:
		{
			Cuboid highHalf = getFaceAbove();
			highHalf.inflateDirection(Facing6::Below, longest / 2);
			Cuboid lowHalf = getFaceBelow();
			highHalf.inflateDirection(Facing6::Above, sizeX() - longest / 2);
			return { highHalf, lowHalf };
		}
		default:
			std::unreachable();
	}
}
Cuboid::ConstIterator::ConstIterator(Point3D lowest, Point3D highest)
{
	if (!lowest.exists())
	{
		assert(!highest.exists());
		setToEnd();
	}
	else
	{
		m_current = m_start = lowest;
		m_end = highest;
	}
}
void Cuboid::ConstIterator::setToEnd()
{
	m_start.clear();
	// TODO: This line isn't needed.
	m_end = m_current = m_start;
}
Cuboid::ConstIterator& Cuboid::ConstIterator::operator=(const ConstIterator& other)
{
	m_start = other.m_start;
	m_end = other.m_end;
	m_current = other.m_current;
	return *this;
}
Cuboid::ConstIterator& Cuboid::ConstIterator::ConstIterator::operator++()
{
	if (m_current.x < m_end.x) {
		++m_current.x;
	} else if (m_current.y < m_end.y) {
		m_current.x = m_start.x;
		++m_current.y;
	} else if (m_current.z < m_end.z) {
		m_current.y = m_start.y;
		m_current.z = m_start.z;
		++m_current.z;
	}
	else
		// End iterator.
		setToEnd();
	return *this;
}
Cuboid::ConstIterator Cuboid::ConstIterator::operator++(int)
{
	Cuboid::ConstIterator tmp = *this;
	++(*this);
	return tmp;
}
Point3D Cuboid::ConstIterator::operator*() const { return m_current; }
CuboidSurfaceView Cuboid::getSurfaceView() const { return CuboidSurfaceView(*this); }
std::string Cuboid::toS() const { return m_high.toS() + ", " + m_low.toS(); }
CuboidSurfaceView::Iterator::Iterator(const CuboidSurfaceView& v) :
	view(v)
{
	setFace();
}
Cuboid Cuboid::create(Point3D high, Point3D low)
{
	return {high.max(low), high.min(low)};
}
std::strong_ordering Cuboid::operator<=>(Cuboid other) const
{
	if(m_high.x != other.m_high.x)
		return m_high.x <=> other.m_high.x;
	if(m_high.y != other.m_high.y)
		return m_high.y <=> other.m_high.y;
	return m_high.z <=> other.m_high.z;
}
void CuboidSurfaceView::Iterator::setFace()
{
	while(true)
	{
		face = view.cuboid.getFace(facing);
		Offset3D faceLow = face.m_low.toOffset();
		faceLow = faceLow.shift(facing, Distance::create(1));
		// Skip any face with a low dimension less then zero.
		// Since we don't have Area here we can't skip faces where a high dimension is too high.
		if(faceLow >= 0)
			break;
		facing = Facing6((int)facing + 1);
		if(facing == Facing6::Null)
			return;
	}
	current = face.m_low;
}
CuboidSurfaceView::Iterator& CuboidSurfaceView::Iterator::operator++()
{
	if(current.x < face.m_high.x)
	{
		++current.x;
	}
	else if(current.y < face.m_high.y)
	{
		current.x = face.m_low.x;
		++current.y;
	}
	else if(current.z < face.m_high.z)
	{
		current.x = face.m_low.x;
		current.y = face.m_low.y;
		++current.z;
	}
	else if(facing != Facing6::Above)
	{
		facing = (Facing6)((int)facing + 1);
		setFace();
	}
	else
		// End iterator.
		setToEnd();
	return *this;
}
void CuboidSurfaceView::Iterator::setToEnd() { facing = Facing6::Null; }
CuboidSurfaceView::Iterator CuboidSurfaceView::Iterator::operator++(int)
{
	auto copy = *this;
	++(*this);
	return copy;
}
bool CuboidSurfaceView::Iterator::operator==(const Iterator& other) const
{
	if(facing != other.facing)
		return false;
	if(facing == Facing6::Null)
		return true;
	return current == other.current;
}
std::pair<Point3D, Facing6> CuboidSurfaceView::Iterator::operator*() { return { current, facing }; }