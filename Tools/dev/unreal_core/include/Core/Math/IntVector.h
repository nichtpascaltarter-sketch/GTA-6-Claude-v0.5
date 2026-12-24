#pragma once

#include "Containers/UnrealString.h"
#include "Math/MathFwd.h"

namespace UE::Math
{
template<typename Int> struct TIntVector2
{
	Int X, Y;
	TIntVector2() = default;
	TIntVector2(Int InX, Int InY);
	explicit TIntVector2(Int Value);
	bool operator==(const TIntVector2&) const;
	bool operator!=(const TIntVector2&) const;
#include "more/TIntVector2.inl"
};
template<typename Int> struct TIntVector3
{
	Int X, Y, Z;
	static const TIntVector3 ZeroValue, NoneValue;
	TIntVector3() = default;
	TIntVector3(Int InX, Int InY, Int InZ);
	explicit TIntVector3(Int Value);
	explicit TIntVector3(TVector<double> V);
	explicit TIntVector3(EForceInit);
	Int operator[](int32 Index) const;
	Int& operator[](int32 Index);
	bool operator==(const TIntVector3&) const;
	bool operator!=(const TIntVector3&) const;
	TIntVector3 operator+(const TIntVector3&) const;
	TIntVector3 operator-(const TIntVector3&) const;
	TIntVector3 operator*(Int Scale) const;
	TIntVector3 operator/(Int Divisor) const;
	TIntVector3& operator+=(const TIntVector3&);
	TIntVector3& operator-=(const TIntVector3&);
	TIntVector3& operator*=(Int Scale);
	TIntVector3& operator/=(Int Divisor);
	Int GetMax() const;
	Int GetMin() const;
	bool IsZero() const;
	FString ToString() const;
#include "more/TIntVector3.inl"
};
template<typename Int> struct TIntVector4
{
	Int X, Y, Z, W;
	TIntVector4() = default;
	TIntVector4(Int InX, Int InY, Int InZ, Int InW);
	explicit TIntVector4(Int Value);
	bool operator==(const TIntVector4&) const;
	bool operator!=(const TIntVector4&) const;
#include "more/TIntVector4.inl"
};
template<typename Int> uint32 GetTypeHash(const TIntVector2<Int>&);
template<typename Int> uint32 GetTypeHash(const TIntVector3<Int>&);
}
