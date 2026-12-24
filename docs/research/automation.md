# Running, playing, photographing and measuring the game unattended in Unreal Engine 5.9 on Windows

State of 24 December 2026. This file covers the command line, off-screen rendering, automation tests, simulated input, 4K screenshots, frame times, video memory and repeatable runs. Nothing in it was run inside Unreal, because the machine that wrote it has no Unreal.

**How each fact is known.** Every fact ends with a link and a label.

| Label | Meaning |
|---|---|
| doc | Read on an Epic page for 5.9 |
| olddoc | Read on an Epic page for another version |
| web | Read on another page: a forum answer, a Microsoft page or an article. "Epic staff" is written where the answer came from Epic |
| tested | I ran it on this Linux machine |
| calculated | Worked out from values that carry a label themselves |
| memory | My own knowledge, not confirmed. Check it on the PC before relying on it |

None of the Epic pages used here shows a Production-Ready, Beta or Experimental label in its text. Where a plugin folder or a release note calls a feature experimental, this file says so.

## 1. What the project should do

1. **Start the game with `UnrealEditor-Cmd.exe <project> <map> -game`** from a script that runs in the signed-in Windows session of the owner. A Windows service cannot reach the graphics card.
2. **Put one C++ "test director" into the game.** Own command line flags switch it on. It waits until everything is loaded, injects input, takes the pictures, records the frame times, writes a result file as its last action and ends the program with its own exit code. This needs neither Gauntlet nor UnrealAutomationTool.
3. **Take pictures at the real window size.** Run at `-ForceRes -ResX=3840 -ResY=2160` and call `FScreenshotRequest::RequestScreenshot` after about 300 still frames. Do not use `HighResShot` with its default settings, because it lets temporal effects settle for only 4 frames.
4. **Measure frame times in a separate run** without a fixed time step, without v-sync and without frame caps. Use the CSV profiler and a small recorder of our own side by side.
5. **Test the game rules with the Automation Test framework** and `-NullRHI`. Read the JSON report.
6. **Judge every run by its result file and its log, never by the exit code alone.** Editor runs that finished normally have been seen to end with an access violation while closing.

## 2. Starting the uncooked project as a game

### 2.1 The program and the order of arguments

- The general form is `<EXECUTABLE> [URL_PARAMETERS] [ARGUMENTS]`. Epic's example is `UnrealEditor.exe MyGame.uproject /Game/Maps/BonusMaps/BonusMap.umap?game=MyGameMode -game -fullscreen`. A map outside the project's Maps folder needs its full path. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/commandline-arguments-in-unreal-engine))
- Epic's own unattended renders use `UnrealEditor-Cmd.exe "<project>.uproject" <Map> -game ...`, so the `-Cmd` program can run a map as a game. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-command-line-rendering-with-move-render-queue-in-unreal-engine))
- A studio that rendered with both saw hardly any speed difference between `UnrealEditor.exe` and `UnrealEditor-Cmd.exe`. ([web](https://forums.unrealengine.com/t/the-significant-difference-in-rendering-efficiency-between-frontend-and-backend-as-well-as-issues-related-to-multi-gpu-rendering/2848007))
- `UnrealEditor.exe` is a window program, so PowerShell's call operator does not wait for it. `UnrealEditor-Cmd.exe` is a console program, so PowerShell waits and sets `$LASTEXITCODE`. (memory)
- The folder of a Launcher installation stands in the registry under `HKLM:\SOFTWARE\EpicGames\Unreal Engine\<version>`, value `InstalledDirectory`. A forum script reads it this way for 5.7. ([web](https://forums.unrealengine.com/t/uat-failing-to-export-report-when-run-from-powershell/2708361))
- Own flags are read with `FParse::Param(FCommandLine::Get(), TEXT("myflag"))` and `FParse::Value(FCommandLine::Get(), TEXT("mykey="), Variable)`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/commandline-arguments-in-unreal-engine))

### 2.2 The flags

All flags in this table come from the argument reference for 5.9 unless a row says otherwise. Flags are not case-sensitive. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-commandline-arguments-reference))

| Flag | What it does |
|---|---|
| `-game` | Runs the project as a game instead of opening the editor. |
| `-RenderOffscreen` | "Run the Unreal Engine application headless, without any visible rendering at all on the local computer. The application will not display any windows, and will not render in full screen." ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-pixel-streaming-reference)) |
| `-ForceRes` | Together with `-ResX` and `-ResY` it forces the resolution, also where there is no display. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-pixel-streaming-reference)) It also keeps a window larger than the screen from being resized. |
| `-ResX=3840 -ResY=2160 -windowed` | Size and window mode. |
| `-unattended` | Disables pop-ups and dialogs. Epic adds that message boxes "can hang indefinitely" off-screen. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-pixel-streaming-reference)) |
| `-nosplash` | No splash screen. |
| `-NOSCREENMESSAGES` | No on-screen messages. Use it for pictures. |
| `-nohighdpi` | "Disable high DPI in Slate." |
| `-d3d12 -sm6` | Selects Direct3D 12 and shader model 6. |
| `-stdout -FullStdOutLogOutput` | Together they give the most log output on the console. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-pixel-streaming-reference)) The argument reference spells the second one `fullstdoutlogoutputs` and does not describe it. |
| `-abslog=<file>` | Absolute log file name without a length check. |
| `-log` | Only opens a log window. Do not use it unattended. |
| `-log=<file>` | Treated as relative to the log folder even when the path is absolute, so use `-abslog`. ([web](https://forums.unrealengine.com/t/run-automated-testing-from-command-line/294995)) |
| `-forcelogflush` | Flushes the log after every line. |
| `-UTF8Output` | Writes the console output as UTF-8. |
| `-ExecCmds="<cmd1>,<cmd2>"` | Runs console commands at start, separated by commas. Commands that belong to `Automation` are separated by semicolons (section 4.4). |
| `-dpcvars="<name>=<value>,..."` | "Override device profile settings with the provided console variables." |
| `-novsync` | Sets `r.VSync` to 0. |
| `-UseFixedTimeStep -FPS=60 -FixedSeed` | Repeatable time and random numbers (section 8). |
| `-deterministic` | Short form of `-UseFixedTimeStep -FixedSeed`. |
| `-seconds=<n>` | "Maximum tick time in seconds." The entry `BENCHMARKSECONDS` on the same page adds: "-seconds= will exit the app after time even if benchmarking is not enabled." A useful second safety net. |
| `-AudioMixer` | Software mixing when no audio device is present. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-pixel-streaming-reference)) |
| `-NullRHI` | No rendering at all. Only for tests of game rules. |

`-nopause` and `-nosound` appear in many sample commands. The 5.9 reference does not list either of them. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-commandline-arguments-reference))

### 2.3 Command lines to start from

`$UE` is the engine folder, `$P` the full path of the `.uproject` file and `$OUT` the folder for this run. `-Director=`, `-ShotList=`, `-InputScript=` and `-Result=` are flags of our own that the test director has to read.

Pictures at 3840x2160, off-screen, with repeatable time:

```powershell
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $P /Game/Maps/Corner_A -game `
  -RenderOffscreen -d3d12 -sm6 -ForceRes -ResX=3840 -ResY=2160 -windowed `
  -unattended -nosplash -nosound -NOSCREENMESSAGES `
  -UseFixedTimeStep -FPS=60 -FixedSeed `
  "-dpcvars=r.VSync=0,t.MaxFPS=30,r.DynamicRes.OperationMode=0,r.ScreenPercentage=66.7,r.SecondaryScreenPercentage.GameViewport=100,r.ScreenshotDelegate=0" `
  -stdout -FullStdOutLogOutput -UTF8Output "-abslog=$OUT\shots.log" `
  -Director=Shots "-ShotList=$OUT\shots.json" "-Result=$OUT\shots_result.json"
```

Playing with simulated input uses the same line with `-Director=Play "-InputScript=$OUT\play.json"`.

Frame times, with real time and without caps:

```powershell
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $P /Game/Maps/Corner_A -game `
  -d3d12 -sm6 -ForceRes -ResX=3840 -ResY=2160 -windowed -WinX=0 -WinY=0 `
  -unattended -nosplash -nosound -NOSCREENMESSAGES -novsync `
  "-dpcvars=r.VSync=0,rhi.SyncInterval=0,t.MaxFPS=0,r.DynamicRes.OperationMode=0,r.ScreenPercentage=66.7,r.SecondaryScreenPercentage.GameViewport=100" `
  -stdout -FullStdOutLogOutput "-abslog=$OUT\perf.log" `
  -Director=Perf "-Result=$OUT\perf_result.json"
```

The packaged game takes the same flags, without the project path and without `-game`. Epic gives one general form, `<EXECUTABLE> [URL_PARAMETERS] [ARGUMENTS]`, and names `UnrealEditor.exe` and `MyGame.exe` as examples for the program. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/commandline-arguments-in-unreal-engine)) Measure it instead of the editor program for the numbers of a report (section 9.1).

Tests of the game rules, without graphics:

```powershell
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $P `
  "-ExecCmds=Automation RunTest OurGame.Rules;Quit" `
  -unattended -nosplash -nosound -NullRHI `
  "-ReportExportPath=$OUT\report" -stdout -FullStdOutLogOutput "-abslog=$OUT\tests.log"
```

### 2.4 Quoting in PowerShell

