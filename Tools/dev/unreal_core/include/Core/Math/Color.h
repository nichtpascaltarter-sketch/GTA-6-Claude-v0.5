#pragma once

#include "Containers/UnrealString.h"
#include "Math/MathFwd.h"

struct FLinearColor
{
	float R, G, B, A;
	static const FLinearColor White, Gray, Black, Transparent, Red, Green, Blue, Yellow;
	FLinearColor() = default;
	explicit FLinearColor(EForceInit);
	constexpr FLinearColor(float InR, float InG, float InB, float InA = 1.0f);
	FLinearColor(const FColor& Color);
	explicit FLinearColor(const FVector3f& V);
	explicit FLinearColor(const FVector4f& V);
	explicit FLinearColor(const FVector& V);
	explicit FLinearColor(const FVector4& V);
	float& Component(int32 Index);
	const float& Component(int32 Index) const;
	FLinearColor operator+(const FLinearColor& Other) const;
	FLinearColor operator-(const FLinearColor& Other) const;
	FLinearColor operator*(const FLinearColor& Other) const;
	FLinearColor operator/(const FLinearColor& Other) const;
	FLinearColor operator*(float Scale) const;
	FLinearColor operator/(float Scale) const;
	FLinearColor& operator+=(const FLinearColor& Other);
	FLinearColor& operator-=(const FLinearColor& Other);
	FLinearColor& operator*=(const FLinearColor& Other);
	FLinearColor& operator*=(float Scale);
	FLinearColor& operator/=(float Scale);
	bool operator==(const FLinearColor& Other) const;
	bool operator!=(const FLinearColor& Other) const;
	FColor ToFColor(bool bSRGB) const;
	FColor ToFColorSRGB() const;
	FColor QuantizeRound() const;
	FString ToString() const;
	FLinearColor GetClamped(float Min = 0.0f, float Max = 1.0f) const;
	FLinearColor Desaturate(float Amount) const;
	float GetLuminance() const;
	float GetMax() const;
	FLinearColor LinearRGBToHSV() const;
	FLinearColor HSVToLinearRGB() const;
	bool Equals(const FLinearColor& Other, float Tolerance = 1.e-4f) const;
	friend uint32 GetTypeHash(const FLinearColor&) { return 0; }
#include "more/FLinearColor.inl"
};
FLinearColor operator*(float Scale, const FLinearColor& Color);

struct FColor
{
	uint8 B, G, R, A;
	static const FColor White, Black, Transparent, Red, Green, Blue, Yellow, Cyan, Magenta, Orange, Purple, Turquoise, Silver, Emerald;
	FColor() = default;
	explicit FColor(EForceInit);
	constexpr FColor(uint8 InR, uint8 InG, uint8 InB, uint8 InA = 255);
	explicit FColor(uint32 InColor);
	bool operator==(const FColor& Other) const;
	bool operator!=(const FColor& Other) const;
	void operator+=(const FColor& Other);
	FString ToHex() const;
	FString ToString() const;
	uint32 ToPackedARGB() const;
	uint32 ToPackedRGBA() const;
	FColor WithAlpha(uint8 Alpha) const;
	FLinearColor ReinterpretAsLinear() const;
	static FColor FromHex(const FString& Hex);
	friend uint32 GetTypeHash(const FColor&) { return 0; }
#include "more/FColor.inl"
};
