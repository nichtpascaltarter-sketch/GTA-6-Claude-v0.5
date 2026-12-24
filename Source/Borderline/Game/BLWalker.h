#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BLWalker.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
struct FInputActionValue;

// A person on foot whom the player controls: Michael or Marie
UCLASS()
class ABLWalker : public ACharacter
{
    GENERATED_BODY()

public:
    ABLWalker();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    // On the ground, in metres per second
    double Speed() const;

private:
    void OnMove(const FInputActionValue& Value);
    void OnLook(const FInputActionValue& Value);
    void OnLookStick(const FInputActionValue& Value);
    void OnSprint(const FInputActionValue& Value);
    void OnStroll(const FInputActionValue& Value);
    void OnCrouch(const FInputActionValue& Value);

    UPROPERTY(VisibleAnywhere, Category = "Borderline")
    TObjectPtr<USpringArmComponent> Arm;

    UPROPERTY(VisibleAnywhere, Category = "Borderline")
    TObjectPtr<UCameraComponent> Camera;

    // Stands in for the body in the test map until the leads are made
    UPROPERTY(VisibleAnywhere, Category = "Borderline")
    TObjectPtr<UStaticMeshComponent> StandIn;

    bool bSprint = false;
    bool bStroll = false;
};