- **Put quotes around every argument that contains a dot, a comma, a semicolon or a variable.** PowerShell 7.7 split the unquoted `-dpcvars=r.VSync=0` into `-dpcvars=r` and `.VSync=0`. It handed over `-abslog=$OUT\a.log` as `-abslog=$OUT\a` and `.log` without replacing the variable, and an unquoted semicolon ended the command. The quoted forms arrived complete. (tested) Unreal reports none of these mistakes.
- `Start-Process -ArgumentList` joins an array with single spaces and drops the outer quotes. A value with a space needs its own escaped double quotes. ([web](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.management/start-process))
- This has already broken an Unreal test run: `-RunTest=Project.Functional Tests` arrived as two arguments, so AutomationTool looked for a command named "Tests", exited with code 1 and wrote no report, although the tests passed. ([web](https://forums.unrealengine.com/t/uat-failing-to-export-report-when-run-from-powershell/2708361))
- A studio's extra flag `-LogCmds="all verbose"` broke the quoting in the same way. `-Map` and `-RenderOffScreen` were dropped silently, so that probably the default map was loaded. `-ini:Engine:[Core.Log]:LogCategory=VeryVerbose` avoids the spaces. ([web, Epic staff](https://forums.unrealengine.com/t/how-to-setup-and-configure-automated-screenshot-comparison-testing-in-horde/2843190))
- A backslash directly before a closing quote turns the quote into a normal character. Do not end a quoted path with a backslash. ([web](https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-commandlinetoargvw))
- PowerShell's `&` passes `"-ExecCmds=Automation RunTest X;Quit"` with the quotes around the whole argument. Unreal on Windows rebuilds its command line and moves the quotes behind the equals sign. (memory) The launch script below writes `-Key="value"` itself and does not depend on this.

The following script starts one process, waits with a time limit and returns the exit code. I tested quoting, exit code, time-out and removal of child processes with PowerShell 7.7 on Linux and a fake engine. (tested) The `taskkill` branch for Windows PowerShell 5.1 is not tested. Use this script for all runs; the plain commands in 2.3 are only easier to read.

```powershell
# run_unreal.ps1 - start one Unreal process, wait with a time limit, return its exit code.
# ASCII only: Windows PowerShell 5.1 reads scripts without a byte order mark as ANSI.
param(
    [Parameter(Mandatory = $true)] [string]   $Exe,
    [Parameter(Mandatory = $true)] [string[]] $UnrealArgs,
    [int] $TimeoutSeconds = 1800
)
Set-StrictMode -Version 2
$ErrorActionPreference = 'Stop'

function Join-UnrealArguments([string[]] $List) {
    # Unreal expects -Key="value with spaces": the quotes stand after the equals sign.
    $parts = foreach ($a in $List) {
        if ($a.Contains('"')) { throw "Give arguments without quotes: $a" }
        if ($a.EndsWith('\')) { throw "Do not end an argument with a backslash: $a" }
        if ($a -notmatch '\s') { $a }
        elseif ($a -match '^(-[^=\s]+=)(.*)$') { '{0}"{1}"' -f $Matches[1], $Matches[2] }
        else { '"{0}"' -f $a }
    }
    return ($parts -join ' ')
}

$info = New-Object System.Diagnostics.ProcessStartInfo
$info.FileName = $Exe
$info.Arguments = Join-UnrealArguments $UnrealArgs
$info.UseShellExecute = $false
Write-Host "START $($info.FileName) $($info.Arguments)"
$process = [System.Diagnostics.Process]::Start($info)
if ($process.WaitForExit($TimeoutSeconds * 1000)) {
    $code = $process.ExitCode
} else {
    Write-Host "TIMEOUT after $TimeoutSeconds s, stopping process $($process.Id) and its children"
    if ($PSVersionTable.PSVersion.Major -ge 7) { $process.Kill($true) }
    else { & taskkill.exe /PID $process.Id /T /F | Out-Null }
    $process.WaitForExit()
    $code = 124
}
Write-Host "EXIT $code"
exit $code
```

Call it from another PowerShell script with a real list, and without quotes inside the arguments. `powershell -File run_unreal.ps1 -UnrealArgs a,b` does not work, because it hands over `a,b` as one text. (tested)

```powershell
& "$PSScriptRoot\run_unreal.ps1" -Exe "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -TimeoutSeconds 1800 -UnrealArgs @(
    $P, '-ExecCmds=Automation RunTest OurGame.Rules;Quit', '-unattended', '-nosplash', '-NullRHI',
    "-ReportExportPath=$OUT\report", '-stdout', '-FullStdOutLogOutput', "-abslog=$OUT\tests.log")
if ($LASTEXITCODE -eq 124) { Write-Host 'The run was stopped after its time limit.' }
```

### 2.5 Check what arrived

- The top of the log shows the command line as the engine received it. The line `LogGlobalStatus: UEngine::LoadMap Load map complete /Game/...` shows which map was loaded. ([web, Epic staff](https://forums.unrealengine.com/t/how-to-setup-and-configure-automated-screenshot-comparison-testing-in-horde/2843190)) The runner should fail when the expected map is missing there.
- The first start after a change can take minutes. In one farm it took 4 to 5 minutes until the first frame, and one wait for shader maps alone took 2 minutes 34 seconds. A warm derived data cache removes this. ([web, Epic staff](https://forums.unrealengine.com/t/the-significant-difference-in-rendering-efficiency-between-frontend-and-backend-as-well-as-issues-related-to-multi-gpu-rendering/2848007)) Give the first run a time limit of about an hour.
- `-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=N` keeps some processor threads free during shader compilation. ([web, Epic staff](https://forums.unrealengine.com/t/the-significant-difference-in-rendering-efficiency-between-frontend-and-backend-as-well-as-issues-related-to-multi-gpu-rendering/2848007))

## 3. What `-RenderOffscreen` does

### 3.1 Window, present and frame rate

- The engine uses a null application and null windows. `FNullWindow` is "an implementation of FGenericWindow specifically for use when rendering off screen", has no Windows window behind it and keeps its position and size itself. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/ApplicationCore/FNullWindow))
- Its function `IsRenderingOffScreen()` "always returns true, since null windows won't present frames to a display". ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/ApplicationCore/FNullWindow)) So there is no present to a screen and no v-sync that could limit the frame rate.
- The Direct3D 12 viewport does not create a swap chain in this mode and draws into an ordinary texture. (memory)
- `FNullPlatformApplicationMisc::IsUsingNullApplication()` from `Null/NullPlatformApplicationMisc.h` tells C++ code whether the mode is active. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/ApplicationCore/FNullPlatformApplicationMisc)) Write it into every result file.
- Rendering is complete, unlike with `-NullRHI`. Epic staff recommend `-RenderOffscreen` over `-NullRHI` for tests that need rendering. ([web, Epic staff](https://forums.unrealengine.com/t/multiple-issues-running-complete-unit-test-suite/2723567))
- It works with Direct3D 12 on Windows, according to an answer from 2020. ([web, Epic staff](https://forums.unrealengine.com/t/rendering-in-headless-mode-possible/475619))
- **Memory leak seen in 5.8.** With `-RenderOffscreen` and an uncapped frame rate, shared graphics memory grew by gigabytes within minutes from about 4K upwards, until the program crashed. It appeared first in levels without any mesh, later also in a filled level, and between two tests while nothing was loaded. A `t.MaxFPS` cap below the reachable frame rate stopped it; a cap just above it did not. Epic staff: "When using renderoffscreen, it removes some of the sync points between the CPU and the GPU." The bug number is UE-385224. ([web, Epic staff](https://forums.unrealengine.com/t/ue-5-8-memory-leak-with-renderoffscreen-and-uncapped-frame-rate/2743934)) The 5.9 release notes do not mention it. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes))
- **Why the leak can happen, and what to do in our runs.** In the 5.4.4 source the Direct3D 12 viewport waits for the graphics card only when a frame was really presented. The variable `r.FinishCurrentFrame` is read inside the same condition. ([web, 5.4.4 source](https://indxzero.github.io/ue544cvarwiki/articles/r.finishcurrentframe/)) An off-screen window presents nothing, so neither the wait nor that variable takes effect there. This is my conclusion from the source, not a documented statement.
- With a fixed time step the engine does not wait for a frame limit, so `t.MaxFPS` does not slow such a run down. (memory) The picture and play runs use a fixed time step, so the test director should wait for the graphics card itself once per frame. `FRHICommandListImmediate::SubmitAndBlockUntilGPUIdle(const bool bDeleteResources)` exists in 5.9; the page does not describe the parameter. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/RHI/FRHICommandListImmediate)) Never do this in a frame time run, because it destroys the overlap between processor and graphics card.

```cpp
#include "RHICommandList.h"
#include "RenderingThread.h"

static void WaitForGpu()   // call once per frame in picture and play runs
{
	ENQUEUE_RENDER_COMMAND(DirectorWaitForGpu)([](FRHICommandListImmediate& RHICmdList)
	{
		RHICmdList.SubmitAndBlockUntilGPUIdle(/*bDeleteResources*/ false);
	});
	FlushRenderingCommands();
}
```

- In 5.5 the program crashed off-screen when the viewport size changed. It was fixed for 5.6. ([web, Epic staff](https://forums.unrealengine.com/t/ue-5-5-slaterhi-headless-rendering-crash-on-viewport-resize/2567472)) Set the size once on the command line and do not change it while running.
- In 5.0.3 a resolution set through the game settings was clipped to the desktop size on some machines. ([web](https://forums.unrealengine.com/t/renderoffscreen-large-resolutions-not-working/671085)) Use `-ForceRes`.
- A 5.9 developer reports that he runs PowerShell scripts with `-RenderOffscreen -Deterministic -fps=30` for screenshots and video while he works on the same PC. ([web](https://forums.unrealengine.com/t/ride-the-number-rail-game-built-in-ue-5-9-as-a-gift-for-my-son/2885384))

### 3.2 Which Windows session it needs

| Session | Works? | Source |
|---|---|---|
| Signed in, screen unlocked | Yes | This is the normal case |
| Windows service (session 0) | No. A service gets no access to the graphics card, and Epic knows no way around it. Epic's own team starts its worker at sign-in, in a user session | ([web, Epic staff](https://forums.unrealengine.com/t/deadline-worker-running-as-service-with-gpu-access/2662396)) |
| Service with a real window | No. A build agent running as a service failed to create the swap chain with error 887A0022. In the user session it worked | ([web](https://forums.unrealengine.com/t/run-automated-testing-from-command-line/294995)) |
| Scheduled task "run whether user is logged on or not" | No. That logon type runs "in a non-interactive desktop" | ([web](https://learn.microsoft.com/en-us/windows/win32/api/taskschd/ne-taskschd-task_logon_type)) |
| Nobody signed in | No. Signing out ends the programs of the session | (memory) |
| Signed in, screen locked | No source found for Unreal. Off-screen rendering has no window that could be hidden, so it should work. This must be tested first | (memory) |
| Remote Desktop, connected | Yes, if the group policy "Use hardware graphics adapters for all Remote Desktop Services sessions" is on | ([web](https://forums.unrealengine.com/t/remote-control-api-viewport-update-issue-in-headless-editor-mode/2658408)) |
| Remote Desktop, disconnected | Doubtful for real windows. Windows treats drawing to the screen as unnecessary when the session is disconnected or all monitors are off | ([web](https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/waiting-when-occluded)) |

- All services run in session 0. ([web](https://learn.microsoft.com/en-us/windows/win32/services/interactive-services)) Microsoft documents that creating a device with a swap chain fails in session 0 with `DXGI_ERROR_NOT_CURRENTLY_AVAILABLE`. ([web](https://learn.microsoft.com/en-us/windows/win32/api/d3d11/nf-d3d11-d3d11createdeviceandswapchain))
- A scheduled task that may use the graphics card needs the logon type "Interactive": `New-ScheduledTaskPrincipal -UserId <user> -LogonType Interactive`. ([web](https://learn.microsoft.com/en-us/powershell/module/scheduledtasks/new-scheduledtaskprincipal)) With this type "the task will be run only in an existing interactive session". ([web](https://learn.microsoft.com/en-us/windows/win32/api/taskschd/ne-taskschd-task_logon_type))
- A team that ran window tests on Windows got completely black recordings when neither a screen nor a Remote Desktop session was connected. ([web](https://symflower.com/en/company/blog/2023/intellij-testing-on-windows/)) This speaks for `-RenderOffscreen` for pictures.

### 3.3 Graphics driver time-out

- Windows resets the graphics driver when one task takes longer than 2 seconds. Epic advises the registry values `TdrDelay` and `TdrDdiDelay` = 60 (decimal, DWORD) under `HKLM\SYSTEM\CurrentControlSet\Control\GraphicsDrivers`, followed by a restart, and a backup of the registry before. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/dealing-with-a-gpu-crash-when-using-unreal-engine)) This changes the owner's Windows settings, so the owner has to decide it.
- Command line runs of 10 to 13 hours ended in `DXGI_ERROR_DEVICE_HUNG` or `DXGI_ERROR_DEVICE_RESET`. Epic staff suspected too many instances on one PC and also named `TdrDelay`. ([web, Epic staff](https://forums.unrealengine.com/t/the-significant-difference-in-rendering-efficiency-between-frontend-and-backend-as-well-as-issues-related-to-multi-gpu-rendering/2848007))

## 4. The Automation Test framework

### 4.1 Declaring a test in C++

- Tests stand in `Private\Tests\<ClassFileName>Test.cpp` of the module they test. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/write-cplusplus-tests-in-unreal-engine))
- `IMPLEMENT_SIMPLE_AUTOMATION_TEST(TClass, "Pretty.Name", Flags)` declares one test, and `bool TClass::RunTest(const FString& Parameters)` holds its code. `IMPLEMENT_COMPLEX_AUTOMATION_TEST` runs the same code for a list of inputs that `GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const` fills. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/write-cplusplus-tests-in-unreal-engine))
- Each test needs at least one context flag and exactly one filter flag. Otherwise the compiler stops with "AutomationTest has no application flag" or "All AutomationTests must have exactly 1 filter type specified". ([web, Epic's issue list](https://issues.unrealengine.com/issue/UE-45291)) Do not use `SmokeFilter` for game tests: such tests run at every start of a non-Shipping build and fail when they take longer than 1 to 2 seconds. ([web, forum 2016](https://forums.unrealengine.com/t/how-can-i-get-a-complex-test-to-show-up/349486)) `EditorContext` means "suitable for running within the editor", `ClientContext` "suitable for running within the client", `NonNullRHI` "requires a non-null RHI", and `ProductFilter` marks a product level test. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/EAutomationTestFlags))
- A run without `-game` uses the editor context, a run with `-game` the client context. (memory) Set both flags, so the same test runs in both. An answer in the forum also advises naming the flags one by one instead of using the whole mask. ([web](https://forums.unrealengine.com/t/how-can-i-get-a-complex-test-to-show-up/349486))
- The masks are free constants in 5.9: `EAutomationTestFlags_ApplicationContextMask` and `EAutomationTestFlags_FilterMask`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/EAutomationTestFlags)) Old samples that write `EAutomationTestFlags::ApplicationContextMask` do not compile.

```cpp
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoneyIsNeverNegativeTest, "OurGame.Rules.MoneyIsNeverNegative",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FMoneyIsNeverNegativeTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Paying more than you have leaves nothing"), FMath::Max(0, 50 - 80), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
```

- `FAutomationTestBase` offers `TestEqual`, `TestTrue`, `TestNearlyEqual`, `AddError`, `AddWarning`, `AddInfo` and `AddCommand(IAutomationLatentCommand*)`. `AddExpectedErrorPlain` and `AddExpectedError` announce log errors that a test provokes on purpose. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FAutomationTestBase))
- `Automation.CaptureLogEvents` is on by default, so an error line in the log makes the running test fail. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference))

### 4.2 Steps over several frames (latent commands)

- `DEFINE_LATENT_AUTOMATION_COMMAND(Name);` plus `bool Name::Update()` defines a step. It returns `true` when it is done and `false` to be called again in the next frame. `DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(Name, Type, Param)` adds a value. `ADD_LATENT_AUTOMATION_COMMAND(Name());` queues it. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/write-cplusplus-tests-in-unreal-engine))
- In a running game a map loads only in the next frame, so work on the new map belongs in a latent command. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/write-cplusplus-tests-in-unreal-engine))

### 4.3 Functional tests and CQTest

- `AFunctionalTest` is an actor placed in a map. It runs `PrepareTest`, `IsReady`, `OnTestStart` and ends with `FinishTest`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/functional-testing-in-unreal-engine)) It needs a map asset per test, which suits editor work better than generated files.
- CQTest is an extension with test classes and fixtures: module `"CQTest"`, header `"CQTest.h"`, macros `TEST`, `TEST_CLASS`, `TEST_METHOD`, `BEFORE_EACH`, `AFTER_EACH` and `ASSERT_THAT(IsTrue(...))`. Its `TestCommandBuilder` chains `.Do()`, `.Then()`, `.Until()`, `.StartWhen()` and `.WaitDelay()`. `CQTestEnhancedInput` adds input helpers. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/cqtest-test-framework-for-unreal-engine))
- For the rules in plain C++, simple tests are enough. CQTest is useful as soon as a test has to wait for several conditions.

### 4.4 Running tests

- `-ExecCmds="Automation RunTest Test1+Test2;Quit"` runs two tests and closes the program. `RunTest MySet.MySubSet` runs everything under that name and `RunTest Group:MyGroup` a group. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/run-automation-tests-in-unreal-engine))
- Commands inside `Automation` are separated by semicolons. `-TestExit` "is legacy and should not be used". ([web, Epic staff](https://forums.unrealengine.com/t/running-the-compile-blueprints-test-via-commandlet-does-not-work-correctly-when-using-the-setfilter-option/2655309))
- Without `;Quit` the program keeps running after the tests. This has been so since 5.1. ([web](https://forums.unrealengine.com/t/ue-5-1-command-line-test-execution-close-editor-automatically/729666))
- `-ReportExportPath="<folder>"` writes a JSON file and HTML files. `-ResumeRunTest` reads that JSON and goes on with the first test that did not run; a test that was in progress counts as failed. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/run-automation-tests-in-unreal-engine))
- Groups and excluded tests are set in the engine configuration, for example `+Groups=(Name="Group1", Filters=((Contains=".Some String.")))`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/configure-automation-tests-in-unreal-engine))
- Run only tests with our own prefix. A team found that several tests of the engine itself fail or crash in the unchanged releases 5.6 and 5.7. ([web](https://forums.unrealengine.com/t/multiple-issues-running-complete-unit-test-suite/2723567))
- "No automation tests matched" in the log means that the module was not loaded, for example because it is missing in the `.uproject` file. ([web](https://forums.unrealengine.com/t/run-automated-testing-from-command-line/294995)) The report check below turns this into a failure.

### 4.5 The JSON report

- The report folder contains `index.json` and `Index.html`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-an-automation-test-report-server))
- The top level holds `succeeded`, `succeededWithWarnings`, `failed`, `notRun`, `inProcess`, `totalDuration`, `reportCreatedOn`, `devices` and `tests`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Developer/AutomationController/FAutomatedTestPassResults)) Each test holds `testDisplayName`, `fullTestPath`, `state`, `duration`, `entries` (with `event.type`, `event.message`, `filename`, `lineNumber`), `warnings`, `errors` and `artifacts`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Developer/AutomationController/FAutomatedTestResult)) I took the names from the C++ structures and lower-cased the first letter. Epic's sample report is spelled by the same rule (`deviceName`, `oSVersion`, `gPU`, `cPUModel`), but it shows only the list `devices`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/review-test-results-in-unreal-engine)) Reading the keys without regard to case stays the safe way.
- `state` is one of `NotRun`, `InProcess`, `Fail`, `Success`, `Skipped`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/AutomationTest/EAutomationState))
- A crash leaves no finished report. A missing file therefore has to count as a failure.

I tested the following check with made-up reports: passed, failed, not run, empty, missing, UTF-8 and UTF-16. (tested)

```python
#!/usr/bin/env python3
"""Exit code 0 only if the automation report exists, tests ran and none failed.

usage: python3 check_report.py REPORT_FOLDER
"""
import codecs, json, pathlib, sys


def lower_keys(value):
    if isinstance(value, dict):
        return {k.lower(): lower_keys(v) for k, v in value.items()}
    if isinstance(value, list):
        return [lower_keys(v) for v in value]
    return value


def load(path):
    raw = path.read_bytes()
    code = "utf-16" if raw[:2] in (codecs.BOM_UTF16_LE, codecs.BOM_UTF16_BE) else "utf-8-sig"
    return lower_keys(json.loads(raw.decode(code)))


def main(folder):
    path = pathlib.Path(folder) / "index.json"
    if not path.is_file():
        print("FAIL: no index.json, the run crashed or never started its tests")
        return 2
    report = load(path)
    tests = report.get("tests", [])
    passed = [t for t in tests if t.get("state") == "Success"]
    bad = [t for t in tests if t.get("state") not in ("Success", "Skipped")]
    for t in bad:
        print("FAIL:", t.get("fulltestpath"), t.get("state"))
        for e in t.get("entries", []):
            if e.get("event", {}).get("type") == "Error":
                print("   ", e["event"].get("message"))
    print(f"{len(passed)} passed, {len(bad)} not passed, {len(tests)} in the report")
    return 0 if passed and not bad and not report.get("failed") else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
```

### 4.6 Log lines and exit codes

- The log contains `Test Started. Name={..} Path={..}`, `Test Completed. Result={..}. Name={..} Path={..}` and at the end `**** TEST COMPLETE. EXIT CODE: <n> ****`. "An exit code of 0 means no test failure." ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/review-test-results-in-unreal-engine)) The page does not give the value after a failure.
- **Editor runs can end with a wrong exit code.** With a 5.8.4 Launcher engine on Windows 11, 4 of 24 unattended runs that finished normally ended with 0xC0000005 (-1073741819) after the line "Log file closed". ([web](https://forums.unrealengine.com/t/editor-intermittently-crashes-with-0xc0000005-after-log-file-closed-heap-free-during-static-destruction-of-a-slate-notification-after-icu-teardown/2852372)) So a run counts as passed when its result file is complete and says so, whatever the exit code is.

## 5. Playing with simulated input

### 5.1 Which way to use

| Way | What it tests | Judgement |
|---|---|---|
| Inject an `UInputAction` value in C++ | Everything behind the key mapping: modifiers, triggers, movement, vehicle | Use this for playing |
| Console commands `Input.+action` and `Input.+key` | The first one tests the same as above, the second one also the key mapping | Good for a quick check |
| `APlayerController::InputKey` with a simulated key | The key mapping as well | Use it in one test per key |
| Automation Driver | Mouse and keyboard on Slate widgets | Epic does not develop it further |
| WidgetFinder (new in 5.9) | Finding widgets of the user interface | Experimental |

### 5.2 Injecting Enhanced Input actions

The functions stand in `IEnhancedInputSubsystemInterface` (header `EnhancedInputSubsystemInterface.h`). The local player's subsystem, the world subsystem and the editor subsystem implement them. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/EnhancedInput/IEnhancedInputSubsystemInterface))

```cpp
virtual void InjectInputForAction(const UInputAction* Action, FInputActionValue RawValue,
	const TArray<UInputModifier*>& Modifiers, const TArray<UInputTrigger*>& Triggers);
virtual void InjectInputVectorForAction(const UInputAction* Action, FVector Value,
	const TArray<UInputModifier*>& Modifiers, const TArray<UInputTrigger*>& Triggers);
virtual void StartContinuousInputInjectionForAction(const UInputAction* Action, FInputActionValue RawValue,
	const TArray<UInputModifier*>& Modifiers, const TArray<UInputTrigger*>& Triggers);
virtual void UpdateValueOfContinuousInputInjectionForAction(const UInputAction* Action, FInputActionValue RawValue);
virtual void StopContinuousInputInjectionForAction(const UInputAction* Action);
```

- An injected value "runs modifiers and triggers delegates as if the input had come through the underlying input system as FKeys". ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/EnhancedInput/IEnhancedInputSubsystemInterface)) It therefore passes the same code as a real key, except for the key mapping itself.
- `InjectInputForAction` counts for one frame, so call it in every frame, or use the "Continuous" functions. (memory)
- The subsystem's header is `EnhancedInputSubsystems.h`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/EnhancedInput/UEnhancedInputLocalPlayerSubsyst-)) `ULocalPlayer::GetSubsystem<T>(const ULocalPlayer*)` returns it, or `nullptr`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/ULocalPlayer))

```cpp
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"

static void HoldMove(APlayerController* Player, const UInputAction* MoveAction, const FVector& Direction)
{
	UEnhancedInputLocalPlayerSubsystem* Input =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer());
	if (Input)
	{
		Input->InjectInputVectorForAction(MoveAction, Direction, {}, {});
	}
}
```

- A press and a release within one frame can be missed. ([web](https://forums.unrealengine.com/t/enhanced-input-can-miss-short-button-presses-will-not-execute/2627414)) Hold every press for at least 3 frames.

### 5.3 Console commands

- `Input.+action` "Provide the named action with a constant input value each frame", `Input.-action` stops it. `Input.+key` and `Input.-key` do the same with a key. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-commands-reference))
- Epic's page shows the value only for a key: `Input.+key Gamepad_Left2D X=0.7 Y=0.5`, and `Input.-key Gamepad_Left2D` to stop. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/enhanced-input-in-unreal-engine)) The same form with `Input.+action` is likely, but I found no example.
- `showdebug enhancedinput` shows the active mappings and values on the screen. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/enhanced-input-in-unreal-engine))

### 5.4 Real keys through the player controller

- `APlayerController` has two functions in 5.9: `virtual bool InputKey(const FInputKeyParams& Params)` and `virtual bool InputKey(const FInputKeyEventArgs& Params)`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/APlayerController/InputKey)) **Use the second one.** The first one is out of date. A compile log of 5.7 says for `APlayerController::InputKey` "Use the version which takes a FInputKeyEventArgs instead" and for `FInputKeyParams` "Use FInputKeyEventArgs instead" (warning C4996). ([web](https://forums.unrealengine.com/t/ramas-extra-blueprint-nodes-for-ue5-no-c-required/231476)) The viewport client uses the second one too. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UGameViewportClient))
- `FInputKeyEventArgs` (header `InputKeyEventArgs.h`) has a function made for this purpose. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FInputKeyEventArgs))

