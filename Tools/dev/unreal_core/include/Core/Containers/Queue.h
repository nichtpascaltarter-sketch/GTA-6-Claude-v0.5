#pragma once

#include "CoreTypes.h"

enum class EQueueMode { Mpsc, Spsc, SingleThreaded };

template<typename T, EQueueMode Mode = EQueueMode::Spsc> class TQueue
{
public:
	TQueue();
	TQueue(const TQueue&) = delete;
	TQueue& operator=(const TQueue&) = delete;
	bool Enqueue(const T& Item);
	bool Enqueue(T&& Item);
	bool Dequeue(T& OutItem);
	bool Pop();
	bool Peek(T& OutItem) const;
	T* Peek();
	const T* Peek() const;
	bool IsEmpty() const;
	void Empty();
};
