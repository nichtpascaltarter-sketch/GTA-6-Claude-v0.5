# Unreal MCP, Fab and City Sample for Unreal Engine 5.9

Checked on 24 December 2026. Nothing here was run in Unreal, because this machine has no Unreal. Each fact carries a tag and a link.

| Tag | Meaning |
|---|---|
| doc | Read on an official page for 5.9 (or on the official page of the service itself). |
| olddoc | Official page for another engine version. |
| web | Forum, blog or other page. "Search summary" means only a search result was read, not the page. |
| tested | I sent the request or ran the script here. |
| memory | My own knowledge, not confirmed. |
| conclusion | My reasoning from the facts next to it. |

## 1. What the project should do

1. Keep the game project and the asset work apart. Use the C++ game project with `AllToolsets` and `Fab` switched off, and a second Blueprint-only project for Fab downloads and MCP experiments. The reasons are the two build errors in section 2.6.
2. Do batch jobs with Python scripts and commandlets. Use MCP only where a script needs a living editor. Epic itself does not document MCP together with `-unattended` or `-RenderOffscreen`.
3. Use the PowerShell client in section 2.4. It speaks the new protocol first and the old one second. A client that only does the old handshake is reported to fail on 5.9.
4. Start the server with explicit flags and a port of your own: `-ModelContextProtocolStartServer -ModelContextProtocolPort=8123`.
5. Never let a script accept a licence. The first Fab download needs the user: one browser sign-in and one licence acceptance.
6. Take cars, people, buildings and traffic from the **City Sample project for 5.9**, not from the three smaller packs, which stop at 5.3 or 5.4.
7. Measure the City Sample cars in the editor. No source gives their polygon counts.
8. Fill gaps with Megascans (free again since November 2026), Poly Haven and ambientCG. The last two need no account.

## 2. Unreal MCP

### 2.1 Status and names

| Item | Value | Source |
|---|---|---|
| Label | **Experimental**. "APIs and data formats may change at any time." | [doc][mcp] |
| Name in the Plugins window | Unreal MCP | [doc][mcp] |
| Name in `.uproject`, code and console | `ModelContextProtocol` | [doc][mcp] |
| Plugin file | `Engine\Plugins\Experimental\ModelContextProtocol\ModelContextProtocol.uplugin` | [doc][mcp-idx] |
| Modules | `ModelContextProtocol` and `ModelContextProtocolEngine` (runtime), `ModelContextProtocolEditor` (auto-start) | [doc][mcp] |
| Needs | `ToolsetRegistry`, which is enabled automatically | [doc][mcp] |
| Tools come from | separate toolset plugins; `AllToolsets` loads every default toolset | [doc][mcp] |
| Transport | HTTP only (Streamable HTTP, with SSE streams). No stdio, no WebSocket. | [doc][mcp] |
| Address | `http://127.0.0.1:8000/mcp` | [doc][mcp] |
| Authentication | None. Any local process can call it. | [doc][mcp] |
| Order of work | One call at a time, on the game thread | [doc][mcp] |

**Epic's pages disagree about the default.** The main 5.9 page says the plugin is enabled by default and the server starts with the editor ([doc][mcp]). The 5.9 page about PCG and language models says the plugin is "disabled by default, and the server doesn't start on its own" ([doc][pcg-llm]). The release announcement says MCP "now launches automatically with the editor" ([web, Epic staff][rel59]). So name every plugin in the `.uproject` and pass the start flag.

`AllToolsets` is on by default since 5.9 Preview 2, bug UE-412135 ([web, Epic staff][prev2]). Epic's setup page still tells you to tick it yourself ([doc][mcp]).

### 2.2 Plugin entries for the C++ game project

`TargetAllowList` is a documented field of a plugin entry ([doc][pref]). Limiting MCP to the editor matters, because a cooked game, even a Shipping build, can host the server when it is started with `-ModelContextProtocolStartServer` ([doc][mcp]).

```json
"Plugins": [
  { "Name": "AllToolsets",          "Enabled": false },
  { "Name": "Fab",                  "Enabled": false },
  { "Name": "ModelContextProtocol", "Enabled": true, "TargetAllowList": [ "Editor" ] },
  { "Name": "ToolsetRegistry",      "Enabled": true, "TargetAllowList": [ "Editor" ] },
  { "Name": "EditorToolset",        "Enabled": true, "TargetAllowList": [ "Editor" ] },
  { "Name": "PythonScriptPlugin",   "Enabled": true, "TargetAllowList": [ "Editor" ] }
]
```

This block is a conclusion from the facts in this file. It was not built.

### 2.3 Settings, flags and console commands

The section name of the settings **changed**. 5.9 uses `[/Script/ModelContextProtocol.ModelContextProtocolSettings]` ([doc][mcp-set]). 5.8 used `[/Script/ModelContextProtocolEngine.ModelContextProtocolSettings]` (olddoc, [5.8 version of the same page](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ModelContextProtocolEngine/UModelContextProtocolSettings?application_version=5.8)). Most guides on the web still show the 5.8 name.

The class is stored in the category `EditorPerProjectUserSettings` ([doc][mcp-set]). Epic's list of config files says that every category is read from the project's `Config/Default<CATEGORY>.ini` ([doc][cfg]). So this file can live in the repository (conclusion):

```ini
; Config/DefaultEditorPerProjectUserSettings.ini
[/Script/ModelContextProtocol.ModelContextProtocolSettings]
bAutoStartServer=False
ServerPortNumber=8123
ServerUrlPath=/mcp
bEnableToolSearch=True
```

The editor's own copy is `Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini`, and it wins over the project file (memory). The documented way to override a value for one start is `-ini:` ([doc][cfg]):

```text
-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False
```

| Setting | Default in 5.9 | Note | Source |
|---|---|---|---|
| `bAutoStartServer` | true (5.8: false) | | [doc][mcp] |
| `ServerPortNumber` | 8000 | | [doc][mcp-set] |
| `ServerUrlPath` | `/mcp` | | [doc][mcp-set] |
| `bEnableToolSearch` | true | `tools/list` then returns four search tools only | [doc][mcp] |
| `AdditionalAllowedOrigins` | empty | localhost, 127.0.0.1 and [::1] are always allowed | [doc][mcp-set] |
| `bDumpMediaToDisk` | false | writes images to `Saved/ModelContextProtocol/` | [doc][mcp-set] |
| `MaximumProtocolVersion` | not stated | "The newest protocol version that clients can select." Names of the values are not on Epic's pages. | [doc][mcp-set] |
| `Instructions` | empty | text sent to clients | [doc][mcp-set] |

| Flag | Meaning | Source |
|---|---|---|
| `-ModelContextProtocolStartServer` | Starts the server "during editor or commandlet startup, regardless of the Auto Start Server setting" | [doc][mcp] |
| `-ModelContextProtocolPort=N` | Port 1 to 65535. An invalid value is ignored and the setting is used. | [doc][mcp] |

| Console command | Meaning | Source |
|---|---|---|
| `ModelContextProtocol.StartServer [port]` | Starts the server | [doc][mcp] |
| `ModelContextProtocol.StopServer` | Stops it and closes all sessions | [doc][mcp] |
| `ModelContextProtocol.RefreshTools` | Reads the tools again after a toolset changed | [doc][mcp] |
| `ModelContextProtocol.GenerateClientConfig ClaudeCode` | Writes `.mcp.json`; also `Cursor`, `VSCode`, `Gemini`, `Codex`, `All` | [doc][mcp] |

The bind address comes from `[HTTPServer.Listeners] DefaultBindAddress` and is 127.0.0.1. Leave it, because "any" would expose the editor to the network ([doc][mcp]). Console variables are `ModelContextProtocol.WrapPODToolResultsInObject` (true), `.ProgressIntervalSeconds` (1.0), `.PaginationPageSize` (0), `.AudioResultOggFormat` (false) and `.EnableAnalytics` (true) ([doc][mcp]).

### 2.4 Calling the server from PowerShell

**The protocol trap.** A bug report for "UE 5.9.0" from 29 November 2026 says: the server accepts `initialize` with protocol 2025-11-25, then refuses the next request with the log line `Expected protocolVersion string and clientCapabilities object in params._meta`. No tool is ever listed ([web][bug-meta]). The date is before the final release of 10 December, so a preview build is likely. I found no statement that it was fixed. Epic's 5.9 code knows both ways of choosing a version, `EProtocolVersionSelection { Initialization, RequestMetadata }` ([doc][mcp-mod]).

What the two protocol versions want from a client:

