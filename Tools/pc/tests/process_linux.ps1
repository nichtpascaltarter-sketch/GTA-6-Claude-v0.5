# Stands in for lib\process.ps1 on Linux, so that the cloud side can test the runner and the steps without Windows.
# A program or batch file X is played by the PowerShell script X.ps1 next to it, when there is one (the fake engine).
if (-not $env:ComSpec) { $env:ComSpec = 'cmd.exe' }

function Join-CommandLine {
    param([Parameter(Mandatory)][string]$Program, [string[]]$Arguments = @())
    (@($Program) + @($Arguments) | ForEach-Object { if ($_ -match '\s' -or $_ -eq '') { "`"$_`"" } else { $_ } }) -join ' '
}

function Invoke-Program {
    param(
        [Parameter(Mandatory, ParameterSetName = 'Program')][string]$Program,
        [Parameter(ParameterSetName = 'Program')][string[]]$Arguments = @(),
        [Parameter(Mandatory, ParameterSetName = 'Line')][string]$Line,
        [Parameter(Mandatory)][string]$Log, [Parameter(Mandatory)][int]$Seconds,
        [string]$Directory = (Get-Location).Path, [hashtable]$Environment = @{}, [scriptblock]$Watch
    )
    if ($Line) {
        # cmd.exe /d /s /c "<file> <arguments>"
        if ($Line -notmatch '^\S+ /d /s /c "(.*)"$') { throw "not a batch line: $Line" }
        $parts = @([regex]::Matches($Matches[1], '"([^"]*)"|(\S+)') | ForEach-Object { if ($_.Groups[1].Success) { $_.Groups[1].Value } else { $_.Groups[2].Value } })
        $Program = $parts[0]; $Arguments = @($parts | Select-Object -Skip 1)
    }
    $Program = $Program.Replace('\', '/')
    if (Test-Path -LiteralPath "$Program.ps1") {
        $Arguments = @('-NoProfile', '-File', "$Program.ps1") + $Arguments
        $Program = (Get-Process -Id $PID).Path
    }
    $i = New-Object Diagnostics.ProcessStartInfo '/bin/sh'
    $i.WorkingDirectory = $Directory
    foreach ($k in $Environment.Keys) { if ($Environment[$k]) { $i.Environment[$k] = $Environment[$k] } else { [void]$i.Environment.Remove($k) } }
    # (a shell drops variables with names like ProgramFiles(x86); env hands them on)
    $odd = @($i.Environment.Keys | Where-Object { $_ -notmatch '^[A-Za-z_][A-Za-z0-9_]*$' } | ForEach-Object { "$_=$($i.Environment[$_])" })
    foreach ($a in @('-c', 'log="$1"; shift; exec env "$@" >> "$log" 2>&1 < /dev/null', 'sh', $Log.Replace('\', '/')) + $odd + $Program + $Arguments) { $i.ArgumentList.Add($a) }
    $clock = [Diagnostics.Stopwatch]::StartNew()
    $p = [Diagnostics.Process]::Start($i)
    $timedOut = $false
    while (-not $p.WaitForExit(200)) {
        if ($clock.Elapsed.TotalSeconds -ge $Seconds) { $timedOut = $true; break }
        if ($Watch -and ((& $Watch $clock.Elapsed.TotalSeconds) -eq $false)) { $timedOut = $true; break }
    }
    if ($timedOut) { $p.Kill($true); $p.WaitForExit() }
    [pscustomobject]@{ ExitCode = $p.ExitCode; TimedOut = $timedOut; Seconds = [math]::Round($clock.Elapsed.TotalSeconds, 1) }
}

function Set-KeepAwake { param([bool]$On, [switch]$Screen) }
