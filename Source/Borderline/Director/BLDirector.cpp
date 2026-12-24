#include "Director/BLDirector.h"
#include "Borderline.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Director/BLSteps.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Game/BLPlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RHICommandList.h"
#include "RenderingThread.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "bl/plan.h"

namespace
{
constexpr double LongestStart = 1500.0;   // seconds; the first start on a PC builds thousands of shaders

FString NameOf(bl::PlanAction Action) { return UTF8_TO_TCHAR(std::string(bl::planActionId(Action)).c_str()); }

// Without a window nothing makes the game wait for the graphics card; work would pile up until the memory is full
// (Unreal's bug UE-385224). Never while frame times are measured: that is done in a window.
void WaitForCard()
{
    ENQUEUE_RENDER_COMMAND(BLWaitForCard)([](FRHICommandListImmediate& List) { List.SubmitAndBlockUntilGPUIdle(false); });
    FlushRenderingCommands();
}

// What was in force while something was measured. A saved setting or a device profile may have overruled what was asked for.
TSharedRef<FJsonObject> ValuesInForce()
{
    static const TCHAR* const Names[] = {TEXT("r.VSync"), TEXT("rhi.SyncInterval"), TEXT("t.MaxFPS"), TEXT("r.ScreenPercentage"),
        TEXT("r.DynamicRes.OperationMode"), TEXT("sg.ViewDistanceQuality"), TEXT("sg.AntiAliasingQuality"), TEXT("sg.ShadowQuality"),
        TEXT("sg.GlobalIlluminationQuality"), TEXT("sg.ReflectionQuality"), TEXT("sg.PostProcessQuality"), TEXT("sg.TextureQuality"),
        TEXT("sg.EffectsQuality"), TEXT("sg.FoliageQuality"), TEXT("sg.ShadingQuality")};
    const TSharedRef<FJsonObject> Values = MakeShared<FJsonObject>();
    for (const TCHAR* Name : Names)
    {
        if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
        {
            Values->SetStringField(Name, Variable->GetString());
        }
    }
    return Values;
}
}   // namespace

bool UBLDirector::ShouldCreateSubsystem(UObject*) const
{
    FString File;
    return FParse::Value(FCommandLine::Get(), TEXT("BLPlan="), File);
}

void UBLDirector::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Started = FPlatformTime::Seconds();
    FString File, Words;
    FParse::Value(FCommandLine::Get(), TEXT("BLPlan="), File);
    FParse::Value(FCommandLine::Get(), TEXT("BLOut="), Folder);
    bOffscreen = FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen"));
    if (Folder.IsEmpty())
    {
        Folder = FPaths::ProjectSavedDir() / TEXT("Director");
        Trouble = TEXT("-BLOut=<folder> is missing");
    }
    IFileManager::Get().MakeDirectory(*Folder, true);

    Plan = MakeShared<bl::Plan>();
    std::vector<std::string> Problems;
    if (!FFileHelper::LoadFileToString(Words, *File))
    {
        Trouble = TEXT("cannot read the plan ") + File;
    }
    else if (!bl::readPlan(TCHAR_TO_UTF8(*Words), *Plan, Problems))
    {
        Trouble = TEXT("mistakes in the plan:");
        for (const std::string& P : Problems)
        {
            Trouble += TEXT(" ") + FString(UTF8_TO_TCHAR(P.c_str())) + TEXT(";");
        }
    }
    WriteResult(TEXT("starting"), -1);
    Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UBLDirector::Tick), 0.0f);
}

void UBLDirector::Deinitialize()
{
    FTSTicker::RemoveTicker(Ticker);
    Recorder.Stop();
    Super::Deinitialize();
}

bool UBLDirector::Tick(float GameSeconds)
{
    if (bOver)
    {
        return false;
    }
    if (!Trouble.IsEmpty())
    {
        Finish(12);
        return false;
    }
    FBLStage S;
    if (!Look(S, GameSeconds))
    {
        if (!Trouble.IsEmpty())
        {
            Finish(12);
        }
        else if (FPlatformTime::Seconds() - Started > LongestStart)
        {
            Trouble = TEXT("the map did not start in time");
            Finish(11);
        }
        return !bOver;
    }
    ++Frames;
    if (bOffscreen)
    {
        WaitForCard();
    }
    if (!bPrepared)
    {
        Prepare(S);
        bPrepared = true;
        return true;
    }
    if (!Step)
    {
        if (Next == static_cast<int32>(Plan->steps.size()))
        {
            Finish(bAllGood ? 0 : 10);
            return false;
        }
        BeginStep(S);
        return true;
    }
    S.Facts = Facts.Get();
    S.RealSeconds = FPlatformTime::Seconds() - StepStarted;
    const EBLStep State = Step->Tick(S);
    if (State != EBLStep::Running)
    {
        EndStep(S, State == EBLStep::Good);
    }
    return true;
}

bool UBLDirector::Look(FBLStage& S, double GameSeconds)
{
    S.World = GetGameInstance()->GetWorld();
    if (!S.World || !S.World->HasBegunPlay())
    {
        return false;
    }
    const FString Map = S.World->GetOutermost()->GetName();
    if (Map != UTF8_TO_TCHAR(Plan->map.c_str()))
    {
        Trouble = FString::Printf(TEXT("the game started %s, the plan is for %s"), *Map, UTF8_TO_TCHAR(Plan->map.c_str()));
        return false;
    }
    S.Player = Cast<ABLPlayerController>(GetGameInstance()->GetFirstLocalPlayerController(S.World));
    S.Pawn = S.Player ? S.Player->GetPawn() : nullptr;
    if (!S.Pawn)
    {
        return false;
    }
    if (!Camera)
    {
        Camera = S.World->SpawnActor<ACameraActor>();
        Camera->GetRootComponent()->SetMobility(EComponentMobility::Movable);
        Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
    }
    S.Camera = Camera;
    S.GameSeconds = GameSeconds;
    S.Folder = Folder;
    return true;
}

