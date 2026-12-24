#pragma once

#include "Containers/Map.h"
#include "Containers/UnrealString.h"
#include "Misc/EnumClassFlags.h"
#include "Misc/Optional.h"
#include "Templates/SharedPointer.h"
#include "UObject/NameTypes.h"

struct FDateTime;
struct FTimespan;
class FCulture;
class FText;
class FFormatArgumentValue;
typedef TSharedPtr<FCulture, ESPMode::ThreadSafe> FCulturePtr;
typedef TSharedRef<FCulture, ESPMode::ThreadSafe> FCultureRef;
typedef TMap<FString, FFormatArgumentValue> FFormatNamedArguments;
typedef TArray<FFormatArgumentValue> FFormatOrderedArguments;

class FTextKey
{
public:
	FTextKey() = default;
	FTextKey(const TCHAR* Text);
	FTextKey(const ANSICHAR* Text);
	FTextKey(const FString& Text);
	FTextKey(FStringView Text);
};

namespace ETextComparisonLevel
{
	enum Type { Default, Primary, Secondary, Tertiary, Quaternary, Quinary };
}
enum class ETextIdenticalModeFlags : uint8 { None = 0, DeepCompare = 1 << 0, LexicalCompareInvariants = 1 << 1 };
ENUM_CLASS_FLAGS(ETextIdenticalModeFlags);
enum class EStringTableLoadingPolicy : uint8 { Find, FindOrLoad, FindOrFullyLoad };
enum ERoundingMode : int { HalfToEven, HalfFromZero, HalfToZero, FromZero, ToZero, ToNegativeInfinity, ToPositiveInfinity };

struct FNumberFormattingOptions
{
	bool AlwaysSign = false;
	bool UseGrouping = true;
	ERoundingMode RoundingMode = HalfToEven;
	int32 MinimumIntegralDigits = 1;
	int32 MaximumIntegralDigits = 324;
	int32 MinimumFractionalDigits = 0;
	int32 MaximumFractionalDigits = 3;
	FNumberFormattingOptions();
	FNumberFormattingOptions& SetAlwaysSign(bool Value);
	FNumberFormattingOptions& SetUseGrouping(bool Value);
	FNumberFormattingOptions& SetRoundingMode(ERoundingMode Value);
	FNumberFormattingOptions& SetMinimumIntegralDigits(int32 Value);
	FNumberFormattingOptions& SetMaximumIntegralDigits(int32 Value);
	FNumberFormattingOptions& SetMinimumFractionalDigits(int32 Value);
	FNumberFormattingOptions& SetMaximumFractionalDigits(int32 Value);
	static const FNumberFormattingOptions& DefaultWithGrouping();
	static const FNumberFormattingOptions& DefaultNoGrouping();
};

class FTextFormat
{
public:
	FTextFormat();
	FTextFormat(const FText& Text);
	static FTextFormat FromString(const FString& Text);
	static FTextFormat FromString(FString&& Text);
	bool IsValid() const;
};

class FText
{
public:
	FText();
	FText(const FText&);
	FText(FText&&);
	FText& operator=(const FText&);
	FText& operator=(FText&&);

	static const FText& GetEmpty();
	static FText FromString(const FString& Text);
	static FText FromString(FString&& Text);
	static FText FromString(const TCHAR* Text);
	static FText FromStringView(FStringView Text);
	static FText FromName(const FName& Name);
	static FText FromStringTable(FName TableId, const FTextKey& Key, EStringTableLoadingPolicy Policy = EStringTableLoadingPolicy::FindOrLoad);
	static FText AsCultureInvariant(const FString& Text);
	static FText AsCultureInvariant(FString&& Text);
	static FText AsCultureInvariant(const TCHAR* Text);
	static FText AsCultureInvariant(FText Text);
	template<typename T> requires std::is_arithmetic_v<T>
	static FText AsNumber(T Value, const FNumberFormattingOptions* Options = nullptr, const FCulturePtr& Culture = nullptr);
	template<typename T> requires std::is_floating_point_v<T>
	static FText AsPercent(T Value, const FNumberFormattingOptions* Options = nullptr, const FCulturePtr& Culture = nullptr);
	static FText AsCurrencyBase(int64 Value, const FString& Currency, const FCulturePtr& Culture = nullptr, int32 ForceDecimalPlaces = -1);

	template<typename... Args> requires (sizeof...(Args) > 0 && (std::is_constructible_v<FFormatArgumentValue, Args> && ...))
	static FText Format(FTextFormat Format, Args... Arguments);
	static FText Format(FTextFormat Format, const FFormatNamedArguments& Arguments);
	static FText Format(FTextFormat Format, FFormatNamedArguments&& Arguments);
	static FText Format(FTextFormat Format, const FFormatOrderedArguments& Arguments);
	static FText Format(FTextFormat Format, FFormatOrderedArguments&& Arguments);
	template<typename... Args> static FText FormatNamed(FTextFormat Format, Args&&... Arguments);
	template<typename... Args> static FText FormatOrdered(FTextFormat Format, Args&&... Arguments);
	static FText Join(const FText& Delimiter, const FFormatOrderedArguments& Arguments);
	static FText Join(const FText& Delimiter, const TArray<FText>& Arguments);

	const FString& ToString() const;
	FString BuildSourceString() const;
	FText ToUpper() const;
	FText ToLower() const;
	bool IsEmpty() const;
	bool IsEmptyOrWhitespace() const;
	bool IsNumeric() const;
	bool EqualTo(const FText& Other, ETextComparisonLevel::Type Level = ETextComparisonLevel::Default) const;
	bool EqualToCaseIgnored(const FText& Other) const;
	bool IdenticalTo(const FText& Other, ETextIdenticalModeFlags Flags = ETextIdenticalModeFlags::None) const;
	int32 CompareTo(const FText& Other, ETextComparisonLevel::Type Level = ETextComparisonLevel::Default) const;
	int32 CompareToCaseIgnored(const FText& Other) const;

#include "more/FText.inl"
};

class FFormatArgumentValue
{
public:
	FFormatArgumentValue() = default;
	FFormatArgumentValue(int32 Value);
	FFormatArgumentValue(uint32 Value);
	FFormatArgumentValue(int64 Value);
	FFormatArgumentValue(uint64 Value);
	FFormatArgumentValue(float Value);
	FFormatArgumentValue(double Value);
	FFormatArgumentValue(const FText& Value);
	FFormatArgumentValue(FText&& Value);
};

FArchive& operator<<(FArchive& Ar, FText& Text);
FText UnrealStandInText(const TCHAR* Text);

#define NSLOCTEXT(Namespace, Key, Text) (UnrealStandInText(TEXT(Namespace) TEXT(Key) TEXT(Text)))
#define INVTEXT(Text) (UnrealStandInText(TEXT(Text)))
#define LOCTEXT(Key, Text) (UnrealStandInText(TEXT(LOCTEXT_NAMESPACE) TEXT(Key) TEXT(Text)))
#define LOCTABLE(Table, Key) (UnrealStandInText(TEXT(Table) TEXT(Key)))
