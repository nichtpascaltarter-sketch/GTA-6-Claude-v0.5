#pragma once

#include "Math/Vector.h"

namespace UE::Math
{
template<typename T> struct TRay
{
	TVector<T> Origin;
	TVector<T> Direction;
	TRay();
	TRay(const TVector<T>& InOrigin, const TVector<T>& InDirection, bool bDirectionIsNormalized = false);
	TVector<T> PointAt(T Parameter) const;
#include "more/TRay.inl"
};
}
