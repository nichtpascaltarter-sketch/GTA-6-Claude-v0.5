#pragma once

#include "CoreTypes.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

struct TStatId {};
class UObject;

#define DECLARE_STATS_GROUP(Text, Group, Category) struct FStatGroup_##Group {}
#define DECLARE_CYCLE_STAT(Text, Stat, Group) static_assert(sizeof(FStatGroup_##Group) > 0); struct FStat_##Stat {}
#define DECLARE_CYCLE_STAT_EXTERN(Text, Stat, Group, Api) DECLARE_CYCLE_STAT(Text, Stat, Group)
#define DECLARE_DWORD_COUNTER_STAT(Text, Stat, Group) DECLARE_CYCLE_STAT(Text, Stat, Group)
#define DECLARE_FLOAT_COUNTER_STAT(Text, Stat, Group) DECLARE_CYCLE_STAT(Text, Stat, Group)
#define DECLARE_DWORD_ACCUMULATOR_STAT(Text, Stat, Group) DECLARE_CYCLE_STAT(Text, Stat, Group)
#define DECLARE_MEMORY_STAT(Text, Stat, Group) DECLARE_CYCLE_STAT(Text, Stat, Group)
#define DEFINE_STAT(Stat)
#define SCOPE_CYCLE_COUNTER(Stat) FStat_##Stat UE_JOIN(CycleCounter_, __LINE__); (void)UE_JOIN(CycleCounter_, __LINE__)
#define QUICK_SCOPE_CYCLE_COUNTER(Stat) struct FStat_##Stat {} UE_JOIN(CycleCounter_, __LINE__); (void)UE_JOIN(CycleCounter_, __LINE__)
#define RETURN_QUICK_DECLARE_CYCLE_STAT(Stat, Group) return TStatId()
#define GET_STATID(Stat) (TStatId())
#define INC_DWORD_STAT(Stat) (void)sizeof(FStat_##Stat)
#define DEC_DWORD_STAT(Stat) (void)sizeof(FStat_##Stat)
#define INC_DWORD_STAT_BY(Stat, Amount) (void)(sizeof(FStat_##Stat) + (Amount))
#define DEC_DWORD_STAT_BY(Stat, Amount) (void)(sizeof(FStat_##Stat) + (Amount))
#define SET_DWORD_STAT(Stat, Amount) (void)(sizeof(FStat_##Stat) + (Amount))
#define SET_FLOAT_STAT(Stat, Amount) (void)(sizeof(FStat_##Stat) + (Amount))
#define CSV_SCOPED_TIMING_STAT(Category, Stat)
#define CSV_DEFINE_CATEGORY(Category, bEnabled)
#define CSV_CUSTOM_STAT(Category, Stat, Value, Operation) (void)(Value)
