#pragma once
#include "point3D.h"
#include "offsetCuboid.h"
#include "cuboidSet.h"
template<typename DistanceType>
DistanceType Point3DBase<DistanceType>::getDimension(Dimensions dimension) const
{
	switch(dimension)
	{
		case(Dimensions::X) : return x;
		case(Dimensions::Y) : return y;
		case(Dimensions::Z) : return z;
		default: std::unreachable();
	}
}
template<typename DistanceType>
int Point3DBase<DistanceType>::hilbertNumber() const
{
	int n = hilbertOrder;
	int _x = x.get();
	int _y = y.get();
	int _z = z.get();
	int index = 0;
	int rx, ry, rz;

	for (int i = n - 1; i >= 0; --i)
	{
		int mask = 1 << i;
		rx = (_x & mask) > 0;
		ry = (_y & mask) > 0;
		rz = (_z & mask) > 0;

		index <<= 3;

		if (ry == 0)
		{
			if (rx == 1)
			{
				std::swap(_y, _z);
				std::swap(ry, rz);
			}
			if (rz == 1)
			{
				index |= 1;
				_x ^= mask;
				_z ^= mask;
			}
			if (rx == 1)
			{
				index |= 2;
				_y ^= mask;
				_x ^= mask;
			}
		}
		else
		{
			if (rz == 1)
			{
				index |= 4;
				_x ^= mask;
				_z ^= mask;
			}
			if (rx == 1)
			{
				index |= 5;
				_y ^= mask;
				_x ^= mask;
			}
			if (rz == 0)
			{
				index |= 6;
				std::swap(_y, _z);
				std::swap(ry, rz);
			}
		}
	}
	return index;
}
template<typename DistanceType>
template<typename Self, PointOrOffset Other>
bool Point3DBase<DistanceType>::isInFrontOf(this const Self self, Other other, Facing4 otherFacing)
{
	switch(otherFacing)
	{
		case Facing4::North:
			return other.y <= self.y;
			break;
		case Facing4::East:
			return other.x <= self.x;
			break;
		case Facing4::South:
			return other.y >= self.y;
			break;
		case Facing4::West:
			return other.x >= self.x;
			break;
		default:
			std::unreachable();
	}
}
template<typename DistanceType>
template<typename Self>
Facing6 Point3DBase<DistanceType>::getFacing6Twords(this const Self self, Self other)
{
	if(other.z > self.z)
		return Facing6::Above;
	else if(other.z < self.z)
		return Facing6::Below;
	return facing4ToFacing6(self.getFacingTwords(other));
}
template<typename DistanceType>
template<typename Self>
Facing4 Point3DBase<DistanceType>::getFacingTwords(this const Self self, Self other)
{
	double degrees = self.degreesFacingTwords(other);
	// To handle values >= 315 returning 0, meaning north.
	degrees += 45.0;
	degrees = fmod(degrees, 360.0);
	assert(degrees <= 360.0);
	return (Facing4)(degrees / 90.0);
}
template<typename DistanceType>
template<typename Self>
Facing8 Point3DBase<DistanceType>::getFacingTwordsIncludingDiagonal(this const Self self, Self other)
{
	double degrees = self.degreesFacingTwords(other);
	// To handle values >= 338.5 returning 0, meaning north.
	degrees += 22.5;
	degrees = fmod(degrees, 360.0);
	assert(degrees <= 360.0);
	return (Facing8)(degrees / 45.0);
}
template<typename DistanceType>
template<typename Self>
double Point3DBase<DistanceType>::degreesFacingTwords(this const Self self, Self other)
{
	double x1 = self.x.get(), y1 = self.y.get(), x2 = other.x.get(), y2 = other.y.get();
	// Calculate the angle using atan2
	double angleRadians = atan2(x2 - x1, y2 - y1);
	// make negative angles positive by adding 6 radians.
	if (angleRadians < 0 )
		angleRadians += M_PI * 2;
	// Convert to degrees
	double degrees = angleRadians * 180.0 / M_PI;
	// TODO: Is there a better way to do this?
	// Rotate so that 0 is North.
	if (degrees == 360.0)
		degrees = 0.0;
	return degrees;
}
template<typename DistanceType>
template<typename Self, PointOrOffset Other >
Offset3D Point3DBase<DistanceType>::offsetTo(this const Self self, Other other) { return other.toOffset() - self; }
template<typename DistanceType>
Distance Point3DBase<DistanceType>::distanceTo(CuboidType cuboid) const
{
	int32_t dx = std::max(0, std::max(cuboid.m_low.x.get() - x.get(), x.get() - cuboid.m_high.x.get()));
	int32_t dy = std::max(0, std::max(cuboid.m_low.y.get() - y.get(), y.get() - cuboid.m_high.y.get()));
	int32_t dz = std::max(0, std::max(cuboid.m_low.z.get() - z.get(), z.get() - cuboid.m_high.z.get()));
	return Distance::create(std::sqrt(dx*dx + dy*dy + dz*dz));
}
template<typename DistanceType>
template<typename Self, PointOrOffset Other>
Offset3D Point3DBase<DistanceType>::applyOffset(this const Self self, Other other) { Offset3D copy = self.toOffset(); copy += other; return copy; }
template<typename DistanceType>
DistanceFractional Point3DBase<DistanceType>::distanceToFractional(CuboidType cuboid) const
{
	float dx = std::max(0, std::max(cuboid.m_low.x.get() - x.get(), x.get() - cuboid.m_high.x.get()));
	float dy = std::max(0, std::max(cuboid.m_low.y.get() - y.get(), y.get() - cuboid.m_high.y.get()));
	float dz = std::max(0, std::max(cuboid.m_low.z.get() - z.get(), z.get() - cuboid.m_high.z.get()));
	return DistanceFractional::create(std::sqrt(dx*dx + dy*dy + dz*dz));
}
template<typename DistanceType>
template<typename Self>
bool Point3DBase<DistanceType>::contains(this const Self self, CuboidType cuboid) { return self == cuboid.m_high && self == cuboid.m_low; }
template<typename DistanceType>
template<typename Self>
bool Point3DBase<DistanceType>::isTouchingFaceFromInside(this const Self self, CuboidType cuboid)
{
	assert(cuboid.contains(self));
	return
		self.x == cuboid.m_high.x || self.x == cuboid.m_low.x ||
		self.y == cuboid.m_high.y || self.y == cuboid.m_low.y ||
		self.z == cuboid.m_high.z || self.z == cuboid.m_low.z;
}
template<typename DistanceType>
OffsetCuboid Point3DBase<DistanceType>::offsetCuboidRotated(const OffsetCuboid& cuboid, Facing4 previousFacing, Facing4 newFacing) const
{
	int rotation = (int)newFacing - (int)previousFacing;
	if(rotation < 0)
		rotation += 4;
	return OffsetCuboid::create(offsetRotated(cuboid.m_high, (Facing4)rotation), offsetRotated(cuboid.m_low, (Facing4)rotation));
}
template<typename DistanceType>
template<typename Self>
Offset3D Point3DBase<DistanceType>::shift(this const Self self, Facing4 facing, Distance distance)
{
	Offset3D output = self.toOffset();
	switch(facing)
	{
		case Facing4::East:
			output.x += distance.get();
			break;
		case Facing4::West:
			output.x -= distance.get();
			break;
		case Facing4::South:
			output.y -= distance.get();
			break;
		case Facing4::North:
			output.y += distance.get();
			break;
		case Facing4::Null:
			assert(false);
			std::unreachable();

	}
	return output;
}
template<typename DistanceType>
template<typename Self>
Offset3D Point3DBase<DistanceType>::shift(this const Self self, Facing6 facing, Distance distance)
{
	Offset3D output = self.toOffset();
	switch(facing)
	{
		case Facing6::East:
			output.x += distance.get();
			break;
		case Facing6::West:
			output.x -= distance.get();
			break;
		case Facing6::South:
			output.y -= distance.get();
			break;
		case Facing6::North:
			output.y += distance.get();
			break;
		case Facing6::Above:
			output.z += distance.get();
			break;
		case Facing6::Below:
			output.z -= distance.get();
			break;
		case Facing6::Null:
			assert(false);
			std::unreachable();

	}
	return output;
}
template<typename DistanceType>
Offset3D Point3DBase<DistanceType>::offsetRotated(Offset3D initialOffset, Facing4 previousFacing, Facing4 newFacing) const
{
	int rotation = (int)newFacing - (int)previousFacing;
	if(rotation < 0)
		rotation += 4;
	return offsetRotated(initialOffset, (Facing4)rotation);
}
template<typename DistanceType>
Offset3D Point3DBase<DistanceType>::offsetRotated(Offset3D initialOffset, Facing4 facing) const
{
	Offset3D rotatedOffset = initialOffset;
	rotatedOffset.rotate2D(facing);
	return applyOffset(rotatedOffset);
}
template<typename DistanceType>
template<typename Self, PointOrOffset Other>
[[nodiscard]] Offset3D Point3DBase<DistanceType>::translate(this const Self& self, Other previousPivot, Other nextPivot, Facing4 previousFacing, Facing4 nextFacing)
{
	Offset3D destinationOffset = previousPivot.offsetTo(self);
	return nextPivot.offsetRotated(destinationOffset, previousFacing, nextFacing);
}
template<typename DistanceType>
template<typename Self>
Point3DBase<DistanceType>::CuboidType Point3DBase<DistanceType>::getAllAdjacentIncludingOutOfBounds(this const Self self) { return self.inflated({1}); }
template<typename DistanceType>
template<typename Self>
Point3DBase<DistanceType>::CuboidType Point3DBase<DistanceType>::inflated(this const Self self, Distance distance)
{
	CuboidType output{self, self};
	output.inflate(distance);
	return output;
}
template<typename DistanceType>
template<typename Self>
Point3DBase<DistanceType>::CuboidType Point3DBase<DistanceType>::inflatedHorizontal(this const Self self, Distance distance)
{
	CuboidType output{self, self};
	output.inflateHorizontal(distance);
	return output;
}
template<typename DistanceType>
template<typename Self>
Point3DBase<DistanceType>::CuboidType Point3DBase<DistanceType>::inflatedHorizontalAndBelow(this const Self self, Distance distance)
{
	CuboidType output{self, self};
	output.inflateHorizontalAndBelow(distance);
	return output;
}
template<typename DistanceType>
template<typename Self>
Point3DBase<DistanceType>::CuboidType Point3DBase<DistanceType>::inflatedDirection(this const Self self, Facing6 facing, Distance distance)
{
	CuboidType output{self, self};
	output.inflateDirection(facing, distance);
	return output;
}
template<typename DistanceType>
template<typename Self>
CuboidSet Point3DBase<DistanceType>::toSet(this const Self self) { return CuboidSet::create(self); }

