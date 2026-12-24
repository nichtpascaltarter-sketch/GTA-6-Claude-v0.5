#pragma once

#include "CoreMinimal.h"

struct FAssetData;

struct FPrimaryAssetType
{
	FPrimaryAssetType() = default;
	FPrimaryAssetType(FName Name);
	FPrimaryAssetType(EName Name);
	FPrimaryAssetType(const WIDECHAR* Name);
	FPrimaryAssetType(const ANSICHAR* Name);
	FName GetName() const;
	bool IsValid() const;
	FString ToString() const;
	bool operator==(const FPrimaryAssetType&) const;
	friend uint32 GetTypeHash(const FPrimaryAssetType&) { return 0; }

#include "more/FPrimaryAssetType.inl"
};

struct FPrimaryAssetId
{
	FPrimaryAssetType PrimaryAssetType;
	FName PrimaryAssetName;
	FPrimaryAssetId() = default;
	FPrimaryAssetId(FPrimaryAssetType Type, FName Name);
	explicit FPrimaryAssetId(const FString& TypeAndName);
	bool IsValid() const;
	FString ToString() const;
	static FPrimaryAssetId FromString(const FString& Text);
	bool operator==(const FPrimaryAssetId&) const;
	friend uint32 GetTypeHash(const FPrimaryAssetId&) { return 0; }

#include "more/FPrimaryAssetId.inl"
};
