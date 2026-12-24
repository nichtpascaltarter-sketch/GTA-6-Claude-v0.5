. (Join-Path $PSScriptRoot 'world.ps1')

Test 'jobs that cannot work say why' {
    $w = New-World $Dir
    Add-TestJob $w '0001-slow' ([ordered]@{ steps = @('t_sleep', 't_ok'); minutes = 0.4 })
    Write-Text (Join-Path $w.cloud 'Jobs\0002-broken.json') '{ "steps": ["t_ok", }'
    Add-TestJob $w '0003-unknown' ([ordered]@{ steps = @('no_such_step', '..\lib\common') ; keep_going = $true })
    Add-TestJob $w '0004-throw' ([ordered]@{ steps = @('t_throw', 't_ok'); keep_going = $true })
    Add-TestJob $w '0005-empty' ([ordered]@{ steps = @() })
    foreach ($i in 1..5) { Expect ((Invoke-Look $w) -eq 10) "job $i ran: $Said" }
    Expect ((Invoke-Look $w) -eq 0) 'then nothing is left'
    $r = Read-Result $w '0001-slow'
    Expect (-not $r.ok -and $r.steps[0].timed_out -and $r.steps[0].summary -match 'stopped after' -and $r.steps[0].summary -match 'sleeping' -and $r.seconds -lt 60) "the time limit: $($r.steps[0].summary)"
    $r = Read-Result $w '0002-broken'
    Expect (-not $r.ok -and $r.steps[0].step -eq 'read the job') "broken JSON: $($r.steps[0].summary)"
    $r = Read-Result $w '0003-unknown'
    Expect (-not $r.ok -and $r.steps[0].summary -match 'no step called no_such_step' -and $r.steps[1].summary -match 'no step called') 'steps that do not exist'
    $r = Read-Result $w '0004-throw'
    Expect (-not $r.ok -and $r.steps[0].summary -match 'no such file' -and $r.steps[1].ok) "an error in a step, and keep_going: $($r.steps[0].summary)"
    Expect (-not (Read-Result $w '0005-empty').ok) 'a job without steps'
}
