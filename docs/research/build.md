# Compiling and packaging with an installed Unreal Engine 5.9 on Windows, from PowerShell

Written 2026-12-24. The game project is called `Borderline` in all examples.

**How to read the labels.** Every fact ends with a label and a link.

| Label | Meaning |
|---|---|
| doc | read on an official Epic or Microsoft page for the current version |
| olddoc | official page or release notes of an older version |
| web | another page, mostly Epic's developer forum: real logs, answers of Epic staff, support cases, user reports |
| tested | run here on Linux with PowerShell 7.7.1; no Windows PC and no Unreal Engine was available |
| memory | own knowledge, not confirmed by a page |
| own advice | a recommendation drawn from the facts |

Nothing in this file was run against a real Unreal Engine 5.9. The engine source on GitHub was not read, because its README says that using it means accepting the EULA ([web][gh]). The points that only the source or the PC can settle are in section 13.

---

## 1. Short answer: what to do

1. **Toolchain.** Install MSVC toolset **14.50** (x64) and Windows SDK **10.0.26100**, from Visual Studio 2026 or from its Build Tools. Visual Studio 2022 17.14 with toolset 14.44 also works. Pin the toolset in `BuildConfiguration.xml`, because 14.51 is not supported and a 5.9.0 editor that was compiled with 14.52 crashed at start (section 3).
2. **Engine folder.** Find it by script and check it with `Engine\Build\Build.version`. The new Epic Games Launcher no longer writes `LauncherInstalled.dat` (section 2).
3. **Target files.** Use `BuildSettingsVersion.V8` and `EngineIncludeOrderVersion.Unreal5_9` in both Target.cs files and change no other target-wide compile setting. An installed engine refuses such changes (section 4).
4. **Compile** the editor target with `Build.bat`, with the editor closed (section 5).
5. **Package** with `RunUAT.bat BuildCookRun ... -build -cook -stage -pak -iostore -package -archive -unattended` (section 6).
6. **Zenserver.** Put `LimitProcessLifetime=false` in `[Zen.AutoLaunch]`, and never wait for a build with `Start-Process -Wait`, because that also waits for the Zenserver that stays alive (sections 6.4 and 11).
7. **Judge a run** by three things together: the exit code, the files that must exist, and a scan of the log.
8. **Automated tests** should start `Windows\Borderline\Binaries\Win64\Borderline.exe` directly, not the small exe in the root folder (section 7).
9. **Logs.** Use Development packages for tests, because Shipping writes no log by default (section 8).
10. **Plain C++.** The simplest safe layout is to keep the plain files inside a module folder under `Source\` and let the Linux tests compile them from there (section 10).
11. **Folders.** Use a short project path with plain ASCII letters, such as `D:\bl`, outside OneDrive and Dropbox. Check Smart App Control before the first build (section 12).

---

## 2. Finding the installed engine without the launcher window

### 2.1 Where the information is

| Place | Content | Status with 5.9 | Label |
|---|---|---|---|
| `C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat` | JSON, `InstallationList` with `InstallLocation`, `NamespaceId`, `ItemId`, `ArtifactId`, `AppVersion`, `AppName` (`UE_5.5` style) | Written by the old launcher only | web [F2651662], [F2884076] |
| `%LOCALAPPDATA%\com.epicgames.eglv2\installations.jsonl` | New launcher, one JSON object per line | 5.9's own code reads the new file; a user saw `UE_5.9` listed there as complete (on a Mac) | web [F2884076], [egl] |
| `HKLM\SOFTWARE\EpicGames\Unreal Engine\5.9`, value `InstalledDirectory` | Install folder | Worked for 5.7; one report says the key is sometimes missing; nobody confirmed it for 5.9 | web [F463222], [F2708361], [F2762663] |
| `HKLM\SOFTWARE\EpicGames\Unreal Engine\5.9.standalone` | Same, for the offline (MSI) installer | Seen for 5.6 | web [F2651662] |
| `HKCU\Software\Epic Games\Unreal Engine\Builds` | Name = id or GUID, data = folder | Source builds and engines registered by hand | web [F2651662], [F2856274] |

* The Windows program that opens `.uproject` files (UnrealVersionSelector) reads `LauncherInstalled.dat` first and the `HKCU ...\Builds` key second. An empty `EngineAssociation` makes it search the parent folders. (web, Epic staff [F2651662])
* The new launcher never writes `LauncherInstalled.dat`. A comment in 5.9's engine code says so, and on one Mac the file was even rewritten as an empty list. (web [F2884076])
* The old launcher can also leave `LauncherInstalled.dat` empty and register the engine as a GUID under `HKCU ...\Builds`. That GUID then gets written into `EngineAssociation`. (web [F2856274])

### 2.2 Format of `installations.jsonl`

The file is append-only. The first line is a header such as `{"version":1,"writtenAt":...,"entries":n}`. Each other line has `installationId`, `complete`, `dir` (the install folder), `platform`, `namespace`, `itemId`, `artifactId`, `version`, `tags`, `launchExecutable` and more. The newest line of an id wins. A line with `deleted` removes the id. `complete:false` means that the install is still running. The previous copy is `installations.jsonl.prev`. (web [egl], [playnite], [steamgrid])

No page shows an engine record from Windows, so do not depend on `artifactId`. Test every `dir` for `Engine\Build\Build.version`.

### 2.3 Default folders

| Folder | Label |
|---|---|
| `C:\Program Files\Epic Games\UE_5.9` (old launcher, offline installer) | doc for the offline installer [off], web [F2728026] for 5.7 |
| `C:\Users\<user>\AppData\Local\Epic\UE_5.9`; the new launcher refused `C:\Program Files\Epic Games` | web, one user, 2026-12-11 [F2880733] |
| `C:\Users\<user>\Epic Games` (general default of the new launcher) | web [egl] |

### 2.4 Function (logic tested)

The search order, the JSON-lines reader (header, unfinished install, removed install, half-written last line), folders with blanks and the version check were tested with synthetic files on Linux. The registry branch was not run. (tested)

```powershell
function Test-UnrealEngine {
    param([string]$Root, [string]$Version)
    if (-not $Root) { return $false }
    $stamp = Join-Path $Root 'Engine/Build/Build.version'
    if (-not (Test-Path -LiteralPath $stamp)) { return $false }
    $v = Get-Content -LiteralPath $stamp -Raw | ConvertFrom-Json
    if ("$($v.MajorVersion).$($v.MinorVersion)" -ne $Version) { return $false }
    foreach ($f in 'Engine/Build/BatchFiles/Build.bat',
                   'Engine/Build/BatchFiles/RunUAT.bat',
                   'Engine/Binaries/Win64/UnrealEditor-Cmd.exe') {
        if (-not (Test-Path -LiteralPath (Join-Path $Root $f))) { return $false }
    }
    return $true
}

function Read-NewLauncherLog {
    # installations.jsonl of the new Epic Games Launcher: append-only, newest line per id wins
    param([string]$Path)
    if (-not (Test-Path -LiteralPath $Path)) { return }
    $live = @{}
    foreach ($line in Get-Content -LiteralPath $Path) {
        if (-not $line.Trim()) { continue }
        try { $r = $line | ConvertFrom-Json } catch { continue }   # a half-written last line
        if (-not $r.installationId) { continue }                   # header line
        if ($r.deleted) { $live.Remove([string]$r.installationId) }
        else            { $live[[string]$r.installationId] = $r }
    }
    $live.Values | Where-Object { $_.complete -and $_.dir } | ForEach-Object { $_.dir }
}

