/*
 * A non virtual base class for shareing code between Plant and CanMove.
 * CanMove is a nonvirtual base class for Actor and Item.
 */
#pragma once

#include "config/config.h"
#include "dataStructures/strongVector.h"
#include "definitions/shape.h"
#include "numericTypes/types.h"
#include "geometry/cuboidSet.h"

struct Shape;
class Area;
struct DeserializationMemo;
class CanReserve;
struct Faction;

template<class Derived, class Index>
class HasShapes
{
protected:
	StrongVector<ShapeId, Index> m_shape;
	// To be used for pathing shapes with other shapes onDeck / mounted.
	StrongVector<ShapeId, Index> m_compoundShape;
	StrongVector<Point3D, Index> m_location;
	StrongVector<Facing4, Index> m_facing;
	StrongVector<FactionId, Index> m_faction;
	StrongVector<CuboidSet, Index> m_occupied;
	StrongVector<MapWithCuboidKeys<CollisionVolume>, Index> m_occupiedWithVolume;
	StrongBitSet<Index> m_static;
	StrongBitSet<Index> m_onSurface;
	//TODO: Do we need m_underground?
	StrongBitSet<Index> m_underground;
	Area& m_area;
	HasShapes(Area& area);
	void create(Index index, ShapeId shape, FactionId faction, bool isStatic);
	std::vector<std::pair<int, Index>> getSortOrder(Index begin, Index end);
	void resize(Index newSize);
public:
	template<typename Action>
	void forEachDataHasShapes(Action&& action)
	{
		action(m_shape);
		action(m_compoundShape);
		action(m_location);
		action(m_facing);
		action(m_faction);
		action(m_occupied);
		action(m_occupiedWithVolume);
		action(m_static);
		action(m_underground);
		action(m_onSurface);
	}
	void setStatic(Index index);
	void maybeSetStatic(Index index);
	void unsetStatic(Index index);
	void maybeUnsetStatic(Index index);
	void setShape(Index index, ShapeId shape);
	void setCompoundShape(Index index, ShapeId shape) { m_compoundShape[index] = shape; }
	void addShapeToCompoundShape(Index index, ShapeId id, Point3D location, Facing4 facing);
	void removeShapeFromCompoundShape(Index index, ShapeId id, Point3D location, Facing4 facing);
	void log(Index index) const;
	void setOnSurface(Index index, const bool value);
	Index moveTo(HasShapes& other, Index index);
	[[nodiscard]] size_t size() const { return m_shape.size(); }
	[[nodiscard]] bool empty() const { return m_shape.size() == 0; }
	[[nodiscard]] ShapeId getShape(Index index) const { return m_shape[index]; }
	[[nodiscard]] ShapeId getCompoundShape(Index index) const { return m_compoundShape[index]; }
	[[nodiscard]] Point3D getLocation(Index index) const { return m_location[index]; }
	[[nodiscard]] bool hasLocation(Index index) const { return getLocation(index).exists(); }
	[[nodiscard]] Facing4 getFacing(Index index) const { return m_facing[index]; }
	[[nodiscard]] const auto& getOccupied(Index index) const { return m_occupied[index]; }
	[[nodiscard]] const auto& getOccupiedWithVolume(Index index) const { return m_occupiedWithVolume[index]; }
	[[nodiscard]] CuboidSet getCuboidsAbove(Index index) const;
	[[nodiscard]] FactionId getFaction(Index index) const { return m_faction[index]; }
	[[nodiscard]] bool hasFaction(Index index) const { return m_faction[index].exists(); }
	[[nodiscard]] bool isStatic(Index index) const { return m_static[index]; }
	[[nodiscard]] bool isAdjacentToLocation(Index index, Point3D point) const;
	[[nodiscard]] bool isAdjacentToOrOccupies(Index index, Point3D point) const;
	[[nodiscard]] bool predicateForAnyOccupiedCuboid(Index index, std::function<bool(Cuboid)> predicate) const;
	[[nodiscard]] bool predicateForAnyAdjacentCuboid(Index index, std::function<bool(Cuboid)> predicate) const;
	[[nodiscard]] bool predicateForAnyOccupiedCuboidAtLocationAndFacing(Index index, std::function<bool(Cuboid)> predicate, Point3D location, Facing4 facing) const;
	[[nodiscard]] CuboidSet getAdjacentCuboids(Index index) const;
	[[nodiscard]] CuboidSet getOccupiedAndAdjacentCuboids(Index index) const;
	[[nodiscard]] SmallSet<ItemIndex> getAdjacentItems(Index index) const;
	[[nodiscard]] SmallSet<ActorIndex> getAdjacentActors(Index index) const;
	[[nodiscard]] CuboidSet getAdjacentCuboidsAtLocationWithFacing(Index index, Point3D point, Facing4 facing) const;
	[[nodiscard]] CuboidSet getCuboidsWhichWouldBeOccupiedAtLocationAndFacing(Index index, Point3D location, Facing4 facing) const;
	[[nodiscard]] bool allPointsAtLocationAndFacingAreReservable(Index index, Point3D location, Facing4 facing, FactionId faction) const;
	[[nodiscard]] bool allOccupiedPointsAreReservable(Index index, FactionId faction) const;
	[[nodiscard]] bool isAdjacentToActor(Index index, ActorIndex actor) const;
	[[nodiscard]] bool isAdjacentToItem(Index index, ItemIndex actor) const;
	[[nodiscard]] bool isAdjacentToPlant(Index index, PlantIndex plant) const;
	[[nodiscard]] bool isAdjacentToActorAt(Index index, Point3D location, Facing4 facing, ActorIndex actor) const;
	[[nodiscard]] bool isAdjacentToItemAt(Index index, Point3D location, Facing4 facing, ItemIndex item) const;
	[[nodiscard]] bool isAdjacentToPlantAt(Index index, Point3D location, Facing4 facing, PlantIndex plant) const;
	[[nodiscard]] bool isOnEdgeAt(Index index, Point3D location, Facing4 facing) const;
	[[nodiscard]] bool isOnEdge(Index index) const;
	[[nodiscard]] bool isOnSurface(Index index) const;
	[[nodiscard]] bool isIntersectingOrAdjacentTo(Index index, const CuboidSet& cuboids) const;
	[[nodiscard]] bool isIntersectingOrAdjacentTo(Index index, ActorIndex actor) const;
	[[nodiscard]] bool isIntersectingOrAdjacentTo(Index index, ItemIndex item) const;
	[[nodiscard]] const auto& getOnSurface() const { return m_onSurface; }
	[[nodiscard]] Distance distanceToActor(Index index, ActorIndex actor) const;
	[[nodiscard]] Distance distanceToItem(Index index, ItemIndex item) const;
	[[nodiscard]] DistanceFractional distanceToActorFractional(Index index, ActorIndex actor) const;
	[[nodiscard]] DistanceFractional distanceToItemFractional(Index index, ItemIndex item) const;
	[[nodiscard]] Point3D getPointWhichIsAdjacentAtLocationWithFacingAndPredicate(Index index, Point3D location, Facing4 facing, std::function<bool(Point3D)>& predicate) const;
	[[nodiscard]] Point3D getPointWhichIsOccupiedAtLocationWithFacingAndPredicate(Index index, Point3D location, Facing4 facing, std::function<bool(Point3D)>& predicate) const;
	[[nodiscard]] Point3D getPointWhichIsAdjacentWithPredicate(Index index, std::function<bool(Point3D)>& predicate) const;
	[[nodiscard]] Point3D getPointWhichIsOccupiedWithPredicate(Index index, std::function<bool(Point3D)>& predicate) const;
	[[nodiscard]] ItemIndex getItemWhichIsAdjacentAtLocationWithFacingAndPredicate(Index index, Point3D location, Facing4 facing, std::function<bool(ItemIndex)>& predicate) const;
	[[nodiscard]] ItemIndex getItemWhichIsAdjacentWithPredicate(Index index, std::function<bool(ItemIndex)>& predicate) const;
	template<class PointCollection>
	bool isAdjacentToAny(Index index, const PointCollection& locations) const
	{
		const auto predicate = [&](Cuboid cuboid) { return cuboid.containsAnyPoints(locations); };
		return predicateForAnyAdjacentCuboid(index, predicate);
	}
	bool isAdjacentToAnyCuboid(Index index, const CuboidSet& cuboids) const;
	[[nodiscard]] Cuboid boundry(Index index) const { return m_occupied[index].boundry(); }
	[[nodiscard]] Area& getArea() { return m_area; }
	[[nodiscard]] const Area& getArea() const { return m_area; }
	NLOHMANN_DEFINE_TYPE_INTRUSIVE(HasShapes, m_shape, m_location, m_facing, m_faction, m_occupied, m_static, m_underground);
};
