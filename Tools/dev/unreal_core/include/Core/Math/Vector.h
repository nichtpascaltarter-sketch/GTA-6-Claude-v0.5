#pragma once

#include "Containers/UnrealString.h"
#include "Internationalization/Text.h"
#include "Math/Color.h"
#include "Math/IntPoint.h"
#include "Math/IntVector.h"
#include "Math/MathFwd.h"
#include "Math/UnrealMathUtility.h"
#include "Math/Vector2D.h"

class UPackageMap;

namespace UE::Math
{
template<typename T> struct TVector
{
	static_assert(std::is_floating_point_v<T>, "a vector holds float or double");
	typedef T FReal;
	T X, Y, Z;

	static const TVector ZeroVector, OneVector, UpVector, DownVector, ForwardVector, BackwardVector, RightVector, LeftVector;
	static const TVector XAxisVector, YAxisVector, ZAxisVector;

	TVector() = default;
	explicit constexpr TVector(T Value);
	constexpr TVector(T InX, T InY, T InZ);
	explicit TVector(const TVector2<T>& V, T InZ);
	TVector(const TVector4<T>& V);
	explicit TVector(const FLinearColor& Color);
	template<typename Int> explicit TVector(TIntVector3<Int> V);
	template<typename Int> explicit TVector(TIntPoint<Int> V);
	explicit constexpr TVector(EForceInit);
	template<UnrealStandIn::COther<T> Other> explicit TVector(const TVector<Other>& V);

	T& operator[](int32 Index);
	T operator[](int32 Index) const;
	TVector operator+(const TVector& V) const;
	TVector operator-(const TVector& V) const;
	TVector operator*(const TVector& V) const;
	TVector operator/(const TVector& V) const;
	TVector operator^(const TVector& V) const;
	T operator|(const TVector& V) const;
	TVector operator-() const;
	template<UnrealStandIn::CNumber N> TVector operator+(N Bias) const;
	template<UnrealStandIn::CNumber N> TVector operator-(N Bias) const;
	template<UnrealStandIn::CNumber N> TVector operator*(N Scale) const;
	template<UnrealStandIn::CNumber N> TVector operator/(N Scale) const;
	TVector operator+=(const TVector& V);
	TVector operator-=(const TVector& V);
	TVector operator*=(const TVector& V);
	TVector operator/=(const TVector& V);
	template<UnrealStandIn::CNumber N> TVector operator*=(N Scale);
	template<UnrealStandIn::CNumber N> TVector operator/=(N Scale);
	bool operator==(const TVector& V) const;
	bool operator!=(const TVector& V) const;

	T Size() const;
	T Length() const;
	T Size2D() const;
	T SizeSquared() const;
	T SquaredLength() const;
	T SizeSquared2D() const;
	bool IsZero() const;
	bool IsNearlyZero(T Tolerance = T(1.e-4)) const;
	bool Normalize(T Tolerance = T(1.e-8));
	bool IsNormalized() const;
	TVector GetSafeNormal(T Tolerance = T(1.e-8), const TVector& ResultIfZero = ZeroVector) const;
	TVector GetSafeNormal2D(T Tolerance = T(1.e-8), const TVector& ResultIfZero = ZeroVector) const;
	TVector GetUnsafeNormal() const;
	TVector GetUnsafeNormal2D() const;
	TVector GetAbs() const;
	T GetMax() const;
	T GetMin() const;
	T GetAbsMax() const;
	T GetAbsMin() const;
	TRotator<T> Rotation() const;
	TRotator<T> ToOrientationRotator() const;
	TQuat<T> ToOrientationQuat() const;
	T HeadingAngle() const;
	FString ToString() const;
	FString ToCompactString() const;
	FText ToText() const;
	bool ContainsNaN() const;

#include "more/TVector.inl"
};
template<typename T, UnrealStandIn::CNumber N> TVector<T> operator*(N Scale, const TVector<T>& V);
template<typename T> uint32 GetTypeHash(const TVector<T>& V);
}

template<typename T> FArchive& operator<<(FArchive& Ar, UE::Math::TVector<T>& V);
FVector ClampVector(const FVector& V, const FVector& Min, const FVector& Max);

// What a vector gives back must be known where it is used.
#include "Math/Rotator.h"
#include "Math/Quat.h"
#include "Math/Vector4.h"
