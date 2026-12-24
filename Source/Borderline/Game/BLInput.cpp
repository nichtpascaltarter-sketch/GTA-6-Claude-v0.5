#include "Game/BLInput.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

const UInputAction* UBLInput::Find(FName Name) const
{
    const TObjectPtr<UInputAction>* Found = Actions.Find(Name);
    return Found ? Found->Get() : nullptr;
}

UBLInput* UBLInput::Make(UObject* Outer)
{
    UBLInput* In = NewObject<UBLInput>(Outer);
    In->OnFoot = NewObject<UInputMappingContext>(In, TEXT("OnFoot"));
    In->InCar = NewObject<UInputMappingContext>(In, TEXT("InCar"));

    // ---- what there is to do
    const auto Action = [In](const TCHAR* Name, EInputActionValueType Type)
    {
        UInputAction* A = NewObject<UInputAction>(In, Name);
        A->ValueType = Type;
        In->Actions.Add(FName(Name), A);
    };
    Action(TEXT("Move"), EInputActionValueType::Axis2D);         // x right, y forward, 0 to 1
    Action(TEXT("Look"), EInputActionValueType::Axis2D);         // degrees: x to the right, y up
    Action(TEXT("LookStick"), EInputActionValueType::Axis2D);    // the same from a stick, as a share of the fastest turn
    Action(TEXT("Jump"), EInputActionValueType::Boolean);
    Action(TEXT("Sprint"), EInputActionValueType::Boolean);
    Action(TEXT("Stroll"), EInputActionValueType::Boolean);
    Action(TEXT("Crouch"), EInputActionValueType::Boolean);
    Action(TEXT("Use"), EInputActionValueType::Boolean);         // doors, cars, things
    Action(TEXT("Throttle"), EInputActionValueType::Axis1D);
    Action(TEXT("Brake"), EInputActionValueType::Axis1D);
    Action(TEXT("Steer"), EInputActionValueType::Axis1D);        // -1 left to 1 right
    Action(TEXT("Handbrake"), EInputActionValueType::Boolean);

    // ---- the keys
    enum : int32 { Plain = 0, Minus = 1, OnY = 2, Stick = 4 };
    const auto Key = [In](UInputMappingContext* Context, const TCHAR* Name, const FKey& Pressed, int32 How = Plain, float Scale = 1.0f)
    {
        FEnhancedActionKeyMapping& M = Context->MapKey(In->Actions.FindChecked(FName(Name)), Pressed);
        if (How & Stick)
        {
            UInputModifierDeadZone* Zone = NewObject<UInputModifierDeadZone>(Context);
            Zone->LowerThreshold = 0.15f;
            M.Modifiers.Add(Zone);
        }
        if (How & OnY)
        {
            UInputModifierSwizzleAxis* Swap = NewObject<UInputModifierSwizzleAxis>(Context);
            Swap->Order = EInputAxisSwizzle::YXZ;
            M.Modifiers.Add(Swap);
        }
        if (How & Minus)
        {
            M.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
        }
        if (Scale != 1.0f)
        {
            UInputModifierScalar* Factor = NewObject<UInputModifierScalar>(Context);
            Factor->Scalar = FVector(Scale);
            M.Modifiers.Add(Factor);
        }
    };
    constexpr float MouseDegrees = 0.07f;   // a mouse step

    UInputMappingContext* Foot = In->OnFoot;
    Key(Foot, TEXT("Move"), EKeys::W, OnY);
    Key(Foot, TEXT("Move"), EKeys::S, OnY | Minus);
    Key(Foot, TEXT("Move"), EKeys::D);
    Key(Foot, TEXT("Move"), EKeys::A, Minus);
    Key(Foot, TEXT("Move"), EKeys::Gamepad_Left2D, Stick);
    Key(Foot, TEXT("Jump"), EKeys::SpaceBar);
    Key(Foot, TEXT("Jump"), EKeys::Gamepad_FaceButton_Bottom);
    Key(Foot, TEXT("Sprint"), EKeys::LeftShift);
    Key(Foot, TEXT("Sprint"), EKeys::Gamepad_LeftThumbstick);
    Key(Foot, TEXT("Stroll"), EKeys::LeftAlt);
    Key(Foot, TEXT("Crouch"), EKeys::LeftControl);
    Key(Foot, TEXT("Crouch"), EKeys::Gamepad_FaceButton_Right);

    UInputMappingContext* Car = In->InCar;
    Key(Car, TEXT("Throttle"), EKeys::W);
    Key(Car, TEXT("Throttle"), EKeys::Gamepad_RightTriggerAxis);
    Key(Car, TEXT("Brake"), EKeys::S);
    Key(Car, TEXT("Brake"), EKeys::Gamepad_LeftTriggerAxis);
    Key(Car, TEXT("Steer"), EKeys::D);
    Key(Car, TEXT("Steer"), EKeys::A, Minus);
    Key(Car, TEXT("Steer"), EKeys::Gamepad_LeftX, Stick);
    Key(Car, TEXT("Handbrake"), EKeys::SpaceBar);
    Key(Car, TEXT("Handbrake"), EKeys::Gamepad_FaceButton_Bottom);

    for (UInputMappingContext* Both : {Foot, Car})
    {
        Key(Both, TEXT("Look"), EKeys::Mouse2D, Plain, MouseDegrees);
        Key(Both, TEXT("LookStick"), EKeys::Gamepad_Right2D, Stick);
        Key(Both, TEXT("Use"), EKeys::E);
        Key(Both, TEXT("Use"), EKeys::Gamepad_FaceButton_Top);
    }
    return In;
}
