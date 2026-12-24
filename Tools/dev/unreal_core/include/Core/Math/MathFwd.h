#pragma once

#include "CoreTypes.h"

namespace UE::Math
{
template<typename T> struct TVector;
template<typename T> struct TVector2;
template<typename T> struct TVector4;
template<typename T> struct TRotator;
template<typename T> struct TQuat;
template<typename T> struct TTransform;
template<typename T> struct TMatrix;
template<typename T> struct TPlane;
template<typename T> struct TBox;
template<typename T> struct TBox2;
template<typename T> struct TSphere;
template<typename T, typename TExtent = T> struct TBoxSphereBounds;
template<typename T> struct TRay;
template<typename T> struct TIntPoint;
template<typename T> struct TIntRect;
template<typename T> struct TIntVector2;
template<typename T> struct TIntVector3;
template<typename T> struct TIntVector4;
}

struct FLinearColor;
struct FColor;

#define UNREAL_MATH_NAMES(Name, Template) \
	typedef UE::Math::Template<double> Name; \
	typedef UE::Math::Template<double> Name##3d; \
	typedef UE::Math::Template<float> Name##3f;
UNREAL_MATH_NAMES(FVector, TVector)
UNREAL_MATH_NAMES(FRotator, TRotator)
UNREAL_MATH_NAMES(FTransform, TTransform)
UNREAL_MATH_NAMES(FBox, TBox)
UNREAL_MATH_NAMES(FSphere, TSphere)
UNREAL_MATH_NAMES(FRay, TRay)
#undef UNREAL_MATH_NAMES
typedef UE::Math::TVector2<double> FVector2D;
typedef UE::Math::TVector2<double> FVector2d;
typedef UE::Math::TVector2<float> FVector2f;
typedef UE::Math::TVector4<double> FVector4;
typedef UE::Math::TVector4<double> FVector4d;
typedef UE::Math::TVector4<float> FVector4f;
typedef UE::Math::TQuat<double> FQuat;
typedef UE::Math::TQuat<double> FQuat4d;
typedef UE::Math::TQuat<float> FQuat4f;
typedef UE::Math::TMatrix<double> FMatrix;
typedef UE::Math::TMatrix<double> FMatrix44d;
typedef UE::Math::TMatrix<float> FMatrix44f;
typedef UE::Math::TPlane<double> FPlane;
typedef UE::Math::TPlane<double> FPlane4d;
typedef UE::Math::TPlane<float> FPlane4f;
typedef UE::Math::TBox2<double> FBox2D;
typedef UE::Math::TBox2<double> FBox2d;
typedef UE::Math::TBox2<float> FBox2f;
typedef UE::Math::TBoxSphereBounds<double, double> FBoxSphereBounds;
typedef UE::Math::TBoxSphereBounds<double, double> FBoxSphereBounds3d;
typedef UE::Math::TBoxSphereBounds<float, float> FBoxSphereBounds3f;
typedef UE::Math::TIntPoint<int32> FIntPoint;
typedef UE::Math::TIntPoint<int32> FInt32Point;
typedef UE::Math::TIntPoint<int64> FInt64Point;
typedef UE::Math::TIntPoint<uint32> FUintPoint;
typedef UE::Math::TIntRect<int32> FIntRect;
typedef UE::Math::TIntVector2<int32> FIntVector2;
typedef UE::Math::TIntVector3<int32> FIntVector;
typedef UE::Math::TIntVector3<int32> FIntVector3;
typedef UE::Math::TIntVector3<int64> FInt64Vector3;
typedef UE::Math::TIntVector3<uint32> FUintVector;
typedef UE::Math::TIntVector4<int32> FIntVector4;

namespace EAxis
{
	enum Type { None, X, Y, Z };
}

namespace UnrealStandIn
{
	template<typename T> concept CNumber = std::is_arithmetic_v<T>;
	template<typename A, typename B> concept COther = !std::is_same_v<A, B>;
}
