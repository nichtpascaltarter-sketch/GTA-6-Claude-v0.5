#pragma once

#include "UObject/WeakObjectPtrTemplates.h"

class UObject;

struct FWeakObjectPtr
{
	FWeakObjectPtr() = default;
	FWeakObjectPtr(std::nullptr_t);
	FWeakObjectPtr(const UObject* Object);
	UObject* Get() const;
	bool IsValid() const;
	bool IsStale(bool bIncludingGarbage = true, bool bThreadsafeTest = false) const;
	void Reset();
	bool operator==(const FWeakObjectPtr&) const;
	friend uint32 GetTypeHash(const FWeakObjectPtr&) { return 0; }
#include "more/FWeakObjectPtr.inl"
};
