# Plays UnrealEditor-Cmd.exe and the packaged game in the tests. What it does wrong stands in fake.json in the folder that
# the environment variable BL_FAKE names: { "editor": "...", "game": "..." }, and nothing when all is well.
Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'
# (PowerShell would split -Key=C:\... at the colon: take the command line as it came)
$all = [Environment]::GetCommandLineArgs()
$a = @($all | Select-Object -Skip ([Array]::IndexOf($all, '-File') + 2))
function Arg { param([string]$Name) foreach ($x in $a) { if ($x -like "-$Name=*") { return $x.Substring($Name.Length + 2) } }; '' }
$fake = [IO.File]::ReadAllText((Join-Path $env:BL_FAKE 'fake.json')) | ConvertFrom-Json
function Get-Fault { param([string]$Of) $p = $fake.PSObject.Properties[$Of]; if ($p) { "$($p.Value)" } else { '' } }
$utf8 = New-Object Text.UTF8Encoding $false
$log = Arg 'abslog'
function Say { param([string]$Line) [IO.File]::AppendAllText($log, "[2026.12.24-18.00.00:000][  0]$Line`n", $utf8) }
function Save { param([string]$Path, $Value) [IO.File]::WriteAllText($Path, (ConvertTo-Json -InputObject $Value -Depth 12), $utf8) }
[void][IO.Directory]::CreateDirectory((Split-Path -Parent $log))
Say 'LogInit: Computer: SOMEPC'
Say "LogInit: Command Line: $($a -join ' ')"

if (Arg 'ExecutePythonScript') {
    # ---- the editor, doing a job of Tools\content
    $fault = Get-Fault 'editor'
    if (-not (Test-Path -LiteralPath (Arg 'ExecutePythonScript'))) { Say 'LogPython: Error: no such script'; exit 0 }
    if ($fault -eq 'silent') { Say 'LogPython: Error: SyntaxError: invalid syntax'; exit 0 }
    $job = [IO.File]::ReadAllText($env:BL_JOB) | ConvertFrom-Json
    $rows = @()
    foreach ($one in @($job.work)) {
        if ($fault -eq 'hang') { Save $job.result ([ordered]@{ state = 'running'; ok = $false; problem = ''; rows = $rows }); Start-Sleep -Seconds 300 }
        if ($fault -eq 'crash') { Save $job.result ([ordered]@{ state = 'running'; ok = $false; problem = ''; rows = $rows }); Say 'LogWindows: Error: === Critical error: ==='; exit 3 }
        if ($one.do -like 'probe.*') {
            $bad = $fault -eq 'no nanite' -and $one.do -eq 'probe.mesh_import'
            $rows += [ordered]@{ do = $one.do; ok = -not $bad; problem = $(if ($bad) { "Traceback`nRuntimeError: the mesh arrived incomplete" } else { '' }); facts = [ordered]@{ asked = 1 }; seconds = 1 }
            continue
        }
        $data = [IO.File]::ReadAllText($one.data) | ConvertFrom-Json
        $name = Split-Path -Leaf $data.map
        if ($fault -eq 'fails') { $rows += [ordered]@{ do = $one.do; ok = $false; problem = "Traceback (most recent call last):`n  File maps.py, line 5`nRuntimeError: the wall fell over"; facts = @{}; seconds = 1 }; continue }
        $maps = Join-Path (Split-Path -Parent $a[0]) 'Content\Maps'
        [void][IO.Directory]::CreateDirectory($maps)
        [IO.File]::WriteAllText((Join-Path $maps "$name.umap"), 'a map', $utf8)
        $rows += [ordered]@{ do = $one.do; ok = $true; problem = ''; facts = [ordered]@{ map = $data.map; things = @($data.things).Count }; seconds = 1 }
    }
    Save $job.result ([ordered]@{ state = 'done'; ok = ($fault -notin 'fails', 'no nanite'); problem = ''; engine = '5.9.0'; seconds = 2; rows = $rows })
    exit $(if ($fault -eq 'fails') { 1 } else { 0 })
}

# ---- the game, playing a test plan
$fault = Get-Fault 'game'
$plan = [IO.File]::ReadAllText((Arg 'BLPlan')) | ConvertFrom-Json
$out = Arg 'BLOut'
$width = [int](Arg 'ResX'); $height = [int](Arg 'ResY')
$cvars = @{}
foreach ($v in (Arg 'dpcvars').Split(',')) { $k, $x = $v.Split('='); $cvars[$k] = $x }
$packaged = $a -notcontains '-game'
if ($fault -eq 'no director') { Say 'LogInit: Error: nothing works'; exit 1 }
if ($packaged -eq (@($a) -like '*.uproject').Count) { Say 'the project belongs to the editor program, not to the packaged game'; exit 1 }