| | 2026-07-28 (new) | 2025-11-25 (old) |
|---|---|---|
| Start | No handshake. Every request stands alone. `server/discover` is optional. | `initialize`, then the notification `notifications/initialized` |
| In every body | `params._meta` with `io.modelcontextprotocol/protocolVersion` and `io.modelcontextprotocol/clientCapabilities` (both required) and `io.modelcontextprotocol/clientInfo` (should) | Nothing extra |
| Headers | `MCP-Protocol-Version: 2026-07-28`, `Mcp-Method: <method>`, and for `tools/call` also `Mcp-Name: <tool>` | `MCP-Protocol-Version: 2025-11-25` and `MCP-Session-Id` from the answer to `initialize` |
| `Accept` header | `application/json, text/event-stream` | the same |
| Errors | 400 with code -32020 (header mismatch), -32022 (version), -32602 (missing `_meta`); 404 with -32601 (unknown method) | 400 without session, 404 with an expired session |
| Source | [web, specification][spec26-http], [web, _meta fields][spec26-base] | [web, specification][spec25-http] |

The specification tells a client that knows both to send a new-style request first, and to fall back to `initialize` only if a 400 answer holds no known new-style error ([web][spec26-ver]).

**What Unreal adds.** With tool search on, `tools/list` returns `list_toolsets`, `describe_toolsets` (pass `include_schemas: true` for schemas), `describe_tools` (full schemas, names as `Toolset.Tool`) and `call_tool` ([doc][mcp]). The arguments of `call_tool` are `toolset_name`, `tool_name` and `arguments` ([web][skill-mcp]). The script below reads these names from the server, so a renaming does not break it. Epic sends a stream only when a call carries a `progressToken`; otherwise it is one JSON answer ([doc][rn59]).

**The client.** I tested it here in PowerShell 7.7.1 on Linux against a stand-in server that follows the specification, in three modes: new protocol only, old protocol with session, and the behaviour from the bug report. All three passed, also with toolsets that appear late, with streamed answers, with failing tools and with umlauts. It was **not** tested against Unreal or in Windows PowerShell 5.1.

```powershell
# Client for the MCP server inside Unreal Editor 5.8 and 5.9.
# Written for Windows PowerShell 5.1 and PowerShell 7. Tested in PowerShell 7.7.1 against a stand-in server only.
param([int]$Port = 8000)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Net.Http
$handler = New-Object System.Net.Http.HttpClientHandler
$handler.UseProxy = $false
$script:Http = New-Object System.Net.Http.HttpClient($handler)
$script:Http.Timeout = [TimeSpan]::FromMinutes(60)
$script:Url = "http://127.0.0.1:$Port/mcp"
$script:Era = $null; $script:Sid = $null; $script:Id = 0
$script:Client = @{ name = 'build-script'; version = '1.0' }

function Send-Mcp([string]$Method, [hashtable]$Params, [string]$Era, [switch]$Notify) {
    $p = @{}; if ($Params) { foreach ($k in $Params.Keys) { $p[$k] = $Params[$k] } }
    if ($Era -eq 'modern') {
        $meta = @{ 'io.modelcontextprotocol/protocolVersion' = '2026-07-28'
            'io.modelcontextprotocol/clientInfo' = $script:Client; 'io.modelcontextprotocol/clientCapabilities' = @{} }
        if ($p['_meta']) { foreach ($k in $p['_meta'].Keys) { $meta[$k] = $p['_meta'][$k] } }
        $p['_meta'] = $meta
    }
    $msg = @{ jsonrpc = '2.0'; method = $Method; params = $p }
    if (-not $Notify) { $script:Id++; $msg.id = $script:Id }
    $req = New-Object System.Net.Http.HttpRequestMessage([System.Net.Http.HttpMethod]::Post, $script:Url)
    $req.Content = New-Object System.Net.Http.StringContent((ConvertTo-Json -InputObject $msg -Depth 50 -Compress), [Text.Encoding]::UTF8, 'application/json')
    $req.Headers.ExpectContinue = $false
    [void]$req.Headers.TryAddWithoutValidation('Accept', 'application/json, text/event-stream')
    if ($Era -eq 'modern') {
        [void]$req.Headers.TryAddWithoutValidation('MCP-Protocol-Version', '2026-07-28')
        [void]$req.Headers.TryAddWithoutValidation('Mcp-Method', $Method)
        if ($Method -eq 'tools/call') { [void]$req.Headers.TryAddWithoutValidation('Mcp-Name', [string]$p['name']) }
    } elseif ($script:Sid) {
        [void]$req.Headers.TryAddWithoutValidation('MCP-Protocol-Version', '2025-11-25')
        [void]$req.Headers.TryAddWithoutValidation('MCP-Session-Id', $script:Sid)
    }
    $res = $script:Http.SendAsync($req).GetAwaiter().GetResult()
    $body = [Text.Encoding]::UTF8.GetString($res.Content.ReadAsByteArrayAsync().GetAwaiter().GetResult())
    foreach ($h in $res.Headers) { if ($h.Key -eq 'Mcp-Session-Id') { $script:Sid = @($h.Value)[0] } }
    $json = $null
    if ("$($res.Content.Headers.ContentType)" -like 'text/event-stream*') {
        foreach ($line in ($body -split "`n")) {
            if ($line.StartsWith('data:')) { $o = $line.Substring(5).Trim() | ConvertFrom-Json; if ($o.id -eq $msg.id) { $json = $o } }
        }
    } elseif ($body.TrimStart().StartsWith('{')) { $json = $body | ConvertFrom-Json }
    return [pscustomobject]@{ Status = [int]$res.StatusCode; Json = $json; Text = $body }
}

function Connect-Mcp {
    # New protocol first (one request stands alone), then the older handshake that UE 5.8 speaks.
    $r = Send-Mcp 'tools/list' @{} 'modern'
    if ($r.Json -and $r.Json.result) { $script:Era = 'modern'; return $r.Json.result.tools }
    $script:Sid = $null
    $r2 = Send-Mcp 'initialize' @{ protocolVersion = '2025-11-25'; capabilities = @{}; clientInfo = $script:Client } 'legacy'
    if (-not ($r2.Json -and $r2.Json.result)) { throw "MCP refused both protocols: $($r.Status) $($r.Text) / $($r2.Status) $($r2.Text)" }
    [void](Send-Mcp 'notifications/initialized' @{} 'legacy' -Notify)
    $script:Era = 'legacy'
    return (Invoke-Mcp 'tools/list' @{}).tools
}

function Invoke-Mcp([string]$Method, [hashtable]$Params) {
    $r = Send-Mcp $Method $Params $script:Era
    if (-not $r.Json) { throw "MCP $Method : HTTP $($r.Status) $($r.Text)" }
    if ($r.Json.error) { throw "MCP $Method : $($r.Json.error.code) $($r.Json.error.message)" }
    return $r.Json.result
}

function Invoke-McpTool([string]$Name, [hashtable]$Arguments) {
    $res = Invoke-Mcp 'tools/call' @{ name = $Name; arguments = $Arguments }
    $text = (@($res.content) | Where-Object { $_.type -eq 'text' } | ForEach-Object { $_.text }) -join "`n"
    if ($res.isError) { throw "Tool $Name failed: $text" }
    return $text
}

function Wait-Mcp([string[]]$Toolsets, [int]$TimeoutSec = 900, [int]$PauseSec = 3) {
    # The server answers before all toolsets are registered, so wait until the needed ones are listed.
    $end = (Get-Date).AddSeconds($TimeoutSec); $last = 'no answer yet'
    while ((Get-Date) -lt $end) {
        try {
            if (-not $script:Era) { $script:Tools = Connect-Mcp }
            $list = Invoke-McpTool 'list_toolsets' @{}
            $missing = @($Toolsets | Where-Object { $list -notlike "*$_*" })
            if ($missing.Count -eq 0) { return $list }
            $last = 'missing: ' + ($missing -join ', ')
        } catch { $last = $_.Exception.Message; $script:Era = $null }
        Start-Sleep -Seconds $PauseSec
    }
    throw "MCP server not ready after $TimeoutSec s ($last)"
}

function Invoke-UeTool([string]$Toolset, [string]$Tool, [hashtable]$Arguments) {
    # Reads the argument names of call_tool from the server instead of assuming them.
    $names = @((@($script:Tools) | Where-Object { $_.name -eq 'call_tool' }).inputSchema.properties.PSObject.Properties | ForEach-Object { $_.Name })
    $ts = $names | Where-Object { $_ -match 'toolset' } | Select-Object -First 1
    $tn = $names | Where-Object { $_ -match 'tool' -and $_ -notmatch 'toolset' } | Select-Object -First 1
    $ar = $names | Where-Object { $_ -match 'arg|param|input' } | Select-Object -First 1
    if (-not $Arguments) { $Arguments = @{} }
    return Invoke-McpTool 'call_tool' @{ $ts = $Toolset; $tn = $Tool; $ar = $Arguments }
}

