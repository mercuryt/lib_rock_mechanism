#include "cuboidSet.hpp"
#include "cuboid.h"
#include "offsetCuboid.h"

template struct CuboidSetBase<Cuboid, Point3D, CuboidSet>;
template struct CuboidSetBase<OffsetCuboid, Offset3D, OffsetCuboidSet>;

template struct CuboidSetConstIteratorBase<Cuboid, Point3D, CuboidSet>;
template struct CuboidSetConstIteratorBase<OffsetCuboid, Offset3D, OffsetCuboidSet>;

CuboidSet CuboidSet::create(Cuboid cuboid)
{
	CuboidSet output;
	output.maybeAdd(cuboid);
	return output;
}
CuboidSet CuboidSet::create(Point3D point)
{
	CuboidSet output;
	output.maybeAdd(point);
	return output;
}
CuboidSet CuboidSet::create([[maybe_unused]]OffsetCuboid spaceBoundry, Point3D pivot, Facing4 newFacing, const OffsetCuboidSet& cuboids)
{
	CuboidSet output;
	for(OffsetCuboid offset : cuboids)
	{

		offset.rotate2D(newFacing);
		offset = offset.relativeToPoint(pivot);
		assert(spaceBoundry.contains(offset));
		output.maybeAdd(Cuboid::create(offset));
	}
	return output;
}
CuboidSet CuboidSet::create(const SmallSet<Point3D>& points)
{
	CuboidSet output;
	for(const Point3D point : points)
		output.add(point);
	return output;
}
CuboidSet CuboidSet::create(const std::vector<Point3D>& points)
{
	CuboidSet output;
	for(const Point3D point : points)
		output.maybeAdd(point);
	return output;
}
CuboidSet CuboidSet::create(const SmallSet<Cuboid>& cuboids)
{
	CuboidSet output;
	output.m_cuboids = cuboids;
	return output;
}
OffsetCuboidSet OffsetCuboidSet::create(OffsetCuboid cuboid)
{
	OffsetCuboidSet output;
	output.maybeAdd(cuboid);
	return output;
}
OffsetCuboidSet OffsetCuboidSet::create(Offset3D point)
{
	OffsetCuboidSet output;
	output.maybeAdd(point);
	return output;
}
void to_json(Json& data, const CuboidSet& cuboidSet)
{
	data = Json::array();
	for(const Cuboid cuboid : cuboidSet.getCuboids())
		data.push_back({cuboid.m_high, cuboid.m_low});
}
void from_json(const Json& data, CuboidSet& cuboidSet)
{
	cuboidSet.clear();
	for(const Json& pair : data)
	{
		Cuboid cuboid(pair[0].get<Point3D>(), pair[1].get<Point3D>());
		cuboidSet.add(cuboid);
	}
}
void to_json(Json& data, const OffsetCuboidSet& cuboidSet)
{
	for(const OffsetCuboid& cuboid : cuboidSet.getCuboids())
		data.push_back(std::pair{cuboid.m_high, cuboid.m_low});
}
void from_json(const Json& data, OffsetCuboidSet& cuboidSet)
{
	for(const Json& pair : data)
	{
		OffsetCuboid cuboid(pair[0].get<Offset3D>(), pair[1].get<Offset3D>());
		cuboidSet.maybeAdd(cuboid);
	}
}