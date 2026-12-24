#pragma once
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Director/BLRecorder.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BLDirector.generated.h"

class ACameraActor;
class FBLStep;
class FJsonObject;
class FJsonValue;
struct FBLStage;
namespace bl
{
struct Plan;
}

// Plays a test plan without anybody at the PC and writes down what happened. Exists only when the game was started with
//   -BLPlan=<file> -BLOut=<folder>
// The folder gets result.json, the pictures and one table of frame times per recording. The program then ends with
// 0 everything good, 10 a step failed, 11 the map did not start in time, 12 a mistake in the plan or the arguments.
UCLASS()
class UBLDirector : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

private:
    bool Tick(float GameSeconds);
    // The game this frame; false while the map is not running yet
    bool Look(FBLStage& S, double GameSeconds);
    void Prepare(const FBLStage& S);
    void BeginStep(FBLStage& S);
    void EndStep(FBLStage& S, bool bGood);
    void WriteResult(const TCHAR* State, int32 Code) const;
    void Finish(int32 Code);

    TSharedPtr<bl::Plan> Plan;
    TSharedPtr<FBLStep> Step;
    TSharedPtr<FJsonObject> Facts;   // of the running step
    TArray<TSharedPtr<FJsonValue>> Rows;
    FBLRecorder Recorder;

    UPROPERTY()
    TObjectPtr<ACameraActor> Camera;

    FTSTicker::FDelegateHandle Ticker;
    FString Folder;
    FString Trouble;   // why nothing more can be done
    double Started = 0.0, StepStarted = 0.0;
    int32 Next = 0;
    int32 Recordings = 0;
    int64 Frames = 0;
    bool bOffscreen = false, bPrepared = false, bAllGood = true, bOver = false;
};
