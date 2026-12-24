# Upscaling and frame generation in Unreal Engine 5.9

Status of 2026-12-24. Target: Windows 11 PC, launcher build of Unreal Engine 5.9.0, recent NVIDIA card, every program started by scripts.

How each fact is known, given with its link:

- **doc**: official page that is served for 5.9
- **olddoc**: official page for another version
- **web**: any other page
- **tested**: I sent the request or read the file myself on 2026-12-24
- **memory**: my own knowledge, not confirmed
- **own view**: my conclusion, not a documented fact

## 1. Short answer

1. **Build the game on TSR.** It is part of the engine, needs no download and no licence step, and works on every card.
2. **Use Epic's own Reflex plugin for low latency now.** It ships inside 5.9 and needs no NVIDIA download.
3. **Intel XeSS 3.2.2 is the only vendor plugin with a released build for exactly 5.9.** It is a good first test of the switching code, and it can be downloaded by a script without a sign-in.
4. **NVIDIA DLSS has only a beta for 5.9 Preview 2.** NVIDIA says not to use it in shipping titles. Prepare the menu entry, keep it hidden, and add the plugin when the final 5.9 build is out.
5. **AMD FSR has no 5.9 build**, and its source stops the compiler on 5.9 on purpose.
6. **Leave frame generation out of the first versions.** Later, let the player choose one vendor, applied at the next start of the game.
7. **Do not use the NvRTX engine branch.** It stops at 5.8, needs an engine built from source and an account link.

## 2. What exists for exactly 5.9

| Technology | 5.9 plugin on 2026-12-24 | Version and date | Download | Sign-in or click | Our card |
|---|---|---|---|---|---|
| TSR | Built into the engine ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine)) | 5.9 | none | none | Yes |
| NVIDIA Reflex, Epic's plugin | Built into the engine ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Reflex)) | 5.9 | none | none | Expected; ask `GetReflexAvailable()` |
| Intel XeSS 3 (SR, FG, XeLL) | **Yes, released** ([tested](https://github.com/GameTechDev/XeSSUnrealPlugin/releases/download/v3.2.2/XeSS_UE5.9_Plugin_v3.2.2.zip)) | 3.2.2, file dated 2026-12-11 | GitHub, 252,435,339 bytes | none | SR yes; FG with one generated frame |
| NVIDIA DLSS 4.5 (SR, RR, FG, MFG, Reflex, NIS) | **Beta for 5.9 Preview 2 only** ([web, vendor page](https://developer.nvidia.com/rtx/dlss)) | 8.9.1 Beta, 2026-11-24 | NVIDIA site, 1,177,546,140 bytes | No sign-in, but a person must accept the licence | Yes, all parts |
| AMD FSR "Redstone" | **No** ([web, vendor guide](https://gpuopen.com/learn/ue-fsr/)) | 4.1.2 for 5.3.2 to 5.8 | AMD site, 2,705,716,304 bytes | none | Only the older analytical method |
| NVIDIA NvRTX engine branch | **No** ([web, vendor page](https://developer.nvidia.com/game-engines/unreal-engine/rtx-branch)) | newest is 5.8 | GitHub | Epic and GitHub accounts linked, invitation | Needs an engine built from source |

How long the vendors needed after the previous engine release (an estimate for 5.9, based on one case each):

- Unreal 5.8 came out on 2026-06-17 ([web](https://forums.unrealengine.com/t/unreal-engine-5-8-released/2729274)).
- NVIDIA's first plugin for 5.8 was 8.7.0 on 2026-07-02, which is 15 days later ([web](https://forums.developer.nvidia.com/t/nvidia-dlss-unreal-engine-plugin-archive/377564)).
- AMD's support for 5.8 came on 2026-08-27, which is 71 days later ([web](https://gpuopen.com/learn/amd-fsr-plugin-updated-for-unreal-engine-58/)).
- Unreal 5.9 came out on 2026-12-10 ([web](https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274)). The same gaps would give 2026-12-25 for NVIDIA and 2027-02-19 for AMD (own calculation, no vendor names a date).

### Fab

- Intel's Fab entry holds no file. It is "external content" that points to the GitHub releases ([tested](https://www.fab.com/listings/8ab057da-982a-4e3b-8c56-ab56720d4641)).
- AMD's Fab entry is an old FSR 3 page for engine versions 5.1 to 5.4 that points to AMD's site ([tested](https://www.fab.com/listings/0a68f49c-695c-4c85-86f7-18a7244296c2)).
- I found no NVIDIA DLSS entry on Fab. A forum user who asked was sent to NVIDIA's site ([web, 2024](https://forums.unrealengine.com/t/no-nvidia-plugins-on-fab-as-dlss/2120606)).

### The launcher engine must contain "Engine Source"

- A launcher older than 0.132.0 installed 5.8 and 5.9 with the Core Components only. The fix is: three dots next to Launch, "Manage modules and plugins", enable "Engine Source" and "Templates & Feature Packs" ([web](https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274)).
- Intel's plugin includes private engine headers from `D3D12RHI`, `VulkanRHI` and `Renderer`, so compiling it needs "Engine Source" (tested, read in the plugin's Build.cs files).

```powershell
# Is Engine Source installed? Exit code 1 means no.
$UE = 'C:\Program Files\Epic Games\UE_5.9'
if (-not (Test-Path "$UE\Engine\Source\Runtime\D3D12RHI\Private")) { Write-Error 'Engine Source is missing'; exit 1 }
```

## 3. TSR, the default

TSR needs shader model 5 on Direct3D 11, shader model 5 or 6 on Direct3D 12 and Vulkan ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine)). The page gives no Production-Ready, Beta or Experimental label that I could see. It runs after depth of field, so everything after it works at display resolution ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine)).

### Switching it on

```ini
; DefaultEngine.ini
[/Script/Engine.RendererSettings]
r.AntiAliasingMethod=4
r.TemporalAA.Upsampling=1
```

- `r.AntiAliasingMethod`: 0 off, 1 FXAA, 2 TAA, 3 MSAA, 4 TSR. The default is 4 ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)).
- `r.TemporalAA.Upsampling`: 1 means the temporal pass also does the upscaling. The default is 1 ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)).
- `r.TemporalAA.Upscaler`: 0 forces Epic's upscaler, 1 lets a third-party plugin take over. The default is 1 ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)).

### Quality levels

`sg.AntiAliasingQuality` has the levels 0 Low, 1 Medium, 2 High, 3 Epic, 4 Cinematic ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine)). In C++ use `UGameUserSettings::SetAntiAliasingQuality(int32)` with 0 to 4 ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UGameUserSettings)).

| Feature | On from level |
|---|---|
| Spatial anti-aliaser for rejected pixels, history resurrection | Medium |
| Flicker analysis, reprojection field | High |
| History at 200 percent (four times the update cost) | Epic |

Source for the table: ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine)).

The same page prints this example for index 3:

```ini
[AntiAliasingQuality@3]
r.FXAA.Quality=4
r.TemporalAA.Quality=2
r.TSR.History.R11G11B10=1
r.TSR.History.ScreenPercentage=200
r.TSR.History.UpdateQuality=3
r.TSR.ShadingRejection.Flickering=1
r.TSR.RejectionAntiAliasingQuality=2
r.TSR.Resurrection=1
```

### Screen percentage

- `r.ScreenPercentage` sets the render resolution for TSR and for every vendor plugin ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-upscalers-in-unreal-engine)).
- TSR's shaders cover 25 to 200 percent in total. A history of 200 allows 50 to 200, a history of 100 allows 25 to 100 ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-frequently-asked-questions-for-unreal-engine)).
- Epic advises less than 50 percent only above 4K. At 50 percent and 60 frames per second, the picture needs 66.6 ms to settle ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine)).
- `r.ScreenPercentage.Default.Desktop.Mode` is 1 by default ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)). The matching enum is `Manual, BasedOnDisplayResolution, BasedOnDPIScale` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/EScreenPercentageMode)). So a game that never sets the value probably does not render at 100 percent on a 4K screen (own view, from the order of the enum). Always set `r.ScreenPercentage` explicitly in performance and screenshot runs.
- `r.SecondaryScreenPercentage.GameViewport` is a fixed second step that cannot change in game ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/screen-percentage-with-temporal-upscale-in-unreal-engine)).

### Console variables and defaults

The page is served for 5.9 but was last updated on 2025-03-24, so single values may be older ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)).

| Variable | Default | Meaning |
|---|---|---|
| `r.TSR.History.ScreenPercentage` | 200 | History size, only 100 to 200 is supported; 200 on Epic and Cinematic, otherwise 100 |
| `r.TSR.History.UpdateQuality` | 3 | Quality of the history update |
| `r.TSR.History.SampleCount` | 16 | 8 to 32 |
| `r.TSR.History.R11G11B10` | 1 | Smaller history format; not possible with `r.PostProcessing.PropagateAlpha=1` |
| `r.TSR.RejectionAntiAliasingQuality` | 2 | Anti-aliasing where the history was rejected |
| `r.TSR.Resurrection` | 1 | Brings back older details; `.PersistentFrameCount` 2, `.PersistentFrameInterval` 31 |
| `r.TSR.ShadingRejection.Flickering` | 1 | `.FrameRateCap` 60, `.Period` 2, `.AdjustToFrameRate` 1, `.MaxParallaxVelocity` 10 |
| `r.TSR.Velocity.WeightClampingSampleCount` | 4 | 2.0 gives a sharper picture in motion |
| `r.TSR.Velocity.WeightClampingPixelSpeed` | 1 | Speed at which the clamping is complete |
| `r.TSR.ForceSeparateTranslucency` | 1 | |
| `r.TSR.AsyncCompute` | 2 | 0 to 3 |
| `r.TSR.16BitVALU` | 1 | 0 on NVIDIA through `r.TSR.16BitVALU.Nvidia` |
| `r.TSR.Visualize` | -1 | -2 to 7 |

- New in 5.9 are only alpha changes: `r.TSR.PrefilteredAlpha` (opt-in) and a history guide that is about 37 percent smaller with `r.TSR.AlphaChannel` on ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes)).
- The variable reference spells the last one `r.TSR.AplhaChannel`; the release notes write `r.TSR.AlphaChannel`. Two more names on the TSR page look like typing errors: `r.TSR.AsyncComputer` and `r.TSR.UpdateHistory`. Check a name on the PC by typing it with a question mark, for example `r.TSR.AlphaChannel ?` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/console-variables-cplusplus-in-unreal-engine)).

### Sharpening

- TSR has no sharpening pass. Epic points to `r.Tonemapper.Sharpen`; Fortnite uses 0.5 ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-frequently-asked-questions-for-unreal-engine)).
- The variable's default is -1 and it is clamped at 10 ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)).

### Cost, content and dynamic resolution

- With Epic anti-aliasing at 4K the history is 8K. Epic suggests the High level there and a separate menu entry for the history size ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-frequently-asked-questions-for-unreal-engine)).
- Resurrection doubles the memory of the history ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-frequently-asked-questions-for-unreal-engine)).
- Opaque materials with moving textures need the option "Has Pixel Animation", otherwise they smear ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine)).
- **Epic's pages disagree about dynamic resolution on Windows.** The TSR questions page says it is not supported on Windows ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-frequently-asked-questions-for-unreal-engine)). The dynamic resolution page lists "PC/Win64 (DX12 and Vulkan)" as supported, and further down names only consoles ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/dynamic-resolution-in-unreal-engine)). `r.DynamicRes.OperationMode` is 0 (off) by default. Do not build on it (own view).

## 4. NVIDIA Reflex through Epic's plugin

- The plugin is `Engine\Plugins\Runtime\Nvidia\Reflex\Reflex.uplugin` with the module `Reflex` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Reflex)). The page gives no Production-Ready, Beta or Experimental label.
- `#include "ReflexBlueprint.h"`, class `UReflexBlueprintLibrary`, all static ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/Reflex/UReflexBlueprintLibrary)):

```cpp
static bool        GetReflexAvailable();
static EReflexMode GetReflexMode();
static void        SetReflexMode(const EReflexMode Mode);
static float       GetGameToRenderLatencyInMs();
static float       GetGameLatencyInMs();
static float       GetRenderLatencyInMs();
static bool        GetFlashIndicatorEnabled();
static void        SetFlashIndicatorEnabled(const bool bEnabled);
```

