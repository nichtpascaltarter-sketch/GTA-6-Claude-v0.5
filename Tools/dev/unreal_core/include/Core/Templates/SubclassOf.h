#pragma once

#include "Templates/TypeHash.h"

class UClass;
class UObject;
template<typename T> struct TObjectPtr;

template<class T> class TSubclassOf
{
public:
	typedef T ElementType;
	TSubclassOf() = default;
	TSubclassOf(std::nullptr_t);
	TSubclassOf(UClass* Class);
	TSubclassOf(const TObjectPtr<UClass>& Class);
	template<class U> requires std::convertible_to<U*, T*> TSubclassOf(const TSubclassOf<U>& Other);
	UClass* Get() const;
	UClass* operator*() const;
	UClass* operator->() const;
	operator UClass*() const;
	T* GetDefaultObject() const;
	friend uint32 GetTypeHash(const TSubclassOf&) { return 0; }
};
