#pragma once

#include "CoreTypes.h"

namespace ESearchCase
{
	enum Type { CaseSensitive, IgnoreCase };
}
namespace ESearchDir
{
	enum Type { FromStart, FromEnd };
}

template<typename CharType> struct TCString
{
	static int32 Strlen(const CharType* Text);
	static int32 Strcmp(const CharType* A, const CharType* B);
	static int32 Stricmp(const CharType* A, const CharType* B);
	static int32 Strncmp(const CharType* A, const CharType* B, SIZE_T Count);
	static int32 Strnicmp(const CharType* A, const CharType* B, SIZE_T Count);
	static const CharType* Strstr(const CharType* Text, const CharType* Find);
	static const CharType* Stristr(const CharType* Text, const CharType* Find);
	static const CharType* Strchr(const CharType* Text, CharType Find);
	static CharType* Strcpy(CharType* Out, SIZE_T Size, const CharType* Text);
	static CharType* Strncpy(CharType* Out, const CharType* Text, SIZE_T Size);
	static CharType* Strcat(CharType* Out, SIZE_T Size, const CharType* Text);
	static bool IsNumeric(const CharType* Text);
	static bool ToBool(const CharType* Text);
	static int32 Atoi(const CharType* Text);
	static int64 Atoi64(const CharType* Text);
	static float Atof(const CharType* Text);
	static double Atod(const CharType* Text);

#include "more/TCString.inl"
};
typedef TCString<TCHAR> FCString;
typedef TCString<ANSICHAR> FCStringAnsi;
typedef TCString<WIDECHAR> FCStringWide;
typedef TCString<UTF8CHAR> FCStringUtf8;

template<typename CharType> struct TChar
{
	static CharType ToUpper(CharType Char);
	static CharType ToLower(CharType Char);
	static bool IsUpper(CharType Char);
	static bool IsLower(CharType Char);
	static bool IsAlpha(CharType Char);
	static bool IsAlnum(CharType Char);
	static bool IsDigit(CharType Char);
	static bool IsHexDigit(CharType Char);
	static bool IsWhitespace(CharType Char);
	static bool IsPunct(CharType Char);
	static bool IsLinebreak(CharType Char);
	static int32 ConvertCharDigitToInt(CharType Char);
};
typedef TChar<TCHAR> FChar;
typedef TChar<ANSICHAR> FCharAnsi;
