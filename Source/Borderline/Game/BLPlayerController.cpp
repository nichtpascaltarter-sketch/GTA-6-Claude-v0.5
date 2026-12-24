#include "Game/BLPlayerController.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "Game/BLInput.h"
#include "Game/BLWalker.h"
#include "InputMappingContext.h"

UBLInput* ABLPlayerController::GetInput()
{
    if (!Input)
    {
        Input = UBLInput::Make(this);
    }
    return Input;
}

void ABLPlayerController::Turn(double RightDeg, double UpDeg)
{
    FRotator R = GetControlRotation();
    R.Yaw = FRotator::NormalizeAxis(R.Yaw + RightDeg);
    R.Pitch = FMath::Clamp(FRotator::NormalizeAxis(R.Pitch) + UpDeg, -75.0, 70.0);
    SetControlRotation(R);
}

void ABLPlayerController::TurnByStick(const FVector2D& Held, double Seconds)
{
    // Slow near the middle for aiming, fast at the edge for turning around
    const double Bent = FMath::Pow(FMath::Min(Held.Size(), 1.0), 1.8);
    const FVector2D Way = Held.GetSafeNormal() * Bent;
    Turn(Way.X * 210.0 * Seconds, Way.Y * 120.0 * Seconds);
}

void ABLPlayerController::SetPawn(APawn* InPawn)
{
    Super::SetPawn(InPawn);
    UseKeysFor(InPawn);
}

void ABLPlayerController::UseKeysFor(const APawn* InPawn)
{
    UEnhancedInputLocalPlayerSubsystem* Keys = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
    if (!Keys)
    {
        return;
    }
    const UBLInput* In = GetInput();
    Keys->RemoveMappingContext(In->OnFoot);
    Keys->RemoveMappingContext(In->InCar);
    if (InPawn)
    {
        Keys->AddMappingContext(InPawn->IsA<ABLWalker>() ? In->OnFoot : In->InCar, 0);
    }
}
