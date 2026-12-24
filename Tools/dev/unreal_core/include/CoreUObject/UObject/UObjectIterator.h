#pragma once

#include "UObject/Object.h"

template<class T> class TObjectIterator
{
public:
	explicit TObjectIterator(EObjectFlags ExcludeFlags = RF_ClassDefaultObject, bool bIncludeDerivedClasses = true);
	TObjectIterator& operator++();
	T* operator*() const;
	T* operator->() const;
	explicit operator bool() const;
	bool operator==(const TObjectIterator&) const;
};
template<class T> struct TObjectRange
{
	TObjectRange(EObjectFlags ExcludeFlags = RF_ClassDefaultObject, bool bIncludeDerivedClasses = true);
	TObjectIterator<T> begin() const;
	TObjectIterator<T> end() const;
};
class FThreadSafeObjectIterator;
