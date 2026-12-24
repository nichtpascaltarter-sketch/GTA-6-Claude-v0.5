#pragma once

#include "UObject/PrimaryAssetId.h"
#include "UObject/UObjectBaseUtility.h"

class FProperty;
class FObjectInitializer;
struct FGuid;
class UField;
class UStruct;
class UClass;
class UEnum;
class UScriptStruct;
class UFunction;

// The classes themselves need the whole UObject.
#include "UObject/Object.h"

class UField : public UObject
{
public:
	typedef UObject Super;
	typedef UField ThisClass;
	static UClass* StaticClass();
#include "more/UField.inl"
};

class UStruct : public UField
{
public:
	typedef UField Super;
	typedef UStruct ThisClass;
	static UClass* StaticClass();
	UStruct* GetSuperStruct() const;
	bool IsChildOf(const UStruct* Base) const;
	template<class T> bool IsChildOf() const;
	FProperty* FindPropertyByName(FName Name) const;
#include "more/UStruct.inl"
};

class UClass : public UStruct
{
public:
	typedef UStruct Super;
	typedef UClass ThisClass;
	static UClass* StaticClass();
	UObject* GetDefaultObject(bool bCreateIfNeeded = true) const;
	template<class T> T* GetDefaultObject() const;
	UClass* GetSuperClass() const;
	bool HasAnyClassFlags(EClassFlags Flags) const;
	bool HasAllClassFlags(EClassFlags Flags) const;
	bool ImplementsInterface(const UClass* Interface) const;
#include "more/UClass.inl"
};

class UScriptStruct : public UStruct
{
public:
	typedef UStruct Super;
	typedef UScriptStruct ThisClass;
	static UClass* StaticClass();
#include "more/UScriptStruct.inl"
};

class UFunction : public UStruct
{
public:
	typedef UStruct Super;
	typedef UFunction ThisClass;
	static UClass* StaticClass();
#include "more/UFunction.inl"
};

class UEnum : public UField
{
public:
	typedef UField Super;
	typedef UEnum ThisClass;
	static UClass* StaticClass();
	int32 NumEnums() const;
	int64 GetMaxEnumValue() const;
	bool IsValidEnumValue(int64 Value) const;
	int64 GetValueByIndex(int32 Index) const;
	int64 GetValueByNameString(const FString& Name) const;
	int32 GetIndexByValue(int64 Value) const;
	FName GetNameByIndex(int32 Index) const;
	FName GetNameByValue(int64 Value) const;
	FString GetNameStringByIndex(int32 Index) const;
	FString GetNameStringByValue(int64 Value) const;
	FText GetDisplayNameTextByIndex(int32 Index) const;
	FText GetDisplayNameTextByValue(int64 Value) const;
	template<typename Enum> requires std::is_enum_v<Enum> static FString GetValueAsString(Enum Value);
	template<typename Enum> static FString GetValueAsString(TEnumAsByte<Enum> Value);
	template<typename Enum> requires std::is_enum_v<Enum> static FName GetValueAsName(Enum Value);
	template<typename Enum> requires std::is_enum_v<Enum> static FText GetDisplayValueAsText(Enum Value);
	template<typename Enum> static FText GetDisplayValueAsText(TEnumAsByte<Enum> Value);
#include "more/UEnum.inl"
};

template<typename Enum> requires std::is_enum_v<Enum> UEnum* StaticEnum();
template<typename Struct> UScriptStruct* StaticStruct();
template<typename Class> UClass* StaticClass();

template<class Struct> struct TStructOpsTypeTraitsBase2 {};
template<class Struct> struct TStructOpsTypeTraits : TStructOpsTypeTraitsBase2<Struct> {};
template<class Struct> struct TBaseStructure { static UScriptStruct* Get(); };
