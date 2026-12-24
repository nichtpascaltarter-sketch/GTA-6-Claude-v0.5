. (Join-Path $PSScriptRoot 'engine_world.ps1')

Test 'package: the game is packaged and started once' {
    $w = New-EngineWorld $Dir
    $small = @{ width = 640; height = 360 }
    Expect-Step (Invoke-Step $w 'package' $small) $false 'the step compile makes it'
    [void](Invoke-Step $w 'compile')
    $settings = Join-Path $w.pc '.pc\settings.json'
    $as = Read-Text $settings
    Write-Json $settings @{ least_free_gb = 1e9 }
    Expect-Step (Invoke-Step $w 'package' $small) $false 'GB have to stay free'
    Write-Text $settings $as
    $r = Invoke-Step $w 'package' $small
    Expect-Step $r $true 'Borderline\.exe \(Development\).*starts and plays the plan map'
    Expect ('packaged.json' -in @($r.files) -and 'start.jpg' -in @($r.files) -and $r.facts.files -ge 4) "files: $($r.files -join ', ')"
    $log = Read-Text (Join-Path $r.out 'packaged.log')
    Expect ($log -notmatch '\.uproject|-game ') 'the packaged game gets no project'
    $r = Invoke-Step $w 'package' ($small + @{ configuration = 'Shipping' })
    Expect-Step $r $true 'Shipping'
    Expect (Test-Path -LiteralPath (Join-Path $w.pc 'Builds\Work\Shipping\package.json')) 'each configuration has its folder'
    foreach ($case in @(@{ package = 'cook' }, 'code 25, .*Content is missing from cook'), @(@{ package = 'no exe' }, 'Borderline\.exe is missing'), @(@{ game = 'crash' }, 'packaged, but it does not run: .*Fatal error')) {
        Set-Fake $w $case[0]
        Expect-Step (Invoke-Step $w 'package' $small) $false $case[1]
        Expect (-not (Test-Path -LiteralPath (Join-Path $w.pc 'Builds\Work\Development\package.json'))) 'it does not count as tested'
    }
}

Test 'publish: the tested build becomes the playable one, three builds stay' {
    $w = New-EngineWorld $Dir
    $small = @{ width = 640; height = 360 }
    $record = Join-Path $w.local 'Borderline\install.json'
    $latest = Join-Path $w.pc 'Builds\Latest'
    Expect-Step (Invoke-Step $w 'publish') $false 'no tested Development package'
    [void](Invoke-Step $w 'compile')
    [void](Invoke-Step $w 'package' $small)
    Write-Text (Join-Path $w.pc 'Builds\Work\Development\Windows\Borderline\Saved\Logs\test.log') 'from the test start'
    $r = Invoke-Step $w 'publish'
    Expect-Step $r $true 'Builds\\Latest is version \d+\.\d+\.\d+ \(Development\)$'
    $i = Read-Json $record
    Expect ($i.product -eq 'Borderline' -and $i.commit -eq $w.commit -and $i.exe -eq 'Borderline.exe' -and @($i.replaces).Count -eq 0) 'the record is written, and hands nothing over unasked'
    Expect ((Read-Text $record) -match '"published":\s*"\d{4}-\d\d-\d\dT\d\d:\d\d:\d\dZ"') 'the record says when: the same commit packaged again is a new build'
    Expect ((Read-Text $record) -match '"replaces":\s*\[\s*\]') 'replaces is a list in the file'
    foreach ($f in @($i.files)) { Expect ((Get-Item -LiteralPath (Join-Path $i.root $f.path)).Length -eq $f.size) "$($f.path) has its size" }
    Expect ($i.exe_sha256 -ceq (Get-FileHash -LiteralPath (Join-Path $latest 'Borderline.exe') -Algorithm SHA256).Hash.ToLowerInvariant()) 'and the program its hash'
    $all = @(Get-ChildItem -LiteralPath $latest -Recurse -File | Where-Object { $_.Name -ne 'build.json' })
    Expect ($all.Count -eq @($i.files).Count) "every file is on the list: $($all.Count) and $(@($i.files).Count)"
    Expect (-not (Test-Path -LiteralPath (Join-Path $latest 'Borderline\Saved'))) 'nothing of the test start stays'
    Expect-Step (Invoke-Step $w 'publish') $false 'no tested Development package'

    # four more builds: the last three stay
    foreach ($n in 1..4) {
        $w.commit = "$n" * 40
        [void](Invoke-Step $w 'package' $small)
        $r = Invoke-Step $w 'publish' @{ takeover = ($n -eq 4) }
        Expect $r.ok "build $n is published: $($r.summary)"
        Start-Sleep -Seconds 1
    }
    Expect-Step $r $true 'Neon Tide opens it'
    $i = Read-Json $record
    Expect (@($i.replaces).Count -eq 1 -and $i.replaces[0] -eq 'NeonTide' -and $i.commit -eq ('4' * 40)) 'the last one takes over'
    $kept = @(Get-ChildItem -LiteralPath (Join-Path $w.pc 'Builds') -Directory | Where-Object { $_.Name -notin 'Latest', 'Work' } | Sort-Object Name | ForEach-Object { $_.Name.Substring(16) })
    Expect (($kept -join ' ') -eq '22222222 33333333') "kept: $($kept -join ' ')"

    # a package of another commit is not taken
    [void](Invoke-Step $w 'package' $small)
    $w.commit = '5' * 40
    Expect-Step (Invoke-Step $w 'publish') $false 'from another commit \(44444444\)'
    Expect ((Read-Json $record).commit -eq ('4' * 40)) 'the record stays'
}

Test 'publish: waits for a player and never ends the game' {
    $w = New-EngineWorld $Dir
    $small = @{ width = 640; height = 360 }
    $record = Join-Path $w.local 'Borderline\install.json'
    [void](Invoke-Step $w 'compile'); [void](Invoke-Step $w 'package' $small); [void](Invoke-Step $w 'publish')
    # somebody plays: a program called Borderline that runs from Builds\Latest
    $exe = Join-Path $w.pc 'Builds\Latest\Borderline\Binaries\Win64\Borderline.exe'
    if ($OnWindows) { Write-Text "$exe.ps1" 'Start-Sleep -Seconds 120'; $game = Start-Process -FilePath $exe -PassThru -WindowStyle Hidden }
    else { Copy-Item -LiteralPath '/usr/bin/sleep' -Destination $exe -Force; & chmod +x $exe; $game = Start-Process -FilePath $exe -ArgumentList '120' -PassThru }
    try {
        $w.commit = '6' * 40
        [void](Invoke-Step $w 'package' $small)
        $before = Read-Text $record
        $r = Invoke-Step $w 'publish' -Seconds 25
        Expect-Step $r $false 'somebody plays the last build'
        Expect (Test-Running $game.Id) 'the game still runs'
        Expect ((Read-Text $record) -eq $before -and (Test-Path -LiteralPath $exe)) 'nothing has changed'
    } finally {
        if ($OnWindows) { & taskkill.exe /PID $game.Id /T /F | Out-Null } else { Stop-Process -Id $game.Id -Force }
        $game.WaitForExit()
    }
    Expect-Step (Invoke-Step $w 'publish') $true 'Builds\\Latest is version'
}