function Get-UeToolsetHelp([string]$Toolset) {
    # Returns names, descriptions and argument schemas of one toolset. 5.9 has describe_toolsets, 5.8 has describe_toolset.
    $t = @($script:Tools) | Where-Object { $_.name -like 'describe_toolset*' } | Select-Object -First 1
    if (-not $t) { throw 'The server has no describe_toolset tool. Is tool search switched off?' }
    $a = @{}
    foreach ($q in $t.inputSchema.properties.PSObject.Properties) {
        if ($q.Name -match 'schema') { $a[$q.Name] = $true }
        elseif ($q.Name -match 'toolset') { if ($q.Value.type -eq 'array') { $a[$q.Name] = @($Toolset) } else { $a[$q.Name] = $Toolset } }
    }
    return Invoke-McpTool $t.name $a
}
```

Use it like this (start line not tested with Unreal):

```powershell
$UE   = 'C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$Proj = 'D:\Work\Intake\Intake.uproject'; $Log = 'D:\Work\logs\mcp-editor.log'; $Port = 8123
$line = "`"$Proj`" -ModelContextProtocolStartServer -ModelContextProtocolPort=$Port " +
        "-RenderOffscreen -unattended -nosplash -nosound -NoLiveCoding -abslog=`"$Log`""
$ed = Start-Process -FilePath $UE -ArgumentList $line -PassThru
$null = $ed.Handle                      # without this line ExitCode can stay empty (memory)
. .\UnrealMcp.ps1 -Port $Port
Wait-Mcp @('EditorToolset.EditorAppToolset', 'EditorToolset.LevelToolset') 1800
Get-UeToolsetHelp 'EditorToolset.LevelToolset'     # exact tool names and arguments; save this once per toolset
Invoke-UeTool 'EditorToolset.EditorAppToolset' 'ExitEditor' @{ bDiscardUnsavedChanges = $true }
if (-not $ed.WaitForExit(120000)) { Stop-Process -Id $ed.Id -Force }
"Exit code: $($ed.ExitCode)"
```

Pitfalls:

- The server answers before the toolsets are there. In one 5.8 log the count went from 1 to 52 toolsets while clients were already connected ([web][codex]). `Wait-Mcp` waits for the toolsets you name.
- Failures can come back as normal text. In a log of 1,477 calls only one was marked as an error, although others had failed ([web][codex], 5.8). Check the text and the result, not only `isError`.
- Epic says clients should not send overlapping calls, and tells you to split long work such as Live Coding builds or automation runs into shorter calls ([doc][mcp]).
- The result of `initialize` names the editor's process ID, engine version and project under `_meta["com.epicgames.unrealengine/instance"]` ([doc][mcp]). Use it to make sure you reached the right editor.
- `ExitEditor` in `EditorToolset.EditorAppToolset` closes the editor; set `bDiscardUnsavedChanges` when needed ([doc][mcp]).
- An unnamed new map cannot be saved. A Save As dialog froze one user's connection on 5.8.3 ([web][voyager]). Always create maps under a path.
- Windows PowerShell 5.1 may refuse JSON answers above about 2 MB (memory). Ask for one toolset at a time, or use PowerShell 7.
- For more detail in the log, use `-LogCmds="LogModelContextProtocol Verbose"` (memory) or type `Log LogModelContextProtocol Verbose` in the console ([doc][mcp]).

### 2.5 Unattended, offscreen, commandlet

| Way to run | What is known | Source |
|---|---|---|
| Editor with `-unattended` | Epic's MCP page does not mention it (I searched its text). Epic's flag list says it disables "UI pop-ups and other dialogs". | [doc][mcp], [doc][cmd] |
| Editor with `-RenderOffscreen` | Not mentioned on the MCP page. Epic's flag list only says "Render off screen." | [doc][mcp], [doc][cmd] |
| Both together | A third-party MCP project starts its headless editor with `-RenderOffscreen -unattended -nosplash` by default. | [web, search summary][ivan] |
| Without `-unattended` | One setup guide advises to leave `-unattended` out for MCP sessions, because it hides dialogs from the agent. For runs without a person this argues for keeping it (conclusion). | [web, search summary][buildworld] |
| `-nullrhi` | Epic's list: "run UE headless". It draws nothing, so screenshots cannot work (conclusion). One project reports that `-nullrhi` died at startup, that `-RenderOffscreen -NoShaderCompile` hit an assertion, and that only `-RenderOffscreen` with shader compiling worked. | [doc][cmd], [web, search summary][vibe720] |
| Commandlet | The server does **not** start by itself. With `-ModelContextProtocolStartServer` it starts. | [doc][mcp] |
| Commandlet, exit code | On 5.8.4 it worked for read-only calls, but the commandlet ended with exit code 1 because of a logged error. Not checked on 5.9. | [web][liuli] |
| Dialog or slow task open | The server class has `IsExecutionBlockedByModalOrSlowTask()` and `TickDuringModalLoop()`, so a call can be refused while a dialog is open. | [doc][mcp-srv] |

A developer who has MCP switched on in a 5.9 game still does most editor work with Python in a commandlet, and takes screenshots with `-RenderOffscreen -Deterministic -fps=30` ([web][rail]). Two of his notes help here: `spawn_actor_from_object` spawned nothing in the commandlet, so spawn by class and set the mesh afterwards; and `set_lods` returned -1 until the script loaded the `StaticMeshEditor` module.

### 2.6 Known problems on 5.9 that hit a C++ project

| Problem | Who is affected | Way out | Source |
|---|---|---|---|
| A blank C++ project does not build: `Two headers with the same name is not allowed` for `CustomizableObjectSkeletalMesh.h` (`MuCO` and `MuR` folders of the Mutable plugin), `Result: Failed (OtherCompilationError)` | One report, 24 December 2026, launcher build of 5.9, with `AllToolsets` on | Switch `AllToolsets` off in the `.uproject` (the reporter's way out) | [web][bug-mutable] |
| `Plugin 'Fab' does not list plugin 'ToolsetRegistry' as a dependency` | 5.9.0 with Fab 0.0.23 | Only a warning. A blank C++ project still built. | [web][bug-fab59] |
| `Expecting to find a type to be declared in a module rules named 'FabToolset'`, `RulesError` | 5.8.4 after the Fab plugin updated itself to 0.0.22 | Build with `-DisablePlugin=Fab`, or switch Fab off in the project. No report for 5.9 found, but the plugin updates itself apart from the engine. | [web][bug-fab] |
| Cooking ends with an error when a project lists a plugin folder in `DirectoriesToNeverCook` (UE-413659) | 5.9 Preview 2 with `AllToolsets`; final state unknown | Switch `AllToolsets` off or remove the plugin path | [web, Epic staff][prev2] |
| Packaging fails because the cook also starts the MCP server on the same port | 5.8.0 with auto-start on | 5.9 commandlets no longer start it. Keep `bAutoStartServer=False` anyway. | [web][bug-cook], [doc][mcp] |
| The engine install holds only the core parts | 5.8 or 5.9 installed with an Epic Games Launcher older than 0.132.0 | Launcher: three dots next to Launch, "Manage modules and plugins", enable "Engine Source" and "Templates & Feature Packs" | [web, Epic staff][rel59] |
| `BlueprintDslToolset.Diff` crashes the editor on a revision loaded from source control | 5.9.0 | Do not use that call | [web][bug-diff] |

About the header error: Epic's 5.8 pages list the header in the public `MuCO` folder, and the 5.9 pages no longer do ([olddoc][mut58], [doc][mut59]). A file left over from an older install that was updated in place is therefore a likely cause (conclusion). A script can check the PC before the first build:

```powershell
$ue = 'C:\Program Files\Epic Games\UE_5.9'
Get-Content "$ue\Engine\Build\Build.version"                                    # engine version and changelist
(Get-Content "$ue\Engine\Plugins\Fab\Fab.uplugin" -Raw | ConvertFrom-Json).VersionName
Get-ChildItem "$ue\Engine\Plugins\Mutable" -Recurse -Filter CustomizableObjectSkeletalMesh.h |
    ForEach-Object { $_.FullName }                                              # two paths = the header error
