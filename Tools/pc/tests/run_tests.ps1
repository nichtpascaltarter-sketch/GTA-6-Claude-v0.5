# Tests of the PC's scripts, without Unreal: powershell -NoProfile -ExecutionPolicy Bypass -File Tools\pc\tests\run_tests.ps1
# -Only text: tests with this in their name; -Files text: test files with this in theirs (they can run at the same time).
# They run in Windows PowerShell 5.1 (the CI, and the PC if somebody wants) and in PowerShell 7 on Linux (the cloud side).
# Each file next to this one that is called test_*.ps1 holds tests:  Test 'name' { Expect (condition) 'what should be true' }
param([string]$Only = '', [string]$Files = '')
. (Join-Path $PSScriptRoot '..\lib\common.ps1')
. (Join-Path $PSScriptRoot '..\lib\process.ps1')
. (Join-Path $PSScriptRoot '..\lib\git.ps1')
. (Join-Path $PSScriptRoot '..\lib\engine.ps1')
$OnWindows = $env:OS -eq 'Windows_NT'
$PcFolder = Split-Path -Parent $PSScriptRoot
$Shell = (Get-Process -Id $PID).Path
$Work = Join-Path ([IO.Path]::GetTempPath()) "borderline-pc-tests-$PID"
[void](New-Folder $Work)
$count = @{ Tests = 0; Checks = 0; Failed = 0 }

function Expect {
    param($Condition, [string]$Text)
    $count.Checks++
    if (-not $Condition) {
        $count.Failed++
        $at = (Get-PSCallStack)[1]
        Write-Host "    FAIL: $Text ($(Split-Path -Leaf "$($at.ScriptName)"):$($at.ScriptLineNumber))"
    }
}
function Test-Running {
    # (on Linux a killed program can stay on the list as a zombie)
    param([int]$Id)
    $p = Get-Process -Id $Id -ErrorAction SilentlyContinue
    if ($null -eq $p) { return $false }
    if (-not $OnWindows) { return (Get-Content -LiteralPath "/proc/$Id/stat" -ErrorAction SilentlyContinue) -notmatch '\) Z ' }
    -not $p.HasExited
}
function Test {
    param([string]$Name, [scriptblock]$Body)
    if ($Only -and $Name -notlike "*$Only*") { return }
    $count.Tests++
    $clock = [Diagnostics.Stopwatch]::StartNew()
    Write-Host "  $Name"
    $Dir = New-Folder (Join-Path $Work "$($count.Tests)")
    try { . $Body } catch {
        $count.Failed++
        Write-Host "    FAIL: $($_.Exception.Message)`n$($_.ScriptStackTrace)"
    }
    if ($clock.Elapsed.TotalSeconds -gt 15) { Write-Host "    ($([int]$clock.Elapsed.TotalSeconds) s)" }
}

Write-Host "PowerShell $($PSVersionTable.PSVersion) on $(if ($OnWindows) { 'Windows' } else { 'Linux' })"
foreach ($f in Get-ChildItem -LiteralPath $PSScriptRoot -Filter 'test_*.ps1' | Where-Object { $_.BaseName -like "*$Files*" } | Sort-Object Name) { Write-Host $f.BaseName; . $f.FullName }
Set-Location -LiteralPath $PSScriptRoot
if ($count.Failed -eq 0) { Remove-Item -LiteralPath $Work -Recurse -Force -ErrorAction SilentlyContinue } else { Write-Host "the files of this run are in $Work" }
Write-Host "$($count.Tests) tests, $($count.Checks) checks: $(if ($count.Failed) { "$($count.Failed) FAILED" } else { 'passed' })"
exit $(if ($count.Failed) { 1 } else { 0 })
