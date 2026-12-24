#pragma once

#include "UObject/ObjectMacros.h"
#include "UObject/ObjectPtr.h"
#include "UObject/UObjectBaseUtility.h"
#include "UObject/TopLevelAssetPath.h"

class UObject;
class UClass;
class UPackage;
class UPackageMap;
class FLinkerInstancingContext;
struct FObjectInstancingGraph;

enum class EFindObjectFlags : uint32 { None = 0, ExactClass = 1 << 0 };
ENUM_CLASS_FLAGS(EFindObjectFlags);

namespace UnrealStandIn
{
	template<class T> constexpr void NeedsObjectClass()
	{
		static_assert(sizeof(T) > 0, "the class is only declared here: include its header");
		static_assert(std::is_base_of_v<UObjectBase, T>, "this needs a class that comes from UObject");
	}
}

class FObjectInitializer
{
public:
	FObjectInitializer();
	template<class T> T* CreateDefaultSubobject(UObject* Outer, FName Name, bool bTransient = false) const;
	template<class T, class ClassByDefault> T* CreateDefaultSubobject(UObject* Outer, FName Name, bool bTransient = false) const;
	template<class T> const FObjectInitializer& SetDefaultSubobjectClass(FName Name) const;
	const FObjectInitializer& SetDefaultSubobjectClass(FName Name, const UClass* Class) const;
	const FObjectInitializer& DoNotCreateDefaultSubobject(FName Name) const;
	UObject* GetObj() const;
	UClass* GetClass() const;
	UObject* GetArchetype() const;
	static FObjectInitializer& Get();
#include "more/FObjectInitializer.inl"
};

UPackage* GetTransientPackage();

template<class T> [[nodiscard]] T* NewObject(UObject* Outer = nullptr) { UnrealStandIn::NeedsObjectClass<T>(); return nullptr; }
template<class T> [[nodiscard]] T* NewObject(UObject* Outer, FName Name, EObjectFlags Flags = RF_NoFlags, UObject* Template = nullptr,
	bool bCopyTransients = false, FObjectInstancingGraph* Graph = nullptr, UPackage* ExternalPackage = nullptr)
{ UnrealStandIn::NeedsObjectClass<T>(); return nullptr; }
template<class T> [[nodiscard]] T* NewObject(UObject* Outer, const UClass* Class, FName Name = NAME_None, EObjectFlags Flags = RF_NoFlags,
	UObject* Template = nullptr, bool bCopyTransients = false, FObjectInstancingGraph* Graph = nullptr, UPackage* ExternalPackage = nullptr)
{ UnrealStandIn::NeedsObjectClass<T>(); return nullptr; }
template<class T> T* DuplicateObject(const T* Source, UObject* Outer, FName Name = NAME_None);
template<class T> T* DuplicateObject(const TObjectPtr<T>& Source, UObject* Outer, FName Name = NAME_None);

template<class T> const T* GetDefault() { UnrealStandIn::NeedsObjectClass<T>(); return nullptr; }
template<class T> const T* GetDefault(const UClass* Class);
template<class T> T* GetMutableDefault() { UnrealStandIn::NeedsObjectClass<T>(); return nullptr; }
template<class T> T* GetMutableDefault(UClass* Class);

template<class T> T* LoadObject(UObject* Outer, FStringView Name, FStringView Filename = FStringView(), uint32 LoadFlags = LOAD_None,
	UPackageMap* Sandbox = nullptr, const FLinkerInstancingContext* Context = nullptr)
{ UnrealStandIn::NeedsObjectClass<T>(); return nullptr; }
template<class T> UClass* LoadClass(UObject* Outer, FStringView Name, FStringView Filename = FStringView(), uint32 LoadFlags = LOAD_None,
	UPackageMap* Sandbox = nullptr)
{ UnrealStandIn::NeedsObjectClass<T>(); return nullptr; }
UObject* StaticLoadObject(UClass* Class, UObject* Outer, FStringView Name, FStringView Filename = FStringView(), uint32 LoadFlags = LOAD_None,
	UPackageMap* Sandbox = nullptr, bool bAllowObjectReconciliation = true, const FLinkerInstancingContext* Context = nullptr);
UClass* StaticLoadClass(UClass* BaseClass, UObject* Outer, FStringView Name, FStringView Filename = FStringView(), uint32 LoadFlags = LOAD_None,
	UPackageMap* Sandbox = nullptr);
template<class T> T* FindObject(UObject* Outer, FStringView Name, EFindObjectFlags Flags = EFindObjectFlags::None)
{ UnrealStandIn::NeedsObjectClass<T>(); return nullptr; }
template<class T> T* FindObjectChecked(UObject* Outer, FStringView Name, EFindObjectFlags Flags = EFindObjectFlags::None)
{ UnrealStandIn::NeedsObjectClass<T>(); return nullptr; }

bool IsValid(const UObject* Object);
template<typename T> bool IsValid(const TObjectPtr<T>& Object);
FString GetNameSafe(const UObjectBaseUtility* Object);
FString GetPathNameSafe(const UObjectBaseUtility* Object);
FString GetFullNameSafe(const UObjectBaseUtility* Object);
FName MakeUniqueObjectName(UObject* Outer, const UClass* Class, FName BaseName = NAME_None);
void CollectGarbage(EObjectFlags KeepFlags, bool bPerformFullPurge = true);
bool TryCollectGarbage(EObjectFlags KeepFlags, bool bPerformFullPurge = true);
UPackage* CreatePackage(const TCHAR* Name);
UPackage* LoadPackage(UPackage* Outer, const TCHAR* Name, uint32 LoadFlags);