```cpp
static FInputKeyEventArgs CreateSimulated(const FKey& InKey, const EInputEvent InEvent,
	const float AmountDepressed, const int32 InNumSamplesOverride,
	const FInputDeviceId InputDevice, const bool bIsTouchEvent, FViewport* Viewport);
```

- An open menu that shows a cursor can take the focus away from the game. (memory) Calling the player controller directly skips the user interface, so test menus separately.

### 5.5 User interface

- The Automation Driver is switched on with `IAutomationDriverModule::Get().Enable()` and blocks nearly all real input while it is on. Its synchronous functions must not run on the game thread. It handles only mouse and keyboard, and Epic writes "we are not actively developing this feature". ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/automation-driver-in-unreal-engine))
- `UWidgetFinderSubsystem` is new in 5.9 and experimental. It finds widgets in the editor, under `-game` and in cooked Development, Test and Shipping builds. The console command `WidgetFinder.Start` switches it on. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes))
- The simplest reliable way: give every menu page a C++ function per button and call that function from the test director. Check with pictures that the buttons look right.

### 5.6 An autopilot instead of a recording

Recorded input drifts as soon as physics or frame times change. A short C++ autopilot is more robust: walk or drive to the next point of a list, turn towards it, and report the position every second. The result file then holds the points that were reached and the time used. A 5.9 developer uses such an autopilot flag in his own game, together with 134 automation tests. ([web](https://forums.unrealengine.com/t/ride-the-number-rail-game-built-in-ue-5-9-as-a-gift-for-my-son/2885384))

## 6. Waiting until the picture is complete

### 6.1 The exact functions in 5.9

| What to wait for | Function | Header |
|---|---|---|
| Meshes, textures and shaders that are still being built (editor program only) | `FAssetCompilingManager::Get().GetNumRemainingAssets()`, `.FinishAllCompilation()` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FAssetCompilingManager)) | `AssetCompilingManager.h` |
| Shaders (editor program only) | `GShaderCompilingManager->IsCompiling()`, `->GetNumRemainingJobs()`, `->FinishAllCompilation()` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FShaderCompilingManager)) | `ShaderCompiler.h` |
| Shaders that were not even requested yet | `UMaterialInterface::SubmitRemainingJobsForWorld(UWorld*, EMaterialShaderPrecompileMode)` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UMaterialInterface)) | `Materials/MaterialInterface.h` |
| World Partition cells | `UWorldPartitionSubsystem::IsAllStreamingCompleted()` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UWorldPartitionSubsystem)) | `WorldPartition/WorldPartitionSubsystem.h` |
| Streamed levels | `UWorld::BlockTillLevelStreamingCompleted()` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UWorld)) | `Engine/World.h` |
| Textures and meshes | `IStreamingManager::Get().StreamAllResources(float TimeLimit)`, `.BlockTillAllRequestsFinished(float TimeLimit, bool bLogResults)`, `.GetNumWantingResources()` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/IStreamingManager)) | `ContentStreaming.h` |
| Pipeline states (PSOs) | `FShaderPipelineCache::NumPrecompilesRemaining()` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/RenderCore/FShaderPipelineCache)), `PipelineStateCache::NumActivePrecacheRequests()` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/RHI)) | `ShaderPipelineCache.h`, `PipelineStateCache.h` |

