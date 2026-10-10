#include "paramaterizedLine.h"
#include "../geometry/cuboidSet.h"

ParamaterizedLine::ParamaterizedLine(const Point3D b, const Point3D e) :
	begin(b),
	end(e)
{
	assert(begin.exists());
	assert(end.exists());
	slope = (end.toOffset().toCoordinates() - begin.toOffset().toCoordinates()).cast<float>();
	slope /= slope.maxCoeff();
	boundry = {begin.max(end), begin.min(end)};
}
ParamaterizedLine::ParamaterizedLine(const std::pair<Point3D, Point3D>& pair) : ParamaterizedLine(pair.first, pair.second) { }
CuboidSet ParamaterizedLine::toSet() const
{
	CuboidSet output;
	Eigen::Array3f endF = {(float)end.x.get(), (float)end.y.get(), (float)end.z.get()};
	Eigen::Array3f point = {(float)begin.x.get(), (float)begin.y.get(), (float)begin.z.get()};
	for(; (point < endF).any(); point += slope)
		output.add(Point3D::create(std::round(point[0]),std::round(point[1]), std::round(point[2])));
	return output;
}