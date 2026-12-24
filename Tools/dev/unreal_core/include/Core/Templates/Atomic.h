#pragma once

#include "CoreTypes.h"

enum class EMemoryOrder { Relaxed, SequentiallyConsistent };

template<typename T> class TAtomic
{
public:
	TAtomic() = default;
	constexpr TAtomic(T Value);
	TAtomic(const TAtomic&) = delete;
	TAtomic& operator=(const TAtomic&) = delete;
	T operator=(T Value);
	operator T() const;
	T Load(EMemoryOrder Order = EMemoryOrder::SequentiallyConsistent) const;
	void Store(T Value, EMemoryOrder Order = EMemoryOrder::SequentiallyConsistent);
	T Exchange(T Value);
	bool CompareExchange(T& Expected, T Value);
	T operator++();
	T operator++(int);
	T operator--();
	T operator--(int);
	T operator+=(T Value);
	T operator-=(T Value);
	T AddExchange(T Value);
	T SubExchange(T Value);
};
