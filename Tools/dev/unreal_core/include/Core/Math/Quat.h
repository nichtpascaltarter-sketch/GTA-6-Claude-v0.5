#pragma once

#include "Math/Rotator.h"
#include "Math/Vector.h"

namespace UE::Math
{
template<typename T> struct TQuat
{
	typedef T FReal;
	T X, Y, Z, W;

	static const TQuat Identity;

	TQuat() = default;
	explicit TQuat(EForceInit);
	TQuat(T InX, T InY, T InZ, T InW);
	explicit TQuat(T Value);
	explicit TQuat(const TRotator<T>& R);
	explicit TQuat(const TMatrix<T>& M);
	TQuat(TVector<T> Axis, T AngleRad);
	template<UnrealStandIn::COther<T> Other> explicit TQuat(const TQuat<Other>& Q);

	TQuat operator+(const TQuat& Q) const;
	TQuat operator-(const TQuat& Q) const;
	TQuat operator-() const;
	TQuat operator*(const TQuat& Q) const;
	TVector<T> operator*(const TVector<T>& V) const;
	TMatrix<T> operator*(const TMatrix<T>& M) const;
	template<UnrealStandIn::CNumber N> TQuat operator*(N Scale) const;
	template<UnrealStandIn::CNumber N> TQuat operator/(N Scale) const;
	TQuat operator+=(const TQuat& Q);
	TQuat operator-=(const TQuat& Q);
	TQuat operator*=(const TQuat& Q);
	template<UnrealStandIn::CNumber N> TQuat operator*=(N Scale);
	T operator|(const TQuat& Q) const;
	bool operator==(const TQuat& Q) const;
	bool operator!=(const TQuat& Q) const;

	TRotator<T> Rotator() const;
	TVector<T> Vector() const;
	TVector<T> Euler() const;
	TQuat Inverse() const;
	TQuat GetNormalized(T Tolerance = T(1.e-8)) const;
	void Normalize(T Tolerance = T(1.e-8));
	bool IsNormalized() const;
	bool IsIdentity(T Tolerance = T(1.e-8)) const;
	bool Equals(const TQuat& Q, T Tolerance = T(1.e-4)) const;
	T Size() const;
	T GetAngle() const;
	TVector<T> GetAxisX() const;
	TVector<T> GetAxisY() const;
	TVector<T> GetAxisZ() const;
	TVector<T> GetForwardVector() const;
	TVector<T> GetRightVector() const;
	TVector<T> GetUpVector() const;
	TVector<T> GetRotationAxis() const;
	FString ToString() const;

#include "more/TQuat.inl"
};
}
template<typename T> FArchive& operator<<(FArchive& Ar, UE::Math::TQuat<T>& Q);
