# Makes the maps and materials under Content\ from the repository (Tools\world, Tools\content): only what is out of date.
# Options, all of them optional:  "content": { "maps": ["Lab"], "force": true }
param([Parameter(Mandatory)][string]$Context)
. (Join-Path $PSScriptRoot '..\lib\common.ps1')
. (Join-Path $PSScriptRoot '..\lib\process.ps1')
. (Join-Path $PSScriptRoot '..\lib\engine.ps1')
. (Join-Path $PSScriptRoot '..\lib\game.ps1')
$c = Open-Step $Context
if (-not $c.engine) { Complete-Step $false 'Unreal Engine 5.9 was not found' }
if (-not (Test-Path -LiteralPath (Join-Path $c.root 'Binaries\Win64\UnrealEditor-Borderline.dll'))) { Complete-Step $false 'the editor''s version of the game is missing: the step compile makes it' }
$full = Test-FreeSpace $c
if ($full) { Complete-Step $false $full }
$open = Wait-NoEditor -Root $c.root -Engine $c.engine -Seconds (Get-SecondsLeft 1200)
if ($open) { Complete-Step $false "still open on the PC: $open. Two editors would write the same files." }

$v = Read-Json (Join-Path $c.engine 'Engine\Build\Build.version')
$a = '--project', $c.root, '--out', $c.out
$more = @('--engine', "$($v.MajorVersion).$($v.MinorVersion).$($v.PatchVersion)")
$maps = @(Get-Prop $c.options 'maps' @())
if ($maps.Count -gt 0) { $more += '--maps', ($maps -join ',') }
if (Get-Prop $c.options 'force' $false) { $more += '--force' }
$log = Join-Path $c.out 'prepare.txt'
$r = Invoke-Python $c 'Tools\content\build.py' (@('prepare') + $a + $more) $log
if ($r.ExitCode -ne 0) { Complete-Step $false "preparing failed: $((@((Read-Text $log) -split "`r?`n" | Where-Object { $_.Trim() }) | Select-Object -Last 1))" @{} 'prepare.txt' }
$work = @((Read-Json (Join-Path $c.out 'work.json')).work)
if ($work.Count -eq 0) { Complete-Step $true 'everything is up to date' @{} 'prepare.txt' }

$e = Invoke-EditorWork $c 'editor' $work
$facts = [ordered]@{ editor_seconds = $e.Seconds }
foreach ($row in $e.Rows) { if ($row.ok -and (Get-Prop $row.facts 'map')) { $facts["$(Split-Path -Leaf $row.facts.map)"] = $row.facts } }
if (-not $e.Ok) { Complete-Step $false $e.Problem $facts 'editor.result.json', 'editor.log' }
$r = Invoke-Python $c 'Tools\content\build.py' (@('finish') + $a) $log
if ($r.ExitCode -ne 0) { Complete-Step $false "the editor said it was done, but: $((@((Read-Text $log) -split "`r?`n" | Where-Object { $_.Trim() }) | Select-Object -Last 1))" $facts 'prepare.txt' }
Complete-Step $true "made $((@($work | ForEach-Object { [IO.Path]::GetFileNameWithoutExtension($_.data) })) -join ', ') in $([math]::Round($e.Seconds / 60, 1)) minutes" $facts 'editor.result.json'
