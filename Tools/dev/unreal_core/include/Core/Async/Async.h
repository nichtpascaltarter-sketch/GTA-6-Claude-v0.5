#pragma once

#include "Async/Future.h"
#include "Async/TaskGraphInterfaces.h"
#include "Templates/Function.h"

enum class EAsyncExecution { TaskGraph, TaskGraphMainThread, Thread, ThreadIfForkSafe, ThreadPool, LargeThreadPool };

template<typename Callable> auto Async(EAsyncExecution Execution, Callable&& Function, TUniqueFunction<void()> OnDone = nullptr)
	-> TFuture<decltype(Function())>;
template<typename Callable> auto AsyncThread(Callable&& Function, uint32 StackSize = 0) -> TFuture<decltype(Function())>;
void AsyncTask(ENamedThreads::Type Thread, TUniqueFunction<void()> Function);
