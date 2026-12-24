#pragma once

#include "Templates/Casts.h"
#include "Templates/SubclassOf.h"
#include "UObject/ObjectPtr.h"
#include "UObject/PrimaryAssetId.h"
#include "UObject/UObjectBaseUtility.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/WeakObjectPtr.h"

class UWorld;
class UFunction;

class UObject : public UObjectBaseUtility
{
public:
	typedef UObject ThisClass;
	static UClass* StaticClass();
	static const TCHAR* StaticConfigName();
	UObject();
	UObject(const FObjectInitializer& ObjectInitializer);
	UObject(const UObject&) = delete;
	UObject& operator=(const UObject&) = delete;

	template<class T> T* CreateDefaultSubobject(FName Name, bool bTransient = false);
	template<class T, class ClassByDefault> T* CreateDefaultSubobject(FName Name, bool bTransient = false);
	template<class T> T* CreateEditorOnlyDefaultSubobject(FName Name, bool bTransient = false);
	template<class T> T* CreateOptionalDefaultSubobject(FName Name, bool bTransient = false);
	virtual UWorld* GetWorld() const;
	template<class T> bool Implements() const;
	virtual bool Modify(bool bAlwaysMarkDirty = true);
	virtual void ProcessEvent(UFunction* Function, void* Parameters);
	UFunction* FindFunction(FName Name) const;
	UFunction* FindFunctionChecked(FName Name) const;
	UObject* GetArchetype() const;
	virtual FPrimaryAssetId GetPrimaryAssetId() const;
	virtual bool IsNameStableForNetworking() const;
	virtual bool IsSupportedForNetworking() const;
	virtual FString GetDesc();

#include "more/UObject.inl"
};

// These classes are UObjects themselves, so they come after it.
#include "UObject/Class.h"
