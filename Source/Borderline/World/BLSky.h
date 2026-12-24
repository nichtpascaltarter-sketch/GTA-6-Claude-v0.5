#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BLSky.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UVolumetricCloudComponent;

UENUM(BlueprintType)
enum class EBLCity : uint8
{
    NewYork,
    Miami
};

// Sun, moon, air, clouds, haze and the camera's exposure for a real place, date and time, in physical units. Where the sun
// stands and how bright everything is comes from Core/ (bl/sky.h). One per map.
UCLASS()
class ABLSky : public AActor
{
    GENERATED_BODY()

public:
    ABLSky();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    // The map's sky; null when it has none
    static ABLSky* Of(const UWorld* World);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Borderline")
    EBLCity City = EBLCity::NewYork;

    // The clock on the wall in the city when the map starts: "2026-10-20 22:30"
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Borderline")
    FString StartsAt = TEXT("2026-06-21 13:00");

    // Game seconds in a real second; 0 stands still
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Borderline")
    double ClockSpeed = 0.0;

    // 0 clear to 1 overcast
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Borderline")
    double CloudCover = 0.2;

    // How far one sees through haze, fog and rain, in metres
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Borderline")
    double VisibilityM = 25000.0;

    // The camera opens no further than this: in a street at night the lamps light the picture, not the sky
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Borderline")
    double DarkestEv100 = 4.0;

    // Brighter or darker than the light meter says, in steps
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Borderline")
    double ExposureSteps = 0.0;

    // Sets the clock; false when the text is no time
    bool SetClock(const FString& Text);
    FString Clock() const;

    // Brings the lights in line with everything above. Runs by itself on every tick while the clock runs.
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Borderline")
    void Apply();

    // What it was set to last
    double SunElevationDeg = 0.0;
    double GroundLux = 0.0;
    double ExposureEv100 = 0.0;

private:
    UPROPERTY(VisibleAnywhere, Category = "Borderline")
    TObjectPtr<UDirectionalLightComponent> Sun;

    UPROPERTY(VisibleAnywhere, Category = "Borderline")
    TObjectPtr<UDirectionalLightComponent> Moon;

    UPROPERTY(VisibleAnywhere, Category = "Borderline")
    TObjectPtr<USkyAtmosphereComponent> Air;

    UPROPERTY(VisibleAnywhere, Category = "Borderline")
    TObjectPtr<USkyLightComponent> SkyLight;

    UPROPERTY(VisibleAnywhere, Category = "Borderline")
    TObjectPtr<UVolumetricCloudComponent> Clouds;

    UPROPERTY(VisibleAnywhere, Category = "Borderline")
    TObjectPtr<UExponentialHeightFogComponent> Haze;

    UPROPERTY(VisibleAnywhere, Category = "Borderline")
    TObjectPtr<UPostProcessComponent> Lens;

    double Unix = 0.0;
};
