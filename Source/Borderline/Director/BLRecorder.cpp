#include "Director/BLRecorder.h"
#include "Dom/JsonObject.h"
#include "DynamicRHI.h"
#include "HAL/PlatformTime.h"
#include "Misc/CoreDelegates.h"
#include "RHIStats.h"
#include "RenderTimer.h"
#include "bl/frames.h"

FBLRecorder::~FBLRecorder() { Stop(); }

void FBLRecorder::Start()
{
    Stop();
    All.Reset();
    All.Reserve(200000);   // no allocation while it measures
    VideoMemoryMb = SharedMemoryMb = -1.0;
    Last = NextLook = 0.0;
    Handle = FCoreDelegates::OnEndFrame.AddRaw(this, &FBLRecorder::OnFrameEnd);
}

void FBLRecorder::Stop()
{
    if (Handle.IsValid())
    {
        FCoreDelegates::OnEndFrame.Remove(Handle);
        Handle.Reset();
    }
}

void FBLRecorder::OnFrameEnd()
{
    const double Now = FPlatformTime::Seconds();
    if (Last > 0.0)   // (recording starts in the middle of a frame: that one does not count)
    {
        FFrame F;
        F.Ms = static_cast<float>((Now - Last) * 1000.0);
        F.Game = FPlatformTime::ToMilliseconds(GGameThreadTime);
        F.Render = FPlatformTime::ToMilliseconds(GRenderThreadTime);
        F.Driver = FPlatformTime::ToMilliseconds(GRHIThreadTime);
        F.Card = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0));
        All.Add(F);
    }
    Last = Now;
    if (Now >= NextLook)
    {
        NextLook = Now + 1.0;
        LookAtMemory();
    }
}

void FBLRecorder::LookAtMemory()
{
    FRHIMemoryStats M;
    RHIGetMemoryStats(M);
    if (M.IsValid())
    {
        constexpr double Mb = 1024.0 * 1024.0;
        VideoMemoryMb = FMath::Max(VideoMemoryMb, static_cast<double>(M.UsedLocal) / Mb);
        SharedMemoryMb = FMath::Max(SharedMemoryMb, static_cast<double>(M.UsedSystem) / Mb);
    }
}

FString FBLRecorder::Table() const
{
    FString T = TEXT("frame_ms,game_ms,render_ms,driver_ms,card_ms\n");
    T.Reserve(All.Num() * 36);
    for (const FFrame& F : All)
    {
        T += FString::Printf(TEXT("%.3f,%.3f,%.3f,%.3f,%.3f\n"), F.Ms, F.Game, F.Render, F.Driver, F.Card);
    }
    return T;
}

void FBLRecorder::Report(FJsonObject& Into) const
{
    bl::FrameRun Run;
    for (const FFrame& F : All)
    {
        Run.frameMs.push_back(F.Ms);
        Run.gpuMs.push_back(F.Card);
        Run.gameMs.push_back(F.Game);
        Run.renderMs.push_back(FMath::Max(F.Render, F.Driver));
    }
    const bl::FrameStats S = bl::frameStats(Run);
    const bl::RunTrust Trust = bl::runTrust(Run);
    Into.SetNumberField(TEXT("frames"), S.frames);
    Into.SetNumberField(TEXT("recorded_seconds"), S.seconds);
    Into.SetNumberField(TEXT("fps"), S.averageFps);
    Into.SetNumberField(TEXT("low_1_fps"), S.low1Fps);
    Into.SetNumberField(TEXT("median_ms"), S.p50Ms);
    Into.SetNumberField(TEXT("p99_ms"), S.p99Ms);
    Into.SetNumberField(TEXT("longest_ms"), S.longestMs);
    Into.SetNumberField(TEXT("hitches"), static_cast<double>(S.hitches.size()));
    Into.SetNumberField(TEXT("card_limited"), S.limits.gpu);
    Into.SetBoolField(TEXT("trusted"), Trust.trusted);
    Into.SetStringField(TEXT("trust"), UTF8_TO_TCHAR(std::string(Trust.reason).c_str()));
    Into.SetNumberField(TEXT("noise_percent"), Trust.noisePercent);
    Into.SetNumberField(TEXT("video_memory_mb"), VideoMemoryMb);
    Into.SetNumberField(TEXT("shared_memory_mb"), SharedMemoryMb);
}
