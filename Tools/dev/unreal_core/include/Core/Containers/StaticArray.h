#pragma once

#include "Containers/ContainersFwd.h"

template<typename T, uint32 Count, uint32 Alignment = alignof(T)> class TStaticArray
{
public:
	TStaticArray() = default;
	template<typename... Args> explicit TStaticArray(EInPlace, Args&&... args);
	TStaticArray(std::initializer_list<T> List);
	T& operator[](uint32 Index);
	const T& operator[](uint32 Index) const;
	int32 Num() const;
	T* GetData();
	const T* GetData() const;
	T* begin();
	const T* begin() const;
	T* end();
	const T* end() const;
	bool operator==(const TStaticArray&) const;
};
