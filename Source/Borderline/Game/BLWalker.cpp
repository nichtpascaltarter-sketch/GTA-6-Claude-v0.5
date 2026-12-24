#include "Game/BLWalker.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "Game/BLInput.h"
#include "Game/BLPlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
// How fast people go, in centimetres per second: a stroll 1.3 m/s, on the way somewhere 1.75 m/s, running 5.8 m/s
constexpr float StrollSpeed = 130.0f, WalkSpeed = 175.0f, RunSpeed = 580.0f, CrouchSpeed = 110.0f;
}   // namespace

ABLWalker::ABLWalker()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(32.0f, 90.0f);

    // The body turns towards where it goes, the view is free
    bUseControllerRotationYaw = false;
    UCharacterMovementComponent* Move = GetCharacterMovement();
    Move->bOrientRotationToMovement = true;
    Move->RotationRate = FRotator(0.0, 420.0, 0.0);
    Move->MaxWalkSpeed = WalkSpeed;
    Move->MaxWalkSpeedCrouched = CrouchSpeed;
    Move->MaxAcceleration = 700.0f;
    Move->BrakingDecelerationWalking = 900.0f;
    Move->GroundFriction = 6.0f;
    Move->MaxStepHeight = 38.0f;          // a kerb is 15 cm, a high step 25 cm
    Move->SetWalkableFloorAngle(46.0f);
    Move->JumpZVelocity = 310.0f;         // about half a metre high
    Move->AirControl = 0.12f;
    Move->NavAgentProps.bCanCrouch = true;

    Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
    Arm->SetupAttachment(GetCapsuleComponent());
    Arm->TargetArmLength = 270.0f;
    Arm->SetRelativeLocation(FVector(0.0, 0.0, 62.0));
    Arm->SocketOffset = FVector(0.0, 42.0, 8.0);
    Arm->bUsePawnControlRotation = true;
    Arm->bEnableCameraLag = true;
    Arm->CameraLagSpeed = 14.0f;
    Arm->ProbeSize = 14.0f;

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
    Camera->SetFieldOfView(68.0f);

    StandIn = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StandIn"));
    StandIn->SetupAttachment(GetCapsuleComponent());
    StandIn->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    StandIn->SetRelativeScale3D(FVector(0.45, 0.45, 1.8));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (Cylinder.Succeeded())
    {
        StandIn->SetStaticMesh(Cylinder.Object);
    }
}

double ABLWalker::Speed() const { return GetVelocity().Size2D() / 100.0; }

void ABLWalker::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    GetCharacterMovement()->MaxWalkSpeed = bSprint ? RunSpeed : bStroll ? StrollSpeed : WalkSpeed;
}

void ABLWalker::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    UEnhancedInputComponent* Keys = Cast<UEnhancedInputComponent>(PlayerInputComponent);
    ABLPlayerController* Player = Cast<ABLPlayerController>(GetController());
    if (!Keys || !Player)
    {
        return;
    }
    const UBLInput* In = Player->GetInput();
    Keys->BindAction(In->Find(TEXT("Move")), ETriggerEvent::Triggered, this, &ABLWalker::OnMove);
    Keys->BindAction(In->Find(TEXT("Look")), ETriggerEvent::Triggered, this, &ABLWalker::OnLook);
    Keys->BindAction(In->Find(TEXT("LookStick")), ETriggerEvent::Triggered, this, &ABLWalker::OnLookStick);
    Keys->BindAction(In->Find(TEXT("Jump")), ETriggerEvent::Started, this, &ACharacter::Jump);
    Keys->BindAction(In->Find(TEXT("Jump")), ETriggerEvent::Completed, this, &ACharacter::StopJumping);
    for (const ETriggerEvent When : {ETriggerEvent::Started, ETriggerEvent::Completed})
    {
        Keys->BindAction(In->Find(TEXT("Sprint")), When, this, &ABLWalker::OnSprint);
        Keys->BindAction(In->Find(TEXT("Stroll")), When, this, &ABLWalker::OnStroll);
    }
    Keys->BindAction(In->Find(TEXT("Crouch")), ETriggerEvent::Started, this, &ABLWalker::OnCrouch);
}

void ABLWalker::OnMove(const FInputActionValue& Value)
{
    const FVector2D Way = Value.Get<FVector2D>().GetClampedToMaxSize(1.0);
    const FRotator Heading(0.0, GetControlRotation().Yaw, 0.0);
    AddMovementInput(Heading.RotateVector(FVector::ForwardVector), static_cast<float>(Way.Y));
    AddMovementInput(Heading.RotateVector(FVector::RightVector), static_cast<float>(Way.X));
}

void ABLWalker::OnLook(const FInputActionValue& Value)
{
    if (ABLPlayerController* Player = Cast<ABLPlayerController>(GetController()))
    {
        const FVector2D Deg = Value.Get<FVector2D>();
        Player->Turn(Deg.X, Deg.Y);
    }
}

void ABLWalker::OnLookStick(const FInputActionValue& Value)
{
    if (ABLPlayerController* Player = Cast<ABLPlayerController>(GetController()))
    {
        Player->TurnByStick(Value.Get<FVector2D>(), GetWorld()->GetDeltaSeconds());
    }
}

void ABLWalker::OnSprint(const FInputActionValue& Value) { bSprint = Value.Get<bool>(); }
void ABLWalker::OnStroll(const FInputActionValue& Value) { bStroll = Value.Get<bool>(); }

void ABLWalker::OnCrouch(const FInputActionValue&)
{
    if (IsCrouched())
    {
        UnCrouch();
    }
    else
    {
        Crouch();
    }
}
