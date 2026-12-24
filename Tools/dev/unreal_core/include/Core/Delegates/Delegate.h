// Delegates of plain C++. Those that Blueprints see (DYNAMIC) are in Delegates/DelegateCombinations.h too.
#pragma once

#include "Delegates/IDelegateInstance.h"
#include "Misc/Optional.h"
#include "Templates/Function.h"
#include "Templates/SharedPointer.h"
#include "UObject/NameTypes.h"
#include "UObject/WeakObjectPtrTemplates.h"

class UObject;
class UObjectBase;

struct FDefaultDelegateUserPolicy {};
struct FDefaultTSDelegateUserPolicy {};
struct FNotThreadSafeDelegateUserPolicy {};
struct FNotThreadSafeNotCheckedDelegateUserPolicy {};

namespace UnrealStandIn
{
	template<typename Class, typename Ret, typename... Params> using TMethod = Ret (std::type_identity_t<Class>::*)(Params...);
	template<typename Class, typename Ret, typename... Params> using TConstMethod = Ret (std::type_identity_t<Class>::*)(Params...) const;

	template<typename Class> constexpr void NeedsObject()
	{
		static_assert(std::is_base_of_v<UObjectBase, std::remove_cv_t<Class>>, "this kind of binding needs a UObject; for other classes use Raw or SP");
	}
}

template<typename Signature, typename UserPolicy = FDefaultDelegateUserPolicy> class TDelegate;
template<typename Signature, typename UserPolicy = FDefaultDelegateUserPolicy> class TMulticastDelegate;

