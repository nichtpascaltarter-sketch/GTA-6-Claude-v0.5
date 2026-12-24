#pragma once

#include "HAL/Platform.h"

namespace UnrealStandIn
{
	template<typename Enum> constexpr auto Bits(Enum Value) { return static_cast<std::underlying_type_t<Enum>>(Value); }
}

#define ENUM_CLASS_FLAGS(Enum) \
	inline constexpr Enum operator|(Enum A, Enum B) { return Enum(UnrealStandIn::Bits(A) | UnrealStandIn::Bits(B)); } \
	inline constexpr Enum operator&(Enum A, Enum B) { return Enum(UnrealStandIn::Bits(A) & UnrealStandIn::Bits(B)); } \
	inline constexpr Enum operator^(Enum A, Enum B) { return Enum(UnrealStandIn::Bits(A) ^ UnrealStandIn::Bits(B)); } \
	inline constexpr Enum operator~(Enum A) { return Enum(~UnrealStandIn::Bits(A)); } \
	inline constexpr bool operator!(Enum A) { return !UnrealStandIn::Bits(A); } \
	inline constexpr Enum& operator|=(Enum& A, Enum B) { return A = A | B; } \
	inline constexpr Enum& operator&=(Enum& A, Enum B) { return A = A & B; } \
	inline constexpr Enum& operator^=(Enum& A, Enum B) { return A = A ^ B; }
#define FRIEND_ENUM_CLASS_FLAGS(Enum) \
	friend constexpr Enum operator|(Enum A, Enum B); \
	friend constexpr Enum operator&(Enum A, Enum B);

#define ENUM_RANGE_BY_COUNT(Enum, Count)
#define ENUM_RANGE_BY_FIRST_AND_LAST(Enum, First, Last)

template<typename Enum> constexpr bool EnumHasAllFlags(Enum Flags, Enum Wanted)
{
	return (UnrealStandIn::Bits(Flags) & UnrealStandIn::Bits(Wanted)) == UnrealStandIn::Bits(Wanted);
}
template<typename Enum> constexpr bool EnumHasAnyFlags(Enum Flags, Enum Wanted)
{
	return (UnrealStandIn::Bits(Flags) & UnrealStandIn::Bits(Wanted)) != 0;
}
template<typename Enum> void EnumAddFlags(Enum& Flags, Enum More) { Flags |= More; }
template<typename Enum> void EnumRemoveFlags(Enum& Flags, Enum Less) { Flags &= ~Less; }
