#pragma once

#include "Containers/Array.h"
#include "Math/Vector.h"

namespace UE::Math
{
template<typename T> struct TBox
{
	typedef T FReal;
	TVector<T> Min, Max;
	uint8 IsValid;
	TBox() = default;
	explicit TBox(EForceInit);
	TBox(const TVector<T>& InMin, const TVector<T>& InMax);
	TBox(const TVector<T>* Points, int32 Count);
	explicit TBox(const TArray<TVector<T>>& Points);
	template<UnrealStandIn::COther<T> Other> explicit TBox(const TBox<Other>& Box);
	bool operator==(const TBox&) const;
	TBox& operator+=(const TVector<T>& Point);
	TBox& operator+=(const TBox& Box);
	TBox operator+(const TVector<T>& Point) const;
	TBox operator+(const TBox& Box) const;
	void Init();
	TVector<T> GetCenter() const;
	TVector<T> GetExtent() const;
	TVector<T> GetSize() const;
	T GetVolume() const;
	TBox ExpandBy(T Width) const;
	TBox ExpandBy(const TVector<T>& V) const;
	TBox ShiftBy(const TVector<T>& Offset) const;
	TBox TransformBy(const TTransform<T>& Transform) const;
	bool Intersect(const TBox& Other) const;
	bool IsInside(const TVector<T>& Point) const;
	bool IsInside(const TBox& Other) const;
	bool IsInsideOrOn(const TVector<T>& Point) const;
	FString ToString() const;
	static TBox BuildAABB(const TVector<T>& Origin, const TVector<T>& Extent);
#include "more/TBox.inl"
};
}
