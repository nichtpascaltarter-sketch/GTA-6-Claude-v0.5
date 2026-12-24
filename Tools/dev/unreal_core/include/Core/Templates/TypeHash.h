#pragma once

#include "Templates/UnrealTemplate.h"

uint32 HashCombine(uint32 A, uint32 B);
uint32 HashCombineFast(uint32 A, uint32 B);
uint32 PointerHash(const void* Key);
uint32 PointerHash(const void* Key, uint32 C);
uint32 MurmurFinalize32(uint32 Hash);
uint64 MurmurFinalize64(uint64 Hash);

template<typename T> requires (std::is_arithmetic_v<T> || std::is_enum_v<T> || std::is_pointer_v<T>) uint32 GetTypeHash(T Value);
template<typename T> auto GetTypeHashHelper(const T& Value) -> decltype(GetTypeHash(Value));

namespace UnrealStandIn
{
	template<typename T> concept CHashable = requires(const T& Key) { { GetTypeHash(Key) } -> std::convertible_to<uint32>; };
}
