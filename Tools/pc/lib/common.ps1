# What every script on the PC shares: paths, JSON, messages, the privacy filter, and how a step reports its result.
# Windows PowerShell 5.1. Dot-source it:  . "$PSScriptRoot\lib\common.ps1"

Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'
[Threading.Thread]::CurrentThread.CurrentCulture = [Globalization.CultureInfo]::InvariantCulture
$Utf8 = New-Object Text.UTF8Encoding $false   # (no byte order mark)

function Get-ProjectRoot { (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).ProviderPath.TrimEnd('\', '/') }

function New-Folder {
    param([Parameter(Mandatory)][string]$Path)
    if (-not (Test-Path -LiteralPath $Path)) { [void][IO.Directory]::CreateDirectory($Path) }
    $Path
}

function Read-Text {
    # Also reads files another program still writes to
    param([Parameter(Mandatory)][string]$Path)
    $s = New-Object IO.FileStream $Path, 'Open', 'Read', 'ReadWrite, Delete'
    try { (New-Object IO.StreamReader $s, $Utf8, $true).ReadToEnd() } finally { $s.Dispose() }
}

function Write-Text {
    # Writes next to the file first and then replaces it, so nobody ever reads half a file
    param([Parameter(Mandatory)][string]$Path, [AllowEmptyString()][string]$Text)
    [void](New-Folder (Split-Path -Parent $Path))
    $new = "$Path.new"
    [IO.File]::WriteAllText($new, $Text, $Utf8)
    if (Test-Path -LiteralPath $Path) { [IO.File]::Replace($new, $Path, [NullString]::Value) } else { [IO.File]::Move($new, $Path) }
}

function Read-Json { param([Parameter(Mandatory)][string]$Path) ConvertFrom-Json (Read-Text $Path) }
function Write-Json {
    param([Parameter(Mandatory)][string]$Path, [Parameter(Mandatory)]$Value)
    Write-Text $Path ((ConvertTo-Json -InputObject $Value -Depth 12) + "`n")
}

function Get-Prop {
    # A property of an object read from JSON, or the default when it has none
    param($Object, [Parameter(Mandatory)][string]$Name, $Default = $null)
    if ($null -eq $Object) { return $Default }
    if ($Object -is [Collections.IDictionary]) {
        if ($Object.Contains($Name)) { return $Object[$Name] }
        return $Default
    }
    $p = $Object.PSObject.Properties[$Name]
    if ($null -eq $p -or $null -eq $p.Value) { return $Default }
    $p.Value
}

function Get-UtcNow { [DateTime]::UtcNow.ToString('yyyy-MM-ddTHH:mm:ssZ') }
function Write-Note { param([string]$Text) Write-Host ('[{0}] {1}' -f [DateTime]::Now.ToString('HH:mm:ss'), $Text) }

# ---- the privacy filter ------------------------------------------------------------------------------------------------
# The branch `evidence` is public. Nothing on it may name the user, the PC, its addresses or its hardware.
function Get-PrivateWords {
    # Text to replace, longest first: [text, replacement, whole word only]
    $words = New-Object Collections.ArrayList
    $add = {
        param($Text, $With, $Whole)
        if ($Text -and "$Text".Trim().Length -ge 3) { [void]$words.Add([pscustomobject]@{ Text = "$Text".Trim(); With = $With; Whole = $Whole }) }
    }
    & $add $env:USERPROFILE '%USERPROFILE%' $false
    & $add $env:COMPUTERNAME '<pc>' $true
    & $add $env:USERNAME '<user>' $true
    if ($env:USERDOMAIN -and $env:USERDOMAIN -ne $env:COMPUTERNAME) { & $add $env:USERDOMAIN '<domain>' $true }
    foreach ($k in 'user.name', 'user.email') {
        try { & $add (& git config --get $k 2>$null | Select-Object -First 1) '<user>' $true } catch { }
    }
    try {
        foreach ($g in Get-CimInstance Win32_VideoController) { & $add $g.Name '<graphics card>' $false; & $add $g.DriverVersion '<driver>' $true }
        foreach ($c in Get-CimInstance Win32_Processor) { & $add $c.Name '<processor>' $false }
        foreach ($b in Get-CimInstance Win32_BaseBoard) { & $add $b.Product '<mainboard>' $true; & $add $b.SerialNumber '<serial>' $true }
        foreach ($b in Get-CimInstance Win32_BIOS) { & $add $b.SerialNumber '<serial>' $true }
        foreach ($a in Get-CimInstance Win32_NetworkAdapterConfiguration -Filter 'IPEnabled = TRUE') {
            foreach ($ip in @($a.IPAddress)) { if ($ip -and $ip -ne '127.0.0.1') { & $add $ip '<address>' $true } }
            & $add $a.MACAddress '<address>' $true
        }
    } catch { }
    try {
        $smi = (& nvidia-smi --query-gpu=name,driver_version,uuid,serial --format=csv,noheader 2>$null)
        foreach ($row in @($smi)) { foreach ($cell in "$row".Split(',')) { & $add $cell '<graphics card>' $false } }
    } catch { }
    # names in logs also come without the maker's name in front
    foreach ($w in @($words)) { if ($w.With -in '<graphics card>', '<processor>') { & $add ($w.Text -replace '^(NVIDIA|AMD|Intel(\(R\))?)\s+', '') $w.With $false } }
    ,@($words | Where-Object { $_.Text -notin 'default', 'Default string', 'To be filled by O.E.M.', '[N/A]' } | Sort-Object { -$_.Text.Length } -Unique:$false)
}

# Lines of Unreal's logs and profiles that only describe the PC or the account
$PrivateLines = '(?im)^.*(LogInit: (Computer|User|CPU|LoginId|DeviceId|EpicAccountId|OperatingSystemId|OS)\b|MachineId|LoginId|DeviceId=|EpicAccountId|RHI Adapter Info|Driver Version:|DriverDate:|LogD3D12RHI: .*(adapter|VendorId|DeviceId)|LogHAL: .*(CPU|Memory)|\[(loginid|deviceid|cpu|gpu|computername|username)\]).*(\r?\n|\z)'

function Protect-Text {
    # -KeepLines: only replaces words, for files whose lines belong together (JSON)
    param([AllowEmptyString()][string]$Text, [Parameter(Mandatory)][AllowEmptyCollection()]$Words, [switch]$KeepLines)
    $t = $Text
    if (-not $KeepLines) { $t = [regex]::Replace($t, $PrivateLines, '') }
    $t = [regex]::Replace($t, '[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}', '<e-mail>')
    # any profile folder, in any spelling of its path (also the short name in %TEMP% and doubled backslashes)
    $t = [regex]::Replace($t, '(?i)\b[A-Z]:(\\\\|\\|/)Users\1(?!Public\b|Default\b)[^\\/:*?"<>|\r\n]+', '%USERPROFILE%')
    foreach ($w in $Words) {
        foreach ($form in @($w.Text, $w.Text.Replace('\', '/'), $w.Text.Replace('\', '\\')) | Select-Object -Unique) {
            $p = [regex]::Escape($form)
            if ($w.Whole) { $p = "(?<![A-Za-z0-9])$p(?![A-Za-z0-9])" }
            $t = [regex]::Replace($t, $p, $w.With.Replace('$', '$$'), 'IgnoreCase')
        }
    }
    $t = [regex]::Replace($t, '\b(10\.\d{1,3}|192\.168|169\.254|172\.(1[6-9]|2\d|3[01]))\.\d{1,3}\.\d{1,3}\b', '<address>')
    [regex]::Replace($t, '(?i)\bfe80::[0-9a-f:%]+', '<address>')
}

# ---- a step's own frame ------------------------------------------------------------------------------------------------
# A step is Tools\pc\steps\<name>.ps1 with one parameter, -Context: a JSON file with
#   root, job (its name), step, out (the step's folder for everything it makes), options (the job's part named like the
#   step), seconds (time left), commit, engine (Unreal's folder, "" when none was found), settings (.pc\settings.json)
function Open-Step {
    param([Parameter(Mandatory)][string]$Context)
    $c = Read-Json $Context
    [void](New-Folder $c.out)
    Set-Location -LiteralPath $c.root
    $script:Step = $c
    $script:StepClock = [Diagnostics.Stopwatch]::StartNew()
    $c
}

function Get-SecondsLeft {
    # Time left for this step, less a reserve to write its result, and never more than -AtMost
    param([int]$AtMost = [int]::MaxValue)
    $left = [int]($script:Step.seconds - $script:StepClock.Elapsed.TotalSeconds - 15)
    [math]::Max(1, [math]::Min($left, $AtMost))
}

function Test-FreeSpace {
    # The owner wants 1 TB of the disk to stay free. Returns "" or what is wrong. .pc\settings.json can hold another limit,
    # "least_free_gb".
    param([Parameter(Mandatory)]$C)
    $settings = if (Test-Path -LiteralPath $C.settings) { Read-Json $C.settings } else { $null }
    $least = [double](Get-Prop $settings 'least_free_gb' 1000)
    $drive = New-Object IO.DriveInfo ([IO.Path]::GetPathRoot($C.root))
    if ($drive.AvailableFreeSpace -ge $least * 1e9) { return '' }
    'only {0:0} GB are free on drive {1}, and {2:0} GB have to stay free (or name another limit in .pc\settings.json as "least_free_gb")' -f ($drive.AvailableFreeSpace / 1e9), $drive.Name, $least
}

function Complete-Step {
    # The step's result: step.json, and the exit code 0 or 1. Facts and Files (paths under the step's folder) go into the
    # job's result.json.
    param([Parameter(Mandatory)][bool]$Ok, [Parameter(Mandatory)][string]$Summary, $Facts = @{}, [string[]]$Files = @())
    Write-Json (Join-Path $script:Step.out 'step.json') ([ordered]@{ ok = $Ok; summary = $Summary; facts = $Facts; files = @($Files) })
    Write-Note ('{0}: {1}' -f $(if ($Ok) { 'ok' } else { 'FAILED' }), $Summary)
    exit $(if ($Ok) { 0 } else { 1 })
}

function Get-LogProblems {
    # The lines of a log that say what went wrong, at most -Count, without doubles
    param([Parameter(Mandatory)][string]$Path, [int]$Count = 40,
        [string]$Pattern = '(?i)(\berror [A-Z]+\d+|\berror:|: error|fatal error|Fatal error!|^\S*\s*Error: |UnrealBuildTool failed|BUILD FAILED|Unhandled Exception|Assertion failed|Ensure condition failed|LNK\d{4}: )')
    if (-not (Test-Path -LiteralPath $Path)) { return @() }
    $seen = @{}
    $found = New-Object Collections.ArrayList
    foreach ($line in (Read-Text $Path) -split "`r?`n") {
        if ($line -notmatch $Pattern) { continue }
        $key = $line -replace '^\[[^\]]*\]\[[^\]]*\]', ''
        if ($seen.ContainsKey($key)) { continue }
        $seen[$key] = 1
        [void]$found.Add($(if ($key.Length -gt 400) { $key.Substring(0, 400) + '...' } else { $key }))
        if ($found.Count -ge $Count) { break }
    }
    @($found)
}
