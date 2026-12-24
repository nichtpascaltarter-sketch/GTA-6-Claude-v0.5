. (Join-Path $PSScriptRoot 'world.ps1')

Test 'only the last five jobs stay on the branch, which starts again now and then' {
    $w = New-World $Dir
    foreach ($i in 1..7) { Write-Json (Join-Path $w.cloud "Jobs\000$i-j.json") ([ordered]@{ steps = @('t_ok') }) }
    Send-Cloud $w 'seven jobs'
    foreach ($i in 1..7) { [void](Invoke-Look $w) }
    $names = Get-EvidenceNames $w
    Expect ('0002-j' -notin $names -and '0003-j' -in $names -and '0007-j' -in $names) "on the branch: $($names -join ' ')"
    Expect (@((ConvertFrom-Json (Read-Evidence $w 'done.json')).jobs).Count -eq 7) 'all seven are on the list'
    Expect (Test-Path -LiteralPath (Join-Path $w.pc '.pc\jobs\0001-j\1-t_ok\program.exe')) 'the PC keeps everything'
    # the chain
    $before = [int](Read-Git $w.remote 'rev-list', '--count', 'refs/heads/evidence')
    Expect ($before -ge 7) "pushes are on top of each other: $before"
    foreach ($i in 1..14) { Expect (Publish-Evidence -Root $w.pc -Message "push $i") "push $i" }
    $after = [int](Read-Git $w.remote 'rev-list', '--count', 'refs/heads/evidence')
    Expect ($after -le $EvidenceChain) "never more than $EvidenceChain commits: $after"
}