```

The final 5.9.0 launcher build is changelist 61469031 ([web][bug-diff]). I found no 5.9.1 up to 24 December; Epic only announces fixes "in 5.9.1" ([web, Epic staff][rel59]).

## 3. Toolsets in 5.9

Naming: C++ toolsets are `<Plugin>.<Class>` without the `U`, for example `EditorToolset.LevelToolset`. Python toolsets use their module path, for example `geometry_toolset.geometry_ops.GeometryTools` ([doc][mcp]).

**Labels.** The release notes put "Experimental" on these: Performance Toolsets, Production Toolsets (source control, World Partition, Game Features, Input, Navigation, MetaSound, Texture Graph, Media), UI Toolsets, the Unreal Insights MCP server (`UnrealInsightsMCP`), the Fab Agent API and MCP, and the wider Python scripting toolset ([doc][rn59]). The page for `PCGToolset` says Experimental ([doc][pcgts-idx]). For `EditorToolset`, `AllToolsets`, `ToolsetRegistry` and `FabToolset` I found no page of their own in Epic's plugin index, so I found no label for them (tested: the pages answer as empty).

The table lists toolset classes from Epic's Python API pages for 5.9. The page of a class is `https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/<Class>?application_version=5.9` (doc; example: [EditorAppToolset][py-app]). Epic's pages describe the class but mostly do not list the tools. Ask `describe_toolsets` on the PC for the tools and their arguments.

| Plugin (name for `.uproject`) | Toolset classes | Use for this project |
|---|---|---|
| `EditorToolset` | Actor, Asset, CurveAtlas, CurveTable, DataAsset, DataTable, EditorApp, Level, MaterialInstance, Material, Object, Primitive, SkeletalMesh, SoundWave, StaticMesh, StringTable, Texture, UndoHistory, UserDefinedEnum, UserDefinedStruct (each + `Toolset`); also `PythonScriptingTools`, `BlueprintDiffTools` | Import, levels, materials, Python |
| `SceneCaptureToolset` | `SceneCaptureToolset` | Screenshots and MP4 of the game or editor view |
| `PerfToolset` | `CsvProfilerToolset`, `GpuProfilerToolset`, `MemoryToolset`, `StatsToolset` | Frame times, GPU profile |
| `AutomationTestToolset` | `AutomationTestToolset` | Start tests, read results |
| `ConfigSettingsToolset` | `ConfigSettingsToolset` | Read and write settings |
| `PCGToolset`, `PCG` | `PCGToolset`, `PCGSpatialToolset`, `PCGEditorSubsystem` | Build and run PCG graphs |
| `LiveCodingToolset` | `LiveCodingToolset` | Compile C++ in a running editor |
| `NiagaraToolsets` | `NiagaraToolset` | Effects |
| `MetaSoundToolset` | Authoring, Discovery, Inspection | Sound graphs |
| `NavMeshToolset`, `StateTreeToolset`, `AIModuleToolset` | NavMesh, StateTree, BehaviorTree, EnvironmentQuery | Characters |
| `AnimBlueprintToolset`, `IKRig`, `MetaHumanToolset`, `AnimationAssistantToolset` | AnimBlueprintDsl, five IK Rig toolsets, MetaHuman, SequencerDirector | Animation |
| `PhysicsToolsets`, `GeometryToolset` | `PhysicsAssetToolset`, `GeometryTools` | Physics assets, mesh editing |
| `InputToolset`, `CommonUIToolset`, `MVVMToolset`, `WidgetFinder` | one each | Input and UI |
| `GASToolsets`, `GameplayTagsToolset`, `GameFeaturesToolset`, `DataRegistryToolset` | gameplay data | Game logic data |
| `FileSystemToolset`, `ShellToolset`, `PluginToolset`, `CheatsToolset` | one each | File access, shell, plugins, cheats |
| `Fab` | `FabToolset` | See section 4 |
| Others | `BlueprintToolsets`, `SlateInspectorToolset`, `RewindDebuggerToolset`, `TextureGraphToolset`, `MediaToolset`, `WorldConditionsToolset`, `ChaosClothAssetToolset`, `CaptureManagerToolset`, `DataflowAgent`, `KnowledgeBaseToolset`, `AgentPluginToolset`, `WidgetStaticAnalysisToolset`, `AIAssistant`, `ToolsetRegistry` (`AgentSkillToolset`) | |

One outside count on a 5.9 preview gives 137 toolsets and about 2,070 tools in the source, of which about 540 are in plugins that are on by default ([web][vibe-tools]). The same page names tools such as `SceneCaptureToolset.CaptureGameViewport`, `PerfToolset.GetFrameTimings`, `AutomationTestToolset.RunTests` and `ConfigSettingsToolset.SetSectionProperties`.

**Python through MCP.** `PythonScriptingTools` in `EditorToolset` has `execute_python`, `search_symbols`, `get_symbol`, `grep_stubs` and `read_me` ([doc][py-agents]). It needs the Python Editor Script Plugin. The value of the last expression comes back as the result, and `print` goes to the Output Log. For many objects it is far quicker than single calls: Epic's page for UEFN measures 1,000 cubes at about 200 s with single calls and about 5 to 14 s with one script ([doc for UEFN][uefn-py]).

Rules for these scripts: all imports at the top, no `from x import *`, and other tools are called with `await call_tool(name, **arguments)` ([doc][py-agents]).

**Own tools.** A Python toolset is a class in the `Content/Python` folder of any plugin. It derives from `unreal.ToolsetDefinition` and has the decorator `@unreal.uclass()`. Each tool has `@toolset_registry.tool_call(mode=unreal.ToolAccessMode.READ)` (or `WRITE`, `EXECUTE`) and `@staticmethod`. Type hints and the text under each function become the tool's description. The plugin's `init_unreal.py` registers it ([doc][py-agents]):

```python
from toolset_registry.registration import Registration
import city_tools                                      # your module in Content/Python
_registration = Registration([city_tools.CityTools])
_registration.register()
```

Errors that such a tool raises reach the client as tool errors ([doc][py-agents]). That is safer than engine tools that report a failure as normal text (conclusion).

**Epic's own advice on trust.** Epic calls PCG work with language models "supervised collaborations … rather than fully autonomous execution" ([doc][pcg-llm]).

## 4. Fab from scripts

### 4.1 Fab plugin and toolset

| Item | Fact | Source |
|---|---|---|
| Plugin | `Engine\Plugins\Fab\Fab.uplugin`, on by default. The page gives no Production-Ready, Beta or Experimental label. | [doc][fab-idx] |
| Works without sign-in | `search_fab_listings`, `search_fab_sellers` | [doc][fabts] |
| Needs sign-in | `get_fab_listing_details`, `search_fab_my_library`, `install_fab_listing` | [doc][fabts] |
| Sign-in | `fab_sign_in` opens a browser | [doc][fabts] |
| Installs | Formats `unreal-engine` (asset packs and code plugins), `glb`, `gltf`, `fbx`, `converted-files`, `metahuman`. Free content installs without adding it to the library first. | [doc][fabts] |
| Licence | The first install under a licence that was not accepted yet asks the user to accept it in the Fab plugin, once per licence. | [web, Fab news][fabnews] |
| Not possible | Buying, claiming and publishing | [web, Fab news][fabnews] |
| Label | "Fab Agent API and MCP" is Experimental | [doc][rn59] |

The C++ interface `IFabModule` tells more about unattended use ([doc][ifab]):

- `SignIn()` opens the browser. It is "only needed once per machine"; after that the saved sign-in is restored silently.
- `EnsureSignedIn` never opens a browser. The token lives 120 minutes.
- `EFabSignInResult::Unavailable` means there is no Epic Online Services platform, "such as a commandlet". So Fab installs need a real editor (conclusion).
- `InstallAsset` returns at once. Poll `GetListingOperationStatus` (Downloading, Paused, Installing, Succeeded, Failed, Cancelled).
- `InstallProject(DownloadUrl, Metadata, ParentDirectory, ProjectName)` exists for complete projects. The toolset does not list complete projects among its formats, so City Sample goes through the Epic Games Launcher or the Fab window (conclusion).

What the user has to do by hand, once: sign in to Fab in the editor's browser window, accept Fab's licence, and add City Sample for 5.9 to a folder through the launcher.

### 4.2 Fab Agent API (plain HTTP)

Fab describes it in [llms.txt](https://www.fab.com/llms.txt). I tested search and details on 24 December 2026 without an account. I never called the download route.

| Route | Use |
|---|---|
| `GET https://www.fab.com/p/agents/listings/search` | `q`, `asset_formats`, `min_unreal_engine_version`, `max_unreal_engine_version` (`UE_5.9`), `is_free`, `licenses`, `sellers`, `is_ai_forbidden`, `sort_by`, `count` 1 to 24, `cursor` |
| `GET /p/agents/listings/{uid}` | Details, versions, technical text, licence tiers |
| `GET /p/agents/listings/{uid}/download-info` | `asset_format`, for Unreal also `platform` and `engine_version`; returns signed links with an expiry time |
| `GET /p/agents/sellers/search` | Seller IDs |

