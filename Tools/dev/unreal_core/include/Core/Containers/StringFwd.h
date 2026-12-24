#pragma once

#include "Containers/ContainersFwd.h"

template<typename CharType> class TStringView;
template<typename CharType> class TStringBuilderBase;
template<typename CharType, int32 BufferSize> class TStringBuilderWithBuffer;
typedef TStringView<TCHAR> FStringView;
typedef TStringView<ANSICHAR> FAnsiStringView;
typedef TStringView<WIDECHAR> FWideStringView;
typedef TStringView<UTF8CHAR> FUtf8StringView;
typedef TStringBuilderBase<TCHAR> FStringBuilderBase;
typedef TStringBuilderBase<WIDECHAR> FWideStringBuilderBase;
typedef TStringBuilderBase<ANSICHAR> FAnsiStringBuilderBase;
typedef TStringBuilderBase<UTF8CHAR> FUtf8StringBuilderBase;
template<int32 BufferSize> using TStringBuilder = TStringBuilderWithBuffer<TCHAR, BufferSize>;
template<int32 BufferSize> using TAnsiStringBuilder = TStringBuilderWithBuffer<ANSICHAR, BufferSize>;
template<int32 BufferSize> using TUtf8StringBuilder = TStringBuilderWithBuffer<UTF8CHAR, BufferSize>;
class FAnsiString;
class FUtf8String;
