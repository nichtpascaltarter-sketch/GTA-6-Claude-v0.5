#pragma once

#include "Containers/UnrealString.h"
#include "UObject/NameTypes.h"

template<typename CharType> class TStringBuilderBase
{
public:
	const CharType* ToString() const;
	const CharType* operator*() const;
	TStringView<CharType> ToView() const;
	const CharType* GetData() const;
	int32 Len() const;
	void Reset();
	TStringBuilderBase& AppendChar(CharType Char);
	TStringBuilderBase& Append(TStringView<CharType> Text);
	TStringBuilderBase& Append(const CharType* Text, int32 Length);
	template<typename... Args> TStringBuilderBase& Appendf(UnrealStandIn::TFormat<std::type_identity_t<Args>...> Format, Args... Arguments);
	void RemoveSuffix(int32 Count);

#include "more/TStringBuilderBase.inl"
};
template<typename CharType, int32 BufferSize> class TStringBuilderWithBuffer : public TStringBuilderBase<CharType> {};

template<typename CharType> TStringBuilderBase<CharType>& operator<<(TStringBuilderBase<CharType>& Builder, std::type_identity_t<TStringView<CharType>> Text);
template<typename CharType> TStringBuilderBase<CharType>& operator<<(TStringBuilderBase<CharType>& Builder, CharType Char);
template<typename CharType> TStringBuilderBase<CharType>& operator<<(TStringBuilderBase<CharType>& Builder, int32 Number);
template<typename CharType> TStringBuilderBase<CharType>& operator<<(TStringBuilderBase<CharType>& Builder, int64 Number);
template<typename CharType> TStringBuilderBase<CharType>& operator<<(TStringBuilderBase<CharType>& Builder, uint32 Number);
template<typename CharType> TStringBuilderBase<CharType>& operator<<(TStringBuilderBase<CharType>& Builder, const FName& Name);
#define WriteToString UnrealWriteToString
template<int32 BufferSize, typename... Args> TStringBuilder<BufferSize> UnrealWriteToString(Args&&... Arguments);
