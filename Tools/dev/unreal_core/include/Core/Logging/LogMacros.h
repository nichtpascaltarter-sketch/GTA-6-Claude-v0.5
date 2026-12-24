#pragma once

#include "Logging/LogCategory.h"
#include "Misc/VarArgs.h"

#define DECLARE_LOG_CATEGORY_EXTERN(Name, Default, CompileTime) \
	extern struct FLogCategory##Name : public FLogCategory<ELogVerbosity::Default, ELogVerbosity::CompileTime> {} Name
#define DEFINE_LOG_CATEGORY(Name) FLogCategory##Name Name
#define DEFINE_LOG_CATEGORY_STATIC(Name, Default, CompileTime) \
	static struct FLogCategory##Name : public FLogCategory<ELogVerbosity::Default, ELogVerbosity::CompileTime> {} Name
#define DECLARE_LOG_CATEGORY_CLASS(Name, Default, CompileTime) DEFINE_LOG_CATEGORY_STATIC(Name, Default, CompileTime)
#define DEFINE_LOG_CATEGORY_CLASS(Class, Name) Class::FLogCategory##Name Class::Name

namespace UnrealStandIn
{
	// The first argument of UE_LOG is a category, the second a level.
	bool Log(const FLogCategoryBase& Category, ELogVerbosity::Type Level);
}
#define UE_LOG(Category, Level, Format, ...) \
	do { ::UnrealStandIn::Log(Category, ELogVerbosity::Level); ::UnrealStandIn::Print(Format, ##__VA_ARGS__); } while (0)
#define UE_CLOG(Condition, Category, Level, Format, ...) \
	do { if (Condition) { UE_LOG(Category, Level, Format, ##__VA_ARGS__); } } while (0)
#define UE_LOG_ACTIVE(Category, Level) (::UnrealStandIn::Log(Category, ELogVerbosity::Level))
#define UE_SUPPRESS(Category, Level, Code) do { if (UE_LOG_ACTIVE(Category, Level)) { Code; } } while (0)

DECLARE_LOG_CATEGORY_EXTERN(LogTemp, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogInit, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogCore, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogLoad, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogConsoleResponse, Display, All);
