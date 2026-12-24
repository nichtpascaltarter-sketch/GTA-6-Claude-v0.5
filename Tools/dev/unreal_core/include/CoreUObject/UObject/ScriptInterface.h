#pragma once

#include "UObject/ObjectPtr.h"

class UObject;

class FScriptInterface
{
public:
	UObject* GetObject() const;
	void* GetInterface() const;
	void SetObject(UObject* Object);
	explicit operator bool() const;
};

template<typename InterfaceType> class TScriptInterface : public FScriptInterface
{
public:
	TScriptInterface() = default;
	TScriptInterface(std::nullptr_t);
	template<typename U> requires std::derived_from<U, InterfaceType> TScriptInterface(U* Object);
	template<typename U> requires std::derived_from<U, InterfaceType> TScriptInterface(const TObjectPtr<U>& Object);
	TScriptInterface(UObject* Object) requires (!std::is_same_v<InterfaceType, UObject>);
	InterfaceType* GetInterface() const;
	void SetInterface(InterfaceType* Interface);
	InterfaceType* operator->() const;
	InterfaceType& operator*() const;
	bool operator==(const TScriptInterface&) const;
};
