#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BLPlayerController.generated.h"

class UBLInput;

UCLASS()
class ABLPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    // The player's actions; made when they are first asked for
    UBLInput* GetInput();

    // Turns the view: to the right and up, in degrees
    void Turn(double RightDeg, double UpDeg);
    // The same from a stick held this far for this long
    void TurnByStick(const FVector2D& Held, double Seconds);

    virtual void SetPawn(APawn* InPawn) override;

private:
    // The keys of this pawn take the place of those of the last one
    void UseKeysFor(const APawn* InPawn);

    UPROPERTY()
    TObjectPtr<UBLInput> Input;
};
