#pragma once

#include "Templates/TypeHash.h"

template<typename T> struct TDefaultDelete
{
	TDefaultDelete() = default;
	template<typename U> requires std::convertible_to<U*, T*> TDefaultDelete(const TDefaultDelete<U>&);
	void operator()(T* Object) const;
};

template<typename T, typename Deleter = TDefaultDelete<T>> class TUniquePtr
{
public:
	typedef T ElementType;
	TUniquePtr();
	TUniquePtr(std::nullptr_t);
	template<typename U> requires std::convertible_to<U*, T*> explicit TUniquePtr(U* Object);
	TUniquePtr(TUniquePtr&&);
	template<typename U, typename D> requires std::convertible_to<U*, T*> TUniquePtr(TUniquePtr<U, D>&&);
	TUniquePtr(const TUniquePtr&) = delete;
	TUniquePtr& operator=(const TUniquePtr&) = delete;
	TUniquePtr& operator=(TUniquePtr&&);
	template<typename U, typename D> requires std::convertible_to<U*, T*> TUniquePtr& operator=(TUniquePtr<U, D>&&);
	TUniquePtr& operator=(std::nullptr_t);
	~TUniquePtr();
	T* Get() const;
	bool IsValid() const;
	explicit operator bool() const;
	std::add_lvalue_reference_t<T> operator*() const;
	T* operator->() const;
	T* Release();
	void Reset(T* Object = nullptr);
	bool operator==(std::nullptr_t) const;
	template<typename U> bool operator==(const TUniquePtr<U>& Other) const;
};

template<typename T, typename Deleter> class TUniquePtr<T[], Deleter>
{
public:
	TUniquePtr();
	TUniquePtr(std::nullptr_t);
	explicit TUniquePtr(T* Objects);
	TUniquePtr(TUniquePtr&&);
	TUniquePtr(const TUniquePtr&) = delete;
	TUniquePtr& operator=(TUniquePtr&&);
	T* Get() const;
	bool IsValid() const;
	explicit operator bool() const;
	T& operator[](SIZE_T Index) const;
	T* Release();
	void Reset(T* Objects = nullptr);
};

template<typename T, typename... Args> requires (!std::is_array_v<T> && std::is_constructible_v<T, Args...>) TUniquePtr<T> MakeUnique(Args&&... args);
template<typename T> requires std::is_array_v<T> TUniquePtr<T> MakeUnique(SIZE_T Count);
template<typename T> uint32 GetTypeHash(const TUniquePtr<T>&);
