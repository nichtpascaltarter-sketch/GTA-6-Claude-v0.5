#pragma once

#include "Containers/UnrealString.h"
#include "Internationalization/Text.h"

struct FGenericPlatformTime
{
#include "more/FGenericPlatformTime.inl"
};
struct FPlatformTime : public FGenericPlatformTime {};
