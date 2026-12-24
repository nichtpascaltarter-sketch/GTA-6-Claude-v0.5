#include "Director/BLSteps.h"
#include "AssetCompilingManager.h"
#include "Borderline.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ContentStreaming.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "EngineUtils.h"
#include "Game/BLInput.h"
#include "Game/BLPlayerController.h"
#include "GameFramework/Pawn.h"
#include "HAL/FileManager.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInterface.h"
#include "PipelineStateCache.h"
#include "Serialization/Archive.h"
#include "ShaderCompiler.h"
#include "ShaderPipelineCache.h"
#include "UnrealClient.h"
#include "World/BLSky.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "bl/plan.h"

namespace
{
FString Text(std::string_view S) { return FString(UTF8_TO_TCHAR(std::string(S).c_str())); }
FVector Spot(const bl::MapPoint& P) { return BL::FromMap(P[0], P[1], P[2]); }

// Waits until everything the picture needs is there: map cells, meshes, textures, shaders and pipeline states
class FLoading
{
public:
    // Blocks until what is known to be missing has been built and loaded
    static void Finish(UWorld* World)
    {
        World->BlockTillLevelStreamingCompleted();
#if WITH_EDITOR
        UMaterialInterface::SubmitRemainingJobsForWorld(World, EMaterialShaderPrecompileMode::Default);
        FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        IStreamingManager::Get().StreamAllResources(60.0f);
    }

    // What is still missing; empty when nothing is
    static FString Missing(UWorld* World)
    {
#if WITH_EDITOR
        if (const int32 N = FAssetCompilingManager::Get().GetNumRemainingAssets(); N > 0)
        {
            return FString::Printf(TEXT("%d assets are being built"), N);
        }
        if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling())
        {
            return FString::Printf(TEXT("%d shader jobs"), GShaderCompilingManager->GetNumRemainingJobs());
        }
#endif
        UWorldPartitionSubsystem* Cells = World->GetSubsystem<UWorldPartitionSubsystem>();
        if (Cells && !Cells->IsAllStreamingCompleted())
        {
            return TEXT("map cells");
        }
        if (const int32 N = IStreamingManager::Get().GetNumWantingResources(); N > 0)
        {
            return FString::Printf(TEXT("%d textures and meshes"), N);
        }
        if (const uint32 N = PipelineStateCache::NumActivePrecacheRequests(); N > 0)
        {
            return FString::Printf(TEXT("%u pipeline states"), N);
        }
        if (const uint32 N = FShaderPipelineCache::NumPrecompilesRemaining(); N > 0)
        {
            return FString::Printf(TEXT("%u pipeline states of the cache"), N);
        }
        return FString();
    }

    // Every frame after a change of the view. True when nothing was missing for `Settle` frames in a row: light and
    // anti-aliasing need them to come to rest.
    bool Tick(UWorld* World, int32 Settle)
    {
        ++Frame;
        // The map loads its cells around the new view, which it only knows after some frames
        if (Frame == 1 || Frame == 10)
        {
            Finish(World);
        }
        Lacks = Missing(World);
        Quiet = Lacks.IsEmpty() ? Quiet + 1 : 0;
        return Quiet >= Settle;
    }

    FString Lacks;

private:
    int32 Frame = 0, Quiet = 0;
};

class FStepReady final : public FBLStep
{
public:
    explicit FStepReady(const bl::PlanStep& In) : P(In) {}

    virtual EBLStep Tick(FBLStage& S) override
    {
        if (Loading.Tick(S.World, P.settle))
        {
            return EBLStep::Good;
        }
        if (S.RealSeconds > P.seconds)
        {
            Problem = Loading.Lacks.IsEmpty() ? FString(TEXT("the picture did not settle in time")) : TEXT("still missing: ") + Loading.Lacks;
            return EBLStep::Bad;
        }
        return EBLStep::Running;
    }

private:
    const bl::PlanStep& P;
    FLoading Loading;
};

class FStepSky final : public FBLStep
{
public:
    explicit FStepSky(const bl::PlanStep& In) : P(In) {}