```powershell
$u = 'https://www.fab.com/p/agents/listings/search?q=palm&asset_formats=fbx&is_free=true&is_ai_forbidden=false&count=24'
foreach ($x in (Invoke-RestMethod -UseBasicParsing -Uri $u).results) {
    $f = $x.assetFormats | Where-Object { $_.assetFormatType.code -eq 'fbx' } | Select-Object -First 1
    '{0} | {1:N0} MB | {2}' -f $x.title, ($f.fileSizesRange.upper / 1MB), $x.fabUrl
}
```

This snippet was run here (tested). It prints text lines on purpose: without a real console, PowerShell can print object tables as empty lines, which happened in my test.

- File sizes (`fileSizesRange`) are only in the search answer, and `isAiForbidden` is only in the details answer. The search filter `is_ai_forbidden=false` works (tested).
- Limits: 500 searches per hour without an account, 60 details per minute, 30 download infos per minute. A 429 answer carries `Retry-After`.
- The download route needs `user_accepted_eula=true`. Fab allows this only after **the user** has read and agreed to the licence, once per project and per agreement. A script must not set it by itself.
- Unreal-format items return a manifest for Epic's download system, not a ZIP file. FBX and glTF items return normal files.
- Observed: `is_free=false` still returns free items, and with `sort_by` the search word hardly narrows the result. Filter the answers yourself (tested).

## 5. City Sample

### 5.1 Listings on Fab (tested on 24 December 2026)

| Listing | Engine versions | Form | Last update | `isAiForbidden` |
|---|---|---|---|---|
| [City Sample][cs] | 5.0 to **5.9** | Complete project, Windows, Linux, Mac | 10 Dec 2026 | false |
| [City Sample Buildings][csb] | 5.0 to 5.4 | Asset pack | 12 Mar 2025 | **true** |
| [City Sample Vehicles][csv] | 5.0 to 5.3 | Asset pack | 11 Nov 2026 | false |
| [City Sample Crowds][csc] | 5.0 to 5.3 | Asset pack | 11 Nov 2026 | false |

All four are free in both licence tiers. The three packs carry the sentence "UE-Only Content - Licensed for Use Only with Unreal Engine-based Products". The main listing does not show that sentence, but its assets are the same, so treat it as Unreal-only too (conclusion).

**Size.** Epic gives none. One user measured the 5.8 version at about 96 GB to download and 205.58 GB on disk ([web][incrypted]). The same guide warns that the launcher can preselect an older engine version, and that the PCG levels are then missing.

**Computer.** Epic suggests a 12-core CPU at 3.4 GHz, 64 GB of memory and an RTX 2080 or better with DirectX 12 ([doc][cs-doc]). The page has no Production-Ready, Beta or Experimental label.

### 5.2 What it holds

| Part | Content | Source |
|---|---|---|
| City | Big City of about 4 x 4 km, and `Small_City_LVL` | [doc][cs-doc] |
| Buildings | 24 kits, 44 example buildings, 2,333 meshes, 22 props, 28 master materials, 5,707 material instances, 2,558 textures at 2K, 4K and 8K (virtual textures with UDIM), Nanite | [tested, listing][csb] |
| Vehicles | 13 drivable vehicles. The listing names sedan, coupe, SUV, hatchback, sports car, pickup, semi, garbage truck, taxi, bus and delivery van. Nanite and collision. The fields for mesh and texture counts are empty. | [tested, listing][csv] |
| People | 12 heads, 10 grooms, 6 bodies, 10 accessories, over 100 clothing meshes, 60 fabric patterns. Adapted from MetaHumans. | [tested, listing][csc] |
| Systems | World Partition, Nanite, Lumen, Virtual Shadow Maps, Mass AI traffic and crowd, Chaos vehicles and damage, Niagara, MetaSounds city sound | [doc][cs-doc] |
| PCG city | Plugin `CitySamplePCG` since 5.8 | [tested, listing][cs] |

**Polygon counts of the cars: I found no source.** Measure them with this script. The functions are in Epic's 5.9 Python pages ([StaticMesh][py-sm], [SkeletalMeshEditorSubsystem][py-skm]). The script itself was not run, and the folder must be checked first. For Nanite meshes the last column is the real detail; the LOD0 number only counts the simple stand-in mesh (memory). `-run=pythonscript -script=` is Epic's documented way without the editor window; the other way, `-ExecutePythonScript=`, opens the full editor and also needs the plugin "Editor Scripting Utilities" ([doc][py-doc]).

```python
# UnrealEditor-Cmd.exe D:\Work\CitySample\CitySample.uproject -run=pythonscript -script="D:\Work\count_cars.py" -unattended -nosplash
import csv, unreal
ROOT = '/Game/Vehicle'          # check the real folder first, for example with unreal.EditorAssetLibrary.list_assets('/Game')
sk = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
with open(r'D:\Work\logs\cars.csv', 'w', newline='') as f:
    w = csv.writer(f); w.writerow(['asset', 'type', 'triangles or vertices LOD0', 'Nanite triangles'])
    for path in unreal.EditorAssetLibrary.list_assets(ROOT, recursive=True):
        a = unreal.EditorAssetLibrary.load_asset(path)
        if isinstance(a, unreal.StaticMesh):
            w.writerow([path, 'static', a.get_num_triangles(0), a.get_num_nanite_triangles()])
        elif isinstance(a, unreal.SkeletalMesh):
            w.writerow([path, 'skeletal (vertices)', sk.get_num_verts(a, 0), ''])
```

### 5.3 Traffic and people

- The traffic plugin is part of the City Sample project, not of the engine. Epic's plugin index for 5.9 has no `MassTraffic`, and the 5.9 release notes do not mention it (tested: I searched both texts). `ZoneGraph`, `MassCrowd` and `ChaosVehiclesPlugin` are engine plugins with the label Experimental ([doc, plugin index][plugidx]).
- Names from Epic's setup guide: `CityTrafficBuilder_BP`, `FreewayTrafficBuilder_BP`, `BP_MassTrafficIntersectionSpawner`, `BP_MassTrafficParkedVehicleSpawner`, `WBP_CitySampleZoneGraphBuilder`, and the data assets `CitySampleSmallCityParkingSpaces` and `CitySampleSmallCityTrafficLights` under `Content/AI/Traffic` ([doc][cs-qs]).
- Epic builds the city's distant versions with `-run=WorldPartitionBuilderCommandlet -AllowCommandletRendering -Builder=WorldPartitionHLODsBuilder` ([doc][cs-qs]).
- One developer reports that the traffic of a packaged 5.8 build jams after about ten minutes, and names larger physics distances and the far vehicle mesh in the cook as cures ([web][jam]).

### 5.4 The PCG city (the newer sample)

There is no separate Fab listing for it. It lives in the City Sample project from 5.8 on ([doc][cs-pcg], [tested, listing][cs]).

| Fact | Source |
|---|---|
| Demo level `L_CitySamplePCG_demo`: 3 x 3 km, 18 graphs that depend on each other, among them terrain, districts, roads, highways, lots, ground, parking, buildings, rooftops and an outer forest | [doc][cs-pcg] |
| "within a few minutes" for a full regeneration | [doc][cs-pcg] |
| **No traffic, no pedestrians and no traffic lights.** You can only walk and fly. | [doc][cs-pcg] |
| Streaming is off by default; each graph has an option for partitioning | [doc][cs-pcg] |
| 27 building style codes for Chicago, New York and San Francisco. None for Miami or another tropical city. | [doc][cs-pcg] |
| Epic's steps for driving it through MCP | [doc][cs-mcp] |
| It uses the `PCGPrimitives` plugin, label **Experimental** | [doc][pcgprim] |
| PCG itself is production-ready since 5.7 | [web][pcg-prod] |

**Two ready building blocks matter for a city made from map data** ([doc][cs-pcg]):

