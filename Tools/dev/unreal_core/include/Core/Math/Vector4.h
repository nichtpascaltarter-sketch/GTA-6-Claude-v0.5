#pragma once

#include "Math/Vector.h"

namespace UE::Math
{
template<typename T> struct TVector4
{
	typedef T FReal;
	T X, Y, Z, W;
	TVector4(const TVector<T>& V);
	TVector4(const TVector<T>& V, T InW);
	explicit TVector4(T InX = 0, T InY = 0, T InZ = 0, T InW = 1);
	explicit TVector4(const FLinearColor& Color);
	explicit TVector4(TVector2<T> XY, TVector2<T> ZW);
	explicit TVector4(EForceInit);
	template<UnrealStandIn::COther<T> Other> explicit TVector4(const TVector4<Other>& V);
	static TVector4 Zero();
	static TVector4 One();
	T& operator[](int32 Index);
	T operator[](int32 Index) const;
	TVector4 operator-() const;
	TVector4 operator+(const TVector4& V) const;
	TVector4 operator-(const TVector4& V) const;
	TVector4 operator*(const TVector4& V) const;
	TVector4 operator/(const TVector4& V) const;
	TVector4 operator^(const TVector4& V) const;
	template<UnrealStandIn::CNumber N> TVector4 operator*(N Scale) const;
	template<UnrealStandIn::CNumber N> TVector4 operator/(N Scale) const;
	TVector4 operator+=(const TVector4& V);
	TVector4 operator-=(const TVector4& V);
	TVector4 operator*=(const TVector4& V);
	template<UnrealStandIn::CNumber N> TVector4 operator*=(N Scale);
	bool operator==(const TVector4& V) const;
	bool operator!=(const TVector4& V) const;
	T Size() const;
	T Size3() const;
	T SizeSquared() const;
	TVector4 GetSafeNormal(T Tolerance = T(1.e-8)) const;
	bool IsNearlyZero3(T Tolerance = T(1.e-4)) const;
	FString ToString() const;
#include "more/TVector4.inl"
};
template<typename T, UnrealStandIn::CNumber N> TVector4<T> operator*(N Scale, const TVector4<T>& V);
}
