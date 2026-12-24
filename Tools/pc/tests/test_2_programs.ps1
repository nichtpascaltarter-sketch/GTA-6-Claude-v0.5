Test 'a program''s output and exit code come back' {
    $log = Join-Path $Dir 'out.log'
    $r = Invoke-Program -Program $Shell -Arguments '-NoProfile', '-Command', "'hello'; [Console]::Error.WriteLine('trouble'); exit 7" -Log $log -Seconds 60
    Expect ($r.ExitCode -eq 7 -and -not $r.TimedOut) "exit code 7, not $($r.ExitCode)"
    $t = Read-Text $log
    Expect ($t -match 'hello' -and $t -match 'trouble') 'both streams are in the log'
    $r = Invoke-Program -Program $Shell -Arguments '-NoProfile', '-Command', "'again'" -Log $log -Seconds 60
    Expect ((Read-Text $log) -match '(?s)hello.*again') 'the log is continued, not replaced'
}

Test 'arguments arrive as they were sent' {
    $script = Join-Path $Dir 'echo args.ps1'
    Write-Text $script '$a = [Environment]::GetCommandLineArgs(); foreach ($x in $a[($a.Count - 8)..($a.Count - 1)]) { Write-Output "[$x]" }'
    $sent = 'plain', 'with blank', 'a"quote', '-Key=C:\Some Folder\x.txt', 'back\slash\', 'two  blanks', '%PATH%', 'a&b|c'
    $log = Join-Path $Dir 'out.log'
    [void](Invoke-Program -Program $Shell -Arguments (@('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $script) + $sent) -Log $log -Seconds 60)
    $got = @((Read-Text $log) -split "`r?`n" | Where-Object { $_ })
    for ($i = 0; $i -lt $sent.Count; $i++) { Expect ($got[$i] -eq "[$($sent[$i])]") "sent [$($sent[$i])], got $($got[$i])" }
}

Test 'the time limit ends a program with everything it started' {
    $child = Join-Path $Dir 'child.txt'
    $script = Join-Path $Dir 'parent.ps1'
    Write-Text $script @"
`$p = Start-Process -FilePath '$Shell' -ArgumentList '-NoProfile', '-Command', 'Start-Sleep 120' -PassThru $(if ($OnWindows) { '-WindowStyle Hidden' })
[IO.File]::WriteAllText('$child', "`$(`$p.Id)")
Start-Sleep 120
"@
    $r = Invoke-Program -Program $Shell -Arguments '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $script -Log (Join-Path $Dir 'out.log') -Seconds 8
    Expect ($r.TimedOut -and $r.Seconds -lt 25) "timed out after $($r.Seconds) s"
    Expect (Test-Path -LiteralPath $child) 'the child had started'
    Start-Sleep -Seconds 1
    Expect (-not (Test-Running ([int](Read-Text $child)))) 'the child is gone too'
}

Test 'a server left running does not hold the caller' {
    if (-not $OnWindows) { return }
    $child = Join-Path $Dir 'child.txt'
    $script = Join-Path $Dir 'parent.ps1'
    # (as Unreal's Zen: started by the program, inherits its handles, lives on)
    Write-Text $script @"
`$i = New-Object Diagnostics.ProcessStartInfo '$Shell', '-NoProfile -Command Start-Sleep 60'
`$i.UseShellExecute = `$false
`$p = [Diagnostics.Process]::Start(`$i)
[IO.File]::WriteAllText('$child', "`$(`$p.Id)")
"@
    # run through a step's own frame: a PowerShell whose output somebody reads through a pipe
    $outer = Join-Path $Dir 'outer.ps1'
    Write-Text $outer @"
. '$PcFolder\lib\common.ps1'
. '$PcFolder\lib\process.ps1'
`$r = Invoke-Program -Program '$Shell' -Arguments '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', '$script' -Log '$Dir\inner.log' -Seconds 60
"seconds `$(`$r.Seconds) code `$(`$r.ExitCode)"
"@
    $clock = [Diagnostics.Stopwatch]::StartNew()
    $said = & $Shell -NoProfile -ExecutionPolicy Bypass -File $outer
    Expect ($clock.Elapsed.TotalSeconds -lt 30) "the pipe closed after $([int]$clock.Elapsed.TotalSeconds) s"
    Expect ("$said" -match 'code 0') "said: $said"
    $id = [int](Read-Text $child)
    Expect (Test-Running $id) 'the server still runs'
    Stop-Process -Id $id -Force
}

Test 'a watcher can end a program' {
    $r = Invoke-Program -Program $Shell -Arguments '-NoProfile', '-Command', 'Start-Sleep 60' -Log (Join-Path $Dir 'out.log') -Seconds 60 -Watch { param($t) $t -lt 3 }
    Expect ($r.TimedOut -and $r.Seconds -lt 20) "ended after $($r.Seconds) s"
}

Test 'the environment can be changed for one program' {
    $env:BL_TEST_A = 'old'; $env:BL_TEST_B = 'old'
    $log = Join-Path $Dir 'out.log'
    [void](Invoke-Program -Program $Shell -Arguments '-NoProfile', '-Command', '"A=$env:BL_TEST_A B=$env:BL_TEST_B."' -Log $log -Seconds 60 -Environment @{ BL_TEST_A = 'new'; BL_TEST_B = $null })
    Expect ((Read-Text $log) -match 'A=new B=\.') "got $(Read-Text $log)"
    Expect ($env:BL_TEST_A -eq 'old') 'our own stays'
}

Test 'a program that does not exist is an error' {
    $threw = $false
    try { $r = Invoke-Program -Program (Join-Path $Dir 'nothing.exe') -Log (Join-Path $Dir 'out.log') -Seconds 5; if (-not $OnWindows) { $threw = $r.ExitCode -ne 0 } } catch { $threw = $true }
    Expect $threw 'it throws'
}

Test 'batch files get their arguments' {
    if (-not $OnWindows) { return }
    $bat = Join-Path (New-Folder (Join-Path $Dir 'Program Files')) 'say.bat'
    Write-Text $bat "@echo off`r`necho first=[%1] second=[%~2]`r`nexit /b 5`r`n"
    $log = Join-Path $Dir 'out.log'
    $r = Invoke-Batch -File $bat -Arguments 'one', '-Project=D:\With Blank\x.uproject' -Log $log -Seconds 60 -Directory $Dir
    $t = Read-Text $log
    Expect ($r.ExitCode -eq 5) "exit code 5, not $($r.ExitCode)"
    Expect ($t -match 'first=\[one\]' -and $t.Contains('second=[-Project=D:\With Blank\x.uproject]')) "got $t"
    $threw = $false
    try { [void](Invoke-Batch -File $bat -Arguments 'ends with\' -Log $log -Seconds 60) } catch { $threw = $true }
    Expect $threw 'an argument that cmd would break is refused'
}
