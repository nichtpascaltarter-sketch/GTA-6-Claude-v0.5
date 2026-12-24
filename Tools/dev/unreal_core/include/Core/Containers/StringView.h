#pragma once

#include "Containers/StringFwd.h"
#include "Misc/CString.h"

template<typename CharType> class TStringView
{
public:
	typedef CharType ElementType;

	constexpr TStringView() = default;
	constexpr TStringView(const CharType* Text);
	constexpr TStringView(const CharType* Text, int32 Length);
	template<typename Range> requires (!std::is_pointer_v<std::decay_t<Range>> && !std::is_array_v<std::remove_reference_t<Range>>
		&& requires(const Range& Source) { { *Source } -> std::convertible_to<const CharType*>; Source.Len(); })
	TStringView(const Range& Text);
	template<int32 N> TStringView(const TStringBuilderWithBuffer<CharType, N>& Builder);

	const CharType* GetData() const;
	int32 Len() const;
	bool IsEmpty() const;
	bool IsValidIndex(int32 Index) const;
	const CharType& operator[](int32 Index) const;
	TStringView Left(int32 Count) const;
	TStringView LeftChop(int32 Count) const;
	TStringView Right(int32 Count) const;
	TStringView RightChop(int32 Count) const;
	TStringView Mid(int32 Position, int32 Count = 0x7fffffff) const;
	TStringView SubStr(int32 Position, int32 Count) const;
	TStringView TrimStartAndEnd() const;
	TStringView TrimStart() const;
	TStringView TrimEnd() const;
	void RemovePrefix(int32 Count);
	void RemoveSuffix(int32 Count);
	bool Equals(TStringView Other, ESearchCase::Type Case = ESearchCase::CaseSensitive) const;
	int32 Compare(TStringView Other, ESearchCase::Type Case = ESearchCase::CaseSensitive) const;
	bool StartsWith(TStringView Prefix, ESearchCase::Type Case = ESearchCase::IgnoreCase) const;
	bool StartsWith(CharType Prefix) const;
	bool EndsWith(TStringView Suffix, ESearchCase::Type Case = ESearchCase::IgnoreCase) const;
	bool EndsWith(CharType Suffix) const;
	bool Contains(TStringView Search, ESearchCase::Type Case = ESearchCase::IgnoreCase) const;
	int32 Find(TStringView Search, int32 Start = 0, ESearchCase::Type Case = ESearchCase::CaseSensitive) const;
	bool FindChar(CharType Search, int32& OutIndex) const;
	bool FindLastChar(CharType Search, int32& OutIndex) const;
	const CharType* begin() const;
	const CharType* end() const;
	friend bool operator==(TStringView A, TStringView B) { return true; }
	friend bool operator==(TStringView A, const CharType* B) { return true; }
	friend bool operator<(TStringView A, TStringView B) { return true; }
	friend uint32 GetTypeHash(TStringView) { return 0; }

#include "more/TStringView.inl"
};

constexpr FStringView operator""_SV(const TCHAR* Text, size_t Length) { return FStringView(); }
constexpr FStringView operator""_PrivateSV(const TCHAR* Text, size_t Length) { return FStringView(); }
#define TEXTVIEW(Text) FStringView(TEXT(Text))
