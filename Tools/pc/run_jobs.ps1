# Borderline's job runner for the owner's PC. Start it with start_pc.cmd in the project folder, or:
#   powershell -NoProfile -ExecutionPolicy Bypass -File Tools\pc\run_jobs.ps1
# Every minute it fetches the branch dev, runs the jobs in Jobs\ that have not run yet, one after another, each one once,
# and pushes their results to the branch evidence. Closing the window stops it and everything a job started.
# -Once does one look and ends (exit codes: 0 nothing to do, 10 a job ran or the scripts are new, 20 STOP.txt, 1 an error).
param([switch]$Once)

. (Join-Path $PSScriptRoot 'lib\common.ps1')
. (Join-Path $PSScriptRoot 'lib\process.ps1')
. (Join-Path $PSScriptRoot 'lib\git.ps1')
$root = Get-ProjectRoot
$shell = (Get-Process -Id $PID).Path

# one runner per PC: two would work in the same folder
$mutex = New-Object Threading.Mutex $false, "Local\Borderline-runner$env:BL_TEST_RUNNER"
try { $mine = $mutex.WaitOne(0) } catch [Threading.AbandonedMutexException] { $mine = $true }
if (-not $mine) { Write-Note 'Another window already runs Borderline''s jobs. This one ends.'; exit 1 }

Write-Host ''
Write-Host '  BORDERLINE - this PC builds, plays and photographs the game.'
Write-Host "  Folder: $root"
Write-Host '  It keeps the PC awake while it is open. Close this window to stop it.'
Write-Host ''
[void](Invoke-Git -Root $root -Arguments 'config', 'core.longpaths', 'true')

# Results are pushed to GitHub. The first start asks for the sign-in, while somebody is there; after that nothing may ask.
$signedIn = Join-Path $root '.pc\signed_in'
if (-not (Test-Path -LiteralPath $signedIn)) {
    Write-Note 'May this PC push to GitHub? A sign-in window can open now: use the account that owns the repository.'
    & git -C $root push --dry-run --quiet origin HEAD:refs/heads/borderline-sign-in    # (makes nothing: it only asks)
    if ($LASTEXITCODE -ne 0) { Write-Note 'GitHub did not allow it. Without that no result can be sent. Start this again and sign in.'; exit 1 }
    Write-Text $signedIn "$(Get-UtcNow)`n"
    Write-Note 'It may.'
}
if (-not $Once) { Set-KeepAwake $true }
$said = ''
while ($true) {
    # Each look runs in a process of its own, so new scripts from dev are used at once
    & $shell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'round.ps1')
    $code = $LASTEXITCODE
    if ($Once) { exit $code }
    $now = switch ($code) { 0 { 'Nothing to do. Looking again every minute.' } 10 { '' } 20 { 'STOP.txt is on dev: no jobs run. Looking again every ten minutes.' } default { 'That look failed. The next one comes in two minutes.' } }
    if ($now -and $now -ne $said) { Write-Note $now }
    $said = $now
    if ($code -eq 20) { Set-KeepAwake $false } else { Set-KeepAwake $true }
    Start-Sleep -Seconds $(switch ($code) { 0 { 60 } 10 { 1 } 20 { 600 } default { 120 } })
}
