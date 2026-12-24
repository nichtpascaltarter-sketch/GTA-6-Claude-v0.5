#pragma once

#include "Templates/UnrealTemplate.h"

template<typename Signature> class TFunctionRef;
template<typename Signature> class TFunction;
template<typename Signature> class TUniqueFunction;

namespace UnrealStandIn
{
	template<typename F, typename Ret, typename... Params> concept CCallable = std::is_invocable_r_v<Ret, std::remove_reference_t<F>&, Params...>;
	template<typename F, typename Self> concept CNotSelf = !std::is_same_v<std::decay_t<F>, Self> && !std::is_same_v<std::decay_t<F>, std::nullptr_t>;
}

template<typename Ret, typename... Params> class TFunctionRef<Ret(Params...)>
{
public:
	template<typename F> requires (UnrealStandIn::CNotSelf<F, TFunctionRef> && UnrealStandIn::CCallable<F, Ret, Params...>) TFunctionRef(F&& Functor);
	Ret operator()(Params... Arguments) const;
};

template<typename Ret, typename... Params> class TFunction<Ret(Params...)>
{
public:
	TFunction(std::nullptr_t = nullptr);
	template<typename F> requires (UnrealStandIn::CNotSelf<F, TFunction> && UnrealStandIn::CCallable<F, Ret, Params...>
		&& std::is_copy_constructible_v<std::decay_t<F>>) TFunction(F&& Functor);
	TFunction(const TFunction&);
	TFunction(TFunction&&);
	TFunction& operator=(const TFunction&);
	TFunction& operator=(TFunction&&);
	void Reset();
	bool IsSet() const;
	explicit operator bool() const;
	bool operator==(std::nullptr_t) const;
	Ret operator()(Params... Arguments) const;
};

template<typename Ret, typename... Params> class TUniqueFunction<Ret(Params...)>
{
public:
	TUniqueFunction(std::nullptr_t = nullptr);
	template<typename F> requires (UnrealStandIn::CNotSelf<F, TUniqueFunction> && UnrealStandIn::CCallable<F, Ret, Params...>) TUniqueFunction(F&& Functor);
	TUniqueFunction(const TUniqueFunction&) = delete;
	TUniqueFunction(TUniqueFunction&&);
	TUniqueFunction& operator=(const TUniqueFunction&) = delete;
	TUniqueFunction& operator=(TUniqueFunction&&);
	void Reset();
	bool IsSet() const;
	explicit operator bool() const;
	bool operator==(std::nullptr_t) const;
	Ret operator()(Params... Arguments) const;
};
