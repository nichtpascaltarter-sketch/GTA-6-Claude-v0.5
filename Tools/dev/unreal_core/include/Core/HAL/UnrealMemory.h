#pragma once

#include "Templates/UnrealTemplate.h"

struct FMemory
{
	static void* Memmove(void* To, const void* From, SIZE_T Count);
	static int32 Memcmp(const void* A, const void* B, SIZE_T Count);
	static void* Memset(void* To, uint8 Value, SIZE_T Count);
	static void* Memzero(void* To, SIZE_T Count);
	static void* Memcpy(void* To, const void* From, SIZE_T Count);
	template<class T> requires (!std::is_pointer_v<T>) static void Memzero(T& Object);
	template<class T> requires (!std::is_pointer_v<T>) static void Memcpy(T& To, const T& From);
	static void* Malloc(SIZE_T Count, uint32 Alignment = 0);
	static void* Realloc(void* Original, SIZE_T Count, uint32 Alignment = 0);
	static void Free(void* Original);
#include "more/FMemory.inl"
};
