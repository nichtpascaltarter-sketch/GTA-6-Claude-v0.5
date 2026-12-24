#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BLEditorTools.generated.h"

// What Unreal's Python lacks: unreal.BLEditorTools.<name in snake case>()
UCLASS()
class UBLEditorTools : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    // Waits until every mesh, texture and shader that was asked for is built
    UFUNCTION(BlueprintCallable, Category = "Borderline")
    static void FinishBuildingAssets();

    // What is still being built: assets and shader jobs
    UFUNCTION(BlueprintCallable, Category = "Borderline")
    static int32 AssetsBeingBuilt();

    // Ends the editor with this exit code once the script has returned
    UFUNCTION(BlueprintCallable, Category = "Borderline")
    static void ExitWithCode(int32 Code);
};
