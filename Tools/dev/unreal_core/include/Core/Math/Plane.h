#pragma once

#include "Math/Vector4.h"

namespace UE::Math
{
template<typename T> struct TPlane : public TVector<T>
{
	T W;
	TPlane() = default;
	TPlane(const TPlane&) = default;
	TPlane(const TVector4<T>& V);
	TPlane(T InX, T InY, T InZ, T InW);
	TPlane(TVector<T> Normal, T InW);
	TPlane(TVector<T> Base, const TVector<T>& Normal);
	TPlane(TVector<T> A, TVector<T> B, TVector<T> C);
	TPlane& operator=(const TPlane&) = default;
	T PlaneDot(const TVector<T>& P) const;
	const TVector<T>& GetNormal() const;
	TVector<T> GetOrigin() const;
	TPlane Flip() const;
#include "more/TPlane.inl"
};
}