- **`BlockTillAllStreamingRequestsFinished` does not exist in the 5.9 API index.** I searched the index; the function is called `BlockTillAllRequestsFinished`. (tested)
- `UAutomationUtilsBlueprintLibrary::FinishAllAssetCompilation()` "blocks the game thread until all in-flight asset compilation finishes and the render thread has drained the followup commands". Python can call it. The plugin lies in the folder for experimental plugins. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/AutomationUtils/UAutomationUtilsBlueprintLibrary))
- The engine's own test step waits until shaders and assets are done, then 2 more quiet seconds, and then calls both `FinishAllCompilation` functions. Epic staff suggest calling `SubmitRemainingJobsForWorld` as well, because it submits the materials of the whole world and so finds shaders that nobody had asked for yet. ([web, Epic staff](https://forums.unrealengine.com/t/reliable-shader-compilation-for-test-cont/2647815))

### 6.2 Code

`FinishLoading` runs once after the map has loaded. `IsWorldReady` runs in every frame until it has returned `true` for 120 frames in a row. After every jump of the camera both are needed again.

```cpp
#include "AssetCompilingManager.h"
#include "ContentStreaming.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "MaterialShaderPrecompileMode.h"   // the enum EMaterialShaderPrecompileMode
#include "PipelineStateCache.h"
#include "ShaderCompiler.h"
#include "ShaderPipelineCache.h"
#include "WorldPartition/WorldPartitionSubsystem.h"

static void FinishLoading(UWorld* World)
{
	World->BlockTillLevelStreamingCompleted();
#if WITH_EDITOR
	UMaterialInterface::SubmitRemainingJobsForWorld(World, EMaterialShaderPrecompileMode::Default);
	FAssetCompilingManager::Get().FinishAllCompilation();
#endif
	IStreamingManager::Get().StreamAllResources(60.0f);
}

static bool IsWorldReady(UWorld* World)
{
#if WITH_EDITOR
	if (FAssetCompilingManager::Get().GetNumRemainingAssets() > 0) { return false; }
	if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { return false; }
#endif
	UWorldPartitionSubsystem* Partition = World->GetSubsystem<UWorldPartitionSubsystem>();
	if (Partition && !Partition->IsAllStreamingCompleted()) { return false; }
	if (IStreamingManager::Get().GetNumWantingResources() > 0) { return false; }
	if (PipelineStateCache::NumActivePrecacheRequests() > 0) { return false; }
	return FShaderPipelineCache::NumPrecompilesRemaining() == 0;
}
```

`EMaterialShaderPrecompileMode` has the values `None`, `Background`, `Synchronous` and `Default = Background`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/EMaterialShaderPrecompileMode))

**Modules.** The API reference sorts its pages by module, so the snippets of this file need these entries in `PrivateDependencyModuleNames` besides `Core`, `CoreUObject` and `Engine`: `InputCore` and `EnhancedInput` (input), `RenderCore` (`RenderingThread.h`, `ShaderPipelineCache.h`), `RHI` (`RHICommandList.h`, `PipelineStateCache.h`, `DynamicRHI.h`, `RHIStats.h`) and `ApplicationCore` (`Null/NullPlatformApplicationMisc.h`). A missing entry shows up as an "unresolved external symbol" of the linker. (memory) The plugin `EnhancedInput` must be on in the `.uproject` file.

