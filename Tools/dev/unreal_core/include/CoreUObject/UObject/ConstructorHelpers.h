#pragma once

#include "UObject/Object.h"

struct ConstructorHelpers
{
	template<class T> struct FObjectFinder
	{
		TObjectPtr<T> Object;
		FObjectFinder(const TCHAR* Path, uint32 LoadFlags = LOAD_None) { UnrealStandIn::NeedsObjectClass<T>(); }
		bool Succeeded() const;
	};
	template<class T> struct FObjectFinderOptional
	{
		FObjectFinderOptional(const TCHAR* Path, uint32 LoadFlags = LOAD_None) { UnrealStandIn::NeedsObjectClass<T>(); }
		T* Get();
		bool Succeeded();
	};
	template<class T> struct FClassFinder
	{
		TSubclassOf<T> Class;
		FClassFinder(const TCHAR* Path) { UnrealStandIn::NeedsObjectClass<T>(); }
		bool Succeeded();
	};
};
