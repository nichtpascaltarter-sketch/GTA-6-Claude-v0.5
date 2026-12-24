#pragma once

#include "Logging/LogMacros.h"

namespace UnrealStandIn
{
	template<SIZE_T N, typename... Args> void LogFields(const char (&Text)[N], Args&&... Arguments);
	template<SIZE_T N, typename... Args> void LogFields(const TCHAR (&Text)[N], Args&&... Arguments);
}
#define UE_LOGFMT(Category, Level, Text, ...) \
	do { ::UnrealStandIn::Log(Category, ELogVerbosity::Level); ::UnrealStandIn::LogFields(Text, ##__VA_ARGS__); } while (0)
