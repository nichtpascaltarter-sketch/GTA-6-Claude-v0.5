# Plays Unreal's Build.bat in the tests: Build.bat <target> Win64 <configuration> -Project=<file> ...
$all = [Environment]::GetCommandLineArgs()
$a = @($all | Select-Object -Skip ([Array]::IndexOf($all, '-File') + 2))
$fake = [IO.File]::ReadAllText((Join-Path $env:BL_FAKE 'fake.json')) | ConvertFrom-Json
$fault = if ($fake.PSObject.Properties['build']) { "$($fake.build)" } else { '' }
$project = ''
foreach ($x in $a) { if ($x -like '-Project=*') { $project = $x.Substring(9) } }
if (-not (Test-Path -LiteralPath $project)) { Write-Output 'no project'; exit 8 }
Write-Output "Building $($a[0])..."
if ($fault -eq 'error') { Write-Output 'D:\B\Source\Borderline\Borderline.cpp(12,5): error C2065: ''foo'': undeclared identifier'; Write-Output 'Result: Failed (OtherCompilationError)'; exit 6 }
Write-Output 'D:\B\Source\Borderline\Borderline.cpp(3): warning C4996: old'
$bin = Join-Path (Split-Path -Parent $project) 'Binaries\Win64'
[void][IO.Directory]::CreateDirectory($bin)
if ($fault -ne 'nothing') { [IO.File]::WriteAllText((Join-Path $bin $(if ($a[0] -eq 'BorderlineEditor') { 'UnrealEditor-Borderline.dll' } else { 'Borderline.exe' })), 'compiled') }
Write-Output 'Result: Succeeded'
exit 0