    virtual EBLStep Tick(FBLStage& S) override
    {
        ABLSky* Sky = ABLSky::Of(S.World);
        if (!Sky)
        {
            Problem = TEXT("the map has no sky (ABLSky)");
            return EBLStep::Bad;
        }
        if (!P.clock.empty() && !Sky->SetClock(Text(P.clock)))
        {
            Problem = TEXT("no such time: ") + Text(P.clock);
            return EBLStep::Bad;
        }
        Sky->ClockSpeed = P.clockSpeed.value_or(Sky->ClockSpeed);
        Sky->CloudCover = P.clouds.value_or(Sky->CloudCover);
        Sky->VisibilityM = P.visibilityM.value_or(Sky->VisibilityM);
        Sky->ExposureSteps = P.exposureSteps.value_or(Sky->ExposureSteps);
        Sky->Apply();
        S.Facts->SetStringField(TEXT("clock"), Sky->Clock());
        S.Facts->SetNumberField(TEXT("sun_elevation"), Sky->SunElevationDeg);
        S.Facts->SetNumberField(TEXT("ground_lux"), Sky->GroundLux);
        S.Facts->SetNumberField(TEXT("ev100"), Sky->ExposureEv100);
        return EBLStep::Good;
    }

private:
    const bl::PlanStep& P;
};

// Puts the player somewhere, feet on the given point
class FStepPlace final : public FBLStep
{
public:
    explicit FStepPlace(const bl::PlanStep& In) : P(In) {}

    virtual EBLStep Tick(FBLStage& S) override
    {
        const FVector Where = Spot(*P.at) + FVector(0.0, 0.0, S.Pawn->GetSimpleCollisionHalfHeight() + 2.0);
        const FRotator Way(0.0, BL::YawFromCompass(P.compassDeg), 0.0);
        if (!S.Pawn->TeleportTo(Where, Way))
        {
            Problem = TEXT("something stands there");
            return EBLStep::Bad;
        }
        S.Player->SetControlRotation(FRotator(P.pitchDeg, Way.Yaw, 0.0));
        S.Player->SetViewTarget(S.Pawn);
        return EBLStep::Good;
    }

private:
    const bl::PlanStep& P;
};

// A picture of exactly the size of the game's window: from a fixed camera, or as the player sees it
class FStepShot final : public FBLStep
{
public:
    explicit FStepShot(const bl::PlanStep& In) : P(In) {}

    virtual void Begin(FBLStage& S) override
    {
        File = S.Folder / Text(P.name) + TEXT(".png");
        IFileManager::Get().Delete(*File, false, true, true);
        if (!P.at)
        {
            S.Player->SetViewTarget(S.Pawn);
            return;
        }
        const FVector Where = Spot(*P.at);
        const FRotator Way = P.to ? (Spot(*P.to) - Where).Rotation() : FRotator(P.pitchDeg, BL::YawFromCompass(P.compassDeg), 0.0);
        S.Camera->SetActorLocationAndRotation(Where, Way);
        S.Camera->GetCameraComponent()->SetFieldOfView(static_cast<float>(P.fovDeg));
        S.Player->SetViewTarget(S.Camera);
    }

    virtual EBLStep Tick(FBLStage& S) override
    {
        if (!bAsked)
        {
            if (Loading.Tick(S.World, P.settle))
            {
                FScreenshotRequest::RequestScreenshot(File, false, false, false, FIntRect(), false);
                bAsked = true;
                AskedAt = S.RealSeconds;
            }
            else if (S.RealSeconds > P.seconds)
            {
                Problem = TEXT("still missing: ") + (Loading.Lacks.IsEmpty() ? FString(TEXT("time to settle")) : Loading.Lacks);
                return EBLStep::Bad;
            }
            return EBLStep::Running;
        }
        // The picture is written after the frame, by another thread
        const int64 Now = IFileManager::Get().FileSize(*File);
        Same = Now > 0 && Now == Size ? Same + 1 : 0;
        Size = Now;
        if (Same >= 10)
        {
            FIntPoint Pixels = PngSize(File);
            S.Facts->SetStringField(TEXT("file"), FPaths::GetCleanFilename(File));
            S.Facts->SetNumberField(TEXT("bytes"), static_cast<double>(Size));
            S.Facts->SetNumberField(TEXT("width"), Pixels.X);
            S.Facts->SetNumberField(TEXT("height"), Pixels.Y);
            return EBLStep::Good;
        }
        if (S.RealSeconds - AskedAt > 90.0)
        {
            Problem = TEXT("no picture was written");
            return EBLStep::Bad;
        }
        return EBLStep::Running;
    }

private:
    static FIntPoint PngSize(const FString& Path)
    {
        uint8 Head[24] = {};
        const TUniquePtr<FArchive> In(IFileManager::Get().CreateFileReader(*Path));
        if (!In || In->TotalSize() < 24)
        {
            return FIntPoint::ZeroValue;
        }
        In->Serialize(Head, 24);
        const auto Number = [&Head](int32 At) { return Head[At] << 24 | Head[At + 1] << 16 | Head[At + 2] << 8 | Head[At + 3]; };
        return FIntPoint(Number(16), Number(20));
    }

    const bl::PlanStep& P;
    FLoading Loading;
    FString File;
    bool bAsked = false;
    double AskedAt = 0.0;
    int64 Size = -1;
    int32 Same = 0;
};

