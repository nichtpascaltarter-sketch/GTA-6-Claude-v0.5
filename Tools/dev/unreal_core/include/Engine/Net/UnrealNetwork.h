// Which members a class sends over the network. OutLifetimeProps is the parameter of GetLifetimeReplicatedProps.
#pragma once

#include "CoreMinimal.h"

#define DOREPLIFETIME(Class, Member) \
	{ static_assert(sizeof(((Class*)nullptr)->Member) > 0); (void)OutLifetimeProps.Num(); }
#define DOREPLIFETIME_CONDITION(Class, Member, Condition) { DOREPLIFETIME(Class, Member) (void)(Condition); }
#define DOREPLIFETIME_CONDITION_NOTIFY(Class, Member, Condition, Notify) { DOREPLIFETIME(Class, Member) (void)(Condition); (void)(Notify); }
#define DOREPLIFETIME_WITH_PARAMS_FAST(Class, Member, Params) { DOREPLIFETIME(Class, Member) (void)(Params); }
#define MARK_PROPERTY_DIRTY_FROM_NAME(Class, Member, Object) \
	{ static_assert(sizeof(((Class*)nullptr)->Member) > 0); const Class* Changed = (Object); (void)Changed; }
