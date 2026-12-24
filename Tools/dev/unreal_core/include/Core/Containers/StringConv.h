#pragma once

#include "CoreTypes.h"

// The results live until the end of the statement, as in the engine: they are pointers, not strings.
namespace UnrealStandIn
{
	const ANSICHAR* Narrow(const TCHAR* Text);
	const TCHAR* Wide(const ANSICHAR* Text);
	const TCHAR* Wide(const UTF8CHAR* Text);
}
#define TCHAR_TO_ANSI(Text) (const_cast<ANSICHAR*>(::UnrealStandIn::Narrow(Text)))
#define TCHAR_TO_UTF8(Text) (const_cast<ANSICHAR*>(::UnrealStandIn::Narrow(Text)))
#define ANSI_TO_TCHAR(Text) (const_cast<TCHAR*>(::UnrealStandIn::Wide(Text)))
#define UTF8_TO_TCHAR(Text) (const_cast<TCHAR*>(::UnrealStandIn::Wide(Text)))
#define TCHAR_TO_WCHAR(Text) ((const wchar_t*)(Text))
#define WCHAR_TO_TCHAR(Text) ((const TCHAR*)(Text))
#define StringCast UnrealStringCast

template<typename To, typename From> struct TStringConversionResult
{
	const To* Get() const;
	int32 Length() const;
};
template<typename To, typename From> TStringConversionResult<To, From> UnrealStringCast(const From* Text);
template<typename To, typename From> TStringConversionResult<To, From> UnrealStringCast(const From* Text, int32 Length);

struct FTCHARToUTF8
{
	explicit FTCHARToUTF8(const TCHAR* Text);
	FTCHARToUTF8(const TCHAR* Text, int32 Length);
	const ANSICHAR* Get() const;
	int32 Length() const;
};
struct FUTF8ToTCHAR
{
	explicit FUTF8ToTCHAR(const ANSICHAR* Text);
	FUTF8ToTCHAR(const ANSICHAR* Text, int32 Length);
	const TCHAR* Get() const;
	int32 Length() const;
};
