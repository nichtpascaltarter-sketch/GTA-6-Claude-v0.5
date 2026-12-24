. (Join-Path $PSScriptRoot 'world.ps1')

Test 'jobs run once, in order, and their results arrive masked' {
    $w = New-World $Dir
    Expect ((Invoke-Look $w) -eq 0) "nothing to do: $Said"
    Expect ((ConvertFrom-Json (Read-Evidence $w 'pc.json')).state -eq 'idle') 'the PC says that it is on'

    Add-TestJob $w '0001-good' ([ordered]@{ steps = @('t_ok', 't_ok'); minutes = 5; t_ok = @{ word = 'hello' } })
    Add-TestJob $w '0002-bad' ([ordered]@{ steps = @('t_fail', 't_ok') })
    Expect ((Invoke-Look $w) -eq 10) "it ran a job: $Said"
    $r = Read-Result $w '0001-good'
    Expect ($r.ok -and $r.state -eq 'done' -and @($r.steps).Count -eq 2 -and $r.steps[0].summary -eq 'all good' -and $r.steps[0].facts.number -eq 5) 'the result says so'
    $head = Read-Git $w.cloud 'rev-parse', 'HEAD'
    Expect ($r.commit -eq $head -and $r.steps[0].facts.commit -eq $head) 'it names the commit'
    Expect (@($r.left_out).Count -eq 2 -and $r.left_out[0] -match 'program\.exe') "programs stay on the PC: $($r.left_out -join ', ')"
    $t = Read-Evidence $w '0001-good/1-t_ok/more/log.txt'
    Expect ($t -match '%USERPROFILE%\\x' -and $t -notmatch 'some\.one|SOMEPC' -and $t -match 'word hello') "text is masked, options arrive: $t"
    Expect ('0001-good/2-t_ok/picture.png' -in @(Invoke-Git -Root $w.remote -Arguments 'ls-tree', '-r', '--name-only', 'refs/heads/evidence')) 'pictures arrive'
    Expect ((Read-Evidence $w '0001-good/1-t_ok/step.log') -match 'step t_ok of 0001-good') 'the step''s own output arrives'

    Expect ((Invoke-Look $w) -eq 10) 'the next job'
    $r = Read-Result $w '0002-bad'
    Expect (-not $r.ok -and $r.steps[0].summary -eq 'this went wrong' -and $r.steps[1].summary -match 'not run' -and $r.steps[1].seconds -eq 0) 'a failed step stops the job'
    Expect ((Invoke-Look $w) -eq 0) "no job runs twice: $Said"

    # a new clone on the same PC, or another PC, knows what ran
    [void](Invoke-TestGit $Dir clone --quiet --branch dev $w.remote (Join-Path $Dir 'pc2'))
    $w2 = [pscustomobject]@{ remote = $w.remote; cloud = $w.cloud; pc = (Join-Path $Dir 'pc2') }
    Expect ((Invoke-Look $w2) -eq 0) "a new clone runs nothing again: $Said"
    Expect ((Read-Result $w2 '0001-good').ok) 'and keeps the old results'
}

Test 'an interrupted job is reported and does not start again' {
    $w = New-World $Dir
    Add-TestJob $w '0001-cut' ([ordered]@{ steps = @('t_ok') })
    $folder = Join-Path $w.pc '.pc\jobs\0001-cut'
    Write-Json (Join-Path $folder 'result.json') ([ordered]@{ job = '0001-cut'; commit = 'x'; state = 'running'; ok = $false; started = (Get-UtcNow); ended = $null; seconds = 0; steps = @(); left_out = @() })
    Write-Text (Join-Path $folder '1-t_ok\step.log') 'half a log'
    Expect ((Invoke-Look $w) -eq 10) "reported: $Said"
    Expect ((Read-Result $w '0001-cut').state -eq 'interrupted' -and (Read-Evidence $w '0001-cut/1-t_ok/step.log') -eq 'half a log') 'with what there was'
    Expect ((Invoke-Look $w) -eq 0) 'and not again'
}