I compiled these and the other snippets of this file with g++ and clang against small stand-ins that repeat the documented signatures. (tested) That proves the calls fit the documentation, not that they work in the engine. Always add a time limit: `GetNumWantingResources` may never reach 0 when the texture pool is too small. (memory)

### 6.3 Pipeline states

- With PSO precaching (on by default) an object is not drawn until its pipeline state is ready. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine)) A picture taken too early misses objects without any error.
- Epic recommends waiting until `FShaderPipelineCache::NumPrecompilesRemaining()` is 0. With an empty driver cache this normally takes less than a minute. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine))
- `-clearPSODriverCache` gives every smoothness test the same cold start. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine))
- Packaged 5.8 games crashed at start on some strong PCs with "LLVM ERROR: out of memory" during precaching; reports disagree whether 5.8.1 fixed it. `r.PSOPrecaching=0` avoided it. The message appears only in the console window, not in the log. ([web](https://forums.unrealengine.com/t/pso-precaching-causes-startup-crash-llvm-oom-in-packaged-builds-on-specific-devices/2730772)) Keep the console output of every run.

### 6.4 How many frames the picture needs

| Part | Documented values | Frames until it has settled |
|---|---|---|
| TSR (anti-aliasing and upscaling) | One sample per pixel takes `1000 / (ScreenPercentage^2 * FrameRate)` ms. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine)) `r.TSR.History.SampleCount` is 16, at most 32. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) | At 66.7 % screen percentage 36 frames for 16 samples and 72 for 32; at 50 % 64 and 128 (calculated) |
| Lumen, final gather | `r.Lumen.ScreenProbeGather.Temporal.MaxFramesAccumulated` 10 ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) | about 10 |
| Lumen, reflections | `r.Lumen.Reflections.Temporal.MaxFramesAccumulated` 32 ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) | about 32 |
| Lumen, surface cache, direct light | `r.LumenScene.DirectLighting.UpdateFactor` 32 ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) | about 32 for one full round (calculated) |
| Lumen, surface cache, indirect light | `r.LumenScene.Radiosity.UpdateFactor` 64 ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) | about 64 per round, and every further light bounce needs another round (calculated) |
| Nanite | 128 pages per frame at most, pool of 512 MB ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) | a few frames after a camera jump, more with a small pool (memory) |
| Texture streaming | A full update of the wanted sizes is spread over 5 frames ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) | unknown, so wait with the functions above |
| Automatic exposure | Works at "f-stops per second" ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine)) | seconds, so use a fixed exposure for test pictures |

- On Epic quality the TSR history has 200 % of the output width and height (`r.TSR.History.ScreenPercentage`). ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) It then holds four times as many pixels, so up to 144 frames can still add detail at 66.7 % screen percentage. (calculated)
- Lumen's documentation says that global lighting changes "can take multiple seconds to propagate". ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine))
- Epic's own example for high-quality renders uses 120 engine warm-up frames and 120 render warm-up frames. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/rendering-high-quality-frames-with-movie-render-queue-in-unreal-engine))
- **Rule for the project:** 300 rendered frames after the first loading, 180 after every camera jump, both counted after `IsWorldReady` has held for 120 frames. Prove the rule once: take pictures after 60, 120, 180, 300 and 600 frames and compare them. The right number is the first one after which nothing changes visibly.

## 7. Screenshots at exactly 3840x2160

### 7.1 The ways compared

| Way | Uses the finished history of the running game? | Judgement |
|---|---|---|
| `FScreenshotRequest::RequestScreenshot` while the game itself runs at 3840x2160 | Yes. It copies the frame the player would see (memory) | **Use this** |
| `HighResShot 3840x2160` | No. It renders into a separate viewport with a new history and only 4 frames | Only with a much higher `r.HighResScreenshotDelay` |
| `TakeAutomationScreenshot` and `TakeAutomationScreenshotAtCamera` | Partly. The option `bDisableNoisyRenderingFeatures` switches off anti-aliasing, motion blur, screen space reflections, eye adaptation and tone mapping | For comparing pictures, not for judging looks |
| Movie Render Queue or Movie Render Graph | It has its own warm-up and accumulation | For trailers. It shows more quality than the player gets |

- `r.HighResScreenshotDelay` is 4: "there is a small delay to allow temporal effects to converge. Default: 4. Using a value below the default will disable TemporalAA for improved image quality." ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) In the 5.4.4 source `HighResShot` renders exactly that many frames into a separate viewport. ([web, 5.4.4 source](https://indxzero.github.io/ue544cvarwiki/articles/r.highresscreenshotdelay/)) Section 6.4 shows that 4 frames are far too few.
- The options of the automation functions are documented. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Developer/FunctionalTesting/FAutomationScreenshotOptions))

### 7.2 The recommended call

```cpp
static void RequestScreenshot(const FString& InFilename, bool bInShowUI, bool bAddFilenameSuffix,
	bool bHdrScreenshot, const FIntRect& InViewRect, const bool bInRestrictToGameViewport);
```

This is the 5.9 signature in `UnrealClient.h`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FScreenshotRequest)) An invalid or empty rectangle means the whole picture. ([olddoc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-7-release-notes))

```cpp
#include "UnrealClient.h"

static void TakePicture(const FString& AbsolutePngFile)
{
	FScreenshotRequest::RequestScreenshot(AbsolutePngFile, /*bInShowUI*/ false, /*bAddFilenameSuffix*/ false,
		/*bHdrScreenshot*/ false, FIntRect(), /*bInRestrictToGameViewport*/ false);
}
```

- **Keep `bInShowUI` false.** In 5.8.1 a picture with user interface of a minimised or covered window wrote no file and crashed the editor minutes later, because the window was not rendered. ([web](https://forums.unrealengine.com/t/slate-fslaterhirenderer-screenshotstate-causes-editor-crash/2744185)) Nobody has reported whether an off-screen window is affected. Take pictures of menus with `bInShowUI` true in a run of their own, so that a crash costs nothing else.
- **A bound delegate swallows the file.** When something is bound to `UGameViewportClient::OnScreenshotCaptured()`, the 5.4.4 source hands over the pixels there. ([web, 5.4.4 source](https://indxzero.github.io/ue544cvarwiki/articles/r.screenshotdelegate/)) The variable `r.ScreenshotDelegate` exists because delegates "prevent processing of incoming screenshot request and break some features"; 0 switches them off. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) Set it to 0 when the file is wanted. Or bind the delegate on purpose, receive width, height and `TArray<FColor>`, and write the PNG yourself.
- `OnScreenshotCaptured()` is called only for pictures without HDR, `OnHDRScreenshotCaptured()` for pictures with HDR. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UGameViewportClient)) Keep HDR output off.
- The picture is written after the frame. (memory) Ask for the next picture only when the file exists and its size no longer changes, with a time limit of 60 seconds. `FScreenshotRequest` also has the delegate `OnScreenshotRequestProcessed()` and the function `IsScreenshotRequested()`; the page does not describe them, so use them only as an extra hint. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FScreenshotRequest))
- Check the size of every file with the function below. A completely black 4K PNG has only about 24 KB, so a very small file is a warning sign. (tested)

```python
import struct


def png_size(path):
    """Return (width, height) of a PNG file without decoding it."""
    with open(path, "rb") as file:
        head = file.read(24)
    if head[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"{path} is not a PNG file")
    return struct.unpack(">II", head[16:24])
```

- Without a file name, pictures go to `Saved\Screenshots\Windows`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/taking-screenshots-in-unreal-engine))

### 7.3 Settings for test pictures

| Setting | Reason |
|---|---|
| `-ForceRes -ResX=3840 -ResY=2160` | The window size is the picture size |
| `r.SecondaryScreenPercentage.GameViewport=100` | The default 0 means "100 / DPI scale". ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) On a monitor with 150 % scaling the game would render less |
| `r.DynamicRes.OperationMode=0` | No changing resolution. Since 5.8 dynamic resolution also works on PC with Direct3D 12 ([olddoc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-8-release-notes)) |
| `r.ScreenPercentage=66.7` | The same value as in the measured game settings, so picture and frame rate belong together. Without it the engine derives the value from the display resolution ([web, 5.4.4 source](https://indxzero.github.io/ue544cvarwiki/articles/r.screenpercentage.default.desktop.mode/)) |
| `-NOSCREENMESSAGES` | No debug text |
| Fixed exposure in the post process volume, or `r.EyeAdaptation.MethodOverride=3` | Pictures of different days stay comparable. The number 3 stands for manual exposure ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) |
| `r.DefaultFeature.MotionBlur=0` only if the camera moves | A still camera shows no motion blur |

### 7.4 Fixed cameras

- Write the list of positions as JSON: name, map, location, rotation, field of view, time of day. The director spawns one `ACameraActor` and moves it.
- `APlayerController::SetViewTarget(AActor*, FViewTargetTransitionParams)` switches the view without a blend. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/APlayerController))
- World Partition loads around the streaming source, which is normally the player. (memory) Move the player to the camera as well, or cells near the camera stay empty. `IStreamingManager::AddViewLocation(const FVector&, float BoostFactor, bool bOverrideLocation, float Duration)` queues a view location for the streaming of textures and meshes ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/IStreamingManager)), but it loads no cells. (memory)
- Freeze everything that moves by chance (traffic, clouds, wind) by the fixed time step and fixed seeds, not by pausing the game. A paused game may stop effects that the picture needs. (memory)

### 7.5 Movie Render Queue from the command line

```powershell
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $P /Game/Maps/Corner_A -game `
  "-LevelSequence=/Game/Cinematics/Trailer.Trailer" `
  "-MoviePipelineConfig=/Game/Cinematics/TrailerPreset.TrailerPreset" `
  -windowed -resx=1280 -resy=720 -log