Point3D Point3D::create(DistanceWidth x, DistanceWidth y, DistanceWidth z)
{
	return Point3D(Distance::create(x), Distance::create(y), Distance::create(z));
}
Point3D Point3D::create(Offset x, Offset y, Offset z)
{
	return create(Offset3D{x, y, z});
}
Point3D Point3D::create(Offset3D offset)
{
	assert(offset.x >= 0);
	assert(offset.y >= 0);
	assert(offset.z >= 0);
	return {Distance::create(offset.x.get()), Distance::create(offset.y.get()), Distance::create(offset.z.get())};
}
Point3D Point3D::max() { return { Distance::max(), Distance::max(), Distance::max()}; }
Point3D Point3D::min() { return { Distance::min(), Distance::min(), Distance::min()}; }

void Offset3D::rotate2DInvert(Facing4 facing)
{
	switch(facing)
	{
		case Facing4::North:
			break;
		case Facing4::East:
			rotate2D(Facing4::West);
			break;
		case Facing4::South:
			rotate2D(Facing4::South);
			break;
		case Facing4::West:
			rotate2D(Facing4::East);
			break;
		default:
			std::unreachable();
	}
}
void Offset3D::rotate2D(Facing4 facing)
{
	switch(facing)
	{
		case Facing4::North:
			break;
		case Facing4::East:
			x *= -1;
			std::swap(x, y);
			break;
		case Facing4::South:
			x *= -1;
			y *= -1;
			break;
		case Facing4::West:
			y *= -1;
			std::swap(x, y);
			break;
		default:
			std::unreachable();
	}
}
void Offset3D::rotate2D(Facing4 oldFacing, Facing4 newFacing)
{
	int rotation = (int)newFacing - (int)oldFacing;
	if(rotation < 0)
		rotation += 4;
	rotate2D((Facing4)rotation);
}
Offset3D Point3D::toOffset() const { return Offset3D(x.get(), y.get(), z.get()); }
Offset3D Offset3D::create(Distance x, Distance y, Distance z) { return {x.get(), y.get(), z.get()}; }
Offset3D Offset3D::create(int x, int y, int z) { return {x, y, z}; }
Offset3D Offset3D::create(Point3D point)
{
	return {Offset::create(point.x.get()), Offset::create(point.y.get()), Offset::create(point.z.get())};
}
Offset3D Offset3D::max() { return { Offset::max(), Offset::max(), Offset::max()}; }
Offset3D Offset3D::min() { return { Offset::min(), Offset::min(), Offset::min()}; }