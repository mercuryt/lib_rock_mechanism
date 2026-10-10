#include "point3D.hpp"

template class Point3DBase<Distance>;
template class Point3DBase<Offset>;
template Cuboid Point3DBase<Distance>::inflatedHorizontalAndBelow<Point3D>(this Point3D, Distance);
template Offset3D Point3DBase<Distance>::translate<Point3D, Point3D>(this Point3D const&, Point3D, Point3D, Facing4, Facing4);
template Cuboid Point3DBase<Distance>::getAllAdjacentIncludingOutOfBounds<Point3D>(this Point3D);
template Offset3D Point3DBase<Distance>::offsetTo<Point3D, Point3D>(this Point3D, Point3D);
template Facing4 Point3DBase<Distance>::getFacingTwords<Point3D>(this Point3D, Point3D);
template Cuboid Point3DBase<Distance>::inflatedDirection<Point3D>(this Point3D, Facing6, Distance);
template bool Point3DBase<Distance>::contains<Point3D>(this Point3D, Cuboid);
template Offset3D Point3DBase<Distance>::applyOffset<Point3D, Offset3D>(this Point3D, Offset3D);
template Offset3D Point3DBase<Offset>::translate<Offset3D, Point3D>(this Offset3D const&, Point3D, Point3D, Facing4, Facing4);
template bool Point3DBase<Distance>::isTouchingFaceFromInside<Point3D>(this Point3D, Cuboid);
template Cuboid Point3DBase<Distance>::inflatedHorizontal<Point3D>(this Point3D, Distance);
template bool Point3DBase<Distance>::isInFrontOf<Point3D, Point3D>(this Point3D, Point3D, Facing4);
template Facing6 Point3DBase<Distance>::getFacing6Twords<Point3D>(this Point3D, Point3D);
template CuboidSet Point3DBase<Distance>::toSet<Point3D>(this Point3D);