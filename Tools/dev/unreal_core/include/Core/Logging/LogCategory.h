#pragma once

#include "Logging/LogVerbosity.h"
#include "UObject/NameTypes.h"

struct FLogCategoryBase
{
	const FName GetCategoryName() const;
	ELogVerbosity::Type GetVerbosity() const;
	void SetVerbosity(ELogVerbosity::Type Verbosity);
	bool IsSuppressed(ELogVerbosity::Type Verbosity) const;
};
template<ELogVerbosity::Type Default, ELogVerbosity::Type CompileTime> struct FLogCategory : FLogCategoryBase {};
