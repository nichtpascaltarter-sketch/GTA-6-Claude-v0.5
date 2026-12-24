#pragma once

#include "Templates/TypeHash.h"

struct FWeakObjectPtr;
template<typename T> struct TObjectPtr;

template<class T, class Base = FWeakObjectPtr> struct TWeakObjectPtr
{
	typedef T ElementType;
	TWeakObjectPtr() = default;
	TWeakObjectPtr(std::nullptr_t);
	template<class U> requires std::convertible_to<U*, T*> TWeakObjectPtr(U* Object);
	template<class U> requires std::convertible_to<U*, T*> TWeakObjectPtr(const TObjectPtr<U>& Object);
	template<class U> requires std::convertible_to<U*, T*> TWeakObjectPtr(const TWeakObjectPtr<U, Base>& Other);
	TWeakObjectPtr(const TWeakObjectPtr&) = default;
	TWeakObjectPtr& operator=(const TWeakObjectPtr&) = default;
	T* Get() const;
	T* Get(bool bEvenIfGarbage) const;
	T* GetEvenIfUnreachable() const;
	bool IsValid() const;
	bool IsValid(bool bEvenIfGarbage, bool bThreadsafeTest = false) const;
	bool IsStale(bool bIncludingGarbage = true, bool bThreadsafeTest = false) const;
	bool IsExplicitlyNull() const;
	void Reset();
	T& operator*() const;
	T* operator->() const;
	explicit operator bool() const;
	bool operator==(std::nullptr_t) const;
	template<class U> bool operator==(const U* Object) const;
	template<class U> bool operator==(const TWeakObjectPtr<U, Base>& Other) const;
	friend uint32 GetTypeHash(const TWeakObjectPtr&) { return 0; }

#include "more/TWeakObjectPtr.inl"
};
template<class T> TWeakObjectPtr<T> MakeWeakObjectPtr(T* Object);
template<class T> TWeakObjectPtr<T> MakeWeakObjectPtr(TObjectPtr<T> Object);
