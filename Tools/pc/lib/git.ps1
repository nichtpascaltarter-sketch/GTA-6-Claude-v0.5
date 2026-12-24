# Git for the runner: the branch `dev` comes in, the branch `evidence` goes out. Needs common.ps1.
# Git never asks anything here: a missing sign-in is an error in the log, not a window.

function Invoke-Git {
    # Runs git in the project folder. Returns its output lines; a failure is an error unless -AllowFailure is set.
    # ($global:GitExit holds the exit code.)
    param([Parameter(Mandatory)][string[]]$Arguments, [string]$Root, [hashtable]$Environment = @{}, [switch]$AllowFailure)
    $old = @{}
    $set = @{ GIT_TERMINAL_PROMPT = '0'; GCM_INTERACTIVE = 'never'; GIT_OPTIONAL_LOCKS = '0' }
    foreach ($k in $Environment.Keys) { $set[$k] = $Environment[$k] }
    foreach ($k in $set.Keys) {
        $old[$k] = [Environment]::GetEnvironmentVariable($k)
        [Environment]::SetEnvironmentVariable($k, $set[$k])
    }
    $preference = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'    # (Windows PowerShell turns git's progress on stderr into errors)
        $lines = @(& git -C $Root @Arguments 2>&1 | ForEach-Object { "$_" })
        $global:GitExit = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $preference
        foreach ($k in $old.Keys) { [Environment]::SetEnvironmentVariable($k, $old[$k]) }
    }
    $lines = @($lines | Where-Object { $_ -notmatch '^warning: .*(LF|CRLF) will be replaced by' })
    if ($global:GitExit -ne 0 -and -not $AllowFailure) { throw "git $($Arguments -join ' ') ended with $($global:GitExit): $($lines -join ' | ')" }
    $lines
}

function Read-Git {
    # The first line of what git says. (Not (Invoke-Git ...)[0]: PowerShell gives a single line back as a plain text, and [0]
    # of that is its first letter.)
    param([Parameter(Mandatory)][string]$Root, [Parameter(Mandatory)][string[]]$Arguments, [hashtable]$Environment = @{})
    $lines = @(Invoke-Git -Root $Root -Arguments $Arguments -Environment $Environment)
    if ($lines.Count -eq 0) { throw "git $($Arguments -join ' ') said nothing" }
    $lines[0]
}

function Update-Dev {
    # Brings the project folder to origin/dev. Changes made here are never lost: uncommitted ones go to git's stash, commits
    # that are not on origin/dev to a branch local-<time>. Returns the commit.
    param([Parameter(Mandatory)][string]$Root)
    [void](Invoke-Git -Root $Root -Arguments 'fetch', '--quiet', 'origin', '+refs/heads/dev:refs/remotes/origin/dev')
    $dirty = @(Invoke-Git -Root $Root -Arguments 'status', '--porcelain', '--untracked-files=no')
    if ($dirty.Count -gt 0) {
        Write-Note "changes in $($dirty.Count) tracked file(s) go to git's stash"
        [void](Invoke-Git -Root $Root -Arguments '-c', 'user.name=borderline-pc', '-c', 'user.email=borderline-pc@users.noreply.github.com',
            'stash', 'push', '--message', "runner $(Get-UtcNow)")
    }
    $head = Read-Git $Root 'rev-parse', 'HEAD'
    $dev = Read-Git $Root 'rev-parse', 'refs/remotes/origin/dev'
    if ($head -ne $dev) {
        [void](Invoke-Git -Root $Root -AllowFailure -Arguments 'merge-base', '--is-ancestor', $head, $dev)
        if ($global:GitExit -ne 0) { [void](Invoke-Git -Root $Root -Arguments 'branch', "local-$([DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss'))", $head) }
        [void](Invoke-Git -Root $Root -Arguments 'checkout', '--quiet', '-B', 'dev', 'refs/remotes/origin/dev')
    }
    $dev
}

