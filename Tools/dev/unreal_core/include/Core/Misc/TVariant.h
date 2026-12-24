#pragma once

#include "Templates/UnrealTemplate.h"

template<typename T> struct TInPlaceType {};

template<typename First, typename... Rest> class TVariant
{
	template<typename U> static constexpr bool bHolds = std::is_same_v<U, First> || (std::is_same_v<U, Rest> || ...);

public:
	TVariant();
	template<typename U, typename... Args> requires bHolds<U> explicit TVariant(TInPlaceType<U>&&, Args&&... args);
	template<typename U> bool IsType() const requires bHolds<U>;
	template<typename U> U& Get() requires bHolds<U>;
	template<typename U> const U& Get() const requires bHolds<U>;
	template<typename U> U* TryGet() requires bHolds<U>;
	template<typename U> const U* TryGet() const requires bHolds<U>;
	template<typename U> void Set(const std::type_identity_t<U>& Value) requires bHolds<U>;
	template<typename U> void Set(std::type_identity_t<U>&& Value) requires bHolds<U>;
	template<typename U, typename... Args> void Emplace(Args&&... args) requires bHolds<U>;
	SIZE_T GetIndex() const;
	template<typename U> static constexpr SIZE_T IndexOfType() requires bHolds<U> { return 0; }
};
template<typename Function, typename... Variants> decltype(auto) Visit(Function&& Func, Variants&&... Args);
