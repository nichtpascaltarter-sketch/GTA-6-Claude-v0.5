#pragma once

#include "UObject/TopLevelAssetPath.h"

class UClass;
class UObject;

struct FSoftObjectPath
{
	FSoftObjectPath() = default;
	FSoftObjectPath(const FString& Path);
	FSoftObjectPath(FStringView Path);
	FSoftObjectPath(const TCHAR* Path);
	FSoftObjectPath(const ANSICHAR* Path);
	explicit FSoftObjectPath(FName Path);
	FSoftObjectPath(const UObject* Object);
	FSoftObjectPath(FTopLevelAssetPath AssetPath, FString SubPath = FString());
	FString ToString() const;
	FString GetAssetName() const;
	FString GetLongPackageName() const;
	FTopLevelAssetPath GetAssetPath() const;
	bool IsValid() const;
	bool IsNull() const;
	bool IsAsset() const;
	void Reset();
	UObject* ResolveObject() const;
	bool operator==(const FSoftObjectPath&) const;
	friend uint32 GetTypeHash(const FSoftObjectPath&) { return 0; }
#include "more/FSoftObjectPath.inl"
};

struct FSoftClassPath : public FSoftObjectPath
{
	using FSoftObjectPath::FSoftObjectPath;
	FSoftClassPath() = default;
	FSoftClassPath(const UClass* Class);
	template<typename T> UClass* TryLoadClass() const;
	UClass* ResolveClass() const;
#include "more/FSoftClassPath.inl"
};