function Find-UnrealEngine {
    param([string]$Version = '5.9', [string]$Explicit = $env:UE_ROOT)
    $c = New-Object System.Collections.Generic.List[string]
    if ($Explicit) { $c.Add($Explicit) }

    # 1. old launcher
    $dat = Join-Path $env:ProgramData 'Epic/UnrealEngineLauncher/LauncherInstalled.dat'
    if (Test-Path -LiteralPath $dat) {
        $list = (Get-Content -LiteralPath $dat -Raw | ConvertFrom-Json).InstallationList
        foreach ($i in $list) { if ($i.AppName -eq "UE_$Version") { $c.Add($i.InstallLocation) } }
    }
    # 2. new launcher
    foreach ($n in 'installations.jsonl', 'installations.jsonl.prev') {
        foreach ($d in Read-NewLauncherLog (Join-Path $env:LOCALAPPDATA "com.epicgames.eglv2/$n")) { $c.Add($d) }
    }
    # 3. registry (Windows only)
    if (Get-PSDrive -Name HKLM -ErrorAction SilentlyContinue) {
        foreach ($k in $Version, "$Version.standalone") {
            $p = Get-ItemProperty -LiteralPath "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$k" -ErrorAction SilentlyContinue
            if ($p -and $p.InstalledDirectory) { $c.Add($p.InstalledDirectory) }
        }
        $b = Get-Item -LiteralPath 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue
        if ($b) { foreach ($n in $b.GetValueNames()) { $c.Add([string]$b.GetValue($n)) } }
    }
    # 4. usual folders
    foreach ($d in "$env:ProgramFiles/Epic Games", "$env:USERPROFILE/Epic Games", "$env:LOCALAPPDATA/Epic") {
        $c.Add("$d/UE_$Version")
    }
    foreach ($drive in Get-PSDrive -PSProvider FileSystem) {
        foreach ($d in "Epic Games/UE_$Version", "Program Files/Epic Games/UE_$Version", "UE_$Version") {
            $c.Add((Join-Path $drive.Root $d))
        }
    }
    foreach ($root in $c) {
        $root = $root.TrimEnd('\', '/')
        if (Test-UnrealEngine $root $Version) { return $root }
    }
    return $null
}
```

`Build.version` is a JSON file with `MajorVersion`, `MinorVersion`, `PatchVersion`, `Changelist` and more. (memory) The released 5.9.0 has changelist 61469031. (web [F2884633])

### 2.5 The install must be complete

* Engines 5.8 and 5.9 that were installed with a new launcher older than version 0.132.0 got **only the Core Components**. The user must add the missing parts, such as "Engine Source" and "Templates & Feature Packs", in the launcher. (web, Epic staff [F2880274])
* "ENGINE_SOURCE_CHECKED=1 is not required to create C++ projects" is the statement for the offline installer. (doc [off]) The headers and Build.cs files that a game module needs come with the core part. (memory)
* Epic offers no silent installer for the normal engine. ("At this time, we do not provide a silent (or one-step) installer for UE", doc [acad]) The MSI offline installer is only for organisations with seats. (doc [off]) So the owner of the PC must install the engine once by hand.

---

## 3. Toolchain

### 3.1 Exact numbers for 5.9

| Item | Release notes [rn59] (doc) | Visual Studio setup page [vs] (doc) |
|---|---|---|
| Visual Studio, recommended | 2026 | no wish stated in the 5.9 row |
| Visual Studio, minimum | 2022 v17.14 | 2022 17.14 or later, or 2026 18.0 or later |
| MSVC, recommended | 14.50 | 14.50.35723 or later |
| MSVC, minimum | **14.38** | **14.44.35211 or later** |
| MSVC, not supported | not mentioned | 14.51 |
| Windows SDK, default or recommended | 10.0.26100.0 | 10.0.26100 or newer |
| Windows SDK, minimum | 10.0.22621.0 | 10.0.22621.0 |
| Clang | minimum 18.1.8, preferred 20.1.8 | minimum 18.1.8, recommended 20.1.8 |
| .NET | ".NET 10.0 for VS 2026" | ".NET 10.0 for VS 2026" |
| Used by Epic to build the engine | VS 2022 17.14, toolset 14.44.35211, SDK 10.0.22621.0 | |

The two pages disagree about the MSVC minimum. Take 14.44.35211: an installed engine refuses a toolset that is older than the one that compiled the engine. A launcher 5.8 stopped with "Module 'BuildSettings' was precompiled with MSVC toolchain 14.44.35228 but the currently selected toolchain is 14.38.33145." (web [F2734029])

**These numbers are versions of `cl.exe`, not folder names.** Every UBT log shows both: `...\VC\Tools\MSVC\14.44.35207 (Family=14.44.35207, ... Version=14.44.35228 ...)`. (web [F2735723], [F2717761]) The folder of a toolset keeps its first name while `cl.exe` inside it gets newer. The folder of 14.44 is `14.44.35207`. The folder of 14.50 is **`14.50.35717`**: Microsoft's current package `Microsoft.VC.14.50.18.0.Tools.HostX64.TargetX64.base`, version 14.50.35741, unpacks to `VC/Tools/MSVC/14.50.35717/bin/Hostx64/x64/cl.exe`. (tested on 2026-12-24 with the manifest behind `https://aka.ms/vs/18/stable/channel`) So a script that looks for a folder `14.50.35723` or `14.44.35211`, or compares a folder name with these minimums, rejects a good toolset. Compare only the first two numbers of the folder name.

**Is Visual Studio 2022 still supported?** Yes, from version 17.14. (doc [rn59], [vs]) **Is Visual Studio 2026 required?** No, it is only recommended. (doc [rn59], [vs])

* Visual Studio 2026 18.10 or later must get the older toolset added: "VS 2026 18.10+ users should add the v14.50 LTSC toolset (component `Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64`)". (doc [vs])
* Workloads named by Epic: .NET desktop development, Desktop development with C++, .NET Multi-platform App UI development, Game development with C++. (doc [vs])
* Microsoft's ids: `Microsoft.VisualStudio.Workload.NativeDesktop`, `Microsoft.VisualStudio.Workload.NativeGame`, `Microsoft.VisualStudio.Workload.ManagedDesktop`, `Microsoft.VisualStudio.Component.Windows11SDK.26100`; for the Build Tools `Microsoft.VisualStudio.Workload.VCTools`. (doc [msIds], [msIdsBt])
* One user states on 2026-12-17, for engine 5.8, that the Visual Studio Build Tools without the IDE are enough. (web [F2883500])
* The engine brings its own .NET SDK. The build prints "Using bundled DotNet SDK version: 10.0 win-x64". (web [F2887219])
* The page for hardware recommends 32 GB of memory. (doc [hw])

### 3.2 What goes wrong with other toolsets

| Combination | Result | Label |
|---|---|---|
| 5.9.0 **source build** + MSVC 14.52.37029 | It compiles, but the own editor crashes at start (`MemoryImage.cpp`). Pinning 14.50 and a full rebuild cured it for two users. The editor of a launcher engine is already compiled, so this crash is not proven there, but game modules should not use another toolset either. | web [F2881012]; last sentence own advice |
| MSVC 14.51 | Not supported; Microsoft removed `hash_map` from it. | doc [vs], web, Epic staff [F2743134] |
| Installed engine 5.8 + MSVC 14.38 | Refused: "Module 'BuildSettings' was precompiled with MSVC toolchain 14.44.35228 but the currently selected toolchain is 14.38.33145. ... Please use a newer toolchain, or recompile the engine from source." Ends with `Result: Failed (OtherCompilationError)`. | web [F2734029] |
| 5.9.0 + MSVC 14.50.35741 + SDK 10.0.26100.0 | Works in an installed engine. | web [F2884633] |
| 5.8.1, only VS 2026 installed, `-projectfiles` | Error "Visual Studio 2022 x64 must be installed". Choosing VS 2026 as source code editor in the editor preferences cured it for one user but not for another. Compiling with `Build.bat` does not need project files. | web [F2743331], doc [pfiles] |

### 3.3 How the toolset is chosen

UnrealBuildTool (UBT) takes the first toolset it finds from `PreferredVisualCppVersions` in `Engine\Config\Windows\Windows_SDK.json`. If none is installed, it takes **the latest installed one**. (web, Epic staff about 5.8 [F2743134]; doc, same rule for the default version [bc]) A Visual Studio update can therefore change the compiler without notice. Pin it.

`BuildConfiguration.xml` is read from these places on Windows:

| File | Label |
|---|---|
| `<Engine>\Engine\Saved\UnrealBuildTool\BuildConfiguration.xml` | doc [bc] |
| `%APPDATA%\Unreal Engine\UnrealBuildTool\BuildConfiguration.xml` | doc [bc] |
| `Documents\Unreal Engine\UnrealBuildTool\BuildConfiguration.xml` | doc [bc] |
| **`<Project>\Saved\UnrealBuildTool\BuildConfiguration.xml`** (for one project only) | doc [bc] |
| `C:\ProgramData\Unreal Engine\...` and `%LOCALAPPDATA%\Unreal Engine\...` are also looked at | web, 5.7 log [F2728026] |

`Saved` is normally not in Git, so the PC script should write the project file before each compile:

```xml
<?xml version="1.0" encoding="utf-8" ?>
<Configuration xmlns="https://www.unrealengine.com/BuildConfiguration">
  <WindowsPlatform>
    <CompilerVersion>14.50.35717</CompilerVersion>      <!-- the folder name that the script found under VC\Tools\MSVC -->
    <WindowsSdkVersion>10.0.26100.0</WindowsSdkVersion>
  </WindowsPlatform>
  <UnrealBuildAccelerator>
    <Host>127.0.0.1</Host>                              <!-- default is 0.0.0.0, port 1345 -->
    <bDisableRemote>true</bDisableRemote>
  </UnrealBuildAccelerator>
</Configuration>
```

* A user cured the 14.52 crash with exactly this `CompilerVersion` element, `14.50.35717`, in `%APPDATA%\Unreal Engine\UnrealBuildTool\BuildConfiguration.xml`. (web [F2881012])
* The value is the folder name, not the compiler version of section 3.1. The script should write `$best.Name` of section 3.4 into the file. (web [F2881012], [F2678412])
* `CompilerVersion` and `WindowsSdkVersion` accept an exact number or `Latest`. `CompilerVersion` also accepts `Preview`. (doc [bc])
* Other fields: `Compiler`, `ToolchainVersion`, `PreferredCompilers`, `MaxParallelActions` (0 = automatic), `bAllCores`, `bUseUnityBuild`, `bUseAdaptiveUnityBuild`, `bUsePCHFiles`, `bAllowUBAExecutor`, `bAllowUBALocalExecutor`, `BaseLogFileName`. (doc [bc])
* `Host` is the address on which the build accelerator listens; `bDisableRemote` stops remote helpers. (doc [bc]) A 5.9 log shows the default "UbaServer - Listening on 0.0.0.0:1345". (web [F2887219]) That can raise a Windows firewall question. (memory) The two lines above are meant to avoid it; this effect is not tested.
* A support case of October 2025 pins the compiler in `DefaultEngine.ini` instead: `[/Script/WindowsTargetPlatform.WindowsTargetSettings]` with `Compiler=VisualStudio2022` and `CompilerVersion="14.38.33135"`. (web [F2676442])

### 3.4 Checks a script can make

```powershell
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs   = & $vswhere -products * -prerelease -format json | ConvertFrom-Json
$msvc = foreach ($i in $vs) { Get-ChildItem "$($i.installationPath)\VC\Tools\MSVC" -Directory -ErrorAction SilentlyContinue }
$best = $msvc | Where-Object { $_.Name -like '14.50.*' } | Sort-Object { [version]$_.Name } | Select-Object -Last 1
if (-not $best) { $best = $msvc | Where-Object { $_.Name -like '14.44.*' } | Sort-Object { [version]$_.Name } | Select-Object -Last 1 }
$sdk  = Test-Path "${env:ProgramFiles(x86)}\Windows Kits\10\Include\10.0.26100.0\um\Windows.h"
```

`vswhere.exe` is part of every Visual Studio since 2017 and lies in that folder. (doc [msFind]) The folder `VC\Tools\MSVC\<number>` is in the UBT logs and in Microsoft's own package (section 3.1).

A missing toolset can be added without a window. The program must be started from another folder than its own. Normal users may not use `--quiet` or `--passive`, so this needs administrator rights. `setup.exe` has no `--wait`. (doc [msCmd], [msEx]) The parameter page says that `modify` also needs `--channelId`, but Microsoft's own examples leave it out. (doc [msCmd], [msEx]) If the call is refused, add `--channelId` with the value `channelId` from the vswhere output. (own advice, not tested)

The two component ids below exist in today's Visual Studio 2026 catalogue. (tested on 2026-12-24 with the manifest of version 18.13.2)

```powershell
& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\setup.exe" modify --installPath "<folder from vswhere>" `
  --add Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64 `
  --add Microsoft.VisualStudio.Component.Windows11SDK.26100 --quiet --norestart
```

---

## 4. Project files

### 4.1 `Borderline.uproject`

```json
{
  "FileVersion": 3,
  "EngineAssociation": "5.9",
  "Category": "",
  "Description": "",
  "Modules": [
    { "Name": "Borderline", "Type": "Runtime", "LoadingPhase": "Default", "AdditionalDependencies": [ "Engine" ] }
  ],
  "Plugins": [
    { "Name": "PythonScriptPlugin", "Enabled": true, "TargetAllowList": [ "Editor" ] }
  ],
  "TargetPlatforms": [ "Windows" ]
}
```

| Field | Fact | Label |
|---|---|---|
| `FileVersion` | 3 in a real 5.9 file | web [F2881708] |
| `EngineAssociation` | The version number for launcher engines; a real file has `"5.9"`. Blank means an engine in a parent folder. | doc [ibref], web [F2881708] |
| `Modules[]` | `Name`, `Type`, `LoadingPhase`, `AdditionalDependencies`, `PlatformAllowList`/`DenyList`, `TargetAllowList`/`DenyList`, `TargetConfigurationAllowList`/`DenyList` | doc [apiMod] |
| `Type` | `Runtime`, `RuntimeNoCommandlet`, `RuntimeAndProgram`, `CookedOnly`, `UncookedOnly`, `Developer` (deprecated), `DeveloperTool`, `Editor`, `EditorNoCommandlet`, `EditorAndProgram`, `Program`, `ServerOnly`, `ClientOnly`, `ClientOnlyNoCommandlet` | doc [apiHost] |
| `LoadingPhase` | `EarliestPossible`, `PostConfigInit`, `PostSplashScreen`, `PreEarlyLoadingScreen`, `PreLoadingScreen`, `PreDefault`, `Default`, `PostDefault`, `PostEngineInit`, `None` | doc [apiPhase] |
| `Plugins[]` | `Name`, `Enabled`, `Optional`, the same allow and deny lists, `SupportedTargetPlatforms` | doc [apiPlug] |
| `TargetPlatforms` | "Array of platforms that this project is targeting". The entry for the PC is `"Windows"` in real 5.3 and 5.4 files; Unreal 4 used `"WindowsNoEditor"`. | doc [apiProj], web [F1910610], [F772305], [F400844] |
| Others | `PreBuildSteps`, `PostBuildSteps`, `bDisableEnginePluginsByDefault` (C++ name), `AdditionalPluginDirectories`, `AdditionalRootDirectories` ("List of additional root directories to scan for modules.") | doc [apiProj] |

Modules must lie under `Source`, and "Unreal Build Tool only compiles modules found in the dependency chain". (doc [mods])

### 4.2 Target files

`Source\Borderline.Target.cs`:

```csharp
using UnrealBuildTool;

public class BorderlineTarget : TargetRules
{
    public BorderlineTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("Borderline");
    }
}
```

`Source\BorderlineEditor.Target.cs` is the same with the class name `BorderlineEditorTarget` and `Type = TargetType.Editor;`.

* `BuildSettingsVersion.V8` with `EngineIncludeOrderVersion.Unreal5_9` was used with a launcher 5.9.0 on 2026-12-14. (web [F2881708])
* `BuildSettingsVersion.Latest` with `EngineIncludeOrderVersion.Latest` was used in a script for 5.8. (web [F2883500]) Fixed numbers are better, because a later engine cannot change them silently. (own advice)
* Neither value appears in the 5.9 release notes. I found no official list of what V8 changes. (doc [rn59], searched)
* The number must be the newest one. The 5.7 notes tell launcher users to move every Target.cs file to V6, and say that older settings need a unique build environment, which only source builds have. (olddoc [rn57]) 5.8 uses V7 and refuses V6. (web, one plugin author [F2688422])
* V6 made `UndefinedIdentifierWarningLevel` an error, so `#if SOME_UNDEFINED_MACRO` no longer compiles, and it switched `bStrictInlineConformance` on. (olddoc [rn57], web [F2698938])
* The command line can override the include order with `-ForceIncludeOrder`. (doc [tgt])
* The engine compiles with C++20 by default and needs at least C++20. (doc [cstd]) `CppStandard` sets it for the game's modules in the target, and a module can override it. (doc [tgt], [mod]) Leave it out.

### 4.3 `Source\Borderline\Borderline.Build.cs`

```csharp
using UnrealBuildTool;

public class Borderline : ModuleRules
{
    public Borderline(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new string[] { });
        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.Add("UnrealEd");      // editor-only code stays inside #if WITH_EDITOR
        }
    }
}
```

Epic's target page says about `bBuildEditor`: "Prefer the more explicit bCompileAgainstEditor instead". (doc [tgt]) `Target.bBuildEditor` still exists in 5.9 and is the usual spelling.

`Source\Borderline\Borderline.cpp` needs exactly one of these lines (same pattern as in a script for 5.8, web [F2883500]):

```cpp
#include "Modules/ModuleManager.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Borderline, "Borderline");
```

### 4.4 What an installed engine refuses

All installed-engine targets share the compiled engine files. A target must not change a setting that the engine itself was built with.

| In Target.cs | Result | Label |
|---|---|---|
| `BuildEnvironment = TargetBuildEnvironment.Unique` | "Targets with a unique build environment cannot be built with an installed engine." Still true for 5.7 in October 2026. | web [F1805603], [F1353217], [F2873002] |
| An old `DefaultBuildSettings` | "BorderlineEditor modifies the values of properties: [ UndefinedIdentifierWarningLevel: Off != Error ]. This is not allowed, as BorderlineEditor has build products in common with UnrealEditor. ..." and `Result: Failed (OtherCompilationError)` | web, message of 5.7 [F2698938] |
| `bUseLoggingInShipping = true` | Same message, unless it is forced | web, older [F456415] |
| `AdditionalCompilerArguments = "/WX"` | Refused | web [F1271594] |
| `bOverrideBuildEnvironment = true;` plus such a setting | "Whether to ignore violations to the shared build environment". The error text itself offers it, and a user proposed it for the launcher build of 5.9 (Android). The compiled engine libraries stay as they are, so the setting only reaches the code that is compiled in the project. | doc [tgt], web [F2881346], [F2698938]; last sentence is memory |
| A `Program` target inside the project | Breaks `-projectfiles` | web [F1353217], [F2666142] |

* Build configurations of an installed engine: game targets `DebugGame`, `Development`, `Shipping`; editor targets `DebugGame`, `Development`. There is no Client, no Server and no Test. (doc: the table "Build Configuration for UE Project" has three marks for Game and two for Editor [cfgs]; the default list of an installed build is `Shipping;Development;DebugGame` [ibref])
* Module settings in Build.cs (`bUseUnity`, `PCHUsage`, `bEnableExceptions`, `bUseRTTI`) belong to the project's own modules and are allowed. (memory; the settings are listed in doc [mod])

### 4.5 Ini lines that belong to building

```ini
; Config/DefaultEngine.ini
[Zen.AutoLaunch]
LimitProcessLifetime=false

; only needed if the project ever has two Game targets (web, F1784526)
[/Script/BuildSettings.BuildSettings]
DefaultGameTarget=Borderline

; Config/DefaultGame.ini
[/Script/UnrealEd.ProjectPackagingSettings]
UsePakFile=True
bUseIoStore=True
bCompressed=True
bSkipEditorContent=True
IncludePrerequisites=True
IncludeCrashReporter=False
IncludeDebugFiles=False
+MapsToCook=(FilePath="/Game/Maps/Main")
```

* The setting names are from the class page. `MapsToCook` is the "List of maps to include when no other map list is specified on commandline". `IncludeDebugFiles`: "debug files will be included in staged shipping builds". (doc [apiPkg]) The section name `[/Script/UnrealEd.ProjectPackagingSettings]` is the one used in the 5.8 notes. (olddoc [rn58])
* A game default map must be set. Without it the packaged game only shows a black screen. (doc [pack])

---

## 5. Compiling

### 5.1 Commands

```powershell
$UE   = Find-UnrealEngine '5.9'
$Proj = 'D:\bl\Borderline.uproject'

# editor target: needed for the editor, for commandlets, for Python jobs and for cooking
& "$UE\Engine\Build\BatchFiles\Build.bat" BorderlineEditor Win64 Development "-Project=$Proj" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# game target: optional, because BuildCookRun -build does it too
& "$UE\Engine\Build\BatchFiles\Build.bat" Borderline Win64 Development "-Project=$Proj" -WaitMutex -NoHotReloadFromIDE
& "$UE\Engine\Build\BatchFiles\Build.bat" Borderline Win64 Shipping    "-Project=$Proj" -WaitMutex -NoHotReloadFromIDE
```

* A script that a user published on 2026-12-17 for engine 5.8 uses `Build.bat XEditor Win64 Development -Project="..." -WaitMutex` followed by `if errorlevel 1`. (web [F2883500])
* The editor itself runs `Build.bat Development Win64 -Project="..." -TargetType=Editor -Progress -NoEngineChanges -NoHotReloadFromIDE`. (web, 5.9 log [F2887219])
* Epic's page shows another spelling for one module only: `Build.bat -Target="LyraEditor Win64 Development" -Module="Core" -Project="<path>"`. (doc [gpm])
* In 5.9.0 a blank C++ project compiled for both targets from a launcher engine. (web [F2885025])
* Project files (`.sln`) are not needed for compiling. (doc [pfiles]) `Build.bat -ProjectFiles -Project="..." -Game -Engine -NoDotNet -NoAutomation` creates them and works in 5.9.0. (web [F2885025])

### 5.2 Useful flags

| Flag | Meaning | Label |
|---|---|---|
| `-WaitMutex` | "Wait for another instance to finish and then start, rather than aborting immediately". Without it UBT ends with code 10. | web, UBT's own help text of 5.5 [F2535157] |
| `-NoHotReloadFromIDE` | Do not check for a running editor and do not hot-reload. The check itself can crash (seen on a Mac in 5.8.4), and only this flag avoided it; the XML setting did not. | web [F2875554] |
| `-Progress` | Prints lines such as `@progress push 5%` for other programs | web [F2887219], [F2535157] |
| `-NoEngineChanges` | Fail instead of rebuilding engine modules. Harmless with an installed engine. | memory; the editor passes it, web [F2887219] |
| `-log=<file>` | "Specify a log file location". UAT passes it. | web, UBT's own help text of 5.5 [F2535157], 5.6 log [F2565254] |
| `-NoUBA` | "NoUBA now refers to distributing work. The local executor will always be UBA with some tuning." `-NoUBALocal` is deprecated. | web, Epic staff, July 2026 [F2744109] |
| `-Module=<name>` | Compile one module | doc [gpm] |
| `-FromMsBuild`, `-architecture=x64` | Added by Visual Studio; not needed in scripts | web [F2565254] |

### 5.3 Exit codes of UBT

The numbers are fixed by `ECompilationResult`, which must match UBT's own list. (doc [apiRes])

| Code | Name | Meaning |
|---|---|---|
| 0 | Succeeded | |
| 1 | Canceled | "used on the engine side only" |
| 2 | UpToDate | "used only with -canskiplink" |
| 3 | CrashOrAssert | The process most likely crashed |
| 4 | FailedDueToHeaderChange | |
| 5 | FailedDueToEngineChange | Engine modules would have to be rebuilt |
| 6 | OtherCompilationError | Normal compile error; also refused target settings and an open editor |
| 7 | LiveCodingLimitError | |
| 8 | RulesError | Error in a Target.cs or Build.cs file |
| 9 | ActionGraphInvalid | |
| 10 | ConflictingInstance | Another UBT was already running |

Codes 6 and 8 were also seen in real logs. (web [F2732357], [F2738620])

### 5.4 Logs and folders

* UBT writes `%LOCALAPPDATA%\UnrealBuildTool\Log.txt`, always the newest run. (web [F2887219]) Older logs are kept as `Log-backup-<date>.txt` beside it; one log shows UBT deleting the oldest of them. (web, 2022 [F729594]) `bBackupLogFiles` ("Whether to backup an existing log file, rather than overwriting it") and `LogFileBackupCount` control this. (doc [bc])
* UBT 5.9 also writes to `Engine\Saved\UnrealBuildTool\Cache\`. If the engine folder is read-only, access errors appear in the log but the build succeeds. (web [F2884633])
* Results: `Binaries\Win64\UnrealEditor-Borderline.dll` (web [F2853431]), `Binaries\Win64\Borderline.exe`, `Borderline-Win64-Shipping.exe` and a receipt such as `Borderline-Win64-Shipping.target` (the receipt name from web [F2137975], the rest memory).

### 5.5 Messages and what they mean

| Text in the log | Cause and cure | Label |
|---|---|---|
| `Unable to build while Live Coding is active. Exit the editor and game, or press Ctrl+Alt+F11` | An editor of this engine is open. Ends with code 6. Close every `UnrealEditor*.exe` first. | web [F237526], [F694392] |
| `... modifies the values of properties ... This is not allowed` | Wrong `DefaultBuildSettings`, or a forbidden target setting | web [F2698938] |
| `Two headers with the same name is not allowed ... CustomizableObjectSkeletalMesh.h` | One report for a blank project in a launcher 5.9 (2026-12-24). The user got past it by disabling the plugin `AllToolsets` in the `.uproject`. Another blank project compiled without this. | web [F2887219], [F2885025] |
| `Expecting to find a type to be declared in a module rules named 'FabToolset'` | A bad update of the Fab plugin (October 2026, 5.8). `{ "Name": "Fab", "Enabled": false }` or reinstalling the plugin helped. | web [F2846461] |
| Warning `Plugin 'Fab' does not list plugin 'ToolsetRegistry' as a dependency` | Harmless in 5.9.0 | web [F2885025] |
| `Platform Win64 is not a valid platform to build. Check that the SDK is installed properly ...` | No usable toolset or Windows SDK was found. Ends with code 6 (5.7 launcher log). | web [F2718508] |
| `Some Platforms were skipped due to invalid SDK setup: Win64.` | The same problem while making project files (5.8). The log is then `%LOCALAPPDATA%\UnrealBuildTool\Log_GPF.txt`. | web [F2836639] |
| `CS0246 ... EditorApp could not be found` in `UnrealCanvasApp.Build.cs` | Happens when the whole Visual Studio solution is built with a launcher 5.9.0. Build single targets with `Build.bat`. | web [F2885870]; the cure is own advice |
| `0x800711C7`, with the Windows message "Smart App Control blocked part of this app." | Smart App Control, see section 12 | web [F2853431] |
| The build stands still at one of the last link steps | A deadlock in the build accelerator (UE-412046). Reported for a 5.9.0 **source** build whose downloaded accelerator files are older than the fix. A restart with `-NoUBA` finished. Unknown for the launcher build. Use a time limit and repeat once with `-NoUBA`. | web [F2883758] |

---

## 6. Packaging with RunUAT BuildCookRun

### 6.1 Commands

Development package for automated tests:

```powershell
$Out = 'D:\bl_out\dev'
& "$UE\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$Proj" -target=Borderline `
  -platform=Win64 -clientconfig=Development -installed -noP4 -utf8output -unattended -nocompile -nocompileuat `
  -nocompileeditor -skipbuildeditor -build -cook -stage -pak -iostore -compressed -package `
  -archive "-archivedirectory=$Out" "-unrealexe=$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
```

Shipping package for players:

```powershell
$Out = 'D:\bl_out\ship'
& "$UE\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$Proj" -target=Borderline `
  -platform=Win64 -clientconfig=Shipping -installed -noP4 -utf8output -unattended -nocompile -nocompileuat `
  -nocompileeditor -skipbuildeditor -build -cook -stage -pak -iostore -compressed -package -prereqs -nodebuginfo `
  -archive "-archivedirectory=$Out" "-unrealexe=$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
```

These lines combine Epic's documented form `RunUAT.bat BuildCookRun -project=MyProject.uproject -clientconfig=Development` (doc [ops]) with the arguments that an engine of July 2026 (main branch, about 5.8) used for a Win64 package in a support case (web [F2762832]). The combination was not run here.

The arguments of that support case, for comparison. Its extra flags `-manifests -createchunkinstall ...` are left out here (web [F2762832]):

```text
BuildCookRun -nop4 -utf8output -nocompileeditor -skipbuildeditor -cook -project="..." -unrealexe="...\UnrealEditor-Cmd.exe"
 -platform=Win64 -installed -SkipCookingErrorSummary -JsonStdOut -stage -archive -package -pak -iostore -compressed -prereqs
 -archivedirectory="C:/BuildOutput" -clientconfig="Development" -nocompile -nocompileuat
```

A launcher 5.4 used these arguments for a Shipping package of a C++ project. Long lists and private names are left out (web [F2288900]):

```text
BuildCookRun -project=... -noP4 -clientconfig=Shipping -serverconfig=Shipping -nocompile -nocompileeditor -installed
 -unrealexe=...\UnrealEditor-Cmd.exe -utf8output -platform=Win64 -build -cook -map=<list> -CookCultures=<list>
 -pak -compressed -distribution -iterativecooking -prereqs -stage -package -stagingdirectory=...
```

### 6.2 Flags

The texts in quotes marked [botman] are the output of `BuildCookRun -Help` from version 4.26. No newer copy was found, so check them once with the installed 5.9.

| Flag | Meaning | Label |
|---|---|---|
| `-build` | Compile the game target. A C++ project needs it. | web [botman], [F2839892] |
| `-nocompileeditor -skipbuildeditor` | Do not build the editor target. A launcher 5.4 passed `-nocompileeditor` alone and its log then says `SkipBuildEditor=True`. Compile the editor target before (section 5). | web [F2288900], [F2762832], [gist] |
| `-nocompile` | "Prevents Automation Tool from compiling any .Automation.csproj files on startup." | doc [uat] |
| `-nocompileuat` | Passed by the editor next to `-nocompile` | web [F2762832] |
| `-installed` | Passed by the editor for launcher engines | web [F2288900], [F2762832] |
| `-utf8output` | The editor writes UTF-8, so letters outside ASCII in the cook part of the log are right. In the compile part they come out wrong with this flag (launcher 5.8.2), because UBT writes in the old Windows code page there. | web, support case and Epic staff [F2848249] |
| `-target=` | Name of the game target. UAT stops when a project has several Game targets and no `DefaultGameTarget`. | web [F1784526], [F2731838] |
| `-map=A+B` | Maps to cook. A 5.4 log shows that it fills the parameter `MapsToCook`. Without it the list in the project settings counts. The old help only says "map to run the game with". | web [F2288900], [botman], doc [apiPkg] |
| `-pak -iostore -compressed` | Container files instead of loose files. `-pak` needs `-stage`: "Only staged builds can be paked, use -stage or -skipstage." (code 1) | web [botman], [F2762832], [F2288900] |
| `-zenstore` | Added by the 5.8.1 editor; the project setting decides otherwise | web [F2743056] |
| `-package` | Does little on Windows, but keep it | web, Epic staff [F2543611] |
| `-archive -archivedirectory=` | Copy the result to this folder | web [botman] |
| `-prereqs` | Stage the installer for the Visual C++ runtime | web [botman], [F2543611] |
| `-applocaldirectory=` | Put the runtime DLLs next to the game instead. `$(EngineDir)/Binaries/ThirdParty/AppLocalDependencies` must be given by hand outside the editor. | web, Epic staff [F2543611] |
| `-nodebuginfo` | "do not copy debug files to the stage." | web [botman] |
| `-distribution` | Marks a build for distribution; also raises the compression level of the container files | web [botman], Epic staff [F2543611] |
| `-unattended` | "assumes no operator is present, always terminates without waiting for something." | web [botman] |
| `-CrashReporter` | Stage the crash reporter. Leave it out for automated tests. | web [botman] |
| `-UbtArgs=` | Extra UBT arguments, for example `-UBTArgs=-noUBA` | web, Epic staff [F2718802] |
| `-skipcook`, `-skipbuild` | Reuse earlier results, for example after a failed stage step | web [botman], [F2878465], [F2731838] |
| `-WaitForUATMutex` | Wait for another running UAT (meaning taken from the name; the editor uses it). Without it the second one stops with "A conflicting instance of AutomationTool is already running" and code 1. | web [F2663843], [F1704870] |
| `-NoBootstrapExe` | No small exe in the root folder. `NoBootstrapExe` is in the parameter list that UAT prints. | web [F2682796], [F2288900] |
| `-clean` | "wipe intermediate folders before building" | web [botman] |

* `RunUAT.bat BuildCookRun -Help` prints the list of the installed version. (doc [uat]) A PC script should save this text once, because it is the only complete source for 5.9.
* UAT writes every parameter with the value that it understood into its log, after the line `Project Params`, for example `Build=True`, `ClientConfigsToBuild=Shipping`, `MapsToCook=...`, `Prereqs=False`, `NoBootstrapExe=False`. (web, 5.4 log [F2288900]) Check this block after the first run; a misspelled flag shows up there. (own advice)
* Own ini files in `Config\` go into the package. UAT only warns: "will be staged, but is not explicitly allowed or denied". `+DisallowedConfigFiles=Borderline/Config/<file>.ini` or `+AllowedConfigFiles=...` in the section `[Staging]` of `DefaultGame.ini` decides it. (web, 5.6 log [F2693003])

### 6.3 Before the first package

1. The editor target must be compiled, because the cook starts `UnrealEditor-Cmd.exe` with the project. (web for the start line [F2737729]; the conclusion is memory)
2. No editor of this engine should run. (section 5.5)
3. The game default map must be set. (doc [pack])
4. The path must consist of plain ASCII letters, from the user name to the project folder (section 12).
5. The target folder should be empty and outside OneDrive or Dropbox. OneDrive caused "failed to delete staging directory" (code 102, web [F2730636]) and Dropbox damaged the root exe (web [F1962730]).

### 6.4 Zenserver

* Since 5.8 the cooked data goes to Zenserver by default instead of `Saved\Cooked`. Projects that have it switched off in their settings keep the old way. (olddoc [rn58]) The 5.9 page about this still says that it is off "as of Unreal Engine 5.5". (doc [zen])
* `bUseZenStore` in `[/Script/UnrealEd.ProjectPackagingSettings]` switches it. (doc [apiPkg]) The cook flag `-skipzenstore` writes loose files for one run. (doc [zen])
* Zen data lies in `%LOCALAPPDATA%\UnrealEngine\Common\Zen\Data`. The environment variable `UE-ZenDataPath` or the argument `-ZenDataPath=` moves it. Local derived data lies there too. (doc [zen])
* **Known failure.** `Failed sending oplog request to Zen at [::1]:8558 ... Error while copying content to a stream` appeared about once in ten runs when one `BuildCookRun` call did both `-cook` and `-stage`. Three teams met it, with 5.7.2 and 5.7.4 among them. One of them had no failure in the week after setting `LimitProcessLifetime=False`, and the support engineer called this a confirmed solution. Another team cooks in a separate step. (web [F2731838])
* Epic's 5.8 notes recommend `LimitProcessLifetime=false` in `[Zen.AutoLaunch]` of `DefaultEngine.ini` for professional work, and warn that automated processes must cope with a Zenserver that keeps running. (olddoc [rn58]) The setting is also on a 5.9 page. (doc [zens])
* By default Zenserver is set to "Only stay running as long as a process on the local machine wants to use it." With `LimitProcessLifetime=false` it keeps running. (doc [zens]) The engine starts it in the background when it needs it, without an open editor; Epic plans to install it as a Windows service later. (web, Epic staff, October 2025 [F2680354]) The program is `%LOCALAPPDATA%\UnrealEngine\Common\Zen\Install\zenserver.exe`, the port is 8558. (web, 5.7 log [F2686997]) `Engine\Binaries\Win64\zen.exe service status` asks for its state. (web, 5.7 log [F2693383])
* Cooked data in Zenserver is removed when the file `ue.projectstore` of that cook was deleted or is older than 14 days. (doc [zen])

### 6.5 What happens and where files appear

1. UAT compiles the game target with UBT.
2. The cook runs. In 5.8.0 the line was `UnrealEditor-Cmd.exe "<uproject>" -run=Cook -CookCultures=en -TargetPlatform=Windows -unversioned -fileopenlog ... -abslog="<Engine>\Engine\Programs\AutomationTool\Saved\Cook-<date>.txt" -stdout -CrashForUAT -unattended -NoLogTimes`. (web [F2737729])
3. The stage step fills `<Project>\Saved\StagedBuilds\Windows`. (web [F2737729], doc [zen])
4. UnrealPak writes the container files.
5. The archive step copies everything to `<archivedirectory>\Windows`. (web [F2762832])

### 6.6 Size and time

There are only single reports, no official numbers.

| Case | Number | Label |
|---|---|---|
| Empty project, Shipping, 5.6 | about 280 MB after removing some plugins, "around 500MB" with the default plugins | web [F2630644] |
| Small test project, June 2026, whole UAT run | 1 min 47 s | web [F2730224] |
| Cook step alone, small projects | 12 s and 2 min 14 s (5.8), 39 s (5.7) | web [F2737729], [F2741570], [F2728026] |

The first cook of a project compiles all shaders and takes much longer than later ones. (memory) Use generous limits: 60 minutes for compiling and 4 hours for packaging. (own advice)

### 6.7 Exit codes of RunUAT

UAT always prints `AutomationTool exiting with ExitCode=N (Name)`. (web [botman]) It also passes on the exit code of a program that it called, and then prints the name that its own list has for this number. So the name can mislead. For UBT, Epic staff showed the code line: `throw new AutomationException((ExitCode)Result.ExitCode, "UnrealBuildTool failed. See log for more details. ({0})", ...)`. (web, Epic staff [F2848249])

| Code | Name | Seen in |
|---|---|---|
| 0 | Success. The log then has `BUILD SUCCESSFUL` and as last line `AutomationTool exiting with ExitCode=0 (Success)`; after an error it has `BUILD FAILED`. | web [F2708361], [F2730636] |
| 1 | Error_Unknown (for example a second running UAT) | web [F1704870], [F2737729] |
| 3 | Printed as Error_UnknownCommand. In the log seen, UnrealPak had crashed with 3. | web [F838319] |
| 6 | OtherCompilationError, from UBT | web [F2839864] |
| 8 | RulesError, from UBT | web [F2738620] |
| 10 | Error_SDKNotFound; UBT uses the same number for ConflictingInstance | web [F650582], doc [apiRes] |
| 25 | Error_UnknownCookFailure. In one 5.3.2 case the cook had 0 errors, but the editor crashed while closing; staging with `-skipcook` then gave a good package. | web [F2878550], [F2878465] |
| 102 | Error_FailedToDeleteStagingDirectory (a file is in use) | web [F2730636] |
| 103 | Error_MissingExecutable, "Stage Failed. Missing receipt '...-Win64-Shipping.target'. Check that this target has been built." | web [F2137975] |
| 152 | Error_TestFailure (automation tests) | web [F2670919] |

Unconfirmed, test on the PC first: 2 wrong arguments, 26 deploy, 27 build, 28 package, 29 launch, 30 file missing while staging. No log with one of these numbers was found. A script needs only the difference between 0 and everything else.

### 6.8 Logs

* Installed engine: `%APPDATA%\Unreal Engine\AutomationTool\Logs\<engine path with + signs>\Log.txt`, for example `...\Logs\C+Program+Files+Epic+Games+UE_5.9\`. (web, 5.7 and 5.8 logs [F2728026], [F2737729])
* The same folder holds `Log.json`, `Cook-<date>.txt`, `UBA-<Target>-Win64-<Config>.txt` and manifests such as `FinalCopyWin64_UFSFiles.txt`. (web [F2728026], [F2737729])
* **UAT deletes the whole content of this folder at every start** (`DeleteDirectoryContents(...)`). Copy the logs right after each run. (web [F2728026])
* UAT first reads the environment variable `uebp_LogFolder`, which was empty in the log, and then sets the default. (web [F2728026]) So `$env:uebp_LogFolder = 'D:\bl_logs\uat'` should move the folder. This is a conclusion, not tested. Give it a folder of its own, because it will be emptied.
* If UAT fails before the log exists, see `Engine\Programs\AutomationTool\Saved\Logs\ErrorLog.txt`. (web [F2731504])
* On a Windows PC that is not English, the compiler writes its messages in the local language, and accents can be damaged (`-utf8output` above). So search for numbers such as `error C\d{4}` and `LNK\d{4}`, not for words. (own advice) The environment variable `VSLANG=1033` asks Microsoft's tools for English, if the English language pack is installed. (memory)
* Useful search texts: `Error:`, `ERROR:`, `LogCook: Error`, `to run UnrealEditor-Cmd.exe, ExitCode=`, `BUILD FAILED`, `End update resource (False`. (own choice; the texts are from [F2728026], [F2737729], [F1962730])

### 6.9 Known failures of the cook

* A crash in `BspMode` when the editor preference "Display Documentation Link" is on (5.8.1). (web [F2744590])
* Assets marked NeverCook that are used by other content stop the cook with "Content is missing from cook". (web [F2728026])
* Without `-CookCultures`, BuildCookRun takes the project's list of languages. (web, Epic staff [F2875512])

---

## 7. The packaged folder and the small exe in its root

```text
D:\bl_out\dev\Windows\
  Borderline.exe                               small starter ("bootstrap")
  Manifest_NonUFSFiles_Win64.txt               lists of the staged files
  Manifest_UFSFiles_Win64.txt
  Engine\                                      runtime DLLs, Extras\Redist\en-us with -prereqs
  Borderline\
    Binaries\Win64\Borderline.exe              the real game, Development
    Binaries\Win64\Borderline-Win64-Shipping.exe   the real game, Shipping
    Content\Paks\                              *.pak, *.ucas, *.utoc
```

* The folder `Windows` with `Engine`, `<Project>`, the two manifest files and `<Project>.exe`: web [F1956922]. The container files in `<Project>\Content\Paks`: web, support case [F2762832], doc [pack]. The real exe under `<Project>\Binaries\Win64`: web, Epic staff [F2682796].
* Development is the configuration whose files need no "-Platform-Configuration" suffix (`UndecoratedConfiguration`). (doc for the setting [tgt]; that Development is the default is memory)
* Typical container names are `global.utoc`, `global.ucas`, `pakchunk0-Windows.pak`, `.ucas` and `.utoc`. (memory)

**What the starter does**

* It "makes sure that the engine prerequisites are available before launching the real game exe". It may be renamed after packaging. (web, Epic staff [F2682796])
* The path of the real exe and extra arguments are stored inside it as resources: 201 the path, 202 the arguments, 203 and 204 the paths for ARM64. The staging code writes them. (web, support case [F2718782]) The lengths in a 5.6 log fit exactly to `Name\Binaries\Win64\Name-Win64-Shipping.exe` as path and to the plain project name as argument (108 and 20 bytes for a name of nine letters). (web [F2693003], calculated)
* It passes its own arguments on, after the stored ones. (web, 2017 [F396720]) A case of September 2026 fits: a starter that called itself showed the project name again and again behind the exe path. (web [F2833973])
* Unconfirmed, test on the PC first: it waits for the game and returns the game's exit code; it returns 9000 or 9005 for its own errors. (memory; two searches in the forum found nothing)
* It shows message boxes, which block an unattended run: "This program is used for packaged games and is not meant to be run directly." when the stored path is missing (web [F1962730]), and "Couldn't start" with `CreateProcess() returned 2` or `CreateProcess() returned 5` when the real exe is missing or blocked by security software (web [F1329779], [F2606450]).
* The stored path is lost when a virus scanner or a sync program locks the file during staging. The packaging log then has `End update resource (False/5)` although UAT ends without an error. (web [F1962730]) A good log has `End update resource (True/0)`. (web [F2693003])

**Conclusion for scripts.** Start the real exe directly; a forum moderator gives the same advice for finding faults (web [F2833973]). Test the starter once per release and check the packaging log for `End update resource (True/0)`.

```powershell
$game = "$Out\Windows\Borderline\Binaries\Win64\Borderline.exe"
$p = Start-Process $game -PassThru -ArgumentList '-unattended -nosplash -windowed -ResX=1920 -ResY=1080 "-ABSLOG=D:\bl_run\game.log" "-userdir=D:\bl_run\user"'
$null = $p.Handle
if (-not $p.WaitForExit(600000)) { taskkill /PID $p.Id /T /F }
$p.ExitCode
```

**Exit codes of the game**

* An unhandled exception ends with `RequestExitWithStatus(1, 3, ...)`, so the exit code is 3. (web [F2572289], [F2720539])
* A graphics crash is logged as `RequestExitWithStatus(0, 0, WindowsPlatformCrashContext.ReportGPUCrash)` and in the same moment as `RequestExitWithStatus(1, 3, D3D12Util.TerminateOnGPUCrash)`. Seen in 5.8 in September 2026. (web [F2776209]) The first argument is `Force`, the second is `ReturnCode`. (doc [apiMisc]) So the forced exit with code **3** should win, like after any other crash. The first call alone would end with 0, so a test must also read the log and must find its own "test finished" line there.
* Own code can end the game with `FPlatformMisc::RequestExitWithStatus(false, Code)`. The signature is `static void RequestExitWithStatus(bool Force, uint8 ReturnCode, const TCHAR* CallSite)`, so the code must lie between 0 and 255. (doc [apiMisc]; that `CallSite` may be left out is memory)

---

## 8. Where a packaged game writes Saved files and logs

The rule is in `FPaths::ShouldSaveToUserDir()`. It is true when one of these holds: `FApp::IsInstalled()` is true (which contains a check for `UE_BUILD_SHIPPING`), the argument `-SaveToUserDir` is given, the platform asks for it, or `-userdir` is given. The user folder is then below `%LOCALAPPDATA%`. (web, support answer [F2689924]; doc for the function's purpose [apiPaths])

| Configuration | Saved folder | Log |
|---|---|---|
| Development, DebugGame | `<Package>\Borderline\Saved\` | `Saved\Logs\Borderline.log` |
| Shipping | `%LOCALAPPDATA%\Borderline\Saved\` | none by default |

The Shipping location is confirmed by several posts (web [F1900780], [F1255079], [F1805603]). For Development, a user confirms that the save files vanish when the package folder is deleted (web [F1900780]); the exact path and the name of the log are memory.

| Argument | Effect | Label |
|---|---|---|
| `-userdir=<folder>` | Uses this folder. Variables such as `%USERPROFILE%` are not replaced. | web [F2689924], [F2677054] |
| `-SaveToUserDir` | "Save to user directory." Makes Development behave like Shipping. | doc [args] |
| `-Installed`, `-NotInstalled` | "Enable" and "Disable installed engine behavior." | doc [args] |
| `-ABSLOG=<file>` | "Absolute log filename. No filename length check." | doc [args] |
| `-stdout`, `-FullStdOutLogOutput`, `-ForceLogFlush` | Log to the console, more of it, and written at once | doc [args] for the first and the third; the reference page misspells the second as `fullstdoutlogoutputs` and does not explain it, real command lines up to November 2026 use `-FullStdOutLogOutput`: web [F2852372], [F2873013] |
| `-unattended` | "Use this to disable UI pop-ups and other dialogs." | doc [args] |
| `-CmdLineFile=<absolute path .txt>` | Reads more arguments from a file | doc [argso] |

**Logs in Shipping.** `bUseLoggingInShipping` is a target-wide setting, so an installed engine rejects it (section 4.4). With `bOverrideBuildEnvironment = true` it is accepted, but the finished engine libraries were built without logging, so little can be expected. (memory) Write an own small log file from game code if Shipping needs one.

---

## 9. Prerequisites on the player's PC

* From 5.6 on, a package only stages Microsoft's Visual C++ runtime installer, plus GameInput in 5.8. .NET is not needed. (web, Epic staff [F2883040])
* The installer lies in `Engine\Extras\Redist\en-us\` of the package. (web [F2676442], doc [hw]) It needs administrator rights. (web, support case [F2543611], doc [msVcr])
* The starter checks the version of `msvcp140_2.dll` and `vcruntime140_1.dll` (at least 14.44.35211.0 for 5.7). (web, Epic staff [F2704561]) If they are missing, it says "The following component(s) are required to run this program: Microsoft Visual C++ 2015-2022 Redistributable(x64)". (web [F2676442])
* The other way is to ship the DLLs next to the game with `-applocaldirectory=`. In a C++ project they belong in `Borderline\Binaries\Win64`. Then no installer is needed. (web, Epic staff [F2543611], [F2704561])
* If an own launcher starts the real exe, the check of the starter is skipped, so the launcher must do it. A silent install is `vc_redist.x64.exe /install /quiet /norestart`. The installed version is in `HKLM\SOFTWARE\Wow6432Node\Microsoft\VisualStudio\14.0\VC\Runtimes\x64`. The current file is at `https://aka.ms/vc14/vc_redist.x64.exe`. (doc [msVcr], [msVcrL])
* `[GameInput] IncludeRedistFiles=True` makes the starter also run `GameInputRedist.msi`. (olddoc [rn58])

---

## 10. Plain C++ files without Unreal code

### 10.1 What is known

* UBT compiles every `.cpp` and `.c` file inside a module folder by itself, and it applies all Unreal compiler flags to them. (web, Epic staff [F2500302]) The extension `.cxx` works since 5.6 only. (web [F2500302])
* Adding an outside folder to `PublicIncludePaths` makes the **headers** visible but does not compile the `.cpp` files there. The result is unresolved symbols. (web [F140761], [F2500302])
* Two ways are reported for `.cpp` files that stay outside: a wrapper `.cpp` in the module that includes the outside `.cpp` files (web [F356287]), and a symbolic link inside the module folder (web [F140761]). Git does not carry Windows junctions, so the link would have to be made on the PC. (memory)
* `AdditionalRootDirectories` in the `.uproject` lets UBT search more folders for modules. (doc [apiProj]) I found no example of its use.
* In the editor build each module is its own DLL. Functions used by another module need `BORDERLINE_API`, which means `dllexport`, `dllimport` or nothing in a packaged game. (doc [apis])

### 10.2 Settings in Build.cs

| Setting | Text of the page | Label |
|---|---|---|
| `PCHUsage` | "Precompiled header usage for this module". PCH files are "force-included on the compiler command line". `NoPCHs` exists but "is not recommended". | doc [mod], [iwyu] |
| `bUseUnity` | Overrides whether this module is built with merged files | doc [mod] |
| `bEnableExceptions` | "Enable exception handling" | doc [mod] |
| `bUseRTTI` | "Use run time type information" | doc [mod] |
| `ShadowVariableWarningLevel`, `UndefinedIdentifierWarningLevel`, `bWarningsAsErrors` | Warning levels of the module. "UE enables most warnings as errors already" | doc [mod] |
| `ExternalDependencies` | "External files which invalidate the makefile if modified." | doc [mod] |
| `PrivateIncludePaths`, `PublicIncludePaths`, `PublicSystemIncludePaths` | Include folders. The system list is not checked for changes. | doc [mod] |
| `ShortName` | Another name for the folders of intermediate files. "Useful when hitting path length limitations." | doc [mod] |

Exceptions and RTTI are off in game modules by default. (memory) Mixing RTTI settings with a library can cause link errors, and `dynamic_cast` is redefined by Unreal's `Casts.h`. (doc [tp])

### 10.3 Layout A, recommended: plain files inside the game module

```text
Source\Borderline\Core\Public\bl\*.h      plain C++ only, namespace bl
Source\Borderline\Core\Private\*.cpp      plain C++ only
Tests\                                    Linux tests, outside Source, compile the files above
```

```csharp
// added to Borderline.Build.cs
bUseUnity = false;        // equal names in two plain .cpp files cannot collide
PrivateIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "Core", "Public"));
```

There is no DLL border, so nothing must be exported. The precompiled header puts Unreal's macros in front of the plain files. The plain code must therefore avoid names such as `check`, `verify`, `ensure`, `TEXT`, `PI` and `INDEX_NONE`. (memory)

### 10.4 Layout B: an own module without Unreal headers

```csharp
using System.IO;
using UnrealBuildTool;

public class BorderlineCore : ModuleRules
{
    public BorderlineCore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;     // no Unreal header is forced into the plain files
        bUseUnity = false;
        bEnableExceptions = false;          // true only if the plain code throws
        bUseRTTI = false;                   // true only for dynamic_cast or typeid
        PrivateDependencyModuleNames.Add("Core");               // for IMPLEMENT_MODULE in one file
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public"));
    }
}
```

One file, for example `BorderlineCoreModule.cpp`, contains `#include "Modules/ModuleManager.h"` and `IMPLEMENT_MODULE(FDefaultModuleImpl, BorderlineCore)`. The module must be listed in the `.uproject` and in the dependencies of `Borderline`. (memory)

Pitfall: `BORDERLINECORE_API` probably expands to the macro `DLLEXPORT`, which only Unreal's own headers define. A plain file that includes no Unreal header would then not compile. An own macro avoids this. (memory, not confirmed)

```cpp
#if defined(_WIN32) && defined(BL_CORE_BUILD)
  #define BL_API __declspec(dllexport)
#elif defined(_WIN32) && defined(BL_CORE_IMPORT)
  #define BL_API __declspec(dllimport)
#else
  #define BL_API
#endif
```

with `if (Target.LinkType == TargetLinkType.Modular) { PrivateDefinitions.Add("BL_CORE_BUILD=1"); PublicDefinitions.Add("BL_CORE_IMPORT=1"); }` in Build.cs. (memory; `LinkType` and the two lists are in doc [tgt], [mod])

### 10.5 Layout C: files that must stay outside `Source\`

Use the module of layout B and add one wrapper per outside file:

```cpp
// Source/BorderlineCore/Private/Wrap_Traffic.cpp
#include "../../../Core/src/traffic.cpp"
```

```csharp
string Plain = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "Core"));
PublicIncludePaths.Add(Path.Combine(Plain, "include"));
foreach (string F in Directory.EnumerateFiles(Path.Combine(Plain, "src"), "*.cpp"))
{
    ExternalDependencies.Add(F);
}
```

One wrapper per file keeps names apart and gives readable errors. A check in the Linux tests should fail when a `.cpp` file has no wrapper. The compiler reports included files to UBT, so a change in an outside file starts a new compile. (memory)

### 10.6 Catching Unreal's strict flags on Linux

This is own advice. Compile the plain code on Linux with
`-std=c++20 -fno-exceptions -fno-rtti -Wall -Wextra -Wshadow -Wundef -Werror`
and with a forced header that defines `check`, `verify`, `ensure`, `TEXT`, `PI` and `INDEX_NONE` as macros. This finds most clashes before the PC sees the code. MSVC warnings for number conversions can still appear.

Wrap a third-party header that causes warnings in `THIRD_PARTY_INCLUDES_START` and `THIRD_PARTY_INCLUDES_END`. (doc [tp])

---

## 11. PowerShell rules for unattended builds

| Rule | Reason | Label |
|---|---|---|
| Never use `Start-Process -Wait` for Build.bat, RunUAT.bat or the editor | "waits for the process tree (the process and all its descendants) to exit". A Zenserver that stays alive would block the script for ever. `Wait-Process` and `.WaitForExit()` wait for the one process only. | doc [msStart]; the Zenserver case is a conclusion |
| Read `$LASTEXITCODE` directly after a call with `&` | It "Contains the exit code of the last native program or PowerShell script that ran." | doc [msVars] |
| Quote the whole argument: `"-Project=$Proj"` | Batch files get their arguments as raw text. PowerShell 7.3 and later keeps the old way of passing for `.bat` and `.cmd`. | doc [msPrefs] |
| No backslash at the end of a quoted path | `"-archivedirectory=D:\out\"` breaks the parsing of all later arguments | web [F2708361] |
| Send output to a file, not through a PowerShell pipe | A living child process can keep a pipe open, so the pipe never ends | memory |
| In Windows PowerShell 5.1, do not combine `2>&1` with `$ErrorActionPreference = 'Stop'` | Only from version 7.2 on are such lines not treated as errors | doc [msPrefs] |
| Start with `powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File job.ps1` and end with `exit <code>` | `-File` returns the number given to `exit`; an error that stops the script gives 1 | doc [msPs] |

A runner with a time limit. The text of the command line was tested; the waiting was tested on Linux: the call came back after 0.2 seconds although a child process was still alive. (tested)

```powershell
function Invoke-UnrealTool {
    # Runs a .bat or .exe, writes stdout+stderr to a file, waits for THIS process only, returns the exit code.
    param([string]$File, [string[]]$Arguments, [string]$LogFile, [int]$TimeoutMinutes = 240)
    $quoted = foreach ($a in $Arguments) {
        if ($a -match '\s') { '"' + $a.TrimEnd('\') + '"' } else { $a }
    }
    $line = '/d /s /c ""{0}" {1} > "{2}" 2>&1"' -f $File, ($quoted -join ' '), $LogFile
    $p = Start-Process -FilePath $env:ComSpec -ArgumentList $line -NoNewWindow -PassThru
    $null = $p.Handle                       # keeps ExitCode readable in Windows PowerShell 5.1
    if (-not $p.WaitForExit($TimeoutMinutes * 60 * 1000)) {
        & taskkill.exe /PID $p.Id /T /F | Out-Null
        return 1460                         # own number for "timed out"
    }
    return $p.ExitCode
}

$code = Invoke-UnrealTool "$UE\Engine\Build\BatchFiles\Build.bat" `
        @('BorderlineEditor','Win64','Development',"-Project=$Proj",'-WaitMutex','-NoHotReloadFromIDE') `
        'D:\bl_logs\build-editor.txt' 60
```

`taskkill /T` also ends a Zenserver that this call started. That is acceptable after a time-out. (memory)

---

## 12. Conditions on the PC that stop unattended builds

| Condition | Effect | What to do | Label |
|---|---|---|---|
| **Smart App Control** is on | Windows blocks the unsigned files `Intermediate\Build\BuildRules\<Project>ModuleRules.dll` and `UnrealEditor-<Project>.dll` with `0x800711C7`, now and then. Seen with 5.6 to 5.8.4. There is no list of exceptions. | Read the state and report it. Only the owner may switch it off (Windows Security, App & browser control). On some Windows 11 versions it cannot be switched on again without a reset. | web [F2853431] |
| Project or output in OneDrive or Dropbox | Code 102, damaged starter exe | Use a plain local folder such as `D:\bl` | web [F2730636], [F1962730] |
| Virus scanner locks files | `End update resource (False/5)`; slow cook | Look for the line and repeat the stage step. An exclusion in Defender is the owner's decision. | web [F1962730], doc [zen] |
| Long paths | UBT reports "The following output paths are longer than 260 characters" | Short project folder and short module names; `ShortName` in Build.cs helps too | web [F1920145], doc [mod] |
| **Letters outside ASCII** in the user name or in a folder name (accents, umlauts, Chinese, Arabic) | Compile errors with broken paths. Packaging stops with `Begin update resource '...' (123)`, `End update resource (False/87)` and `Couldn't update resource`; all three logs found had such letters in the project path. | Project, output and log folders like `D:\bl`. The logs and Zen data still go to the user's `AppData`, so check the user name too: `$env:LOCALAPPDATA -match '[^\x00-\x7F]'`. | web [F2670452], [F2836639], [F2639200], [F1947511], [F1720620] |
| An editor or a second build is running | Codes 6, 10 or 1 | Allow only one job at a time | web [F237526], [F1704870], doc [apiRes] |
| Visual Studio updates itself | A new toolset is chosen | Pin the toolset (section 3.3) | web [F2743134], [F2881012] |
| Firewall question for port 1345 | A window waits for a click | `Host` 127.0.0.1 in the XML file; not tested | web [F2887219], doc [bc] |

Reading the Smart App Control state: `Get-MpComputerStatus | Select-Object SmartAppControlState`. (memory)

---

## 13. Open points

1. Does the new launcher on Windows still write `HKLM\SOFTWARE\EpicGames\Unreal Engine\5.9`, and what does its engine record in `installations.jsonl` look like? The finder covers both cases.
2. What exactly does `BuildSettingsVersion.V8` change? No page lists it. The text is in `Engine\Source\Programs\UnrealBuildTool\Configuration\TargetRules.cs` on the PC if "Engine Source" is installed. (location from memory)
3. Settled: the two official pages give different MSVC minimums (14.38 and 14.44.35211), but an installed engine refuses 14.38 (section 3.2).
4. Does the starter exe return the exit code of the game, and which codes does it use for its own errors?
5. The complete flag list of BuildCookRun in 5.9. Run `RunUAT.bat BuildCookRun -Help` once on the PC and keep the text.
6. Does the launcher build of 5.9.0 have the accelerator deadlock (UE-412046)? Only a source build is reported.
7. Does `uebp_LogFolder` move the UAT logs, and does `Host` 127.0.0.1 avoid the firewall question?
8. Real size and time of our own package. Measure them in the first run.

---

## 14. Sources

[gh]: https://github.com/UnrealEngine/UnrealEngine
[rn59]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes
[rn58]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-8-release-notes?application_version=5.8
[rn57]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-7-release-notes?application_version=5.7
[vs]: https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine
[hw]: https://dev.epicgames.com/documentation/en-us/unreal-engine/hardware-and-software-specifications-for-unreal-engine
[bc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/build-configuration-for-unreal-engine
[tgt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-build-tool-target-reference
[mod]: https://dev.epicgames.com/documentation/en-us/unreal-engine/module-properties-in-unreal-engine
[apis]: https://dev.epicgames.com/documentation/en-us/unreal-engine/module-api-specifiers-in-unreal-engine
[ibref]: https://dev.epicgames.com/documentation/en-us/unreal-engine/installed-build-reference-guide-for-unreal-engine
[cfgs]: https://dev.epicgames.com/documentation/en-us/unreal-engine/build-configurations-reference-for-unreal-engine
[cstd]: https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine
[gpm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/how-to-make-a-gameplay-module-in-unreal-engine
[pfiles]: https://dev.epicgames.com/documentation/en-us/unreal-engine/how-to-generate-unreal-engine-project-files-for-your-ide
[uat]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-automation-tool-overview-for-unreal-engine
[ops]: https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine
[pack]: https://dev.epicgames.com/documentation/en-us/unreal-engine/packaging-your-project
[zen]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-zen-storage-server-as-cooked-output-store-for-unreal-engine
[zens]: https://dev.epicgames.com/documentation/en-us/unreal-engine/how-to-use-zenserver-streaming-to-play-on-target-in-unreal-engine
[args]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-commandline-arguments-reference
[argso]: https://dev.epicgames.com/documentation/en-us/unreal-engine/commandline-arguments-in-unreal-engine
[tp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/integrating-thirdparty-libraries-into-unreal-engine
[iwyu]: https://dev.epicgames.com/documentation/en-us/unreal-engine/include-what-you-use-iwyu-for-unreal-engine-programming
[mods]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-modules
[acad]: https://dev.epicgames.com/documentation/en-us/unreal-engine/academic-installation-of-unreal-engine
[off]: https://dev.epicgames.com/documentation/en-us/unreal-engine/offline-installer-of-unreal-engine
[apiRes]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/ECompilationResult__Type
[apiProj]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Projects/FProjectDescriptor
[apiMod]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Projects/FModuleDescriptor
[apiHost]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Projects/EHostType__Type
[apiPhase]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Projects/ELoadingPhase__Type
[apiPlug]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Projects/FPluginReferenceDescriptor
[apiPkg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Developer/DeveloperToolSettings/UProjectPackagingSettings
[apiPaths]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FPaths
[apiMisc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FGenericPlatformMisc
[msStart]: https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.management/start-process?view=powershell-7.5
[msVars]: https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_automatic_variables?view=powershell-7.5
[msPrefs]: https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_preference_variables?view=powershell-7.5
[msPs]: https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_powershell_exe?view=powershell-5.1
[msIds]: https://learn.microsoft.com/en-us/visualstudio/install/workload-component-id-vs-community?view=visualstudio
[msIdsBt]: https://learn.microsoft.com/en-us/visualstudio/install/workload-component-id-vs-build-tools?view=visualstudio
[msFind]: https://learn.microsoft.com/en-us/visualstudio/install/tools-for-managing-visual-studio-instances?view=visualstudio
[msCmd]: https://learn.microsoft.com/en-us/visualstudio/install/use-command-line-parameters-to-install-visual-studio?view=visualstudio
[msEx]: https://learn.microsoft.com/en-us/visualstudio/install/command-line-parameter-examples?view=visualstudio
[msVcr]: https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files?view=msvc-170
[msVcrL]: https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist?view=msvc-170
[egl]: https://github.com/Zyhloh/Unofficial-EGL-Documentation/blob/main/Launcher/LocalData.md
[playnite]: https://github.com/JosefNemec/Playnite/issues/4448
[steamgrid]: https://github.com/ykyritsis/steamgriddb-xbox/issues/4
[botman]: https://github.com/botman99/ue4-unreal-automation-tool
[gist]: https://gist.github.com/douglaslassance/66c45dd67cd67ce0da65de48bd829e5e
[F140761]: https://forums.unrealengine.com/t/help-in-compiling-c-code-external-to-ue4-its-a-sort-of-library/140761 "2020-04-01, Help in compiling C++ code external to UE4 (it's a sort of library)"
[F237526]: https://forums.unrealengine.com/t/build-bat-fails-exited-with-code-6/237526 "2021-06-26, Build.bat fails exited with code 6"
[F356287]: https://forums.unrealengine.com/t/how-to-include-sources-without-pch-include/356287 "2016-05-03, How to include sources without PCH include"
[F396720]: https://forums.unrealengine.com/t/difference-between-the-two-exe-files-once-packaged/396720 "2017-06-28, Difference between the two .exe files once packaged?"
[F400844]: https://forums.unrealengine.com/t/project-cant-compile-in-4-16-but-could-compile-in-4-15/400844 "2017-07-29, Project Can't compile in 4.16 but, could compile in 4.15"
[F456415]: https://forums.unrealengine.com/t/enable-logging-into-shippin-mode-with-engine-sources/456415 "2019-10-04, Enable logging into Shippin mode with engine sources"
[F463222]: https://forums.unrealengine.com/t/how-to-find-engine-install-path-in-script/463222 "2020-04-02, How to find engine install path in script"
[F650582]: https://forums.unrealengine.com/t/unable-to-package-game-for-pixel-streaming-for-linux-in-ue5/650582 "2022-09-17, Unable to package game for pixel streaming for linux in UE5"
[F694392]: https://forums.unrealengine.com/t/ue5-1-vs2022-c-build-error-with-msb3073/694392 "2022-11-19, UE5.1 VS2022 C++ Build Error With MSB3073"
[F772305]: https://forums.unrealengine.com/t/plugin-landscape-combinator-a-plugin-to-create-real-world-landscapes-free-for-personal-use/772305 "2023-02-16, [Plugin] Landscape Combinator - A plugin to create real-world landscapes (free for personal use)"
[F729594]: https://forums.unrealengine.com/t/c-build-failed-fresh-new-project/729594 "2022-12-16, C++ Build Failed; Fresh New Project."
[F838319]: https://forums.unrealengine.com/t/i-have-a-major-problem-packaging-my-project-please-help/838319 "2023-04-02, I Have A Major Problem Packaging my Project Please Help"
[F1255079]: https://forums.unrealengine.com/t/ue5-1-records-replays-in-the-development-built-game-but-not-in-shipping/1255079 "2023-08-08, UE5.1 records replays in the development built game, but not in shipping"
[F1271594]: https://forums.unrealengine.com/t/how-to-treat-warnings-as-errors-when-compiling-with-an-installed-engine/1271594 "2023-08-24, How to treat warnings as errors when compiling with an installed engine"
[F1329779]: https://forums.unrealengine.com/t/solutions-not-working-packaging-error-createprocess-returned-2/1329779 "2023-10-11, Solutions not working, packaging error createprocess() returned 2"
[F1353217]: https://forums.unrealengine.com/t/targets-with-a-unique-build-environment-cannot-be-built-with-an-installed-engine/1353217 "2023-10-30, Targets with a unique build environment cannot be built with an installed engine."
[F1704870]: https://forums.unrealengine.com/t/how-to-package-multiple-projects-concurrently/1704870 "2024-02-22, How to package multiple projects concurrently?"
[F1720620]: https://forums.unrealengine.com/t/packagingresults-error-unknown-error/1720620 "2024-02-29, PackagingResults: Error: Unknown Error"
[F1784526]: https://forums.unrealengine.com/t/project-contains-multiple-game-targets-but-no-defaultgametarget-is-set-in-the-script-buildsettings-buildsettings-section-of-defaultengine-ini/1784526 "2024-04-03, 'Project contains multiple Game targets but no DefaultGameTarget is set in the [/Script/BuildSettings.BuildSet"
[F1805603]: https://forums.unrealengine.com/t/enable-logging-in-shipping-build-using-installed-builds/1805603 "2024-04-16, Enable logging in shipping build using Installed Builds?"
[F1900780]: https://forums.unrealengine.com/t/saved-loaded-object-transforms-work-in-editor-but-not-in-shipped-package/1900780 "2024-06-12, Saved/Loaded Object Transforms Work in Editor, but Not in Shipped Package."
[F1910610]: https://forums.unrealengine.com/t/error-in-shipping-packaging/1910610 "2024-06-20, Error in 'shipping' packaging"
[F1920145]: https://forums.unrealengine.com/t/visual-studio-msb3073-error-on-build-updating-project-from-5-3-to-5-4-waitmutex-frommsbuild-microsoft-makefile-targets/1920145 "2024-06-28, Visual Studio MSB3073 Error on Build (Updating project from 5.3 to 5.4). '-WaitMutex -FromMsBuild Microsoft.Ma"
[F1947511]: https://forums.unrealengine.com/t/packaging-errors/1947511 "2024-07-23, Packaging errors"
[F1956922]: https://forums.unrealengine.com/t/topic/1956922 "2024-07-31, パッケージ化出来ない"
[F1962730]: https://forums.unrealengine.com/t/this-program-is-used-for-packaged-games-is-not-meant-to-be-run-directly-exe-has-old-date/1962730 "2024-08-05, this program is used for packaged games is not meant to be run directly - Exe has old date"
[F2137975]: https://forums.unrealengine.com/t/missing-unrealgame-binary-automationtool-exiting-with-exitcode-103/2137975 "2024-11-20, Missing UnrealGame binary, AutomationTool exiting with ExitCode=103"
[F2288900]: https://forums.unrealengine.com/t/how-to-fix-error-unknown-for-package-vr-game/2288900 "2025-01-19, How to fix error unknown for package VR game"
[F2500302]: https://forums.unrealengine.com/t/how-to-add-custom-thirdparty-cpp-files-which-are-not-in-a-private-folder-and-not-precompiled-and-not-in-same-folder-as-h/2500302 "2025-04-09, How to add custom Thirdparty cpp files which are NOT in a Private folder and NOT precompiled and NOT in same f"
[F2535157]: https://forums.unrealengine.com/t/ue-5-5-4-visual-studio-17-14-3-i-cant-create-a-project/2535157 "2025-05-31, UE 5.5.4 Visual Studio 17.14.3 I cant create a project"
[F2543611]: https://forums.unrealengine.com/t/epics-games-launcer-ue-prerequisites/2543611 "2025-04-22, Epics Games Launcer / UE prerequisites"
[F2565254]: https://forums.unrealengine.com/t/cant-build-the-project-with-unreal-5-6-receive-error-resource-default-rc2-exited-with-error-code-1-the-build-will-fail/2565254 "2025-06-18, Can't build the project with Unreal 5.6, receive error 'Resource Default.rc2: Exited with error code -1 . The "
[F2572289]: https://forums.unrealengine.com/t/engine-automatically-replaces-bluprint-class-to-placeholder-class-bp/2572289 "2025-06-23, Engine automatically replaces bluprint class to 'PLACEHOLDER-CLASS BP'"
[F2606450]: https://forums.unrealengine.com/t/issue-opening-packaged-dev-project-createprocess-returned-5/2606450 "2025-06-05, Issue opening packaged dev project: CreateProcess() returned 5"
[F2630644]: https://forums.unrealengine.com/t/why-large-build-size/2630644 "2025-08-05, Why large build size?"
[F2639200]: https://forums.unrealengine.com/t/how-to-solve-packaging-error/2639200 "2025-08-12, how to solve packaging error"
[F2651662]: https://forums.unrealengine.com/t/engine-association-issue/2651662 "2025-07-24, Engine Association issue"
[F2663843]: https://forums.unrealengine.com/t/cannot-ship-game-in-ue5-6-1/2663843 "2025-10-09, Cannot Ship Game in UE5.6.1"
[F2666142]: https://forums.unrealengine.com/t/program/2666142 "2025-09-09, 在项目下创建的Program会导致二进制分发版本引擎生成项目文件失败"
[F2670452]: https://forums.unrealengine.com/t/error-when-building-the-project/2670452 "2025-10-31, Error when building the project!!!"
[F2670919]: https://forums.unrealengine.com/t/fully-automating-ios-automation-tests-using-gauntlet-on-horde/2670919 "2025-09-26, Fully Automating iOS Automation Tests using Gauntlet on Horde"
[F2676442]: https://forums.unrealengine.com/t/topic/2676442 "2025-10-17, 実行時”再頒布可能なパッケージ”エラーについての質問"
[F2677054]: https://forums.unrealengine.com/t/could-we-have-a-way-to-customize-projectuserdir-in-a-packaged-build/2677054 "2025-11-20, Could we have a way to customize ProjectUserDir in a packaged build ?"
[F2678412]: https://forums.unrealengine.com/t/i-got-this-error-when-packaged-a-project-in-5-7/2678412 "2025-11-25, i got this error when packaged a project in 5.7"
[F2680354]: https://forums.unrealengine.com/t/invalid-call-to-flinkerload-preload-while-using-the-edl-when-using-data-asset-linker-and-get-user-data-in-a-control-rig/2680354 "2025-10-03, Invalid call to FLinkerLoad::Preload while using the EDL when using Data Asset Linker and Get User Data in a C"
[F2682796]: https://forums.unrealengine.com/t/changing-name-of-bootstrap-exe-on-pc/2682796 "2025-11-04, Changing name of bootstrap .exe on PC"
[F2686997]: https://forums.unrealengine.com/t/sdk-not-working-pls-help-i-need-to-package-my-game-and-it-wont-work-i-tried-everything-for-days/2686997 "2025-12-22, sdk not working, pls help I NEED to package my game and it wont work I tried everything for days"
[F2688422]: https://forums.unrealengine.com/t/gregorigin-omniwalk-arbitrary-gravity-surface-adhesion-framework/2688422 "2025-12-29, GregOrigin - OmniWalk: Arbitrary Gravity & Surface Adhesion Framework"
[F2689924]: https://forums.unrealengine.com/t/how-to-point-saved-directory-on-pc-to-localappdata/2689924 "2025-12-02, How to point 'saved' directory on PC to %localappdata%"
[F2693003]: https://forums.unrealengine.com/t/ue-5-6-packaging-project-error-help/2693003 "2026-01-18, UE 5.6 Packaging project error.Help!!!"
[F2693383]: https://forums.unrealengine.com/t/unreal-5-7-1-cooking-stuck-windows-64-bit/2693383 "2026-01-19, Unreal 5.7.1 Cooking Stuck (Windows 64-bit)"
[F2698938]: https://forums.unrealengine.com/t/project-update-with-ue-5-7-impossible/2698938 "2026-02-11, Project update with UE 5.7 Impossible"
[F2704561]: https://forums.unrealengine.com/t/unreal-5-7-not-including-prerequisites/2704561 "2026-02-02, Unreal 5.7 not including prerequisites"
[F2708361]: https://forums.unrealengine.com/t/uat-failing-to-export-report-when-run-from-powershell/2708361 "2026-03-23, UAT Failing to export report when run from powershell"
[F2717761]: https://forums.unrealengine.com/t/cannot-create-a-new-project-in-5-3-newer-vc-version/2717761 "2026-04-24, Cannot create a new project in 5.3 - newer VC version??"
[F2718508]: https://forums.unrealengine.com/t/error-compile/2718508 "2026-04-28, error compile"
[F2718782]: https://forums.unrealengine.com/t/building-pc-version-using-gdk-for-microsoft-xbox-store/2718782 "2026-03-02, Building PC version using GDK for Microsoft / Xbox store"
[F2718802]: https://forums.unrealengine.com/t/pgo-for-windows-fatal-error-c1301/2718802 "2026-03-27, PGO for Windows fatal error C1301"
[F2720539]: https://forums.unrealengine.com/t/failed-to-open-descriptor-file-on-android-with-ue5-3/2720539 "2026-02-13, Failed to open descriptor file on Android with UE5.3"
[F2728026]: https://forums.unrealengine.com/t/cooking-failed-when-trying-to-package-project/2728026 "2026-06-11, Cooking failed when trying to package project"
[F2730224]: https://forums.unrealengine.com/t/primaryassetlabel-chunk-id-increased-package-time-based-on-highest-value-used/2730224 "2026-06-21, PrimaryAssetLabel Chunk ID increased package time based on highest value used"
[F2730636]: https://forums.unrealengine.com/t/cant-package-project-due-to-failed-stage-directory/2730636 "2026-06-22, Can't package project due to failed stage directory."
[F2731504]: https://forums.unrealengine.com/t/unreal-game-sync-building-precomipiled-binaries-error/2731504 "2026-06-25, Unreal Game Sync building precomipiled binaries error"
[F2731838]: https://forums.unrealengine.com/t/staging-step-failed-sending-oplog-request-to-zen-when-using-buildcookrun-cook-stage-together-have-a-workaround-but-is-this-a-bug-or-a-misconfiguration/2731838 "2026-02-19, Staging step 'Failed sending oplog request to Zen ...' when using BuildCookRun -cook -stage together, have a w"
[F2732357]: https://forums.unrealengine.com/t/ue-5-8-fails-to-compile-with-visual-studio-2026-hash-map-missing-source-fix/2732357 "2026-06-29, UE 5.8 fails to compile with Visual Studio 2026 (hash_map missing) — Source fix"
[F2734029]: https://forums.unrealengine.com/t/help-build-keeps-failing/2734029 "2026-07-07, Help - Build keeps failing"
[F2735723]: https://forums.unrealengine.com/t/all-projects-fail-in-unreal/2735723 "2026-07-14, All Projects fail in Unreal"
[F2737729]: https://forums.unrealengine.com/t/need-help-unable-to-change-current-directory/2737729 "2026-07-23, Need help! 'Unable to change current directory...'"
[F2738620]: https://forums.unrealengine.com/t/riderlink-cant-install/2738620 "2026-07-27, RiderLink cant ınstall"
[F2741570]: https://forums.unrealengine.com/t/ue-5-8-cant-package-with-metahuman-and-or-take-recorder/2741570 "2026-08-06, UE 5.8 Can't package with Metahuman and/or Take Recorder"
[F2743056]: https://forums.unrealengine.com/t/unreal-engine-5-8-1-blueprints-only-project-cook-package-failure/2743056 "2026-08-12, Unreal Engine 5.8.1 Blueprints-only Project Cook/Package Failure"
[F2743134]: https://forums.unrealengine.com/t/msvc-removes-hash-map-in-14-51/2743134 "2026-06-30, MSVC removes hash_map in 14.51"
[F2743331]: https://forums.unrealengine.com/t/5-8-1-project-fails-to-build-with-visual-studio-2026/2743331 "2026-08-12, 5.8.1 Project fails to build with Visual Studio 2026"
[F2744109]: https://forums.unrealengine.com/t/5-8-unable-to-make-an-installed-build-due-to-errors-in-tp-me-cinebp/2744109 "2026-07-10, 5.8 - Unable to make an installed build due to errors in TP_ME_CineBP"
[F2744590]: https://forums.unrealengine.com/t/crash-during-cook-bspmode-module-asserts-on-fslateapplication-get-in-headless-commandlet-ue-5-8-1/2744590 "2026-08-18, Crash during cook: BspMode module asserts on FSlateApplication::Get() in headless commandlet (UE 5.8.1)"
[F2762663]: https://forums.unrealengine.com/t/5-8-version-association-is-bugged/2762663 "2026-09-04, 5.8 Version Association Is Bugged?"
[F2762832]: https://forums.unrealengine.com/t/when-iostore-is-enabled-createchunkinstall-does-not-exclude-non-chunk-0-utoc-ucas-files-from-the-final-package/2762832 "2026-07-07, When IOStore is enabled, -createchunkinstall does not exclude non-chunk-0 .utoc/.ucas files from the final pac"
[F2776209]: https://forums.unrealengine.com/t/gpu-crash-with-path-tracer-and-geometry-cache-repro-case/2776209 "2026-09-16, GPU Crash with Path Tracer and Geometry Cache (repro case)"
[F2833973]: https://forums.unrealengine.com/t/game-executable-file-creates-infinite-loop-calling-itself/2833973 "2026-09-24, Game executable file creates infinite loop calling itself"
[F2836639]: https://forums.unrealengine.com/t/i-cannot-create-a-project-in-d/2836639 "2026-10-02, I cannot create a project in D:/"
[F2839864]: https://forums.unrealengine.com/t/5-8-mac-failed-to-finalize-the-app-with-xcode-on-xcode-27-xcodebuild-started-without-stdin-bad-file-descriptor-in-touch-ubt-generated-tiles/2839864 "2026-10-12, [5.8][Mac] 'Failed to finalize the .app with Xcode' on Xcode 27: xcodebuild started without stdin (Bad file de"
[F2839892]: https://forums.unrealengine.com/t/free-claude-code-skill-shipping-ue5-mobile-games-to-google-play-app-store-from-one-pc-and-one-mac-37-lessons-learned/2839892 "2026-10-13, Free Claude Code skill: shipping UE5 mobile games to Google Play + App Store from one PC and one Mac (37 lesso"
[F2846461]: https://forums.unrealengine.com/t/fab-update-has-broken-c-projects/2846461 "2026-10-28, Fab update has broken c++ projects"
[F2848249]: https://forums.unrealengine.com/t/runuat-bat-cook-2/2848249 "2026-09-20, RunUAT.batを使用したCook時に、出力の2バイト文字が文字化けする"
[F2852372]: https://forums.unrealengine.com/t/editor-intermittently-crashes-with-0xc0000005-after-log-file-closed-heap-free-during-static-destruction-of-a-slate-notification-after-icu-teardown/2852372 "2026-11-08, Editor intermittently crashes with 0xC0000005 after 'Log file closed'"
[F2853431]: https://forums.unrealengine.com/t/ue-5-8-unrealbuildtool-buildrules-dlls-blocked-by-windows-smart-app-control-0x800711c7/2853431 "2026-11-10, UE 5.8 – UnrealBuildTool BuildRules DLLs blocked by Windows Smart App Control (0x800711C7)"
[F2856274]: https://forums.unrealengine.com/t/file-association-fix-failing-data-manifests-missing/2856274 "2026-11-15, File-association fix failing + Data\Manifests missing"
[F2873002]: https://forums.unrealengine.com/t/ue5-7-microsoft-store/2873002 "2026-10-07, UE5.7におけるMicrosoft Store向けビルドについて"
[F2873013]: https://forums.unrealengine.com/t/linux-nullrhi-querying-isusingwayland-before-sdl-is-initialized-is-logged-every-frame-while-a-slate-notification-is-on-screen/2873013 "2026-10-26, Linux -nullrhi: Querying IsUsingWayland before SDL is initialized"
[F2875512]: https://forums.unrealengine.com/t/project-launcher-has-issues/2875512 "2026-12-01, Project Launcher has issues"
[F2875554]: https://forums.unrealengine.com/t/ubt-crashes-in-hotreload-shoulddohotreloadfromide-when-a-process-with-an-empty-executable-path-is-running-macos/2875554 "2026-12-01, UBT crashes in HotReload.ShouldDoHotReloadFromIDE when a process with an empty executable path is running (mac"
[F2878465]: https://forums.unrealengine.com/t/ue-5-3-2-cook-failed-even-though-the-cook-completes-and-packaging-works-from-the-command-line/2878465 "2026-12-07, UE 5.3.2: 'Cook failed' even though the cook completes and Packaging works from the command line"
[F2878550]: https://forums.unrealengine.com/t/error-with-packing-a-game/2878550 "2026-12-07, Error with Packing a Game"
[F2880274]: https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274 "2026-12-10, Unreal Engine 5.9 Released"
[F2880733]: https://forums.unrealengine.com/t/new-launcher-not-installable-into-a-different-folder-please-give-the-option-to-do-so/2880733 "2026-12-11, New Launcher Not Installable into a Different Folder, Please give the Option to do so"
[F2881012]: https://forums.unrealengine.com/t/ue-5-9-memoryimage-assertion-editor-startup-crash/2881012 "2026-12-12, UE 5.9 MemoryImage Assertion - Editor Startup Crash"
[F2881346]: https://forums.unrealengine.com/t/ue-5-9-android-packgaging-of-c-projects-will-crash-if-ndk-is-set-to-android-29-or-higher/2881346 "2026-12-13, UE 5.9 - Android packgaging of C++ projects will crash if NDK is set to android-29 or higher"
[F2881708]: https://forums.unrealengine.com/t/fixing-lorelib-is-not-available-on-this-platform-in-ue-5-9-on-apple-silicon-macos/2881708 "2026-12-14, Fixing 'Lorelib is not available on this platform.' in UE 5.9 on Apple Silicon macOS"
[F2883040]: https://forums.unrealengine.com/t/brotli-vulnerability-in-net/2883040 "2026-11-12, Brotli vulnerability in .Net"
[F2883500]: https://forums.unrealengine.com/t/fixing-medieval-village-megascans-sample/2883500 "2026-12-17, Fixing Medieval Village Megascans Sample"
[F2883758]: https://forums.unrealengine.com/t/ue-5-9-0-setup-bat-downloads-older-win64-uba-binaries-despite-the-ue-412046-deadlock-fix/2883758 "2026-12-17, [UE 5.9.0] Setup.bat downloads older Win64 UBA binaries despite the UE-412046 deadlock fix"
[F2884076]: https://forums.unrealengine.com/t/ue-5-9-0-mac-opening-a-uproject-asks-for-the-engine-version-unrealeditorservices-cant-see-engines-installed-by-the-new-epic-games-launcher/2884076 "2026-12-17, [UE 5.9.0][Mac] Opening a .uproject asks for the engine version: UnrealEditorServices can't see engines instal"
[F2884633]: https://forums.unrealengine.com/t/ue-5-9-can-i-change-where-unrealbuildtool-stores-its-action-result-cache/2884633 "2026-12-18, UE 5.9 – Can I change where UnrealBuildTool stores its action-result cache?"
[F2885025]: https://forums.unrealengine.com/t/ue-5-9-0-fab-0-0-23-triggers-a-toolsetregistry-warning-in-a-blank-c-project/2885025 "2026-12-19, # [UE 5.9.0] Fab 0.0.23 triggers a ToolsetRegistry warning in a blank C++ project"
[F2885870]: https://forums.unrealengine.com/t/ue-5-9-0-launcher-install-unrealcanvasapp-build-cs-fails-to-compile-editorapp-not-found-cs0246/2885870 "2026-12-21, UE 5.9.0 launcher install: UnrealCanvasApp.Build.cs fails to compile, EditorApp not found (CS0246)"
[F2887219]: https://forums.unrealengine.com/t/c-mutable/2887219 "2026-12-24, 创建新的c++空白项目时出现Mutable插件两个同名头文件错误"

---

## 15. Checked

An independent check on 2026-12-24. Every point below was opened again at its source, or a second source was found. "Confirmed" means that the source says what this file says. It does not mean that it ran on a PC.

**Confirmed**

* Toolchain numbers of the 5.9 release notes and of the Visual Studio page; "14.51 is not supported". [rn59], [vs]
* The ids `Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64`, `Microsoft.VisualStudio.Component.Windows11SDK.26100` and the workloads `NativeDesktop`, `NativeGame`, `ManagedDesktop`, `VCTools` exist in the Visual Studio 2026 catalogue 18.13.2. (tested, `https://aka.ms/vs/18/stable/channel`)
* The five places of `BuildConfiguration.xml` and the names `WindowsPlatform`, `CompilerVersion`, `WindowsSdkVersion`, `UnrealBuildAccelerator`, `Host`, `Port`, `bDisableRemote`, `BuildConfiguration`, `Log`. [bc]
* `BuildSettingsVersion.V8` with `EngineIncludeOrderVersion.Unreal5_9` in a launcher 5.9.0. [F2881708]
* The names of the Target.cs and Build.cs settings used here. [tgt], [mod] `IMPLEMENT_MODULE` helpers `FDefaultModuleImpl` and `FDefaultGameModuleImpl` are in `Modules/ModuleManager.h`. (doc, API reference)
* All fields and values of the `.uproject` table. [apiProj], [apiMod], [apiPlug], [apiHost], [apiPhase]
* The packaging setting names. [apiPkg] The section `[/Script/UnrealEd.ProjectPackagingSettings]` stands twice in the 5.8 notes. [rn58]
* UBT exit codes 0 to 10. [apiRes] UAT exit codes 1, 3, 10, 25, 102, 103 and 152 in real logs. The log folder and its emptying at every start. [F2728026]
* `[Zen.AutoLaunch] LimitProcessLifetime=false`, `-skipzenstore`, `UE-ZenDataPath`, `-ZenDataPath=`, the 14 days, and the case where the setting cured the staging failure. [rn58], [zen], [zens], [F2731838]
* The flag texts of BuildCookRun in the 4.26 help and the two real command lines. [botman], [F2762832], [F2288900]
* `-WaitMutex`, `-Log`, `-Progress` in UBT's own help text. [F2535157] `-NoUBA` and `-NoHotReloadFromIDE`. [F2744109], [F2875554]
* The starter exe: its job, the resources 201 to 204, the message box and `End update resource`. [F2682796], [F2718782], [F1962730], [F2693003]
* `FPaths::ShouldSaveToUserDir()` with its four conditions. [F2689924] The flags of section 8. [args]
* The versions of the runtime DLLs that the starter checks, and `-applocaldirectory`. [F2704561], [F2543611]
* The 5.9 messages of section 5.5 and Smart App Control with `0x800711C7`. [F2887219], [F2885025], [F2885870], [F2883758], [F2853431]
* `setup.exe modify` with `--installPath`, `--add`, `--quiet`, `--norestart`, the rule about another folder and about normal users. [msCmd], [msEx] `Start-Process -Wait` waits for all descendants. [msStart]

**Corrected**

* `CompilerVersion` in the XML sample was `14.50.35723`. That is a version of `cl.exe`. The folder is `14.50.35717`, also in today's package. Section 3.1 now explains the two kinds of numbers.
* The contradiction about the MSVC minimum is settled: an installed engine refuses 14.38.
* Four places called a script a "5.9" source. The script says "Assume the Engine is 5.8".
* After a graphics crash the log ends with `RequestExitWithStatus(1, 3, ...)`. The file had left this line out and expected 0.
* UBT keeps older logs as `Log-backup-<date>.txt`; it does not simply overwrite them.
* The reference page misspells `-FullStdOutLogOutput`; the label "doc" was wrong for it.
* `-WaitMutex`, `BUILD SUCCESSFUL` and the signature of `RequestExitWithStatus` now have sources instead of "memory".

**Nobody could confirm; test on the PC first**

* That the new Windows launcher writes the registry key for 5.9.
* That the starter exe returns the game's exit code, and its codes 9000 and 9005.
* UAT exit codes 2 and 26 to 30.
* That `uebp_LogFolder` moves the UAT logs, and that `Host` 127.0.0.1 avoids the firewall question.
* `VSLANG=1033`, the reading of `SmartAppControlState`, and what happens to `BORDERLINECORE_API` in a module without Unreal headers (section 10.4).
* The complete flag list of BuildCookRun in 5.9.
