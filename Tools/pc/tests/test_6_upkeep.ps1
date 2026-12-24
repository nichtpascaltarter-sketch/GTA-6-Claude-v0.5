. (Join-Path $PSScriptRoot 'world.ps1')

Test 'new scripts are used at once, local changes are kept, STOP.txt stops' {
    $w = New-World $Dir
    [void](Invoke-Look $w)
    # somebody changed a file on the PC and committed another
    Write-Text (Join-Path $w.pc 'Jobs\README.md') "changed on the PC`n"
    Write-Text (Join-Path $w.pc 'own.txt') "own`n"
    [void](Invoke-TestGit $w.pc add own.txt)
    [void](Invoke-TestGit $w.pc commit --quiet --message own own.txt)
    Write-Text (Join-Path $w.cloud 'Tools\pc\steps\t_new.ps1') (Read-Text (Join-Path $w.cloud 'Tools\pc\steps\t_ok.ps1')).Replace('all good', 'brand new')
    Add-TestJob $w '0001-new' ([ordered]@{ steps = @('t_new') })
    Expect ((Invoke-Look $w) -eq 10 -and $Said -match 'new scripts') "first the scripts: $Said"
    Expect ((Invoke-Look $w) -eq 10) 'then the job'
    Expect ((Read-Result $w '0001-new').steps[0].summary -eq 'brand new') 'with the new step'
    Expect ((Read-Text (Join-Path $w.pc 'Jobs\README.md')).Trim() -eq 'jobs') 'the file is as on dev'
    Expect (@(Invoke-TestGit $w.pc stash list).Count -eq 1) 'the change is in the stash'
    Expect (@(Invoke-TestGit $w.pc branch --list 'local-*').Count -eq 1) 'the commit is on a branch of its own'
    Expect ((Read-Git $w.pc 'rev-parse', 'HEAD') -eq (Read-Git $w.cloud 'rev-parse', 'HEAD')) 'and dev is dev'
    Write-Text (Join-Path $w.cloud 'STOP.txt') "stop`n"
    Add-TestJob $w '0002-late' ([ordered]@{ steps = @('t_ok') })
    Expect ((Invoke-Look $w) -eq 20) "stopped: $Said"
    Expect ($null -eq (Read-Result $w '0002-late')) 'no job runs any more'
}

Test 'results that could not be sent go out later' {
    $w = New-World $Dir
    [void](Invoke-Look $w)
    Add-TestJob $w '0001-a' ([ordered]@{ steps = @('t_ok') })
    # the remote refuses the branch for a while
    $hook = Join-Path $w.remote 'hooks/update'
    Write-Text $hook "#!/bin/sh`nif [ `"`$1`" = refs/heads/evidence ]; then exit 1; fi`nexit 0`n"
    if (-not $OnWindows) { & chmod +x $hook }
    Expect ((Invoke-Look $w) -eq 10) "the job runs all the same: $Said"
    Expect ($null -eq (Read-Result $w '0001-a') -and (Test-Path -LiteralPath (Join-Path $w.pc '.pc\unsent'))) 'its result waits'
    Remove-Item -LiteralPath $hook
    Expect ((Invoke-Look $w) -eq 0) "the next look sends it: $Said"
    Expect ((Read-Result $w '0001-a').ok -and -not (Test-Path -LiteralPath (Join-Path $w.pc '.pc\unsent'))) 'it arrived'
    # no network at all
    Rename-Item -LiteralPath $w.remote -NewName 'away.git'
    Expect ((Invoke-Look $w) -eq 1) "an error, and nothing breaks: $Said"
}

Test 'the first start asks for the sign-in and stops without one' {
    $w = New-World $Dir
    Expect ((Invoke-Look $w) -eq 0 -and (Test-Path -LiteralPath (Join-Path $w.pc '.pc\signed_in'))) "signed in: $Said"
    Expect ($null -eq (Read-Evidence $w '../nothing') -and @(Invoke-Git -Root $w.remote -Arguments 'branch', '--list', 'borderline-*').Count -eq 0) 'asking makes no branch'
    Expect ((Read-Git $w.pc 'config', '--get', 'core.longpaths') -eq 'true') 'long paths are on for this folder'
    Expect ((Invoke-Look $w) -eq 0 -and $Said -notmatch 'sign-in') "it asks only once: $Said"
    # a PC that may not push
    Remove-Item -LiteralPath (Join-Path $w.pc '.pc\signed_in')
    [void](Invoke-TestGit $w.pc remote set-url --push origin (Join-Path $Dir 'nowhere.git'))
    Expect ((Invoke-Look $w) -eq 1 -and $Said -match 'did not allow') "it says so and ends: $Said"
    Expect (-not (Test-Path -LiteralPath (Join-Path $w.pc '.pc\signed_in'))) 'and asks again next time'
}
