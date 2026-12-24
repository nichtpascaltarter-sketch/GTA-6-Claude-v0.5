#pragma once
#include "CoreMinimal.h"

class ABLPlayerController;
class ACameraActor;
class APawn;
class FJsonObject;
class UWorld;
namespace bl
{
struct PlanStep;
}

// The game as a step sees it in this frame
struct FBLStage
{
    UWorld* World = nullptr;
    ABLPlayerController* Player = nullptr;
    APawn* Pawn = nullptr;
    ACameraActor* Camera = nullptr;   // the plan's own camera
    double GameSeconds = 0.0;         // since the last frame, on the game's clock
    double RealSeconds = 0.0;         // since the step began, on the real one
    FString Folder;                   // where pictures go
    FJsonObject* Facts = nullptr;     // what the step found out, for the result
};

enum class EBLStep : uint8
{
    Running,
    Good,
    Bad
};

// One step of a test plan while it runs
class FBLStep
{
public:
    virtual ~FBLStep() = default;
    virtual void Begin(FBLStage&) {}
    virtual EBLStep Tick(FBLStage& S) = 0;   // every frame until it is good or bad
    virtual void End(FBLStage&) {}
    FString Problem;                         // why it is bad

    static TSharedRef<FBLStep> Make(const bl::PlanStep& P);
};
