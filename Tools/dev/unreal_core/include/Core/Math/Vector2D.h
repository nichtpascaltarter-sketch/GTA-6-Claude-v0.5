#pragma once

#include "Containers/UnrealString.h"
#include "Math/IntPoint.h"
#include "Math/MathFwd.h"

namespace UE::Math
{
template<typename T> struct TVector2
{
	static_assert(std::is_floating_point_v<T>, "a vector holds float or double");
	typedef T FReal;
	T X, Y;

	static const TVector2 ZeroVector, UnitVector, Unit45Deg;
	static constexpr TVector2 Zero();
	static constexpr TVector2 One();
	static constexpr TVector2 UnitX();
	static constexpr TVector2 UnitY();

	TVector2() = default;
	constexpr TVector2(T InX, T InY);
	explicit constexpr TVector2(T Value);
	template<typename Int> TVector2(TIntPoint<Int> V);
	explicit constexpr TVector2(EForceInit);
	explicit constexpr TVector2(ENoInit);
	explicit TVector2(const TVector<T>& V);
	explicit TVector2(const TVector4<T>& V);
	template<UnrealStandIn::COther<T> Other> explicit TVector2(const TVector2<Other>& V);

	T& operator[](int32 Index);
	T operator[](int32 Index) const;
	TVector2 operator+(const TVector2& V) const;
	TVector2 operator-(const TVector2& V) const;
	TVector2 operator*(const TVector2& V) const;
	TVector2 operator/(const TVector2& V) const;
	T operator|(const TVector2& V) const;
	T operator^(const TVector2& V) const;
	TVector2 operator-() const;
	template<UnrealStandIn::CNumber N> TVector2 operator+(N Bias) const;
	template<UnrealStandIn::CNumber N> TVector2 operator-(N Bias) const;
	template<UnrealStandIn::CNumber N> TVector2 operator*(N Scale) const;
	template<UnrealStandIn::CNumber N> TVector2 operator/(N Scale) const;
	TVector2 operator+=(const TVector2& V);
	TVector2 operator-=(const TVector2& V);
	TVector2 operator*=(const TVector2& V);
	TVector2 operator/=(const TVector2& V);
	template<UnrealStandIn::CNumber N> TVector2 operator*=(N Scale);
	template<UnrealStandIn::CNumber N> TVector2 operator/=(N Scale);
	bool operator==(const TVector2& V) const;
	bool operator!=(const TVector2& V) const;

	T Size() const;
	T Length() const;
	T SizeSquared() const;
	T SquaredLength() const;
	bool IsZero() const;
	bool IsNearlyZero(T Tolerance = T(1.e-4)) const;
	void Normalize(T Tolerance = T(1.e-8));
	TVector2 GetSafeNormal(T Tolerance = T(1.e-8)) const;
	TVector2 GetAbs() const;
	T GetMax() const;
	T GetMin() const;
	T GetAbsMax() const;
	TVector2 GetRotated(T AngleDeg) const;
	FString ToString() const;

#include "more/TVector2.inl"
};
template<typename T, UnrealStandIn::CNumber N> TVector2<T> operator*(N Scale, const TVector2<T>& V);
template<typename T> uint32 GetTypeHash(const TVector2<T>& V);
}
template<typename T> FArchive& operator<<(FArchive& Ar, UE::Math::TVector2<T>& V);
