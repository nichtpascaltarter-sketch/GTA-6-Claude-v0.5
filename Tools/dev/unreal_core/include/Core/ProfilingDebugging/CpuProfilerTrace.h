#pragma once

#include "CoreTypes.h"

#define TRACE_CPUPROFILER_EVENT_SCOPE(Name) (void)#Name
#define TRACE_CPUPROFILER_EVENT_SCOPE_STR(Name) (void)(Name)
#define TRACE_CPUPROFILER_EVENT_SCOPE_TEXT(Name) (void)(Name)
#define TRACE_BOOKMARK(Format, ...) (void)(Format)
