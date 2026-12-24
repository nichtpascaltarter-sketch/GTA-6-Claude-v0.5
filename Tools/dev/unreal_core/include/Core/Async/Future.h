#pragma once

#include "Templates/Function.h"

struct FTimespan;

template<typename T> class TFuture
{
public:
	TFuture() = default;
	TFuture(TFuture&&);
	TFuture& operator=(TFuture&&);
	bool IsReady() const;
	bool IsValid() const;
	void Wait() const;
	bool WaitFor(const FTimespan& Duration) const;
	std::add_lvalue_reference_t<const T> Get() const;
	T Consume();
	void Reset();
	template<typename F> auto Then(F&& Continuation);
	template<typename F> auto Next(F&& Continuation);
};
template<typename T> class TPromise
{
public:
	TPromise();
	TPromise(TPromise&&);
	TPromise& operator=(TPromise&&);
	TFuture<T> GetFuture();
	template<typename... Args> void SetValue(Args&&... args);
};
template<typename T> TFuture<std::decay_t<T>> MakeFulfilledPromise(T&& Value);
