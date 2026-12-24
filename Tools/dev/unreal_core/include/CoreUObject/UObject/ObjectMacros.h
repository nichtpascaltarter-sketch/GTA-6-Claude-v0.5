// The words that Unreal's header tool reads. For the compiler most of them are nothing.
#pragma once

#include "CoreTypes.h"
#include "Misc/EnumClassFlags.h"

#define UCLASS(...)
#define USTRUCT(...)
#define UENUM(...)
#define UINTERFACE(...)
#define UPROPERTY(...)
#define UFUNCTION(...)
#define UDELEGATE(...)
#define UMETA(...)
#define UPARAM(...)

// Each X.generated.h, made by unreal_check.py for this run, defines one body for each line that holds this word.
#define UNREAL_BODY_OF(File, Line) UE_JOIN(UE_JOIN(UnrealBody_, File), UE_JOIN(_, Line))
#define GENERATED_BODY(...) UNREAL_BODY_OF(UNREAL_FILE, __LINE__)
#define GENERATED_UCLASS_BODY(...) UNREAL_BODY_OF(UNREAL_FILE, __LINE__) public:
#define GENERATED_USTRUCT_BODY(...) GENERATED_BODY()
#define GENERATED_UINTERFACE_BODY(...) GENERATED_BODY()
#define GENERATED_IINTERFACE_BODY(...) GENERATED_BODY()

enum EObjectFlags
{
	RF_NoFlags = 0x00000000, RF_Public = 0x00000001, RF_Standalone = 0x00000002, RF_MarkAsNative = 0x00000004,
	RF_Transactional = 0x00000008, RF_ClassDefaultObject = 0x00000010, RF_ArchetypeObject = 0x00000020, RF_Transient = 0x00000040,
	RF_MarkAsRootSet = 0x00000080, RF_NeedInitialization = 0x00000200, RF_NeedLoad = 0x00000400, RF_NeedPostLoad = 0x00001000,
	RF_NeedPostLoadSubobjects = 0x00002000, RF_NewerVersionExists = 0x00004000, RF_BeginDestroyed = 0x00008000,
	RF_FinishDestroyed = 0x00010000, RF_BeingRegenerated = 0x00020000, RF_DefaultSubObject = 0x00040000, RF_WasLoaded = 0x00080000,
	RF_TextExportTransient = 0x00100000, RF_LoadCompleted = 0x00200000, RF_DuplicateTransient = 0x02000000,
	RF_NonPIEDuplicateTransient = 0x08000000, RF_AllFlags = 0x0fffffff
};
ENUM_CLASS_FLAGS(EObjectFlags);

enum ELoadFlags
{
	LOAD_None = 0x00000000, LOAD_Async = 0x00000001, LOAD_NoWarn = 0x00000002, LOAD_EditorOnly = 0x00000004,
	LOAD_Verify = 0x00000010, LOAD_NoVerify = 0x00000040, LOAD_Quiet = 0x00002000, LOAD_DisableDependencyPreloading = 0x00010000
};
enum EClassFlags : uint32
{
	CLASS_None = 0x00000000u, CLASS_Abstract = 0x00000001u, CLASS_DefaultConfig = 0x00000002u, CLASS_Config = 0x00000004u,
	CLASS_Transient = 0x00000008u, CLASS_Native = 0x00000080u, CLASS_Interface = 0x00004000u, CLASS_Const = 0x00010000u,
	CLASS_CompiledFromBlueprint = 0x00040000u, CLASS_Deprecated = 0x02000000u, CLASS_Hidden = 0x10000000u, CLASS_NewerVersionExists = 0x80000000u
};
ENUM_CLASS_FLAGS(EClassFlags);

