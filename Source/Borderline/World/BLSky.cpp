#include "World/BLSky.h"
#include "Borderline.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "EngineUtils.h"
#include "bl/sky.h"

namespace
{
bl::City CityOf(EBLCity City) { return City == EBLCity::Miami ? bl::City::Miami : bl::City::NewYork; }

// The direction the light of something in the sky travels
FRotator LightFrom(const bl::SkyPosition& P)
{
    return FRotator(-P.elevationDeg, BL::YawFromCompass(P.azimuthDeg) + 180.0, 0.0);
}

// The camera's aperture. Only its product with the shutter counts: the depth of field is off until something asks for it.
constexpr double Aperture = 8.0;
}   // namespace

ABLSky::ABLSky()
{
    PrimaryActorTick.bCanEverTick = true;
#if WITH_EDITORONLY_DATA
    bIsSpatiallyLoaded = false;   // the sky is there wherever the player is
#endif
    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
    Sun->SetupAttachment(Root);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->bAtmosphereSunLight = true;
    Sun->AtmosphereSunLightIndex = 0;
    Sun->bPerPixelAtmosphereTransmittance = true;
    Sun->LightSourceAngle = 0.533f;       // as wide as the real sun
    Sun->bCastCloudShadows = true;
    Sun->CastShadows = true;

    Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
    Moon->SetupAttachment(Root);
    Moon->SetMobility(EComponentMobility::Movable);
    Moon->bAtmosphereSunLight = true;
    Moon->AtmosphereSunLightIndex = 1;
    Moon->LightSourceAngle = 0.518f;
    Moon->bUseTemperature = true;
    Moon->Temperature = 4100.0f;
    Moon->CastShadows = true;

    Air = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Air"));
    Air->SetupAttachment(Root);

    SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
    SkyLight->SetupAttachment(Root);
    SkyLight->SetMobility(EComponentMobility::Movable);
    SkyLight->bRealTimeCapture = true;

    Clouds = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("Clouds"));   // (with the engine's own cloud material)
    Clouds->SetupAttachment(Root);

    Haze = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Haze"));
    Haze->SetupAttachment(Root);
    Haze->bEnableVolumetricFog = true;

    Lens = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Lens"));
    Lens->SetupAttachment(Root);
    Lens->bUnbound = true;
}

ABLSky* ABLSky::Of(const UWorld* World)
{
    if (World)
    {
        for (TActorIterator<ABLSky> It(World); It; ++It)
        {
            return *It;
        }
    }
    return nullptr;
}

bool ABLSky::SetClock(const FString& Text)
{
    bl::DateTime Wall;
    if (!bl::readDateTime(TCHAR_TO_UTF8(*Text), Wall))
    {
        return false;
    }
    Unix = bl::unixFromEastern(Wall);
    return true;
}

FString ABLSky::Clock() const
{
    return UTF8_TO_TCHAR(bl::writeDateTime(bl::easternFromUnix(Unix)).c_str());
}

void ABLSky::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    SetClock(StartsAt);
    Apply();
}

void ABLSky::BeginPlay()
{
    Super::BeginPlay();
    if (!SetClock(StartsAt))
    {
        UE_LOG(LogBorderline, Error, TEXT("Sky: \"%s\" is no time"), *StartsAt);
    }
    Apply();
}

void ABLSky::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (ClockSpeed > 0.0)
    {
        Unix += DeltaSeconds * ClockSpeed;
        Apply();
    }
}

void ABLSky::Apply()
{
    const double Cover = FMath::Clamp(CloudCover, 0.0, 1.0);
    const bl::SkyState S = bl::skyState(Unix, CityOf(City), Cover);
    SunElevationDeg = S.sun.elevationDeg;
    GroundLux = S.groundLux;
    ExposureEv100 = FMath::Max(S.exposureEv100, DarkestEv100) - ExposureSteps;

    // The light above the air; the sky atmosphere takes away what the air keeps on the way
    Sun->SetWorldRotation(LightFrom(S.sun));
    Sun->SetIntensity(static_cast<float>(S.sunLuxAboveAir));
    Sun->SetVisibility(S.sun.elevationDeg > -12.0);

    Moon->SetWorldRotation(LightFrom(S.moon.position));
    Moon->SetIntensity(static_cast<float>(bl::moonLux(S.moon)));
    Moon->SetVisibility(S.moon.position.elevationDeg > -1.0 && S.sun.elevationDeg < 0.0);

    // Koschmieder: a dark thing disappears where the air lets 2 % through, 3.912 divided by the extinction per metre.
    // Unreal's fog lets 2^(-density / 1000 * centimetres) through. The boards of the map Lab show whether that fits.
    const double PerMetre = 3.912 / FMath::Max(VisibilityM, 20.0);
    Haze->SetFogDensity(static_cast<float>(PerMetre * 10.0 / 0.6931));
    Haze->SetFogHeightFalloff(0.02f);
    Haze->SetVolumetricFogExtinctionScale(1.0f);

    // A real camera at ISO 100 that meters the ground outside: EV100 = log2(aperture^2 * shutter speed)
    FPostProcessSettings& P = Lens->Settings;
    P.bOverride_AutoExposureMethod = true;
    P.AutoExposureMethod = AEM_Manual;
    P.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    P.AutoExposureApplyPhysicalCameraExposure = true;
    P.bOverride_AutoExposureBias = true;
    P.AutoExposureBias = 0.0f;
    P.bOverride_CameraISO = true;
    P.CameraISO = 100.0f;
    P.bOverride_DepthOfFieldFstop = true;
    P.DepthOfFieldFstop = static_cast<float>(Aperture);
    P.bOverride_CameraShutterSpeed = true;
    P.CameraShutterSpeed = static_cast<float>(FMath::Pow(2.0, ExposureEv100) / (Aperture * Aperture));
}
