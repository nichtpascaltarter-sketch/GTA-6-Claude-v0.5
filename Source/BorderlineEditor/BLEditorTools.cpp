#include "BLEditorTools.h"
#include "AssetCompilingManager.h"
#include "HAL/PlatformMisc.h"
#include "ShaderCompiler.h"

void UBLEditorTools::FinishBuildingAssets()
{
    FAssetCompilingManager::Get().FinishAllCompilation();
    if (GShaderCompilingManager)
    {
        GShaderCompilingManager->FinishAllCompilation();
    }
}

int32 UBLEditorTools::AssetsBeingBuilt()
{
    const int32 Assets = FAssetCompilingManager::Get().GetNumRemainingAssets();
    return Assets + (GShaderCompilingManager ? GShaderCompilingManager->GetNumRemainingJobs() : 0);
}

void UBLEditorTools::ExitWithCode(int32 Code)
{
    FPlatformMisc::RequestExitWithStatus(false, static_cast<uint8>(FMath::Clamp(Code, 0, 255)));
}