```

- This is Epic's form. Epic's example also has `-notexturestreaming`. A queue asset given as `-MoviePipelineConfig` alone renders the whole queue. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-command-line-rendering-with-move-render-queue-in-unreal-engine))
- Epic staff warn that switching texture streaming off can push video memory use up by a lot; one project reached 26 GB. "Fully Load Used Textures" with warm-up frames is the better choice. ([web, Epic staff](https://forums.unrealengine.com/t/varying-render-times/2880116))
- The picture size comes from the output settings of the preset, not from `-resx` and `-resy`. (memory)

## 8. Repeatable runs

- `-UseFixedTimeStep` makes every frame advance the game time by the same amount, and `-FPS=60` sets it to one sixtieth of a second. `-FixedSeed` uses "0 as the seed for FRandomStream". `-deterministic` is "Shortcut for -UseFixedTimeStep -FixedSeed." ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-commandline-arguments-reference))
- The same can be set in code: `FApp::SetFixedDeltaTime(double Seconds)` and `FApp::SetUseFixedTimeStep(bool)`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FApp)) This lets the director load the map in real time and switch to fixed steps for the pictures.
- With a fixed step, game time and real time are independent. A slow frame does not make the game jump, and a fast PC plays faster than real time. (memory) **So a run with a fixed step says nothing about frame rates.**
- Not covered by these flags: asynchronous physics, work on other threads that ends in a different order, `FMath::Rand` where the code sets no seed, and the order in which files finish loading. (memory) Give every system of our own its own `FRandomStream` with a written seed.
- `-DeterministicAudio` exists for sound. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-commandline-arguments-reference))
- Do not expect two pictures to be equal pixel by pixel. Lumen and TSR depend on the number of frames since loading, and loading ends at a different frame each time. Compare with a tolerance, or let a person look at them.

## 9. Measuring frame times

### 9.1 Which program to measure

| Program | Use |
|---|---|
| Packaged game, Development | The numbers for reports. It is cooked and has no editor code, and it still contains the CSV profiler |
| `UnrealEditor-Cmd.exe ... -game` | Comparing a change with the state before it on the same day. Slower than the packaged game (memory) |
| Packaged game, Shipping | The final proof. Only our own recorder works there (section 9.5) |

- The CSV profiler works "in all builds except shipping". ([olddoc](https://dev.epicgames.com/documentation/en-us/unreal-engine/csv-profiler?application_version=4.27)) The log of a packaged 5.8 Development game contains lines of `LogCsvProfiler`, so it is still compiled in there. ([web](https://forums.unrealengine.com/t/pso-precaching-causes-startup-crash-llvm-oom-in-packaged-builds-on-specific-devices/2730772))
- In Shipping it needs `CSV_PROFILER_ENABLE_IN_SHIPPING` at compile time of the engine. ([web](https://qiita.com/EGJ-Ken_Kuwano/items/a6c97a7eda8d69cae6d5)) An installed engine is already compiled, so this way is closed for us. This is my conclusion.
- Epic's script for installed engines builds the game configurations `Shipping;Development;DebugGame` by default. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/installed-build-reference-guide-for-unreal-engine)) The configuration "Test", for which Epic made its own performance tests ([web, Epic staff](https://forums.unrealengine.com/t/run-automatedperftest-in-shipping/2715473)), is therefore probably missing in the Launcher engine.

### 9.2 Nothing may limit the frame rate

| Setting | Value | Why |
|---|---|---|
| `r.VSync` / `-novsync` | 0 | Default 0, but saved game settings can override it ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) |
| `rhi.SyncInterval` | 0 | Default 1; 0 presents at once ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) |
| `t.MaxFPS` | 0 | 0 or less means no cap ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) |
| `r.GTSyncType` | 0 | Default. 2 syncs the game to the display (low latency mode) and needs v-sync ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/lowlatency-frame-syncing-in-unreal-engine)) |
| `r.DynamicRes.OperationMode` | 0 | Otherwise the resolution falls instead of the frame rate ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) |
| `t.IdleWhenNotForeground` | 0 | Default. 1 would let the game sleep in the background ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) |
| `bSmoothFrameRate`, `bUseFixedFrameRate` | False | Project settings that pace frames ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UEngine)) |
| `-UseFixedTimeStep`, `-deterministic`, `-BENCHMARK` | leave out | See section 8 |

```ini
; Config/DefaultEngine.ini
[/Script/Engine.Engine]
bSmoothFrameRate=False
bUseFixedFrameRate=False
```

- `UGameUserSettings` saves its values in a file, so an old file can switch v-sync or a frame limit on again. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UGameUserSettings)) Set the values in code at the start of the run:

```cpp
#include "GameFramework/GameUserSettings.h"

static void PrepareForMeasuring()
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		Settings->SetVSyncEnabled(false);
		Settings->SetFrameRateLimit(0.0f);
		Settings->SetDynamicResolutionEnabled(false);
		Settings->ApplyNonResolutionSettings();   // without this call nothing changes
	}
}
```

- **The setters only store a value.** Their pages say "Sets the user setting for vsync". `ApplySettings(bool bCheckForCommandLineOverrides)` "Applies all current user settings to the game and saves to permanent storage". ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UGameUserSettings)) An answer from 2014 in Epic's forum gives the same order: call `SetVSyncEnabled`, then `ApplySettings`. ([web](https://forums.unrealengine.com/t/question-changing-vsync-during-runtime-using-console-or-c/275622)) `ApplySettings` also applies the stored window size, so a test run should call `ApplyNonResolutionSettings()` instead. The page lists it without a description; a published menu library uses it for v-sync. ([web](https://forums.unrealengine.com/t/modular-menu-system-support-thread/57056)) It probably applies the stored quality levels as well, so set the wanted level before the call. (memory)
- **Check the result, not the call.** Read `r.VSync`, `t.MaxFPS`, `sg.*` and `r.ScreenPercentage` through `IConsoleManager::Get().FindConsoleVariable(...)` right before the recording and write them into the result file.

- **Frame generation:** the 5.9 variable reference contains no DLSS, Streamline, FSR, XeSS, Reflex or frame generation variable; I searched for all of them. (tested) Frame generation comes only with extra plugins. Do not install them, and nothing has to be switched off.
- The NVIDIA control panel can also limit frame rates, with a separate limit for programs in the background. (memory) Check it once on the PC.
- Another program that uses the graphics card spoils the result. The runner should read the load with `nvidia-smi` first and refuse to measure while something else is running. (memory)

### 9.3 The CSV profiler

- `-csvCaptureFrames=<n>` captures from the start of the process, so it records the loading as well. ([web, 5.4.4 source](https://indxzero.github.io/ue544cvarwiki/articles/csv.statcounts/)) Start the capture from the test director instead: `GEngine->Exec(World, TEXT("csvprofile start"))` and later `csvprofile stop`. `csvprofile frames=<n>` captures a fixed number. ([olddoc](https://dev.epicgames.com/documentation/en-us/unreal-engine/csv-profiler?application_version=4.27)) The command `CsvProfile` is still listed for 5.9. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-commands-reference))
- Files go to `<Project>/Saved/Profiling/CSV`. ([olddoc](https://dev.epicgames.com/documentation/en-us/unreal-engine/csv-profiler?application_version=4.27))
- `-csvGpuStats` adds the time of each GPU pass and costs a little time itself. ([olddoc](https://dev.epicgames.com/documentation/en-us/unreal-engine/csv-profiler?application_version=4.27)) Use it for the search after a cause, not for the number in the report.
- `-csvCategories="<Cat1>,<Cat2>"` selects categories. It does not start a capture. ([web](https://forums.unrealengine.com/t/varying-render-times/2880116))
- `-csvMetadata="<Key>=<Value>,..."` writes own information into the file, for example the commit. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-commandline-arguments-reference))
- `-csvCompression=0` forces plain `.csv` files. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-commandline-arguments-reference))
- After `stop` the file is still being written. `FCsvProfiler::Get()->IsWritingFile()` tells when it is finished. ([web, 5.4.4 source](https://indxzero.github.io/ue544cvarwiki/articles/csv.alwaysshowframecount/)) The 5.9 API reference has no page for `FCsvProfiler`; I looked for it in every version from 5.0 to 5.9. (tested)
- **Do not publish raw captures.** The profiler stores a login ID, the processor and the complete command line as metadata, and the command line contains the Windows user name if the project lies in the user folder. ([web](https://forums.unrealengine.com/t/pso-precaching-causes-startup-crash-llvm-oom-in-packaged-builds-on-specific-devices/2730772)) Upload only the JSON result of the script. The same care applies to complete engine logs.
- Set `t.FPSChart.OpenFolderOnDump=0`, or an FPS chart opens an Explorer window. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference))

**Columns.** An article by Epic Games Japan for 4.22 lists, among others: `FrameTime`, `GameThreadTime`, `RenderThreadTime`, `GPUTime`, `MemoryFreeMB`, `PhysicalUsedMB`, `RHI/DrawCalls`, `RHI/PrimitivesDrawn`, `TextureStreaming/StreamingPool`, `ActorCount/TotalActorCount`, `View/PosX` and `Exclusive/GameThread/...`. ([web](https://qiita.com/EGJ-Ken_Kuwano/items/a6c97a7eda8d69cae6d5)) `RHIThreadTime`, `EVENTS` and the category `GPUMem` exist too. (memory) Own columns: `CSV_DEFINE_CATEGORY(Category, bEnableByDefault)` and `CSV_CUSTOM_STAT(Category, Stat, Value, Op)` with `Set`, `Min`, `Max` or `Accumulate`. ([olddoc](https://dev.epicgames.com/documentation/en-us/unreal-engine/csv-profiler?application_version=4.27))

**Changes since 5.8 that a parser must know:**

- `FrameTime` stands one row later than the thread times of the same frame. In 5.8 `csv.UseLegacyFrameTime` restores the old way. ([web, Epic staff](https://forums.unrealengine.com/t/frametime-stat-from-csv-profiler-is-one-frame-late-in-5-8-0-preview1/2729845)) The variable list of 5.9 does not contain this name, so do not rely on it. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) Averages and percentiles do not change, but a comparison within one row does.
- 5.9 knows a binary format, and "binary captures often ship with a .csv extension, so format is decided from content, not the name alone". ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Developer/CSVUtils/CsvUtils__ECsvFormat)) The page does not say which format the game writes by default. The 5.9 text of `csv.ContinuousWrites` (default 1) speaks of rows that "are converted to CSV format strings" during the capture, so text is likely. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference))
- Epic's own tool drops the last frame, because it "is often invalid". ([olddoc](https://dev.epicgames.com/documentation/en-us/unreal-engine/csvtosvg-tool?application_version=4.27))
- The header can appear a second time at the end, followed by a row with metadata. (memory)

### 9.4 Average fps and 1 % low

- Average fps = 1000 x number of frames / sum of all frame times in ms. Never average the fps values of single frames.
- 1 % low = 1000 / mean frame time of the slowest 1 % of the frames. Some reviewers use the 99th percentile instead. (memory) The script gives both.
- 90 seconds at 60 fps are 5,400 frames, so the slowest 1 % are 54 frames. Shorter captures make the value jump.

I tested this script with a made-up capture: 990 frames of 10 ms and 10 of 50 ms give 96.15 fps on average and a 1 % low of 20, as calculated by hand. It also reads `.csv.gz` and refuses a binary file. (tested) It has not seen a real 5.9 file yet.

```python
#!/usr/bin/env python3
"""Read one Unreal CSV-profiler capture and print average fps, 1 % low and percentiles as JSON.

usage: python3 frametimes.py capture.csv [skip_first_frames]
"""
import csv, gzip, json, pathlib, sys