// Holds real keys and moves the mouse, through the same way as a player's: tests the keys' table too
class FStepKeys final : public FBLStep
{
public:
    explicit FStepKeys(const bl::PlanStep& In) : P(In) {}

    virtual void Begin(FBLStage& S) override
    {
        for (const std::string& Name : P.keys)
        {
            const FKey Key(*Text(Name));
            if (!Key.IsValid())
            {
                Problem = TEXT("no such key: ") + Text(Name);
                return;
            }
            Send(S, Key, IE_Pressed, 1.0f);
        }
    }

    virtual EBLStep Tick(FBLStage& S) override
    {
        if (!Problem.IsEmpty())
        {
            return EBLStep::Bad;
        }
        Passed += S.GameSeconds;
        if (P.mouseRight != 0.0)
        {
            Send(S, EKeys::MouseX, IE_Axis, static_cast<float>(P.mouseRight * S.GameSeconds));
        }
        if (P.mouseUp != 0.0)
        {
            Send(S, EKeys::MouseY, IE_Axis, static_cast<float>(P.mouseUp * S.GameSeconds));
        }
        // (a press shorter than three frames can get lost)
        return Passed >= P.seconds && ++Frames >= 3 ? EBLStep::Good : EBLStep::Running;
    }

    virtual void End(FBLStage& S) override
    {
        for (const std::string& Name : P.keys)
        {
            const FKey Key(*Text(Name));
            if (Key.IsValid())
            {
                Send(S, Key, IE_Released, 0.0f);
            }
        }
    }

private:
    static void Send(FBLStage& S, const FKey& Key, EInputEvent What, float Amount)
    {
        S.Player->InputKey(FInputKeyEventArgs::CreateSimulated(Key, What, Amount, 1, INPUTDEVICEID_NONE, false, nullptr));
    }

    const bl::PlanStep& P;
    double Passed = 0.0;
    int32 Frames = 0;
};

// Walks along the corners of a way, by the same actions as a player's stick
class FStepWalk final : public FBLStep
{
public:
    explicit FStepWalk(const bl::PlanStep& In) : P(In) {}

    virtual void Begin(FBLStage& S) override
    {
        S.Player->SetViewTarget(S.Pawn);
        Last = BL::ToMap(S.Pawn->GetActorLocation());
    }

    virtual EBLStep Tick(FBLStage& S) override
    {
        const FVector Here = BL::ToMap(S.Pawn->GetActorLocation());
        Way += FVector::Dist2D(Here, Last);
        Last = Here;
        Passed += S.GameSeconds;
        if (Passed >= NextMark)
        {
            NextMark += 1.0;
            Track.Add(MakeShared<FJsonValueString>(FString::Printf(TEXT("%.1f %.2f %.2f %.2f"), Passed, Here.X, Here.Y, Here.Z)));
        }
        FVector2D Off(P.path[Corner].x - Here.X, P.path[Corner].y - Here.Y);
        if (Off.Size() <= P.within)
        {
            if (++Corner == P.path.size())
            {
                Report(S);
                return EBLStep::Good;
            }
            return EBLStep::Running;
        }
        if (Passed > P.seconds)
        {
            Report(S);
            Problem = FString::Printf(TEXT("corner %d not reached: at %.1f %.1f, %.1f m away"), static_cast<int32>(Corner) + 1, Here.X, Here.Y, Off.Size());
            return EBLStep::Bad;
        }
        // North is Unreal's -Y
        const double Wanted = FMath::RadiansToDegrees(FMath::Atan2(-Off.Y, Off.X));
        const double Turn = FRotator::NormalizeAxis(Wanted - S.Player->GetControlRotation().Yaw);
        const double Most = 160.0 * S.GameSeconds;
        Press(S, TEXT("Look"), FInputActionValue(FVector2D(FMath::Clamp(Turn, -Most, Most), 0.0)));
        const double A = FMath::DegreesToRadians(Turn);
        Press(S, TEXT("Move"), FInputActionValue(FVector2D(FMath::Sin(A), FMath::Cos(A))));
        if (P.pace != bl::Pace::Walk)
        {
            Press(S, P.pace == bl::Pace::Run ? TEXT("Sprint") : TEXT("Stroll"), FInputActionValue(true));
        }
        return EBLStep::Running;
    }

private:
    static void Press(FBLStage& S, const TCHAR* Name, const FInputActionValue& Value)
    {
        if (UEnhancedInputLocalPlayerSubsystem* Keys = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(S.Player->GetLocalPlayer()))
        {
            Keys->InjectInputForAction(S.Player->GetInput()->Find(Name), Value, {}, {});
        }
    }

