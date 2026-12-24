#pragma once

#include "HAL/Platform.h"

enum { INDEX_NONE = -1 };
enum { UNICODE_BOM = 0xfeff };

enum EForceInit { ForceInit, ForceInitToZero };
enum ENoInit { NoInit };
enum EInPlace { InPlace };
enum EConstEval { ConstEval };

struct FNoopStruct {};

// For signatures that the documentation shows; our code never makes one.
class FVTableHelper;
struct FIntrusiveUnsetOptionalState;

#define UE_JOIN_FIRST(A, B) A##B
#define UE_JOIN(A, B) UE_JOIN_FIRST(A, B)
#define PREPROCESSOR_JOIN(A, B) UE_JOIN(A, B)
#define UE_STRINGIZE_FIRST(x) #x
#define UE_STRINGIZE(x) UE_STRINGIZE_FIRST(x)
#define PREPROCESSOR_TO_STRING(x) UE_STRINGIZE(x)
#define UE_SOURCE_LOCATION TEXT(__FILE__)
#define UE_NONCOPYABLE(Type) \
	Type(Type&&) = delete; \
	Type(const Type&) = delete; \
	Type& operator=(const Type&) = delete; \
	Type& operator=(Type&&) = delete;