- `Assign_CitySample_Buildings` takes **building footprints as splines**. It raises each one to a height between a minimum and a maximum, or to the value in the attribute `@data.MaxHeight`. A text value picks the style; without it the style is random. It needs the subgraph `/CitySamplePCG/PCG/Primitives/Buildings/Subgraphs/LoadCitySampleData` as second input.
- `Assign_ShapeGrammarDefinition` lays meshes along a spline. Ready definitions for a sidewalk, a road and a highway lie in `/CitySamplePCG/PCG/DataAssets/Roads`. The parked cars at the kerb are part of the sidewalk definition ([doc][cs-mcp]).
- Most styles are modelled on buildings from before 1930. The later ones are `CHF` (1950s), `SFC` (1960s, white concrete), `CHH` and `CHJ` (1970s), `SFD` (1970s, black glass) and `SFE` (1980s, glass and white stone).

Other Epic projects with PCG on Fab (all tested, all for 5.9, all with `isAiForbidden` = true):

| Sample | Content |
|---|---|
| [Electric Dreams Env][ede] | Jungle, seven PCG levels, 5.2 to 5.9 |
| [Cassini Sample][cassini] | Shape grammar, GPU PCG, 650 MB, 5.5 to 5.9 |
| [Project Titan][titan] | 8 x 8 km open world, 5.5 to 5.9 |

### 5.5 Moving assets to 5.9 or into the game project

1. Prefer the 5.9 build of the City Sample project. It already holds cars, people, buildings and traffic, so no version jump is needed (conclusion). It also avoids the AI flag on the separate Buildings pack.
2. If only an old version is at hand, open it with "Open a Copy", then "Convert" ([doc][upg]).
3. Move single assets with their dependencies by script. The function is documented for 5.9 ([doc][py-at], [doc][py-mo]); the call itself was not run:

```python
import unreal
opts = unreal.MigrationOptions(prompt=False, ignore_dependencies=False,
                               asset_conflict=unreal.AssetMigrationConflict.SKIP, orphan_folder='')
unreal.AssetToolsHelpers.get_asset_tools().migrate_packages(
    ['/Game/Vehicle/PATH_OF_ONE_CAR'], r'D:\Work\Game\Content', opts)
```

Known problems:

| Problem | Way out | Source |
|---|---|---|
| Migrating crashed when assets outside `/Game` were included (`/Niagara`, `/BrokenGlassEffects`) | Leave out everything outside `/Game` | [web][mig1] |
| Vehicle Blueprints break | Switch on the Chaos Vehicles plugin in the target project first | [web][mig2] |
| `BP_Crowd_Character` shows a "Get Safe Copy" error | Repair the node by hand | [web][mig3] |
| Packaging the whole project on 5.4 failed with hundreds of errors | Move only the assets you need | [web][mig4] |

## 6. Licences in short

I am not a lawyer, and I could not read every original. Epic's pages at `unrealengine.com/eula` refuse automated access (tested: 403). The full text of the Fab licence is not in the page that `fab.com/eula` delivers to a script; only Fab's own summary is. Where I rely on quotes in a forum, the tag says `web`. **The user should read both licences once before the game is released.**

| Question | Fab Standard Licence | "UE-Only Content" (City Sample) |
|---|---|---|
| Use in a game that is sold | Yes | Yes, in a product based on Unreal Engine |
| May assets be changed | Yes | Yes, by the same Fab terms, if these apply to the listing (conclusion) |
| May they be shipped | Only built into the game, not as loose files. The quoted text wants the project to make extraction hard. | the same |
| Pass files on alone, even for free | No | No |
| Share with helpers | Yes, privately. **Never put the files into a public repository.** | the same |
| Other engines | Yes, any compatible tool | **No**, only Unreal Engine and products based on it |
| Naming the author | Not needed | Not needed (but see the Unreal notice below) |
| Sources | [doc, Fab summary][fabeula], [web, quoted text][fab-quote] | [tested, listing][csv], [web, quoted text][ueonly], [olddoc, PDF][ueold] |

- **Tiers.** "Personal" is for people and companies with up to 100,000 US dollars of revenue in the last 12 months; above that it is "Professional". Both give the same rights ([doc][fab-lic]). City Sample is free in both (tested).
- **Which text rules a pack.** Some Epic listings show the Unreal-only sentence and Fab's Standard Licence at the same time ([web][two-lic]). Follow the stricter one (conclusion).
- **Names and brands.** I found no clause that forbids changing signs, names or car badges, and changing assets is allowed. Epic's licence gives no right to use Epic's own names and logos, such as MetaHuman ([web, engine licence hosted on Steam][steam-eula]). Take out names that come from The Matrix (conclusion).
- **Credits.** If the game shows credits, the engine licence asks for the sentence "[Product name] uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere." and for "Unreal® Engine, Copyright 1998 – xxxx, Epic Games, Inc. All rights reserved." ([web, a version from before October 2026][steam-eula]).
- **AI training.** Fab lets sellers set a "NoAI" tag. Such content "must not be used for generative AI data collection" ([doc][fab-lic]). A quoted clause also forbids use in datasets and as training input ([web][noai]). Building a game with an AI assistant is not training, but do not feed pictures or files of NoAI assets into image or 3D generators (conclusion). City Sample Buildings, Electric Dreams, Cassini and Project Titan carry the tag (tested).
- **The engine licence changed in autumn 2026.** Two articles report: the ban on AI training was removed on 30 October 2026, and the version of 10 December 2026 allows AI agents, with the licensee responsible for them. The royalty stays 5 percent above the first million US dollars per product, or 3.5 percent with "Launch Everywhere with Epic" ([web][eula1], [web][eula2]). Fab assets keep their own terms ([web][eula3]).

## 7. Megascans and Megaplants

| Library | State on 24 December 2026 | Source |
|---|---|---|
| Megascans | **Free again** since 5 November 2026. Quixel names no end date. All 168 items I sampled were free. | [web, Quixel][qnews], tested |
| Megaplants | Free. All 50 items were free. | [web, Quixel][quixel], tested |
| AI training | Quixel now allows it for both | [web, Quixel][qnews] |
| Other engines | Megascans are "compatible with any engine" | [web, Quixel][quixel] |

- Single Megascans come as FBX, glTF and textures, without an Unreal format, so an import script is needed. Whole scene packs exist for Unreal up to 5.9, for example [Roadside Construction][ms-road] (tested).
- Megaplants reach engine version 5.8, none lists 5.9 yet (tested). They need the plugins "Procedural Vegetation Editor" and "Nanite Foliage", both Experimental. Fab's text says: "We do not recommend shipping projects with Experimental features" ([tested, listing][mp1]). There are no palms among them (tested).

**Free palms**, because neither Megaplants, Poly Haven nor ambientCG has any. All allow AI use (`isAiForbidden` = false) and have FBX files (tested):

