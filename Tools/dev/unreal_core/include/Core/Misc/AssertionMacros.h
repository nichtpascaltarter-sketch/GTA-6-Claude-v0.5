#pragma once

#include "HAL/Platform.h"
#include "Misc/VarArgs.h"

#define check(Expression) do { (void)!!(Expression); } while (0)
#define checkCode(Code) do { Code; } while (0)
#define checkf(Expression, Format, ...) do { (void)!!(Expression); ::UnrealStandIn::Print(Format, ##__VA_ARGS__); } while (0)
#define checkNoEntry() do { } while (0)
#define checkNoReentry() do { } while (0)
#define checkNoRecursion() do { } while (0)
#define checkSlow(Expression) check(Expression)
#define checkfSlow(Expression, Format, ...) checkf(Expression, Format, ##__VA_ARGS__)
#define verify(Expression) check(Expression)
#define verifyf(Expression, Format, ...) checkf(Expression, Format, ##__VA_ARGS__)
#define unimplemented() do { } while (0)

#define ensure(Expression) (!!(Expression))
#define ensureAlways(Expression) (!!(Expression))
#define ensureMsgf(Expression, Format, ...) (!!(Expression) || ::UnrealStandIn::Print(Format, ##__VA_ARGS__))
#define ensureAlwaysMsgf(Expression, Format, ...) ensureMsgf(Expression, Format, ##__VA_ARGS__)
