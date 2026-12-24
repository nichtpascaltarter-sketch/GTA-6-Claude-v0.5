# Compiles the editor's version of the game, which every other step needs. Options in the job, all of them optional:
#   "compile": { "game": true }     also the game itself, as the package holds it
param([Parameter(Mandatory)][string]$Context)
. (Join-Path $PSScriptRoot '..\lib\common.ps1')
. (Join-Path $PSScriptRoot '..\lib\process.ps1')
. (Join-Path $PSScriptRoot '..\lib\engine.ps1')
$c = Open-Step $Context
if (-not $c.engine) { Complete-Step $false 'Unreal Engine 5.9 was not found' }
$k = Find-Compiler
if (-not $k.toolset) { Complete-Step $false 'no C++ compiler that Unreal 5.9 supports was found' }
$open = Wait-NoEditor -Root $c.root -Engine $c.engine -Seconds (Get-SecondsLeft 1200)
if ($open) { Complete-Step $false "still open on the PC: $open. Building needs it closed." }
Write-BuildConfiguration -Root $c.root -Compiler $k

$facts = [ordered]@{ toolset = $k.toolset; windows_sdk = $k.sdk }
$targets = @('BorderlineEditor')
if (Get-Prop $c.options 'game' $false) { $targets += 'Borderline' }
foreach ($t in $targets) {
    $log = Join-Path $c.out "$t.log"
    $r = Invoke-Build -Root $c.root -Engine $c.engine -Target $t -Log $log -Seconds (Get-SecondsLeft)
    $facts["$t seconds"] = $r.Seconds
    $problems = @(Get-LogProblems $log)
    $product = if ($t -eq 'BorderlineEditor') { 'Binaries\Win64\UnrealEditor-Borderline.dll' } else { 'Binaries\Win64\Borderline.exe' }
    $there = Test-Path -LiteralPath (Join-Path $c.root $product)
    if ($r.ExitCode -notin 0, 2 -or $r.TimedOut -or -not $there) {
        Write-Text (Join-Path $c.out 'errors.txt') (($problems -join "`n") + "`n")
        $first = if ($problems.Count -gt 0) { $problems[0] } elseif (-not $there) { "$product is missing" } else { 'see the log' }
        Complete-Step $false "${t}: $($r.Meaning), $($problems.Count) problem lines. First: $first" $facts "$t.log", 'errors.txt'
    }
    $facts["$t warnings"] = @(Get-LogProblems $log -Count 1000 -Pattern '(?i)\bwarning [A-Z]+\d+').Count
}
Complete-Step $true "compiled $($targets -join ' and ') with $($k.toolset) in $([math]::Round($script:StepClock.Elapsed.TotalMinutes, 1)) minutes" $facts @($targets | ForEach-Object { "$_.log" })
