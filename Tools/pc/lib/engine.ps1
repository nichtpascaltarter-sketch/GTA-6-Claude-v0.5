# Unreal Engine and the compiler on this PC. Needs common.ps1 and process.ps1.
# What is known about 5.9's build tools and where it was read: docs/research/build.md

$EngineVersion = '5.9'

function Test-Engine {
    # Is this the folder of a complete engine of our version?
    param([string]$Root, [string]$Version = $EngineVersion)
    if (-not $Root) { return $false }
    $stamp = Join-Path $Root 'Engine\Build\Build.version'
    if (-not (Test-Path -LiteralPath $stamp)) { return $false }
    try { $v = Read-Json $stamp } catch { return $false }
    if ("$(Get-Prop $v 'MajorVersion').$(Get-Prop $v 'MinorVersion')" -ne $Version) { return $false }
    foreach ($f in 'Engine\Build\BatchFiles\Build.bat', 'Engine\Build\BatchFiles\RunUAT.bat', 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') {
        if (-not (Test-Path -LiteralPath (Join-Path $Root $f))) { return $false }
    }
    $true
}

function Find-Engine {
    # The engine's folder, or "". Asks the settings, both of Epic's launchers, the registry and the usual folders.
    param([string]$Explicit = '', [string]$Version = $EngineVersion)
    $c = New-Object Collections.ArrayList
    if ($Explicit) { [void]$c.Add($Explicit) }
    if ($env:UE_ROOT) { [void]$c.Add($env:UE_ROOT) }
    try {   # the launcher until 2026
        $dat = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
        foreach ($i in @(Get-Prop (Read-Json $dat) 'InstallationList' @())) { if ((Get-Prop $i 'AppName') -eq "UE_$Version") { [void]$c.Add((Get-Prop $i 'InstallLocation')) } }
    } catch { }
    try {   # the new launcher: one JSON object per line, the newest line of an id counts
        $live = @{}
        foreach ($line in (Read-Text (Join-Path $env:LOCALAPPDATA 'com.epicgames.eglv2\installations.jsonl')) -split "`r?`n") {
            try { $r = ConvertFrom-Json $line } catch { continue }
            $id = Get-Prop $r 'installationId'
            if (-not $id) { continue }
            if (Get-Prop $r 'deleted' $false) { $live.Remove("$id") } elseif (Get-Prop $r 'complete' $false) { $live["$id"] = Get-Prop $r 'dir' }
        }
        foreach ($d in $live.Values) { [void]$c.Add($d) }
    } catch { }
    foreach ($k in $Version, "$Version.standalone") {
        try { [void]$c.Add((Get-ItemProperty -LiteralPath "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$k").InstalledDirectory) } catch { }
    }
    try {
        $builds = Get-Item -LiteralPath 'HKCU:\Software\Epic Games\Unreal Engine\Builds'
        foreach ($n in $builds.GetValueNames()) { [void]$c.Add([string]$builds.GetValue($n)) }
    } catch { }
    foreach ($d in "$env:ProgramFiles\Epic Games", "$env:USERPROFILE\Epic Games", "$env:LOCALAPPDATA\Epic") { [void]$c.Add("$d\UE_$Version") }
    foreach ($drive in Get-PSDrive -PSProvider FileSystem) {
        foreach ($d in "Epic Games\UE_$Version", "Program Files\Epic Games\UE_$Version", "UE_$Version") { [void]$c.Add((Join-Path $drive.Root $d)) }
    }
    foreach ($r in $c) {
        if (-not $r) { continue }
        $r = "$r".Replace('/', '\').TrimEnd('\')
        if (Test-Engine $r $Version) { return $r }
    }
    ''
}

function Find-Compiler {
    # The MSVC toolset and the Windows SDK to build with. Unreal 5.9 wants toolset 14.50 and takes 14.44; 14.51 is not
    # supported and 14.52 made editors that crash at the start, so the toolset is always named, never left to chance.
    $r = [ordered]@{ toolset = ''; sdk = ''; toolsets = @(); sdks = @() }
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $found = @(& $vswhere -products '*' -prerelease -property installationPath | Where-Object { $_ })
        $r.toolsets = @(foreach ($p in $found) {
                Get-ChildItem -LiteralPath (Join-Path $p 'VC\Tools\MSVC') -Directory -ErrorAction SilentlyContinue |
                    Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'bin\Hostx64\x64\cl.exe') } | ForEach-Object { $_.Name }
            }) | Sort-Object { [version]$_ } -Unique
        $r.toolsets = @($r.toolsets)
    }
    foreach ($wanted in '14.50', '14.44') {
        $best = @($r.toolsets | Where-Object { $_ -like "$wanted.*" }) | Select-Object -Last 1
        if ($best) { $r.toolset = $best; break }
    }
    $kits = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\Include'
    if (Test-Path -LiteralPath $kits) {
        $r.sdks = @(Get-ChildItem -LiteralPath $kits -Directory | Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'um\Windows.h') } |
                ForEach-Object { $_.Name } | Sort-Object { [version]$_ })
        $r.sdk = @($r.sdks | Where-Object { $_ -like '10.0.26100.*' }) | Select-Object -Last 1
        if (-not $r.sdk) { $r.sdk = @($r.sdks | Where-Object { [version]$_ -ge [version]'10.0.22621.0' }) | Select-Object -Last 1 }
        if (-not $r.sdk) { $r.sdk = '' }
    }
    [pscustomobject]$r
}

