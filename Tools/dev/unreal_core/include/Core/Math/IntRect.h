#pragma once

#include "Math/IntPoint.h"

namespace UE::Math
{
template<typename Int> struct TIntRect
{
	TIntPoint<Int> Min, Max;
	TIntRect();
	TIntRect(Int X0, Int Y0, Int X1, Int Y1);
	TIntRect(TIntPoint<Int> InMin, TIntPoint<Int> InMax);
	Int Width() const;
	Int Height() const;
	Int Area() const;
	TIntPoint<Int> Size() const;
	bool IsEmpty() const;
	bool Contains(TIntPoint<Int> Point) const;
	bool operator==(const TIntRect&) const;
	bool operator!=(const TIntRect&) const;
#include "more/TIntRect.inl"
};
}
