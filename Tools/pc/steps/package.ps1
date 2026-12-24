# Packages the game as a program of its own and starts that once with a test plan. The result stays in Builds\Work\<configuration>
# until the step publish takes it. Options, all of them optional:
#   "package": { "configuration": "Shipping", "plan": "map", "width": 1920, "height": 1080 }
param([Parameter(Mandatory)][string]$Context)
. (Join-Path $PSScriptRoot '..\lib\common.ps1')
. (Join-Path $PSScriptRoot '..\lib\process.ps1')
. (Join-Path $PSScriptRoot '..\lib\engine.ps1')
. (Join-Path $PSScriptRoot '..\lib\game.ps1')
$c = Open-Step $Context
if (-not $c.engine) { Complete-Step $false 'Unreal Engine 5.9 was not found' }
$configuration = Get-Prop $c.options 'configuration' 'Development'
if ($configuration -notin 'Development', 'Shipping') { Complete-Step $false "no such configuration: $configuration" }
$k = Find-Compiler
if (-not $k.toolset) { Complete-Step $false 'no C++ compiler that Unreal 5.9 supports was found' }
if (-not (Test-Path -LiteralPath (Join-Path $c.root 'Binaries\Win64\UnrealEditor-Borderline.dll'))) { Complete-Step $false 'the editor''s version of the game is missing: the step compile makes it' }
$full = Test-FreeSpace $c
if ($full) { Complete-Step $false $full }
$open = Wait-NoEditor -Root $c.root -Engine $c.engine -Seconds (Get-SecondsLeft 1200)
if ($open) { Complete-Step $false "still open on the PC: $open. Packaging needs it closed." }
Write-BuildConfiguration -Root $c.root -Compiler $k

# ---- package
$to = Join-Path $c.root "Builds\Work\$configuration"
if (Test-Path -LiteralPath $to) { Remove-Item -LiteralPath $to -Recurse -Force }
[void](New-Folder $to)
$log = Join-Path $c.out 'package.log'
$a = 'BuildCookRun', "-project=$(Get-Project $c.root)", '-target=Borderline', '-platform=Win64', "-clientconfig=$configuration", '-installed', '-noP4',
    '-utf8output', '-unattended', '-nocompile', '-nocompileuat', '-nocompileeditor', '-skipbuildeditor', '-build', '-cook', '-stage', '-pak', '-iostore',
    '-compressed', '-package', '-archive', "-archivedirectory=$to", "-unrealexe=$(Get-EditorProgram $c)"
if ($configuration -eq 'Shipping') { $a += '-prereqs', '-nodebuginfo' }
$r = Invoke-Batch -File (Join-Path $c.engine 'Engine\Build\BatchFiles\RunUAT.bat') -Arguments $a -Log $log -Seconds (Get-SecondsLeft) -Directory $c.root
$facts = [ordered]@{ configuration = $configuration; seconds = $r.Seconds }
$problems = @(Get-LogProblems $log)
if ($r.ExitCode -ne 0 -or $r.TimedOut) {
    $first = if ($problems.Count -gt 0) { $problems[0] } else { 'see the log' }
    Complete-Step $false "packaging $(if ($r.TimedOut) { 'did not finish in time' } else { "ended with code $($r.ExitCode)" }), $($problems.Count) problem lines. First: $first" $facts 'package.log'
}
$folder = Join-Path $to 'Windows'
$real = Join-Path $folder $(if ($configuration -eq 'Shipping') { 'Borderline\Binaries\Win64\Borderline-Win64-Shipping.exe' } else { 'Borderline\Binaries\Win64\Borderline.exe' })
foreach ($f in (Join-Path $folder 'Borderline.exe'), $real) { if (-not (Test-Path -LiteralPath $f)) { Complete-Step $false "packaging said it was done, but $($f.Substring($folder.Length + 1)) is missing" $facts 'package.log' } }
$files = @(Get-ChildItem -LiteralPath $folder -Recurse -File)
if (@($files | Where-Object { $_.Extension -eq '.ucas' }).Count -eq 0) { Complete-Step $false 'the package has no content in it' $facts 'package.log' }
$facts.files = $files.Count
$facts.gigabytes = [math]::Round(($files | Measure-Object -Property Length -Sum).Sum / 1GB, 2)

# ---- does it start on its own?
$plan = Get-Prop $c.options 'plan' 'map'
$width = Get-Prop $c.options 'width' 1920
$height = Get-Prop $c.options 'height' 1080
$run = Invoke-Plan $c $plan -Name 'packaged' -Width $width -Height $height -Game $real
$facts.start_seconds = $run.Seconds
$names = @('package.log')
if ($run.Result) { $names += 'packaged.json'; $names += @(Copy-Pictures $c $run $width $height) }
if (-not $run.Ok) { Complete-Step $false "packaged, but it does not run: $($run.Problem)" $facts $names }
Write-Json (Join-Path $to 'package.json') ([ordered]@{ commit = $c.commit; configuration = $configuration; made = (Get-UtcNow); tested_with = $plan })
Complete-Step $true "Borderline.exe ($configuration), $($facts.gigabytes) GB, packaged in $([math]::Round($r.Seconds / 60, 1)) minutes, starts and plays the plan $plan" $facts $names
