#pragma once

#include "Math/Plane.h"
#include "Math/Rotator.h"
#include "Math/Vector.h"
#include "Math/Vector4.h"

namespace UE::Math
{
template<typename T> struct TMatrix
{
	typedef T FReal;
	T M[4][4];
	static const TMatrix Identity;
	TMatrix() = default;
	explicit TMatrix(EForceInit);
	TMatrix(const TPlane<T>& X, const TPlane<T>& Y, const TPlane<T>& Z, const TPlane<T>& W);
	TMatrix(const TVector<T>& X, const TVector<T>& Y, const TVector<T>& Z, const TVector<T>& W);
	template<UnrealStandIn::COther<T> Other> explicit TMatrix(const TMatrix<Other>& Matrix);
	TMatrix operator*(const TMatrix& Other) const;
	TMatrix operator+(const TMatrix& Other) const;
	TMatrix operator*(T Scale) const;
	void operator*=(const TMatrix& Other);
	bool operator==(const TMatrix& Other) const;
	bool operator!=(const TMatrix& Other) const;
	TVector4<T> TransformPosition(const TVector<T>& V) const;
	TVector4<T> TransformVector(const TVector<T>& V) const;
	TMatrix Inverse() const;
	TMatrix GetTransposed() const;
	T Determinant() const;
	TVector<T> GetOrigin() const;
	TRotator<T> Rotator() const;
	TQuat<T> ToQuat() const;
	FString ToString() const;
#include "more/TMatrix.inl"
};
}
