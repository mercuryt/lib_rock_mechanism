#include "plane.h"
#include "paramaterizedLine.h"
#include "../numericTypes/types.h"

Point3D Plane::intersection(const ParamaterizedLine& line) const
{
	assert(line.slope[(int)m_dimension] != 0);
	int delta = m_location.get() - line.begin.getDimension(m_dimension).get();
	float steps = delta / line.slope[(int)m_dimension];
	// If delta is negitive then slope should be as well.
	assert(steps >= 0);
	Point3D output = line.begin;
	output += (line.slope * steps).cast<DistanceWidth>();
	return output;
}