# One look of the job runner (run_jobs.ps1 starts it): updates the project folder, runs at most one open job, pushes what
# there is to push. Exit codes: 0 nothing to do, 10 look again at once, 20 STOP.txt is on dev, 1 an error.
. (Join-Path $PSScriptRoot 'lib\common.ps1')
. (Join-Path $PSScriptRoot 'lib\process.ps1')
. (Join-Path $PSScriptRoot 'lib\git.ps1')
. (Join-Path $PSScriptRoot 'lib\engine.ps1')
$shell = (Get-Process -Id $PID).Path

function Get-JobFolder { param([string]$Root, [string]$Job) Join-Path $Root ".pc\jobs\$Job" }

function Get-OpenJobs {
    # The jobs on dev that have not run, by name. A name starts with a number: 0002-compile.json
    param([string]$Root)
    $done = @(Get-DoneJobs $Root)
    $folder = Join-Path $Root 'Jobs'
    if (-not (Test-Path -LiteralPath $folder)) { return @() }
    @(Get-ChildItem -LiteralPath $folder -Filter '*.json' -File | Where-Object { $_.BaseName -notin $done -and $_.BaseName -match '^[0-9]+[A-Za-z0-9_-]*$' } |
            Sort-Object { [long][regex]::Match($_.BaseName, '^[0-9]{1,18}').Value }, Name)
}

function Save-Result {
    # Writes result.json, copies the job's files to the evidence and pushes them
    param([string]$Root, [string]$Job, $Result, $Words, [switch]$Finished)
    $folder = Get-JobFolder $Root $Job
    Write-Json (Join-Path $folder 'result.json') $Result
    $left = @(Add-Evidence -Root $Root -Job $Job -From $folder -Words $Words -Finished:$Finished)
    if ($left.Count -gt 0) {
        $Result.left_out = $left
        Write-Json (Join-Path $folder 'result.json') $Result
        [void](Add-Evidence -Root $Root -Job $Job -From $folder -Words $Words -Finished:$Finished)
    }
    Set-Seen $Root $(if ($Finished) { 'idle' } else { "working on $Job" })
    $pushed = Publish-Evidence -Root $Root -Message "$Job $($Result.state)"
    $unsent = Join-Path $Root '.pc\unsent'
    if ($pushed) { if (Test-Path -LiteralPath $unsent) { Remove-Item -LiteralPath $unsent } } else { Write-Text $unsent $Job }
}

function Set-Seen {
    # pc.json tells the cloud side that this PC is on
    param([string]$Root, [string]$State)
    Write-Json (Join-Path (Get-EvidenceFolder $Root) 'pc.json') ([ordered]@{ seen = (Get-UtcNow); state = $State })
}

