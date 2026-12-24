#pragma once

#include "Containers/Array.h"

struct FSetElementId
{
	bool IsValidId() const;
	int32 AsInteger() const;
	bool operator==(const FSetElementId&) const;
};

template<typename T, typename InKeyFuncs, typename InAllocator> class TSet
{
public:
	typedef T ElementType;

	struct TIterator
	{
		TIterator& operator++();
		T& operator*() const;
		T* operator->() const;
		explicit operator bool() const;
		bool operator==(const TIterator&) const;
		FSetElementId GetId() const;
		void RemoveCurrent();
	};
	struct TConstIterator
	{
		TConstIterator& operator++();
		const T& operator*() const;
		const T* operator->() const;
		explicit operator bool() const;
		bool operator==(const TConstIterator&) const;
		FSetElementId GetId() const;
	};

	TSet() { static_assert(!std::is_void_v<InKeyFuncs> || UnrealStandIn::CHashable<T>, "the elements of a TSet need GetTypeHash"); }
	TSet(const TSet&);
	TSet(TSet&&);
	TSet(std::initializer_list<T> List);
	template<typename A> explicit TSet(const TArray<T, A>& Array);
	TSet& operator=(const TSet&);
	TSet& operator=(TSet&&);
	TSet& operator=(std::initializer_list<T>);

	int32 Num() const;
	bool IsEmpty() const;
	int32 GetMaxIndex() const;
	SIZE_T GetAllocatedSize() const;
	FSetElementId Add(const T& Item, bool* bIsAlreadyInSet = nullptr);
	FSetElementId Add(T&& Item, bool* bIsAlreadyInSet = nullptr);
	template<typename... Args> FSetElementId Emplace(Args&&... args);
	T& FindOrAdd(const T& Item, bool* bIsAlreadyInSet = nullptr);
	template<typename A> void Append(const TArray<T, A>& Array);
	void Append(const TSet& Other);
	void Append(TSet&& Other);
	void Append(std::initializer_list<T> List);
	int32 Remove(const T& Item);
	void Remove(FSetElementId Id);
	void Empty(int32 Slack = 0);
	void Reset();
	void Reserve(int32 Number);
	void Shrink();
	void Compact();
	bool Contains(const T& Item) const;
	T* Find(const T& Item);
	const T* Find(const T& Item) const;
	FSetElementId FindId(const T& Item) const;
	TArray<T> Array() const;
	template<typename Less> void Sort(const Less& Pred);
	template<typename Less> void StableSort(const Less& Pred);
	TSet Intersect(const TSet& Other) const;
	TSet Union(const TSet& Other) const;
	TSet Difference(const TSet& Other) const;
	bool Includes(const TSet& Other) const;
	T& operator[](FSetElementId Id);
	const T& operator[](FSetElementId Id) const;
	TIterator CreateIterator();
	TConstIterator CreateConstIterator() const;
	TIterator begin();
	TConstIterator begin() const;
	TIterator end();
	TConstIterator end() const;

#include "more/TSet.inl"
};

template<typename T, typename F, typename A> FArchive& operator<<(FArchive& Ar, TSet<T, F, A>& Set);