$leaves = New-Object Collections.ArrayList
function Add-Steps { param($Steps) foreach ($s in @($Steps)) { if ($s.do -eq 'repeat') { for ($i = 0; $i -lt $s.times; $i++) { Add-Steps $s.steps } } else { [void]$leaves.Add($s) } } }
Add-Steps $plan.steps
$rows = New-Object Collections.ArrayList
$result = [ordered]@{ state = 'running'; code = -1; ok = $false; problem = ''; about = $plan.about; map = $plan.map; offscreen = ($a -contains '-RenderOffscreen'); frames = 0; seconds = 1; planned = $leaves.Count; steps = @() }
function Report { param([string]$State, [int]$Code, [string]$Problem = '') $result.state = $State; $result.code = $Code; $result.ok = $Code -eq 0; $result.problem = $Problem; $result.steps = @($rows); $result.frames = $rows.Count * 60; Save (Join-Path $out 'result.json') $result }

function Save-Picture {
    param([string]$Path)
    if ($env:OS -ne 'Windows_NT') { $b = New-Object byte[] $(if ($fault -eq 'black') { 24000 } else { 90000 }); (New-Object Random 5).NextBytes($b); [IO.File]::WriteAllBytes($Path, $b); return }
    Add-Type -AssemblyName System.Drawing
    $p = New-Object Drawing.Bitmap $width, $height, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
    if ($fault -ne 'black') {
        # noise, half transparent as some of Unreal's pictures are
        $all = $p.LockBits((New-Object Drawing.Rectangle 0, 0, $width, $height), 'WriteOnly', $p.PixelFormat)
        $b = New-Object byte[] ($all.Stride * $height); (New-Object Random 5).NextBytes($b)
        [Runtime.InteropServices.Marshal]::Copy($b, 0, $all.Scan0, $b.Length); $p.UnlockBits($all)
    }
    $p.Save($Path, [Drawing.Imaging.ImageFormat]::Png); $p.Dispose()
}

Report 'starting' -1
if ($fault -eq 'wrong map') { Report 'done' 12 "the game started /Engine/Maps/Entry, the plan is for $($plan.map)"; exit 12 }
$rounds = 0
foreach ($s in $leaves) {
    if ($rows.Count -eq 2) {
        if ($fault -eq 'crash') { Report 'running' -1; Say 'LogWindows: Error: Fatal error!'; exit 3 }
        if ($fault -eq 'hang') { Report 'running' -1; Start-Sleep -Seconds 300 }
    }
    $f = [ordered]@{}
    if ($s.do -eq 'shot') {
        Save-Picture (Join-Path $out "$($s.name).png")
        $f.file = "$($s.name).png"; $f.bytes = (Get-Item -LiteralPath (Join-Path $out $f.file)).Length; $f.width = $width; $f.height = $height
        if ($fault -eq 'small') { $f.width = 1280; $f.height = 720 }
    }
    if ($s.PSObject.Properties['record']) {
        $rounds++
        $fps = @(61.5, 48.25, 55.75)[($rounds - 1) % 3]
        $table = "frames-$rounds-$($s.record).csv"
        [IO.File]::WriteAllText((Join-Path $out $table), "frame_ms`n16.6`n", $utf8)
        $f.record = $s.record; $f.frames_file = $table; $f.frames = 5000; $f.video_memory_mb = 20480 + $rounds; $f.shared_memory_mb = 100
        $f.fps = $fps; $f.low_1_fps = $fps - 10; $f.median_ms = 17.5; $f.p99_ms = 22.5; $f.longest_ms = 30; $f.hitches = 1; $f.card_limited = 0.9; $f.trusted = $true; $f.recorded_seconds = 100
        $f.in_force = [ordered]@{ 'r.VSync' = $(if ($fault -eq 'vsync') { '1' } else { '0' }); 't.MaxFPS' = $cvars['t.MaxFPS']; 'r.DynamicRes.OperationMode' = '0'; 'r.ScreenPercentage' = $(if ($fault -eq 'scale') { '100' } else { $cvars['r.ScreenPercentage'] }) }
    }
    $bad = $fault -eq 'step fails' -and $rows.Count -eq 3
    [void]$rows.Add([ordered]@{ do = $s.do; name = "$(if ($s.PSObject.Properties['name']) { $s.name })"; ok = -not $bad; problem = $(if ($bad) { 'north is 9.1, not between 7 and 7.6' } else { '' }); seconds = 0.5; facts = $f })
}
if ($fault -eq 'ensure') { Say 'LogOutputDevice: Error: Ensure condition failed: Light != nullptr' }
Say 'LogBorderline: Display: Director: over'
$code = if (@($rows | Where-Object { -not $_.ok }).Count -gt 0) { 10 } else { 0 }
Report 'done' $code
exit $(if ($fault -eq 'late crash') { 5 } else { $code })