function Invoke-Job {
    param([string]$Root, $File, [string]$Commit, $Words)
    $name = $File.BaseName
    $folder = New-Folder (Get-JobFolder $Root $name)
    $result = [ordered]@{ job = $name; commit = $Commit; state = 'running'; ok = $false; started = (Get-UtcNow); ended = $null; seconds = 0; steps = @(); left_out = @() }
    $clock = [Diagnostics.Stopwatch]::StartNew()
    Write-Note "job $name"
    try {
        $job = Read-Json $File.FullName
        $steps = @(Get-Prop $job 'steps' @())
        $minutes = [double](Get-Prop $job 'minutes' 60)
        $keepGoing = [bool](Get-Prop $job 'keep_going' $false)
        if ($steps.Count -eq 0) { throw 'the job names no steps' }
        if ($minutes -le 0 -or $minutes -gt 1440) { throw "minutes must be between 1 and 1440, not $minutes" }
    } catch {
        $result.steps = @([ordered]@{ step = 'read the job'; ok = $false; summary = $_.Exception.Message })
        $steps = @()
    }
    # A job that is marked as started never starts again, whatever happens to the PC meanwhile
    Write-Json (Join-Path $folder 'result.json') $result
    $settingsFile = Join-Path $Root '.pc\settings.json'
    $settings = if (Test-Path -LiteralPath $settingsFile) { Read-Json $settingsFile } else { New-Object psobject }
    $engine = Find-Engine -Explicit (Get-Prop $settings 'engine' '')
    $ok = $steps.Count -gt 0
    $number = 0
    foreach ($s in $steps) {
        $number++
        $row = [ordered]@{ step = "$s"; ok = $false; summary = ''; seconds = 0; timed_out = $false; exit = $null; facts = @{}; files = @() }
        $script = Join-Path $Root "Tools\pc\steps\$s.ps1"
        $left = [int]($minutes * 60 - $clock.Elapsed.TotalSeconds)
        if (-not $ok -and -not $keepGoing) { $row.summary = 'not run: the step before it failed' }
        elseif ("$s" -notmatch '^[a-z0-9_-]+$' -or -not (Test-Path -LiteralPath $script)) { $row.summary = "there is no step called $s"; $ok = $false }
        elseif ($left -lt 20) { $row.summary = 'not run: the job''s time is over'; $ok = $false }
        else {
            $out = New-Folder (Join-Path $folder "$number-$s")
            $context = Join-Path $Root ".pc\context\$name-$number.json"
            Write-Json $context ([ordered]@{
                    root = $Root; job = $name; step = "$s"; out = $out; options = (Get-Prop $job "$s" (New-Object psobject)); seconds = $left
                    commit = $Commit; engine = $engine; settings = $settingsFile
                })
            Write-Note "  $s (at most $([math]::Round($left / 60)) minutes)"
            $log = Join-Path $out 'step.log'
            $r = Invoke-Program -Program $shell -Log $log -Seconds $left -Directory $Root `
                -Arguments '-NoProfile', '-NonInteractive', '-ExecutionPolicy', 'Bypass', '-File', $script, '-Context', $context
            $row.seconds = $r.Seconds; $row.timed_out = $r.TimedOut; $row.exit = $r.ExitCode
            $said = Join-Path $out 'step.json'
            if (Test-Path -LiteralPath $said) {
                $j = Read-Json $said
                $row.ok = [bool]$j.ok -and $r.ExitCode -eq 0 -and -not $r.TimedOut
                $row.summary = $j.summary; $row.facts = $j.facts; $row.files = @($j.files)
                Remove-Item -LiteralPath $said
            } else {
                $tail = @((Read-Text $log) -split "`r?`n" | Where-Object { $_.Trim() } | Select-Object -Last 3) -join ' | '
                $row.summary = if ($r.TimedOut) { "stopped after $($r.Seconds) s; last words: $tail" } else { "ended with code $($r.ExitCode) and no result; last words: $tail" }
            }
            if (-not $row.ok) { $ok = $false }
            Write-Note "  $s $(if ($row.ok) { 'ok' } else { 'FAILED' }): $($row.summary)"
        }
        $result.steps = @($result.steps) + $row
        $result.seconds = [math]::Round($clock.Elapsed.TotalSeconds, 1)
        if ($number -lt $steps.Count -and $row.seconds -gt 60) { Save-Result $Root $name $result $Words }   # news from a long job
    }
    $result.ok = $ok; $result.state = 'done'; $result.ended = Get-UtcNow; $result.seconds = [math]::Round($clock.Elapsed.TotalSeconds, 1)
    Save-Result $Root $name $result $Words -Finished
    Write-Note "job $name $(if ($ok) { 'done' } else { 'FAILED' }) after $([math]::Round($result.seconds / 60, 1)) minutes"
}

try {
    $root = Get-ProjectRoot
    $before = (Invoke-Git -Root $root -Arguments 'rev-parse', 'HEAD:Tools/pc')[0]
    $commit = Update-Dev $root
    $after = (Invoke-Git -Root $root -Arguments 'rev-parse', 'HEAD:Tools/pc')[0]
    if ($before -ne $after) { Write-Note 'new scripts from dev'; exit 10 }
    if (Test-Path -LiteralPath (Join-Path $root 'STOP.txt')) { exit 20 }
    Initialize-Evidence $root
    $words = Get-PrivateWords

    # A job that started but never ended: the PC or this window went away in the middle
    $done = @(Get-DoneJobs $root)
    foreach ($d in @(Get-ChildItem -LiteralPath (New-Folder (Join-Path $root '.pc\jobs')) -Directory)) {
        $file = Join-Path $d.FullName 'result.json'
        if ($d.Name -in $done -or -not (Test-Path -LiteralPath $file)) { continue }
        $old = Read-Json $file
        $result = [ordered]@{}
        foreach ($p in $old.PSObject.Properties) { $result[$p.Name] = $p.Value }
        $result.state = 'interrupted'; $result.ok = $false; $result.ended = Get-UtcNow
        Write-Note "job $($d.Name) was interrupted"
        Save-Result $root $d.Name $result $words -Finished
        exit 10
    }

    $open = @(Get-OpenJobs $root)
    if ($open.Count -gt 0) { Invoke-Job $root $open[0] $commit $words; exit 10 }

    # Nothing to do: send what could not be sent, and say once an hour that this PC is on
    $unsent = Join-Path $root '.pc\unsent'
    $seen = Get-Prop $(if (Test-Path -LiteralPath (Join-Path (Get-EvidenceFolder $root) 'pc.json')) { Read-Json (Join-Path (Get-EvidenceFolder $root) 'pc.json') }) 'seen' '2000-01-01T00:00:00Z'
    $age = [DateTime]::UtcNow - ([DateTimeOffset]::Parse("$seen", [Globalization.CultureInfo]::InvariantCulture, [Globalization.DateTimeStyles]::AssumeUniversal)).UtcDateTime
    if ((Test-Path -LiteralPath $unsent) -or $age.TotalMinutes -ge 60) {
        Set-Seen $root 'idle'
        if (Publish-Evidence -Root $root -Message 'this PC is on') { if (Test-Path -LiteralPath $unsent) { Remove-Item -LiteralPath $unsent } } else { Write-Text $unsent 'pc'; exit 1 }
    }
    exit 0
} catch {
    Write-Note "$($_.Exception.Message) ($($_.InvocationInfo.ScriptName | Split-Path -Leaf -ErrorAction SilentlyContinue), line $($_.InvocationInfo.ScriptLineNumber))"
    exit 1
}
