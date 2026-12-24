#pragma once

#include "Containers/Array.h"
#include "UObject/WeakObjectPtrTemplates.h"

class UClass;

template<typename T> struct TObjectPtr
{
	typedef T ElementType;
	TObjectPtr() = default;
	TObjectPtr(std::nullptr_t);
	template<typename U> requires std::convertible_to<U*, T*> TObjectPtr(U* Object);
	template<typename U> requires std::convertible_to<U*, T*> TObjectPtr(const TObjectPtr<U>& Other);
	explicit TObjectPtr(T& Object);
	TObjectPtr(const TObjectPtr&) = default;
	TObjectPtr& operator=(const TObjectPtr&) = default;
	T* Get() const;
	operator T*() const;
	template<typename U> requires (!std::is_same_v<U, T> && std::derived_from<T, U>) operator U*() const;
	T* operator->() const;
	T& operator*() const;
	explicit operator bool() const;
	bool operator!() const;
	UClass* GetClass() const;
	friend uint32 GetTypeHash(const TObjectPtr&) { return 0; }
};

template<typename T> bool operator==(const TObjectPtr<T>& A, std::nullptr_t);
template<typename T, typename U> requires (std::convertible_to<T*, U*> || std::convertible_to<U*, T*>)
bool operator==(const TObjectPtr<T>& A, const TObjectPtr<U>& B);
template<typename T, typename U> requires (std::convertible_to<T*, const U*> || std::convertible_to<U*, const T*>)
bool operator==(const TObjectPtr<T>& A, U* B);

template<typename T> T* ToRawPtr(const TObjectPtr<T>& Object);
template<typename T> TObjectPtr<T> ObjectPtr(T* Object);
template<typename T, typename A> TArray<T*, A>& ToRawPtrTArrayUnsafe(TArray<TObjectPtr<T>, A>& Array);
template<typename T, typename A> const TArray<T*, A>& ToRawPtrTArrayUnsafe(const TArray<TObjectPtr<T>, A>& Array);
template<typename T, typename A> const TArray<T*, A>& ObjectPtrDecay(const TArray<TObjectPtr<T>, A>& Array);
template<typename T, typename A> TArray<TObjectPtr<T>, A>& ObjectPtrWrap(TArray<T*, A>& Array);
template<typename T> FArchive& operator<<(FArchive& Ar, TObjectPtr<T>& Object);

namespace UnrealStandIn
{
	template<typename T, typename U> inline constexpr bool bTakesOver<TObjectPtr<T>, U*> = std::is_convertible_v<U*, T*>;
	template<typename T, typename U> inline constexpr bool bTakesOver<T*, TObjectPtr<U>> = std::is_convertible_v<U*, T*>;
}
