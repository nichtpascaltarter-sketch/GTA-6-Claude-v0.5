// The macros that declare delegate types.
#pragma once

#include "Delegates/Delegate.h"
#include "UObject/ScriptDelegates.h"

#define UNREAL_DELEGATE(Name, Ret, ...) typedef TDelegate<Ret(__VA_ARGS__)> Name
#define UNREAL_MULTICAST(Name, ...) typedef TMulticastDelegate<void(__VA_ARGS__)> Name
#define UNREAL_TS_MULTICAST(Name, ...) typedef TMulticastDelegate<void(__VA_ARGS__), FDefaultTSDelegateUserPolicy> Name
// An event may be sent only by the class that owns it.
#define UNREAL_EVENT(Owner, Name, ...) \
	class Name : public TMulticastDelegate<void(__VA_ARGS__)> \
	{ \
		friend class Owner; \
		using TMulticastDelegate<void(__VA_ARGS__)>::Broadcast; \
		using TMulticastDelegate<void(__VA_ARGS__)>::Clear; \
	}
#define UNREAL_DYNAMIC(Name, Ret, ...) \
	class Name : public UnrealStandIn::TDynamicDelegate<Ret(__VA_ARGS__)> \
	{ \
	public: \
		Name() = default; \
		explicit Name(const FScriptDelegate&) {} \
	}
#define UNREAL_DYNAMIC_MULTICAST(Name, ...) \
	class Name : public UnrealStandIn::TDynamicMulticastDelegate<void(__VA_ARGS__)> \
	{ \
	public: \
		Name() = default; \
	}

