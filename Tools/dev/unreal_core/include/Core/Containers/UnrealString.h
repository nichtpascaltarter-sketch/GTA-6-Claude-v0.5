#pragma once

#include "Containers/Array.h"
#include "Containers/StringView.h"
#include "Containers/StringConv.h"
#include "Misc/CString.h"
#include "Misc/VarArgs.h"
#include "Templates/TypeHash.h"

struct FStringFormatArg;
typedef TArray<FStringFormatArg> FStringFormatOrderedArguments;
typedef TMap<FString, FStringFormatArg> FStringFormatNamedArguments;

namespace UnrealStandIn
{
	template<typename T> concept CCharacter = std::is_same_v<T, TCHAR> || std::is_same_v<T, ANSICHAR> || std::is_same_v<T, UTF8CHAR>
		|| std::is_same_v<T, UCS2CHAR> || std::is_same_v<T, UTF32CHAR>;
	template<typename T> concept CTextRange = !std::is_pointer_v<std::decay_t<T>> && requires(const T& Text) { FStringView(Text); };
}

class FString
{
public:
	typedef TCHAR ElementType;
	typedef TArray<TCHAR> DataType;
	typedef DataType::TIterator TIterator;
	typedef DataType::TConstIterator TConstIterator;

	FString() = default;
	FString(const FString&) = default;
	FString(FString&&) = default;
	FString(const FString& Other, int32 ExtraSlack);
	template<UnrealStandIn::CCharacter CharType> FString(const CharType* Text);
	FString(std::nullptr_t);
	template<UnrealStandIn::CTextRange Range> requires (!std::is_same_v<std::decay_t<Range>, FString>) explicit FString(Range&& Text);
	FString& operator=(const FString&) = default;
	FString& operator=(FString&&) = default;
	FString& operator=(const TCHAR* Text);
	template<UnrealStandIn::CTextRange Range> requires (!std::is_same_v<std::decay_t<Range>, FString>) FString& operator=(Range&& Text);

	const TCHAR* operator*() const;
	TCHAR& operator[](int32 Index);
	const TCHAR& operator[](int32 Index) const;
	template<UnrealStandIn::CTextRange Range> FString& operator+=(const Range& Text);
	template<UnrealStandIn::CCharacter CharType> FString& operator+=(const CharType* Text);
	template<UnrealStandIn::CCharacter CharType> FString& operator+=(CharType Char);
	FString& operator/=(const TCHAR* Text);
	template<UnrealStandIn::CTextRange Range> FString& operator/=(const Range& Text);

	friend FString operator+(const FString& A, const FString& B) { return A; }
	friend FString operator+(const FString& A, const TCHAR* B) { return A; }
	friend FString operator+(const TCHAR* A, const FString& B) { return B; }
	friend FString operator+(const FString& A, FStringView B) { return A; }
	friend FString operator+(FStringView A, const FString& B) { return B; }
	template<UnrealStandIn::CCharacter CharType> friend FString operator+(const FString& A, CharType B) { return A; }
	template<UnrealStandIn::CCharacter CharType> friend FString operator+(CharType A, const FString& B) { return B; }
	friend FString operator/(const FString& A, const TCHAR* B) { return A; }
	friend FString operator/(const FString& A, const FString& B) { return A; }
	friend FString operator/(const TCHAR* A, const FString& B) { return B; }
	friend bool operator==(const FString& A, const FString& B) { return true; }
	template<UnrealStandIn::CCharacter CharType> friend bool operator==(const FString& A, const CharType* B) { return true; }
	friend bool operator<(const FString& A, const FString& B) { return true; }
	friend bool operator<=(const FString& A, const FString& B) { return true; }
	friend bool operator>(const FString& A, const FString& B) { return true; }
	friend bool operator>=(const FString& A, const FString& B) { return true; }
	template<UnrealStandIn::CCharacter CharType> friend bool operator<(const FString& A, const CharType* B) { return true; }
	template<UnrealStandIn::CCharacter CharType> friend bool operator>(const FString& A, const CharType* B) { return true; }
	friend uint32 GetTypeHash(const FString&) { return 0; }

	// Printf takes a text literal; an FString among the arguments needs an asterisk.
	template<typename... Args> static FString Printf(UnrealStandIn::TFormat<std::type_identity_t<Args>...> Format, Args... Arguments);
	template<typename... Args> FString& Appendf(UnrealStandIn::TFormat<std::type_identity_t<Args>...> Format, Args... Arguments);
	static FString Format(const TCHAR* Format, const FStringFormatNamedArguments& Arguments);
	static FString Format(const TCHAR* Format, const FStringFormatOrderedArguments& Arguments);

	template<typename Range> static FString Join(const Range& Items, const TCHAR* Separator);
	template<typename Range, typename Projection> static FString JoinBy(const Range& Items, const TCHAR* Separator, Projection Proj);
	static FString FromInt(int32 Number);
	static FString SanitizeFloat(double Number, int32 MinFractionalDigits = 1);

	int32 Len() const;
	bool IsEmpty() const;
	bool IsNumeric() const;
	bool IsValidIndex(int32 Index) const;
	void Empty();
	void Empty(int32 Slack);
	void Reset(int32 NewReservedSize = 0);
	void Reserve(int32 Characters);
	DataType& GetCharArray();
	const DataType& GetCharArray() const;

