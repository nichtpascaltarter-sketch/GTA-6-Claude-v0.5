# Starts a map and looks at it for ten seconds: does it load, is everything where it belongs, does the log stay clean?
# Options, all of them optional:  "map": { "plan": "map", "width": 1920, "height": 1080 }
param([Parameter(Mandatory)][string]$Context)
. (Join-Path $PSScriptRoot '..\lib\run_plan.ps1')
Complete-Plan $Context 'map' 1920 1080