#define DECLARE_DELEGATE(Name) UNREAL_DELEGATE(Name, void)
#define DECLARE_DELEGATE_RetVal(Ret, Name) UNREAL_DELEGATE(Name, Ret)
#define DECLARE_MULTICAST_DELEGATE(Name) UNREAL_MULTICAST(Name)
#define DECLARE_TS_MULTICAST_DELEGATE(Name) UNREAL_TS_MULTICAST(Name)
#define DECLARE_EVENT(Owner, Name) UNREAL_EVENT(Owner, Name)
#define DECLARE_DYNAMIC_DELEGATE(Name) UNREAL_DYNAMIC(Name, void)
#define DECLARE_DYNAMIC_DELEGATE_RetVal(Ret, Name) UNREAL_DYNAMIC(Name, Ret)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE(Name) UNREAL_DYNAMIC_MULTICAST(Name)
#define DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE(Name, Owner, Member) UNREAL_DYNAMIC_MULTICAST(Name)
#define DECLARE_DELEGATE_OneParam(Name, T1) UNREAL_DELEGATE(Name, void, T1)
#define DECLARE_DELEGATE_RetVal_OneParam(Ret, Name, T1) UNREAL_DELEGATE(Name, Ret, T1)
#define DECLARE_MULTICAST_DELEGATE_OneParam(Name, T1) UNREAL_MULTICAST(Name, T1)
#define DECLARE_TS_MULTICAST_DELEGATE_OneParam(Name, T1) UNREAL_TS_MULTICAST(Name, T1)
#define DECLARE_EVENT_OneParam(Owner, Name, T1) UNREAL_EVENT(Owner, Name, T1)
#define DECLARE_DYNAMIC_DELEGATE_OneParam(Name, T1, N1) UNREAL_DYNAMIC(Name, void, T1 N1)
#define DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(Ret, Name, T1, N1) UNREAL_DYNAMIC(Name, Ret, T1 N1)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(Name, T1, N1) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1)
#define DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_OneParam(Name, Owner, Member, T1, N1) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1)
#define DECLARE_DELEGATE_TwoParams(Name, T1, T2) UNREAL_DELEGATE(Name, void, T1, T2)
#define DECLARE_DELEGATE_RetVal_TwoParams(Ret, Name, T1, T2) UNREAL_DELEGATE(Name, Ret, T1, T2)
#define DECLARE_MULTICAST_DELEGATE_TwoParams(Name, T1, T2) UNREAL_MULTICAST(Name, T1, T2)
#define DECLARE_TS_MULTICAST_DELEGATE_TwoParams(Name, T1, T2) UNREAL_TS_MULTICAST(Name, T1, T2)
#define DECLARE_EVENT_TwoParams(Owner, Name, T1, T2) UNREAL_EVENT(Owner, Name, T1, T2)
#define DECLARE_DYNAMIC_DELEGATE_TwoParams(Name, T1, N1, T2, N2) UNREAL_DYNAMIC(Name, void, T1 N1, T2 N2)
#define DECLARE_DYNAMIC_DELEGATE_RetVal_TwoParams(Ret, Name, T1, N1, T2, N2) UNREAL_DYNAMIC(Name, Ret, T1 N1, T2 N2)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(Name, T1, N1, T2, N2) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2)
#define DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_TwoParams(Name, Owner, Member, T1, N1, T2, N2) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2)
#define DECLARE_DELEGATE_ThreeParams(Name, T1, T2, T3) UNREAL_DELEGATE(Name, void, T1, T2, T3)
#define DECLARE_DELEGATE_RetVal_ThreeParams(Ret, Name, T1, T2, T3) UNREAL_DELEGATE(Name, Ret, T1, T2, T3)
#define DECLARE_MULTICAST_DELEGATE_ThreeParams(Name, T1, T2, T3) UNREAL_MULTICAST(Name, T1, T2, T3)
#define DECLARE_TS_MULTICAST_DELEGATE_ThreeParams(Name, T1, T2, T3) UNREAL_TS_MULTICAST(Name, T1, T2, T3)
#define DECLARE_EVENT_ThreeParams(Owner, Name, T1, T2, T3) UNREAL_EVENT(Owner, Name, T1, T2, T3)
#define DECLARE_DYNAMIC_DELEGATE_ThreeParams(Name, T1, N1, T2, N2, T3, N3) UNREAL_DYNAMIC(Name, void, T1 N1, T2 N2, T3 N3)
#define DECLARE_DYNAMIC_DELEGATE_RetVal_ThreeParams(Ret, Name, T1, N1, T2, N2, T3, N3) UNREAL_DYNAMIC(Name, Ret, T1 N1, T2 N2, T3 N3)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(Name, T1, N1, T2, N2, T3, N3) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3)
#define DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_ThreeParams(Name, Owner, Member, T1, N1, T2, N2, T3, N3) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3)
#define DECLARE_DELEGATE_FourParams(Name, T1, T2, T3, T4) UNREAL_DELEGATE(Name, void, T1, T2, T3, T4)
#define DECLARE_DELEGATE_RetVal_FourParams(Ret, Name, T1, T2, T3, T4) UNREAL_DELEGATE(Name, Ret, T1, T2, T3, T4)
#define DECLARE_MULTICAST_DELEGATE_FourParams(Name, T1, T2, T3, T4) UNREAL_MULTICAST(Name, T1, T2, T3, T4)
#define DECLARE_TS_MULTICAST_DELEGATE_FourParams(Name, T1, T2, T3, T4) UNREAL_TS_MULTICAST(Name, T1, T2, T3, T4)
#define DECLARE_EVENT_FourParams(Owner, Name, T1, T2, T3, T4) UNREAL_EVENT(Owner, Name, T1, T2, T3, T4)
#define DECLARE_DYNAMIC_DELEGATE_FourParams(Name, T1, N1, T2, N2, T3, N3, T4, N4) UNREAL_DYNAMIC(Name, void, T1 N1, T2 N2, T3 N3, T4 N4)
#define DECLARE_DYNAMIC_DELEGATE_RetVal_FourParams(Ret, Name, T1, N1, T2, N2, T3, N3, T4, N4) UNREAL_DYNAMIC(Name, Ret, T1 N1, T2 N2, T3 N3, T4 N4)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(Name, T1, N1, T2, N2, T3, N3, T4, N4) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4)
#define DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_FourParams(Name, Owner, Member, T1, N1, T2, N2, T3, N3, T4, N4) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4)
#define DECLARE_DELEGATE_FiveParams(Name, T1, T2, T3, T4, T5) UNREAL_DELEGATE(Name, void, T1, T2, T3, T4, T5)
#define DECLARE_DELEGATE_RetVal_FiveParams(Ret, Name, T1, T2, T3, T4, T5) UNREAL_DELEGATE(Name, Ret, T1, T2, T3, T4, T5)
#define DECLARE_MULTICAST_DELEGATE_FiveParams(Name, T1, T2, T3, T4, T5) UNREAL_MULTICAST(Name, T1, T2, T3, T4, T5)
#define DECLARE_TS_MULTICAST_DELEGATE_FiveParams(Name, T1, T2, T3, T4, T5) UNREAL_TS_MULTICAST(Name, T1, T2, T3, T4, T5)
#define DECLARE_EVENT_FiveParams(Owner, Name, T1, T2, T3, T4, T5) UNREAL_EVENT(Owner, Name, T1, T2, T3, T4, T5)
#define DECLARE_DYNAMIC_DELEGATE_FiveParams(Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5) UNREAL_DYNAMIC(Name, void, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5)
#define DECLARE_DYNAMIC_DELEGATE_RetVal_FiveParams(Ret, Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5) UNREAL_DYNAMIC(Name, Ret, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5)
#define DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_FiveParams(Name, Owner, Member, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5)
#define DECLARE_DELEGATE_SixParams(Name, T1, T2, T3, T4, T5, T6) UNREAL_DELEGATE(Name, void, T1, T2, T3, T4, T5, T6)
#define DECLARE_DELEGATE_RetVal_SixParams(Ret, Name, T1, T2, T3, T4, T5, T6) UNREAL_DELEGATE(Name, Ret, T1, T2, T3, T4, T5, T6)
#define DECLARE_MULTICAST_DELEGATE_SixParams(Name, T1, T2, T3, T4, T5, T6) UNREAL_MULTICAST(Name, T1, T2, T3, T4, T5, T6)
#define DECLARE_TS_MULTICAST_DELEGATE_SixParams(Name, T1, T2, T3, T4, T5, T6) UNREAL_TS_MULTICAST(Name, T1, T2, T3, T4, T5, T6)
#define DECLARE_EVENT_SixParams(Owner, Name, T1, T2, T3, T4, T5, T6) UNREAL_EVENT(Owner, Name, T1, T2, T3, T4, T5, T6)
#define DECLARE_DYNAMIC_DELEGATE_SixParams(Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6) UNREAL_DYNAMIC(Name, void, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6)
#define DECLARE_DYNAMIC_DELEGATE_RetVal_SixParams(Ret, Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6) UNREAL_DYNAMIC(Name, Ret, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_SixParams(Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6)
#define DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_SixParams(Name, Owner, Member, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6)
#define DECLARE_DELEGATE_SevenParams(Name, T1, T2, T3, T4, T5, T6, T7) UNREAL_DELEGATE(Name, void, T1, T2, T3, T4, T5, T6, T7)
#define DECLARE_DELEGATE_RetVal_SevenParams(Ret, Name, T1, T2, T3, T4, T5, T6, T7) UNREAL_DELEGATE(Name, Ret, T1, T2, T3, T4, T5, T6, T7)
#define DECLARE_MULTICAST_DELEGATE_SevenParams(Name, T1, T2, T3, T4, T5, T6, T7) UNREAL_MULTICAST(Name, T1, T2, T3, T4, T5, T6, T7)
#define DECLARE_TS_MULTICAST_DELEGATE_SevenParams(Name, T1, T2, T3, T4, T5, T6, T7) UNREAL_TS_MULTICAST(Name, T1, T2, T3, T4, T5, T6, T7)
#define DECLARE_EVENT_SevenParams(Owner, Name, T1, T2, T3, T4, T5, T6, T7) UNREAL_EVENT(Owner, Name, T1, T2, T3, T4, T5, T6, T7)
#define DECLARE_DYNAMIC_DELEGATE_SevenParams(Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7) UNREAL_DYNAMIC(Name, void, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7)
#define DECLARE_DYNAMIC_DELEGATE_RetVal_SevenParams(Ret, Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7) UNREAL_DYNAMIC(Name, Ret, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_SevenParams(Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7)
#define DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_SevenParams(Name, Owner, Member, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7)
#define DECLARE_DELEGATE_EightParams(Name, T1, T2, T3, T4, T5, T6, T7, T8) UNREAL_DELEGATE(Name, void, T1, T2, T3, T4, T5, T6, T7, T8)
#define DECLARE_DELEGATE_RetVal_EightParams(Ret, Name, T1, T2, T3, T4, T5, T6, T7, T8) UNREAL_DELEGATE(Name, Ret, T1, T2, T3, T4, T5, T6, T7, T8)
#define DECLARE_MULTICAST_DELEGATE_EightParams(Name, T1, T2, T3, T4, T5, T6, T7, T8) UNREAL_MULTICAST(Name, T1, T2, T3, T4, T5, T6, T7, T8)
#define DECLARE_TS_MULTICAST_DELEGATE_EightParams(Name, T1, T2, T3, T4, T5, T6, T7, T8) UNREAL_TS_MULTICAST(Name, T1, T2, T3, T4, T5, T6, T7, T8)
#define DECLARE_EVENT_EightParams(Owner, Name, T1, T2, T3, T4, T5, T6, T7, T8) UNREAL_EVENT(Owner, Name, T1, T2, T3, T4, T5, T6, T7, T8)
#define DECLARE_DYNAMIC_DELEGATE_EightParams(Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7, T8, N8) UNREAL_DYNAMIC(Name, void, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7, T8 N8)
#define DECLARE_DYNAMIC_DELEGATE_RetVal_EightParams(Ret, Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7, T8, N8) UNREAL_DYNAMIC(Name, Ret, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7, T8 N8)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_EightParams(Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7, T8, N8) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7, T8 N8)
#define DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_EightParams(Name, Owner, Member, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7, T8, N8) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7, T8 N8)
#define DECLARE_DELEGATE_NineParams(Name, T1, T2, T3, T4, T5, T6, T7, T8, T9) UNREAL_DELEGATE(Name, void, T1, T2, T3, T4, T5, T6, T7, T8, T9)
#define DECLARE_DELEGATE_RetVal_NineParams(Ret, Name, T1, T2, T3, T4, T5, T6, T7, T8, T9) UNREAL_DELEGATE(Name, Ret, T1, T2, T3, T4, T5, T6, T7, T8, T9)
#define DECLARE_MULTICAST_DELEGATE_NineParams(Name, T1, T2, T3, T4, T5, T6, T7, T8, T9) UNREAL_MULTICAST(Name, T1, T2, T3, T4, T5, T6, T7, T8, T9)
#define DECLARE_TS_MULTICAST_DELEGATE_NineParams(Name, T1, T2, T3, T4, T5, T6, T7, T8, T9) UNREAL_TS_MULTICAST(Name, T1, T2, T3, T4, T5, T6, T7, T8, T9)
#define DECLARE_EVENT_NineParams(Owner, Name, T1, T2, T3, T4, T5, T6, T7, T8, T9) UNREAL_EVENT(Owner, Name, T1, T2, T3, T4, T5, T6, T7, T8, T9)
#define DECLARE_DYNAMIC_DELEGATE_NineParams(Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7, T8, N8, T9, N9) UNREAL_DYNAMIC(Name, void, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7, T8 N8, T9 N9)
#define DECLARE_DYNAMIC_DELEGATE_RetVal_NineParams(Ret, Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7, T8, N8, T9, N9) UNREAL_DYNAMIC(Name, Ret, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7, T8 N8, T9 N9)
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_NineParams(Name, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7, T8, N8, T9, N9) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7, T8 N8, T9 N9)
#define DECLARE_DYNAMIC_MULTICAST_SPARSE_DELEGATE_NineParams(Name, Owner, Member, T1, N1, T2, N2, T3, N3, T4, N4, T5, N5, T6, N6, T7, N7, T8, N8, T9, N9) UNREAL_DYNAMIC_MULTICAST(Name, T1 N1, T2 N2, T3 N3, T4 N4, T5 N5, T6 N6, T7 N7, T8 N8, T9 N9)

DECLARE_DELEGATE(FSimpleDelegate);
DECLARE_MULTICAST_DELEGATE(FSimpleMulticastDelegate);
