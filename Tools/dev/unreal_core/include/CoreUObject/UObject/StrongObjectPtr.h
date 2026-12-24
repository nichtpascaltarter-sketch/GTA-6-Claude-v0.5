#pragma once

#include "UObject/ObjectPtr.h"

template<typename T> class TStrongObjectPtr
{
public:
	TStrongObjectPtr() = default;
	TStrongObjectPtr(std::nullptr_t);
	explicit TStrongObjectPtr(T* Object);
	template<typename U> requires std::convertible_to<U*, T*> TStrongObjectPtr(const TStrongObjectPtr<U>& Other);
	T* Get() const;
	T* operator->() const;
	T& operator*() const;
	bool IsValid() const;
	explicit operator bool() const;
	void Reset();
	void Reset(T* Object);
	bool operator==(const TStrongObjectPtr&) const;
	friend uint32 GetTypeHash(const TStrongObjectPtr&) { return 0; }
};
