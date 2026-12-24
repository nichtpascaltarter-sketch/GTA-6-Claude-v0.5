# Plays nvidia-smi in the tests: a card that is as busy as fake.json says
$fake = [IO.File]::ReadAllText((Join-Path $env:BL_FAKE 'fake.json')) | ConvertFrom-Json
$busy = if ($fake.PSObject.Properties['busy']) { $fake.busy } else { 1 }
$q = "$args"
if ($q -match 'memory\.total') { "98304, $busy, 610.12" } elseif ($q -match 'uuid') { 'NVIDIA Super 9000, 610.12, GPU-1234, 42' } else { "$busy" }
