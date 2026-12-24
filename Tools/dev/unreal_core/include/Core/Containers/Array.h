#pragma once

#include "Containers/ContainersFwd.h"
#include "Containers/ArrayView.h"
#include "Misc/IntrusiveUnsetOptionalState.h"

class FArchive;

namespace UnrealStandIn
{
	// Walks a container by index: for (auto It = Array.CreateIterator(); It; ++It)
	template<typename T, typename SizeType> struct TIndexIterator
	{
		TIndexIterator& operator++();
		TIndexIterator operator++(int);
		TIndexIterator& operator--();
		TIndexIterator operator--(int);
		TIndexIterator& operator+=(SizeType);
		TIndexIterator& operator-=(SizeType);
		T& operator*() const;
		T* operator->() const;
		explicit operator bool() const;
		SizeType GetIndex() const;
		void Reset();
		void SetToEnd();
		void RemoveCurrent();
		void RemoveCurrentSwap();
		bool operator==(const TIndexIterator&) const;
	};

	template<typename From, typename To> concept CElementOf = std::is_constructible_v<To, From>;
}

template<typename InElementType, typename InAllocatorType> class TArray
{
	static_assert(!std::is_reference_v<InElementType>, "a TArray cannot hold references");
	static_assert(!std::is_const_v<InElementType>, "a TArray cannot hold const elements");

public:
	typedef InElementType ElementType;
	typedef InAllocatorType AllocatorType;
	typedef InAllocatorType Allocator;
	typedef typename InAllocatorType::SizeType SizeType;
	typedef UnrealStandIn::TIndexIterator<ElementType, SizeType> TIterator;
	typedef UnrealStandIn::TIndexIterator<const ElementType, SizeType> TConstIterator;

	TArray() = default;
	TArray(const TArray&);
	TArray(TArray&&);
	TArray(std::initializer_list<ElementType> List);
	TArray(const ElementType* Data, SizeType Count);
	TArray(const TArray& Other, SizeType ExtraSlack);
	template<typename Other, typename OtherAllocator> requires UnrealStandIn::CElementOf<const Other&, InElementType>
	explicit TArray(const TArray<Other, OtherAllocator>&);
	template<typename Other, typename OtherAllocator> requires UnrealStandIn::CElementOf<Other&&, InElementType>
	explicit TArray(TArray<Other, OtherAllocator>&&);
	template<typename Other, typename OtherSize> explicit TArray(const TArrayView<Other, OtherSize>&);
	~TArray() = default;

	TArray& operator=(const TArray&);
	TArray& operator=(TArray&&);
	TArray& operator=(std::initializer_list<ElementType>);
	template<typename OtherAllocator> TArray& operator=(const TArray<ElementType, OtherAllocator>&);
	template<typename Other, typename A> requires UnrealStandIn::bTakesOver<InElementType, Other> TArray& operator=(const TArray<Other, A>&);
	template<typename Other, typename A> requires UnrealStandIn::bTakesOver<InElementType, Other> TArray& operator=(TArray<Other, A>&&);
	template<typename Other, typename OtherSize> TArray& operator=(const TArrayView<Other, OtherSize>&);
	TArray& operator+=(const TArray&);
	TArray& operator+=(TArray&&);
	TArray& operator+=(std::initializer_list<ElementType>);
	bool operator==(const TArray&) const;
	bool operator!=(const TArray&) const;
	ElementType& operator[](SizeType Index);
	const ElementType& operator[](SizeType Index) const;

	SizeType Num() const;
	SizeType Max() const;
	SizeType GetSlack() const;
	SIZE_T NumBytes() const;
	SIZE_T GetAllocatedSize() const;
	static constexpr uint32 GetTypeSize();
	bool IsEmpty() const;
	bool IsValidIndex(SizeType Index) const;
	ElementType* GetData();
	const ElementType* GetData() const;
	ElementType& Last(SizeType IndexFromTheEnd = 0);
	const ElementType& Last(SizeType IndexFromTheEnd = 0) const;
	ElementType& Top();
	const ElementType& Top() const;

	SizeType Add(const ElementType& Item);
	SizeType Add(ElementType&& Item);
	ElementType& Add_GetRef(const ElementType& Item);
	ElementType& Add_GetRef(ElementType&& Item);
	SizeType AddUnique(const ElementType& Item);
	SizeType AddUnique(ElementType&& Item);
	SizeType AddDefaulted();
	SizeType AddDefaulted(SizeType Count);
	ElementType& AddDefaulted_GetRef();
	SizeType AddZeroed();
	SizeType AddZeroed(SizeType Count);
	ElementType& AddZeroed_GetRef();
	SizeType AddUninitialized();
	SizeType AddUninitialized(SizeType Count);
	template<typename... Args> requires std::is_constructible_v<InElementType, Args...> SizeType Emplace(Args&&... args);
	template<typename... Args> requires std::is_constructible_v<InElementType, Args...> ElementType& Emplace_GetRef(Args&&... args);
	template<typename... Args> void EmplaceAt(SizeType Index, Args&&... args);
	void Push(const ElementType& Item);
	void Push(ElementType&& Item);
	ElementType Pop(EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	template<typename Other, typename A> requires UnrealStandIn::CElementOf<const Other&, InElementType> void Append(const TArray<Other, A>&);
	template<typename Other, typename A> requires UnrealStandIn::CElementOf<Other&&, InElementType> void Append(TArray<Other, A>&&);
	template<typename Range> requires (!std::is_pointer_v<std::decay_t<Range>> && requires(Range& Source) { Source.Num(); Source.GetData(); })
	void Append(Range&& Source);
	void Append(const ElementType* Data, SizeType Count);
	void Append(std::initializer_list<ElementType> List);
	SizeType Insert(const ElementType& Item, SizeType Index);
	SizeType Insert(ElementType&& Item, SizeType Index);
	SizeType Insert(std::initializer_list<ElementType> List, SizeType Index);
	SizeType Insert(const ElementType* Data, SizeType Count, SizeType Index);
	template<typename OtherAllocator> SizeType Insert(const TArray<ElementType, OtherAllocator>& Items, SizeType Index);
	template<typename OtherAllocator> SizeType Insert(TArray<ElementType, OtherAllocator>&& Items, SizeType Index);
	ElementType& Insert_GetRef(const ElementType& Item, SizeType Index);
	void InsertDefaulted(SizeType Index);
	void InsertDefaulted(SizeType Index, SizeType Count);
	void InsertZeroed(SizeType Index);
	void InsertZeroed(SizeType Index, SizeType Count);

	SizeType Remove(const ElementType& Item);
	SizeType RemoveSwap(const ElementType& Item, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	SizeType RemoveSingle(const ElementType& Item);
	SizeType RemoveSingleSwap(const ElementType& Item, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	template<std::predicate<const InElementType&> Predicate> SizeType RemoveAll(const Predicate& Pred);
	template<std::predicate<const InElementType&> Predicate>
	SizeType RemoveAllSwap(const Predicate& Pred, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	void RemoveAt(SizeType Index, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	template<std::integral Count> void RemoveAt(SizeType Index, Count Number, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	void RemoveAtSwap(SizeType Index, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	template<std::integral Count> void RemoveAtSwap(SizeType Index, Count Number, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	void Empty(SizeType Slack = 0);
	void Reset(SizeType NewSize = 0);
	void Reserve(SizeType Number);
	void Shrink();
	void SetNum(SizeType NewNum, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	void SetNumZeroed(SizeType NewNum, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	void SetNumUninitialized(SizeType NewNum, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	void Init(const ElementType& Element, SizeType Number);
	void Swap(SizeType A, SizeType B);
	void SwapMemory(SizeType A, SizeType B);

	SizeType Find(const ElementType& Item) const;
	bool Find(const ElementType& Item, SizeType& Index) const;
	SizeType FindLast(const ElementType& Item) const;
	bool FindLast(const ElementType& Item, SizeType& Index) const;
	template<std::predicate<const InElementType&> Predicate> SizeType FindLastByPredicate(Predicate Pred) const;
	template<std::predicate<const InElementType&> Predicate> SizeType IndexOfByPredicate(Predicate Pred) const;
	template<typename Key> requires requires(const InElementType& E, const Key& K) { E == K; } SizeType IndexOfByKey(const Key& K) const;
	template<typename Key> requires requires(const InElementType& E, const Key& K) { E == K; } ElementType* FindByKey(const Key& K);
	template<typename Key> requires requires(const InElementType& E, const Key& K) { E == K; } const ElementType* FindByKey(const Key& K) const;
	template<std::predicate<const InElementType&> Predicate> ElementType* FindByPredicate(Predicate Pred);
	template<std::predicate<const InElementType&> Predicate> const ElementType* FindByPredicate(Predicate Pred) const;
	template<std::predicate<const InElementType&> Predicate> TArray<ElementType> FilterByPredicate(Predicate Pred) const;
	template<typename Key> requires requires(const InElementType& E, const Key& K) { E == K; } bool Contains(const Key& K) const;
	template<std::predicate<const InElementType&> Predicate> bool ContainsByPredicate(Predicate Pred) const;

	void Sort() requires requires(const InElementType& A) { A < A; };
	template<typename Less> requires std::predicate<Less, const std::remove_pointer_t<InElementType>&, const std::remove_pointer_t<InElementType>&>
	void Sort(const Less& Pred);
	void StableSort() requires requires(const InElementType& A) { A < A; };
	template<typename Less> requires std::predicate<Less, const std::remove_pointer_t<InElementType>&, const std::remove_pointer_t<InElementType>&>
	void StableSort(const Less& Pred);
	void Heapify();
	template<typename Less> void Heapify(const Less& Pred);
	SizeType HeapPush(const ElementType& Item);
	template<typename Less> SizeType HeapPush(const ElementType& Item, const Less& Pred);
	void HeapPop(ElementType& OutItem, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	template<typename Less> void HeapPop(ElementType& OutItem, const Less& Pred, EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	void HeapPopDiscard(EAllowShrinking AllowShrinking = EAllowShrinking::Default);
	ElementType& HeapTop();
	const ElementType& HeapTop() const;
	void HeapSort();

	TIterator CreateIterator();
	TConstIterator CreateConstIterator() const;
	ElementType* begin();
	const ElementType* begin() const;
	ElementType* end();
	const ElementType* end() const;

#include "more/TArray.inl"
};

template<typename T> TArray(std::initializer_list<T>) -> TArray<T>;
template<typename T, typename A> FArchive& operator<<(FArchive& Ar, TArray<T, A>& Array);
template<typename T, typename A> auto GetData(TArray<T, A>& Array) { return Array.GetData(); }
template<typename T, typename A> int32 GetNum(const TArray<T, A>& Array) { return Array.Num(); }
template<typename T, typename A> requires UnrealStandIn::CHashable<T> uint32 GetTypeHash(const TArray<T, A>&);
