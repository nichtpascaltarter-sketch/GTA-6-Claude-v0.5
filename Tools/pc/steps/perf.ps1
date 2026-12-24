# Measures frame times and video memory while the game plays a plan on the screen. Each recording is made several times in
# one run (Tests\plans\perf.json), and the one with the middle frame rate counts. Options, all of them optional:
#   "perf": { "plan": "perf", "width": 3840, "height": 2160, "scales": [50, 66.7, 100], "packaged": true }
# scales: the game renders at that many percent of the width and the height, one run for each. packaged: measure the game that
# the step package made, or fail; without it the package is taken when it is of this commit, and else the slower editor program.
param([Parameter(Mandatory)][string]$Context)
. (Join-Path $PSScriptRoot '..\lib\common.ps1')
. (Join-Path $PSScriptRoot '..\lib\process.ps1')
. (Join-Path $PSScriptRoot '..\lib\engine.ps1')
. (Join-Path $PSScriptRoot '..\lib\game.ps1')
$c = Open-Step $Context
if (-not $c.engine) { Complete-Step $false 'Unreal Engine 5.9 was not found' }
$plan = Get-Prop $c.options 'plan' 'perf'
$width = Get-Prop $c.options 'width' 3840
$height = Get-Prop $c.options 'height' 2160
$scales = @(Get-Prop $c.options 'scales' @(66.7))

$game = ''
$work = Join-Path $c.root 'Builds\Work\Development'
if ((Test-Path -LiteralPath (Join-Path $work 'package.json')) -and (Read-Json (Join-Path $work 'package.json')).commit -eq $c.commit) { $game = Join-Path $work 'Windows\Borderline\Binaries\Win64\Borderline.exe' }
if (-not $game -and (Get-Prop $c.options 'packaged' $false)) { Complete-Step $false 'there is no package of this commit: the step package makes one' }
$facts = [ordered]@{ program = $(if ($game) { 'packaged game' } else { 'editor program with -game, slower than the packaged game' }); size = "$width x $height" }

# A dark or locked screen can change how Windows shows a window, and with it the numbers
Set-KeepAwake $true -Screen
if (Get-Process -Name 'LogonUI' -ErrorAction SilentlyContinue) { $facts.screen = 'locked: compare with a run on an open screen' }
$busy = Wait-IdleCard -Seconds (Get-SecondsLeft 900)
if ($busy) { Complete-Step $false "the graphics card is busy with something else ($busy): frame times would mean nothing" $facts }

$files = @()
$said = @()
foreach ($scale in $scales) {
    $name = "$plan-$("$scale".Replace('.', '_'))"
    $run = Invoke-Plan $c $plan -Name $name -Window -Width $width -Height $height -Scale $scale -Game $game
    $files += "$name.log"
    if ($run.Result) { $files += "$name.json" }
    if (-not $run.Ok) { Complete-Step $false "at $scale %: $($run.Problem)" $facts $files }
    $recorded = @($run.Result.steps | Where-Object { Get-Prop $_.facts 'record' } | ForEach-Object { $_.facts })
    if ($recorded.Count -eq 0) { Complete-Step $false "the plan $plan records nothing" $facts $files }
    foreach ($group in $recorded | Group-Object record) {
        $rounds = @($group.Group | Sort-Object { [double]$_.fps })
        foreach ($r in $rounds) {
            $held = @(foreach ($v in 'r.VSync', 't.MaxFPS', 'r.DynamicRes.OperationMode') { if ([double](Get-Prop $r.in_force $v 0) -ne 0) { "$v is $($r.in_force.$v)" } })
            if ($held.Count -gt 0) { Complete-Step $false "at $scale % something held the frame rate back: $($held -join ', ')" $facts $files }
            if ([math]::Abs([double](Get-Prop $r.in_force 'r.ScreenPercentage' $scale) - $scale) -gt 0.1) { Complete-Step $false "it ran at $($r.in_force.'r.ScreenPercentage') % instead of $scale %" $facts $files }
        }
        $middle = $rounds[[int][math]::Floor(($rounds.Count - 1) / 2)]
        $row = [ordered]@{ rounds = $rounds.Count; seconds = $middle.recorded_seconds; fps = $middle.fps; low_1_fps = $middle.low_1_fps; median_ms = $middle.median_ms; p99_ms = $middle.p99_ms
            longest_ms = $middle.longest_ms; hitches = $middle.hitches; card_limited = $middle.card_limited; trusted = $middle.trusted
            fps_of_all_rounds = @($rounds | ForEach-Object { $_.fps }); video_memory_gb = [math]::Round((@($rounds | ForEach-Object { [double]$_.video_memory_mb }) | Measure-Object -Maximum).Maximum / 1024, 2) }
        $facts["$($group.Name) at $scale %"] = $row
        $said += "$($group.Name) at $scale %: $([math]::Round($middle.fps, 1)) fps, 1 % low $([math]::Round($middle.low_1_fps, 1)), $($row.video_memory_gb) GB"
        $table = $name + '-' + $middle.frames_file
        Copy-Item -LiteralPath (Join-Path $run.Folder $middle.frames_file) -Destination (Join-Path $c.out $table)
        $files += $table
    }
}
Complete-Step $true ($said -join '; ') $facts $files
