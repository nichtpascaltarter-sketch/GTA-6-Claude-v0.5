. (Join-Path $PSScriptRoot 'world.ps1')
. (Join-Path $PSScriptRoot 'engine_world.ps1')

Test 'a first build goes the whole way: from a job on dev to a playable game and its evidence' {
    $e = New-EngineWorld (Join-Path $Dir 'e')
    $w = New-World (Join-Path $Dir 'w')
    Add-Project $w.cloud
    Send-Cloud $w 'the project'
    # the PC's own settings are not in the repository
    Write-Json (Join-Path $w.pc '.pc\settings.json') ([ordered]@{ engine = $e.engine; least_free_gb = 0 })
    Expect ((Invoke-Look $w $e.environment) -in 0, 10) "the PC takes the project: $Said"

    # the job as it is sent to the real PC, with small pictures
    $job = Read-Json (Join-Path (Split-Path -Parent (Split-Path -Parent $PcFolder)) 'Jobs\0002-first-build.json')
    $steps = @($job.steps)
    foreach ($s in 'map', 'play', 'shots', 'perf', 'package') {
        $o = Get-Prop $job $s (New-Object psobject)
        $o | Add-Member -NotePropertyMembers @{ width = 640; height = 360 } -Force
        $job | Add-Member -NotePropertyMembers @{ $s = $o } -Force
    }
    Add-TestJob $w '0002-first-build' $job
    Expect ((Invoke-Look $w $e.environment 900) -eq 10) "it ran the job: $Said"
    $r = Read-Result $w '0002-first-build'
    foreach ($s in $r.steps) { Expect $s.ok "step $($s.step): $($s.summary)" }
    Expect ($r.ok -and $r.state -eq 'done' -and @($r.steps).Count -eq $steps.Count) 'the job is good'

    $arrived = @(Invoke-Git -Root $w.remote -Arguments 'ls-tree', '-r', '--name-only', 'refs/heads/evidence')
    $pictures = @($arrived | Where-Object { $_ -match '\.jpg$|\.png$' })
    Expect ($pictures.Count -ge 13) "pictures arrive: $($pictures.Count)"
    Expect (@($arrived | Where-Object { $_ -match '\.(exe|umap|ucas|pak|dll)$' }).Count -eq 0) 'nothing of the game itself leaves the PC'
    $record = Read-Json (Join-Path $e.local 'Borderline\install.json')
    Expect ($record.commit -eq $r.commit -and @($record.replaces).Count -eq 0) 'a playable build of this commit is there, and the old game keeps its place'
    Expect (Test-Path -LiteralPath (Join-Path $record.root $record.exe)) 'the program it names exists'
    Expect ((Invoke-Look $w $e.environment) -eq 0) "nothing is left to do: $Said"
}

Test 'check: a good PC, and what is wrong with a bad one' {
    if (-not $OnWindows) { return }   # it asks Windows itself
    $w = New-EngineWorld $Dir
    $r = Invoke-Step $w 'check'
    $f = Read-Json (Join-Path $r.out 'check.json')
    Expect ($f.facts.engine -match '^5\.9\.0' -and $f.facts.engine_headers -and $f.facts.toolset -match '^14\.50' -and $f.facts.windows_sdk -match '26100') "engine and compiler are found: $($r.said)"
    Expect ($f.facts.graphics -match ' GB or more$' -and $f.facts.graphics_cards -eq 1) "the graphics card is found, as a class: $($f.facts.graphics)"
    Expect ((Read-Text (Join-Path $r.out 'plugins.csv')) -match 'Water,experimental,,"Rendering"') 'every plugin has its label'
    # (whether the test computer has Smart App Control or enough disk is its own matter)
    Expect ($r.exit -eq $(if (@($f.problems).Count) { 1 } else { 0 })) 'it passes when nothing is wrong'
    Remove-Item -LiteralPath (Join-Path $w.engine 'Engine\Source') -Recurse
    Remove-Item -LiteralPath (Join-Path $w.fake 'VS') -Recurse
    Expect-Step (Invoke-Step $w 'check') $false 'without its C\+\+ headers.*no C\+\+ compiler'
    Expect-Step (Invoke-Step $w 'check' @{} 300 '') $false 'Unreal Engine 5\.9 was not found'
}
