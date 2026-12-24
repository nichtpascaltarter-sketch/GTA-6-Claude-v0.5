#pragma once

#include "Containers/UnrealString.h"

enum EFindName { FNAME_Find, FNAME_Add };
enum class ENameCase : uint8 { CaseSensitive, IgnoreCase };
enum class EName : uint32 { None = 0 };
constexpr EName NAME_None = EName::None;
enum { NAME_SIZE = 1024, NAME_NO_NUMBER_INTERNAL = 0, NAME_NO_NUMBER = -1 };
struct FNameEntryId { bool IsNone() const; explicit operator bool() const; bool operator==(FNameEntryId) const; uint32 ToUnstableInt() const; };
struct FMinimalName;
struct FScriptName;
struct FMemoryImageName;
class FNameEntry;

class FName
{
public:
	FName() = default;
	FName(EName Name);
	FName(EName Name, int32 Number);
	explicit FName(ENoInit);
	FName(const WIDECHAR* Name);
	FName(const ANSICHAR* Name);
	FName(const UTF8CHAR* Name);
	FName(const WIDECHAR* Name, EFindName Find);
	FName(const ANSICHAR* Name, EFindName Find);
	FName(const WIDECHAR* Name, int32 Number);
	FName(FName Other, int32 Number);
	explicit FName(FStringView Name, EFindName Find = FNAME_Add);
	explicit FName(FAnsiStringView Name, EFindName Find = FNAME_Add);
	FName(FStringView Name, int32 Number);

	FString ToString() const;
	void ToString(FString& Out) const;
	void AppendString(FString& Out) const;
	bool IsNone() const;
	bool IsValid() const;
	int32 GetNumber() const;
	void SetNumber(int32 Number);
	FString GetPlainNameString() const;
	int32 Compare(const FName& Other) const;
	bool IsEqual(const FName& Other, ENameCase Case = ENameCase::IgnoreCase, bool bCompareNumber = true) const;
	bool LexicalLess(const FName& Other) const;
	bool FastLess(const FName& Other) const;
	bool operator==(const FName& Other) const;
	bool operator==(EName Other) const;
	bool operator==(const WIDECHAR* Other) const;
	bool operator==(const ANSICHAR* Other) const;
	friend uint32 GetTypeHash(FName) { return 0; }

#include "more/FName.inl"
};

struct FNameLexicalLess { bool operator()(const FName& A, const FName& B) const; };
struct FNameFastLess { bool operator()(const FName& A, const FName& B) const; };
FString LexToString(const FName& Name);
FArchive& operator<<(FArchive& Ar, FName& Name);