function Write-BuildConfiguration {
    # This project's own settings for UnrealBuildTool. The build accelerator stays on this PC: without that it listens on the
    # network, and Windows' firewall opens a question nobody answers.
    param([Parameter(Mandatory)][string]$Root, [Parameter(Mandatory)]$Compiler)
    $platform = ''
    if ($Compiler.toolset) { $platform += "    <CompilerVersion>$($Compiler.toolset)</CompilerVersion>`n" }
    if ($Compiler.sdk) { $platform += "    <WindowsSdkVersion>$($Compiler.sdk)</WindowsSdkVersion>`n" }
    Write-Text (Join-Path $Root 'Saved\UnrealBuildTool\BuildConfiguration.xml') @"
<?xml version="1.0" encoding="utf-8" ?>
<Configuration xmlns="https://www.unrealengine.com/BuildConfiguration">
  <WindowsPlatform>
$platform  </WindowsPlatform>
  <UnrealBuildAccelerator>
    <Host>127.0.0.1</Host>
    <bDisableRemote>true</bDisableRemote>
  </UnrealBuildAccelerator>
</Configuration>
"@
}

function Get-OpenEditors {
    # Unreal programs of this engine or this project that run now, whoever started them. A game that somebody plays from
    # Builds\Latest does not count: it holds no file that building needs, and only the step publish waits for its end.
    param([Parameter(Mandatory)][string]$Root, [string]$Engine)
    @(Get-Process -Name 'UnrealEditor*', 'Borderline*', 'LiveCodingConsole' -ErrorAction SilentlyContinue | Where-Object {
            $p = $null
            try { $p = $_.Path } catch { }
            $p -and -not $p.StartsWith("$Root\Builds\Latest\", 'OrdinalIgnoreCase') -and
            (($Engine -and $p.StartsWith("$Engine\", 'OrdinalIgnoreCase')) -or $p.StartsWith("$Root\", 'OrdinalIgnoreCase'))
        })
}

function Wait-NoEditor {
    # Building needs all editors of this engine closed. Waits for them, never ends them: they may be the owner's.
    # Returns "" or what still runs.
    param([Parameter(Mandatory)][string]$Root, [string]$Engine, [int]$Seconds = 600)
    $clock = [Diagnostics.Stopwatch]::StartNew()
    while ($true) {
        $open = @(Get-OpenEditors $Root $Engine)
        if ($open.Count -eq 0) { return '' }
        if ($clock.Elapsed.TotalSeconds -ge $Seconds) { return (@($open | ForEach-Object { $_.ProcessName }) | Select-Object -Unique) -join ', ' }
        Start-Sleep -Seconds 5
    }
}

function Get-Project { param([Parameter(Mandatory)][string]$Root) Join-Path $Root 'Borderline.uproject' }

function Invoke-Build {
    # UnrealBuildTool for one target. Repeats once without the build accelerator when it stands still.
    # Returns ExitCode, TimedOut, Seconds, Meaning.
    param([Parameter(Mandatory)][string]$Root, [Parameter(Mandatory)][string]$Engine, [Parameter(Mandatory)][string]$Target,
        [string]$Configuration = 'Development', [Parameter(Mandatory)][string]$Log, [Parameter(Mandatory)][int]$Seconds)
    $a = $Target, 'Win64', $Configuration, "-Project=$(Get-Project $Root)", '-WaitMutex', '-NoHotReloadFromIDE', "-log=$([IO.Path]::ChangeExtension($Log, '.ubt.txt'))"
    $clock = [Diagnostics.Stopwatch]::StartNew()
    # A build that says nothing for 15 minutes hangs
    $quiet = @{ Size = -1L; Since = 0.0 }
    $watch = {
        param($t)
        $size = (Get-Item -LiteralPath $Log).Length
        if ($size -ne $quiet.Size) { $quiet.Size = $size; $quiet.Since = $t }
        ($t - $quiet.Since) -lt 900
    }.GetNewClosure()
    $bat = Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
    $r = Invoke-Batch -File $bat -Arguments $a -Log $Log -Seconds $Seconds -Directory $Root -Watch $watch
    $left = $Seconds - [int]$clock.Elapsed.TotalSeconds
    if ($r.TimedOut -and $left -gt 300) {
        Write-Note 'the build stood still: once more without the build accelerator'
        $quiet.Size = -1L; $quiet.Since = 0.0
        $r = Invoke-Batch -File $bat -Arguments ($a + '-NoUBA') -Log $Log -Seconds $left -Directory $Root -Watch $watch
    }
    $names = @{ 0 = 'succeeded'; 2 = 'up to date'; 3 = 'the build tool crashed'; 5 = 'engine modules would have to be rebuilt'; 6 = 'compile error'; 8 = 'error in a Target.cs or Build.cs'; 9 = 'invalid action graph'; 10 = 'another build runs' }
    $meaning = if ($r.TimedOut) { 'time is over' } elseif ($names.ContainsKey($r.ExitCode)) { $names[$r.ExitCode] } else { "code $($r.ExitCode)" }
    [pscustomobject]@{ ExitCode = $r.ExitCode; TimedOut = $r.TimedOut; Seconds = [math]::Round($clock.Elapsed.TotalSeconds, 1); Meaning = $meaning }
}

function Invoke-Batch {
    # A .bat file through cmd.exe. cmd reads its line by its own rules: /s with quotes around everything keeps the rest as is.
    param([Parameter(Mandatory)][string]$File, [string[]]$Arguments = @(), [Parameter(Mandatory)][string]$Log, [Parameter(Mandatory)][int]$Seconds,
        [string]$Directory = (Get-Location).Path, [hashtable]$Environment = @{}, [scriptblock]$Watch)
    foreach ($x in $Arguments) { if ($x -match '["%!^&|<>]|\\$') { throw "an argument cmd.exe would change: $x" } }
    $inner = (@("`"$File`"") + @($Arguments | ForEach-Object { if ($_ -match '\s') { "`"$_`"" } else { $_ } })) -join ' '
    # (Windows looks for programs in the current folder only without this variable, and some batch files count on it)
    $e = @{ NoDefaultCurrentDirectoryInExePath = $null }
    foreach ($k in $Environment.Keys) { $e[$k] = $Environment[$k] }
    Invoke-Program -Line "$(Join-CommandLine $env:ComSpec) /d /s /c `"$inner`"" -Log $Log -Seconds $Seconds -Directory $Directory -Environment $e -Watch $Watch
}
