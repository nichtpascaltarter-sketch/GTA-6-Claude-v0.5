#pragma once
#include "CoreMinimal.h"

class FJsonObject;

// Measures while something runs: the time between two frames by the real clock, what the game, render and driver threads
// and the graphics card needed, and the video memory. Works in every build, also in Shipping.
class FBLRecorder
{
public:
    ~FBLRecorder();
    void Start();
    void Stop();
    bool IsRunning() const { return Handle.IsValid(); }

    // One line per frame, for a file
    FString Table() const;
    // What it says about the frame rate, by Core's rules (bl/frames.h), and the video memory
    void Report(FJsonObject& Into) const;

private:
    struct FFrame
    {
        float Ms = 0.0f;      // from the end of the last frame to the end of this one
        float Game = 0.0f, Render = 0.0f, Driver = 0.0f, Card = 0.0f;
    };

    void OnFrameEnd();
    void LookAtMemory();

    FDelegateHandle Handle;
    TArray<FFrame> All;
    // The highest values, looked at once a second; -1 when the driver tells nothing
    double VideoMemoryMb = -1.0;
    double SharedMemoryMb = -1.0;
    double Last = 0.0;
    double NextLook = 0.0;
};
