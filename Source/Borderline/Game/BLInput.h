#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "BLInput.generated.h"

class UInputAction;
class UInputMappingContext;

// Everything a player can do and the keys for it. Built in code from one table (BLInput.cpp) instead of assets: it reads in
// one place, and a test run needs no content for it.
UCLASS()
class UBLInput : public UObject
{
    GENERATED_BODY()

public:
    static UBLInput* Make(UObject* Outer);

    // The action of that name; null when there is none
    const UInputAction* Find(FName Name) const;

    UPROPERTY()
    TObjectPtr<UInputMappingContext> OnFoot;

    UPROPERTY()
    TObjectPtr<UInputMappingContext> InCar;

private:
    UPROPERTY()
    TMap<FName, TObjectPtr<UInputAction>> Actions;
};
