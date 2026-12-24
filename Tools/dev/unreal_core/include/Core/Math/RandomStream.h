#pragma once

#include "Math/Rotator.h"
#include "Math/Vector.h"

struct FRandomStream
{
	FRandomStream();
	FRandomStream(int32 Seed);
	FRandomStream(FName Name);
	void Initialize(int32 Seed);
	void Initialize(FName Name);
	void Reset() const;
	void GenerateNewSeed();
	int32 GetInitialSeed() const;
	int32 GetCurrentSeed() const;
	float GetFraction() const;
	float FRand() const;
	uint32 GetUnsignedInt() const;
	FVector GetUnitVector() const;
	FVector VRand() const;
	int32 RandHelper(int32 A) const;
	int32 RandRange(int32 Min, int32 Max) const;
	float FRandRange(float Min, float Max) const;
	FVector VRandCone(const FVector& Direction, float HalfAngleRad) const;
	FVector VRandCone(const FVector& Direction, float HorizontalHalfAngleRad, float VerticalHalfAngleRad) const;
	FString ToString() const;
#include "more/FRandomStream.inl"
};
