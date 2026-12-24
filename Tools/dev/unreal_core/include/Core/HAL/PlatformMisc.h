#pragma once

#include "Containers/UnrealString.h"
#include "Internationalization/Text.h"

struct FGenericPlatformMisc
{
#include "more/FGenericPlatformMisc.inl"
};
struct FPlatformMisc : public FGenericPlatformMisc {};
