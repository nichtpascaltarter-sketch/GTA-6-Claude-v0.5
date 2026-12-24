# What the steps map, play and shots share: one plan, off the screen, with its pictures.
. (Join-Path $PSScriptRoot 'common.ps1')
. (Join-Path $PSScriptRoot 'process.ps1')
. (Join-Path $PSScriptRoot 'engine.ps1')
. (Join-Path $PSScriptRoot 'game.ps1')

function Complete-Plan {
    param([Parameter(Mandatory)][string]$Context, [Parameter(Mandatory)][string]$Plan, [int]$Width, [int]$Height)
    $c = Open-Step $Context
    if (-not $c.engine) { Complete-Step $false 'Unreal Engine 5.9 was not found' }
    $Plan = Get-Prop $c.options 'plan' $Plan
    $Width = Get-Prop $c.options 'width' $Width
    $Height = Get-Prop $c.options 'height' $Height
    $run = Invoke-Plan $c $Plan -Width $Width -Height $Height -Scale (Get-Prop $c.options 'scale' 66.7)
    $facts = [ordered]@{ plan = $Plan; seconds = $run.Seconds }
    $files = @("$Plan.log")
    if ($run.Result) {
        $files += "$Plan.json"
        $facts.frames = $run.Result.frames
        $good = @($run.Result.steps | Where-Object { $_.ok })
        $facts.steps_good = "$($good.Count) of $($run.Result.planned)"
        $ready = @($run.Result.steps | Where-Object { $_.do -eq 'ready' }) | Select-Object -First 1
        if ($ready) { $facts.ready_after = $ready.seconds }
        $pictures = @(Copy-Pictures $c $run $Width $Height)
        $facts.pictures = $pictures.Count
        $files += $pictures
    }
    if (-not $run.Ok) { Complete-Step $false $run.Problem $facts $files }
    Complete-Step $true "$($facts.steps_good) steps good, $($facts.pictures) pictures at $Width x $Height, $([math]::Round($run.Seconds / 60, 1)) minutes" $facts $files
}
