# Plays RunUAT.bat BuildCookRun in the tests: puts a package into the archive folder. Its game is played by unreal.ps1.
$all = [Environment]::GetCommandLineArgs()
$a = @($all | Select-Object -Skip ([Array]::IndexOf($all, '-File') + 2))
function Arg { param([string]$Name) foreach ($x in $a) { if ($x -like "-$Name=*") { return $x.Substring($Name.Length + 2) } }; '' }
$fake = [IO.File]::ReadAllText((Join-Path $env:BL_FAKE 'fake.json')) | ConvertFrom-Json
$fault = if ($fake.PSObject.Properties['package']) { "$($fake.package)" } else { '' }
if ($a[0] -ne 'BuildCookRun' -or -not (Test-Path -LiteralPath (Arg 'project'))) { Write-Output 'AutomationTool exiting with ExitCode=1 (Error_Unknown)'; exit 1 }
if ($fault -eq 'cook') { Write-Output 'LogCook: Error: Content is missing from cook'; Write-Output 'AutomationTool exiting with ExitCode=25 (Error_UnknownCookFailure)'; exit 25 }
$to = Join-Path (Arg 'archivedirectory') 'Windows'
$real = if ((Arg 'clientconfig') -eq 'Shipping') { 'Borderline-Win64-Shipping.exe' } else { 'Borderline.exe' }
foreach ($d in 'Borderline\Binaries\Win64', 'Borderline\Content\Paks', 'Engine\Binaries') { [void][IO.Directory]::CreateDirectory((Join-Path $to $d)) }
$stand = Join-Path $env:BL_FAKE 'program'
if ($fault -ne 'no exe') { foreach ($f in 'Borderline.exe', "Borderline\Binaries\Win64\$real") { Copy-Item -LiteralPath $stand -Destination (Join-Path $to $f); Copy-Item -LiteralPath (Join-Path $env:BL_FAKE 'unreal.ps1') -Destination (Join-Path $to "$f.ps1") } }
[IO.File]::WriteAllText((Join-Path $to 'Borderline\Content\Paks\pakchunk0-Windows.ucas'), ('x' * 5000))
[IO.File]::WriteAllText((Join-Path $to 'Engine\Binaries\some.dll'), 'a library')
Write-Output 'BUILD SUCCESSFUL'
Write-Output 'AutomationTool exiting with ExitCode=0 (Success)'
exit 0
