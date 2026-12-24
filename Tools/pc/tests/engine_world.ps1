# A PC with a fake engine for the tests of the steps. What the programs do is in the folder fake\, one script for each.

function New-FakeProgram {
    # A program or batch file that is played by a script of the folder fake\
    param([string]$Path, [string]$Script)
    [void](New-Folder (Split-Path -Parent $Path))
    Copy-Item -LiteralPath (Join-Path $PcFolder "tests\fake\$Script.ps1") -Destination "$Path.ps1"
    if ($Path -like '*.bat') { Write-Text $Path "@powershell.exe -NoProfile -ExecutionPolicy Bypass -File `"%~f0.ps1`" %*`r`n@exit /b %ERRORLEVEL%`r`n" }
    else { Copy-Item -LiteralPath (Join-Path $env:BL_FAKE 'program') -Destination $Path }
}

function New-EngineWorld {
    # The PC's project folder and an engine beside it. Sets the environment of this process for the programs it starts.
    param([string]$Dir)
    $w = [pscustomobject]@{ pc = (Join-Path $Dir 'pc'); engine = (Join-Path $Dir 'UE_5.9'); fake = (New-Folder (Join-Path $Dir 'fake')); local = (New-Folder (Join-Path $Dir 'local')); runs = 0; commit = ('ab' * 20) }
    $env:BL_FAKE = $w.fake
    # the one program that all fake programs are copies of: it hands its command line to the script next to it
    $program = Join-Path $w.fake 'program'
    if ($OnWindows) {
        Add-Type -OutputType ConsoleApplication -OutputAssembly "$program.exe" -TypeDefinition @'
using System;
using System.Diagnostics;
static class Program
{
    static int Main()
    {
        string line = Environment.CommandLine;
        int end = line[0] == '"' ? line.IndexOf('"', 1) + 1 : line.IndexOf(' ');
        string rest = end > 0 && end < line.Length ? line.Substring(end).Trim() : "";
        string me = Process.GetCurrentProcess().MainModule.FileName;
        var start = new ProcessStartInfo("powershell.exe", "-NoProfile -ExecutionPolicy Bypass -File \"" + me + ".ps1\" " + rest);
        start.UseShellExecute = false;
        using (var p = Process.Start(start)) { p.WaitForExit(); return p.ExitCode; }
    }
}
'@
        Move-Item -LiteralPath "$program.exe" -Destination $program
    } else {
        Write-Text $program "#!/bin/sh`nexec '$Shell' -NoProfile -File `"`$0.ps1`" `"`$@`"`n"
        & chmod +x $program
    }
    Copy-Item -LiteralPath (Join-Path $PcFolder 'tests\fake\unreal.ps1') -Destination $w.fake
    Set-Fake $w @{}

    $e = Join-Path $w.engine 'Engine'
    Write-Json (Join-Path $e 'Build\Build.version') ([ordered]@{ MajorVersion = 5; MinorVersion = 9; PatchVersion = 0; Changelist = 1234 })
    Write-Text (Join-Path $e 'Source\Runtime\Core\Public\CoreMinimal.h') '// a header'
    Write-Text (Join-Path $e 'Plugins\Experimental\Water\Water.uplugin') '{ "IsExperimentalVersion": true, "EnabledByDefault": false, "Category": "Rendering" }'
    New-FakeProgram (Join-Path $e 'Build\BatchFiles\Build.bat') 'build'
    New-FakeProgram (Join-Path $e 'Build\BatchFiles\RunUAT.bat') 'uat'
    New-FakeProgram (Join-Path $e 'Binaries\Win64\UnrealEditor-Cmd.exe') 'unreal'
    New-FakeProgram (Join-Path $e 'Binaries\ThirdParty\Python3\3.13\Win64\python.exe') 'python'
    $bin = Join-Path $w.fake 'bin'
    New-FakeProgram (Join-Path $bin $(if ($OnWindows) { 'nvidia-smi.exe' } else { 'nvidia-smi' })) 'smi'
    $programs = Join-Path $w.fake 'programs'
    New-FakeProgram (Join-Path $programs 'Microsoft Visual Studio\Installer\vswhere.exe') 'vswhere'
    Write-Text (Join-Path $w.fake 'VS\VC\Tools\MSVC\14.50.35717\bin\Hostx64\x64\cl.exe') 'a compiler'
    Write-Text (Join-Path $programs 'Windows Kits\10\Include\10.0.26100.0\um\Windows.h') '// a header'
    $w | Add-Member environment @{ BL_FAKE = $w.fake; LOCALAPPDATA = $w.local; 'ProgramFiles(x86)' = $programs; PATH = $bin + [IO.Path]::PathSeparator + $env:PATH }
    Add-Project $w.pc
    Write-Json (Join-Path $w.pc '.pc\settings.json') ([ordered]@{ engine = $w.engine; least_free_gb = 0 })
    $w
}

function Add-Project {
    # What the steps need of the repository, without git
    param([string]$To)
    $from = Split-Path -Parent (Split-Path -Parent $PcFolder)
    foreach ($d in 'Tools', 'Tests', 'Config') { [void](New-Folder $To); Copy-Item -LiteralPath (Join-Path $from $d) -Destination $To -Recurse -Force }
    Copy-Item -LiteralPath (Join-Path $from 'Borderline.uproject') -Destination $To
}

function Set-Fake { param($World, [hashtable]$What) Write-Json (Join-Path $World.fake 'fake.json') $What }

function Invoke-Step {
    # One step without the job runner. Returns what it reported, and out, exit and said (everything it wrote).
    param($World, [string]$Step, $Options = @{}, [int]$Seconds = 300, [string]$Engine = $World.engine)
    $World.runs++
    $out = New-Folder (Join-Path $World.pc ".pc\jobs\test\$($World.runs)-$Step")
    $context = Join-Path $World.pc ".pc\context\test-$($World.runs).json"
    Write-Json $context ([ordered]@{ root = $World.pc; job = 'test'; step = $Step; out = $out; options = $Options; seconds = $Seconds; commit = $World.commit; engine = $Engine; settings = (Join-Path $World.pc '.pc\settings.json') })
    $log = Join-Path $out 'step.log'
    $r = Invoke-Program -Program $Shell -Arguments '-NoProfile', '-NonInteractive', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $World.pc "Tools\pc\steps\$Step.ps1"), '-Context', $context `
        -Log $log -Seconds ($Seconds + 60) -Directory $World.pc -Environment $World.environment
    $said = Join-Path $out 'step.json'
    $j = if (Test-Path -LiteralPath $said) { Read-Json $said } else { [pscustomobject]@{ ok = $false; summary = "no result: $(Read-Text $log)"; facts = $null; files = @() } }
    $j | Add-Member -NotePropertyMembers @{ out = $out; exit = $r.ExitCode; said = (Read-Text $log); seconds = $r.Seconds }
    $j
}

function Expect-Step {
    # The step ended as wanted and said so in these words
    param($Result, [bool]$Ok, [string]$Words)
    Expect ($Result.ok -eq $Ok -and $Result.exit -eq $(if ($Ok) { 0 } else { 1 }) -and $Result.summary -match $Words) "ok = $Ok and '$Words', not ok = $($Result.ok), exit $($Result.exit): $($Result.summary)"
}