def number(text):
    try:
        return float(text)
    except ValueError:
        return None


def read_capture(path):
    raw = pathlib.Path(path).read_bytes()
    if raw[:2] == b"\x1f\x8b":                      # .csv.gz (csv.CompressionMode 1)
        raw = gzip.decompress(raw)
    if b"\x00" in raw[:4096]:                       # binary capture with a .csv name
        raise SystemExit("ERROR: this is a binary capture, not text")
    rows = list(csv.reader(raw.decode("utf-8-sig", "replace").splitlines()))
    # The header can appear twice (start and end). The last one is the complete one.
    headers = [r for r in rows if "frametime" in (c.strip().lower() for c in r)]
    if not headers:
        raise SystemExit("ERROR: no FrameTime column")
    names = [c.strip().lower() for c in headers[-1]]
    column = names.index("frametime")
    data = [r for r in rows if len(r) > column and number(r[column]) is not None
            and not r[0].startswith("[")]
    return names, data


def series(names, data, name):
    if name.lower() not in names:
        return []
    i = names.index(name.lower())
    return [number(r[i]) for r in data if len(r) > i and number(r[i]) is not None]


def percentile(ordered, p):
    """Linear interpolation between the closest ranks, p from 0 to 100."""
    k = (len(ordered) - 1) * p / 100.0
    low = int(k)
    high = min(low + 1, len(ordered) - 1)
    return ordered[low] + (ordered[high] - ordered[low]) * (k - low)


def summary(path, skip=60):
    names, data = read_capture(path)
    data = data[skip:-1]                            # the last row is often incomplete
    ms = [v for v in series(names, data, "FrameTime") if v > 0]
    if len(ms) < 100:
        raise SystemExit(f"ERROR: only {len(ms)} usable frames")
    ordered = sorted(ms)
    worst = ordered[-max(1, round(len(ms) * 0.01)):]
    out = {
        "frames": len(ms),
        "seconds": round(sum(ms) / 1000.0, 3),
        "fps_average": round(1000.0 * len(ms) / sum(ms), 2),
        "fps_1_percent_low": round(1000.0 * len(worst) / sum(worst), 2),
        "ms_p50": round(percentile(ordered, 50), 3),
        "ms_p95": round(percentile(ordered, 95), 3),
        "ms_p99": round(percentile(ordered, 99), 3),
        "ms_max": round(ordered[-1], 3),
    }
    for name in ("GameThreadTime", "RenderThreadTime", "RHIThreadTime", "GPUTime"):
        values = series(names, data, name)
        if values:
            out["mean_" + name] = round(sum(values) / len(values), 3)
    memory = [n for n in names if "gpumem" in n or n in ("physicalusedmb", "memoryfreemb")]
    for name in memory:
        values = series(names, data, name)
        if values:
            out["max_" + name] = round(max(values), 1)
    return out


if __name__ == "__main__":
    print(json.dumps(summary(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 60), indent=2))
```

### 9.5 Our own recorder as a second source

This recorder works in every build, including Shipping. `FCoreDelegates::OnEndFrame` is called at the end of a frame. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FCoreDelegates)) According to a forum thread the CSV profiler's `FrameTime` is also the time between two frame ends. ([web](https://forums.unrealengine.com/t/different-frametime-metric-in-csv-profiler-and-stat-unit/2609131)) The two sources should therefore agree within one percent.

```cpp
#include "HAL/PlatformTime.h"
#include "Misc/CoreDelegates.h"

static TArray<float> FrameMs;
static double LastFrameEnd = 0.0;

static void StartFrameRecorder()
{
	FrameMs.Reserve(200000);          // no allocation while measuring
	LastFrameEnd = FPlatformTime::Seconds();
	FCoreDelegates::OnEndFrame.AddLambda([]()
	{
		const double Now = FPlatformTime::Seconds();
		FrameMs.Add(static_cast<float>((Now - LastFrameEnd) * 1000.0));
		LastFrameEnd = Now;
	});
}
```

It uses the real clock, not `DeltaTime`. `DeltaTime` would show the wanted value instead of the real one under a fixed time step.

### 9.6 Procedure

1. Check that the graphics card is idle and that the owner's session is signed in and unlocked.
2. Start the packaged Development game in a visible window of 3840x2160. `-ForceRes` keeps this size on a smaller monitor too. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-commandline-arguments-reference)) Off-screen runs lack the wait for the graphics card (section 3.1), so their frame times are not the player's.
3. Switch real input off with `UGameViewportClient::SetIgnoreInput(bool)` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UGameViewportClient)), so that a mouse movement of the owner does not steer the game. Injected actions do not pass the viewport and still work. (memory)
4. Wait until the world is ready (section 6). Let the autopilot run the whole route once without recording. This fills the pipeline and streaming caches.
5. Record the route for at least 90 seconds. Do nothing else in this time: no pictures, no log output per frame, no GPU wait.
6. Repeat the recording three times. Report the run with the median average, and keep the raw files of all three.
7. Write into the result: commit, engine version, build configuration, card and driver, resolution, screen percentage, quality level, off-screen or not, average, 1 % low, 99th percentile, longest frame, highest video memory.
8. Remember that the PC's workstation card is much stronger than most players' cards. A second measurement at a lower quality level or a cap on the memory pools tells more about them.

## 10. Video memory

| Way | What it gives |
|---|---|
| `RHIGetMemoryStats(FRHIMemoryStats&)` | `UsedLocal` "Currently used memory.", `BudgetLocal` "Budget assigned by the OS/driver. Total memory the app should use.", `DemotedLocal` "Over-budget memory.", plus `AvailableLocal`, `UsedSystem`, `BudgetSystem`, `IsOverBudget()` and `IsValid()` ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/RHI/FRHIMemoryStats)) |
| `RHIGetTextureMemoryStats(FTextureMemoryStats&)` | `DedicatedVideoMemory` and `TotalGraphicsMemory` in bytes, -1 if unknown; `StreamingMemorySize` and `NonStreamingMemorySize` in bytes; `TexturePoolSize` in bytes, 0 if the pool has no limit ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/RHI/FTextureMemoryStats)) |
| `stat unit` | Shows used video memory and budget since 5.8 ([olddoc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-8-release-notes)) |
| CSV category `GPUMem` | Use over time. Epic staff call it inexact, because it is counted on the processor side ([web, Epic staff](https://forums.unrealengine.com/t/gpu-cpu/2648922)) |
| `rhi.DumpResourceMemory summary` | A list of resources in the log ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-commands-reference)) |
| `IDXGIAdapter3::QueryVideoMemoryInfo` | The numbers of Windows: `Budget`, `CurrentUsage` in bytes ([web](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/nf-dxgi1_4-idxgiadapter3-queryvideomemoryinfo)) |

```cpp
#include "DynamicRHI.h"
#include "RHIStats.h"

