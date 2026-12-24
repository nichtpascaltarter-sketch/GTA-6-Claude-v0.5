# Plays the engine's own python.exe in the tests with the Python of this machine
$all = [Environment]::GetCommandLineArgs()
$a = @($all | Select-Object -Skip ([Array]::IndexOf($all, '-File') + 2))
& $(if ($env:OS -eq 'Windows_NT') { 'python' } else { 'python3' }) @a
exit $LASTEXITCODE
