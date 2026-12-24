#pragma once

#include "Templates/TypeHash.h"

enum class ESPMode : uint8 { NotThreadSafe = 0, ThreadSafe = 1 };

template<class T, ESPMode Mode = ESPMode::ThreadSafe> class TSharedRef;
template<class T, ESPMode Mode = ESPMode::ThreadSafe> class TSharedPtr;
template<class T, ESPMode Mode = ESPMode::ThreadSafe> class TWeakPtr;
template<class T, ESPMode Mode = ESPMode::ThreadSafe> class TSharedFromThis;

namespace UnrealStandIn
{
	// What MakeShareable gives: a raw pointer on its way into a shared one.
	template<class T> struct TRawPointer { T* Object; };
}

template<class T, ESPMode InMode> class TSharedRef
{
public:
	typedef T ElementType;
	template<class U> requires std::convertible_to<U*, T*> explicit TSharedRef(U* Object);
	template<class U> requires std::convertible_to<U*, T*> TSharedRef(const UnrealStandIn::TRawPointer<U>& Raw);
	template<class U> requires std::convertible_to<U*, T*> TSharedRef(const TSharedRef<U, InMode>& Other);
	template<class U> TSharedRef(const TSharedRef<U, InMode>& Other, T* Object);
	TSharedRef(const TSharedRef&);
	TSharedRef(TSharedRef&&);
	TSharedRef& operator=(const TSharedRef&);
	TSharedRef& operator=(TSharedRef&&);
	T& Get() const;
	T& operator*() const;
	T* operator->() const;
	TSharedPtr<T, InMode> ToSharedPtr() const;
	TWeakPtr<T, InMode> ToWeakPtr() const;
	int32 GetSharedReferenceCount() const;
	bool IsUnique() const;
};

template<class T, ESPMode InMode> class TSharedPtr
{
public:
	typedef T ElementType;
	TSharedPtr(std::nullptr_t = nullptr);
	template<class U> requires std::convertible_to<U*, T*> explicit TSharedPtr(U* Object);
	template<class U, class Deleter> TSharedPtr(U* Object, Deleter&& InDeleter);
	template<class U> requires std::convertible_to<U*, T*> TSharedPtr(const UnrealStandIn::TRawPointer<U>& Raw);
	template<class U> requires std::convertible_to<U*, T*> TSharedPtr(const TSharedPtr<U, InMode>& Other);
	template<class U> requires std::convertible_to<U*, T*> TSharedPtr(const TSharedRef<U, InMode>& Other);
	template<class U> TSharedPtr(const TSharedPtr<U, InMode>& Other, T* Object);
	TSharedPtr(const TSharedPtr&);
	TSharedPtr(TSharedPtr&&);
	TSharedPtr& operator=(const TSharedPtr&);
	TSharedPtr& operator=(TSharedPtr&&);
	T* Get() const;
	bool IsValid() const;
	explicit operator bool() const;
	std::add_lvalue_reference_t<T> operator*() const;
	T* operator->() const;
	TSharedRef<T, InMode> ToSharedRef() const;
	TWeakPtr<T, InMode> ToWeakPtr() const;
	void Reset();
	int32 GetSharedReferenceCount() const;
	bool IsUnique() const;
};

template<class T, ESPMode InMode> class TWeakPtr
{
public:
	typedef T ElementType;
	TWeakPtr(std::nullptr_t = nullptr);
	template<class U> requires std::convertible_to<U*, T*> TWeakPtr(const TSharedRef<U, InMode>& Other);
	template<class U> requires std::convertible_to<U*, T*> TWeakPtr(const TSharedPtr<U, InMode>& Other);
	template<class U> requires std::convertible_to<U*, T*> TWeakPtr(const TWeakPtr<U, InMode>& Other);
	TWeakPtr(const TWeakPtr&);
	TWeakPtr(TWeakPtr&&);
	TWeakPtr& operator=(const TWeakPtr&);
	TWeakPtr& operator=(TWeakPtr&&);
	TSharedPtr<T, InMode> Pin() const;
	bool IsValid() const;
	void Reset();
	bool HasSameObject(const void* Other) const;
};

template<class T, ESPMode InMode> class TSharedFromThis
{
public:
	TSharedRef<T, InMode> AsShared();
	TSharedRef<const T, InMode> AsShared() const;
	TWeakPtr<T, InMode> AsWeak();
	TWeakPtr<const T, InMode> AsWeak() const;
	bool DoesSharedInstanceExist() const;

protected:
	template<class U> static TSharedRef<U, InMode> SharedThis(U* This);
	template<class U> static TSharedRef<const U, InMode> SharedThis(const U* This);
	TSharedFromThis() = default;
	TSharedFromThis(const TSharedFromThis&) = default;
	TSharedFromThis& operator=(const TSharedFromThis&) = default;
};

template<class T, class U, ESPMode M> bool operator==(const TSharedRef<T, M>& A, const TSharedRef<U, M>& B);
template<class T, class U, ESPMode M> bool operator==(const TSharedPtr<T, M>& A, const TSharedPtr<U, M>& B);
template<class T, class U, ESPMode M> bool operator==(const TSharedPtr<T, M>& A, const TSharedRef<U, M>& B);
template<class T, ESPMode M> bool operator==(const TSharedPtr<T, M>& A, std::nullptr_t);
template<class T, class U, ESPMode M> bool operator==(const TWeakPtr<T, M>& A, const TWeakPtr<U, M>& B);
template<class T, class U, ESPMode M> bool operator==(const TWeakPtr<T, M>& A, const TSharedPtr<U, M>& B);
template<class T, ESPMode M> bool operator==(const TWeakPtr<T, M>& A, std::nullptr_t);
template<class T, ESPMode M> uint32 GetTypeHash(const TSharedRef<T, M>&);
template<class T, ESPMode M> uint32 GetTypeHash(const TSharedPtr<T, M>&);
template<class T, ESPMode M> uint32 GetTypeHash(const TWeakPtr<T, M>&);

template<class T, ESPMode Mode = ESPMode::ThreadSafe, typename... Args> requires std::is_constructible_v<T, Args...>
TSharedRef<T, Mode> MakeShared(Args&&... args);
template<class T> UnrealStandIn::TRawPointer<T> MakeShareable(T* Object);
template<class T, class Deleter> UnrealStandIn::TRawPointer<T> MakeShareable(T* Object, Deleter&& InDeleter);
template<class To, class From, ESPMode M> requires requires(From* Object) { static_cast<To*>(Object); }
TSharedPtr<To, M> StaticCastSharedPtr(const TSharedPtr<From, M>& Other);
template<class To, class From, ESPMode M> requires requires(From* Object) { static_cast<To*>(Object); }
TSharedRef<To, M> StaticCastSharedRef(const TSharedRef<From, M>& Other);
template<class To, class From, ESPMode M> TWeakPtr<To, M> StaticCastWeakPtr(const TWeakPtr<From, M>& Other);
template<class To, class From, ESPMode M> TSharedPtr<To, M> ConstCastSharedPtr(const TSharedPtr<From, M>& Other);
template<class To, class From, ESPMode M> TSharedRef<To, M> ConstCastSharedRef(const TSharedRef<From, M>& Other);
