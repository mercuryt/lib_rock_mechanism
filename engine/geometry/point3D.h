// One Point3DBase has xyz dimensions of 1 meter by 1 meter by 2 meters.
// This File defines physical types.
// numericTypes/idTypes.h defines id types, which don't ever change.
// numericTypes/index.h defines index types, which do change and must be updated.

#pragma once
#include "../json.h"
#include "../numericTypes/types.h"
#include <compare>
#include <cstdint>
#include <iostream>
#include <string>

struct Point3D;
struct Offset3D;
struct Cuboid;
struct OffsetCuboid;
struct CuboidSet;
class AdjacentIndex;

using Coordinates = Eigen::Array<DistanceWidth, 3, 1>;
using Offsets = Eigen::Array<OffsetWidth, 3, 1>;

template<typename T>
concept PointOrOffset = std::same_as<T, Point3D> || std::same_as<T, Offset3D>;

template<typename DistanceType>
struct Point3DBase
{
	using DimensionType = DistanceType;
	using CoordinatesType = std::conditional_t<std::is_same_v<DistanceType, Distance>, Coordinates, Offsets>;
	using CuboidType = std::conditional_t<std::is_same_v<DistanceType, Distance>, Cuboid, OffsetCuboid>;
	DistanceType x;
	DistanceType y;
	DistanceType z;
	struct Primitive
	{
		DistanceType::Primitive x;
		DistanceType::Primitive y;
		DistanceType::Primitive z;
		std::strong_ordering operator<=>(const Primitive& other) const = default;
		NLOHMANN_DEFINE_TYPE_INTRUSIVE(Primitive, x, y, z);
	};
	Point3DBase() = default;
	Point3DBase(Primitive v) : x({v.x}), y({v.y}), z({v.z}) { }
	Point3DBase(DistanceType _x, DistanceType _y, DistanceType _z) : x({_x}), y({_y}), z({_z}) { }
	Point3DBase(DistanceType::Primitive _x, DistanceType::Primitive _y, DistanceType::Primitive _z) : x({_x}), y({_y}), z({_z}) { }
	Point3DBase(CoordinatesType coordinates) : Point3DBase(coordinates[0], coordinates[1], coordinates[2]) { }
	//Point3DBase(const Point3DBase& other) = default;
	//Point3DBase& operator=(const Point3DBase& other) = default;
	template<PointOrOffset Other>
	void clampHigh(Other other) { x = {std::min(x.get(), other.x.get())}; y = {std::min(y.get(), other.y.get())}; z = {std::min(z.get(), other.z.get())}; }
	template<PointOrOffset Other>
	void clampLow(Other other) { x = {std::max(x.get(), other.x.get())}; y = {std::max(y.get(), other.y.get())}; z = {std::max(z.get(), other.z.get())}; }
	void clear() { x.clear(); y.clear(); z.clear(); }
	template<PointOrOffset Other>
	[[nodiscard]] bool allLessThenOrEqual(Other other) const { return x <= other.x && y <= other.y && z <= other.z; }
	template<PointOrOffset Other>
	[[nodiscard]] bool allGreaterThenOrEqual(Other other) const { return x >= other.x && y >= other.y && z >= other.z; }
	template<PointOrOffset Other>
	[[nodiscard]] bool allLessThen(Other other) const { return x < other.x && y < other.y && z < other.z; }
	template<PointOrOffset Other>
	[[nodiscard]] bool allGreaterThen(Other other) const { return x > other.x && y > other.y && z > other.z; }
	[[nodiscard]] std::strong_ordering operator<=>(int distance) const
	{
		if(x != distance)
			return x <=> distance;
		if(y != distance)
			return y <=> distance;
		return z <=> distance;
	}
	std::strong_ordering operator<=>(const Point3DBase& other) const = default;
	[[nodiscard]] bool operator==(const Point3DBase& other) const = default;
	template<typename Self, PointOrOffset Other>
	[[nodiscard]] bool operator==(this const Self self, Other other) { return self.x == other.x && self.y == other.y && self.z == other.z; }
	[[nodiscard]] bool operator==(CoordinatesType coordinates) const { return x == coordinates[0] && y == coordinates[1] && z == coordinates[2]; }
	template<typename Self, PointOrOffset Other >
	auto operator+=(this Self&& self, Other other) -> std::remove_cvref_t<Self>
	{
		self.x += other.x.get();
		self.y += other.y.get();
		self.z += other.z.get();
		return std::forward<Self>(self);
	}
	template<typename Self, PointOrOffset Other >
	auto operator-=(this Self&& self, Other other) -> std::remove_cvref_t<Self>
	{
		self.x -= other.x.get();
		self.y -= other.y.get();
		self.z -= other.z.get();
		return std::forward<Self>(self);
	}
	template<typename Self>
	auto operator+=(this Self&& self, int value) -> std::remove_cvref_t<Self>
	{ self.x += value; self.y += value; self.z += value; return std::forward<Self>(self); }
	template<typename Self>
	auto operator-=(this Self&& self, int value) -> std::remove_cvref_t<Self>
	{ self.x -= value; self.y -= value; self.z -= value; return std::forward<Self>(self); }
	template<typename Self>
	auto operator+=(this Self&& self, DistanceType value) -> std::remove_cvref_t<Self>
	{ self.x += value; self.y += value; self.z += value; return std::forward<Self>(self); }
	template<typename Self>
	auto operator-=(this Self&& self, DistanceType value) -> std::remove_cvref_t<Self>
	{ self.x -= value; self.y -= value; self.z -= value; return std::forward<Self>(self); }
	template<typename Self>
	auto operator+=(this Self&& self, CoordinatesType coordinates) -> std::remove_cvref_t<Self>
	{ self.x += coordinates[0]; self.y += coordinates[1]; self.z += coordinates[2]; return std::forward<Self>(self); }
	template<typename Self>
	auto operator-=(this Self&& self, CoordinatesType coordinates) -> std::remove_cvref_t<Self>
	{ self.x -= coordinates[0]; self.y -= coordinates[1]; self.z -= coordinates[2]; return std::forward<Self>(self); }
	template<typename Self>
	auto operator*=(this Self&& self, int value) -> std::remove_cvref_t<Self>
	{ self.x *= value; self.y *= value; self.z *= value; return std::forward<Self>(self); }
	template<typename Self>
	auto operator/=(this Self&& self, int value) -> std::remove_cvref_t<Self>
	{ self.x /= value; self.y /= value; self.z /= value; return std::forward<Self>(self); }
	template<typename Self>
	auto operator*=(this Self&& self, DistanceType value) -> std::remove_cvref_t<Self>
	{ self.x *= value; self.y *= value; self.z *= value; return std::forward<Self>(self); }
	template<typename Self>
	auto operator/=(this Self&& self, DistanceType value) -> std::remove_cvref_t<Self>
	{ self.x /= value; self.y /= value; self.z /= value; return std::forward<Self>(self); }
	template<typename Self, PointOrOffset Other >
	[[nodiscard]] auto min(this const Self self, Other other) -> std::remove_cvref_t<Self>
	{ return { std::min(self.x.get(), other.x.get()), std::min(self.y.get(), other.y.get()), std::min(self.z.get(), other.z.get()) }; }
	template<typename Self, PointOrOffset Other >
	[[nodiscard]] auto max(this const Self self, Other other) -> std::remove_cvref_t<Self>
	{ return { std::max(self.x, DistanceType::create(other.x.get())), std::max(self.y, DistanceType::create(other.y.get())), std::max(self.z, DistanceType::create(other.z.get())) }; }
	template<typename Self>
	[[nodiscard]] auto operator-(this const Self self, int distance) -> std::remove_cvref_t<Self>
	{ return { self.x - distance, self.y - distance, self.z - distance, }; }
	template<typename Self>
	[[nodiscard]] auto operator-(this const Self self, DistanceType distance) -> std::remove_cvref_t<Self>
	{ return { self.x - distance.get(), self.y - distance.get(), self.z - distance.get(), }; }
	template<typename Self, PointOrOffset Other >
	[[nodiscard]] auto operator-(this const Self self, Other other) -> std::remove_cvref_t<Self>
	{ return { self.x.get() - other.x.get(), self.y.get() - other.y.get(), self.z.get() - other.z.get(), }; }
	template<typename Self>
	[[nodiscard]] auto operator+(this const Self self, int distance) -> std::remove_cvref_t<Self>
	{ return { self.x + distance, self.y + distance, self.z + distance, }; }
	template<typename Self>
	[[nodiscard]] auto operator+(this const Self self, DistanceType distance) -> std::remove_cvref_t<Self>
	{ return { self.x + distance, self.y + distance, self.z + distance, }; }
	template<typename Self, PointOrOffset Other >
	[[nodiscard]] auto operator+(this const Self self, Other other) -> std::remove_cvref_t<Self>
	{ return { self.x + other.x.get(), self.y + other.y.get(), self.z + other.z.get(), }; }
	template<typename Self>
	[[nodiscard]] auto operator*(this const Self self, int distance) -> std::remove_cvref_t<Self>
	{ return { self.x * distance, self.y * distance, self.z * distance, }; }
	template<typename Self>
	[[nodiscard]] auto operator/(this const Self self, int distance) -> std::remove_cvref_t<Self>
	{ return { self.x / distance, self.y / distance, self.z / distance, }; }
	template<typename Self>
	[[nodiscard]] auto operator*(this const Self self, DistanceType distance) -> std::remove_cvref_t<Self>
	{ return { self.x * distance, self.y * distance, self.z * distance, }; }
	template<typename Self>
	[[nodiscard]] auto operator/(this const Self self, DistanceType distance) -> std::remove_cvref_t<Self>
	{ return { self.x / distance, self.y / distance, self.z / distance, }; }
	[[nodiscard]] constexpr Primitive get() const { return {x.get(), y.get(), z.get()}; }
	[[nodiscard]] DistanceType getDimension(Dimensions dimension) const;
	[[nodiscard]] bool exists() const { return z.exists(); }
	[[nodiscard]] bool empty() const { return z.empty(); }
	template<typename Self>
	[[nodiscard]] auto midPoint(this const Self self, Point3DBase<DistanceType> other) -> std::remove_cvref_t<Self>
	{ return {self.x.midPoint(other.x), self.y.midPoint(other.y), self.z.midPoint(other.z)}; }
	template<typename Self>
	[[nodiscard]] auto below(this const Self self) -> std::remove_cvref_t<Self>
	 { auto output = self; --output.z; return output; }
	template<typename Self>
	[[nodiscard]] auto north(this const Self self) -> std::remove_cvref_t<Self>
	 { auto output = self; ++output.y; return output; }
	template<typename Self>
	[[nodiscard]] auto east(this const Self self) -> std::remove_cvref_t<Self>
	 { auto output = self; ++output.x; return output; }
	template<typename Self>
	[[nodiscard]] auto south(this const Self self) -> std::remove_cvref_t<Self>
	 { auto output = self; --output.y; return output; }
	template<typename Self>
	[[nodiscard]] auto west(this const Self self) -> std::remove_cvref_t<Self>
	 { auto output = self; --output.x; return output; }
	template<typename Self>
	[[nodiscard]] auto above(this const Self self) -> std::remove_cvref_t<Self>
	 { auto output = self; ++output.z; return output; }
	static const int hilbertOrder = 15;
	[[nodiscard]] uint64_t hilbertNumber() const;
	// Returns Distance, meaning that no area can be larger on any side then , which is 18,918.
	template<PointOrOffset Other>
	[[nodiscard]] Distance taxiDistanceTo(Other other) const
	{ return Distance::create(std::abs(x.get() - other.x.get()) + std::abs(y.get() - other.y.get()) + std::abs(z.get() - other.z.get())); }
	template<PointOrOffset Other>
	[[nodiscard]] Distance distanceTo(Other other) const
	{
		DistanceSquared squared = distanceToSquared(other);
		return squared.unsquared();
	}
	[[nodiscard]] Distance distanceTo(CuboidType cuboid) const;
	template<PointOrOffset Other>
	[[nodiscard]] DistanceFractional distanceToFractional(Other other) const
	{
		DistanceSquared squared = distanceToSquared(other);
		return DistanceFractional::create(pow((double)squared.get(), 0.5));
	}
	DistanceFractional distanceToFractional(CuboidType cuboid) const;
	template<PointOrOffset Other>
	[[nodiscard]] DistanceSquared distanceToSquared(Other other) const
	{
		DistanceSquaredWidth dx = x.get() - other.x.get();
		DistanceSquaredWidth dy = y.get() - other.y.get();
		DistanceSquaredWidth dz = z.get() - other.z.get();
		return DistanceSquared::create((dx * dx) + (dy * dy) + (dz * dz));
	}
	[[nodiscard]] GDB_CALLABLE std::string toS() const
	{ return "(" + std::to_string(x.get()) + "," + std::to_string(y.get()) + "," + std::to_string(z.get()) + ")"; }
	[[nodiscard]] GDB_CALLABLE std::string operator()() const { return toS(); }
	template<typename Self, PointOrOffset Other>
	[[nodiscard]] Offset3D offsetTo(this const Self self, Other other);
	[[nodiscard]] Offset3D applyOffset(Point3D other) const;
	[[nodiscard]] Offset3D applyOffset(Offset3D other) const;
	template<typename Self, PointOrOffset Other>
	[[nodiscard]] bool isInFrontOf(this const Self self, Other other, Facing4 facing);
	template <typename Self>
	[[nodiscard]] double degreesFacingTwords(this const Self self, Self other);
	template <typename Self>
	[[nodiscard]] Facing4 getFacingTwords(this const Self self, Self other);
	template <typename Self>
	[[nodiscard]] Facing8 getFacingTwordsIncludingDiagonal(this const Self self, Self other);
	template <typename Self>
	[[nodiscard]] Facing6 getFacing6Twords(this const Self self, Self other);
	template <typename Self>
	[[nodiscard]] bool isAdjacentTo(this const Self self, Self point)
	{
		assert(point != self);
		return (self + 1).allGreaterThenOrEqual(point) && self.allLessThenOrEqual(point + 1);
	}
	template <typename Self>
	[[nodiscard]] bool squareOfDistanceIsGreaterThen(this const Self self, Self point, DistanceSquared distanceSquared)
	{
		return self.distanceToSquared(point) > distanceSquared;
	}
	template <typename Self, PointOrOffset Other>
	[[nodiscard]] bool contains(this const Self self, Other point) { return self == point; }
	template <typename Self>
	[[nodiscard]] bool contains(this const Self self, CuboidType cuboid);
	template <typename Self>
	[[nodiscard]] bool isTouchingFaceFromInside(this const Self self, CuboidType cuboid);
	[[nodiscard]] OffsetCuboid offsetCuboidRotated(OffsetCuboid cuboid, Facing4 previousFacing, Facing4 newFacing) const;
	[[nodiscard]] Offset3D offsetRotated(Offset3D initialOffset, Facing4 previousFacing, Facing4 newFacing) const;
	Offset3D offsetRotated(Offset3D initialOffset, Facing4 facing) const;
	template <typename Self, PointOrOffset Other>
	[[nodiscard]] Offset3D translate(this const Self& self, Other previousPivot, Other nextPivot, Facing4 previousFacing, Facing4 nextFacing);
	[[nodiscard]] Offset3D shift(Facing6 facing, Distance distance = {1}) const;
	[[nodiscard]] Offset3D shift(Facing4 facing, Distance distance = {1}) const;
	template <typename Self>
	[[nodiscard]] CuboidType getAllAdjacentIncludingOutOfBounds(this const Self self);
	template <typename Self>
	[[nodiscard]] CuboidType inflated(this const Self self, Distance distance = {1});
	template <typename Self>
	[[nodiscard]] CuboidType inflatedHorizontal(this const Self self, Distance distance = {1});
	template <typename Self>
	[[nodiscard]] CuboidType inflatedHorizontalAndBelow(this const Self self, Distance distance = {1});
	template <typename Self>
	[[nodiscard]] CuboidType inflatedDirection(this const Self self, Facing6 facing, Distance distance = {1});
	template <typename Self>
	[[nodiscard]] CuboidType boundry(this const Self self) { return self.toCuboid(); }
	template <typename Self>
	[[nodiscard]] CuboidType toCuboid(this const Self self) { return {self, self}; }
	template <typename Self>
	[[nodiscard]] CuboidSet toSet(this const Self self);
	[[nodiscard]] CoordinatesType toCoordinates() const { return {x.get(), y.get(), z.get()}; }
	template <typename Self>
	[[nodiscard]] bool isAdjacentToAny(this const Self self, const auto &points)
	{
		for (Self point : points)
			if (self.isAdjacentTo(point))
				return true;
		return false;
	}
	[[nodiscard]] Offset3D toOffset() const;
	void log() const { std::cout << toS() << std::endl; }
	[[nodiscard]] static constexpr Primitive nullPrimitive() { return {DistanceType::null().get(), DistanceType::null().get(), DistanceType::null().get()}; }
};
static_assert(std::three_way_comparable<Distance, std::strong_ordering>);
static_assert(std::equality_comparable<Distance>);
struct Point3D final : public Point3DBase<Distance>
{
	using Point3DBase<Distance>::Point3DBase; // inherit constructors;
	[[nodiscard]] static Point3D create(Primitive primitive) { return {primitive}; }
	[[nodiscard]] static Point3D null() { return {}; }
	[[nodiscard]] static Point3D create(DistanceWidth x, DistanceWidth y, DistanceWidth z);
	[[nodiscard]] static Point3D create(Offset x, Offset y, Offset z);
	[[nodiscard]] static Point3D create(Offset3D offset);
	using Point3DBase::max;
	using Point3DBase::min;
	[[nodiscard]] static Point3D max();
	[[nodiscard]] static Point3D min();
	struct Hash
	{
		size_t operator()(Point3D point) const
		{
			constexpr size_t max = Distance::max().get() + 1;
			size_t x = point.x.get();
			size_t y = point.y.get();
			size_t z = point.z.get();
			return x + (y * max) + (z * max * max);
		}
	};
	[[nodiscard]] Point3D subtractWithMinimum(Distance value = {1})
	{
		// TODO: assumes low boundry is always 0.
		return {
			x.subtractWithMinimum(value),
			y.subtractWithMinimum(value),
			z.subtractWithMinimum(value)
		};
	}
	[[nodiscard]] Point3D addWithMaximum(Distance value = {1})
	{
		// TODO: assumes high boundry is always Distance::max().
		return {
			x.addWithMaximum(value),
			y.addWithMaximum(value),
			z.addWithMaximum(value)
		};
	}
};
struct Offset3D final : public Point3DBase<Offset>
{
	using Point3DBase<Offset>::Point3DBase; // inherit constructors;
	void rotate2D(Facing4 facing);
	void rotate2D(Facing4 oldFacing, Facing4 newFacing);
	void rotate2DInvert(Facing4 facing);
	[[nodiscard]] Offset3D rotated2D(Facing4 facing) const { auto output = *this; output.rotate2D(facing); return output; }
	[[nodiscard]] Offset3D rotated2D(Facing4 oldFacing, const Facing4 newFacing) const { auto output = *this; output.rotate2D(oldFacing, newFacing); return output; }
	[[nodiscard]] Offset3D rotated2DInvert(Facing4 facing) const { auto output = *this; output.rotate2DInvert(facing); return output; }
	[[nodiscard]] static Offset3D create(Primitive primitive) { return {primitive}; }
	[[nodiscard]] static Offset3D null() { return {}; }
	[[nodiscard]] static Offset3D create(Distance x, Distance y, Distance z);
	[[nodiscard]] static Offset3D create(int x, int y, int z);
	[[nodiscard]] static Offset3D create(Point3D point);
	using Point3DBase::max;
	using Point3DBase::min;
	[[nodiscard]] static Offset3D max();
	[[nodiscard]] static Offset3D min();
	struct Hash
	{
		size_t operator()(Offset3D offset) const
		{
			constexpr size_t max = Distance::max().get() + 1;
			// Add max to force all values positive.
			size_t x = offset.x.get() + max;
			size_t y = offset.y.get() + max;
			size_t z = offset.z.get() + max;
			return x + (y * max) + (z * max * max);
		}
	};
};
template <PointOrOffset PointT>
inline void to_json(Json &data, const PointT &point) { data = {point.x, point.y, point.z}; }
template <PointOrOffset PointT>
inline void from_json(const Json &data, PointT &point)
{
	point.x = data[0].get<typename PointT::DimensionType>();
	point.y = data[1].get<typename PointT::DimensionType>();
	point.z = data[2].get<typename PointT::DimensionType>();
}