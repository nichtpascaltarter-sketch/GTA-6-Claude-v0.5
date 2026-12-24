#pragma once

#include "CoreMinimal.h"

class UObject;

struct FTopLevelAssetPath
{
	FTopLevelAssetPath() = default;
	FTopLevelAssetPath(FName PackageName, FName AssetName);
	explicit FTopLevelAssetPath(const FString& Path);
	explicit FTopLevelAssetPath(const TCHAR* Path);
	explicit FTopLevelAssetPath(const UObject* Object);
	FName GetPackageName() const;
	FName GetAssetName() const;
	FString ToString() const;
	bool IsValid() const;
	bool IsNull() const;
	bool operator==(const FTopLevelAssetPath&) const;
	friend uint32 GetTypeHash(const FTopLevelAssetPath&) { return 0; }
#include "more/FTopLevelAssetPath.inl"
};
