#pragma once

#include "Math/Box.h"
#include "Math/Sphere.h"
#include "Math/Transform.h"

namespace UE::Math
{
template<typename T, typename TExtent> struct TBoxSphereBounds
{
	TVector<T> Origin;
	TVector<TExtent> BoxExtent;
	TExtent SphereRadius;
	TBoxSphereBounds() = default;
	explicit TBoxSphereBounds(EForceInit);
	TBoxSphereBounds(const TVector<T>& InOrigin, const TVector<TExtent>& InExtent, TExtent InRadius);
	TBoxSphereBounds(const TBox<T>& Box);
	TBoxSphereBounds(const TSphere<T>& Sphere);
	TBoxSphereBounds operator+(const TBoxSphereBounds& Other) const;
	TBox<T> GetBox() const;
	TSphere<T> GetSphere() const;
	TBoxSphereBounds ExpandBy(TExtent Amount) const;
	TBoxSphereBounds TransformBy(const TTransform<T>& Transform) const;
	FString ToString() const;
#include "more/TBoxSphereBounds.inl"
};
}