- `EReflexMode` is `Disabled = 0`, `Enabled = 1`, `EnabledPlusBoost = 3` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/Reflex/EReflexMode)). There is no value 2.
- NVIDIA's own Streamline plugin replaces this one. It has the variable `r.Streamline.UnregisterReflexPlugin 1` for that, and NVIDIA calls the two incompatible ([olddoc](https://d29g4g2dyqv443.cloudfront.net/sites/default/files/DLSS_Frame_Generation_Quick_Start_Guide.pdf)).
- Intel's frame generation accepts no other latency solution, so set Reflex to `Disabled` before turning it on (tested, read in Intel's guide inside the [5.9 package](https://github.com/GameTechDev/XeSSUnrealPlugin/releases/download/v3.2.2/XeSS_UE5.9_Plugin_v3.2.2.zip)).

## 5. Intel XeSS 3.2.2, released for 5.9

### Download and check

- Release page: https://github.com/GameTechDev/XeSSUnrealPlugin/releases/tag/v3.2.2. It says "Support Unreal 5.9" and gives the sha256 below (web, read through a search result, because this machine cannot open GitHub release pages).
- The request for the file goes 302 then 200 without a sign-in. The same address with "5.10" gives 404 (tested).
- The prebuilt editor files carry `BuildId` 61469031 (tested, `Binaries/Win64/UnrealEditor.modules`). The released launcher engine reports `5.9.0-61469031+++UE5+Release-5.9` ([web](https://forums.unrealengine.com/t/ue-5-9-bug-report-editor-deadlocks-on-first-frame-on-macos-when-stage-manager-is-on/2886418)). So the files match the released engine.
- I did not run the plugin. There is no Unreal on this machine.

```powershell
$Proj = 'C:\Game\MyGame'
$Url  = 'https://github.com/GameTechDev/XeSSUnrealPlugin/releases/download/v3.2.2/XeSS_UE5.9_Plugin_v3.2.2.zip'
$Zip  = "$env:TEMP\XeSS_UE5.9_Plugin_v3.2.2.zip"
$Sha  = '21dce073872a87569b375204a1ccf5670fff8ce78f717f072f138ea396e18968'

curl.exe -L --fail --silent --show-error -o $Zip $Url
if ($LASTEXITCODE -ne 0) { exit 10 }
if ((Get-FileHash $Zip -Algorithm SHA256).Hash -ne $Sha) { Write-Error 'checksum differs'; exit 11 }   # -ne ignores case

# The zip has NO top folder, so the target folder must be named here.
New-Item -ItemType Directory -Force "$Proj\Plugins\XeSS" | Out-Null
Expand-Archive -LiteralPath $Zip -DestinationPath "$Proj\Plugins\XeSS" -Force
if (-not (Test-Path "$Proj\Plugins\XeSS\XeSS.uplugin")) { exit 12 }
```

- For C++ projects Intel recommends the folder `<Project>/Plugins/XeSS`. The plugin is then built with the project and needs no extra step for packaging ([web](https://raw.githubusercontent.com/GameTechDev/XeSSUnrealPlugin/main/README.md)).
- Some files in the folder `Documents` have the registered-trademark sign in their names. Delete that folder if a script or repository cannot handle it, but keep `Licenses` (tested, own view).

### Modules

| Loading phase | Modules |
|---|---|
| PostConfigInit | XeSSCommon, XeSSSDK, XeSSUnreal, XeSSPrePass, XeSSVulkanRHISetup, XeSSBlueprint, XeLLBlueprint, XeFGBlueprint |
| PostSplashScreen | XeSSCore, XeFGCore, XeFGRHI, XeLLCore |
| PostEngineInit | XeSSD3D11RHI, XeSSD3D12RHI, XeSSVulkanRHI |

Source: `XeSS.uplugin` in the [5.9 package](https://github.com/GameTechDev/XeSSUnrealPlugin/releases/download/v3.2.2/XeSS_UE5.9_Plugin_v3.2.2.zip) (tested). It says `"EngineVersion": "5.9.0"`, `"IsBetaVersion": false`, `"Installed": true`.

### Console variables

| Variable | Default | Meaning |
|---|---|---|
| `r.XeSS.Supported`, `r.XeFG.Supported`, `r.XeLL.Supported` | false | Read-only result of the hardware check |
| `r.XeSS.Enabled` | 0 | Super resolution on or off |
| `r.XeSS.Quality` | 2 | See the next table |
| `r.XeSS.OptimalScreenPercentage` | - | Read-only; the value that `r.ScreenPercentage` must get |
| `r.XeSS.AutoExposure` | 1 | |
| `r.XeSS.Version`, `r.XeFG.Version`, `r.XeLL.Version` | - | Read-only |
| `r.XeFG.Enabled` | 0 | Frame generation |
| `r.XeFG.MaxInterpolatedFrames` | 1 | 0 means the most the card supports |
| `r.XeFG.MaxInterpolatedFramesSupported` | - | Read-only |
| `r.XeFG.OverrideSwapChain` | **true** | Read-only at run time |
| `r.XeLL.Enabled` | 0 | Low latency |

Sources: [README](https://raw.githubusercontent.com/GameTechDev/XeSSUnrealPlugin/main/README.md) (web) and the source in the 5.9 package (tested).

| `r.XeSS.Quality` | Mode | Scale | `r.ScreenPercentage` = 100 / scale |
|---|---|---|---|
| 0 | Ultra Performance | 3.0 | 33.3 |
| 1 | Performance | 2.3 | 43.5 |
| 2 | Balanced | 2.0 | 50 |
| 3 | Quality | 1.7 | 58.8 |
| 4 | Ultra Quality | 1.5 | 66.7 |
| 5 | Ultra Quality Plus | 1.3 | 76.9 |
| 6 | Anti-Aliasing | 1.0 | 100 |

When the mode is set through the variable, the game must also set `r.ScreenPercentage` ([web](https://raw.githubusercontent.com/GameTechDev/XeSSUnrealPlugin/main/README.md)).

### C++ and Blueprint functions

Intel recommends these functions for a shipped game and the console variables only for tests ([web](https://raw.githubusercontent.com/GameTechDev/XeSSUnrealPlugin/main/README.md)). Names are from the 5.9 source (tested).

```cpp
#include "XeSSBlueprintLibrary.h"     // module XeSSBlueprint
UXeSSBlueprintLibrary::IsXeSSSupported();
UXeSSBlueprintLibrary::GetSupportedXeSSQualityModes();
UXeSSBlueprintLibrary::GetXeSSQualityMode();
UXeSSBlueprintLibrary::GetDefaultXeSSQualityMode(FIntPoint ScreenResolution);
UXeSSBlueprintLibrary::SetXeSSQualityMode(EXeSSQualityMode);
UXeSSBlueprintLibrary::GetXeSSQualityModeInformation(EXeSSQualityMode, float& ScreenPercentage);
// EXeSSQualityMode: Off, UltraPerformance, Performance, Balanced, Quality, UltraQuality, UltraQualityPlus, AntiAliasing

#include "XeFGBlueprintLibrary.h"     // module XeFGBlueprint
UXeFGBlueprintLibrary::IsXeFGSupported();
UXeFGBlueprintLibrary::GetSupportedXeFGModes();
UXeFGBlueprintLibrary::SetXeFGMode(EXeFGMode);          // Off, On, On2x, On3x, On4x
UXeFGBlueprintLibrary::IfRelaunchRequiredByXeFG();

#include "XeLLBlueprintLibrary.h"     // module XeLLBlueprint
UXeLLBlueprintLibrary::IsXeLLSupported();
UXeLLBlueprintLibrary::SetXeLLMode(EXeLLMode);
```

### Behaviour that surprises (read in the source, tested)

- The functions **crash on purpose** (`checkf`) when they are called before the core modules are loaded. Ask only after the engine has started.
- `SetXeSSQualityMode(Off)` leaves `r.ScreenPercentage` at **100**. The game must set the percentage for TSR afterwards.
- The plugin sets its variables and `r.ScreenPercentage` with at least the priority `ECVF_SetByCode`. Section 9 explains why this matters.
- If `r.ScreenPercentage` is outside the range of the mode, XeSS stays off and prints the red text "XeSS is off due to invalid screen percentage" on the screen. That text would appear in automatic screenshots.
- `GetSupportedXeSSQualityModes()` returns all modes and does not ask the card. Use `IsXeSSSupported()` for that.
- Super resolution acts only on the game viewport in Lit mode, and only if no other upscaler took the frame. In the editor it works in Play In Editor only.
- In commandlets such as cooking, the plugin skips its start and only writes "cannot run in running commandlet, skip initialization" to the log.
- When frame generation is supported, the plugin replaces the swap chain **even while `r.XeFG.Enabled` is 0**. Set `r.XeFG.OverrideSwapChain=0` unless the player chose it.
- `-XeSSDisabled`, `-XeFGDisabled` and `-XeLLDisabled` switch the parts off on the command line. `-XeFGOverrideSwapChainDisabled` leaves the swap chain alone.

### Hardware and limits

- Super resolution works with Direct3D 12 on non-Intel cards with shader model 6.4 and DP4a. Direct3D 11 works only on Intel Arc (tested, Intel's guide in the package).
- Frame generation needs Direct3D 12 and shader model 6.4. **"On non-Intel GPUs the maximum number of generated frames is one"** (tested, Intel's guide in the package).
- Frame generation is off in exclusive full screen, split screen and in the editor ([web](https://raw.githubusercontent.com/GameTechDev/XeSSUnrealPlugin/main/README.md)).
- Intel's low-latency part works on non-Intel cards only while its frame generation is on (tested, Intel's guide in the package).

### Licence

- The plugin source is under the MIT licence. The DLLs are under the Intel Simplified Software License (October 2022): they may be shipped unmodified, the copyright notice and terms must be included in the software and its documentation, Intel's name may not be used for promotion, and reverse engineering is not allowed (tested, folder `Licenses` in the [package](https://github.com/GameTechDev/XeSSUnrealPlugin/releases/download/v3.2.2/XeSS_UE5.9_Plugin_v3.2.2.zip)).
- `libxess.dll` is 77.8 MB and `libxess_fg.dll` 23.0 MB, so the plugin adds roughly 100 MB to the game (tested).

## 6. NVIDIA DLSS 4.5

### What is available

- For 5.9 there is only plugin **8.9.1 Beta for 5.9 Preview 2**. NVIDIA writes: "compatible only with UE 5.9 (Preview 2). It is experimental and should not be used in shipping titles" ([web](https://developer.nvidia.com/rtx/dlss)). I read the page twice on 2026-12-24.
- The final version 8.9.0 (2026-10-16) covers 5.5 to 5.8 ([web](https://developer.nvidia.com/rtx/dlss)).
- Two users on [NVIDIA's forum](https://forums.developer.nvidia.com/t/i-already-compiled-all-dlss-plugins-for-ue5-9-why-officials-so-slow/392426) report that the source in the beta package compiles for the released 5.9 and works (web). A similar post on [Epic's forum](https://forums.unrealengine.com/t/lighting-and-rendering-updates/2853016) may come from one of the two. This would do for a private test after a person has accepted the licence. It does not lift NVIDIA's warning about shipping.
- I found no statement on whether the ready-made beta files load in the released 5.9 without a rebuild. Expect that they do not, because they were built for Preview 2 (own view).
- In the same thread users offer their compiled files by mail. Do not use files from there (own view).
- DLSS 5 is not public for Unreal ([web, 2026-11-09](https://forums.developer.nvidia.com/t/official-dlss-5-neural-rendering-plugin-access-for-unreal-engine-5-8-2/382731)).

```text
5.9 beta (tested, 200, 1,177,546,140 bytes, no sign-in):
https://developer.nvidia.com/downloads/assets/gameworks/downloads/secure/dlss/ue-dlss-5.9/8.9.1/2026.11.24_ue5.9_preview2_dlss4.5plugin_v8.9.1_beta.zip
```

### The licence step a person must do

- The licence text in the package says: "if you don't accept all the terms and conditions of this Agreement, do not download, install or use the SDK" (tested). The server does not enforce it, but a script must not make this decision. A person has to read and accept it once.
- Only an adult may accept it. A person who is under age needs the consent of a parent or legal guardian ([web, NVIDIA's public licence text](https://raw.githubusercontent.com/NVIDIA/DLSS/main/LICENSE.txt)).

### Plugins and modules in the package (tested, file list only)

| Plugin | Modules | Needed for |
|---|---|---|
| `DLSS` | DLSS, DLSSBlueprint, DLSSUtility, NGXRHI, NGXD3D11RHI, NGXD3D12RHI, NGXVulkanRHI, NGXVulkanRHIPreInit, DLSSEditor | Super Resolution, DLAA, Ray Reconstruction |
| `StreamlineNGXCommon` | shared part | everything |
| `StreamlineCore` | StreamlineCore, StreamlineBlueprint, StreamlineRHI, StreamlineD3D11RHI, StreamlineD3D12RHI, StreamlineDXGIRHI, StreamlineExtension, StreamlineShaders | Frame Generation, Reflex |
| `StreamlineDLSSG` | StreamlineDLSSGBlueprint | Frame Generation |
| `StreamlineReflex` | StreamlineReflexBlueprint | NVIDIA's own Reflex |
| `StreamlineDeepDVC` | | RTX Dynamic Vibrance |
| `NIS` | NISCore, NISShaders, NISBlueprint | Sharpening and simple scaling on any card |

- For Super Resolution alone, `DLSS` and `StreamlineNGXCommon` are enough ([web](https://www.nerwy-ue.com/docs/easy-options-menu-3-0/external-upscaling-setup/)).
- `nvngx_dlss.dll` is 59.0 MB and `nvngx_dlssd.dll` 48.3 MB (tested).

### Variables and functions

The names below come from NVIDIA's public frame generation guide for Unreal 5.2 ([olddoc](https://d29g4g2dyqv443.cloudfront.net/sites/default/files/DLSS_Frame_Generation_Quick_Start_Guide.pdf)) and from a public copy of its Super Resolution documentation, uploader not verified ([web](https://pastebin.com/XXs6Sng7)). Check them against the headers of the final 5.9 package.

| Name | Default | Meaning |
|---|---|---|
| `r.NGX.Enable` | 1 | Read-only; also `-ngxenable`, `-ngxdisable` |
| `r.NGX.DLSS.Enable` | **1** | Super Resolution on or off |
| `r.NGX.DLSS.DenoiserMode` | 0 | 1 is Ray Reconstruction |
| `r.NGX.DLSS.Preset` | not stated | Model choice |
| `r.NGX.LogLevel` | not stated | Amount of log output. The option `-ngxdisableota` stops model updates over the network |
| `r.Streamline.DLSSG.Enable` | 0 | Frame Generation |
| `t.Streamline.Reflex.Enable` | 0 | |
| `t.Streamline.Reflex.Mode` | 1 | 0 off, 1 low latency, 2 with boost |

- `UDLSSLibrary` (module `DLSSBlueprint`, header `DLSSLibrary.h`): `EnableDLSS`, `GetDLSSModeInformation` and nodes to ask for support, supported modes and the lowest driver version.
- `UStreamlineLibraryDLSSG` (module `StreamlineDLSSGBlueprint`): `IsDLSSGSupported`, `QueryDLSSGSupport`, `GetSupportedDLSSGModes`, `SetDLSSGMode`, `GetDLSSGMode`, `GetDLSSGFrameTiming`.
- `UStreamlineLibraryReflex` (module `StreamlineReflexBlueprint`): `IsReflexSupported`, `SetReflexMode`, `GetReflexMode`.
- Since Unreal 5.1 the plugin does not set the render resolution. The game sets `r.ScreenPercentage`, and the plugin picks the matching mode ([web](https://pastebin.com/XXs6Sng7)).

```cpp
// from a third-party guide: https://raw.githubusercontent.com/Friqhers/UpscalerSwitcherDocs/main/README.md (web)
#include "DLSSLibrary.h"   // "DLSSBlueprint" in the Build.cs
bool bIsSupported, bIsFixedScreenPercentage;
float Optimal, Min, Max, Sharpness;
UDLSSLibrary::GetDLSSModeInformation(Mode, ScreenResolution, bIsSupported, Optimal,
    bIsFixedScreenPercentage, Min, Max, Sharpness);
```

For Ray Reconstruction the documentation also turns off Unreal's own denoisers ([web](https://pastebin.com/XXs6Sng7)):

```ini
[SystemSettings]
r.Lumen.Reflections.BilateralFilter=0
r.Lumen.Reflections.ScreenSpaceReconstruction=0
r.Lumen.Reflections.Temporal=0
r.Shadow.Denoiser=0
```

A user of the self-compiled 5.9 version says that Ray Reconstruction removes some fine details where the noise is strong ([web](https://forums.unrealengine.com/t/lighting-and-rendering-updates/2853016)).

### Frame Generation needs

- Windows 10 build 19041 or later, and **hardware-accelerated GPU scheduling must be on** in the Windows display settings ([web, NVIDIA](https://raw.githubusercontent.com/NVIDIA-RTX/Streamline/main/docs/ProgrammingGuideDLSS_G.md)). A change needs a Windows restart ([web, NVIDIA](https://raw.githubusercontent.com/NVIDIA-RTX/Streamline/main/docs/ProgrammingGuideDLSS_G.md)). Microsoft introduced the option as off by default ([web, Microsoft, 2020](https://devblogs.microsoft.com/directx/hardware-accelerated-gpu-scheduling/)). A script can read the state from the registry; 2 means on (memory, test it on the PC):

```powershell
(Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\GraphicsDrivers').HwSchMode
```

- The dynamic mode needs driver 595.41 or later and Direct3D 12 ([web, NVIDIA](https://raw.githubusercontent.com/NVIDIA-RTX/Streamline/main/docs/ProgrammingGuideDLSS_G.md)).
- NVIDIA estimates 272 MB of video memory at 1080p, 489 MB at 1440p and 725 MB at 4K ([web, NVIDIA](https://raw.githubusercontent.com/NVIDIA-RTX/Streamline/main/docs/ProgrammingGuideDLSS_G.md)).
- It works fully only in packaged games or with `-game`, not in the editor viewport ([olddoc](https://d29g4g2dyqv443.cloudfront.net/sites/default/files/DLSS_Frame_Generation_Quick_Start_Guide.pdf)).

### Known problems

- Installing the plugin turns Super Resolution on, because `r.NGX.DLSS.Enable` is 1. Set it to 0 in the ini file.
- "Ultra Quality" is always reported as not supported ([web](https://forums.developer.nvidia.com/t/isdlssmodesupported-returns-false-on-ue5-4-when-ultra-quality-mode-selected/299032)).
- `StreamlineDLSSGBlueprint` loads late. A GameInstance Blueprint that uses its nodes breaks ([web](https://forums.developer.nvidia.com/t/streamlinedlssg-plugin-initialization-timing-issue/327831)).
- Users report more latency with VSync when the plugin is installed, even with DLSS off ([web](https://forums.developer.nvidia.com/t/how-to-turn-off-dlss-in-unreal-engine/331819)).

### Licence for a shipped game

From the NVIDIA RTX SDKs License of 2024-03-14 ([web](https://raw.githubusercontent.com/NVIDIA/DLSS/main/LICENSE.txt)):

- The files may be shipped only in object code inside a program that has material functions of its own.
- DLSS may be used only on systems with NVIDIA cards.
- **NVIDIA must be told before a commercial release**, at https://developer.nvidia.com/sw-notification.
- **NVIDIA's marks must appear on the splash screen, in the about box if there is one, and in the credits.**
- Using the SDK includes agreeing that NVIDIA may update it over the network on players' computers, and may switch the DLSS part off as a last resort if serious problems are not fixed.
- Pre-release versions are not meant for production.

## 7. AMD FSR

- Version 4.1.2 supports 5.3.2 to 5.8, Direct3D 12 only ([web](https://gpuopen.com/learn/ue-fsr/)). The download needs no sign-in (tested, https://gpuopen.com/download-ue-fsr-plugin/ leads to a file of 2,705,716,304 bytes). The licence is MIT (tested, `LICENSE.txt` in the package).
- **It cannot be recompiled for 5.9 without changes.** The 5.8 source contains this line (tested):

```cpp
#if UE_VERSION_AT_LEAST(5, 9, 0)
#error "Unsupported Unreal Engine 5 version - update the definition for FFXRDGBuilderBase"
```

- The plugin copies the layout of private engine classes. Removing the check without adapting these copies could corrupt memory (own view).
- On NVIDIA cards it uses the older analytical method 3.1.6 instead of the machine-learning one ([web](https://gpuopen.com/learn/ue-fsr/)).
- Installing it turns on both parts, because `r.FidelityFX.FSR.Enabled` and `r.FidelityFX.FI.Enabled` are 1 (tested, source).
- `r.FidelityFX.FSR.QualityMode`: 0 Native AA 1.0x, 1 Quality 1.5x (default), 2 Balanced 1.7x, 3 Performance 2.0x, 4 Ultra Performance 3.0x. The plugin sets `r.ScreenPercentage` itself and puts the old value back when it is turned off (tested, source).
- `r.FidelityFX.FSR.Sharpness` is 0 to 1, default 0. Version 3 of the plugin used the prefix `r.FidelityFX.FSR3.` (tested and [web](https://raw.githubusercontent.com/Friqhers/UpscalerSwitcherDocs/main/README.md)).
- There is no Blueprint library. C++ offers `IFFXFSRTemporalUpscalingModule` in the module `FFXFSRTemporalUpscaling`; its support check looks only at shader model 5 (tested, source).
- AMD's rule for switching: only one external upscaler at a time, turn the current one off before the next one on ([web](https://gpuopen.com/learn/ue-fsr/)).
- **Do not enable AMD's and NVIDIA's frame generation plugins in the same game.** AMD's code treats every custom present object as its own without a check (tested, `FFXFrameInterpolation.cpp`). A third-party plugin author reports heap damage from this ([web](https://raw.githubusercontent.com/Friqhers/UpscalerSwitcherDocs/main/README.md)).

## 8. What works on our card

| Feature | Works | Basis |
|---|---|---|
| TSR | Yes | Vendor-neutral shaders |
| Epic's Reflex plugin | Expected | Read `GetReflexAvailable()` on the PC |
| DLSS Super Resolution, DLAA, Ray Reconstruction | Yes, with a 5.9 plugin | [NVIDIA](https://developer.nvidia.com/rtx/dlss) (web) |
| DLSS Multi Frame Generation, up to five generated frames | Yes, with a 5.9 plugin | NVIDIA names "GeForce RTX 50 Series and RTX PRO Blackwell Generation GPUs" ([web](https://developer.nvidia.com/rtx/dlss)) |
| XeSS Super Resolution | Yes, general shader path | Intel's guide (tested) |
| XeSS Frame Generation | One generated frame | Intel's guide (tested) |
| FSR Upscaling and Frame Generation | Only the analytical versions, no 5.9 build | [AMD](https://gpuopen.com/learn/ue-fsr/) (web) |

The PC's card says nothing about players' cards. The menu must ask the running system, never compare card names (own view).

### Licences for a shipped game

| Part | Licence | What the game must do |
|---|---|---|
| TSR and Epic's Reflex plugin | Part of the engine | Nothing beyond the engine's own licence (own view) |
| Intel XeSS | MIT for the plugin, Intel Simplified Software License for the DLLs (tested, folder `Licenses`) | Ship the DLLs unmodified; include the copyright notice and terms in the game and its documentation; no advertising with Intel's name |
| AMD FSR | MIT (tested, `LICENSE.txt` in the package) | Include the copyright notice and the licence text |
| NVIDIA DLSS | NVIDIA RTX SDKs License ([web](https://raw.githubusercontent.com/NVIDIA/DLSS/main/LICENSE.txt)) | Accepted by an adult; tell NVIDIA before a commercial release; NVIDIA marks on splash screen, about box and credits; no pre-release version in production |

This is a reading of the texts, not legal advice.

## 9. The settings menu: switching without a restart

### What can switch at once

| Setting | Restart |
|---|---|
| TSR, XeSS, DLSS, FSR super resolution and their quality | No ([web](https://raw.githubusercontent.com/Friqhers/UpscalerSwitcherDocs/main/README.md)) |
| Reflex mode | No, `SetReflexMode` is a run-time function ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/Reflex/UReflexBlueprintLibrary)); not tested here |
| Frame generation of the vendor that owns the swap chain | No ([web](https://raw.githubusercontent.com/Friqhers/UpscalerSwitcherDocs/main/README.md)) |
| Another vendor's frame generation | Yes, by the documentation of [Intel](https://raw.githubusercontent.com/GameTechDev/XeSSUnrealPlugin/main/README.md) and [AMD](https://gpuopen.com/learn/ue-fsr/) (web) |

One third-party plugin claims to change the frame generation vendor while the game runs. It closes and rebuilds the game window, calls this experimental, and supports engine versions up to 5.8 ([web](https://raw.githubusercontent.com/Friqhers/UpscalerSwitcherDocs/main/README.md)).

### The order that works

This order follows from the behaviour in sections 5 to 7 (own view, not run):

1. Turn the active external upscaler off.
2. Make sure of `r.AntiAliasingMethod 4`, `r.TemporalAA.Upsampling 1`, `r.TemporalAA.Upscaler 1`.
3. Set `r.ScreenPercentage` for the new choice. XeSS leaves 100 behind, FSR puts an older value back.
4. Turn the new upscaler on, in the same game-thread step for XeSS and one frame later for the others.
5. Save the player's choice, and show the saved choice in the menu. Do not read it back from the vendor, because some switches take effect a few frames later ([web](https://raw.githubusercontent.com/Friqhers/UpscalerSwitcherDocs/main/README.md)).

### The priority trap

Unreal ignores a change that comes with a lower priority than the last one. The order in 5.9, from low to high ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/EConsoleVariableFlags)):

```text
Constructor < Scalability < GameSetting < ProjectSetting < SystemSettingsIni < PluginLowPriority
< DeviceProfile < PluginHighPriority < GameOverride < ConsoleVariablesIni < Hotfix < Preview
< Commandline < Code < Temp < Console
```

- Intel's plugin sets `r.ScreenPercentage` with at least the priority **Code** (tested, `XeSSUnrealCore.h`). After that, the lower priorities, such as the resolution scale of the scalability settings, no longer change it in this session (own view).
- A value typed into the console has the highest priority **Console** ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/EConsoleVariableFlags)). `-ExecCmds` should count as console input too (memory). A plain `Set(..., ECVF_SetByCode)` is then ignored, and the menu looks broken.
- The way out is the call that Intel's 5.9 package uses. It keeps a higher priority if there is one: `SetWithCurrentPriority(Value, NAME_None, ECVF_SetByConsole, ECVF_SetByCode)`. The parameters are value, tag, highest priority, lowest priority ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/IConsoleVariable), tested in Intel's source).
- `DumpCVars r. -setby=Code` lists which variables were set with a certain priority ([olddoc, 5.5](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-5-release-notes?application_version=5.5)).

### Code

This is a sketch. It was **not compiled**, because there is no Unreal on the machine that wrote it.

```cpp
#include "HAL/IConsoleManager.h"
#include "Interfaces/IPluginManager.h"      // module "Projects"
#if WITH_XESS_PLUGIN
#include "XeSSBlueprintLibrary.h"
#endif

enum class EGameUpscaler : uint8 { TSR, XeSS };   // DLSS and FSR follow when released 5.9 plugins exist

template <typename T>
static void SetVar(const TCHAR* Name, T Value)
{
	if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		// value, tag, highest priority, lowest priority
		Var->SetWithCurrentPriority(Value, NAME_None, ECVF_SetByConsole, ECVF_SetByCode);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Console variable %s does not exist"), Name);
	}
}

// Call this only after the engine has started, at the earliest one tick after OnPostEngineInit.
static bool IsXeSSUsable()
{
	if (!IPluginManager::Get().FindEnabledPlugin(TEXT("XeSS")).IsValid())
	{
		return false;                                  // plugin absent
	}
	const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("r.XeSS.Supported"));
	return Var != nullptr && Var->GetBool();           // false on unsupported cards and in commandlets
}

void ApplyUpscaler(EGameUpscaler Wanted, int32 Quality /* 0 performance, 1 balanced, 2 quality, 3 native */)
{
#if WITH_XESS_PLUGIN
	const bool bXeSS = IsXeSSUsable();
	if (bXeSS)
	{
		UXeSSBlueprintLibrary::SetXeSSQualityMode(EXeSSQualityMode::Off);   // leaves r.ScreenPercentage at 100
	}
#endif

	SetVar(TEXT("r.AntiAliasingMethod"), 4);
	SetVar(TEXT("r.TemporalAA.Upsampling"), 1);
	SetVar(TEXT("r.TemporalAA.Upscaler"), 1);

#if WITH_XESS_PLUGIN
	if (Wanted == EGameUpscaler::XeSS && bXeSS)
	{
		static const EXeSSQualityMode Modes[] = { EXeSSQualityMode::Performance, EXeSSQualityMode::Balanced,
			EXeSSQualityMode::Quality, EXeSSQualityMode::AntiAliasing };
		UXeSSBlueprintLibrary::SetXeSSQualityMode(Modes[FMath::Clamp(Quality, 0, 3)]);   // also sets r.ScreenPercentage
		return;
	}
#endif

	static const float Percent[] = { 50.f, 58.f, 67.f, 100.f };                          // own choice for TSR
	SetVar(TEXT("r.ScreenPercentage"), Percent[FMath::Clamp(Quality, 0, 3)]);
}
```

### Settings that keep everything off at the start

```ini
; DefaultEngine.ini - should do no harm while a plugin is absent (own view)
[SystemSettings]
r.XeSS.Enabled=0
r.XeFG.Enabled=0
r.XeFG.OverrideSwapChain=0
r.NGX.DLSS.Enable=0
r.Streamline.DLSSG.Enable=0
r.FidelityFX.FSR.Enabled=0
r.FidelityFX.FI.Enabled=0
r.FidelityFX.FI.OverrideSwapChainDX12=0
```

- `[SystemSettings] r.XeFG.OverrideSwapChain=0` is Intel's own example ([web](https://raw.githubusercontent.com/GameTechDev/XeSSUnrealPlugin/main/README.md)). The other lines follow the same pattern (own view).
- `[SystemSettings]` has a lower priority than Code, so the menu can still change the values that are not read-only.

### Frame generation, later

- Unreal uses exactly one swap chain provider, the first one registered that fits ([web](https://raw.githubusercontent.com/Friqhers/UpscalerSwitcherDocs/main/README.md)). So write the chosen vendor to an ini file and apply it at the next start.
- `UXeFGBlueprintLibrary::IfRelaunchRequiredByXeFG()` tells whether a restart is needed for Intel's part (tested, source).
- Start NVIDIA's frame generation only after a map has loaded and a frame was drawn. Earlier it can hang the game ([web](https://raw.githubusercontent.com/Friqhers/UpscalerSwitcherDocs/main/README.md)).
- `stat FPS` does not count generated frames ([web](https://raw.githubusercontent.com/GameTechDev/XeSSUnrealPlugin/main/README.md)). Keep frame generation off in all performance runs, otherwise the numbers mislead (own view).

## 10. Compiling and running without a plugin

### Project file

`"Optional": true` tells Unreal that "the game should silently ignore it not being present" ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Projects/FPluginReferenceDescriptor)). In the file the leading `b` of the C++ name is dropped ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/plugins-in-unreal-engine)). Without it, a missing plugin stops an unattended start with a question (memory).

```json
"Plugins": [
  { "Name": "Reflex", "Enabled": true, "SupportedTargetPlatforms": [ "Win64" ] },
  { "Name": "XeSS",   "Enabled": true, "Optional": true, "SupportedTargetPlatforms": [ "Win64" ] }
]
```

### Build.cs

`PrivateDefinitions`, `PrivateDependencyModuleNames`, `ExternalDependencies` and `ModuleDirectory` are documented members ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/module-properties-in-unreal-engine)). The code is a sketch and was not compiled.

```csharp
using System.IO;
using UnrealBuildTool;

public class MyGame : ModuleRules
{
	public MyGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "Projects" });

		// Source/MyGame/MyGame.Build.cs, so the project folder is two levels up
		string XeSS = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "Plugins", "XeSS", "XeSS.uplugin"));
		bool bXeSS = Target.Platform == UnrealTargetPlatform.Win64 && File.Exists(XeSS);
		PrivateDefinitions.Add("WITH_XESS_PLUGIN=" + (bXeSS ? "1" : "0"));
		if (bXeSS)
		{
			PrivateDependencyModuleNames.Add("XeSSBlueprint");
			ExternalDependencies.Add(XeSS);
		}
	}
}
```

- The build tool may keep an old result when only a plugin folder appears or disappears. The script that installs or removes the plugin should also renew the date of the Build.cs file (own view).
- After a plugin was removed, build again before starting the editor. The old game DLL still asks for the plugin's module (own view).

### Asking at run time

- **Presence:** `IPluginManager::Get().FindEnabledPlugin(TEXT("XeSS"))` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Projects/IPluginManager)).
- **Support:** the vendor's function or read-only variable, for example `r.XeSS.Supported`.
- Do not take "the console variable exists" as proof on its own. Unreal creates a placeholder for a name that stands only in an ini file; the flag is `ECVF_CreatedFromIni` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/EConsoleVariableFlags)).

### Epic's neutral interface

5.9 documents `IUpscalerModularFeature` in the runtime module `VirtualProduction`. It "provides a way to interact with the upscaler without requiring the presence of their specific plugins" ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/VirtualProduction/IUpscalerModularFeature)).

```cpp
#include "Features/IModularFeatures.h"
#include "IUpscalerModularFeature.h"          // Build.cs: "VirtualProduction"

for (IUpscalerModularFeature* Feature : IModularFeatures::Get()
	.GetModularFeatureImplementations<IUpscalerModularFeature>(FName(IUpscalerModularFeature::ModularFeatureName)))
{
	UE_LOG(LogTemp, Display, TEXT("Upscaler %s enabled=%d"),
		*Feature->GetName().ToString(), Feature->IsFeatureEnabled() ? 1 : 0);
}
```

- `ModularFeatureName` is a `const TCHAR*`, and the search function takes an `FName` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/IModularFeatures)). The loop is a sketch and was not compiled.
- Other members are `GetDisplayName`, `GetTooltipText`, `GetSettings(FInstancedPropertyBag&)`, `SetupSceneView` and `PostConfigureViewFamily`.
- NVIDIA's 5.9 beta contains an implementation (`DLSSUpscalerModularFeature.cpp`, tested in the file list). Intel's 3.2.2 and AMD's 4.1.2 contain none (tested, searched the source). So it can report DLSS, but it does not replace the menu logic.

### ITemporalUpscaler

- Header `TemporalUpscaler.h`, module Renderer, "Interface for implementing third party temporal upscaler" ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Renderer/ITemporalUpscaler)). The full name is `UE::Renderer::Private::ITemporalUpscaler` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FSceneViewFamily)).

```cpp
FOutputs AddPasses(FRDGBuilder& GraphBuilder, const FSceneView& View, const FInputs& Inputs) const;
ITemporalUpscaler* Fork_GameThread(const FSceneViewFamily& ViewFamily) const;
const TCHAR* GetDebugName();
float GetMinUpsampleResolutionFraction();
float GetMaxUpsampleResolutionFraction();
```

- A plugin attaches itself in a scene view extension with `FSceneViewFamily::SetTemporalUpscalerInterface(...)` and should first check that `GetTemporalUpscalerInterface()` is null ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FSceneViewFamily) for the functions; tested for how Intel and AMD do it).
- A game that only offers finished plugins never touches this interface. It is needed only for an upscaler of one's own.
- Epic says the 5.3 crash when switching between third-party upscalers "has been addressed" ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-frequently-asked-questions-for-unreal-engine)).

## 11. NVIDIA's RTX branch and RTX Kit

| Feature | Plugin for stock 5.9 | What it needs |
|---|---|---|
| NvRTX branch | No | NVIDIA offers 5.4 to 5.8 and 4.27, nothing for 5.9 ([web](https://developer.nvidia.com/game-engines/unreal-engine/rtx-branch)). Needs linked Epic and GitHub accounts, an accepted invitation and an engine built from source |
| RTX Mega Geometry | No | NVIDIA's page lists it in an experimental branch, "not fully validated", with "limitations and regressions not suitable for shipping games" ([web](https://developer.nvidia.com/game-engines/unreal-engine/rtx-branch)). A forum user says that it is also in NvRTX 5.7 and 5.8 ([web](https://forums.developer.nvidia.com/t/mega-geometry-already-included-in-5-7-branch/372812)) |
| Neural texture compression | No official plugin found | SDK 0.10.1 is a beta. On Direct3D 12 its fast path needs a preview Agility SDK, Windows Developer Mode and a pre-release driver 620.12 ([web](https://raw.githubusercontent.com/NVIDIA-RTX/RTXNTC/main/README.md)). A community project exists for 5.8.4 and changes 13 engine files ([web](https://raw.githubusercontent.com/cn2005/UE-NTC/master/README.md)) |
| RTX Direct Illumination, RTX Global Illumination, NRD denoisers | No | Part of the engine branch ([web](https://developer.nvidia.com/game-engines/unreal-engine/rtx-branch)) |
| Opacity micromaps, full Ray Reconstruction inputs | No | They change the renderer ([web](https://www.qlabsdigital.com/blog/nvrtx-ue59)) |
| DLSS SR, RR, FG, Reflex, NIS | Yes in principle, see section 6 | Work as plugins without engine changes ([web](https://www.qlabsdigital.com/blog/nvrtx-ue59)) |

- One developer moved NVIDIA's six plugins from the 5.8.3 branch to a stock 5.9 preview. It took 22 corrections of text formats in nine files and no engine change ([web](https://www.qlabsdigital.com/blog/nvrtx-ue59)).
- The current Mega Geometry SDK sample is 2.2.1 (tested, tag list). It asks for driver 621.01 or later and recommends 10 GB of video memory ([web](https://raw.githubusercontent.com/NVIDIA-RTX/RTXMG/main/README.md)).
- The 5.9 release notes do not mention Mega Geometry, DLSS, FSR, XeSS or frame generation ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes), I searched the text).
- **What stock 5.9 offers instead:** `r.RayTracing.Nanite.Mode` is 0 (ray tracing sees the simplified fallback mesh, default) or 1 (streamed-out Nanite mesh) ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)). Mode 1 costs memory and build time, so measure it on the PC before using it (own view).

## 12. Checks for unattended runs

| Question | How a script finds out |
|---|---|
| Which upscaler is active? | `show VisualizeTemporalUpscaler` shows its name with input and output resolution ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-upscalers-in-unreal-engine)). Take a screenshot |
| Did XeSS start? | Log line `Set r.XeSS.Supported to true`, and the file `Saved\Logs\xess.log`, also in Shipping builds (tested and [web](https://raw.githubusercontent.com/GameTechDev/XeSSUnrealPlugin/main/README.md)) |
| Did Intel replace the swap chain? | Log line `Override swap chain: 1` (tested, source) |
| Did DLSS start? | `LogDLSS: NVIDIA NGX DLSS supported 1` ([web](https://pastebin.com/XXs6Sng7)) and `NVIDIA Streamline supported 1` ([olddoc](https://d29g4g2dyqv443.cloudfront.net/sites/default/files/DLSS_Frame_Generation_Quick_Start_Guide.pdf)) |
| What does TSR cost? | `stat tsr` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine)); for plugins `stat XeSS`, `stat DLSS` |

```powershell
Select-String -Path "$Proj\Saved\Logs\*.log" -Pattern `
  'Set r\.Xe(SS|FG|LL)\.Supported to', 'Override swap chain', 'NGX DLSS supported', 'Streamline supported', `
  'does not exist', "wasn't set \(Priority"
```

- **Screenshots:** `HighResShot` with another size than the running output resolution restarts XeSS and drops its collected detail, so the picture is worse than the game ([web](https://raw.githubusercontent.com/GameTechDev/XeSSUnrealPlugin/main/README.md)). Use the size set with `r.SetRes`.
- Let a scene stand for some frames before a screenshot, because every temporal upscaler has to settle first (own view).
- `DisableAllScreenMessages` hides red plugin messages in pictures (memory).

## 13. Open points

1. When will NVIDIA release the final plugin for 5.9? Read https://developer.nvidia.com/rtx/dlss again every few days; today the text is "UE 5.9 (Preview 2) DLSS Plugin (Beta)".
2. When will AMD release a 5.9 build? See https://gpuopen.com/learn/ue-fsr/.
3. Nothing in this file was run in Unreal. The first run on the PC must confirm that XeSS 3.2.2 compiles with the project and that `r.XeSS.Supported` becomes true on the PC's card.
4. The DLSS function and variable names come from documents of about 2023. Compare them with the headers of the final package.
5. Does Epic's Reflex plugin report support on our card? NVIDIA's pages do not say it for Epic's plugin.
6. The default values of `r.TSR.*` come from a page last updated in March 2025. `DumpCVars r.TSR` on the PC gives the true 5.9 values.
7. Does the installed launcher engine contain "Engine Source"?
8. Will the game be sold or free? That decides whether NVIDIA must be told before the release.

## 14. How this was researched

- I read Epic's 5.9 documentation, the vendor pages, public forums, and the text files inside Intel's and AMD's packages. I sent header requests to check downloads and sizes.
- I could not open github.com pages, intel.com or gamedev.net from this machine (error 403). README files on GitHub are therefore cited by their raw addresses. The release note and checksum of XeSS 3.2.2 come from a search result.
- Epic's public source repository on GitHub counts a download as acceptance of its licence. I fetched its list of commits without source files and two text files before I knew this, then deleted everything. I used no engine source for this file.
- NVIDIA's package: I fetched the file list and two licence files (about 1.3 MB). After I had read that nobody may download without accepting the terms, I deleted them and fetched nothing more.
- Mistake: one page request followed a redirect and saved AMD's complete package of 2.7 GB, far above the allowed 60 MB. I deleted it at once and used a guarded tool afterwards.
