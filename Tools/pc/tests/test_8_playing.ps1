. (Join-Path $PSScriptRoot 'engine_world.ps1')

Test 'map, play and shots: good runs with their pictures' {
    $w = New-EngineWorld $Dir
    $small = @{ width = 640; height = 360 }
    $r = Invoke-Step $w 'map' $small
    Expect-Step $r $true '11 of 11 steps good, 1 pictures at 640 x 360'
    $log = Read-Text (Join-Path $r.out 'map.log')
    foreach ($part in ' /Game/Maps/Lab -game ', '-RenderOffscreen', '-UseFixedTimeStep', '-unattended', 't.MaxFPS=30', 'r.ScreenPercentage=66.7') { Expect ($log.Contains($part)) "the command line has $part" }
    Expect ((Get-Item -LiteralPath (Join-Path $r.out 'start.jpg')).Length -gt 40KB) 'the picture is there'
    if ($OnWindows) {
        Add-Type -AssemblyName System.Drawing
        $p = [Drawing.Image]::FromFile((Join-Path $r.out 'start.jpg'))
        Expect ($p.Width -eq 640 -and $p.Height -eq 360 -and $p.RawFormat.Guid -eq [Drawing.Imaging.ImageFormat]::Jpeg.Guid) 'it is a JPEG file of full size'
        $p.Dispose()
    }
    $r = Invoke-Step $w 'play' $small
    Expect-Step $r $true 'steps good, 2 pictures'
    $r = Invoke-Step $w 'shots' $small
    Expect-Step $r $true 'steps good, 9 pictures'
    Expect ('night-player.jpg' -in @($r.files) -and 'shots.json' -in @($r.files)) "files: $($r.files -join ', ')"
}

Test 'map: every kind of failure is seen and named' {
    $w = New-EngineWorld $Dir
    $small = @{ width = 640; height = 360 }
    foreach ($case in @(
            @('step fails', '1 of 11 steps failed\. First: expect .*north is 9\.1'), @('crash', 'ended with code 3 at step 3 of 11.*Fatal error'),
            @('no director', 'before its test director started'), @('wrong map', 'the game started /Engine/Maps/Entry'),
            @('ensure', 'everything ran, but the log says: .*Ensure condition failed'), @('black', 'start\.png is empty'), @('small', 'start\.png is 1280 x 720, not 640 x 360'))) {
        Set-Fake $w @{ game = $case[0] }
        Expect-Step (Invoke-Step $w 'map' $small) $false $case[1]
    }
    Set-Fake $w @{ game = 'late crash' }
    Expect-Step (Invoke-Step $w 'map' $small) $true '11 of 11 steps good'
    Set-Fake $w @{ game = 'hang' }
    $r = Invoke-Step $w 'map' $small -Seconds 27
    Expect-Step $r $false 'stopped when the time was over at step 3 of 11'
    Expect-Step (Invoke-Step $w 'map' @{ plan = 'nothing' }) $false 'there is no plan nothing'
}
