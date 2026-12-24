#pragma once

#include "Containers/UnrealString.h"
#include "Math/MathFwd.h"

namespace UE::Math
{
template<typename Int> struct TIntPoint
{
	typedef Int IntType;
	Int X, Y;
	static const TIntPoint ZeroValue, NoneValue;
	TIntPoint() = default;
	TIntPoint(Int InX, Int InY);
	explicit TIntPoint(Int Value);
	explicit TIntPoint(EForceInit);
	template<UnrealStandIn::COther<Int> Other> explicit TIntPoint(TIntPoint<Other> Point);
	Int& operator()(int32 Index);
	Int operator[](int32 Index) const;
	Int& operator[](int32 Index);
	bool operator==(const TIntPoint& Other) const;
	bool operator!=(const TIntPoint& Other) const;
	TIntPoint operator+(const TIntPoint& Other) const;
	TIntPoint operator-(const TIntPoint& Other) const;
	TIntPoint operator*(Int Scale) const;
	TIntPoint operator*(const TIntPoint& Other) const;
	TIntPoint operator/(Int Divisor) const;
	TIntPoint operator/(const TIntPoint& Other) const;
	TIntPoint& operator+=(const TIntPoint& Other);
	TIntPoint& operator-=(const TIntPoint& Other);
	TIntPoint& operator*=(Int Scale);
	TIntPoint& operator/=(Int Divisor);
	Int GetMax() const;
	Int GetMin() const;
	Int Size() const;
	Int SizeSquared() const;
	FString ToString() const;
#include "more/TIntPoint.inl"
};
template<typename Int> uint32 GetTypeHash(const TIntPoint<Int>&);
}