template<typename Ret, typename... Params, typename UserPolicy> class TDelegate<Ret(Params...), UserPolicy>
{
public:
	typedef Ret RetValType;
	template<typename... Vars> using TFuncPtr = Ret (*)(Params..., std::decay_t<Vars>...);
	template<typename Class, typename... Vars> using TMethodPtr = Ret (std::type_identity_t<Class>::*)(Params..., Vars...);
	template<typename Class, typename... Vars> using TConstMethodPtr = Ret (std::type_identity_t<Class>::*)(Params..., Vars...) const;

	TDelegate() = default;
	TDelegate(std::nullptr_t);

	template<typename Class, typename... Vars>
	void BindUObject(Class* Object, UnrealStandIn::TMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload)
	{ UnrealStandIn::NeedsObject<Class>(); }
	template<typename Class, typename... Vars>
	void BindUObject(Class* Object, UnrealStandIn::TConstMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload)
	{ UnrealStandIn::NeedsObject<Class>(); }
	template<typename Class, typename... Vars>
	void BindUObject(const TObjectPtr<Class>& Object, UnrealStandIn::TMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, typename... Vars> void BindUFunction(Class* Object, const FName& Function, Vars&&... Payload)
	{ UnrealStandIn::NeedsObject<Class>(); }
	template<typename Class, typename... Vars>
	void BindRaw(Class* Object, UnrealStandIn::TMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, typename... Vars>
	void BindRaw(const Class* Object, UnrealStandIn::TConstMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, ESPMode M, typename... Vars>
	void BindSP(const TSharedRef<Class, M>& Object, UnrealStandIn::TMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, typename... Vars>
	void BindSP(Class* Object, UnrealStandIn::TMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, typename... Vars>
	void BindSP(const Class* Object, UnrealStandIn::TConstMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename... Vars> void BindStatic(Ret (*Function)(Params..., std::decay_t<Vars>...), Vars&&... Payload);
	template<typename F, typename... Vars> requires std::is_invocable_r_v<Ret, std::decay_t<F>&, Params..., std::decay_t<Vars>&...>
	void BindLambda(F&& Functor, Vars&&... Payload);
	template<typename Class, typename F, typename... Vars> requires std::is_invocable_r_v<Ret, std::decay_t<F>&, Params..., std::decay_t<Vars>&...>
	void BindWeakLambda(Class* Object, F&& Functor, Vars&&... Payload) { UnrealStandIn::NeedsObject<Class>(); }
	template<typename Class, ESPMode M, typename F> requires std::is_invocable_r_v<Ret, std::decay_t<F>&, Params...>
	void BindSPLambda(const TSharedRef<Class, M>& Object, F&& Functor);

	template<typename Class, typename... Vars> [[nodiscard]] static TDelegate
	CreateUObject(Class* Object, UnrealStandIn::TMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload)
	{ UnrealStandIn::NeedsObject<Class>(); return {}; }
	template<typename Class, typename... Vars> [[nodiscard]] static TDelegate
	CreateUObject(Class* Object, UnrealStandIn::TConstMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload)
	{ UnrealStandIn::NeedsObject<Class>(); return {}; }
	template<typename Class, typename... Vars> [[nodiscard]] static TDelegate CreateUFunction(Class* Object, const FName& Function, Vars&&... Payload)
	{ UnrealStandIn::NeedsObject<Class>(); return {}; }
	template<typename Class, typename... Vars> [[nodiscard]] static TDelegate
	CreateRaw(Class* Object, UnrealStandIn::TMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, typename... Vars> [[nodiscard]] static TDelegate
	CreateRaw(const Class* Object, UnrealStandIn::TConstMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, ESPMode M, typename... Vars> [[nodiscard]] static TDelegate
	CreateSP(const TSharedRef<Class, M>& Object, UnrealStandIn::TMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, typename... Vars> [[nodiscard]] static TDelegate
	CreateSP(Class* Object, UnrealStandIn::TMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, typename... Vars> [[nodiscard]] static TDelegate
	CreateSP(const Class* Object, UnrealStandIn::TConstMethod<Class, Ret, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename... Vars> [[nodiscard]] static TDelegate CreateStatic(Ret (*Function)(Params..., std::decay_t<Vars>...), Vars&&... Payload);
	template<typename F, typename... Vars> requires std::is_invocable_r_v<Ret, std::decay_t<F>&, Params..., std::decay_t<Vars>&...>
	[[nodiscard]] static TDelegate CreateLambda(F&& Functor, Vars&&... Payload);
	template<typename Class, typename F, typename... Vars> requires std::is_invocable_r_v<Ret, std::decay_t<F>&, Params..., std::decay_t<Vars>&...>
	[[nodiscard]] static TDelegate CreateWeakLambda(Class* Object, F&& Functor, Vars&&... Payload) { UnrealStandIn::NeedsObject<Class>(); return {}; }

	Ret Execute(Params... Arguments) const;
	bool ExecuteIfBound(Params... Arguments) const requires std::is_void_v<Ret>;
	bool IsBound() const;
	bool IsBoundToObject(const void* Object) const;
	void Unbind();
	FDelegateHandle GetHandle() const;
	UObject* GetUObject() const;
};

template<typename... Params, typename UserPolicy> class TMulticastDelegate<void(Params...), UserPolicy>
{
public:
	typedef TDelegate<void(Params...), UserPolicy> FDelegate;

	FDelegateHandle Add(const FDelegate& Delegate);
	FDelegateHandle Add(FDelegate&& Delegate);
	template<typename Class, typename... Vars>
	FDelegateHandle AddUObject(Class* Object, UnrealStandIn::TMethod<Class, void, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload)
	{ UnrealStandIn::NeedsObject<Class>(); return {}; }
	template<typename Class, typename... Vars>
	FDelegateHandle AddUObject(Class* Object, UnrealStandIn::TConstMethod<Class, void, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload)
	{ UnrealStandIn::NeedsObject<Class>(); return {}; }
	template<typename Class, typename... Vars> FDelegateHandle AddUFunction(Class* Object, const FName& Function, Vars&&... Payload)
	{ UnrealStandIn::NeedsObject<Class>(); return {}; }
	template<typename Class, typename... Vars>
	FDelegateHandle AddRaw(Class* Object, UnrealStandIn::TMethod<Class, void, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, typename... Vars>
	FDelegateHandle AddRaw(const Class* Object, UnrealStandIn::TConstMethod<Class, void, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, ESPMode M, typename... Vars>
	FDelegateHandle AddSP(const TSharedRef<Class, M>& Object, UnrealStandIn::TMethod<Class, void, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename Class, typename... Vars>
	FDelegateHandle AddSP(Class* Object, UnrealStandIn::TMethod<Class, void, Params..., std::decay_t<Vars>...> Method, Vars&&... Payload);
	template<typename... Vars> FDelegateHandle AddStatic(void (*Function)(Params..., std::decay_t<Vars>...), Vars&&... Payload);
	template<typename F, typename... Vars> requires std::is_invocable_v<std::decay_t<F>&, Params..., std::decay_t<Vars>&...>
	FDelegateHandle AddLambda(F&& Functor, Vars&&... Payload);
	template<typename Class, typename F, typename... Vars> requires std::is_invocable_v<std::decay_t<F>&, Params..., std::decay_t<Vars>&...>
	FDelegateHandle AddWeakLambda(Class* Object, F&& Functor, Vars&&... Payload) { UnrealStandIn::NeedsObject<Class>(); return {}; }
	bool Remove(FDelegateHandle Handle);
	int32 RemoveAll(const void* Object);
	void Clear();
	bool IsBound() const;
	bool IsBoundToObject(const void* Object) const;
	void Broadcast(Params... Arguments) const;
};

// The names that the documentation uses for them.
template<typename Ret> using TBaseDelegate_NoParams = TDelegate<Ret()>;
template<typename Ret, typename... P> using TBaseDelegate_Params = TDelegate<Ret(P...)>;
template<typename Ret> using TMulticastDelegate_NoParams = TMulticastDelegate<Ret()>;
template<typename Ret> using TBaseMulticastDelegate_NoParams = TMulticastDelegate<Ret()>;
#define UNREAL_DELEGATE_ALIASES(Count) \
	template<typename Ret, typename... P> using TBaseDelegate_##Count = TDelegate<Ret(P...)>; \
	template<typename Ret, typename... P> using TMulticastDelegate_##Count = TMulticastDelegate<Ret(P...)>; \
	template<typename Ret, typename... P> using TBaseMulticastDelegate_##Count = TMulticastDelegate<Ret(P...)>;
UNREAL_DELEGATE_ALIASES(OneParam)
UNREAL_DELEGATE_ALIASES(TwoParams)
UNREAL_DELEGATE_ALIASES(ThreeParams)
UNREAL_DELEGATE_ALIASES(FourParams)
UNREAL_DELEGATE_ALIASES(FiveParams)
UNREAL_DELEGATE_ALIASES(SixParams)
UNREAL_DELEGATE_ALIASES(SevenParams)
UNREAL_DELEGATE_ALIASES(EightParams)
UNREAL_DELEGATE_ALIASES(NineParams)

#include "Delegates/DelegateCombinations.h"
