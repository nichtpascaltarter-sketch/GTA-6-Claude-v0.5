# Is this PC ready? Looks for Unreal 5.9, a compiler, a graphics card with ray tracing, disk space and what else a job needs.
# The results are public: classes and yes or no, never the names of the hardware.
param([Parameter(Mandatory)][string]$Context)
. (Join-Path $PSScriptRoot '..\lib\common.ps1')
. (Join-Path $PSScriptRoot '..\lib\process.ps1')
. (Join-Path $PSScriptRoot '..\lib\engine.ps1')
$c = Open-Step $Context
$bad = New-Object Collections.ArrayList     # nothing works without these
$weak = New-Object Collections.ArrayList    # worth knowing
$facts = [ordered]@{}

# ---- Unreal
$facts.engine = 'not found'
if ($c.engine) {
    $v = Read-Json (Join-Path $c.engine 'Engine\Build\Build.version')
    $facts.engine = "$($v.MajorVersion).$($v.MinorVersion).$($v.PatchVersion), change $($v.Changelist)"
    $facts.engine_folder = $c.engine
    $facts.engine_headers = Test-Path -LiteralPath (Join-Path $c.engine 'Engine\Source\Runtime\Core\Public\CoreMinimal.h')
    if (-not $facts.engine_headers) { [void]$bad.Add('the engine came without its C++ headers: add them in the Epic Games Launcher (Library, the engine''s menu, Options, Core Components)') }
    # every plugin of this engine with its label: the cloud side checks its choices against this list
    $rows = New-Object Collections.ArrayList
    [void]$rows.Add('plugin,label,on by default,category')
    foreach ($f in Get-ChildItem -LiteralPath (Join-Path $c.engine 'Engine\Plugins') -Recurse -Filter '*.uplugin' -File -ErrorAction SilentlyContinue | Sort-Object BaseName) {
        try { $p = Read-Json $f.FullName } catch { continue }
        $label = if (Get-Prop $p 'IsExperimentalVersion' $false) { 'experimental' } elseif (Get-Prop $p 'IsBetaVersion' $false) { 'beta' } else { '' }
        [void]$rows.Add(('{0},{1},{2},"{3}"' -f $f.BaseName, $label, $(if (Get-Prop $p 'EnabledByDefault' $false) { 'yes' } else { '' }), "$(Get-Prop $p 'Category' '')".Replace('"', "'")))
    }
    $facts.engine_plugins = $rows.Count - 1
    Write-Text (Join-Path $c.out 'plugins.csv') (($rows -join "`n") + "`n")
} else { [void]$bad.Add('Unreal Engine 5.9 was not found: install it with the Epic Games Launcher, or name its folder in .pc\settings.json as "engine"') }

# ---- the compiler
$k = Find-Compiler
$facts.toolset = $k.toolset; $facts.toolsets = @($k.toolsets); $facts.windows_sdk = $k.sdk
if (-not $k.toolset) { [void]$bad.Add('no C++ compiler that Unreal 5.9 supports: add "MSVC v14.50" (or 14.44) in the Visual Studio Installer') }
if (-not $k.sdk) { [void]$bad.Add('no Windows SDK 10.0.26100: add it in the Visual Studio Installer') }

# ---- the graphics card
$facts.graphics = 'not found'
try {
    $q = @(& nvidia-smi --query-gpu=memory.total,utilization.gpu,driver_version --format=csv,noheader,nounits 2>$null | Where-Object { $_ })
    if ($q.Count -gt 0) {
        $cells = $q[0].Split(',') | ForEach-Object { $_.Trim() }
        $gb = [double]$cells[0] / 1024
        $facts.graphics = if ($gb -ge 23) { '24 GB or more' } elseif ($gb -ge 15) { '16 GB or more' } elseif ($gb -ge 11) { '12 GB or more' } else { 'under 12 GB' }
        $facts.graphics_cards = $q.Count
        $facts.graphics_busy = [int]$cells[1] -gt 15
        $facts.driver_major = [int]($cells[2].Split('.')[0])
        if ($gb -lt 15) { [void]$bad.Add('the graphics card has less than 16 GB of memory') }
    }
} catch { }
if ($facts.graphics -eq 'not found') { [void]$bad.Add('no NVIDIA graphics card answered nvidia-smi') }

# ---- the rest
$drive = New-Object IO.DriveInfo ([IO.Path]::GetPathRoot($c.root))
$facts.disk_1tb_free = $drive.AvailableFreeSpace -ge 1000GB
if (-not $facts.disk_1tb_free) {
    $text = "drive $($drive.Name) has {0:0.0} TB free; the brief wants 1 TB to stay free" -f ($drive.AvailableFreeSpace / 1TB)
    if ($drive.AvailableFreeSpace -lt 300GB) { [void]$bad.Add($text) } else { [void]$weak.Add($text) }
}
$os = Get-CimInstance Win32_OperatingSystem
$facts.memory = if ($os.TotalVisibleMemorySize / 1MB -ge 60) { '64 GB or more' } elseif ($os.TotalVisibleMemorySize / 1MB -ge 30) { '32 GB or more' } else { 'under 32 GB' }
$facts.windows_11 = [int]$os.BuildNumber -ge 22000
$facts.long_paths = 1 -eq (Get-Prop (Get-ItemProperty -LiteralPath 'HKLM:\SYSTEM\CurrentControlSet\Control\FileSystem' -ErrorAction SilentlyContinue) 'LongPathsEnabled' 0)
if ($c.root.Length -gt 40) { [void]$weak.Add('the project folder has a long path; Unreal is happier with one like D:\Borderline') }
if ($c.root -match '\s') { [void]$bad.Add('the project folder''s path has a blank in it: use one like D:\Borderline') }
if ($c.root -match '(?i)OneDrive|Dropbox') { [void]$bad.Add('the project lies in a folder that is synchronised: packaging fails there') }
# Smart App Control blocks modules this PC has just compiled, now and then
$sac = Get-Prop (Get-ItemProperty -LiteralPath 'HKLM:\SYSTEM\CurrentControlSet\Control\CI\Policy' -ErrorAction SilentlyContinue) 'VerifiedAndReputablePolicyState' 0
$facts.smart_app_control = switch ($sac) { 1 { 'on' } 2 { 'evaluation' } default { 'off' } }
if ($sac -eq 1) { [void]$bad.Add('Smart App Control is on and blocks freshly compiled modules: Windows Security, App and browser control') }
$settings = if (Test-Path -LiteralPath $c.settings) { Read-Json $c.settings } else { $null }
$sample = Get-Prop $settings 'city_sample' ''
$facts.city_sample = [bool]($sample -and (Test-Path -LiteralPath (Join-Path $sample 'CitySample.uproject')))
if (-not $facts.city_sample) { [void]$weak.Add('City Sample''s folder is not known yet: name it in .pc\settings.json as "city_sample"') }
$facts.git = "$(& git --version)" -replace '^git version ', ''

Write-Json (Join-Path $c.out 'check.json') ([ordered]@{ facts = $facts; problems = @($bad); notes = @($weak) })
$summary = if ($bad.Count -gt 0) { ($bad -join '; ') } else { "Unreal $($facts.engine), compiler $($k.toolset), graphics card with $($facts.graphics)" }
if ($weak.Count -gt 0) { $summary += ' (' + ($weak -join '; ') + ')' }
Complete-Step -Ok ($bad.Count -eq 0) -Summary $summary -Facts $facts -Files 'check.json', 'plugins.csv'