| Item | Maker | FBX size |
|---|---|---|
| [Alexandra Palm][palm1] | Quixel Megascans | 7 to 105 MB |
| [Tropical Palm][palm2] | Quixel Megascans | 4 to 39 MB |
| [Chinese Fan Palm](https://www.fab.com/listings/baaece72-6e2b-4fef-a8b9-de5c0f244a43) | Quixel Megascans | 6 to 139 MB |
| [Fan Palm](https://www.fab.com/listings/4638a214-4d9a-416d-b139-4d36f205eb30) | Quixel Megascans | 4 to 108 MB |
| [Cane Palm](https://www.fab.com/listings/aad9e23d-fa3b-457f-8edb-9f40473fa78f) | Quixel Megascans | 4 to 97 MB |
| [Palm Tree Trunk](https://www.fab.com/listings/1870d7ea-7260-4657-8c71-5f8e09ff8a63), five scans | Quixel Megascans | 2 to 420 MB |
| [Realistic Palm Model][palm3] | Next Spring | 52 MB, 350,000 polygons |
| [Tropical Palm Trees Pack](https://www.fab.com/listings/4d8330f8-f559-4bf0-b762-faacc7f0f3a2), five models | ProngeR | 126 MB |

The Megascans listings give no height and no polygon count. Megascans plants are often small, so I cannot say whether there is a tall street palm among them. Look at them before planning a street with them.

## 8. Free sources without an account

### 8.1 Comparison

| | Poly Haven | ambientCG |
|---|---|---|
| Licence | CC0: any use, passing on allowed, no credit needed ([doc][ph-lic]). AI training is allowed too ([doc][ph-faq]). | CC0 1.0: also inside a game's files ([doc][acg-lic]) |
| Account or key | None ([doc][ph-api]) | None ([doc][acg-api]) |
| Rule for scripts | Use the API; reading the website by script is not allowed. Send a `User-Agent` that names your app: `MyApp/1.0 (link; purpose)`. Generic names such as `curl` are not accepted by the terms ([doc][ph-llms], [doc][ph-lic]). | A one-person service without a promise of stability ([doc][acg-stab]) |
| Content (tested) | 877 textures, 870 of them with 8K or more and about 190 with 16K (longer side); 1,006 HDRIs; 522 models | 2,075 materials, of these **361 photo-scanned surfaces**; 441 HDRIs; 127 decals; 34 scanned models |
| Checksum | MD5 and size for every file | Size only |
| 8K size (tested) | `asphalt_02`: colour 133 MB, normal 128 MB, packed map 109 MB, height 63 MB as PNG; every map together 804 MB as PNG, 338 MB as JPG | `Concrete049`: 1,154 MB as PNG ZIP, 472 MB as JPG ZIP; `Asphalt033`: 1,264 MB and 573 MB |
| Useful here | Asphalt, concrete, sand, plaster; hydrants, street lamps, benches, barriers, manhole covers, utility boxes | Decals for road lines (`RoadLines001`), manhole covers (`ManholeCover005` and more) and leaks (`Leaking012A` and more); beach sand, asphalt |

Not every ambientCG material is a scan. The filter `technique=surface-photogrammetry` returns the real scans (tested).

### 8.2 Endpoints

| Purpose | Address |
|---|---|
| Poly Haven list | `https://api.polyhaven.com/assets?type=textures` (or `hdris`, `models`), optional `&category=…` |
| Poly Haven search | `https://api.polyhaven.com/search?q=asphalt&t=textures` |
| Poly Haven files of one asset | `https://api.polyhaven.com/files/asphalt_02` gives `url`, `size` and `md5` for each map, resolution and format |
| Poly Haven file | `https://dl.polyhaven.org/file/ph-assets/Textures/png/8k/asphalt_02/asphalt_02_diff_8k.png` |
| ambientCG list | `https://ambientcg.com/api/v3/assets?type=material&q=asphalt&technique=surface-photogrammetry&include=downloads&limit=100&offset=0` |
| ambientCG file | `https://ambientcg.com/get?file=Asphalt033_8K-PNG.zip` (follow the redirect) |

Both servers answer requests for part of a file (`accept-ranges`), so an interrupted download can continue (tested).

For Unreal take the **DirectX** normal maps: `nor_dx` from Poly Haven and `_NormalDX` from ambientCG. Poly Haven's `arm` file packs ambient occlusion (red), roughness (green) and metal (blue) in one texture (memory). Import normal, `arm`, roughness and height maps without sRGB (memory).

### 8.3 Download script

Tested here in PowerShell 7.7.1 on Linux with 1K sets: download, checksum, second run, a download that broke off, a damaged file, a wrong size name and a missing file all worked as they should. It was not tested with 8K sets or in Windows PowerShell 5.1. The names in the ZIP follow the pattern `Concrete049_1K-JPG_Color.jpg`, `_NormalDX.jpg`, `_Roughness.jpg`, `_AmbientOcclusion.jpg`, `_Displacement.jpg` (tested).

```powershell
# Downloads CC0 texture sets from Poly Haven and ambientCG without an account.
# Written for Windows PowerShell 5.1 and PowerShell 7. Tested in PowerShell 7.7.1 on Linux only.
param([string]$Out = 'D:\Assets\CC0', [string]$UserAgent = 'NAME/1.0 (link; purpose)')
$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
# curl.exe is part of Windows 11. It writes straight to disk and continues a broken download.
$Curl = (Get-Command 'curl.exe', 'curl' -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1).Source

function Save-Url([string]$Url, [string]$Path, [long]$Size) {
    if ((Test-Path $Path) -and (Get-Item $Path).Length -ge $Size) { Remove-Item $Path }   # complete but wrong: start again
    & $Curl -fsSL --retry 5 --retry-delay 5 -C - -A $UserAgent -o $Path $Url
    if ($LASTEXITCODE -ne 0) { throw "curl ended with $LASTEXITCODE for $Url" }
}

function Get-PolyHaven([string]$Id, [string]$Res = '8k', [string]$Fmt = 'png', [string[]]$Maps = @('Diffuse', 'nor_dx', 'arm', 'Displacement')) {
    $files = Invoke-RestMethod -UseBasicParsing -UserAgent $UserAgent -Uri "https://api.polyhaven.com/files/$Id"
    $dir = Join-Path $Out $Id; New-Item -ItemType Directory -Force -Path $dir | Out-Null
    foreach ($m in $Maps) {
        $f = $files.$m.$Res.$Fmt
        if (-not $f) { Write-Warning "$Id has no $m in $Res $Fmt"; continue }
        $dst = Join-Path $dir (([uri]$f.url).Segments[-1]); $state = 'already there'
        if (-not ((Test-Path $dst) -and (Get-FileHash $dst -Algorithm MD5).Hash -eq $f.md5)) {
            Save-Url $f.url $dst $f.size; $state = 'downloaded'
            if ((Get-FileHash $dst -Algorithm MD5).Hash -ne $f.md5) { throw "Bad checksum: $dst" }
        }
        "{0} {1:N1} MB, {2}" -f $dst, ($f.size / 1MB), $state
    }
}

function Get-AmbientCG([string]$Id, [string]$Variant = '8K-PNG') {
    $a = (Invoke-RestMethod -UseBasicParsing -UserAgent $UserAgent -Uri "https://ambientcg.com/api/v3/assets?id=$Id&include=downloads,technique").assets | Select-Object -First 1
    $d = $a.downloads | Where-Object { $_.attributes -eq $Variant } | Select-Object -First 1
    if (-not $d) { throw "$Id has no $Variant (it has: $(($a.downloads | ForEach-Object { $_.attributes }) -join ', '))" }
    New-Item -ItemType Directory -Force -Path $Out | Out-Null
    $zip = Join-Path $Out "${Id}_$Variant.zip"; $state = 'already there'
    if (-not ((Test-Path $zip) -and (Get-Item $zip).Length -eq $d.size)) {
        Save-Url $d.url $zip $d.size; $state = 'downloaded'
        if ((Get-Item $zip).Length -ne $d.size) { throw "Wrong size: $zip" }
    }
    Expand-Archive -Force -Path $zip -DestinationPath (Join-Path $Out $Id)
    "{0} {1:N1} MB, {2}, made by {3}" -f $zip, ($d.size / 1MB), $state, $a.technique
}
```

Use:

```powershell
. .\Get-Cc0Textures.ps1 -Out 'D:\Assets\CC0' -UserAgent 'YourAppName/1.0 (your link; game textures)'
Get-PolyHaven 'asphalt_02' '8k' 'png'
Get-AmbientCG 'Concrete049' '8K-PNG'
```

The app name in `-UserAgent` goes out to another service, so the user decides what it says.

### 8.4 Other free sources

| Source | Licence and access | Source |
|---|---|---|
| cgbookcase | CC0, 566 texture sets | [web, catalogue][cat] |
| Open HDRI | CC0, 66 HDRIs, no login | [web][openhdri] |
| ShareTextures | "Custom CC0 with specific restrictions", up to 4K, no account | [web][sharetex] |
| BigSoundBank | CC0 sounds | [web, catalogue][cat] |

I did not test scripted downloads from these four.

## 9. Risks

| Risk | What helps |
|---|---|
| MCP is Experimental and nobody documents it for unattended runs | Keep a plain Python script for each job that matters |
| MCP refuses the old handshake on 5.9 | Use the client in 2.4, and log the first answer |
| A dialog blocks the editor | `-unattended`, a time limit in PowerShell, then stop the process by its ID |
| `AllToolsets` and `Fab` break builds or cooks | Both off in the C++ project; check the header with the script in 2.6 |
| The Fab plugin updates itself apart from the engine | Write its version into every build log |
| City Sample takes about 100 GB to download and 200 GB on disk | Check the free disk space first; keep it in a project of its own |
| Licence slip: files of City Sample or Fab in a public repository | Keep a list of licensed folders and check it before every push |
| The three packs are old | Use City Sample for 5.9 |

## 10. Open questions

1. Does the final 5.9.0 still refuse the old handshake? One call from the PC answers it.
2. Does MCP answer with `-RenderOffscreen -unattended` on 5.9? No page says so.
3. Does the PC's engine have the doubled Mutable header? The script in 2.6 answers it.
4. How many polygons do the City Sample cars have? The script in 5.2 answers it.
5. How large is City Sample for 5.9? The launcher shows it.
6. Which names does `MaximumProtocolVersion` accept?
7. What exactly does the Fab licence say about brands? The user has to open the text.
8. Is there a free, tall street palm in good quality? Someone has to look at the models.

## Links

The links in the text point here.

[mcp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-mcp-in-unreal-editor
[mcp-idx]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ModelContextProtocol
[mcp-set]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ModelContextProtocol/UModelContextProtocolSettings
[mcp-mod]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ModelContextProtocol
[mcp-srv]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ModelContextProtocol/FModelContextProtocolServer
[pcg-llm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-pcg-and-llms-using-unreal-mcp-in-unreal-engine
[rn59]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes
[rel59]: https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274
[prev2]: https://forums.unrealengine.com/t/preview-2-unreal-engine-5-9-preview/2852840/42
[pref]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Projects/FPluginReferenceDescriptor
[cfg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/configuration-files-in-unreal-engine
[cmd]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-command-line-arguments-reference
[py-doc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python
[py-agents]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-python-with-ai-agents-in-unreal-engine
[py-app]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/EditorAppToolset?application_version=5.9
[py-sm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StaticMesh?application_version=5.9
[py-skm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SkeletalMeshEditorSubsystem?application_version=5.9
[py-at]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AssetTools?application_version=5.9
[py-mo]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MigrationOptions?application_version=5.9
[uefn-py]: https://dev.epicgames.com/documentation/en-us/fortnite/python-scripting-with-uefn-mcp
[pcgts-idx]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PCGToolset
[pcgprim]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PCGPrimitives
[plugidx]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex
[fab-idx]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Fab
[fabts]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/FabToolset?application_version=5.9
[ifab]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/Fab/IFabModule
[mut58]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/CustomizableObject/UCustomizableObjectSkeletalMesh?application_version=5.8
[mut59]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/CustomizableObject?application_version=5.9
[spec26-http]: https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http
[spec26-base]: https://modelcontextprotocol.io/specification/2026-07-28/basic
[spec26-ver]: https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning
[spec25-http]: https://modelcontextprotocol.io/specification/2025-11-25/basic/transports
[skill-mcp]: https://skills.lc/EpicGames/unreal-engine-skills-for-claude-code-plugin/epicgames-unreal-engine-skills-for-claude-code-plugin-skills-unreal-mcp-skill-md
[bug-meta]: https://forums.unrealengine.com/t/5-9-unreal-mcp-server-rejects-clients-that-negotiate-protocol-2025-11-25-requires-2026-07-28-params-meta-fields-after-the-handshake/2874709
[bug-mutable]: https://forums.unrealengine.com/t/c-mutable/2887219
[bug-fab59]: https://forums.unrealengine.com/t/ue-5-9-0-fab-0-0-23-triggers-a-toolsetregistry-warning-in-a-blank-c-project/2885025
[bug-fab]: https://forums.unrealengine.com/t/fab-plugin-0-0-22-fabtoolset-module-breaks-every-c-project-build-on-launcher-engines-ubt-ruleserror/2846816
[bug-cook]: https://forums.unrealengine.com/t/bug-report-modelcontextprotocol-plugin-causes-cook-failure-exitcode-1-when-editor-is-running/2735398
[bug-diff]: https://forums.unrealengine.com/t/ue-5-9-editor-crash-blueprintdsltoolset-diff-on-a-revision-loaded-with-sourcecontrolhelpers-loadassetrevision-null-read-in-blueprintgraph/2884015
[codex]: https://forums.unrealengine.com/t/unreal-mcp-codex-issue-analysis-report/2730883
[rail]: https://forums.unrealengine.com/t/ride-the-number-rail-game-built-in-ue-5-9-as-a-gift-for-my-son/2885384
[voyager]: https://voyager.so/blog/unreal-engine-mcp
[ivan]: https://github.com/IvanMurzak/Unreal-MCP/pull/334
[buildworld]: https://github.com/thrixel/build-world/blob/main/skills/build-world/engines/unreal/setup.md
[vibe720]: https://github.com/kevinpbuckley/VibeUE/issues/720
[vibe-tools]: https://www.vibeue.com/tools/engine-toolsets
[liuli]: https://awesome-dsh-plugin.com/p/liuli-zsl/dsh-unreal-engine-skills/
[fabnews]: https://www.fab.com/o/news/fab-meets-your-ai-agent-search-and-install-assets-through-unreal-mcp
[cs]: https://www.fab.com/listings/4898e707-7855-404b-af0e-a505ee690e68
[csb]: https://www.fab.com/listings/008fe959-5511-428e-93bd-f99b1179f6d5
[csv]: https://www.fab.com/listings/2909157b-ddfa-4cef-a925-69dc2467021f
[csc]: https://www.fab.com/listings/903037e9-e1ac-4f41-96e8-1683c6fa7ad4
[cs-doc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/city-sample-project-unreal-engine-demonstration
[cs-qs]: https://dev.epicgames.com/documentation/en-us/unreal-engine/city-sample-quick-start-for-generating-a-city-and-freeway-in-unreal-engine-5
[cs-pcg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/city-sample-pcg-for-unreal-engine
[cs-mcp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/city-sample-pcg-and-mcp-server-interaction-in-unreal-engine
[incrypted]: https://incrypted.com/en/guide-to-the-claude-unreal-engine-5-8-setup/
[jam]: https://forums.unrealengine.com/t/how-to-stop-traffic-jams-from-occuring-in-vehicle-system-from-city-sample-in-ue-5-8/2836186
[pcg-prod]: https://store.algosyntax.com/blog/procedural-cities-in-unreal-engine
[ede]: https://www.fab.com/listings/d79688f5-29be-4fb2-a650-2d4a813f5306
[cassini]: https://www.fab.com/listings/3f7cd12c-30b3-47d6-90c2-8604ed068ab7
[titan]: https://www.fab.com/listings/c05aac82-4c1a-4e42-96b3-be668dc40fca
[upg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/updating-projects-to-newer-versions-of-unreal-engine
[mig1]: https://forums.unrealengine.com/t/migrating-assets-from-ue5-city-sample/582530
[mig2]: https://forums.unrealengine.com/t/blueprints-are-breaking-upon-migration/598201
[mig3]: https://forums.unrealengine.com/t/city-sample-crowd-blueprint-errors/2718962
[mig4]: https://forums.unrealengine.com/t/error-while-generating-exe-using-city-sample/2622322
[fabeula]: https://www.fab.com/eula
[fab-lic]: https://dev.epicgames.com/documentation/en-us/fab/licenses-and-pricing-in-fab
[fab-quote]: https://forums.unrealengine.com/t/all-free-assets-including-ue-ones-are-now-standard-license-on-fab-meaning-no-commercial-use/2080626
[ueonly]: https://forums.unrealengine.com/t/can-you-make-new-wavs-using-the-sounds-from-paragon-files/793760
[ueold]: https://cdn1.epicgames.com/eulatracking-download/ue_games/en/v1/r4/cf33c801ba52b566dcf201a862da65a9.pdf
[two-lic]: https://forums.unrealengine.com/t/some-assets-have-2-licenses/2532788
[steam-eula]: https://store.steampowered.com/eula/3855380_eula_0
[noai]: https://assetforgeindex.com/policies/fab
[eula1]: https://ai-game.dev/blog/unreal-engine-5-9-eula-changes
[eula2]: https://www.biunivoca.com/en/blog/what-s-changing-in-the-unreal-engine-eula-with-5-9
[eula3]: https://www.theclick.gg/unreal-engine-ai-training-eula/
[qnews]: https://quixel.com/news/update-megascans-are-going-free-again
[quixel]: https://quixel.com/
[ms-road]: https://www.fab.com/listings/6426cc8a-2410-45be-b3ce-edfea87d09cc
[mp1]: https://www.fab.com/listings/f87364c9-10a2-4834-8566-a0291c717758
[palm1]: https://www.fab.com/listings/de222652-2e7f-45e0-9710-0bbed55a753e
[palm2]: https://www.fab.com/listings/a14792bb-cc06-4bfc-b657-ea85cca903d7
[palm3]: https://www.fab.com/listings/4320bd1a-a437-421f-a9ee-0f91bd55fe2b
[ph-lic]: https://polyhaven.com/license
[ph-faq]: https://docs.polyhaven.com/en/faq
[ph-api]: https://polyhaven.com/our-api
[ph-llms]: https://polyhaven.com/llms.txt
[acg-lic]: https://docs.ambientcg.com/license/
[acg-api]: https://docs.ambientcg.com/api/v3/assets/
[acg-stab]: https://docs.ambientcg.com/api/
[cat]: https://tmhsdigital.github.io/Free-Game-Dev-Assets/
[openhdri]: https://openhdri.org/
[sharetex]: https://www.sharetextures.com/p/license
