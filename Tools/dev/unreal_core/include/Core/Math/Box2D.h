#pragma once

#include "Containers/Array.h"
#include "Math/Vector2D.h"

namespace UE::Math
{
template<typename T> struct TBox2
{
	TVector2<T> Min, Max;
	bool bIsValid;
	TBox2() = default;
	explicit TBox2(EForceInit);
	TBox2(const TVector2<T>& InMin, const TVector2<T>& InMax);
	explicit TBox2(const TArray<TVector2<T>>& Points);
	bool operator==(const TBox2&) const;
	TBox2& operator+=(const TVector2<T>& Point);
	TBox2& operator+=(const TBox2& Box);
	TVector2<T> GetCenter() const;
	TVector2<T> GetExtent() const;
	TVector2<T> GetSize() const;
	T GetArea() const;
	bool IsInside(const TVector2<T>& Point) const;
	bool Intersect(const TBox2& Other) const;
#include "more/TBox2.inl"
};
}
