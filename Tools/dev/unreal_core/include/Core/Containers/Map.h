#pragma once

#include "Containers/Set.h"

namespace UnrealStandIn
{
	template<typename K, typename V, typename Pair> struct TPairIterator
	{
		TPairIterator& operator++();
		Pair& operator*() const;
		Pair* operator->() const;
		explicit operator bool() const;
		bool operator==(const TPairIterator&) const;
		const K& Key() const;
		std::conditional_t<std::is_const_v<Pair>, const V, V>& Value() const;
		void RemoveCurrent();
	};

	// What TMap, TMultiMap and TSortedMap have in common.
	template<typename Map, typename K, typename V> class TMapCommon
	{
	public:
		typedef K KeyType;
		typedef V ValueType;
		typedef TPair<K, V> ElementType;
		typedef TPairIterator<K, V, TPair<K, V>> TIterator;
		typedef TPairIterator<K, V, const TPair<K, V>> TConstIterator;

		int32 Num() const;
		bool IsEmpty() const;
		SIZE_T GetAllocatedSize() const;
		V& Add(const K& Key, const V& Value);
		V& Add(const K& Key, V&& Value);
		V& Add(K&& Key, const V& Value);
		V& Add(K&& Key, V&& Value);
		V& Add(const K& Key);
		V& Add(K&& Key);
		V& Add(const TPair<K, V>& Pair);
		template<typename InitKey, typename InitValue> V& Emplace(InitKey&& Key, InitValue&& Value);
		template<typename InitKey> V& Emplace(InitKey&& Key);
		int32 Remove(const K& Key);
		void Empty(int32 Slack = 0);
		void Reset();
		void Reserve(int32 Number);
		void Shrink();
		void Compact();
		bool Contains(const K& Key) const;
		V* Find(const K& Key);
		const V* Find(const K& Key) const;
		const K* FindKey(const V& Value) const;
		V FindRef(const K& Key) const;
		V FindRef(const K& Key, const V& Fallback) const;
		V& FindOrAdd(const K& Key);
		V& FindOrAdd(K&& Key);
		V& FindOrAdd(const K& Key, const V& Value);
		V& FindOrAdd(const K& Key, V&& Value);
		template<typename A> int32 GetKeys(TArray<K, A>& OutKeys) const;
		template<typename F, typename A> int32 GetKeys(TSet<K, F, A>& OutKeys) const;
		template<typename A> void GenerateKeyArray(TArray<K, A>& OutArray) const;
		template<typename A> void GenerateValueArray(TArray<V, A>& OutArray) const;
		template<typename Less> requires std::predicate<Less, const std::remove_pointer_t<K>&, const std::remove_pointer_t<K>&>
		void KeySort(const Less& Pred);
		template<typename Less> requires std::predicate<Less, const std::remove_pointer_t<V>&, const std::remove_pointer_t<V>&>
		void ValueSort(const Less& Pred);
		template<typename Less> void KeyStableSort(const Less& Pred);
		template<typename Less> void ValueStableSort(const Less& Pred);
		template<typename Predicate> Map FilterByPredicate(Predicate Pred) const;
		TIterator CreateIterator();
		TConstIterator CreateConstIterator() const;
		TIterator begin();
		TConstIterator begin() const;
		TIterator end();
		TConstIterator end() const;
	};
}

template<typename K, typename V, typename SetAllocator, typename KeyFuncs>
class TMap : public UnrealStandIn::TMapCommon<TMap<K, V, SetAllocator, KeyFuncs>, K, V>
{
public:
	TMap() { static_assert(!std::is_void_v<KeyFuncs> || UnrealStandIn::CHashable<K>, "the keys of a TMap need GetTypeHash"); }
	TMap(const TMap&);
	TMap(TMap&&);
	TMap(std::initializer_list<TPair<K, V>> List);
	TMap& operator=(const TMap&);
	TMap& operator=(TMap&&);
	TMap& operator=(std::initializer_list<TPair<K, V>>);
	bool RemoveAndCopyValue(const K& Key, V& OutValue);
	V FindAndRemoveChecked(const K& Key);
	V& FindChecked(const K& Key);
	const V& FindChecked(const K& Key) const;
	V& operator[](const K& Key);
	const V& operator[](const K& Key) const;
	void Append(const TMap& Other);
	void Append(TMap&& Other);

#include "more/TMap.inl"
};

template<typename K, typename V, typename SetAllocator, typename KeyFuncs>
class TMultiMap : public UnrealStandIn::TMapCommon<TMultiMap<K, V, SetAllocator, KeyFuncs>, K, V>
{
public:
	TMultiMap() = default;
	template<typename A> void MultiFind(const K& Key, TArray<V, A>& OutValues, bool bMaintainOrder = false) const;
	V& AddUnique(const K& Key, const V& Value);
	V* FindPair(const K& Key, const V& Value);
	const V* FindPair(const K& Key, const V& Value) const;
	int32 Num(const K& Key) const;
	int32 Num() const;
	int32 Remove(const K& Key);
	int32 Remove(const K& Key, const V& Value);
	int32 RemoveSingle(const K& Key, const V& Value);

#include "more/TMultiMap.inl"
};

template<typename K, typename V, typename ArrayAllocator, typename SortPredicate>
class TSortedMap : public UnrealStandIn::TMapCommon<TSortedMap<K, V, ArrayAllocator, SortPredicate>, K, V>
{
public:
	V& operator[](const K& Key);
	const V& operator[](const K& Key) const;
	V& FindChecked(const K& Key);
	const V& FindChecked(const K& Key) const;
};

template<typename K, typename V, typename A, typename F> FArchive& operator<<(FArchive& Ar, TMap<K, V, A, F>& Map);