void UBLDirector::Prepare(const FBLStage& S)
{
    // Whatever an earlier run or the owner saved: nothing may hold the frame rate back or change the resolution
    if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
    {
        Settings->SetVSyncEnabled(false);
        Settings->SetFrameRateLimit(0.0f);
        Settings->SetDynamicResolutionEnabled(false);
        Settings->ApplyNonResolutionSettings();   // (the lines above only store the values)
    }
    // The owner's mouse must not steer the test. What the plan does comes another way.
    if (UGameViewportClient* View = GetGameInstance()->GetGameViewportClient())
    {
        View->SetIgnoreInput(true);
    }
    UE_LOG(LogBorderline, Display, TEXT("Director: %s runs after %.1f s, %d steps"), *S.World->GetOutermost()->GetName(),
        FPlatformTime::Seconds() - Started, static_cast<int32>(Plan->steps.size()));
}

void UBLDirector::BeginStep(FBLStage& S)
{
    const bl::PlanStep& P = Plan->steps[static_cast<size_t>(Next)];
    UE_LOG(LogBorderline, Display, TEXT("Director: step %d, %s %s"), Next + 1, *NameOf(P.action), UTF8_TO_TCHAR(P.name.c_str()));
    WriteResult(TEXT("running"), -1);
    Facts = MakeShared<FJsonObject>();
    S.Facts = Facts.Get();
    Step = FBLStep::Make(P);
    StepStarted = FPlatformTime::Seconds();
    Step->Begin(S);
    if (!P.record.empty())
    {
        Recorder.Start();
    }
}

void UBLDirector::EndStep(FBLStage& S, bool bGood)
{
    Step->End(S);
    const bl::PlanStep& P = Plan->steps[static_cast<size_t>(Next)];
    if (Recorder.IsRunning())
    {
        Recorder.Stop();
        const FString Name = UTF8_TO_TCHAR(P.record.c_str());
        const FString File = FString::Printf(TEXT("frames-%d-%s.csv"), ++Recordings, *Name);
        FFileHelper::SaveStringToFile(Recorder.Table(), *(Folder / File), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        Facts->SetStringField(TEXT("record"), Name);
        Facts->SetStringField(TEXT("frames_file"), File);
        Recorder.Report(*Facts);
        Facts->SetObjectField(TEXT("in_force"), ValuesInForce());
    }
    const TSharedRef<FJsonObject> Row = MakeShared<FJsonObject>();
    Row->SetStringField(TEXT("do"), NameOf(P.action));
    Row->SetStringField(TEXT("name"), UTF8_TO_TCHAR(P.name.c_str()));
    Row->SetBoolField(TEXT("ok"), bGood);
    Row->SetStringField(TEXT("problem"), Step->Problem);
    Row->SetNumberField(TEXT("seconds"), FPlatformTime::Seconds() - StepStarted);
    Row->SetObjectField(TEXT("facts"), Facts);
    Rows.Add(MakeShared<FJsonValueObject>(Row));
    UE_LOG(LogBorderline, Display, TEXT("Director: step %d %s %s"), Next + 1, bGood ? TEXT("good") : TEXT("FAILED"), *Step->Problem);
    bAllGood &= bGood;
    Step.Reset();
    ++Next;
}

void UBLDirector::WriteResult(const TCHAR* State, int32 Code) const
{
    const TSharedRef<FJsonObject> R = MakeShared<FJsonObject>();
    R->SetStringField(TEXT("state"), State);
    R->SetNumberField(TEXT("code"), Code);
    R->SetBoolField(TEXT("ok"), Code == 0);
    R->SetStringField(TEXT("problem"), Trouble);
    R->SetStringField(TEXT("about"), UTF8_TO_TCHAR(Plan->about.c_str()));
    R->SetStringField(TEXT("map"), UTF8_TO_TCHAR(Plan->map.c_str()));
    R->SetBoolField(TEXT("offscreen"), bOffscreen);
    R->SetNumberField(TEXT("frames"), static_cast<double>(Frames));
    R->SetNumberField(TEXT("seconds"), FPlatformTime::Seconds() - Started);
    R->SetNumberField(TEXT("planned"), static_cast<double>(Plan->steps.size()));
    R->SetArrayField(TEXT("steps"), Rows);
    FString Words;
    FJsonSerializer::Serialize(R, TJsonWriterFactory<>::Create(&Words));
    // Whoever reads the file finds the old one or the new one, never half of one
    const FString File = Folder / TEXT("result.json"), Half = File + TEXT(".tmp");
    FFileHelper::SaveStringToFile(Words, *Half, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    IFileManager::Get().Move(*File, *Half, true);
}

void UBLDirector::Finish(int32 Code)
{
    bOver = true;
    WriteResult(TEXT("done"), Code);
    UE_LOG(LogBorderline, Display, TEXT("Director: over with code %d %s"), Code, *Trouble);
    FPlatformMisc::RequestExitWithStatus(false, static_cast<uint8>(Code), TEXT("UBLDirector"));
}
