# Takes the 4K pictures of a plan. They come back as JPEG files at full size.
# Options, all of them optional:  "shots": { "plan": "shots", "width": 3840, "height": 2160, "scale": 100 }
param([Parameter(Mandatory)][string]$Context)
. (Join-Path $PSScriptRoot '..\lib\run_plan.ps1')
Complete-Plan $Context 'shots' 3840 2160
