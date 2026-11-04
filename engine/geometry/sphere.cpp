#include "sphere.h"
#include "cuboid.h"
#include "../space/space.h"
#include "../numericTypes/index.h"
#include <cmath>
bool Sphere::contains(const Point3D point) const
{
	return point.distanceToSquared(center).toFloat() < (radius * radius);
}
bool Sphere::contains(const Cuboid cuboid) const
{
	return cuboid.furthestPointFrom(center).distanceToFractional(center) <= radius;
}
bool Sphere::intersects(const Cuboid cuboid) const
{
	return center.distanceToFractional(cuboid) <= radius;
}