	template<UnrealStandIn::CTextRange Range> FString& Append(const Range& Text);
	template<UnrealStandIn::CCharacter CharType> FString& Append(const CharType* Text);
	template<UnrealStandIn::CCharacter CharType> FString& Append(const CharType* Text, int32 Count);
	FString& AppendChar(TCHAR Char);
	void AppendInt(int32 Number);
	void InsertAt(int32 Index, TCHAR Char);
	void InsertAt(int32 Index, const FString& Text);
	void RemoveAt(int32 Index, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	template<std::integral Number> void RemoveAt(int32 Index, Number Count, EAllowShrinking AllowShrinking = EAllowShrinking::Default);

	bool Equals(const FString& Other, ESearchCase::Type Case = ESearchCase::CaseSensitive) const;
	int32 Compare(const FString& Other, ESearchCase::Type Case = ESearchCase::CaseSensitive) const;
	bool Contains(FStringView Text, ESearchCase::Type Case = ESearchCase::IgnoreCase, ESearchDir::Type Dir = ESearchDir::FromStart) const;
	int32 Find(FStringView Text, ESearchCase::Type Case = ESearchCase::IgnoreCase, ESearchDir::Type Dir = ESearchDir::FromStart, int32 Start = INDEX_NONE) const;
	bool FindChar(TCHAR Char, int32& OutIndex) const;
	bool FindLastChar(TCHAR Char, int32& OutIndex) const;
	bool StartsWith(FStringView Prefix, ESearchCase::Type Case = ESearchCase::IgnoreCase) const;
	bool EndsWith(FStringView Suffix, ESearchCase::Type Case = ESearchCase::IgnoreCase) const;
	bool RemoveFromStart(FStringView Prefix, ESearchCase::Type Case = ESearchCase::IgnoreCase);
	bool RemoveFromEnd(FStringView Suffix, ESearchCase::Type Case = ESearchCase::IgnoreCase);
	bool MatchesWildcard(FStringView Wildcard, ESearchCase::Type Case = ESearchCase::IgnoreCase) const;
	bool Split(const FString& Separator, FString* Left, FString* Right) const;
	bool Split(const FString& Separator, FString* Left, FString* Right, ESearchCase::Type Case, ESearchDir::Type Dir = ESearchDir::FromStart) const;
	int32 ParseIntoArray(TArray<FString>& OutArray, const TCHAR* Separator, bool bCullEmpty = true) const;
	int32 ParseIntoArray(TArray<FString>& OutArray, const TCHAR* const* Separators, int32 NumSeparators, bool bCullEmpty = true) const;
	int32 ParseIntoArrayWS(TArray<FString>& OutArray, const TCHAR* ExtraSeparator = nullptr, bool bCullEmpty = true) const;
	int32 ParseIntoArrayLines(TArray<FString>& OutArray, bool bCullEmpty = true) const;

	FString Left(int32 Count) const;
	FString LeftChop(int32 Count) const;
	FString Right(int32 Count) const;
	FString RightChop(int32 Count) const;
	FString Mid(int32 Start) const;
	FString Mid(int32 Start, int32 Count) const;
	void LeftInline(int32 Count, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	void LeftChopInline(int32 Count, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	void RightInline(int32 Count, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	void RightChopInline(int32 Count, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	void MidInline(int32 Start, int32 Count = 0x7fffffff, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	FString Replace(const TCHAR* From, const TCHAR* To, ESearchCase::Type Case = ESearchCase::IgnoreCase) const;
	int32 ReplaceInline(const TCHAR* From, const TCHAR* To, ESearchCase::Type Case = ESearchCase::IgnoreCase);
	void ReplaceCharInline(TCHAR From, TCHAR To, ESearchCase::Type Case = ESearchCase::IgnoreCase);
	FString TrimStart() const;
	FString TrimEnd() const;
	FString TrimStartAndEnd() const;
	FString TrimQuotes(bool* bQuotesRemoved = nullptr) const;
	FString ToUpper() const;
	FString ToLower() const;
	FString Reverse() const;

	TCHAR* begin();
	const TCHAR* begin() const;
	TCHAR* end();
	const TCHAR* end() const;

#include "more/FString.inl"
};

struct FStringFormatArg
{
	FStringFormatArg(int32 Value);
	FStringFormatArg(uint32 Value);
	FStringFormatArg(int64 Value);
	FStringFormatArg(uint64 Value);
	FStringFormatArg(float Value);
	FStringFormatArg(double Value);
	FStringFormatArg(FString Value);
	FStringFormatArg(FStringView Value);
	FStringFormatArg(const TCHAR* Value);
	FStringFormatArg(const ANSICHAR* Value);
};

FArchive& operator<<(FArchive& Ar, FString& Text);
template<typename T> requires (std::is_arithmetic_v<T>) FString LexToString(T Value);
FString LexToString(const FString& Text);
FString LexToString(const TCHAR* Text);
template<typename T> requires (std::is_arithmetic_v<T>) void LexFromString(T& OutValue, const TCHAR* Text);
void LexFromString(FString& OutValue, const TCHAR* Text);
template<typename T> bool LexTryParseString(T& OutValue, const TCHAR* Text);
template<typename T> FString LexToSanitizedString(const T& Value);
FString BytesToString(const uint8* In, int32 Count);
FString BytesToHex(const uint8* In, int32 Count);
int32 StringToBytes(const FString& Text, uint8* Out, int32 MaxSize);
template<typename CharType, SIZE_T N> SIZE_T GetNum(const CharType (&Text)[N]);
int32 GetNum(const FString& Text);
const TCHAR* GetData(const FString& Text);
