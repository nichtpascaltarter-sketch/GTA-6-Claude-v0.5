#pragma once

#include "UObject/UObjectBase.h"

class UObjectBaseUtility : public UObjectBase
{
public:
	FString GetName() const;
	void GetName(FString& Out) const;
	FString GetPathName(const UObject* StopOuter = nullptr) const;
	void GetPathName(const UObject* StopOuter, FString& Out) const;
	UPackage* GetPackage() const;
	UPackage* GetOutermost() const;
	UObject* GetOutermostObject() const;
	template<typename T> T* GetTypedOuter() const;
	UObject* GetTypedOuter(UClass* Target) const;
	template<class T> bool IsA() const;
	bool IsA(const UClass* Class) const;
	bool HasAnyFlags(EObjectFlags Flags) const;
	bool HasAllFlags(EObjectFlags Flags) const;
	void SetFlags(EObjectFlags Flags);
	void ClearFlags(EObjectFlags Flags);
	bool IsTemplate(EObjectFlags Flags = EObjectFlags(RF_ArchetypeObject | RF_ClassDefaultObject)) const;
	bool IsDefaultSubobject() const;
	bool IsUnreachable() const;
	bool IsRooted() const;
	void AddToRoot();
	void RemoveFromRoot();
	bool MarkPackageDirty() const;

#include "more/UObjectBaseUtility.inl"
};
