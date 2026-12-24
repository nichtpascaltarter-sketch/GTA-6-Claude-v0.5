. (Join-Path $PSScriptRoot 'engine_world.ps1')

Test 'perf: the middle round counts, in a window, at every scale' {
    $w = New-EngineWorld $Dir
    $r = Invoke-Step $w 'perf' @{ scales = @(50, 66.7) }
    Expect-Step $r $true 'street-night at 50 %: 55\.8 fps, 1 % low 45\.8, 20 GB; street-night at 66\.7 %'
    $row = $r.facts.'street-night at 66.7 %'
    Expect ($row.rounds -eq 3 -and $row.fps -eq 55.75 -and (@($row.fps_of_all_rounds) -join ' ') -eq '48.25 55.75 61.5') 'all rounds are in the result'
    Expect ($r.facts.program -match 'editor program') 'without a package the editor program is measured, and it says so'
    $log = Read-Text (Join-Path $r.out 'perf-66_7.log')
    foreach ($part in '-WinX=0', '-novsync', 't.MaxFPS=0', '-ResX=3840', 'r.ScreenPercentage=66.7') { Expect ($log.Contains($part)) "the command line has $part" }
    foreach ($part in '-RenderOffscreen', '-UseFixedTimeStep') { Expect (-not $log.Contains($part)) "the command line has no $part" }
    Expect (Test-Path -LiteralPath (Join-Path $r.out 'perf-66_7-frames-3-street-night.csv')) 'the frames of the round that counts come along'
    Expect-Step (Invoke-Step $w 'perf' @{ packaged = $true }) $false 'no package of this commit'
}

Test 'perf: nothing that spoils the numbers goes unseen' {
    $w = New-EngineWorld $Dir
    foreach ($case in @('vsync', 'something held the frame rate back: r\.VSync is 1'), @('scale', 'it ran at 100 % instead of 66\.7 %'), @('crash', 'at 66\.7 %: the game ended with code 3')) {
        Set-Fake $w @{ game = $case[0] }
        Expect-Step (Invoke-Step $w 'perf') $false $case[1]
    }
    Expect-Step (Invoke-Step $w 'perf' @{ plan = 'map' }) $false 'ended with code 3'
    Set-Fake $w @{ busy = 60 }
    Expect-Step (Invoke-Step $w 'perf' -Seconds 30) $false 'busy with something else \(60 %\)'
    Set-Fake $w @{}
    Expect-Step (Invoke-Step $w 'perf' @{ plan = 'map' }) $false 'the plan map records nothing'
}

Test 'perf: a package of this commit is measured instead of the editor program' {
    $w = New-EngineWorld $Dir
    [void](Invoke-Step $w 'compile'); [void](Invoke-Step $w 'package' @{ width = 640; height = 360 })
    $r = Invoke-Step $w 'perf' @{ packaged = $true }
    Expect-Step $r $true 'street-night at 66\.7 %'
    Expect ($r.facts.program -eq 'packaged game') 'and it says so'
    $w.commit = '7' * 40
    Expect ((Invoke-Step $w 'perf').facts.program -match 'editor program') 'a package of another commit is not taken'
}
