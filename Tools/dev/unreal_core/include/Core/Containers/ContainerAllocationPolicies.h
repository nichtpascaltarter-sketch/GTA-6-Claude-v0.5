#pragma once

#include "Templates/UnrealTemplate.h"

struct FDefaultAllocator { typedef int32 SizeType; enum { NeedsElementType = false }; };
struct FDefaultAllocator64 { typedef int64 SizeType; };
struct FHeapAllocator { typedef int32 SizeType; };
struct FDefaultSetAllocator { typedef int32 SizeType; };
struct FDefaultBitArrayAllocator { typedef int32 SizeType; };
template<uint32 NumInline, typename Secondary = FDefaultAllocator> struct TInlineAllocator { typedef int32 SizeType; };
template<uint32 NumInline, typename Secondary = FDefaultAllocator> struct TNonRelocatableInlineAllocator { typedef int32 SizeType; };
template<uint32 NumInline> struct TFixedAllocator { typedef int32 SizeType; };
template<uint32 NumInline> struct TInlineSetAllocator { typedef int32 SizeType; };
template<uint32 Alignment = 16> struct TAlignedHeapAllocator { typedef int32 SizeType; };
template<int IndexSize> struct TSizedDefaultAllocator { typedef std::conditional_t<IndexSize == 64, int64, int32> SizeType; };

enum class EAllowShrinking : uint8 { No, Yes, Default = Yes };
