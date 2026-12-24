Test 'every script is plain ASCII and has no syntax errors' {
    foreach ($f in Get-ChildItem -LiteralPath $PcFolder -Recurse -Filter '*.ps1') {
        $bytes = [IO.File]::ReadAllBytes($f.FullName)
        Expect (@($bytes | Where-Object { $_ -gt 126 }).Count -eq 0) "$($f.Name) holds only ASCII: Windows PowerShell reads anything else wrongly"
        $errors = $null
        [void][Management.Automation.Language.Parser]::ParseFile($f.FullName, [ref]$null, [ref]$errors)
        Expect (@($errors).Count -eq 0) "$($f.Name) parses: $(@($errors) | Select-Object -First 1)"
    }
}

Test 'no script uses what Windows PowerShell 5.1 does not have' {
    foreach ($f in Get-ChildItem -LiteralPath $PcFolder -Recurse -Filter '*.ps1' | Where-Object { $_.Name -ne 'process_linux.ps1' }) {
        $tokens = $null
        [void][Management.Automation.Language.Parser]::ParseFile($f.FullName, [ref]$tokens, [ref]$null)
        $kinds = @($tokens | ForEach-Object { "$($_.Kind)" })
        foreach ($k in 'QuestionQuestion', 'QuestionQuestionEquals', 'QuestionDot', 'QuestionLBracket', 'AndAnd', 'OrOr', 'QuestionMark') {
            Expect ($k -notin $kinds) "$($f.Name) uses $k"
        }
    }
}

Test 'JSON comes back as it was, without a byte order mark' {
    $file = Join-Path $Dir 'a\b.json'
    Write-Json $file ([ordered]@{ list = @(1); none = @(); text = 'C:\x "y"'; deep = @{ a = @{ b = @{ c = @(1, 2) } } } })
    $bytes = [IO.File]::ReadAllBytes($file)
    Expect ($bytes[0] -eq [byte][char]'{') 'starts with a brace'
    $j = Read-Json $file
    Expect (@($j.list).Count -eq 1 -and @($j.none).Count -eq 0 -and $j.text -eq 'C:\x "y"' -and $j.deep.a.b.c[1] -eq 2) 'the same values'
    Write-Json $file ([ordered]@{ second = $true })
    Expect ((Read-Json $file).second -eq $true) 'a second write replaces the first'
    Expect (@(Get-ChildItem -LiteralPath (Split-Path -Parent $file)).Count -eq 1) 'no helper file stays'
    Expect ((Get-Prop (Read-Json $file) 'missing' 7) -eq 7 -and (Get-Prop $null 'x' 8) -eq 8 -and (Get-Prop @{ a = 1 } 'a') -eq 1) 'Get-Prop knows defaults'
}

Test 'the privacy filter hides the user, the PC and its hardware' {
    $words = @(
        [pscustomobject]@{ Text = 'C:\Users\jo.doe'; With = '%USERPROFILE%'; Whole = $false }
        [pscustomobject]@{ Text = 'jo.doe'; With = '<user>'; Whole = $true }
        [pscustomobject]@{ Text = 'DESKTOP-9X'; With = '<pc>'; Whole = $true }
        [pscustomobject]@{ Text = 'NVIDIA Super 9000'; With = '<graphics card>'; Whole = $false }
        [pscustomobject]@{ Text = 'Super 9000'; With = '<graphics card>'; Whole = $false }
    )
    $t = Protect-Text -Words $words -Text @'
LogInit: Computer: DESKTOP-9X
LogInit: User: jo.doe
[2026.12.24-18.00.00:000][  0]LogInit: LoginId: 0123456789abcdef0123456789abcdef
Building in C:\Users\jo.doe\AppData\Local and c:/users/JO.DOE/x and C:\\Users\\jo.doe\\y and C:\Users\JODOE~1\AppData\Local\Temp
C:\Users\Public\Documents stays
error C2065: 'x' on DESKTOP-9X by jo.doe at 192.168.1.20, mail jo.doe@example.com
LogRHI: using NVIDIA Super 9000, also called Super 9000
ajo.doeb is another word
D:\Borderline\Source\Borderline\Game.cpp(12): error C1083
'@
    foreach ($secret in 'DESKTOP-9X', 'JODOE', 'Super 9000', '192.168.1.20', 'example.com', '0123456789abcdef') { Expect ($t -notmatch [regex]::Escape($secret)) "$secret is gone" }
    Expect ($t -notmatch '(?<![a-z])jo\.doe(?![a-z])') 'the name is gone'
    Expect ($t.Contains('C:\Users\Public\Documents stays') -and $t.Contains('ajo.doeb') -and $t.Contains('D:\Borderline\Source\Borderline\Game.cpp(12): error C1083')) 'the rest stays'
    Expect ($t.Contains('%USERPROFILE%\AppData\Local and')) 'paths stay readable'
    $j = Protect-Text -KeepLines -Words $words -Text '{ "summary": "Driver Version: 1", "path": "C:\\Users\\jo.doe\\x" }'
    Expect ((ConvertFrom-Json $j).path -eq '%USERPROFILE%\x') 'JSON stays JSON'
}

Test 'this PC''s own words are found and hidden' {
    $words = Get-PrivateWords
    $me = [Environment]::UserName
    if ($OnWindows) {
        Expect (@($words | Where-Object { $_.Text -eq $env:COMPUTERNAME }).Count -eq 1) 'the PC''s name is on the list'
        $t = Protect-Text -Words $words -Text "$env:USERPROFILE\x on $env:COMPUTERNAME by $me"
        Expect ($t -notmatch [regex]::Escape($env:COMPUTERNAME) -and $t -notmatch [regex]::Escape($env:USERPROFILE)) "hidden: $t"
    }
    Expect (@($words | Where-Object { $_.Text.Length -lt 3 }).Count -eq 0) 'no word of one or two letters, which would eat other words'
}

Test 'long logs keep their start and their end' {
    $lines = 1..20000 | ForEach-Object { "line $_ jo.doe" }
    $t = Limit-Text -Text ($lines -join "`n") -Most 30000
    Expect ($t.Length -lt 30200 -and $t.StartsWith("line 1 jo.doe`n") -and $t.EndsWith('line 20000 jo.doe')) 'start and end'
    Expect (@($t -split "`n" | Where-Object { $_ -notmatch '^line \d+ jo\.doe$' -and $_ -notmatch 'characters left out' }).Count -eq 0) 'cut only between lines'
    Expect ((Limit-Text -Text 'short') -eq 'short') 'a short one stays'
}

Test 'the problem lines of a build log are found once' {
    $log = Join-Path $Dir 'build.log'
    Write-Text $log @'
[1/20] Compile [x64] Game.cpp
D:\B\Source\Game.cpp(12,5): error C2065: 'foo': undeclared identifier
D:\B\Source\Game.cpp(12,5): error C2065: 'foo': undeclared identifier
D:\B\Source\Car.cpp(3): warning C4996: old
Game.cpp.obj : error LNK2019: unresolved external symbol
[2026.12.24-18.00.00:123][ 12]LogPython: Error: Traceback
0 errors, all fine
Result: Failed (OtherCompilationError)
'@
    $p = @(Get-LogProblems $log)
    Expect ($p.Count -eq 3) "three different problems, not $($p.Count): $($p -join ' / ')"
    Expect (@(Get-LogProblems (Join-Path $Dir 'missing.log')).Count -eq 0) 'a missing log has none'
}
