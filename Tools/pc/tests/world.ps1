# A small world for the runner's tests: a remote repository, the cloud side's clone and the PC's clone, all in one folder.

function Invoke-TestGit {
    param([string]$Root, [Parameter(ValueFromRemainingArguments)][string[]]$Arguments)
    @(Invoke-Git -Root $Root -Arguments (@('-c', 'user.name=cloud', '-c', 'user.email=cloud@example.invalid', '-c', 'commit.gpgsign=false', '-c', 'core.autocrlf=false', '-c', 'core.safecrlf=false') + $Arguments))
}

function New-World {
    param([string]$Dir)
    $w = [pscustomobject]@{ remote = (Join-Path $Dir 'remote.git'); cloud = (Join-Path $Dir 'cloud'); pc = (Join-Path $Dir 'pc') }
    [void](New-Folder $w.remote); [void](New-Folder $w.cloud)
    [void](Invoke-TestGit $w.remote init --quiet --bare --initial-branch dev)
    [void](Invoke-TestGit $w.cloud init --quiet --initial-branch dev)
    [void](New-Folder (Join-Path $w.cloud 'Tools'))
    Copy-Item -LiteralPath $PcFolder -Destination (Join-Path $w.cloud 'Tools') -Recurse
    foreach ($f in '.gitignore', '.gitattributes') { Copy-Item -LiteralPath (Join-Path (Split-Path -Parent (Split-Path -Parent $PcFolder)) $f) -Destination $w.cloud }
    $steps = Join-Path $w.cloud 'Tools\pc\steps'
    $head = 'param([string]$Context)' + "`n" + '. (Join-Path $PSScriptRoot ''..\lib\common.ps1'')' + "`n" + '$c = Open-Step $Context' + "`n"
    Write-Text (Join-Path $steps 't_ok.ps1') ($head + @'
[IO.File]::WriteAllBytes((Join-Path $c.out 'picture.png'), [byte[]](1..200))
[IO.File]::WriteAllBytes((Join-Path $c.out 'program.exe'), [byte[]](1..200))
Write-Text (Join-Path $c.out 'more\log.txt') "made at C:\Users\some.one\x`nLogInit: Computer: SOMEPC`nword $(Get-Prop $c.options 'word' 'none')`n"
Write-Host "step $($c.step) of $($c.job) with $($c.seconds) s"
Complete-Step $true 'all good' ([ordered]@{ number = 5; commit = $c.commit }) 'picture.png'
'@)
    Write-Text (Join-Path $steps 't_fail.ps1') ($head + "Complete-Step `$false 'this went wrong'`n")
    Write-Text (Join-Path $steps 't_throw.ps1') ($head + "Get-Item -LiteralPath (Join-Path `$c.root 'no such file')`nComplete-Step `$true 'never'`n")
    Write-Text (Join-Path $steps 't_sleep.ps1') ($head + "Write-Host 'sleeping'`nStart-Sleep 90`nComplete-Step `$true 'never'`n")
    [void](New-Folder (Join-Path $w.cloud 'Jobs'))
    Write-Text (Join-Path $w.cloud 'Jobs\README.md') "jobs`n"
    [void](Invoke-TestGit $w.cloud remote add origin $w.remote)
    Send-Cloud $w 'start'
    [void](Invoke-TestGit $Dir clone --quiet --branch dev $w.remote $w.pc)
    $w
}

function Send-Cloud {
    # Commits and pushes what changed on the cloud side
    param($World, [string]$Message)
    [void](Invoke-TestGit $World.cloud add --all)
    [void](Invoke-TestGit $World.cloud commit --quiet --message $Message)
    [void](Invoke-TestGit $World.cloud push --quiet origin dev)
}

function Add-TestJob { param($World, [string]$Name, $Job) Write-Json (Join-Path $World.cloud "Jobs\$Name.json") $Job; Send-Cloud $World $Name }

function Invoke-Look {
    # One look of the runner. Returns its exit code; $script:Said holds what it wrote.
    param($World, [hashtable]$Environment = @{}, [int]$Seconds = 240)
    $with = $Environment.Clone()
    $with.BL_TEST_RUNNER = "$PID-$($World.pc.GetHashCode())"
    $log = Join-Path $World.pc '..\look.log'
    if (Test-Path -LiteralPath $log) { Remove-Item -LiteralPath $log }
    $r = Invoke-Program -Program $Shell -Arguments '-NoProfile', '-NonInteractive', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $World.pc 'Tools\pc\run_jobs.ps1'), '-Once' `
        -Log ([IO.Path]::GetFullPath($log)) -Seconds $Seconds -Directory $World.pc -Environment $with
    $script:Said = Read-Text $log
    $r.ExitCode
}

function Read-Evidence {
    # A file from the branch evidence as the cloud side sees it, or $null
    param($World, [string]$Path)
    $t = @(Invoke-Git -Root $World.remote -AllowFailure -Arguments 'show', "refs/heads/evidence:$Path")
    if ($global:GitExit -ne 0) { return $null }
    $t -join "`n"
}
function Read-Result { param($World, [string]$Job) $t = Read-Evidence $World "$Job/result.json"; if ($t) { ConvertFrom-Json $t } }
function Get-EvidenceNames { param($World) @(Invoke-Git -Root $World.remote -Arguments 'ls-tree', '--name-only', 'refs/heads/evidence') }