static double UsedVideoMemoryMB()
{
	FRHIMemoryStats Memory;
	RHIGetMemoryStats(Memory);
	return Memory.IsValid() ? Memory.UsedLocal / (1024.0 * 1024.0) : -1.0;
}
```

- Call it once per second, not per frame, and write the highest value into the result file. Write `UsedSystem` as well: it is the shared memory that grew in the off-screen leak of 5.8 (section 3.1). End the run with an error when it grows by more than 2 GB.
- The texture pool is 1000 MB (`r.Streaming.PoolSize`) and the Nanite pool 512 MB (`r.Nanite.Streaming.StreamingPoolSize`) by default. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference)) The game does not use a big card fully by itself. Larger pools hide problems that players with normal cards will have, so record the pool sizes with each result.

## 11. Gauntlet, AutomatedPerfTesting and the installed engine

| Tool | With an engine from the Launcher | Judgement |
|---|---|---|
| Automation tests through `-ExecCmds` | Work. AutomationTool starts the same tests with a 5.7 Launcher engine ([web](https://forums.unrealengine.com/t/uat-failing-to-export-report-when-run-from-powershell/2708361)) | Use |
| `UGauntletTestController` inside the game (`-gauntlet=<Name>`) | Should work without AutomationTool, because the class lives in a plugin inside the game (memory) | Good frame for the test director, but not necessary |
| `RunUAT.bat RunUnreal -test=UE.EditorAutomation` | Seen working with a 5.7 Launcher engine ([web](https://forums.unrealengine.com/t/uat-failing-to-export-report-when-run-from-powershell/2708361)) | No gain over `-ExecCmds` |
| `UE.TargetAutomation` | It needs the editor as coordinator ([web](https://forums.unrealengine.com/t/gauntlet-performance-testing-how-do-my-friend/2640088)) | Not proven with a Launcher engine |
| AutomatedPerfTesting | Its local reports fail when the engine path contains spaces, and the default path does ([web](https://forums.unrealengine.com/t/automatedperftest-fails-to-generate-local-reports-if-path-to-engine-contains-spaces/2682782)) | Do not use. Copy the idea |

- `UGauntletTestController` (header `GauntletTestController.h`) has `OnInit()`, `OnPreMapChange()`, `OnPostMapChange(UWorld*)`, `OnTick(float)`, `OnStateChange(FName, FName)`, `GetFirstPlayerController()`, `GetTimeInCurrentState()` and `EndTest(int32 ExitCode)`, "called to end testing and exit the app with provided code". ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/Gauntlet/UGauntletTestController)) The plugin lies in the folder for experimental plugins.
- Gauntlet itself needs "a network or locally cooked build". ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/gauntlet-automation-framework-overview-in-unreal-engine))
- AutomatedPerfTesting combines CSV captures, PerfReportTool and Insights traces, and it waits in seconds, not in frames. ([web, Epic staff](https://forums.unrealengine.com/t/automated-performance-testing-plugin/2690779)) Its controller class shows a good order of steps: `SetupTest`, `RunTest`, `TeardownTest`, `TryStartCSVProfiler(...)`, `TakeScreenshot(...)`, `EndTestSuccess()`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/AutomatedPerfTesting)) Epic staff say it is "designed/tested to be run with the 'Test' target". ([web, Epic staff](https://forums.unrealengine.com/t/run-automatedperftest-in-shipping/2715473))
- `zenlaunch.exe` was missing in the 5.7 Launcher engine, which broke BuildGraph steps that move cooked content; Epic staff added it to the list for 5.8. ([web, Epic staff](https://forums.unrealengine.com/t/zenlaunch-is-not-included-in-installed-engine-builds-from-the-epic-games-launcher/2731580))

### Our own test director

- A class derived from `UTickableWorldSubsystem` (header `Subsystems/WorldSubsystem.h`) is created for every world and ticks with it. `ShouldCreateSubsystem(UObject* Outer)` can return `false` when the flag `-Director=` is missing, so normal players never carry it. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UTickableWorldSubsystem)) ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UWorldSubsystem))
- `FCoreUObjectDelegates::PostLoadMapWithWorld` reports the loaded map. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/CoreUObject/FCoreUObjectDelegates))
- It ends the program with `FPlatformMisc::RequestExitWithStatus(bool Force, uint8 ReturnCode, const TCHAR* CallSite)`. ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FGenericPlatformMisc)) The code is a `uint8`, so only 0 to 255 are possible.

Exit codes for our runner:

| Code | Meaning |
|---|---|
| 0 | Everything done and good |
| 10 | Done, but a check failed |
| 11 | The world was not ready within the time limit |
| 12 | Wrong map or wrong argument |
| 124 | The runner stopped the program after its time limit |
| anything else | Crash. The result file is missing or incomplete |

Order of a run: read flags, check the map, `PrepareForMeasuring` or fixed time step, `FinishLoading`, wait for `IsWorldReady`, warm up, work, write `result.json.tmp`, rename it to `result.json`, end. The rename as last step guarantees that a complete file means a complete run.

## 12. Symptoms and causes

| Symptom | Probable cause | Answer |
|---|---|---|
| The default map is loaded, or a variable has no effect | A quoting error dropped or split the arguments | Use the launch script, check the command line and the map line in the log (2.4, 2.5) |
| The program never ends | `;Quit` is missing, or a dialog waits | `-unattended`, `;Quit`, time limit in the runner (4.4) |
| Exit code -1073741819 after a complete run | Crash while closing | Judge by the result file (4.6) |
| Error 887A0022, no window | The run started as a service or in session 0 | Scheduled task with logon type Interactive (3.2) |
| Shared graphics memory grows until the crash | Off-screen run without cap or GPU wait | `WaitForGpu` per frame, or `t.MaxFPS` in real time runs (3.1) |
| Objects are missing in the picture | Pipeline states or World Partition cells were not ready | Section 6; move the player to the camera |
| Noisy or blurred picture | `HighResShot` with 4 frames, too little warm-up, or a lower inner resolution because of DPI scaling | `RequestScreenshot` after 300 frames and the settings of 7.3 (6.4, 7.1) |
| The picture is smaller than 3840x2160 | `-ForceRes` is missing, or saved game settings changed the window | Section 7.3; do not call `ApplySettings` in test runs (9.2) |
| No picture file | A screenshot delegate is bound, or `bInShowUI` is true for a window that is not rendered | `r.ScreenshotDelegate=0`, no user interface in the picture (7.2) |
| Pictures get brighter or darker from shot to shot | Automatic exposure | Fixed exposure (7.3) |
| Exactly 30, 60 or 120 fps | V-sync, a cap, frame rate smoothing or a driver limit | Section 9.2 |
| All frame times are 16.67 ms | Fixed time step | Leave it out when measuring (section 8) |
| Very bad 1 % low in the first run only | Shaders, pipeline states and textures were still loading | Run the route once before recording (9.6) |
| The capture cannot be read | Binary capture with a `.csv` name | The script says so. Then look for the setting (9.3) |
| `DXGI_ERROR_DEVICE_HUNG` after hours | Driver time-out | Shorter runs; `TdrDelay` if the owner agrees (3.3) |

## 13. Open questions and the first tests on the PC

I found no reliable answer to these points. Each can be answered on the PC in a few minutes.

| No. | Question | Test |
|---|---|---|
| 1 | Do off-screen runs work while the screen is locked, or while all monitors are off? | Start the picture run through the scheduled task, lock the screen with Win+L, compare the pictures with an unlocked run |
| 2 | Is the off-screen memory leak UE-385224 fixed in 5.9? | Off-screen, no fixed step, `t.MaxFPS=0`, 10 minutes, write `UsedSystem` every 10 seconds |
| 3 | Is a 5.9 capture text or binary by default, and how do its last rows look? | `csvprofile frames=600`, then look at the first 16 bytes and the last 3 lines |
| 4 | Does `csv.UseLegacyFrameTime` still exist in 5.9? It is not in the variable reference | Enter the name in the console of a `-game` run and read the log |
| 5 | Which exit code does a failed automation test give? For an editor run in which no test matched, AutomationTool printed "No tests were executed! (TestFailure, ExitCode=-1)" ([web](https://forums.unrealengine.com/t/buildgraph-blueprint-functional-tests-and-horde/2674538)) | Run one test that fails on purpose |
| 6 | Which values does `Input.+action` take? | `Input.+action <Action> X=1.0` with `showdebug enhancedinput` in a picture |
| 7 | How many frames does our own map need until the picture stands still? | Pictures after 60, 120, 180, 300 and 600 frames |
| 8 | Does `ApplyNonResolutionSettings()` also set the `sg.*` quality levels from the saved file? | Set `sg.ShadowQuality 1` in the console, call the function, read the variable afterwards |

Not used on purpose: `-NullRHI` for pictures, `-TestExit`, `HighResShot` with default values, changing the resolution at runtime, Windows services, and Remote Desktop sessions that are disconnected.

## 14. Checked

An independent check on 2026-12-24. Every point below was opened again at its source, or a second source was found. "Confirmed" means that the source says what this file says. It does not mean that it ran on a PC.

**Confirmed**

- All flags of the table in 2.2 stand in the 5.9 argument reference, apart from those the table marks. `-WinX`, `-WinY`, `-csvGpuStats`, `-csvMetadata`, `-csvCompression` and `-DeterministicAudio` stand there too. Flags are not case-sensitive.
- The C++ signatures of 5.9, each on its own API page: `FScreenshotRequest::RequestScreenshot`, the five injection functions of `IEnhancedInputSubsystemInterface`, `FInputKeyEventArgs::CreateSimulated`, `ULocalPlayer::GetSubsystem`, `UGameViewportClient::SetIgnoreInput`, `OnScreenshotCaptured` and `OnHDRScreenshotCaptured`, `APlayerController::SetViewTarget`, `SubmitAndBlockUntilGPUIdle(const bool bDeleteResources)`, `FNullPlatformApplicationMisc::IsUsingNullApplication`, `RequestExitWithStatus(bool, uint8, const TCHAR*)`, `FApp::SetFixedDeltaTime(double)` and `SetUseFixedTimeStep(bool)`.
- `FCoreDelegates::OnEndFrame` and `FCoreUObjectDelegates::PostLoadMapWithWorld` are plain static members in 5.9, so `OnEndFrame.AddLambda(...)` without brackets is right.
- Every waiting function in 6.1 with its header. `NumPrecompilesRemaining()` covers the bundled cache and the precaching.
- `RHIGetMemoryStats(FRHIMemoryStats&)`, all named fields, `IsOverBudget()` and `IsValid()`.
- The test macros, the enum values of `EAutomationTestFlags` and `EAutomationState`, the fields of the two report structures, the log line `**** TEST COMPLETE. EXIT CODE: <n> ****`, and `RunTest ...;Quit`. `-TestExit` "is legacy and should not be used".
- The variable defaults: `r.HighResScreenshotDelay` 4, `r.TSR.History.SampleCount` 16 (8 to 32), `r.TSR.History.ScreenPercentage` 200, Lumen 10, 32, 32 and 64, `r.Streaming.PoolSize` 1000, `r.Streaming.FramesForFullUpdate` 5, Nanite 512 MB and 128 pages, `rhi.SyncInterval` 1, `r.DynamicRes.OperationMode` 0, `t.FPSChart.OpenFolderOnDump` 1, `r.EyeAdaptation.MethodOverride` 3 = manual, `Automation.CaptureLogEvents` true. No variable of a frame generation product is in the list.
- The leak UE-385224 with its details, the crash while closing (4 of 24 runs, and a second report on macOS in November 2026), the crash on a size change that was fixed for 5.6, and the 5.9 developer who renders with `-RenderOffscreen -Deterministic -fps=30`.
- Session 0, the logon type "Interactive" and the words "only in an existing interactive session" on Microsoft's pages.
- PowerShell 7.7.1 splits `-dpcvars=r.VSync=0` and `-abslog=$OUT\a.log` when they stand without quotes. The quoted forms arrive complete. (tested again) An unquoted comma before a word, as in `-csvCategories=A,B`, is even a syntax error that stops the whole script. (tested)

**Corrected**

- `PrepareForMeasuring` only stored the values and never applied them, so v-sync and a frame limit would have stayed on. It now calls `ApplyNonResolutionSettings()`, and the values should be read back (9.2).
- `FinishLoading` lacked `#include "MaterialShaderPrecompileMode.h"` (6.2). The file also did not say which modules its code needs; the list now stands in 6.2.
- Which `InputKey` function is out of date is settled: the one with `FInputKeyParams` (5.4).
- `csv.UseLegacyFrameTime` was given as a present cure. It is a 5.8 variable, and the 5.9 list does not contain it (9.3).
- `TexturePoolSize` is 0 without a limit, not -1 (10).
- `-seconds`, the flags of the packaged game and the rule "one context, one filter" had only the label "memory" and now have sources (2.2, 2.3, 4.1). The spelling rule of the JSON report is backed by Epic's sample (4.5).

**Nobody could confirm; test on the PC first**

- Off-screen rendering while the screen is locked or all monitors are off (3.2).
- Whether UE-385224 is fixed in 5.9. Epic's issue page refused my request, and the release notes of 5.9 do not mention it (3.1).
- The exit code of the editor after a failed test (4.6).
- Whether a 5.9 capture is text by default, and whether the header comes twice (9.3).
- Whether `ApplyNonResolutionSettings()` also resets the `sg.*` levels to the stored ones (9.2).
- The values that `Input.+action` takes (5.3).
- How the engine treats quotes that PowerShell's `&` puts around a whole argument (2.4). The launch script avoids the question.
- That `UnrealEditor-Cmd.exe` makes PowerShell wait and `UnrealEditor.exe` does not (2.1). The launch script waits for both.
- That `t.MaxFPS` has no effect with a fixed time step, and that `WaitForGpu` stops the leak (3.1).
