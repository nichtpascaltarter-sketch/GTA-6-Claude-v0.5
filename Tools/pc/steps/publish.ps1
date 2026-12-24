# Makes the build that the step package has made and tested the playable one: Builds\Latest. The rules are in docs/HANDOVER.md.
# Options:  "publish": { "configuration": "Shipping", "takeover": true }
# With "takeover" the old game, Neon Tide, opens this build in its own place from its next start on.
param([Parameter(Mandatory)][string]$Context)
. (Join-Path $PSScriptRoot '..\lib\common.ps1')
$c = Open-Step $Context
$configuration = Get-Prop $c.options 'configuration' 'Development'
$takeover = [bool](Get-Prop $c.options 'takeover' $false)
$builds = Join-Path $c.root 'Builds'
$work = Join-Path $builds "Work\$configuration"
$latest = Join-Path $builds 'Latest'
$record = Join-Path $env:LOCALAPPDATA 'Borderline\install.json'
$stampFile = Join-Path $work 'package.json'
if (-not (Test-Path -LiteralPath $stampFile)) { Complete-Step $false "there is no tested $configuration package: the step package makes one" }
$stamp = Read-Json $stampFile
if ($stamp.commit -ne $c.commit) { Complete-Step $false "the package is from another commit ($($stamp.commit.Substring(0, 8))): put package into the same job" }

function Move-Folder {
    # A virus scan can hold a new file for a moment
    param([string]$From, [string]$To)
    for ($i = 0; ; $i++) {
        try { [IO.Directory]::Move($From, $To); return } catch { if ($i -ge 30) { throw }; Start-Sleep -Seconds 2 }
    }
}
function Get-Players {
    @(Get-Process -Name 'Borderline*' -ErrorAction SilentlyContinue | Where-Object {
            $p = $null
            try { $p = $_.Path } catch { }
            $p -and $p.StartsWith($latest + [IO.Path]::DirectorySeparatorChar, 'OrdinalIgnoreCase')
        })
}

# ---- what is in it, as it will be found in Latest
$from = Join-Path $work 'Windows'
$files = New-Object Collections.ArrayList
foreach ($f in Get-ChildItem -LiteralPath $from -Recurse -File | Sort-Object FullName) {
    $path = $f.FullName.Substring($from.Length + 1).Replace('/', '\')
    # (what the test start left behind is no part of the build and changes in every run)
    if ($path -like 'Borderline\Saved\*') { continue }
    if ($latest.Length + 1 + $path.Length -ge 248) { Complete-Step $false "a path too long for the old game to check: $path. The project folder needs a shorter path, like D:\Borderline." }
    [void]$files.Add([ordered]@{ path = $path; size = $f.Length })
}
$exe = Join-Path $from 'Borderline.exe'
$ini = Read-Text (Join-Path $c.root 'Config\DefaultGame.ini')
$version = if ($ini -match '(?m)^ProjectVersion=(\S+)') { $Matches[1] } else { '0.0.0' }
$install = [ordered]@{
    product = 'Borderline'; version = $version; commit = $c.commit; published = Get-UtcNow
    replaces = @($(if ($takeover) { 'NeonTide' }))
    root = $latest; exe = 'Borderline.exe'; exe_size = (Get-Item -LiteralPath $exe).Length
    exe_sha256 = (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLowerInvariant(); files = @($files)
}
if (-not $takeover) { $install.replaces = @() }

# ---- nobody may be playing it
$clock = [Diagnostics.Stopwatch]::StartNew()
$most = Get-SecondsLeft 3600
while (@(Get-Players).Count -gt 0) {
    if ($clock.Elapsed.TotalSeconds -ge $most) { Complete-Step $false 'somebody plays the last build: this one waits for the next job' }
    Start-Sleep -Seconds 5
}

# ---- the change: record away, folders, record back
$before = if (Test-Path -LiteralPath $record) { Read-Text $record } else { '' }
if ($before) { Remove-Item -LiteralPath $record -Force }
$old = ''
try {
    if (Test-Path -LiteralPath $latest) {
        $was = Join-Path $latest 'build.json'
        $name = if (Test-Path -LiteralPath $was) { (Read-Json $was).name } else { [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss') + '-00000000' }
        $old = Join-Path $builds $name
        if (Test-Path -LiteralPath $old) { $old = Join-Path $builds ([DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss') + '-00000000') }
        Move-Folder $latest $old
    }
    Move-Folder $from $latest
} catch {
    if ($old -and -not (Test-Path -LiteralPath $latest) -and (Test-Path -LiteralPath $old)) { Move-Folder $old $latest }
    if ($before) { Write-Text $record $before }
    Complete-Step $false "the folders could not change places, the last build stays: $($_.Exception.Message)"
}
$saved = Join-Path $latest 'Borderline\Saved'
if (Test-Path -LiteralPath $saved) { Remove-Item -LiteralPath $saved -Recurse -Force }
$name = "$([DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss'))-$($c.commit.Substring(0, 8))"
Write-Json (Join-Path $latest 'build.json') ([ordered]@{ name = $name; version = $version; commit = $c.commit; configuration = $configuration; made = $stamp.made })
Remove-Item -LiteralPath $stampFile -Force
Write-Json $record $install

# ---- the last three stay: Latest and the two before it
$kept = @(Get-ChildItem -LiteralPath $builds -Directory | Where-Object { $_.Name -match '^\d{8}-\d{6}-[0-9a-f]{8}$' } | Sort-Object Name -Descending)
foreach ($d in $kept | Select-Object -Skip 2) { Remove-Item -LiteralPath $d.FullName -Recurse -Force }
$size = 0L
foreach ($f in $files) { $size += $f.size }
$facts = [ordered]@{ version = $version; configuration = $configuration; files = $files.Count; gigabytes = [math]::Round($size / 1GB, 2); takeover = $takeover; kept = [math]::Min($kept.Count, 2) }
Complete-Step $true "Builds\Latest is version $version ($configuration)$(if ($takeover) { '; Neon Tide opens it in its place from its next start on' })" $facts
