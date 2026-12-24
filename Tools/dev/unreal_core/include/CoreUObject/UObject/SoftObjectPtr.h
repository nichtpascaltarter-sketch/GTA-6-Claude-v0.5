#pragma once

#include "Templates/SubclassOf.h"
#include "UObject/ObjectPtr.h"
#include "UObject/SoftObjectPath.h"

template<class T = UObject> struct TSoftObjectPtr
{
	typedef T ElementType;
	TSoftObjectPtr() = default;
	TSoftObjectPtr(std::nullptr_t);
	template<class U> requires std::convertible_to<U*, T*> TSoftObjectPtr(const U* Object);
	template<class U> requires std::convertible_to<U*, T*> TSoftObjectPtr(const TObjectPtr<U>& Object);
	template<class U> requires std::convertible_to<U*, T*> TSoftObjectPtr(const TSoftObjectPtr<U>& Other);
	explicit TSoftObjectPtr(FSoftObjectPath Path);
	TSoftObjectPtr& operator=(FSoftObjectPath Path);
	T* Get() const;
	T* LoadSynchronous() const;
	const FSoftObjectPath& ToSoftObjectPath() const;
	FString ToString() const;
	FString GetAssetName() const;
	FString GetLongPackageName() const;
	bool IsValid() const;
	bool IsNull() const;
	bool IsPending() const;
	void Reset();
	T& operator*() const;
	T* operator->() const;
	explicit operator bool() const;
	bool operator==(std::nullptr_t) const;
	template<class U> bool operator==(const TSoftObjectPtr<U>& Other) const;
	template<class U> requires std::is_class_v<U> bool operator==(const U* Object) const;
	friend uint32 GetTypeHash(const TSoftObjectPtr&) { return 0; }
};

template<class T = UObject> class TSoftClassPtr
{
public:
	TSoftClassPtr() = default;
	TSoftClassPtr(std::nullptr_t);
	TSoftClassPtr(const UClass* Class);
	template<class U> requires std::convertible_to<U*, T*> TSoftClassPtr(const TSoftClassPtr<U>& Other);
	explicit TSoftClassPtr(const FSoftObjectPath& Path);
	UClass* Get() const;
	UClass* LoadSynchronous() const;
	const FSoftObjectPath& ToSoftObjectPath() const;
	FString ToString() const;
	FString GetAssetName() const;
	FString GetLongPackageName() const;
	bool IsValid() const;
	bool IsNull() const;
	bool IsPending() const;
	void Reset();
	explicit operator bool() const;
	bool operator==(const TSoftClassPtr&) const;
	friend uint32 GetTypeHash(const TSoftClassPtr&) { return 0; }
};
