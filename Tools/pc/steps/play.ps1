# Plays with simulated keys and mouse, and checks where the player ends up.
# Options, all of them optional:  "play": { "plan": "play", "width": 1920, "height": 1080 }
param([Parameter(Mandatory)][string]$Context)
. (Join-Path $PSScriptRoot '..\lib\run_plan.ps1')
Complete-Plan $Context 'play' 1920 1080
