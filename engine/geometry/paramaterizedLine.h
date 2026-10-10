#pragma once

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wduplicated-branches"
#include "../../lib/Eigen/Dense"
#pragma GCC diagnostic pop

#include "../numericTypes/types.h"
#include "point3D.h"
#include "cuboid.h"

struct CuboidSet;

struct ParamaterizedLine
{
	Eigen::Array<float, 3, 1> slope;
	Cuboid boundry;
	Point3D begin;
	Point3D end;

	ParamaterizedLine(const Point3D b, const Point3D e);
	ParamaterizedLine(const std::pair<Point3D, Point3D>& pair);
	[[nodiscard]] CuboidSet toSet() const;
};