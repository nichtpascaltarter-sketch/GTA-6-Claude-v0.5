# Asks the engine on this PC what the documentation leaves open (Tools\content\probe.py). Options, all of them optional:
#   "probe": { "ask": ["names", "mesh_import"], "names": ["StaticMesh.has_valid_nanite_data"], "variables": ["r.Substrate"],
#              "nodes": ["Surface Sampler"], "files": ["Source\\Runtime\\RHI\\Public\\RHIStats.h"] }
# files: are these there, under the engine's folder Engine? Only answers go to the evidence, no text of Epic's.
param([Parameter(Mandatory)][string]$Context)
. (Join-Path $PSScriptRoot '..\lib\common.ps1')
. (Join-Path $PSScriptRoot '..\lib\process.ps1')
. (Join-Path $PSScriptRoot '..\lib\engine.ps1')
. (Join-Path $PSScriptRoot '..\lib\game.ps1')
$c = Open-Step $Context
if (-not $c.engine) { Complete-Step $false 'Unreal Engine 5.9 was not found' }
if (-not (Test-Path -LiteralPath (Join-Path $c.root 'Binaries\Win64\UnrealEditor-Borderline.dll'))) { Complete-Step $false 'the editor''s version of the game is missing: the step compile makes it' }
$open = Wait-NoEditor -Root $c.root -Engine $c.engine -Seconds (Get-SecondsLeft 1200)
if ($open) { Complete-Step $false "still open on the PC: $open" }

$facts = [ordered]@{}
$files = [ordered]@{}
foreach ($f in @(Get-Prop $c.options 'files' @())) { $files[$f] = Test-Path -LiteralPath (Join-Path (Join-Path $c.engine 'Engine') $f) }
if ($files.Count -gt 0) { $facts.files = $files }

$folder = ConvertTo-Slashes (Get-RunFolder $c 'probe')
$variables = @(Get-Prop $c.options 'variables' @('r.Substrate', 'r.RayTracing', 'r.SkinCache.CompileShaders', 'r.Lumen.HardwareRayTracing', 'r.MegaLights.EnableForProject',
        'r.Shadow.Virtual.Enable', 'r.Nanite.ProjectEnabled', 'r.Nanite.AllowTessellation', 'r.RayTracing.Shadows.Supported', 'r.VirtualTextures', 'r.AntiAliasingMethod'))
$work = @(foreach ($q in @(Get-Prop $c.options 'ask' @('names', 'variables', 'mesh_import', 'substrate', 'pcg_nodes'))) {
        [ordered]@{ do = "probe.$q"; folder = $folder; names = @(Get-Prop $c.options 'names' @()); variables = $variables; nodes = @(Get-Prop $c.options 'nodes' @()) }
    }) + [ordered]@{ do = 'probe.clean_up' }
$e = Invoke-EditorWork $c 'probe' $work 3600
$good = 0
foreach ($row in $e.Rows) {
    $facts[$row.do -replace '^probe\.', ''] = if ($row.ok) { $good++; $row.facts } else { "$((@("$($row.problem)" -split "`r?`n" | Where-Object { $_.Trim() }) | Select-Object -Last 1))" }
}
Complete-Step $e.Ok $(if ($e.Ok) { "the engine answered all $good questions" } else { "$good of $($work.Count) questions answered. $($e.Problem)" }) $facts 'probe.result.json', 'probe.log'
