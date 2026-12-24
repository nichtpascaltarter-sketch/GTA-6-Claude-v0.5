#pragma once

#include "Containers/UnrealString.h"
#include "Internationalization/Text.h"

struct FGenericPlatformMemory
{
#include "more/FGenericPlatformMemory.inl"
};
struct FPlatformMemory : public FGenericPlatformMemory {};
