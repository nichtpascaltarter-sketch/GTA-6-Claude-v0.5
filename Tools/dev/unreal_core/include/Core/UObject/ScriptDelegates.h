// Delegates that Blueprints see. Methods bound to them must be UFUNCTIONs with exactly the delegate's signature.
#pragma once

#include "Delegates/IDelegateInstance.h"
#include "UObject/NameTypes.h"

class UObject;
class UObjectBase;

class FScriptDelegate
{
public:
	void BindUFunction(UObject* Object, const FName& Function);
	bool IsBound() const;
	void Unbind();
	void Clear();
	UObject* GetUObject();
	FName GetFunctionName() const;
	bool operator==(const FScriptDelegate&) const;
};

namespace UnrealStandIn
{
	template<typename Signature> class TDynamicDelegate;
	template<typename Ret, typename... Params> class TDynamicDelegate<Ret(Params...)> : public FScriptDelegate
	{
	public:
		template<typename Class> void __Internal_BindDynamic(Class* Object, Ret (std::type_identity_t<Class>::*Method)(Params...))
		{ static_assert(std::is_base_of_v<UObjectBase, Class>, "a dynamic delegate can only call a UObject"); }
		template<typename Class> void __Internal_BindDynamic(Class* Object, Ret (std::type_identity_t<Class>::*Method)(Params...) const)
		{ static_assert(std::is_base_of_v<UObjectBase, Class>, "a dynamic delegate can only call a UObject"); }
		Ret Execute(Params... Arguments) const;
		bool ExecuteIfBound(Params... Arguments) const requires std::is_void_v<Ret>;
	};

	template<typename Signature> class TDynamicMulticastDelegate;
	template<typename... Params> class TDynamicMulticastDelegate<void(Params...)>
	{
	public:
		typedef TDynamicDelegate<void(Params...)> FDelegate;
		template<typename Class> void __Internal_AddDynamic(Class* Object, void (std::type_identity_t<Class>::*Method)(Params...))
		{ static_assert(std::is_base_of_v<UObjectBase, Class>, "a dynamic delegate can only call a UObject"); }
		template<typename Class> void __Internal_AddDynamic(Class* Object, void (std::type_identity_t<Class>::*Method)(Params...) const)
		{ static_assert(std::is_base_of_v<UObjectBase, Class>, "a dynamic delegate can only call a UObject"); }
		template<typename Class> bool __Internal_IsAlreadyBound(Class* Object, void (std::type_identity_t<Class>::*Method)(Params...)) const;
		void Add(const FScriptDelegate& Delegate);
		void AddUnique(const FScriptDelegate& Delegate);
		void Remove(const FScriptDelegate& Delegate);
		void Remove(const UObject* Object, FName Function);
		void RemoveAll(const UObject* Object);
		bool Contains(const FScriptDelegate& Delegate) const;
		bool IsBound() const;
		void Clear();
		void Broadcast(Params... Arguments) const;
	};

	// A dynamic delegate whose parameters are not known: every binding is reported as not checked.
	class FUnknownDynamicDelegate
	{
	public:
		template<typename... Args> void __Internal_BindDynamic(Args&&...) UNREAL_NOTE("not checked: the parameters of this delegate");
		template<typename... Args> void __Internal_AddDynamic(Args&&...) UNREAL_NOTE("not checked: the parameters of this delegate");
		template<typename... Args> bool __Internal_IsAlreadyBound(Args&&...) const;
		template<typename... Args> void Broadcast(Args&&...) const UNREAL_NOTE("not checked: the parameters of this delegate");
		template<typename... Args> void Execute(Args&&...) const UNREAL_NOTE("not checked: the parameters of this delegate");
		template<typename... Args> bool ExecuteIfBound(Args&&...) const UNREAL_NOTE("not checked: the parameters of this delegate");
		void BindUFunction(UObject* Object, const FName& Function);
		void Add(const FScriptDelegate& Delegate);
		void AddUnique(const FScriptDelegate& Delegate);
		void Remove(const UObject* Object, FName Function);
		void RemoveAll(const UObject* Object);
		bool IsBound() const;
		void Unbind();
		void Clear();
	};
}

#define BindDynamic(Object, Method) __Internal_BindDynamic(Object, Method)
#define AddDynamic(Object, Method) __Internal_AddDynamic(Object, Method)
#define AddUniqueDynamic(Object, Method) __Internal_AddDynamic(Object, Method)
#define RemoveDynamic(Object, Method) __Internal_AddDynamic(Object, Method)
#define IsAlreadyBound(Object, Method) __Internal_IsAlreadyBound(Object, Method)
