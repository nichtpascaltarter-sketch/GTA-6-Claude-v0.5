#pragma once

#include "Containers/UnrealString.h"
#include "Internationalization/Text.h"

struct FGenericPlatformProcess
{
#include "more/FGenericPlatformProcess.inl"
};
struct FPlatformProcess : public FGenericPlatformProcess {};