function Test-OnDev {
    # Is this file on origin/dev?
    param([Parameter(Mandatory)][string]$Root, [Parameter(Mandatory)][string]$Path)
    [void](Invoke-Git -Root $Root -AllowFailure -Arguments 'cat-file', '-e', "refs/remotes/origin/dev:$Path")
    $global:GitExit -eq 0
}

# ---- evidence ----------------------------------------------------------------------------------------------------------
# The branch holds the last five jobs, done.json (the names of all jobs that ran) and pc.json (when this PC was last there).
# This PC is its only writer. Each push is a commit on top of the last one, so git sends only what is new; every
# $EvidenceChain pushes the branch starts again from one commit without a past, so old pictures do not pile up.
$EvidenceJobs = 5
$EvidenceChain = 12
$EvidenceFileBytes = 20MB
$EvidenceTextChars = 3000000
$EvidenceText = '.json', '.txt', '.log', '.csv', '.md', '.html', '.xml'
$EvidencePictures = '.png', '.jpg', '.jpeg', '.webp', '.mp4', '.wav'

function Get-EvidenceFolder { param([string]$Root) Join-Path $Root '.pc\evidence' }
function Get-EvidenceIndex { param([string]$Root) Join-Path $Root '.pc\evidence.index' }

function Initialize-Evidence {
    # After a new clone the folder is empty: what the branch holds comes back first, so no job runs twice
    param([Parameter(Mandatory)][string]$Root)
    $folder = Get-EvidenceFolder $Root
    $done = Join-Path $folder 'done.json'
    if (Test-Path -LiteralPath $done) { return }
    [void](New-Folder $folder)
    # (a branch that is not there yet is fine; a network that is not there is not: jobs would run a second time)
    $there = @(Invoke-Git -Root $Root -Arguments 'ls-remote', '--heads', 'origin', 'refs/heads/evidence')
    if ($there.Count -gt 0) {
        [void](Invoke-Git -Root $Root -Arguments 'fetch', '--quiet', '--depth', '1', 'origin', '+refs/heads/evidence:refs/remotes/origin/evidence')
        [void](Invoke-Git -Root $Root -Environment @{ GIT_INDEX_FILE = (Get-EvidenceIndex $Root) } `
                -Arguments '-c', 'core.autocrlf=false', "--work-tree=$folder", 'checkout', '--quiet', 'refs/remotes/origin/evidence', '--', '.')
    }
    if (-not (Test-Path -LiteralPath $done)) { Write-Json $done ([ordered]@{ jobs = @() }) }
}

function Get-DoneJobs { param([string]$Root) @(Get-Prop (Read-Json (Join-Path (Get-EvidenceFolder $Root) 'done.json')) 'jobs' @()) }

function Limit-Text {
    # Of a long log the start and the end say most. Cuts only between lines, so the privacy filter sees whole words.
    param([AllowEmptyString()][string]$Text, [int]$Most = $EvidenceTextChars)
    if ($Text.Length -le $Most) { return $Text }
    $a = $Text.LastIndexOf("`n", [int]($Most / 3))
    $b = $Text.IndexOf("`n", $Text.Length - [int]($Most * 2 / 3))
    if ($a -lt 0) { $a = 0 }
    $b = if ($b -lt 0) { $Text.Length } else { $b + 1 }
    $Text.Substring(0, $a) + "`n... $($b - $a) characters left out ...`n" + $Text.Substring($b)
}

function Add-Evidence {
    # Copies a job's files into the evidence folder: text through the privacy filter, pictures as they are. Returns what was
    # left out, and why. -Finished puts the job on the list of those that ran.
    param([Parameter(Mandatory)][string]$Root, [Parameter(Mandatory)][string]$Job, [Parameter(Mandatory)][string]$From,
        [Parameter(Mandatory)]$Words, [switch]$Finished)
    $folder = Get-EvidenceFolder $Root
    $to = Join-Path $folder $Job
    if (Test-Path -LiteralPath $to) { Remove-Item -LiteralPath $to -Recurse -Force }
    [void](New-Folder $to)
    $left = New-Object Collections.ArrayList
    foreach ($f in Get-ChildItem -LiteralPath $From -Recurse -File) {
        $rel = $f.FullName.Substring($From.TrimEnd('\', '/').Length + 1)
        $kind = $f.Extension.ToLowerInvariant()
        $size = '{0} MB' -f [math]::Round($f.Length / 1MB)
        $target = Join-Path $to $rel
        if ($kind -in $EvidenceText) {
            if ($f.Length -gt 400MB) { [void]$left.Add("$rel ($size)"); continue }
            Write-Text $target (Protect-Text -Text (Limit-Text (Read-Text $f.FullName)) -Words $Words -KeepLines:($kind -eq '.json'))
        } elseif ($kind -in $EvidencePictures) {
            if ($f.Length -gt $EvidenceFileBytes) { [void]$left.Add("$rel ($size)"); continue }
            [void](New-Folder (Split-Path -Parent $target))
            Copy-Item -LiteralPath $f.FullName -Destination $target
        } else { [void]$left.Add("$rel (kind of file)") }
    }
    $done = @(Get-DoneJobs $Root)
    if ($Finished -and $Job -notin $done) {
        $done += $Job
        Write-Json (Join-Path $folder 'done.json') ([ordered]@{ jobs = @($done) })
    }
    # the last five by the order in which they ran, and the one that runs now
    $keep = @($done | Select-Object -Last $EvidenceJobs) + $Job
    foreach ($d in Get-ChildItem -LiteralPath $folder -Directory) { if ($d.Name -notin $keep) { Remove-Item -LiteralPath $d.FullName -Recurse -Force } }
    @($left)
}

function Publish-Evidence {
    # Pushes the evidence folder. False when that failed: the next round tries again.
    param([Parameter(Mandatory)][string]$Root, [string]$Message = 'evidence')
    $folder = Get-EvidenceFolder $Root
    $index = Get-EvidenceIndex $Root
    if (Test-Path -LiteralPath $index) { Remove-Item -LiteralPath $index -Force }
    $e = @{
        GIT_INDEX_FILE = $index; GIT_AUTHOR_NAME = 'borderline-pc'; GIT_AUTHOR_EMAIL = 'borderline-pc@users.noreply.github.com'
        GIT_COMMITTER_NAME = 'borderline-pc'; GIT_COMMITTER_EMAIL = 'borderline-pc@users.noreply.github.com'
        GIT_AUTHOR_DATE = (Get-UtcNow); GIT_COMMITTER_DATE = (Get-UtcNow)
    }
    [void](Invoke-Git -Root $Root -Environment $e -Arguments '-c', 'core.autocrlf=false', '-c', 'core.safecrlf=false', "--work-tree=$folder", 'add', '--all', '--force', '.')
    $tree = Read-Git $Root 'write-tree' $e
    $last = @(Invoke-Git -Root $Root -AllowFailure -Arguments 'rev-parse', '--verify', '--quiet', 'refs/borderline/evidence')
    $parent = @()
    if ($global:GitExit -eq 0) {
        $chain = [int](Read-Git $Root 'rev-list', '--count', $last[-1])
        if ($chain -lt $EvidenceChain) { $parent = @('-p', $last[-1]) }
    }
    $commit = Read-Git $Root (@('commit-tree', $tree, '-m', $Message) + $parent) $e
    foreach ($wait in 0, 5, 20) {
        if ($wait) { Start-Sleep -Seconds $wait }
        $out = Invoke-Git -Root $Root -AllowFailure -Arguments 'push', '--quiet', '--force', 'origin', "${commit}:refs/heads/evidence"
        if ($global:GitExit -eq 0) {
            [void](Invoke-Git -Root $Root -Arguments 'update-ref', 'refs/borderline/evidence', $commit)
            return $true
        }
    }
    Write-Note "the evidence could not be pushed: $((@($out) | Select-Object -Last 3) -join ' | ')"
    $false
}
