#include "paramaterizedLine.h"
#include "../geometry/cuboidSet.h"

ParamaterizedLine::ParamaterizedLine(const Point3D b, const Point3D e) :
	begin(b),
	end(e)
{
	assert(begin.exists());
	assert(end.exists());
	assert(begin != end);
	slope = (end.toOffset().toCoordinates() - begin.toOffset().toCoordinates()).cast<float>();
	slope /= slope.abs().maxCoeff();
	boundry = {begin.max(end), begin.min(end)};
}
ParamaterizedLine::ParamaterizedLine(const std::pair<Point3D, Point3D>& pair) : ParamaterizedLine(pair.first, pair.second) { }
CuboidSet ParamaterizedLine::toSet() const
{
	CuboidSet output;
	Eigen::Array3f endF = {(float)end.x.get(), (float)end.y.get(), (float)end.z.get()};
	Eigen::Array3f beginF = {(float)begin.x.get(), (float)begin.y.get(), (float)begin.z.get()};
	int points = (endF - beginF).abs().maxCoeff();
	for(int i{0}; i < points; ++i)
	{
		auto point = beginF + (i * slope);
		output.add(Point3D::create((DistanceWidth)std::round(point[0]), (DistanceWidth)std::round(point[1]), (DistanceWidth)std::round(point[2])));
	}
	return output;
}