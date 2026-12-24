#pragma once

#include "Math/Vector.h"

namespace UE::Math
{
template<typename T> struct TRotator
{
	typedef T FReal;
	T Pitch, Yaw, Roll;

	static const TRotator ZeroRotator;

	TRotator() = default;
	explicit TRotator(T Value);
	TRotator(T InPitch, T InYaw, T InRoll);
	explicit constexpr TRotator(EForceInit);
	explicit TRotator(const TQuat<T>& Quat);
	template<UnrealStandIn::COther<T> Other> explicit TRotator(const TRotator<Other>& R);

	TRotator operator+(const TRotator& R) const;
	TRotator operator-(const TRotator& R) const;
	template<UnrealStandIn::CNumber N> TRotator operator*(N Scale) const;
	TRotator operator+=(const TRotator& R);
	TRotator operator-=(const TRotator& R);
	template<UnrealStandIn::CNumber N> TRotator operator*=(N Scale);
	bool operator==(const TRotator& R) const;
	bool operator!=(const TRotator& R) const;

	TVector<T> Vector() const;
	TQuat<T> Quaternion() const;
	TVector<T> Euler() const;
	TVector<T> RotateVector(const TVector<T>& V) const;
	TVector<T> UnrotateVector(const TVector<T>& V) const;
	TRotator Clamp() const;
	TRotator GetNormalized() const;
	TRotator GetDenormalized() const;
	TRotator GetInverse() const;
	void Normalize();
	bool IsZero() const;
	bool IsNearlyZero(T Tolerance = T(1.e-4)) const;
	bool Equals(const TRotator& R, T Tolerance = T(1.e-4)) const;
	FString ToString() const;
	FString ToCompactString() const;
	bool ContainsNaN() const;

#include "more/TRotator.inl"
};
template<typename T, UnrealStandIn::CNumber N> TRotator<T> operator*(N Scale, const TRotator<T>& R);
}
template<typename T> FArchive& operator<<(FArchive& Ar, UE::Math::TRotator<T>& R);
