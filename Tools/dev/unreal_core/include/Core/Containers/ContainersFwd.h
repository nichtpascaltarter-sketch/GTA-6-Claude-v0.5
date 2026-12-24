#pragma once

#include "Containers/ContainerAllocationPolicies.h"
#include "Templates/Tuple.h"

template<typename T, typename Allocator = FDefaultAllocator> class TArray;
template<typename T, typename SizeType = int32> class TArrayView;
template<typename T, typename KeyFuncs = void, typename Allocator = FDefaultSetAllocator> class TSet;
template<typename K, typename V, typename SetAllocator = FDefaultSetAllocator, typename KeyFuncs = void> class TMap;
template<typename K, typename V, typename SetAllocator = FDefaultSetAllocator, typename KeyFuncs = void> class TMultiMap;
template<typename K, typename V, typename ArrayAllocator = FDefaultAllocator, typename SortPredicate = TLess<K>> class TSortedMap;
template<typename T> using TArray64 = TArray<T, FDefaultAllocator64>;
template<typename T> using TConstArrayView = TArrayView<const T>;
class FString;

namespace UnrealStandIn
{
	// Arrays whose elements may be taken over although their types differ: TObjectPtr<T> from T*.
	template<typename To, typename From> inline constexpr bool bTakesOver = false;
}
