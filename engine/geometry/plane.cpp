#include "plane.h"
#include "paramaterizedLine.h"
#include "../numericTypes/types.h"

Point3D Plane::intersection(const ParamaterizedLine& line)
{
	int delta = (m_location - line.begin.getDimension(m_dimension)).get();
	int steps = delta / line.slope[(int)m_dimension];
	// If delta is negitive then slope should be as well.
	assert(steps >= 0);
	Point3D output = line.begin;
	output += (line.slope * steps).cast<DistanceWidth>();
	return output;
}