    void Report(FBLStage& S)
    {
        S.Facts->SetNumberField(TEXT("metres"), Way);
        S.Facts->SetNumberField(TEXT("game_seconds"), Passed);
        S.Facts->SetArrayField(TEXT("track"), Track);
    }

    const bl::PlanStep& P;
    size_t Corner = 0;
    double Passed = 0.0, NextMark = 0.0, Way = 0.0;
    FVector Last = FVector::ZeroVector;
    TArray<TSharedPtr<FJsonValue>> Track;
};

class FStepWait final : public FBLStep
{
public:
    explicit FStepWait(const bl::PlanStep& In) : P(In) {}

    virtual EBLStep Tick(FBLStage& S) override
    {
        Passed += S.GameSeconds;
        return Passed >= P.seconds ? EBLStep::Good : EBLStep::Running;
    }

private:
    const bl::PlanStep& P;
    double Passed = 0.0;
};

class FStepExpect final : public FBLStep
{
public:
    explicit FStepExpect(const bl::PlanStep& In) : P(In) {}

    virtual EBLStep Tick(FBLStage& S) override
    {
        const FString Gauge = Text(bl::planGaugeId(P.gauge));
        double Value = 0.0;
        if (!Measure(S, P.gauge, Value))
        {
            Problem = TEXT("cannot be measured here: ") + Gauge;
            return EBLStep::Bad;
        }
        S.Facts->SetNumberField(Gauge, Value);
        if (Value < P.least || Value > P.most)
        {
            Problem = FString::Printf(TEXT("%s is %.3f, not %.3f to %.3f"), *Gauge, Value, P.least, P.most);
            return EBLStep::Bad;
        }
        return EBLStep::Good;
    }

private:
    static bool Measure(const FBLStage& S, bl::PlanGauge Gauge, double& Value)
    {
        const FVector Feet = BL::ToMap(S.Pawn->GetActorLocation() - FVector(0.0, 0.0, S.Pawn->GetSimpleCollisionHalfHeight()));
        const FRotator View = S.Player->GetControlRotation();
        const ABLSky* Sky = ABLSky::Of(S.World);
        switch (Gauge)
        {
        case bl::PlanGauge::East: Value = Feet.X; return true;
        case bl::PlanGauge::North: Value = Feet.Y; return true;
        case bl::PlanGauge::Height: Value = Feet.Z; return true;
        case bl::PlanGauge::Speed: Value = S.Pawn->GetVelocity().Size2D() / 100.0; return true;
        case bl::PlanGauge::Compass: Value = FRotator::ClampAxis(View.Yaw + 90.0); return true;
        case bl::PlanGauge::Pitch: Value = FRotator::NormalizeAxis(View.Pitch); return true;
        case bl::PlanGauge::Actors:
            Value = 0.0;
            for (TActorIterator<AActor> It(S.World); It; ++It)
            {
                Value += 1.0;
            }
            return true;
        case bl::PlanGauge::SunElevation: Value = Sky ? Sky->SunElevationDeg : 0.0; return Sky != nullptr;
        case bl::PlanGauge::GroundLux: Value = Sky ? Sky->GroundLux : 0.0; return Sky != nullptr;
        case bl::PlanGauge::Ev100: Value = Sky ? Sky->ExposureEv100 : 0.0; return Sky != nullptr;
        }
        return false;
    }

    const bl::PlanStep& P;
};

class FStepConsole final : public FBLStep
{
public:
    explicit FStepConsole(const bl::PlanStep& In) : P(In) {}

    virtual EBLStep Tick(FBLStage& S) override
    {
        for (const std::string& Command : P.commands)
        {
            S.Player->ConsoleCommand(Text(Command), true);
        }
        return EBLStep::Good;
    }

private:
    const bl::PlanStep& P;
};
}   // namespace

TSharedRef<FBLStep> FBLStep::Make(const bl::PlanStep& P)
{
    switch (P.action)
    {
    case bl::PlanAction::Ready: return MakeShared<FStepReady>(P);
    case bl::PlanAction::Sky: return MakeShared<FStepSky>(P);
    case bl::PlanAction::Place: return MakeShared<FStepPlace>(P);
    case bl::PlanAction::Shot: return MakeShared<FStepShot>(P);
    case bl::PlanAction::Keys: return MakeShared<FStepKeys>(P);
    case bl::PlanAction::Walk: return MakeShared<FStepWalk>(P);
    case bl::PlanAction::Expect: return MakeShared<FStepExpect>(P);
    case bl::PlanAction::Console: return MakeShared<FStepConsole>(P);
    case bl::PlanAction::Wait: break;
    }
    return MakeShared<FStepWait>(P);
}
