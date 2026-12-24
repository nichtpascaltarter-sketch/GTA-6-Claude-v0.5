#pragma once

#include "Math/Matrix.h"
#include "Math/Quat.h"
#include "Math/Rotator.h"
#include "Math/Vector.h"

namespace UE::Math
{
template<typename T> struct TTransform
{
	typedef T FReal;
	static const TTransform Identity;

	TTransform();
	explicit TTransform(ENoInit);
	explicit TTransform(const TVector<T>& Translation);
	explicit TTransform(const TQuat<T>& Rotation);
	explicit TTransform(const TRotator<T>& Rotation);
	TTransform(const TQuat<T>& Rotation, const TVector<T>& Translation, const TVector<T>& Scale = TVector<T>::OneVector);
	TTransform(const TRotator<T>& Rotation, const TVector<T>& Translation, const TVector<T>& Scale = TVector<T>::OneVector);
	explicit TTransform(const TMatrix<T>& Matrix);
	TTransform(const TVector<T>& X, const TVector<T>& Y, const TVector<T>& Z, const TVector<T>& Translation);
	template<UnrealStandIn::COther<T> Other> explicit TTransform(const TTransform<Other>& Transform);

	TTransform operator*(const TTransform& Other) const;
	TTransform operator*(const TQuat<T>& Other) const;
	void operator*=(const TTransform& Other);
	void operator*=(const TQuat<T>& Other);

	TVector<T> GetLocation() const;
	TVector<T> GetTranslation() const;
	TQuat<T> GetRotation() const;
	TRotator<T> Rotator() const;
	TVector<T> GetScale3D() const;
	TTransform Inverse() const;
	TMatrix<T> ToMatrixWithScale() const;
	TMatrix<T> ToMatrixNoScale() const;
	T GetMaximumAxisScale() const;
	T GetMinimumAxisScale() const;
	bool Equals(const TTransform& Other, T Tolerance = T(1.e-4)) const;
	bool IsValid() const;
	bool ContainsNaN() const;
	bool IsRotationNormalized() const;
	void SetIdentity();
	void NormalizeRotation();
	FString ToString() const;
	FString ToHumanReadableString() const;

#include "more/TTransform.inl"
};
}
template<typename T> FArchive& operator<<(FArchive& Ar, UE::Math::TTransform<T>& Transform);
