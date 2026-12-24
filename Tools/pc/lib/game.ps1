# Running the editor and the game with nobody at the PC. Needs common.ps1, process.ps1 and engine.ps1.
# Why each flag is there and where that was read: docs/research/automation.md, sections 2, 7 and 9.

function Get-EditorProgram { param([Parameter(Mandatory)]$C) Join-Path $C.engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe' }
function ConvertTo-Slashes { param([Parameter(Mandatory)][string]$Path) $Path.Replace('\', '/') }

# What a log says when something is broken, whatever the exit code is
$BrokenLog = '(?i)(Fatal error[!:]|Assertion failed:|Ensure condition failed:|Unhandled Exception|=== Critical error|LogPython: Error|LogSavePackage: Error|LogMaterial: Error|LogShaderCompilers: Error|LogD3D12RHI: Error|Out of video memory|DXGI_ERROR_DEVICE_(REMOVED|HUNG))'

function Get-RunFolder {
    # Where a run of this step leaves its large files. They stay on this PC; the step copies out what the cloud side needs.
    param([Parameter(Mandatory)]$C, [Parameter(Mandatory)][string]$Name)
    $f = Join-Path $C.root ".pc\runs\$($C.job)\$(Split-Path -Leaf $C.out)\$Name"
    if (Test-Path -LiteralPath $f) { Remove-Item -LiteralPath $f -Recurse -Force }
    New-Folder $f
}

function Invoke-Python {
    # A script of ours without Unreal, with the engine's own Python. -I: nothing from this PC's other Pythons gets in.
    param([Parameter(Mandatory)]$C, [Parameter(Mandatory)][string]$Script, [string[]]$Arguments = @(), [Parameter(Mandatory)][string]$Log, [int]$Seconds = 300)
    $python = Get-ChildItem -LiteralPath (Join-Path $C.engine 'Engine\Binaries\ThirdParty\Python3') -Recurse -File -Filter 'python.exe' -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -match '[\\/]Win64[\\/]' -and $_.FullName -notmatch '[\\/](Lib|venv)[\\/]' } | Select-Object -First 1
    if (-not $python) { throw 'the engine''s Python was not found' }
    Invoke-Program -Program $python.FullName -Arguments (@('-I', '-B', '-X', 'utf8', (Join-Path $C.root $Script)) + $Arguments) -Log $Log -Seconds (Get-SecondsLeft $Seconds)
}

function Invoke-EditorWork {
    # Does pieces of work from Tools\content inside the editor, one start of the editor for all of them. -Work is a list of
    # @{ do = 'maps.build'; ... }. Returns Ok, Problem, Rows, Seconds. The proof is the result file that job.py writes.
    param([Parameter(Mandatory)]$C, [Parameter(Mandatory)][string]$Name, [Parameter(Mandatory)][object[]]$Work, [int]$Seconds = 7200)
    $tools = Join-Path $C.root 'Tools\content'
    $job = Join-Path $C.out "$Name.job.json"
    $made = Join-Path $C.out "$Name.result.json"
    $log = Join-Path $C.out "$Name.log"
    if (Test-Path -LiteralPath $made) { Remove-Item -LiteralPath $made }
    Write-Json $job ([ordered]@{ tools = (ConvertTo-Slashes $tools); result = (ConvertTo-Slashes $made); work = @($Work) })
    $a = (Get-Project $C.root), "-ExecutePythonScript=$(ConvertTo-Slashes (Join-Path $tools 'job.py'))", '-RenderOffScreen', '-d3d12', '-sm6',
        '-unattended', '-nosplash', '-nosound', '-NoLiveCoding', "-abslog=$log"
    $r = Invoke-Program -Program (Get-EditorProgram $C) -Arguments $a -Log (Join-Path $C.out "$Name.console.txt") -Seconds (Get-SecondsLeft $Seconds) `
        -Directory $C.root -Environment @{ BL_JOB = (ConvertTo-Slashes $job); PYTHONDONTWRITEBYTECODE = '1' }
    $x = [pscustomobject]@{ Ok = $false; Problem = ''; Rows = @(); Seconds = $r.Seconds }
    $broken = @(Get-LogProblems $log -Count 5 -Pattern $BrokenLog)
    $why = if ($broken.Count -gt 0) { ". The log says: $($broken[0])" } else { '' }
    if (-not (Test-Path -LiteralPath $made)) {
        $x.Problem = "the editor $(if ($r.TimedOut) { 'was stopped when the time was over' } else { "ended with code $($r.ExitCode)" }) without starting the work$why"
        return $x
    }
    $j = Read-Json $made
    $x.Rows = @(Get-Prop $j 'rows' @())
    $failed = @($x.Rows | Where-Object { -not $_.ok })
    if ($failed.Count -gt 0) { $x.Problem = "$($failed[0].do): $((@("$($failed[0].problem)" -split "`r?`n" | Where-Object { $_.Trim() }) | Select-Object -Last 1))" }
    elseif ("$(Get-Prop $j 'problem' '')") { $x.Problem = "$($j.problem)" }
    elseif ($j.state -ne 'done') { $x.Problem = "the editor $(if ($r.TimedOut) { 'was stopped when the time was over' } else { "ended with code $($r.ExitCode)" }) in the middle of the work$why" }
    elseif ($x.Rows.Count -ne @($Work).Count) { $x.Problem = "only $($x.Rows.Count) of $(@($Work).Count) pieces of work were done" }
    $x.Ok = -not $x.Problem -and [bool]$j.ok
    $x
}

function Invoke-Plan {
    # Lets the game play a test plan (Tests\plans\<Plan>.json) and waits until it ends. Off the screen the game's clock runs
    # in even steps, so two runs give the same pictures; with -Window it runs freely on the screen, for frame times.
    # Returns Ok, Problem, Result (what the test director wrote, or $null), Folder (its files), Seconds, Log.
    param([Parameter(Mandatory)]$C, [Parameter(Mandatory)][string]$Plan, [string]$Name = $Plan, [int]$Seconds = 3600, [switch]$Window,
        [int]$Width = 3840, [int]$Height = 2160, [double]$Scale = 66.7, [string[]]$Variables = @(), [string]$Game = '')
    $source = Join-Path $C.root "Tests\plans\$Plan.json"
    if (-not (Test-Path -LiteralPath $source)) { throw "there is no plan $Plan" }
    $map = (Read-Json $source).map
    $folder = Get-RunFolder $C $Name
    $log = Join-Path $C.out "$Name.log"
    $cvars = @('r.VSync=0', 'r.DynamicRes.OperationMode=0', "r.ScreenPercentage=$Scale", 'r.SecondaryScreenPercentage.GameViewport=100', 'r.ScreenshotDelegate=0')
    $a = @()
    if (-not $Game) { $a += (Get-Project $C.root), $map, '-game' } else { $a += $map }
    $a += '-d3d12', '-sm6', '-ForceRes', "-ResX=$Width", "-ResY=$Height", '-windowed', '-unattended', '-nosplash', '-nosound', '-NOSCREENMESSAGES', '-nohighdpi'
    if ($Window) { $a += '-WinX=0', '-WinY=0', '-novsync'; $cvars += 'rhi.SyncInterval=0', 't.MaxFPS=0' }
    else { $a += '-RenderOffscreen', '-UseFixedTimeStep', '-FPS=60', '-FixedSeed'; $cvars += 't.MaxFPS=30' }
    $a += "-dpcvars=$(($cvars + $Variables) -join ',')", "-BLPlan=$(ConvertTo-Slashes $source)", "-BLOut=$(ConvertTo-Slashes $folder)", "-abslog=$log"
    $program = if ($Game) { $Game } else { Get-EditorProgram $C }
    $r = Invoke-Program -Program $program -Arguments $a -Log (Join-Path $C.out "$Name.console.txt") -Seconds (Get-SecondsLeft $Seconds) -Directory $C.root

    $x = [pscustomobject]@{ Ok = $false; Problem = ''; Result = $null; Folder = $folder; Seconds = $r.Seconds; Log = $log }
    $broken = @(Get-LogProblems $log -Count 5 -Pattern $BrokenLog)
    $why = if ($broken.Count -gt 0) { ". The log says: $($broken[0])" } else { '' }
    $end = if ($r.TimedOut) { 'was stopped when the time was over' } else { "ended with code $($r.ExitCode)" }
    $file = Join-Path $folder 'result.json'
    if (-not (Test-Path -LiteralPath $file)) { $x.Problem = "the game $end before its test director started$why"; return $x }
    $x.Result = Read-Json $file
    Copy-Item -LiteralPath $file -Destination (Join-Path $C.out "$Name.json") -Force
    $failed = @($x.Result.steps | Where-Object { -not $_.ok })
    if ($x.Result.state -ne 'done') { $x.Problem = "the game $end at step $(@($x.Result.steps).Count + 1) of $($x.Result.planned)$why" }
    elseif ($x.Result.problem) { $x.Problem = "$($x.Result.problem)" }
    elseif ($failed.Count -gt 0) { $x.Problem = "$($failed.Count) of $($x.Result.planned) steps failed. First: $($failed[0].do) $($failed[0].name): $($failed[0].problem)" }
    elseif (-not $x.Result.ok) { $x.Problem = "the game gave up with code $($x.Result.code)" }
    elseif ($r.TimedOut) { $x.Problem = 'the game did not close after its plan' }
    elseif ($broken.Count -gt 0) { $x.Problem = "everything ran, but the log says: $($broken[0])" }
    $x.Ok = -not $x.Problem
    $x
}

function Copy-Pictures {
    # The pictures of a run as JPEG files for the evidence: at full size, hardly compressed. The PNG files stay on the PC.
    # Returns their names. A picture that is nearly empty is an error: a black one has only a few kilobytes.
    param([Parameter(Mandatory)]$C, [Parameter(Mandatory)]$Run, [int]$Width = 0, [int]$Height = 0)
    $names = New-Object Collections.ArrayList
    foreach ($s in @(Get-Prop $Run.Result 'steps' @())) {
        $name = Get-Prop $s.facts 'file' ''
        if ($s.do -ne 'shot' -or -not $name) { continue }
        $png = Join-Path $Run.Folder $name
        if ($Width -and ([int]$s.facts.width -ne $Width -or [int]$s.facts.height -ne $Height)) { throw "$name is $($s.facts.width) x $($s.facts.height), not $Width x $Height" }
        if ((Get-Item -LiteralPath $png).Length -lt 40KB) { throw "$name is empty" }
        $jpg = [IO.Path]::ChangeExtension($name, '.jpg')
        ConvertTo-Jpeg $png (Join-Path $C.out $jpg)
        [void]$names.Add($jpg)
    }
    @($names)
}

function ConvertTo-Jpeg {
    param([Parameter(Mandatory)][string]$Png, [Parameter(Mandatory)][string]$Jpg, [int]$Quality = 94)
    if ($env:OS -ne 'Windows_NT') { Copy-Item -LiteralPath $Png -Destination $Jpg; return }   # (the cloud side's tests)
    Add-Type -AssemblyName System.Drawing
    $picture = [Drawing.Image]::FromFile($Png)
    try {
        $codec = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }
        $set = New-Object Drawing.Imaging.EncoderParameters 1
        $set.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality), ([long]$Quality)
        # (what is transparent in the PNG would turn black)
        $flat = New-Object Drawing.Bitmap $picture.Width, $picture.Height, ([Drawing.Imaging.PixelFormat]::Format24bppRgb)
        try {
            $g = [Drawing.Graphics]::FromImage($flat)
            $g.CompositingMode = 'SourceCopy'
            $g.DrawImage($picture, 0, 0, $picture.Width, $picture.Height)
            $g.Dispose()
            $flat.Save($Jpg, $codec, $set)
        } finally { $flat.Dispose() }
    } finally { $picture.Dispose() }
}

function Wait-IdleCard {
    # Frame times count only while nothing else uses the graphics card. Returns "" or how busy it still is.
    param([int]$Seconds = 900, [int]$MostPercent = 8)
    $clock = [Diagnostics.Stopwatch]::StartNew()
    while ($true) {
        $sum = 0
        for ($i = 0; $i -lt 5; $i++) {
            $q = @(& nvidia-smi --query-gpu=utilization.gpu --format=csv,noheader,nounits 2>$null | Where-Object { "$_" -match '^\s*\d+' })
            if ($q.Count -eq 0) { return '' }   # (nothing to ask: the numbers are then taken as they are)
            $sum += [int]"$($q[0])".Trim()
            if ($i -lt 4) { Start-Sleep -Milliseconds 700 }
        }
        if ($sum / 5 -le $MostPercent) { return '' }
        if ($clock.Elapsed.TotalSeconds -ge $Seconds) { return "$([int]($sum / 5)) %" }
        Start-Sleep -Seconds 10
    }
}
