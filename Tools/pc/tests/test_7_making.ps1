. (Join-Path $PSScriptRoot 'engine_world.ps1')

Test 'compile: good, an error in the code, nothing made, no compiler' {
    $w = New-EngineWorld $Dir
    $r = Invoke-Step $w 'compile' @{ game = $true }
    Expect-Step $r $true 'compiled BorderlineEditor and Borderline with 14\.50'
    Expect ($r.facts.'BorderlineEditor warnings' -eq 1) 'warnings are counted'
    Set-Fake $w @{ build = 'error' }
    $r = Invoke-Step $w 'compile'
    Expect-Step $r $false 'error C2065'
    Expect ((Read-Text (Join-Path $r.out 'errors.txt')) -match 'undeclared identifier') 'the errors come in a file of their own'
    Remove-Item -LiteralPath (Join-Path $w.pc 'Binaries') -Recurse
    Set-Fake $w @{ build = 'nothing' }
    Expect-Step (Invoke-Step $w 'compile') $false 'UnrealEditor-Borderline\.dll is missing'
    Remove-Item -LiteralPath (Join-Path $w.fake 'VS') -Recurse -Force
    Expect-Step (Invoke-Step $w 'compile') $false 'no C\+\+ compiler'
    Expect-Step (Invoke-Step $w 'compile' -Engine '') $false 'Unreal Engine 5\.9 was not found'
}

Test 'content: makes what is out of date and nothing else' {
    $w = New-EngineWorld $Dir
    Expect-Step (Invoke-Step $w 'content') $false 'the step compile makes it'
    [void](Invoke-Step $w 'compile')
    $r = Invoke-Step $w 'content'
    Expect-Step $r $true 'made Lab'
    Expect ($r.facts.Lab.things -gt 100 -and (Test-Path -LiteralPath (Join-Path $w.pc 'Content\Maps\Lab.umap'))) 'the map is there'
    Expect-Step (Invoke-Step $w 'content') $true 'everything is up to date'
    # a changed scene, a missing map or a wish makes it anew, and the old files go first
    Write-Text (Join-Path $w.pc 'Content\__ExternalActors__\Maps\Lab\0\old.uasset') 'old'
    Write-Text (Join-Path $w.pc 'Content\Maps\Other.umap') 'not ours'
    $lab = Join-Path $w.pc 'Tools\world\lab.py'
    Write-Text $lab ((Read-Text $lab).Replace('12000', '11000'))
    Expect-Step (Invoke-Step $w 'content') $true 'made Lab'
    Expect (-not (Test-Path -LiteralPath (Join-Path $w.pc 'Content\__ExternalActors__\Maps\Lab')) -and (Test-Path -LiteralPath (Join-Path $w.pc 'Content\Maps\Other.umap'))) 'old actors are gone, other maps stay'
    Expect-Step (Invoke-Step $w 'content' @{ force = $true }) $true 'made Lab'
    Expect-Step (Invoke-Step $w 'content' @{ maps = @('Nowhere') }) $false 'no such map: Nowhere'
    # failures: the map does not count as made
    foreach ($case in @('fails', 'the wall fell over'), @('silent', 'without starting the work.*SyntaxError'), @('crash', 'code 3 in the middle.*Critical error')) {
        Set-Fake $w @{ editor = $case[0] }
        Expect-Step (Invoke-Step $w 'content' @{ force = $true }) $false $case[1]
    }
    Set-Fake $w @{ editor = 'hang' }
    $r = Invoke-Step $w 'content' -Seconds 27
    Expect-Step $r $false 'stopped when the time was over'
    Expect ($r.seconds -lt 60) "it took $($r.seconds) s"
    Set-Fake $w @{}
    Expect-Step (Invoke-Step $w 'content') $true 'made Lab'
}

Test 'probe: the engine''s answers come back, also when one is bad' {
    $w = New-EngineWorld $Dir
    [void](Invoke-Step $w 'compile')
    $r = Invoke-Step $w 'probe' @{ files = @('Source\Runtime\Core\Public\CoreMinimal.h', 'Source\nothing.h') }
    Expect-Step $r $true 'answered all 6 questions'
    Expect ($r.facts.files.'Source\Runtime\Core\Public\CoreMinimal.h' -and -not $r.facts.files.'Source\nothing.h' -and $r.facts.pcg_nodes.asked -eq 1) 'files and answers'
    Set-Fake $w @{ editor = 'no nanite' }
    $r = Invoke-Step $w 'probe' @{ ask = @('names', 'mesh_import', 'substrate') }
    Expect-Step $r $false '3 of 4 questions answered\. probe\.mesh_import: RuntimeError: the mesh arrived incomplete'
    Expect ($r.facts.substrate.asked -eq 1 -and $r.facts.mesh_import -match 'incomplete') 'the good answers are kept'
}
