#pragma once

#include "Math/Vector.h"

namespace UE::Math
{
template<typename T> struct TSphere
{
	TVector<T> Center;
	T W;
	TSphere() = default;
	explicit TSphere(EForceInit);
	TSphere(TVector<T> InCenter, T Radius);
	bool IsInside(const TSphere& Other, T Tolerance = T(1.e-4)) const;
	bool IsInside(const TVector<T>& Point, T Tolerance = T(1.e-4)) const;
	bool Intersects(const TSphere& Other, T Tolerance = T(1.e-4)) const;
#include "more/TSphere.inl"
};
}
