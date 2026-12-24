#pragma once

#include "Containers/ContainersFwd.h"

template<typename InElementType, typename InSizeType> class TArrayView
{
public:
	typedef InElementType ElementType;
	typedef InSizeType SizeType;

	TArrayView() = default;
	template<typename Range> requires requires(Range& Source) { { Source.GetData() } -> std::convertible_to<InElementType*>; Source.Num(); }
	TArrayView(Range&& Source);
	template<typename Other, SIZE_T N> requires std::convertible_to<Other*, InElementType*> TArrayView(Other (&Source)[N]);
	TArrayView(InElementType* Data, InSizeType Count);
	TArrayView(std::initializer_list<std::remove_cv_t<InElementType>> List UE_LIFETIMEBOUND) requires std::is_const_v<InElementType>;

	ElementType& operator[](SizeType Index) const;
	ElementType* GetData() const;
	SizeType Num() const;
	SIZE_T NumBytes() const;
	bool IsEmpty() const;
	bool IsValidIndex(SizeType Index) const;
	ElementType& Last(SizeType IndexFromTheEnd = 0) const;
	TArrayView Left(SizeType Count) const;
	TArrayView LeftChop(SizeType Count) const;
	TArrayView Right(SizeType Count) const;
	TArrayView RightChop(SizeType Count) const;
	TArrayView Mid(SizeType Index, SizeType Count) const;
	TArrayView Slice(SizeType Index, SizeType Count) const;
	SizeType Find(const std::remove_cv_t<InElementType>& Item) const;
	template<typename Key> bool Contains(const Key& K) const;
	template<std::predicate<const InElementType&> Predicate> SizeType IndexOfByPredicate(Predicate Pred) const;
	template<std::predicate<const InElementType&> Predicate> ElementType* FindByPredicate(Predicate Pred) const;
	void Sort();
	template<typename Less> void Sort(const Less& Pred);
	ElementType* begin() const;
	ElementType* end() const;

#include "more/TArrayView.inl"
};

template<typename T, typename A> TArrayView<T> MakeArrayView(TArray<T, A>& Array);
template<typename T, typename A> TArrayView<const T> MakeArrayView(const TArray<T, A>& Array);
template<typename T> TArrayView<T> MakeArrayView(T* Data, int32 Count);
template<typename T, SIZE_T N> TArrayView<T> MakeArrayView(T (&Array)[N]);
template<typename T, typename A> TArrayView<const T> MakeConstArrayView(const TArray<T, A>& Array);
template<typename T> TArrayView<const T> MakeConstArrayView(const T* Data, int32 Count);
