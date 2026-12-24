# Building all Content of a project from scripts: Unreal Engine 5.9 editor Python, unattended

State: 2026-12-24, Unreal Engine 5.9 on Windows 11, launcher build. Written on a Linux machine without Unreal. An independent check followed on the same day; section 17 lists what was confirmed, corrected and left open.

How to read the sources. Every fact has a tag and a link name in square brackets; the links are at the end.

| Tag | Meaning |
|---|---|
| doc | Read on an official page for 5.9 |
| olddoc | Official page of another version |
| web | Forum post, bug report or third-party project. The three links `[vibeue]`, `[vibeue-809]` and `[vibeue-limits]` lead to one third-party project on GitHub, which could not be opened again for the check. Treat their statements as hints and test them |
| tested | I ran the request or the code here (never inside Unreal) |
| memory | Own knowledge, not confirmed. Check it before you rely on it |

All class, function, property and enum names in the samples were compared with the 5.9 Python reference by a script (tested: 121 classes and 251 properties and functions, no mismatch). The samples themselves were not run in Unreal. Section 14 has a probe script that does this on the PC.

## 0. The short answer

1. Use three kinds of jobs. **Commandlet** (`-run=pythonscript`) for everything that is only an asset: meshes, textures, materials, instances, data assets, input assets. **Full editor** (`-ExecutePythonScript` with `-RenderOffScreen -unattended`) for everything that needs a world or time: World Partition map, landscape, PCG, captures. **Builder commandlets** (`-run=WorldPartitionBuilderCommandlet`) for HLODs, landscape data, navigation and the final PCG generation.
2. Add `-AllowCommandletRendering` to every commandlet that touches materials. Never add `-nullrhi` there. Switch background builds off in mesh jobs (`Editor.AsyncStaticMeshCompilation 0`, section 7.4), otherwise a check can meet a mesh that is not ready. In a commandlet call `unreal.load_module("StaticMeshEditor")` before you use `StaticMeshEditorSubsystem`, and the matching module for the other editor classes (section 1.6).
3. Decide success by a result file that the job writes, together with a time limit, the log and the exit code. The exit code alone is not reliable.
4. Enable `PythonScriptPlugin`, `EditorScriptingUtilities` and `GeometryScripting` in the `.uproject`. PCG, Enhanced Input and Interchange are on by default.
5. Import static meshes as binary glTF (`.glb`), one mesh per file, metres, pivot at the origin, Nanite on in the pipeline. Use FBX only for skeletal meshes, Geometry Script when an importer changes data.
6. Create the map with `LevelEditorSubsystem.new_level(path, is_partitioned_world=True)`, set the grid with the new `WorldPartitionSubsystem` functions, save the touched packages explicitly with `only_dirty=False`, then run `check_for_errors()`.
7. Keep PCG graphs, materials and layouts as own JSON files in the repository, and build the assets from them. There is no documented import of a PCG graph from text.
8. Write project settings directly into `Config/Default*.ini` on Linux. Python cannot save them.
9. Run the probe of section 14 first. It answers what the documents leave open, and it writes the exact API stub and the PCG node list of the installed engine.

Contents: 1 Ways to run, 2 Exit codes, 3 Plugins, 4 What is new, 5 World, 6 Mesh import, 7 Nanite, 8 Textures, 9 Materials, 10 Geometry Script, 11 PCG, 12 Data and input, 13 Settings, 14 Probe, 15 Pitfalls and open points, 16 Links, 17 Checked.

## 1. Ways to run a Python script without a person

### 1.1 The options compared

| | Commandlet `-run=pythonscript` | Full editor `-ExecutePythonScript=` | `-ExecCmds="py ..."` | Builder commandlet `-run=WorldPartitionBuilderCommandlet` |
|---|---|---|---|---|
| Program | `UnrealEditor-Cmd.exe` | `UnrealEditor-Cmd.exe` | `UnrealEditor-Cmd.exe` | `UnrealEditor.exe` or `UnrealEditor-Cmd.exe` |
| Editor UI and ticks | No UI and no editor frames (doc [guide], web [vibeue-limits]) | Yes: the project opens, the startup level loads, then the script runs (doc [guide]) | Yes, but the script may start before the startup level is loaded (doc [guide]) | No UI; the builder pumps the work it needs itself (doc [builders]) |
| Loads a level by itself | No. Call `load_level` in the script (doc [guide]) | Yes, the default startup level (doc [guide]) | Yes | Yes, every map named on the command line, one region at a time if the builder supports it (doc [builders]) |
| Stops by itself | Yes (doc [guide]) | Yes, directly after the script returns, unless the script asks to stay alive (doc [guide], doc [py-EditorPythonScripting]) | No. The script must call `unreal.SystemLibrary.quit_editor()` (web [vibeue]) | Yes (doc [builders]) |
| Plugins needed | Python Editor Script Plugin (doc [guide]) | Python Editor Script Plugin and Editor Scripting Utilities (doc [guide]) | Python Editor Script Plugin | The plugin that owns the builder, for example PCG (doc [builders]) |
| Rendering and material compilation | Only with `-AllowCommandletRendering` (doc [py-MaterialEditingLibrary]) | Yes. Add `-RenderOffScreen` to avoid a window (doc [cmdline]) | Yes | Only with `-AllowCommandletRendering`; the run fails if a builder needs it and it is missing (doc [builders]) |
| Best use | Imports, textures, material instances, data assets, Enhanced Input, checks | New World Partition maps, landscape, anything that needs ticks, captures | Not recommended by Epic | HLODs, landscape data, navigation, PCG generation, minimap, resaving actors |

Exact commands (doc [guide], doc [builders]). Script arguments go after the script name inside the same quotes.

```bat
rem A. Commandlet. Use forward slashes and a path without spaces (see 1.4).
UnrealEditor-Cmd.exe "C:/work/Game/Game.uproject" -run=pythonscript -script="C:/work/Game/Tools/job.py arg1 arg2" -unattended -nosplash -stdout -AllowStdOutLogVerbosity -abslog="C:/work/logs/job.log"

rem B. Full editor, one script, then exit.
UnrealEditor-Cmd.exe "C:/work/Game/Game.uproject" -ExecutePythonScript="C:/work/Game/Tools/job.py" -ScriptErrorsAreFatal -unattended -nosplash -RenderOffScreen -abslog="C:/work/logs/job.log"

rem C. Builder commandlet (no Python): here PCG generation in a World Partition map.
UnrealEditor-Cmd.exe "C:/work/Game/Game.uproject" "/Game/Maps/World" -run=WorldPartitionBuilderCommandlet -Builder=PCGWorldPartitionBuilder -AllowCommandletRendering -Unattended -SCCProvider=None -IncludeGraphNames=PCG_Trees;PCG_Props
```

### 1.2 What the 5.9 documents say about each route

- The two official ways are the full editor (`-ExecutePythonScript`) and the commandlet. "In both approaches, Unreal Editor shuts down immediately after running your Python script." (doc [guide])
- The commandlet "does not load levels automatically", so a script that needs a map starts with `unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level("/Game/maps/X.X")`. (doc [guide])
- Epic advises against `py` inside `-ExecCmds`: "This can cause your script to run before the editor environment is ready — for example, before the startup level is fully loaded." (doc [guide]). Since 5.6 such commands are at least held back until Python itself is initialised (olddoc [rn56]).
- Since 5.6 both `-run=PythonScript` and `-ExecutePythonScript` switch Python on by themselves even if `Engine.Python.IsEnabledByDefault` is false (olddoc [rn56]).
- Since 5.8 the Python commandlet enables source control before it runs the script, because Python cannot do that itself (olddoc [rn58]). Pass `-SCCProvider=None` to builder commandlets when no source control is wanted (doc [builders]).
- `-unattended`: "Use this to disable UI pop-ups and other dialogs." `-nullrhi`: "null rendering hardware interface to run UE headless". `-RenderOffScreen`, `-nosplash`, `-stdout`, `-AllowStdOutLogVerbosity`, `-fullstdoutlogoutputs`, `-ABSLOG=`, `-forcelogflush` and `-AutoDeclinePackageRecovery` are all listed for 5.9. `-AllowCommandletRendering` is listed too, but without a description. (doc [cmdline])
- An Epic support engineer explained the flags in May 2026 (web [forum-merge]): `-AllowCommandletRendering` only matters together with `-run=...`; without `-run` "you are starting the whole editor", and then `-RenderOffscreen` is the right flag; `-nullrhi` must not be on the line, because materials have no resource without a renderer; `-AllowSoftwareRendering` uses Microsoft's WARP adapter when no graphics card is available.
- Flags that failed in 5.9 in one project (web [vibeue]): `-nullrhi` crashed one game project at start ("Null assigned to TNotNull") and worked with others. `-RenderOffscreen` together with `-NoShaderCompile` stops with an assertion in `MaterialShader.cpp`. So never add `-NoShaderCompile`.
- `unreal.SystemLibrary.is_unattended()` returns true when `-unattended` is on the command line (doc [py-SystemLibrary]).

### 1.3 What works in which mode

| Task | Commandlet, no extra flag or `-nullrhi` | Commandlet with `-AllowCommandletRendering` | Full editor with `-RenderOffScreen` | Source |
|---|---|---|---|---|
| Import meshes and textures, create assets, save | Yes | Yes | Yes | web [vibeue-limits] |
| `StaticMeshEditorSubsystem` (Nanite, LODs, collision) | Only after `unreal.load_module("StaticMeshEditor")` (section 1.6) | The same | Yes | web [forum-cmdlet-smes], [forum-59-report] |
| Place an asset with `spawn_actor_from_object` | One 5.9 user reports that nothing was spawned. Use `spawn_actor_from_class(unreal.StaticMeshActor, ...)` and set the mesh on its component | The report does not name the flags, so expect the same | Yes | web [forum-59-report] |
| Edit a material graph and save it | Yes, the graph changes reach the material and its instances, but `recompile_material` then raises a script error "since materials are never compiled there" | Yes, with compile errors reported | Yes | doc [py-MaterialEditingLibrary] |
| Material statistics and compile errors | No, raises | Yes | Yes | doc [py-MaterialEditingLibrary] |
| Create or load a World Partition map in Python and edit actors | Reported as unreliable: "not for World Partition world edits" | Not confirmed | Yes, the recommended route | web [vibeue-limits] |
| HLODs, landscape grass and Nanite data, runtime virtual textures, static lighting, minimap | No | Yes, through the builder commandlet | Through the same builders | doc [builders] |
| PCG generation | No | Yes, `PCGWorldPartitionBuilder` | Yes, but the editor must tick while it generates | doc [builders], doc [py-PCGEditorSubsystem] |
| Landscape height read-back of merged edit layers | No, "Raises for ... a merged read in a commandlet or with -NullRHI" | No (it is still a commandlet) | Yes | doc [py-LandscapeEditorSubsystem] |
| Screenshots, viewport captures, Play In Editor | No | No, a commandlet has no editor frames | Yes | web [vibeue-limits] |

I found no official 5.9 page that says whether Nanite data is built inside a commandlet without a renderer. Nanite building is a CPU build step of the static mesh (memory), and `set_nanite_settings(..., apply_changes=True)` triggers it; check it on the PC with the probe in section 14.

### 1.4 Path trap in `-script=`

A bug report for 5.9.0 (opened 2026-12-21) shows that `-script=` expands backslash escapes when the value contains a space. Folder names that begin with `r`, `n`, `t`, a digit from 0 to 7, or `u` or `x` followed by hexadecimal characters are then damaged. The script is not found, and the process ends with exit code 4294967295 (that is -1). Only `-script=` is affected. Use forward slashes and keep every path free of spaces. (web [vibeue-809])

### 1.5 Work that needs time: keep the editor alive and use a ticker

A script blocks the editor: nothing ticks while it runs. Work that finishes "later" (PCG generation, asynchronous imports, screenshots, texture streaming) needs a script that returns and continues from a callback.

- `unreal.EditorPythonScripting.set_keep_python_script_alive(True)` stops the editor from closing when an `-ExecutePythonScript` script returns. End with `set_keep_python_script_alive(False)` or `unreal.SystemLibrary.quit_editor()`. (doc [py-EditorPythonScripting])
- `unreal.register_ticker_callback(callable, delay=0.0)`: the callable gets the elapsed seconds and returns `True` to be called again. The 5.9 text says "DO use this for general tick callbacks" and says of the two Slate variants "DO NOT use for general tick callbacks". (doc [py-module])
- Since 5.6 tick callbacks are not called while a user script is still running (olddoc [rn56]).
- 5.9 functions that need time return an object derived from `unreal.AsyncFunctionResult` with `is_complete`, `error` (empty string means no error) and usually `value`. Poll it from the ticker. (doc [py-AsyncFunctionResult])
- `await`: the 5.9 notes say that long operations "can be awaited" (doc [rn59]), but I found no official page that shows how. One 5.9 plugin project uses an internal engine package: `from _editor_asyncio.editor_event_loop_manager import EditorEventLoopManager`, then `EditorEventLoopManager.get_or_create_loop().create_task(coroutine)`. The engine polls this loop every frame while it has work, so the job goes on after the script has returned (web [vibeue]). The leading underscore marks the package as internal, so I recommend the ticker, which is documented. A commandlet has no editor frames: there, `await` only runs plain `asyncio` (web [vibeue]).

```python
# job_latent.py : run with -ExecutePythonScript. Each "yield" gives the editor one tick.
import unreal, time, traceback

def main():
    yield from wait_for(lambda: not unreal.AssetRegistryHelpers.get_asset_registry().is_loading_assets(), 300)
    # ... start slow work here, then: yield from wait_for(lambda: result.is_complete, 900)

def wait_for(test, seconds):
    end = time.monotonic() + seconds
    while not test():
        if time.monotonic() > end:
            raise TimeoutError("waited %s seconds" % seconds)
        yield

job = main()
unreal.EditorPythonScripting.set_keep_python_script_alive(True)

def tick(dt):
    try:
        next(job)
        return True
    except StopIteration:
        finish(None)
    except BaseException:
        finish(traceback.format_exc())
    return False

def finish(error):
    write_result(error)                      # see section 2
    unreal.SystemLibrary.quit_editor()

unreal.register_ticker_callback(tick, 0.0)
```

(The function names are documented; the combination itself was not run here, so it is untested.)

### 1.6 First lines every job should have

- `unreal.AssetRegistryHelpers.get_asset_registry().wait_for_completion()` waits until the disk scan is complete. Without it a commandlet can report existing assets as missing. (doc [py-AssetRegistry]; Epic's own batch example in the 5.8 notes calls it, olddoc [rn58]) Do not call it from an `init_unreal.py` or another early start hook: while plugin modules are still missing it "returns silently with those assets still ungathered". `is_loading_assets()` works, but the reference calls it a "legacy function" that only covers the first search. (doc [py-AssetRegistry])
- `unreal.load_module("ModuleName")`: "load the given Unreal module and generate any Python code for its reflected types" (doc [py-module]). A commandlet does not load every editor module, and then the class is missing or its functions fail. `unreal.StaticMeshEditorSubsystem` did not exist in a 5.3 commandlet while the same script worked with `-ExecutePythonScript` (web [forum-cmdlet-smes]). In 5.9 `set_lods` "kept returning -1" until the script loaded the module `StaticMeshEditor` itself (web [forum-59-report]). Editor subsystems appear when their module is loaded, and Epic's page names a missing `LoadModule` as the likely reason when one is not created (doc [cpp-dynsub]). So start every commandlet job with the modules it needs. The module names are from the 5.9 class pages (doc):

| Module | Classes used in this file |
|---|---|
| `StaticMeshEditor` | `StaticMeshEditorSubsystem`, `ScriptCollisionShapeType` |
| `MaterialEditor` | `MaterialEditingLibrary` |
| `LevelEditor` | `LevelEditorSubsystem` |
| `LandscapeEditor` | `LandscapeEditorSubsystem` |
| `DataLayerEditor`, `WorldPartitionEditor` | `DataLayerEditorSubsystem`, `DataLayerFactory`; `HLODLayerFactory` |
| `PCGEditor` (plugin PCG) | `PCGEditorSubsystem` |
| `InputEditor` (plugin EnhancedInput) | `InputAction_Factory`, `InputMappingContext_Factory` |
| `GeometryScriptingEditor` (plugin GeometryScripting) | `GeometryScript_NewAssetUtils`, `GeometryScript_EditorTextureUtils` |

  Which of them a 5.9 commandlet really misses is not documented. The probe in section 14 lists it.
- `unreal.collect_garbage()` runs at once and is safe in a commandlet. `unreal.SystemLibrary.collect_garbage()` only acts on the next frame. Call the first one every few hundred assets. (olddoc [rn56])
- `unreal.generate_stub_file()` writes `Intermediate/PythonStub/unreal.py` with the exact API of this engine and plugin set. Send that file back from the PC once: it settles every open question about names. Wait for `unreal.is_stub_file_current()`. (doc [py-module])

### 1.7 Where scripts live and which Python runs

- 5.9 upgraded the built-in Python to 3.13.17 and retired 3.11 (doc [rn59]). The scripting guide still names 3.11.8 (doc [guide]); trust the release notes, because a third-party plugin found the interpreter at `Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe` in 5.9.0 (web [vibeue]). `unreal.get_interpreter_executable_path()` returns the real path (doc [py-module]).
- Every `Content/Python` folder of the project, the engine and enabled plugins is on `sys.path`, as is `Documents/UnrealEngine/Python`. An `init_unreal.py` in any of them runs at start. `UE_PYTHONPATH` is always read. The interpreter runs isolated from other Python settings by default. (doc [guide])
- Plugins that declare pip requirements install them at first start into `<UserDir>/Intermediate/PipInstall` (250 to 400 MB and several minutes were observed). `-ini:Engine:[/Script/PythonScriptPlugin.PythonScriptPluginSettings]:bRunPipInstallOnStartup=False` switches it off. (web [vibeue])

## 2. How errors become exit codes, and how a launcher can be sure

### 2.1 What is known

| Case | Exit code | Source |
|---|---|---|
| `-run=pythonscript`, the script file is not found | 4294967295 on Windows (= -1) in 5.9.0 | web [vibeue-809] |
| `-run=pythonscript`, the script raises | I found no source for 5.9. The commandlet logs an error (olddoc [rn55]) and returns -1 (memory), so expect 4294967295 here too. The probe records it | as noted |
| `-ExecutePythonScript`, script raises, engine about 5.5 | 0. The accepted answer was to install an own `sys.excepthook` that calls a small C++ function around `FPlatformMisc::RequestExitWithStatus(true, code)` | web [forum-exit] |
| `-ExecutePythonScript`, script raises, 5.9 | One third-party project says that it "exits 1 on any error". The older thread says 0, so test it | web [vibeue] |
| `-ExecutePythonScript ... -ScriptErrorsAreFatal` | Since 5.5 a script failure is logged as an error, and this flag makes it fatal. A fatal error ends the process as a crash, so expect a non-zero code and a crash report folder | olddoc [rn55]; the crash part is memory |
| Script succeeds, then the editor closes | Mostly 0. In 4 of 24 unattended 5.8.4 runs that ended with `quit_editor()` the process still ended with 0xC0000005 (shown as -1073741819 or 3221225477) after the log line "Log file closed". A second user got exit code 1 on macOS. All work was done by then, so a good result file outweighs this code | web [forum-exit-crash] |
| Builder commandlet, one of several maps fails | Non-zero: it "logs a warning and continues with the remaining maps, then exits with a non-zero exit code" | doc [builders] |
| `save_asset()` and similar fail | The call returns `False`. Nothing raises, the exit code stays 0 | doc [py-EditorAssetSubsystem], web [vibeue] |
| Material does not compile | `recompile_material` returns a list of error strings; no exception, exit code stays 0. Without a renderer it raises | doc [py-MaterialEditingLibrary] |

`-ScriptErrorsAreFatal` is not in the 5.9 command-line reference (I searched it), only in the 5.5 release notes.

### 2.2 The rule for the project: judge a job by its own result file

The exit code alone is not safe in either direction. The pattern below is used by a 5.9 plugin project (web [vibeue]):

1. The launcher gives the job a fresh result path in an environment variable and deletes any old file.
2. The entry script wraps everything in `try/except BaseException` and writes `{"ok": ..., "error": ..., "result": ...}` to a temporary file, then moves it into place with `os.replace`.
3. The launcher fails the job if the file is missing, if `ok` is not true, if the process ran past its time limit, or if the log has a line that matches the patterns below.
4. On a time-out the launcher ends the whole process tree with `taskkill /PID <id> /T /F` and keeps the log and `Saved/Crashes`.
5. The launcher sets the environment variable `UE_PYTHONPATH` to the folder of the job scripts. Otherwise `import job_impl` in the sample fails: the interpreter runs isolated by default, and then "the script's directory" is ignored (doc [pysettings]). `UE_PYTHONPATH` "is always parsed by the engine and its content is added to `sys.path`" (doc [guide]). The other way is to keep the scripts in the project's `Content/Python` folder.

```python
# job_entry.py : wrapper for every job
import json, os, sys, traceback, unreal

def write_result(error, result=None):
    path = os.environ["JOB_RESULT"]
    data = {"ok": error is None, "error": error, "result": result}
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(data, f)
    os.replace(tmp, path)
    unreal.log_display("JOB_RESULT ok=%s" % data["ok"])
    unreal.log_flush()

try:
    import job_impl                          # found through UE_PYTHONPATH (rule 5)
    write_result(None, job_impl.run(sys.argv[1:]))
except BaseException:
    write_result(traceback.format_exc())
    raise            # so that the engine also sees the failure
```

Log lines that mean failure even when the script "worked" (web [vibeue]; for the category `LogSavePackage` see doc [rn59] and web [forum-savelog]):

```text
LogPython: Error:            LogSavePackage: Error        Error saving "
Failed to move "             Fatal error:                 Assertion failed:
LogShaderCompilers: Error    LogMaterial: Error           LogInterchangeEngine: Error
```

(The last three categories are from memory; adjust the list after the first real logs.)

Some failed saves leave no line with "Error" at all: a 5.8 user found only `LogSavePackage: Warning: Referencers of ...` and `Can't save '...': Illegal reference to private object` (web [forum-savelog]). In content jobs treat `LogSavePackage: Warning` as a failure too.

### 2.3 Things that can hang an unattended editor

- Every function with `_with_dialog` in its name, for example `create_asset_with_dialog`, `save_dirty_packages_with_dialog`, `load_map_with_dialog` (doc [py-AssetTools], doc [py-EditorLoadingAndSavingUtils]).
- `delete_asset` on an asset that is still referenced opened a modal window in one 5.9 project (web [vibeue]), although the 5.9 text calls it a "Force Delete" that "does not check if the asset has references" (doc [py-EditorAssetSubsystem]). Delete in the order instances, materials, textures, or overwrite in place.
- `EditorLevelUtils` move functions with `warn_about_references=True` show "a modal warning" (doc [py-EditorLevelUtils]).
- `create_asset` on a name that exists: pass `overwrite_existing=True`, which "will overwrite an existing object without prompting" (doc [py-AssetTools]; the option is new in 5.8, olddoc [rn58]).
- Not a hang, but a silent loss: a save returns `False` when the file is read-only or when another process holds it open, for example a second editor with the same project (web [vibeue]). Run one job at a time per project copy.

## 3. Plugins and their labels in 5.9

The label is the sentence "Learn to use this Beta feature, but use caution when shipping with it" (or "Experimental") on the plugin's page. "Enabled by default" is the tag `enabledbydefault` at the bottom of the same page. I read each page for 5.9.

| Plugin (name for the `.uproject`) | Label on the page | Enabled by default | Needed for |
|---|---|---|---|
| `PythonScriptPlugin` ([page][pl-PythonScriptPlugin]) | Beta. The scripting guide page itself still says Experimental ([guide]) | No tag | All Python. "You must enable the plugin separately for each project" ([guide]) |
| `EditorScriptingUtilities` ([page][pl-EditorScriptingUtilities]) | Beta | No tag | `-ExecutePythonScript` and `EditorAssetLibrary` ([guide]) |
| `GeometryScripting` ([page][pl-GeometryScripting]) | None on the plugin page. The user guide says Beta ([gs-guide]) | No tag | Section 10 |
| `PCG` ([page][pl-PCG]) | None | Yes | Section 11 |
| `PCGPythonInterop` ([page][pl-PCGPythonInterop]) | Beta | No tag | The "Execute Python Script" node inside a graph |
| `PCGGeometryScriptInterop` ([page][pl-PCGGeometryScriptInterop]) | Beta | No tag | Geometry Script nodes in PCG |
| `EnhancedInput` ([page][pl-EnhancedInput]) | None | Yes | Section 12 |
| `Interchange`, `InterchangeEditor`, `InterchangeAssets` ([page][pl-Interchange]) | None | Yes | Imports |
| `InterchangeOpenUSD` ([page][pl-InterchangeOpenUSD]) | Experimental | No tag | USD through Interchange |
| `USDImporter`, `USDCore` ([page][pl-USDImporter]) | Beta | No tag | USD Stage and USD libraries |
| `MeshModelingToolset` ([page][pl-MeshModelingToolset]) | Beta | No tag | Pulled in by Geometry Script |
| `DataValidation` ([page][pl-DataValidation]) | None | Yes | Asset checks |
| `PythonAutomationTest` ([page][pl-PythonAutomationTest]) | Beta | No tag | Python tests in the automation framework |
| `PythonFoundationPackages` ([page][pl-PythonFoundationPackages]) | Experimental | No tag | NumPy and PyTorch. Leave it off: other plugins need it, this project does not |
| `Water` ([page][pl-Water]) | Experimental | No tag | Only if water bodies are used |

Entry for the project file. It names only what is not on by default. The plugin names are the `.uplugin` file names shown on the pages above.

```json
"Plugins": [
  { "Name": "PythonScriptPlugin", "Enabled": true },
  { "Name": "EditorScriptingUtilities", "Enabled": true },
  { "Name": "GeometryScripting", "Enabled": true },
  { "Name": "PCGPythonInterop", "Enabled": true },
  { "Name": "PCGGeometryScriptInterop", "Enabled": true }
]
```

The whole generated Python reference is titled "Unreal Python 5.9 (Experimental) documentation" (doc [py-module]). Treat names as fixed for one engine version only, and pin the engine version of the project.

## 4. What 5.9 adds, and changes since 5.5 that break older samples

### 4.1 "Expanded Python Scripting" in the 5.9 release notes

The notes list it as Experimental: "you can do more of the editor's work from Python without the editor UI. Python scripting now covers more of the tasks developers perform in the editor UI across many engine domains. AI agents connected through the Unreal MCP can use the same functions. Long-running operations can be awaited, so a script doesn't freeze the editor while it waits." (doc [rn59])

The notes give no list. I compared the 5.8 and 5.9 reference pages name by name (tested). These additions matter here:

| New in 5.9 | What it gives | Page |
|---|---|---|
| `WorldPartitionSubsystem`: 26 new functions | Streaming on/off, runtime grid settings, HLOD setups, HLOD and minimap builds, error check and repair, streaming preview without a cook | [py-WorldPartitionSubsystem] |
| `PCGEditorSubsystem` (new class) | Build, inspect, place and run PCG graphs | [py-PCGEditorSubsystem] |
| `LandscapeEditorSubsystem` (new class) | Create a landscape, import and export heights and weights | [py-LandscapeEditorSubsystem] |
| `MaterialEditingLibrary`: 25 more functions | Function calls with pins, Custom node inputs, named reroutes, comment boxes, list of failing expressions | [py-MaterialEditingLibrary] |
| `LevelInstanceSubsystem`, `MapCheckSubsystem`, `LogSubsystem` (new) | Level instances from actors, own Map Check messages, read the log from Python | [py-LevelInstanceSubsystem], [py-MapCheckSubsystem], [py-LogSubsystem] |
| `unreal.get_world_subsystem(world, class)` and also `get_game_instance_subsystem`, `log_display`, `generate_stub_file`, `is_stub_file_current` | Access to world subsystems, stub file on demand | [py-module] |
| `edit_property()` and `modify_property()` on every object | Safe editing of struct properties, see 4.3 | [py-ObjectBase] |
| `StaticMesh.has_valid_nanite_data()` | Proof that Nanite data was built | [py-StaticMesh] |
| `EditorAssetSubsystem.fixup_redirectors()`, `EditorActorSubsystem.replace_actors_with_asset()`, `EditorLoadingAndSavingUtils.is_package_dirty()`, `InstancedFoliageActor.add_instances_and_wait()` | Small helpers | their pages |

Removed in 5.9: `PCGComponent.generate()` and `generate_local()` (tested against 5.8; the guide confirms that they "are not available from Python", doc [guide]). Older samples that call them fail. Use section 11.

### 4.2 Changes since 5.5

| Version | Change | Source |
|---|---|---|
| 5.5 | `-ScriptErrorsAreFatal` added. Creating an instance of a function library class is deprecated: call the functions on the class | olddoc [rn55] |
| 5.6 | `-run=PythonScript` and `-ExecutePythonScript` enable Python themselves. `unreal.collect_garbage()` added. Tick callbacks do not run while a script runs. Function names with "LODs" got a clean `lods` form and the `lo_ds` form is deprecated; some parameter names still contain `lo_ds` in 5.9. Importing FBX files into a level uses Interchange by default. World Partition builders wait for the Asset Registry | olddoc [rn56] |
| 5.7 | `register_ticker_callback` added. Asset Tools make no Slate calls when headless. Nanite triangle threshold in the Interchange mesh pipeline. Automated Interchange reimport shows no dialog. Substrate is on for new projects. Cooking inside the editor process is deprecated and was announced for removal in 5.9 (the 5.9 notes do not mention it) | olddoc [rn57] |
| 5.8 | A function written in Python with `@unreal.ufunction` and several return values must now pack them in the declared order (before: reversed). Unset optional values are `None`. `create_asset(..., overwrite_existing=)`. Commandlets print their peak memory. The batch processor (`unreal.BatchProcessLibrary.run_batch`, `-run=BatchProcessCommandlet`) spreads jobs over several worker processes. The new "uFBX" parser is Experimental | olddoc [rn58] |
| 5.9 | Python 3.13.17 replaces 3.11. Blueprint classes and user-defined structs get their own Python types, so `type(x) is unreal.Actor` can become false: use `isinstance`. A failed package save no longer stops the process ("errors reported from SavePackage do not assert"): it is only logged. Its error lines now carry the category `LogSavePackage`; the category itself existed before | doc [rn59], doc [guide], web [forum-savelog] |

### 4.3 The struct trap, and the 5.9 answer to it

A struct that a property returns is a copy. Changing the copy changes nothing until it is written back. 5.9 has a helper that does this and also checks for conflicts: "whose 'value' attribute is a copy that's written back when the 'with' block exits without raising" (doc [py-ObjectBase]).

```python
# 5.9: edit a struct property in place
with obj.edit_property("nanite_settings") as p:
    p.value.enabled = True

# any version: get, change, set
s = obj.get_editor_property("nanite_settings")
s.enabled = True
obj.set_editor_property("nanite_settings", s)
```

Use `set_editor_property()` for all writes. Epic's guide says that a direct attribute write "can have different results than changing settings in the Editor UI", because the pre-change and post-change steps are skipped (doc [guide]).

## 5. Levels, actors, One File Per Actor and World Partition

### 5.1 Create or open a World Partition map

| Call | What the 5.9 reference says | Page |
|---|---|---|
| `LevelEditorSubsystem.new_level(asset_path, is_partitioned_world=False) -> bool` | "Close the current Persistent Level (without saving it). Create a new blank Level and save it. Load the new created level." | [py-LevelEditorSubsystem] |
| `LevelEditorSubsystem.new_level_from_template(asset_path, template_asset_path) -> bool` | Same, but starts from another level. Epic's "Open World" template brings World Partition, One File Per Actor, Data Layers, HLODs, a 2 km x 2 km landscape and outdoor lighting | [py-LevelEditorSubsystem], [wp] |
| `LevelEditorSubsystem.load_level(asset_path, unsaved_changes_policy=DISCARD) -> bool` | "Defaults to Discard, which loses unsaved level changes". The scripting guide says the default is Fail. Always pass the policy: `unreal.LevelEditorUnsavedChangesPolicy.SAVE`, `.FAIL` or `.DISCARD` | [py-LevelEditorSubsystem], [guide] |
| `LevelEditorSubsystem.save_current_level() -> bool` | The level must have been saved once before. In a World Partition map this call does not save the external actor packages (web [vibeue]) | [py-LevelEditorSubsystem] |
| `EditorLoadingAndSavingUtils.save_dirty_packages(save_map_packages, save_content_packages) -> bool` | "Looks at all currently loaded packages and saves them if their 'bDirty' flag is set." No dialog | [py-EditorLoadingAndSavingUtils] |
| `EditorLoadingAndSavingUtils.save_packages(packages, only_dirty) -> bool` | Saves the packages you name. With `only_dirty=False` it also saves packages that are not marked as changed. This is the safe call for external actors and landscapes | [py-EditorLoadingAndSavingUtils] |
| `EditorLoadingAndSavingUtils.new_blank_map(save_existing_map)`, `new_map_from_template(...)`, `load_map(filename)`, `save_map(world, asset_path)` | Older route. None of them has a parameter for World Partition, so use `new_level` | [py-EditorLoadingAndSavingUtils] |

Facts about new partitioned maps (doc [wp]):

- New worlds use the "Runtime Hash Set" with one main partition: a Loose Hierarchical Grid, cell size 12,800 cm, loading range 25,600 cm, 2D. Epic's City Sample uses 12,800 cm for both.
- Epic advises to "start with a single partition; using more than one partition can negatively impact performance."
- One File Per Actor is on by default with World Partition (doc [ofpa]). It exists only in the editor: cooked maps embed the actors (doc [ofpa]).
- The project settings under Engine > World Partition decide whether maps created in the Content Browser are partitioned (off by default) and streamed (on by default). The page names the Content Browser only, so check streaming after `new_level` with the code below.
- When streaming is switched on for the first time in a level, the editor "creates a Runtime Hash Set with a single main partition", and in the editor window it asks for confirmation first (doc [wp]). The Python functions for the grid need that Runtime Hash Set. So call `set_streaming_enabled(True)` before every other grid function. Whether the Python call also asks for confirmation is not documented; `-unattended` suppresses dialogs, and the probe shows it.

### 5.2 Sample: new map, runtime grid, actors, save

```python
# job_world.py : full editor, not a commandlet
import unreal

MAP = "/Game/Maps/World"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)

if unreal.EditorAssetLibrary.does_asset_exist(MAP):
    ok = les.load_level(MAP, unreal.LevelEditorUnsavedChangesPolicy.FAIL)
else:
    ok = les.new_level(MAP, is_partitioned_world=True)
if not ok:
    raise RuntimeError("map not available: " + MAP)

# Streaming and grid. These functions are new in 5.9.
world = ues.get_editor_world()
wps = unreal.get_world_subsystem(world, unreal.WorldPartitionSubsystem)
wps.set_streaming_enabled(True)                          # first: it creates the Runtime Hash Set
if not wps.is_streaming_enabled():
    raise RuntimeError("streaming is still off")
grid = wps.get_runtime_partition(wps.get_runtime_partition_names()[0])
grid.set_editor_property("cell_size", 12800)
grid.set_editor_property("loading_range", 25600)

# Actors
mesh = unreal.load_asset("/Game/Meshes/SM_Bench")
actor = eas.spawn_actor_from_object(mesh, unreal.Vector(1000, 200, 0), unreal.Rotator(roll=0, pitch=0, yaw=90))
if actor is None:                                        # reported for commandlets, see 1.3
    raise RuntimeError("nothing spawned for " + mesh.get_path_name())
actor.set_actor_label("Bench_0001")
actor.set_folder_path("Props/Benches")
actor.set_editor_property("is_spatially_loaded", True)
actor.set_editor_property("runtime_grid", "None")        # None = the first partition
actor.set_editor_property("tags", ["gen:props"])
actor.static_mesh_component.set_editor_property("mobility", unreal.ComponentMobility.STATIC)

light = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 5000))
light.set_editor_property("is_spatially_loaded", False)   # always loaded

# Save the map package and every external actor package, dirty or not.
def save_world(world, actors):
    packages = {world.get_package().get_name(): world.get_package()}
    for a in actors:
        if not a.is_package_external():
            raise RuntimeError("no own file: " + a.get_actor_label())
        packages[a.get_package().get_name()] = a.get_package()
    util = unreal.EditorLoadingAndSavingUtils
    if not util.save_packages(list(packages.values()), only_dirty=False):
        raise RuntimeError("save failed, see LogSavePackage")
    if not util.save_dirty_packages(True, True):              # everything else that changed
        raise RuntimeError("save failed, see LogSavePackage")
    left = list(util.get_dirty_map_packages()) + list(util.get_dirty_content_packages())
    if left:
        raise RuntimeError("still unsaved: %s" % [p.get_name() for p in left])

save_world(world, [actor, light])

problems = [m for m in wps.check_for_errors() if m.severity == unreal.WorldPartitionCheckSeverity.ERROR]
if problems:
    raise RuntimeError("; ".join(m.message for m in problems))
```

(Every class, function and property name above was checked against the 5.9 reference. The script itself was not run.)

### 5.3 Rules for the 5.9 World Partition functions

All from [py-WorldPartitionSubsystem], doc:

- They need an editor world outside Play In Editor. When a call is refused, "Python raises a RuntimeError instead" of returning false, so no return check is needed.
- "Treat the runtime partitions array of a WorldPartitionRuntimeHashSet as read-only, and change runtime partitions through this subsystem": `get_runtime_partition(name)` returns the object, and its editor properties can be changed.
- `get_runtime_partition_names()` and `get_runtime_partition(name)`: "The runtime hash must be a WorldPartitionRuntimeHashSet". On a map without it they raise.
- `add_runtime_partition(name, unreal.RuntimePartitionLHGrid)`, `rename_runtime_partition`, `remove_runtime_partition`. A name cannot be `None` and cannot contain `.` or `:` (doc [wp]).
- `set_hlod_setup_layers(partition_name, setup_name, [layers])` and `add_hlod_setup(partition_name, setup_name)` assign HLOD layers.
- `build_hlods(world, hlod_layer=None, force_build=False)`, `delete_hlods(world)` and `build_mini_map(world)` start an external process. "Every modified package must be saved first." The map is closed and reopened, so all Python references to the world, its actors and its subsystems become invalid.
- `check_for_errors()` returns the World Partition problems of Map Check. `repair_errors()` fixes actors that are not in external files, unsaved data layers and broken actor files.
- `generate_streaming_descriptor()` returns the cells a cook would make, without cooking. Only saved actors count. This gives an automatic test for "too many actors in one cell".

### 5.4 Loading parts of a partitioned map

- `EditorActorSubsystem.get_all_level_actors()` returns loaded actors only (doc [py-EditorActorSubsystem]).
- After `load_level` from Python all cells were unloaded for the rest of the session in one 5.9 project (web [vibeue]). So load actors by descriptor before you edit an existing map: `unreal.WorldPartitionBlueprintLibrary.get_actor_descs()` or `get_intersecting_actor_descs(box)`, then `load_actors([d.guid for d in descs])` or `pin_actors(...)`, and `unload_actors(...)` after saving (doc [py-WorldPartitionBlueprintLibrary]).
- Simplest rule for generated content: give each generated actor a tag or folder, delete the old ones by descriptor, and create the map content again from data.

### 5.5 Many equal objects

One actor per lamp or tree is expensive in actors and files. Options that scripts can use:

| Option | Call | Note |
|---|---|---|
| Foliage | `unreal.InstancedFoliageActor.add_instances_and_wait(world, foliage_type, transforms)` | New in 5.9. "Each call rebuilds the whole tree of the affected components, so pass all transforms in one call" (doc [py-InstancedFoliageActor]) |
| PCG | Section 11 | Instances are regenerated from the graph |
| Instanced mesh component on an actor | `add_instances(transforms, should_return_indices, world_space=False)` (doc [py-InstancedStaticMeshComponent]). Add the component in C++, or with `SubobjectDataSubsystem.add_new_subobject(params)` (doc [py-SubobjectDataSubsystem]) | A small C++ actor with a ready component is the simpler way (my view) |
| Level instance | `unreal.LevelInstanceSubsystem.create_level_instance_from_actors(actors, level_package_name, ...)` | New in 5.9 (doc [py-LevelInstanceSubsystem]) |

### 5.6 Data Layers and HLOD layers

```python
tools = unreal.AssetToolsHelpers.get_asset_tools()
dl_asset = tools.create_asset("DL_Night", "/Game/DataLayers", unreal.DataLayerAsset, unreal.DataLayerFactory())
dl_asset.set_editor_property("data_layer_type", unreal.DataLayerType.RUNTIME)
dls = unreal.get_editor_subsystem(unreal.DataLayerEditorSubsystem)
p = unreal.DataLayerCreationParameters()
p.set_editor_property("data_layer_asset", dl_asset)
inst = dls.create_data_layer_instance(p)
dls.add_actors_to_data_layer([actor], inst)

hlod = tools.create_asset("HLOD_Props", "/Game/HLOD", unreal.HLODLayer, unreal.HLODLayerFactory())
hlod.set_editor_property("layer_type", unreal.HLODLayerType.INSTANCING)
actor.set_editor_property("hlod_layer", hlod)
```

(doc [py-DataLayerEditorSubsystem], [py-DataLayerCreationParameters], [py-HLODLayer]; not run)

### 5.7 Files on disk

- External actor files have encoded names. Epic's page advises to submit content and actor files from within the editor, because a partial submit can leave dangling references (doc [ofpa]). For a scripted project this means: always commit the whole `Content/` change of one job, never single files.
- What one 5.9 project measured (web [vibeue]): `save_current_level()` does not save external actor packages. `spawn_actor_from_object` writes the actor file at once and does not mark it as changed, but a later `set_actor_location` is not written. After `destroy_actor` the emptied package must be saved too, otherwise the old file brings the actor back. So change first, then save all touched packages with `only_dirty=False`, and compare the files with `git status` afterwards.
- `actor.get_package()` returns the actor's own package and `actor.is_package_external()` tells whether it has one (doc [py-ObjectBase]).
- The folder for actors is `Content/__ExternalActors__/<map path>/` (web [vibeue]). `Content/__ExternalObjects__/<map path>/` is the one for folders and data layers (memory). Copy or delete both together with the `.umap`.
- Do not move or rename `.uasset` files with Python file functions: "Never use file management modules built in to Python to work directly with your Asset files on disk" (doc [guide]).

### 5.8 Builder commandlets

Form (doc [builders]):

```bat
UnrealEditor-Cmd.exe Game.uproject /Game/Maps/World -run=WorldPartitionBuilderCommandlet -Builder=<Name> [-AllowCommandletRendering] [-SCCProvider=None] [builder options]
```

The page writes `UnrealEditor.exe`. The console variant `UnrealEditor-Cmd.exe` takes the same arguments (memory). The target can be one map, a comma-separated list, a content folder or `*`. If one map fails, the builder goes on and ends with a non-zero exit code. If a builder needs rendering and `-AllowCommandletRendering` is missing, the run fails.

| Builder | Rendering | Useful options |
|---|---|---|
| `WorldPartitionHLODsBuilder` | Only to build geometry | `-SetupHLODs -BuildHLODs`, `-RebuildHLODs`, `-DeleteHLODs`, `-ReportOnly`, `-DumpStats`, `-BuildHLODLayer=` |
| `WorldPartitionNavigationDataBuilder` | No | `-CleanPackages` |
| `WorldPartitionLandscapeBuilder` | Yes | Grass maps, physical materials, landscape Nanite data. Loads the entire world |
| `PCGWorldPartitionBuilder` | Yes in Epic's example | `-IncludeGraphNames=A;B`, `-GenerateComponentEditingModeNormal`, `-OneComponentAtATime`, `-IterativeCellLoading`, `-IterativeCellSize=` (default 25,600 cm), `-IgnoreGenerationErrors`, `-AssetGatherAll` ("Required if the builder needs to access assets not referenced in the level") |
| `WorldPartitionMiniMapBuilder`, `WorldPartitionStaticLightingBuilder`, `WorldPartitionRuntimeVirtualTextureBuilder` | Yes | |
| `WorldPartitionResaveActorsBuilder`, `WorldPartitionRenameDuplicateBuilder`, `WorldPartitionFoliageBuilder`, `WorldPartitionLandscapeSplineMeshesBuilder` | No | `-NewPackage=`, `-NewGridSize=` |

An existing non-partitioned level can be converted with `-run=WorldPartitionConvertCommandlet Map.umap -AllowCommandletRendering`, with `-ConversionSuffix` (writes a new map with the suffix `_WP`), `-ReportOnly`, `-DisableStreaming` and others (doc [wp]).

### 5.9 Landscape from Python (new in 5.9)

`unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)`, "The API is experimental: it may change or be removed in a later release without deprecation" (all doc [py-LandscapeEditorSubsystem]):

- `create_landscape(location, rotation, scale, component_count, sections_per_component, quads_per_section, material=None, world_partition_grid_size=2)`. `component_count` is an `unreal.IntPoint`, for example `unreal.IntPoint(16, 16)`, and `sections_per_component` is 1 or 2. Vertices per axis = components x sections x quads + 1. The location is the centre, the actor sits at the minimum corner.
- Limits: quads per section 7, 15, 31, 63, 127 or 255; at most 8192 vertices per axis; "In a World Partition world the landscape may have at most 16 components per axis (larger ones use regions, which are not supported here)". With 16 components, 2 sections and 255 quads that gives 8161 vertices.
- Height range: `Location.Z - 256 * Scale.Z` to `Location.Z + 256 * Scale.Z`. Stored value = `32768 + (Height - Location.Z) * 128 / Scale.Z`.
- `import_heightmap_from_file(landscape, edit_layer_name, file_path, resample=False, flip_y=False)` takes a 16-bit `.png`, `.r16` or `.raw`. The first row of the file is the edge with the smallest Y; pass `flip_y=True` for files that start at the largest Y. In Unreal's left-handed axes a map is not mirrored when +X is east and +Y is south (or +X north and +Y east); with +X east and +Y south a raster that has north in its first row fits without a flip (inference). A size that does not match raises unless `resample=True`. The new landscape has one edit layer called `Layer`. `import_weightmap_from_file` takes 8-bit files per paint layer. `set_heightmap_data(landscape, layer, heights)` takes world heights in cm from a list.
- Paint layers need a layer info asset: `create_target_layer_info(name, folder)`, then `landscape.set_target_layer_info(name, info)` (doc [py-Landscape]). The asset is called `<name>_LayerInfo`. The function does not save it ("save it with EditorAssetLibrary") and it "raises if the asset already exists", so test with `does_asset_exist` first in a repeatable job.
- `create_landscape`: "The merged landscape textures update over the following frames." So the editor must tick before the first save.
- Changes made by a script may not be marked as unsaved. Since 5.5 the default Landscape Dirtying Mode is "In Landscape Mode And User Triggered Changes" (olddoc [rn55]), and a script works outside of Landscape Mode. One 5.9 project saw changed proxies with an empty list of dirty packages (web [vibeue]). Save the landscape and all `LandscapeStreamingProxy` actors with `save_packages(..., only_dirty=False)` as in 5.2.
- Writing raises an error if a streaming proxy of the landscape is not loaded. Reading the merged result raises "in a commandlet or with -NullRHI". One 5.9 project reports that a landscape made in a headless run was broken (web [vibeue]). So create landscapes in the full editor with `-RenderOffScreen`, let the editor tick some frames, and save after that.

## 6. Importing meshes

### 6.1 Which route

| Route | Use it for | State in 5.9 |
|---|---|---|
| Interchange through Python: `InterchangeManager.import_asset(content_path, source_data, params)` | glTF/GLB, OBJ, textures, USD, FBX | The framework is on by default and has no Beta or Experimental label (doc [pl-Interchange]). FBX inside Interchange is "currently Experimental" (doc [interchange]). USD needs the Experimental plugin `InterchangeOpenUSD` (doc [pl-InterchangeOpenUSD]), although the 5.8 notes call USD through Interchange "production ready for asset import" (olddoc [rn58]) |
| `AssetImportTask` with `AssetTools.import_asset_tasks([...])` | Legacy FBX with `FbxImportUI` options, simple files | Works for all formats: "If the file format is not supported by Interchange, Unreal Engine uses the legacy framework" (doc [interchange]) |
| Geometry Script buffers, no file at all | Exact control over vertices, normals, UV sets, colours | Section 10. Beta by its guide |

### 6.2 Interchange sample

This follows Epic's own Python sample (doc [interchange]), with 5.9 names. It copies the default pipeline, changes the copy and passes it to the import.

```python
# import_mesh.py : works in a commandlet
import os, unreal

eas = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
TMP = "/Interchange/Pipelines/Transient/"

def import_glb(file, folder, name, nanite=True):
    pp = TMP + "P_" + name
    if eas.does_asset_exist(pp):
        eas.delete_asset(pp)
    pl = eas.duplicate_asset("/Interchange/Pipelines/DefaultGLTFAssetsPipeline", pp)
    if pl is None:
        raise RuntimeError("pipeline copy failed")

    pl.set_editor_property("asset_name", name)
    pl.set_editor_property("use_source_name_for_asset", False)
    pl.set_editor_property("asset_type_sub_folders", False)
    pl.set_editor_property("scene_name_sub_folder", False)

    cm = pl.common_meshes_properties
    cm.set_editor_property("force_all_mesh_as_type", unreal.InterchangeForceMeshType.IFMT_STATIC_MESH)
    cm.set_editor_property("recompute_normals", False)       # keep custom normals
    cm.set_editor_property("recompute_tangents", True)
    cm.set_editor_property("use_mikk_t_space", True)
    cm.set_editor_property("use_full_precision_u_vs", True)
    cm.set_editor_property("vertex_color_import_option", unreal.InterchangeVertexColorImportOption.IVCIO_REPLACE)

    mp = pl.mesh_pipeline
    mp.set_editor_property("combine_static_meshes_behavior", unreal.InterchangeCombineStaticMeshesBehavior.ALL)
    mp.set_editor_property("build_nanite", nanite)
    mp.set_editor_property("nanite_triangle_threshold", 0)   # 0 = always
    mp.set_editor_property("generate_lightmap_u_vs", False)
    mp.set_editor_property("collision", True)
    mp.set_editor_property("import_collision_according_to_mesh_name", True)
    mp.set_editor_property("fallback_collision_type", unreal.InterchangeMeshCollision.CONVEX26DOP)

    pl.material_pipeline.set_editor_property("import_materials", False)
    pl.material_pipeline.texture_pipeline.set_editor_property("import_textures", False)

    params = unreal.ImportAssetParameters()
    params.set_editor_property("is_automated", True)
    params.set_editor_property("replace_existing", True)
    params.set_editor_property("override_pipelines", [
        unreal.SoftObjectPath(pp + ".P_" + name),
        unreal.SoftObjectPath("/Interchange/Pipelines/DefaultGLTFPipeline")])   # second pipeline for glTF

    src = unreal.InterchangeManager.create_source_data(file)
    made = unreal.InterchangeManager.get_interchange_manager_scripted().import_asset(folder, src, params)
    eas.delete_asset(pp)
    meshes = [o for o in (made or []) if isinstance(o, unreal.StaticMesh)]    # None = import failed
    if len(meshes) != 1 or meshes[0].get_name() != name:
        raise RuntimeError("import failed: %s gave %s" % (file, [o.get_path_name() for o in (made or [])]))
    if not eas.save_loaded_asset(meshes[0], only_if_is_dirty=False):
        raise RuntimeError("save failed: " + name)
    return meshes[0]
```

(Names checked against the 5.9 reference, not run.)

- `import_asset` is documented as "a synchronous asset import process". It returns the list of imported objects, or `None` when the import failed (doc [py-InterchangeManager]). In 5.1 it returned too early in a commandlet and the process crashed on exit; an Epic developer called it a bug and advised to use `AssetImportTask` in that case (web [forum-ix-cmdlet], 2022). I found no later report. If it still happens, call `wait_until_all_tasks_done(False)` on the manager after the import (doc [py-InterchangeManager]), or use an `AssetImportTask`: it uses the default Interchange pipelines of the project. With the task you cannot rely on changed default settings: in 5.1 a changed Nanite option of the default pipeline was ignored in a commandlet until somebody clicked "Reset to Default" in the import dialog (web [forum-ix-cmdlet]). So pass settings through `override_pipelines` as in the sample, or set them on the asset after the import (section 7).
- Skinned glTF: the shipped preset `DefaultGLTFAssetsPipeline` was set to "Do Not Combine Skeletal Meshes" in 5.8, so one character with three mesh nodes became three skeletal meshes (web [forum-gltf-preset]). Set `combine_skeletal_meshes_behavior` to `unreal.InterchangeCombineSkeletalMeshesBehavior.BY_SKELETON` on the copy of the pipeline yourself (doc [py-InterchangeGenericMeshPipeline] for the name). For static meshes the sample sets its own value already.
- Pipelines per format (doc [interchange]): glTF uses `DefaultGLTFAssetsPipeline` and `DefaultGLTFPipeline`; USD uses `/InterchangeOpenUSD/Pipelines/DefaultUSDAssetsPipeline`, `/InterchangeOpenUSD/Pipelines/DefaultUSDPipelineAssetImport` and `/Interchange/Pipelines/DefaultMaterialXPipeline`; all other formats use `/Interchange/Pipelines/DefaultAssetsPipeline`.
- FBX and USD through Interchange are switched on with the console commands `Interchange.FeatureFlags.Import.FBX true` and `Interchange.FeatureFlags.Import.USD true` (doc [interchange]). The 5.9 variable list shows the FBX flag as `false` by default, and the flags for OBJ, PNG, JPG, TGA, TIFF, EXR, HDR and MaterialX as `true` (doc [cvars]). It lists no flag for glTF. `Interchange.FeatureFlags.Import.Substrate` is `true`: in a Substrate project, materials that Interchange imports use Substrate (doc [cvars]). The sample above imports no materials, so this matters only when you switch them on. One 5.9 user also found that the default glTF parent material has no usage flag for static lighting, so parts turned gray after a light bake (web [forum-59-report]): give imported meshes your own materials.
- `combine_static_meshes` in Epic's sample is deprecated. The current name is `combine_static_meshes_behavior` with `ALL`, `DO_NOT_COMBINE` or `VISIBLE_ONLY` (doc [py-InterchangeGenericMeshPipeline]).
- `bake_meshes` applies the node transforms to the vertices. With it on, the pivot becomes the scene origin (doc [py-InterchangeGenericCommonMeshesProperties], web [forum-pivot]). So export each model with its pivot at the origin.
- Collision by name: meshes called `UBX_`, `UCP_`, `USP_` or `UCX_` plus the mesh name become box, capsule, sphere or convex collision (doc [py-InterchangeGenericMeshPipeline]).
- An import offset is applied twice to skinned glTF meshes in 5.8.4, reported on 2026-12-01 (web [forum-offset]). Do not use import offsets; correct the source file.

### 6.3 Legacy task sample (FBX)

```python
ui = unreal.FbxImportUI()
ui.set_editor_property("automated_import_should_detect_type", False)
ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
ui.set_editor_property("import_mesh", True)
ui.set_editor_property("import_as_skeletal", False)
ui.set_editor_property("import_materials", False)
ui.set_editor_property("import_textures", False)
sm = ui.static_mesh_import_data
sm.set_editor_property("combine_meshes", True)
sm.set_editor_property("build_nanite", True)
sm.set_editor_property("auto_generate_collision", False)
sm.set_editor_property("generate_lightmap_u_vs", False)
sm.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
sm.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
sm.set_editor_property("convert_scene", True)
sm.set_editor_property("convert_scene_unit", True)

t = unreal.AssetImportTask()
t.set_editor_property("filename", "C:/work/src/SM_Bench.fbx")
t.set_editor_property("destination_path", "/Game/Meshes")
t.set_editor_property("automated", True)          # no dialogs
t.set_editor_property("replace_existing", True)
t.set_editor_property("save", True)
t.set_editor_property("options", ui)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
if not t.get_editor_property("imported_object_paths"):
    raise RuntimeError("nothing imported")
```

The task reference says that `destination_name` is ignored when Interchange does the import: "the name must be set in a pipeline" (doc [py-AssetImportTask]). So name the file like the asset.

### 6.4 Units and axes

Unreal is left-handed with +Z up, +X forward and +Y right (doc [axes]). One unit is one centimetre (doc [units]). Blender is right-handed, Z up, in metres.

| Format | File convention | What Unreal does | Blender point (x, y, z) in metres arrives at | How sure |
|---|---|---|---|---|
| glTF / GLB | Metres, Y up, front +Z | Converts units and axes by itself | (100x, -100y, 100z) | The scale: Epic's exporter uses 0.01 from cm to m (doc [gltf-export]) and the old importer had a default scale of 100 (olddoc [gltf-old]). The axis order follows from Epic's support article for right-handed Y-up files, which "requires swapping the Y and Z values for position and scale" (web [kb-axes], written for Maya): glTF (x, y, z) becomes Unreal (100x, 100z, 100y). Test it with the probe |
| FBX | Any, stored in the file | `convert_scene` turns the axes, `convert_scene_unit` turns the unit into centimetres. Front is -Y, or +X with `force_front_x_axis` (doc [fbx-options]) | Depends on the exporter settings | doc for the options |
| OBJ | None stored | Reads 1 unit as 1 cm and Z as up. A default Blender export arrives at 1/100 size and lying on its side. Export with Forward Y, Up Z, Scale 100 | (100x, -100y, 100z) expected, test it | web [obj-2026], done with 5.6 |
| USD | `metersPerUnit` and `upAxis` are stored in the file | The importer has stage options for both. Default is 0.01 m per unit and Z up "which equals the UE convention" (doc [py-UsdStageOptions]). `override_stage_options` in the translator settings ignores the file's own values (doc [py-InterchangeUsdTranslatorSettings]) | (100x, -100y, 100z) expected, test it | doc for the options |

Front direction: a point on Blender's +X axis stays on Unreal's +X axis with this mapping, and +X is Unreal's forward. So build vehicles, characters and props with their front towards +X in Blender. A model that faces glTF's own front (+Z, which is Blender's -Y) faces +Y in Unreal and needs a yaw of -90 degrees. This follows from the mapping only. The page [gltf-front] says the same, but it also says that its scripts "have not run inside Unreal Editor", so it is no second proof.

Because Unreal is left-handed, one axis changes its sign in every format. Do one test with an asymmetric mesh (for example a box from (0,0,0) to (1,2,3) metres with a different colour on each side) and assert the bounds with `static_mesh.get_bounding_box()`. Then fix the rule in the export script.

### 6.5 Which format is the most reliable for static meshes

| Need | GLB | FBX | OBJ | USD |
|---|---|---|---|---|
| Several UV sets | Yes: the reader knows `TEXCOORD_0` to `TEXCOORD_7` (doc [gltf-attr]) | Yes (doc [fbx-static]) | One set | Yes, but primvars may land on other UV indexes than the material expects (doc [py-InterchangeUsdPipeline]) |
| Custom normals | Yes, `NORMAL` and `TANGENT` (doc [gltf-attr]) | Yes | Yes | Yes |
| Vertex colours | One set, `COLOR_0` (doc [gltf-attr]) | Yes (doc [fbx-static]) | Not in the standard | Yes (`displayColor`) |
| Units and axes fixed by the format | Yes | No, exporter settings | No | Stored in the file |
| Written by own code without an SDK | Yes, small JSON plus binary | No | Yes | Yes as text (`.usda`), large files |
| Label in 5.9 | None | None for the legacy importer, Experimental in Interchange | None | Plugin Experimental |

Recommendation: write binary glTF (`.glb`) with own Python code or with Blender, one mesh per file, pivot at the origin, metres, triangles only. It is the only format of the four with fixed units, eight UV sets, custom normals and a file that is easy to generate and check on Linux. Use FBX for skeletal meshes and animation from outside sources ("FBX remains the main data format to import 3D models", olddoc [rn58]). Use Geometry Script (section 10) as a fall-back when an importer changes data. The entries for OBJ and USD without a link are from memory.

### 6.6 Vertex colours may change their values

- A bug report from June 2026 for 5.7 says that a static mesh built from a mesh description with the colour 0.5 shows about 0.73 (web [forum-vcol]). The user read the value from the screen with a colour picker. A screen shows linear 0.5 as about 0.73 anyway, so the report does not prove that the stored value is wrong.
- FBX colours are treated as sRGB and converted to linear when imported (Epic staff, web [forum-vcol-fbx]). For FBX files a power of 2.2 in the material corrected washed-out colours (web [forum-vcol-gltf], 2014). That thread proves nothing for glTF: Epic's answer there from 2022 is that the glTF importer did "not support vertex color yet", planned for 5.1.
- Unconfirmed, test on the PC first: whether a value v in `COLOR_0` of a GLB arrives in the material's Vertex Color node unchanged or as the sRGB-encoded value of v. No source settles it for 5.9. If colours hold masks (wetness, dirt, wind), and the probe shows a change, either undo it in a material function or store the decoded value in the file. Test with vertices of exactly 0, 0.25, 0.5 and 1.
- Nanite keeps vertex colours: it "supports multiple UVs and vertex colors" (doc [nanite]).

## 7. Nanite on static meshes

### 7.1 Sample

```python
# Works on an imported mesh. Names checked against the 5.9 reference, not run.
import unreal
unreal.load_module("StaticMeshEditor")                     # needed in a commandlet, see 1.6
smes = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
mesh = unreal.load_asset("/Game/Meshes/SM_Bench")

# 0. Build in the foreground, so that step 4 sees the real result (see 7.4).
unreal.SystemLibrary.execute_console_command(None, "Editor.AsyncStaticMeshCompilation 0")

# 1. Build settings of LOD 0 first, without a rebuild for every single value.
bs = smes.get_lod_build_settings(mesh, 0)
bs.recompute_normals = False
bs.recompute_tangents = True
bs.use_mikk_t_space = True
bs.generate_lightmap_u_vs = False
bs.use_full_precision_u_vs = True
bs.distance_field_resolution_scale = 1.0
smes.set_lod_build_settings(mesh, 0, bs)

# 2. Nanite settings. The struct is a copy: read, change, write back.
ns = smes.get_nanite_settings(mesh)
ns.enabled = True
ns.keep_percent_triangles = 1.0
ns.generate_fallback = unreal.NaniteGenerateFallback.ENABLED
ns.fallback_target = unreal.NaniteFallbackTarget.RELATIVE_ERROR
ns.fallback_relative_error = 1.0
smes.set_nanite_settings(mesh, ns, apply_changes=True)      # True = rebuild now

# 3. Collision
if smes.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.NDOP26) < 0:    # returns an index
    raise RuntimeError("no collision: " + mesh.get_path_name())
# or, for a building shell where walking through doors matters (5.9):
# smes.set_collision_complexity(mesh, unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)

# 4. Prove it, then save
if not mesh.has_valid_nanite_data():
    raise RuntimeError("no Nanite data: " + mesh.get_path_name())
unreal.log("nanite triangles %d, fallback %d, uv sets %d" % (
    mesh.get_num_nanite_triangles(), mesh.get_num_triangles(0), mesh.get_num_tex_coords(0)))
unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
```

Sources: [py-StaticMeshEditorSubsystem], [py-MeshNaniteSettings], [py-MeshBuildSettings], [py-StaticMesh] (all doc). `has_valid_nanite_data()` and `set_collision_complexity()` are new in 5.9 (tested against the 5.8 reference).

### 7.2 The settings that matter

| Field of `MeshNaniteSettings` | Meaning in the reference (doc [py-MeshNaniteSettings]) | My advice |
|---|---|---|
| `enabled` | "If true, Nanite data will be generated" | On for all opaque and masked meshes |
| `shape_preservation` | `NONE`, `PRESERVE_AREA`, `VOXELIZE` | `VOXELIZE` for leaves and grass: "Simplify triangles to voxels in the distance to preserve the perceived volume of the object. Useful for foliage that thins out otherwise." `PRESERVE_AREA` is described as the older foliage technique, `NONE` does nothing (doc [py-NaniteShapePreservation]). Compare on one tree first |
| `explicit_tangents` | "Whether to store explicit tangents instead of using the implicitly derived ones" | Off, on only when a normal map shows seams |
| `lerp_u_vs` | "Whether to interpolate UVs when simplifying" | Off if a UV set stores indexes or other data that must not be mixed |
| `position_precision` | Step size is 2^(-value) cm, `MIN_int32` is automatic | Automatic. Set the same fixed value on modular kit pieces if gaps appear (my view) |
| `keep_percent_triangles`, `trim_relative_error` | Reduce the source | 1.0 and 0 |
| `generate_fallback`, `fallback_target`, `fallback_percent_triangles`, `fallback_relative_error` | Control the fallback mesh | See 7.3 |
| `max_edge_length_factor` | Maximum distance between vertices on screen; "Can be used to prevent oversimplification" | For meshes that bend by World Position Offset or splines |
| `target_minimum_residency_in_kb` | How much stays in memory | 0 |

### 7.3 Facts from Epic's Nanite page that decide the content rules (doc [nanite])

- Nanite works for static, instanced, hierarchical instanced, spline and skeletal mesh components, geometry collections, foliage and landscape grass.
- Hard limit: 16 million instances streamed in at one time, counting all instances and not only Nanite ones.
- Only the blend modes Opaque and Masked work. Any other material is replaced by a default material, with a warning in the Output Log. So glass must be a separate mesh without Nanite. A script can check this: read `blend_mode` of each slot's material before it enables Nanite.
- Morph targets do not work. World Position Offset works "but it is limited": clamp the displacement.
- Not supported: distance culling and minimum screen radius, lighting channels, forward rendering, MSAA, mesh decals that need translucency.
- "The Fallback Mesh is used for Nanite-enabled meshes by default" in ray tracing. A lower Fallback Relative Error gives rays more triangles. Direct ray tracing of Nanite (`r.RayTracing.Nanite.Mode 1`) is marked Experimental.
- Custom UVs and the Vertex Interpolator are evaluated three times per pixel. Custom HLSL nodes "might result in artifacts".

### 7.4 When is the build finished?

- The editor builds static meshes and textures in the background. `Editor.AsyncStaticMeshCompilation` and `Editor.AsyncTextureCompilation` are 1 by default, and "static meshes will be replaced by placeholders until they are ready" (doc [cvars]). A script that asks for Nanite data right after a change can therefore meet a placeholder (inference).
- The simplest cure is to switch this off for content jobs. In the script: `unreal.SystemLibrary.execute_console_command(None, "Editor.AsyncStaticMeshCompilation 0")` (doc [py-SystemLibrary] for the function). For the whole process, on the command line (doc [config] for the form):

```text
-ini:Engine:[ConsoleVariables]:Editor.AsyncStaticMeshCompilation=0,[ConsoleVariables]:Editor.AsyncTextureCompilation=0
```

  The page describes only the values 1 (on) and 2 (paused). That 0 means off is not written there, but the sister variable `Editor.AsyncAssetCompilation` has the same help text and the value 0 by default (doc [cvars]), so 0 is a legal value and means "not enabled". Whether the build then finishes inside the call is unconfirmed. The probe in section 14 checks it.
- The Python reference has no function that waits for asset builds (I searched the 5.9 class index for "compile" and "compiling").
- C++ has it: `FAssetCompilingManager::Get().FinishAllCompilation()` "Blocks until completion of all assets", `GetNumRemainingAssets()` (doc [cpp-assetcompile]); for shaders `GShaderCompilingManager->FinishAllCompilation()` and `GetNumRemainingJobs()` (doc [cpp-shadercompile]; the names of the global accessors are from memory).
- If the switch is not enough, put three small functions into an editor-only C++ module of the project, so that Python can call them as `unreal.<Library>.<name>()`:

```cpp
// Editor module. Exposed to Python because of UFUNCTION(BlueprintCallable) (doc: scripting guide).
UCLASS()
class UBuildToolsLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="BuildTools") static void FinishAllCompilation();     // FAssetCompilingManager::Get().FinishAllCompilation();
    UFUNCTION(BlueprintCallable, Category="BuildTools") static int32 NumRemainingAssets();      // FAssetCompilingManager::Get().GetNumRemainingAssets();
    UFUNCTION(BlueprintCallable, Category="BuildTools") static void ExitProcess(int32 Code);    // FPlatformMisc::RequestExitWithStatus(false, (uint8)Code);
};
```

`RequestExitWithStatus(bool Force, uint8 ReturnCode, const TCHAR* CallSite)` takes an 8-bit code (doc [cpp-misc]).

## 8. Textures

### 8.1 Settings per kind of map

| Map | `srgb` | `compression_settings` | `lod_group` | Material sampler type (virtual texture form) |
|---|---|---|---|---|
| Base colour | True | `TC_DEFAULT` (or `TC_BC7` for fewer artefacts, larger) | `TEXTUREGROUP_WORLD` | `SAMPLERTYPE_COLOR` (`SAMPLERTYPE_VIRTUAL_COLOR`) |
| Normal | False | `TC_NORMALMAP` | `TEXTUREGROUP_WORLD_NORMAL_MAP` | `SAMPLERTYPE_NORMAL` (`SAMPLERTYPE_VIRTUAL_NORMAL`) |
| Packed AO / roughness / metal | False | `TC_MASKS` | `TEXTUREGROUP_WORLD_SPECULAR` | `SAMPLERTYPE_MASKS` (`SAMPLERTYPE_VIRTUAL_MASKS`) |
| One channel (height, mask) | False | `TC_ALPHA` or `TC_GRAYSCALE` | `TEXTUREGROUP_WORLD` | `SAMPLERTYPE_ALPHA`, or `SAMPLERTYPE_LINEAR_GRAYSCALE` |
| HDR sky | False | `TC_HDR` or `TC_HDR_COMPRESSED` | `TEXTUREGROUP_SKYBOX` | `SAMPLERTYPE_LINEAR_COLOR` |

The enum values are from the reference: [py-TextureCompressionSettings], [py-MaterialSamplerType], [py-TextureGroup] (doc). Which one belongs to which map is common practice (memory). `srgb`: "This should be unchecked if using alpha channels individually as masks" (doc [py-Texture2D]).

### 8.2 Sample

```python
# Names checked against the 5.9 reference, not run.
import unreal
KINDS = {
  "BC":  (True,  unreal.TextureCompressionSettings.TC_DEFAULT,   unreal.TextureGroup.TEXTUREGROUP_WORLD),
  "N":   (False, unreal.TextureCompressionSettings.TC_NORMALMAP, unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP),
  "ORM": (False, unreal.TextureCompressionSettings.TC_MASKS,     unreal.TextureGroup.TEXTUREGROUP_WORLD_SPECULAR),
}

def import_texture(file, folder, name, kind, virtual=False):
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", file)              # file name without extension must equal the asset name
    t.set_editor_property("destination_path", folder)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    tex = unreal.load_asset(folder + "/" + name)
    if not isinstance(tex, unreal.Texture2D):
        raise RuntimeError("texture not imported: " + file)
    srgb, comp, group = KINDS[kind]
    tex.set_editor_property("compression_settings", comp)
    tex.set_editor_property("srgb", srgb)                # after the compression setting
    tex.set_editor_property("lod_group", group)
    tex.set_editor_property("flip_green_channel", False) # True for OpenGL style normal maps
    tex.set_editor_property("virtual_texture_streaming", virtual)
    if not unreal.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False):
        raise RuntimeError("save failed: " + name)
    return tex
```

- Set `srgb` after `compression_settings`: changing the compression can reset the sRGB flag (memory). Read the values back and compare them.
- Unreal reads normal maps with the green channel pointing down (DirectX style) (memory). Blender and glTF use the OpenGL style, so set `flip_green_channel` for those, or flip the channel in the file (memory).
- The Interchange texture pipeline has `detect_normal_map_texture`, `flip_normal_map_green_channel`, `import_udi_ms`, `allow_non_power_of_two` and `prefer_compressed_source_data` (doc [py-InterchangeGenericTexturePipeline]). Automatic detection of normal maps can pick the wrong kind for odd textures, so set the values yourself after the import as above.
- `defer_compression` moves the compression to the moment of saving (doc [py-Texture2D]). For a big batch this avoids compressing twice.
- `unreal.GeometryScript_EditorTextureUtils.channel_pack(r, g, b, a, output_srgb)` packs channels from textures inside the engine (doc [py-GeometryScript_EditorTextureUtils]). It is simpler to pack the PNG files on Linux.

### 8.3 Virtual textures

- The project switch is `r.VirtualTextures=True` in the renderer settings (section 13). It is off by default (doc [cvars]), and "Changing this setting requires restarting the editor" (doc [vt-settings]).
- The option "Enable virtual texture on texture import" makes new textures virtual by itself when their size is at least the "Auto Virtual Texturing Size" (doc [vt-settings]). So set `virtual_texture_streaming` explicitly on every texture, as in the sample, and do not rely on the import default.
- A texture with virtual streaming only works with a Virtual sampler type. "Enabling this without using the conversion menu option above will immediately invalidate any existing Materials that reference a converted texture." (doc [svt])
- A virtual texture cannot be put into a texture parameter whose default is not virtual, and the parent material fixes the sampler type for all instances (doc [svt]). So decide per texture family, once: either every texture for a master material parameter is virtual or none is.
- UDIM sets are recognised by names like `MyTexture.1001.png` (doc [svt]).
- "Texture dimensions must be a power of 2" for virtual textures, but they need not be square (doc [svt]). Let the generator on Linux check this.
- If tiles flicker, the pool is too small: `r.VT.Residency.Notify 1` and `r.VT.Residency.Show 1` show it, `r.VT.PoolSizeScale` scales the pools (doc [vtpools]).
- Virtual textures cost at least two texture fetches plus instructions per lookup (doc [svt]). With plenty of video memory they pay off for very large unique textures, not for tiling materials up to 4096 pixels (my view).

## 9. Materials, Substrate and material instances

### 9.1 The functions and their exact rules

All in `unreal.MaterialEditingLibrary` (doc [py-MaterialEditingLibrary]).

| Function | What the reference guarantees |
|---|---|
| `create_material_expression(material, expression_class, x=0, y=0)` | New node. "To call a material function, use CreateMaterialFunctionCall, which also creates the node's pins" |
| `create_material_function_call(material_or_function, function, x, y)` | New in 5.9. Raises if the call would be circular |
| `connect_material_expressions(from, from_output, to, to_input) -> bool` | Output names as in `get_material_expression_output_names`, ignoring case; an empty string means the first pin. Input names as in `get_material_expression_input_names`; "The full property name of a shortened pin also works (e.g. "Coordinates" for "UVs")". `False` means that nothing was connected: always check it |
| `connect_material_property(from, from_output, property) -> bool` | Raises if the material has no input for that property |
| `add_custom_input(custom, name)`, `add_custom_output(custom, name, type)` | New in 5.9. Pins of a Custom (HLSL) node. "A new Custom node already has one unnamed input, which its code can't read and which can't be removed". Spaces are removed from input names. With additional outputs the main output is called `return`. The calls do not recompile the material |
| `recompile_material(material) -> [str]` | "Blocks until the material's shader map finishes compiling, so that errors raised by the shader compiler are reported alongside translation errors." An empty list means success. With `-nullrhi`, or in a commandlet without `-AllowCommandletRendering`, the graph change still reaches the material, "and then a script error is raised" |
| `get_material_error_expressions(material)` | The node behind each error of the last recompile, in the same order |
| `get_statistics(material)` | Instruction and sampler counts. Raises without a renderer |
| `set_base_material_usage(material, usage, value=True)` | Replaces `set_material_usage`, which is deprecated. The flags matter because an unattended or cooked run cannot set them later: `MATUSAGE_NANITE`, `MATUSAGE_INSTANCED_STATIC_MESHES`, `MATUSAGE_SPLINE_MESH`, `MATUSAGE_SKELETAL_MESH`, `MATUSAGE_NIAGARA_SPRITES` and others (doc [py-MaterialUsage]) |
| `update_material_function(function)` | Call it after editing a function, so that the materials that use it are updated |
| `delete_all_material_expressions(material)` | Makes a build script repeatable: empty the graph, then build it again |

### 9.2 Sample: a Substrate master material

```python
# Run it in the full editor, or in a commandlet with -AllowCommandletRendering.
# Class, function and property names checked against the 5.9 reference, not run.
import unreal
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

def pin(names, wanted):
    """Finds a pin by name, ignoring spaces and case ("DiffuseAlbedo" finds "Diffuse Albedo")."""
    key = lambda s: s.replace(" ", "").lower()
    for n in names:
        if key(str(n)) == key(wanted):
            return str(n)
    raise RuntimeError("no pin %r in %s" % (wanted, [str(n) for n in names]))

def link(a, out, b, inp):
    o = pin(mel.get_material_expression_output_names(a), out) if out else ""
    i = pin(mel.get_material_expression_input_names(b), inp) if inp else ""
    if not mel.connect_material_expressions(a, o, b, i):
        raise RuntimeError("not connected: %s.%s -> %s.%s" % (a.get_class().get_name(), o, b.get_class().get_name(), i))

def tex(mat, name, default, sampler, x, y):
    e = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("texture", default)             # the default decides the allowed sampler type
    e.set_editor_property("sampler_type", sampler)
    e.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)  # shared sampler
    return e

def build_master(path, bc, n, orm):
    folder, name = path.rsplit("/", 1)
    mat = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else \
          tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)

    S = unreal.MaterialSamplerType
    t_bc  = tex(mat, "BaseColor", bc,  S.SAMPLERTYPE_COLOR,  -1200, -300)
    t_n   = tex(mat, "Normal",    n,   S.SAMPLERTYPE_NORMAL, -1200,  100)
    t_orm = tex(mat, "ORM",       orm, S.SAMPLERTYPE_MASKS,  -1200,  500)
    conv = mel.create_material_expression(mat, unreal.MaterialExpressionSubstrateMetalnessToDiffuseAlbedoF0, -700, -200)
    slab = mel.create_material_expression(mat, unreal.MaterialExpressionSubstrateSlabBSDF, -300, 0)

    link(t_bc,  "RGB", conv, "BaseColor")
    link(t_orm, "B",   conv, "Metallic")
    outs = [str(o) for o in mel.get_material_expression_output_names(conv)]
    unreal.log("metalness node outputs: %s" % outs)       # expected: diffuse albedo first, F0 second
    mel.connect_material_expressions(conv, outs[0], slab, pin(mel.get_material_expression_input_names(slab), "DiffuseAlbedo"))
    mel.connect_material_expressions(conv, outs[1], slab, pin(mel.get_material_expression_input_names(slab), "F0"))
    link(t_orm, "G",   slab, "Roughness")
    link(t_n,   "RGB", slab, "Normal")

    if not mel.connect_material_property(slab, "", unreal.MaterialProperty.MP_FRONT_MATERIAL):
        raise RuntimeError("front material not connected")
    for u in (unreal.MaterialUsage.MATUSAGE_NANITE, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES):
        mel.set_base_material_usage(mat, u, True)

    errors = mel.recompile_material(mat)
    if errors:
        raise RuntimeError("material %s: %s" % (path, "; ".join(errors)))
    if not unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("save failed: " + path)
    return mat
```

### 9.3 Substrate names

| Item | Name | Source |
|---|---|---|
| Slab node class | `unreal.MaterialExpressionSubstrateSlabBSDF` (shown as "Substrate Slab") | doc [cpp-slab] |
| Slab input names | `DiffuseAlbedo`, `F0`, `F90`, `Roughness`, `Anisotropy`, `Normal`, `Tangent`, `SSSMFP`, `SSSMFPScale`, `SSSPhaseAnisotropy`, `EmissiveColor`, `SecondRoughness`, `SecondRoughnessWeight`, `FuzzAmount`, `FuzzColor`, `FuzzRoughness`, `GlintValue`, `GlintUV` | doc [cpp-slab] |
| Slab properties | `sub_surface_type` (`MSS_NONE`, `MSS_WRAP`, `MSS_TWO_SIDED_WRAP`, `MSS_DIFFUSION`, `MSS_SIMPLE_VOLUME`), `subsurface_profile`, `specular_profile` | doc [py-MaterialExpressionSubstrateSlabBSDF], [py-MaterialSubSurfaceType] |
| Base colour and metal to slab values | `unreal.MaterialExpressionSubstrateMetalnessToDiffuseAlbedoF0`, inputs `BaseColor`, `Metallic`, `Specular` | doc [cpp-metalness] |
| Old shading model in one node | `unreal.MaterialExpressionSubstrateShadingModels` | doc [py-MaterialExpressionSubstrateShadingModels] |
| Mix and layer | `unreal.MaterialExpressionSubstrateHorizontalMixing`, `unreal.MaterialExpressionSubstrateVerticalLayering`; property `use_parameter_blending` | doc [py-MaterialExpressionSubstrateHorizontalMixing], [py-MaterialExpressionSubstrateVerticalLayering] |
| Root input | `unreal.MaterialProperty.MP_FRONT_MATERIAL` | doc [py-MaterialProperty] |

What matters when a script or a hand-written project uses Substrate (doc [substrate]):

- New projects have Substrate on. A project that was written by hand must switch it on itself: `r.Substrate=True` in the renderer settings. The variable is 0 by default (doc [cvars]), and "Existing projects upgrading to UE 5.7 and later will continue to use the non-Substrate path by default". It needs an editor restart. The help text of the variable still says "(Beta)" (doc [cvars]), while the 5.7 notes call Substrate "production-ready and enabled by default" (olddoc [rn57]).
- "Substrate Materials renders black if Substrate is disabled for the project."
- Materials that use the old root inputs still work in a Substrate project: they "are converted to Substrate at compile time". So a script may keep `MP_BASE_COLOR`, `MP_METALLIC`, `MP_ROUGHNESS` and `MP_NORMAL` for simple surfaces. This is the most robust way for hundreds of plain materials, and it is what I recommend for the first milestone.
- The Blendable GBuffer is the default for new projects (fast, one shading model per pixel, no extra cook time). The Adaptive GBuffer gives the full features, costs more per pixel, adds about 15% cook time and forces DBuffer decals on.
- `r.Substrate.BytesPerPixel` is 80 by default; heavier materials are simplified automatically.
- The GBuffer format has the ini key `r.Substrate.ProjectGBufferFormat` in the renderer settings: 0 is Blendable, 1 is Adaptive. No 5.9 page names this key. It is known from Epic's Substrate developer ("MFP based SSS requires r.Substrate.ProjectGBufferFormat 1", web [forum-substrate]) and from project files. The editor writes the line with 0 into new projects. One user upgraded an older project to 5.7, where the line was missing, and found that the default is then "something different from 0", with shader errors until he added the line (web [forum-gbuffer]). A project written by hand has the same gap, so always write the line.
- What Blendable leaves out, in the words of Epic's developer: "Blendable gbuffer won't support colored specular, SSS using MFP, Glint or layering"; a second roughness has no effect either (web [forum-blendable]). A user also saw a dark metal lose the colour of its highlight with a Slab node, while the old root inputs kept it (web [forum-darkmetal], 5.8).
- The sample leaves the ambient occlusion channel unconnected. I found no statement on whether the root node keeps an Ambient Occlusion input next to Front Material; `connect_material_property(t_orm, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)` raises if it does not.

### 9.4 Material instances

```python
def make_instance(path, parent, textures={}, scalars={}, vectors={}, switches={}):
    folder, name = path.rsplit("/", 1)
    mi = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else \
         tools.create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    # The setters accept unknown names without an error, so compare the names first.
    for wanted, names in ((textures, mel.get_texture_parameter_names(parent)),
                          (scalars,  mel.get_scalar_parameter_names(parent)),
                          (vectors,  mel.get_vector_parameter_names(parent)),
                          (switches, mel.get_static_switch_parameter_names(parent))):
        unknown = set(wanted) - {str(n) for n in names}
        if unknown:
            raise RuntimeError("%s: unknown parameters %s" % (path, sorted(unknown)))
    mel.set_material_instance_parent(mi, parent)
    mel.clear_all_material_instance_parameters(mi)
    for k, v in switches.items():
        mel.set_material_instance_static_switch_parameter_value(mi, k, v, update_material_instance=False)
    for k, v in scalars.items():
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    for k, v in vectors.items():
        mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v))
    for k, v in textures.items():
        mel.set_material_instance_texture_parameter_value(mi, k, v)
    mel.update_material_instance(mi)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mi, only_if_is_dirty=False):
        raise RuntimeError("save failed: " + path)
    return mi
```

- All parameter setters have the note "Parameter existence is not validated", and they return "true for a non-null instance, including unchanged values" (doc [py-MaterialEditingLibrary]). A typing error in a parameter name is therefore silent. The name comparison above is needed.
- Every new combination of static switches is a new shader set to compile. Keep the number of switches small. Setting scalars, vectors and textures does not compile anything (memory).
- `recompile_material` takes a base material. An instance that turns a switch on can still fail. `get_statistics(instance)` accepts instances and "Raises a script error listing the compile errors" when the compile failed (doc [py-MaterialEditingLibrary]); use it once per switch combination.

### 9.5 Typical failures

- "Sampler type is Color, should be Masks for ...": the default texture and the `sampler_type` do not match (web [vibeue]). Import the textures first, then create the material.
- More than 16 texture samplers: use the shared samplers (`SSM_WRAP_WORLD_GROUP_SETTINGS`) as in the sample (memory).
- A failed material is drawn with a grey checker pattern, and a script that never asks does not notice (web [vibeue]). So the job must check the list that `recompile_material` returns.
- An instance whose parent is missing also draws the checker, without any compile error: `get_statistics` then returns zeros and does not raise. A texture of the wrong kind in an instance, for example a normal map in a colour parameter, compiles and draws wrong colours (both web [vibeue]). So check the parent and the texture kinds by script.
- Custom HLSL nodes and Nanite: see 7.3.

## 10. Geometry Script from Python

### 10.1 What it is good for

Geometry Script works on an `unreal.DynamicMesh` in memory and writes the result to a static mesh asset. No file format is involved, so units, axes, UV order and normals are exactly what the script sets. The user guide calls the plugin Beta (doc [gs-guide]); the plugin page carries no label (doc [pl-GeometryScripting]). I found no official Python sample for it; the sample below is built from the reference pages.

Library functions exist twice: as class methods with the mesh as first argument (`unreal.GeometryScript_Primitives.append_box(mesh, ...)`) and as methods of the mesh (`mesh.append_box(...)`) (doc [py-DynamicMesh]).

### 10.2 Sample: exact vertices, normals, three UV sets and colours

```python
# Works in a commandlet as far as the documents show. Names checked against 5.9, not run.
import json, unreal

def mesh_from_json(file, asset_path, nanite=True, materials=()):
    d = json.load(open(file, encoding="utf-8"))
    b = unreal.GeometryScriptSimpleMeshBuffers()
    b.vertices      = [unreal.Vector(*p) for p in d["pos"]]          # centimetres, Unreal axes
    b.normals       = [unreal.Vector(*n) for n in d["nrm"]]
    b.uv0           = [unreal.Vector2D(*t) for t in d["uv0"]]
    b.uv1           = [unreal.Vector2D(*t) for t in d["uv1"]]
    b.uv2           = [unreal.Vector2D(*t) for t in d["uv2"]]
    b.vertex_colors = [unreal.LinearColor(*c) for c in d["col"]]
    b.triangles     = [unreal.IntVector(*t) for t in d["tri"]]

    mesh = unreal.DynamicMesh()
    mesh.reset()
    unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, b, material_id=0)

    o = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    o.enable_recompute_normals = False
    o.enable_recompute_tangents = True
    o.enable_collision = True
    o.collision_mode = unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX
    o.enable_nanite = nanite
    ns = o.nanite_settings
    ns.enabled = nanite
    o.nanite_settings = ns
    result = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, asset_path, o)
    sm, outcome = result if isinstance(result, tuple) else (result, None)
    if sm is None or outcome == unreal.GeometryScriptOutcomePins.FAILURE:
        raise RuntimeError("no static mesh: " + asset_path)

    c = unreal.GeometryScriptCollisionFromMeshOptions()
    c.method = unreal.GeometryScriptCollisionGenerationMethod.CONVEX_HULLS
    c.max_convex_hulls_per_mesh = 8
    unreal.GeometryScript_Collision.set_static_mesh_collision_from_mesh(mesh, sm, c)
    for i, m in enumerate(materials):
        sm.set_material(i, m)
    if not unreal.EditorAssetLibrary.save_loaded_asset(sm, only_if_is_dirty=False):
        raise RuntimeError("save failed: " + asset_path)
    return sm
```

Notes:

- `append_buffers_to_mesh` "Adds a set of vertices/triangles to the mesh, with Normals, UVs, and Colors". The buffers have `uv0` to `uv7`, `normals`, `vertex_colors` and `tri_group_i_ds` (doc [py-GeometryScript_MeshEdits], [py-GeometryScriptSimpleMeshBuffers]). There is no tangent buffer.
- The reference shows two return forms for `create_new_static_mesh_asset_from_mesh`: the asset and the outcome (doc [py-GeometryScript_NewAssetUtils]). The sample accepts both.
- Update an existing asset with `unreal.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(mesh, asset, options, target_lod, use_section_materials=True)`, options `GeometryScriptCopyMeshToAssetOptions` with `apply_nanite_settings` and `new_nanite_settings`, and target `unreal.GeometryScriptMeshWriteLOD()` (doc [py-GeometryScript_AssetUtils], [py-GeometryScriptCopyMeshToAssetOptions]).
- Colour conversion: `unreal.GeometryScript_VertexColors.convert_mesh_vertex_colors_srgb_to_linear(mesh)` and `..._linear_to_srgb(mesh)` (doc [py-GeometryScript_VertexColors]). Whether the build step shifts colours is open (section 6.6), so test with a known value here too.
- Triangle winding decides the visible side. For the procedural mesh component the corners (0,0,0), (100,0,0), (0,100,0) must be listed as [0, 2, 1] to be visible from above, that is counter-clockwise seen from the visible side; in numbers `cross(C - A, B - A)` points out of the surface (web [forum-winding], [forum-winding2]). For Geometry Script the same rule is expected but unconfirmed; the probe prints it. A right-handed generator that writes counter-clockwise triangles keeps the right order when the conversion to Unreal swaps two axes or negates one, because the mirror turns the triangles by itself. If the result is inside out, swap two indices per triangle, or call `unreal.GeometryScript_Normals.flip_normals(mesh)`, which turns normals and triangles (doc [py-GeometryScript_Normals]).
- Large arrays go through Python objects one by one. For meshes above roughly 100,000 vertices use a `.glb` import (my estimate, not measured).

### 10.3 Other useful calls

| Task | Call | Page |
|---|---|---|
| Boxes, cylinders, sweeps | `append_box(mesh, primitive_options, transform, dimension_x=100, dimension_y=100, dimension_z=100, steps_x=0, ..., origin=BASE)` and the other functions of `GeometryScript_Primitives` | [py-GeometryScript_Primitives] |
| Cut openings (doors, windows) | `unreal.GeometryScript_MeshBooleans.apply_mesh_boolean(...)` | [py-GeometryScript_MeshBooleans] |
| Read an existing asset | `unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(asset, mesh, options, requested_lod)` | [py-GeometryScript_AssetUtils] |
| Collision methods | `ALIGNED_BOXES`, `ORIENTED_BOXES`, `MINIMAL_SPHERES`, `CAPSULES`, `CONVEX_HULLS`, `SWEPT_HULLS`, `MIN_VOLUME_SHAPES`, `LEVEL_SETS` | [py-GeometryScriptCollisionGenerationMethod] |
| Full list | Reference page of all functions | [gs-ref] |

## 11. PCG graphs by script

### 11.1 Can a graph be loaded from text?

I found no documented function that imports or exports a whole PCG graph as text. What exists in 5.9 (doc [py-PCGEditorSubsystem], a new class in 5.9, tested against 5.8):

- Nodes take their parameters as a JSON string: `add_node(graph, native_node_type, node_name, json_params, ...)`. "Only non-default params need be included."
- The graph can be read back: `get_graph_structure(graph)` gives nodes and edges, `get_node_info(node)` gives all parameter values of a node.
- The engine describes its own nodes: `list_native_nodes()` and `get_native_node_schema(name)` return pins and a JSON schema of the parameters.

Recommendation: keep one small JSON file per graph in the repository (nodes, parameters, edges) and let one script turn it into a `PCGGraph` asset. Run the schema dump once on the PC and commit the result, because node type names, pin labels and JSON parameter names are only fully known there.

```python
# dump_pcg_nodes.py : run once on the PC
import json, unreal
pcg = unreal.get_editor_subsystem(unreal.PCGEditorSubsystem)
out = {}
for name in pcg.list_native_nodes():
    s = pcg.get_native_node_schema(name)
    out[str(name)] = {"description": s.description,
                      "in":  [[p.name, p.type] for p in s.input_pins],
                      "out": [[p.name, p.type] for p in s.output_pins],
                      "properties": json.loads(s.properties_schema or "{}")}
json.dump(out, open("C:/work/out/pcg_nodes.json", "w", encoding="utf-8"), indent=1)
```

### 11.2 Sample: build a graph, place it, generate it, save

```python
# job_pcg.py : full editor with the ticker pattern of section 1.5. "yield" means: let the editor tick.
# Names checked against the 5.9 reference, not run.
import time, unreal
pcg = unreal.get_editor_subsystem(unreal.PCGEditorSubsystem)

def build_graph(path, meshes):
    folder, name = path.rsplit("/", 1)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        graph = unreal.load_asset(path)
        for n in list(graph.get_editor_property("nodes")):  # empty the graph for a repeatable build
            pcg.remove_node(graph, n)
    else:
        graph = pcg.create_graph(name, folder)            # unsaved asset
        if graph.get_name() != name:
            raise RuntimeError("the name was taken: " + graph.get_name())

    # Typed settings objects: names are checked by Python.
    data_n, data_s = graph.add_node_of_type(unreal.PCGDataFromActorSettings)     # finds actors by tag, class or name
    sel = data_s.get_editor_property("actor_selector")
    sel.set_editor_property("actor_filter", unreal.PCGActorFilter.ALL_WORLD_ACTORS)
    sel.set_editor_property("actor_selection", unreal.PCGActorSelection.BY_TAG)
    sel.set_editor_property("actor_selection_tag", "pcg:ground")
    sel.set_editor_property("select_multiple", True)
    data_s.set_editor_property("actor_selector", sel)
    samp_n, samp_s = graph.add_node_of_type(unreal.PCGSurfaceSamplerSettings)
    samp_s.set_editor_property("points_per_squared_meter", 0.02)
    samp_s.set_editor_property("looseness", 1.0)
    spawn_n, spawn_s = graph.add_node_of_type(unreal.PCGStaticMeshSpawnerSettings)
    entries = []
    for mesh, weight in meshes:
        e = unreal.PCGMeshSelectorWeightedEntry()
        d = e.get_editor_property("descriptor")           # struct copy: change it, then write it back
        d.set_editor_property("static_mesh", mesh)
        d.set_editor_property("instance_end_cull_distance", 30000)
        e.set_editor_property("descriptor", d)
        e.set_editor_property("weight", weight)
        entries.append(e)
    spawn_s.get_editor_property("mesh_selector_parameters").set_editor_property("mesh_entries", entries)
    spawn_s.set_editor_property("synchronous_load", True)

    # try_add_edge raises when a pin label is wrong. graph.add_edge only returns None.
    pcg.try_add_edge(data_n, "Out", samp_n, "Surface")
    pcg.try_add_edge(samp_n, "Out", spawn_n, "In")
    if not unreal.EditorAssetLibrary.save_loaded_asset(graph, only_if_is_dirty=False):
        raise RuntimeError("save failed")
    return graph

def place_and_generate(graph, name, location, half_size_m, seconds=900):
    # A volume with scale 1 is 2 m wide (memory), so the scale equals the half size in metres.
    xf = unreal.Transform(location=location, scale=unreal.Vector(half_size_m, half_size_m, 50))
    info = pcg.spawn_graph_instance(graph, name, xf)
    comp = info.actor.pcg_component
    comp.set_editor_property("is_component_partitioned", True)
    comp.set_editing_mode(unreal.PCGEditorDirtyMode.LOAD_AS_PREVIEW, unreal.PCGEditorDirtyMode.LOAD_AS_PREVIEW)
    res = pcg.execute_graph_instance(comp)                # returns at once
    end = time.monotonic() + seconds
    while not res.is_complete:
        if time.monotonic() > end:
            raise TimeoutError("PCG generation")
        yield
    if res.error:
        raise RuntimeError(res.error)
    bad = [m.message for m in res.value if m.severity.lower() == "error"]
    if bad:
        raise RuntimeError("; ".join(bad))
```

### 11.3 Rules and pitfalls

- "Schedules generation and returns immediately ... Allow editor ticks for generation to progress." and "Value contains captured node messages, which can include errors even when Error is empty." (doc [py-PCGEditorSubsystem]). So check both. The text of the severity values is not documented; print them once.
- `PCGComponent.generate()` and `generate_local()` do not exist in the 5.9 Python API (tested; doc [guide]). Old samples use them.
- `graph.add_edge()` returns `None` on failure and raises nothing (doc [py-PCGGraph]). `try_add_edge()` raises. `connect_node_pins()` adds conversion or filter nodes when needed and returns them (doc [py-PCGEditorSubsystem]).
- `graph.remove_nodes()` takes no argument in Python and returns a list (doc [py-PCGGraph]), so it cannot be told which nodes to remove. Use `PCGEditorSubsystem.remove_node(graph, node)`.
- Pin labels that differ from "In" and "Out" (web [vibeue]): Surface Sampler input `Surface`, Volume Sampler input `Volume`, Copy Points inputs `Source` and `Target`. The Input node of a graph has an output pin `In`, the Output node an input pin `Out`.
- A PCG volume gets its size from its scale. The reference suggests the scale (25, 25, 10) as a default (doc [py-PCGEditorSubsystem]).
- Every edit of a graph that is used in the open map can start a new generation. Wrap edits in `set_graph_automatic_regeneration_paused(graph, True)` and set it back in a `finally` block (doc [py-PCGEditorSubsystem]).
- Partitioned PCG in a World Partition map creates one actor per grid cell. These generated actors take over the Data Layer and HLOD layer of the PCG volume (doc [pcg-wp]).
- Node names in one graph must be unique (doc [py-PCGEditorSubsystem]).

### 11.4 Generation in a separate process

`PCGWorldPartitionBuilder` generates and saves without any Python (doc [builders]). By default it only touches components whose Editing Mode is "Load As Preview"; `-GenerateComponentEditingModeNormal` adds the normal ones. It loads the whole level unless `-IterativeCellLoading` is given. This is the better way for the final generation of a big map, because it ends with an exit code and does not depend on ticks:

```bat
UnrealEditor-Cmd.exe "C:/work/Game/Game.uproject" "/Game/Maps/World" -Unattended -AllowCommandletRendering -run=WorldPartitionBuilderCommandlet -Builder=PCGWorldPartitionBuilder -SCCProvider=None -IncludeGraphNames=PCG_Trees;PCG_Props
```

(If this line is started from PowerShell, put the last argument in quotes: `;` separates commands there.)

### 11.5 Exact positions from own data

PCG can also place objects at positions that the generator on Linux has computed: write the points into a DataTable (section 12) and read it with the node `Load Data Table` (`unreal.PCGLoadDataTableSettings`: `data_table`, `attribute_mapping`, `output_type`, `synchronous_load`) (doc [py-PCGLoadDataTableSettings]), then `Static Mesh Spawner` with the selector type `unreal.PCGMeshSelectorByAttribute`. This keeps the city layout in text files and still uses instancing.

## 12. Data assets, data tables and Enhanced Input

### 12.1 What C++ must provide

- Properties with `BlueprintReadOnly` or `BlueprintReadWrite` become Python properties. Properties with `EditAnywhere` or `VisibleAnywhere` (and similar) are reachable with `get_editor_property()` and `set_editor_property()`. Functions need `BlueprintCallable`, or `meta=(PythonCallable)` for a Python-only function (doc [guide]).
- `unreal.load_class(None, "/Script/<Module>.<Class>")` loads a class without the `U` or `A` prefix. In a commandlet, `unreal.load_module("<Module>")` generates the Python types of a module that is not loaded yet (doc [py-module]).
- Compile the C++ module before the content jobs run. A missing class must stop the job: check it with `hasattr(unreal, "MyClass")` first.

### 12.2 Data assets

```python
# UVehicleData : public UPrimaryDataAsset, in the game module "Game"
tools = unreal.AssetToolsHelpers.get_asset_tools()
cls = unreal.load_class(None, "/Script/Game.VehicleData")
f = unreal.DataAssetFactory()
f.set_editor_property("data_asset_class", cls)
asset = tools.create_asset("DA_Sedan", "/Game/Data/Vehicles", cls, f, overwrite_existing=True)
asset.set_editor_property("max_speed_kmh", 180.0)           # C++ name MaxSpeedKmh
asset.set_editor_property("mesh", unreal.load_asset("/Game/Meshes/SM_Sedan"))
unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)
```

`DataAssetFactory.data_asset_class` decides the class (doc [py-DataAssetFactory]). `overwrite_existing=True` "will overwrite an existing object without prompting" (doc [py-AssetTools]). C++ names become `snake_case` and a leading `b` of booleans is dropped (doc [guide]).

### 12.3 Data tables from JSON

```python
row = unreal.load_object(None, "/Script/Game.PlacedProp")   # FPlacedProp : public FTableRowBase
f = unreal.DataTableFactory()
f.set_editor_property("struct", row)
dt = tools.create_asset("DT_Props", "/Game/Data", unreal.DataTable, f, overwrite_existing=True)
ok = unreal.DataTableFunctionLibrary.fill_data_table_from_json_file(dt, "C:/work/Game/Source/Data/props.json", row)
if not ok or len(unreal.DataTableFunctionLibrary.get_data_table_row_names(dt)) == 0:
    raise RuntimeError("data table not filled, see LogDataTable")
unreal.EditorAssetLibrary.save_loaded_asset(dt, only_if_is_dirty=False)
```

- "Empty and fill a Data Table from JSON file." The third argument matters for unattended runs: "If set will also force the import to run automated (no questions or dialogs)" (doc [py-DataTableFunctionLibrary]). The same four functions exist for CSV and for strings.
- The row name comes from the key `Name` in JSON, unless the table's `import_key_field` names another one (doc [py-DataTable]). That the file is an array of such objects with the C++ property names is from memory. Get the exact form once with `export_data_table_to_json_string(dt)` (doc [py-DataTableFunctionLibrary]).
- Compare the row count with the source file. Extra and missing fields only produce warnings, unless `ignore_extra_fields` or `ignore_missing_fields` is set on the table, which hides them (doc [py-DataTable]). So read the log for warnings of the import.

### 12.4 Enhanced Input

```python
def make(name, folder, cls, factory):
    return tools.create_asset(name, folder, cls, factory, overwrite_existing=True)

def key(name):
    k = unreal.Key()
    k.set_editor_property("key_name", name)
    return k

IA = "/Game/Input"
move = make("IA_Move", IA, unreal.InputAction, unreal.InputAction_Factory())
move.set_editor_property("value_type", unreal.InputActionValueType.AXIS2D)
jump = make("IA_Jump", IA, unreal.InputAction, unreal.InputAction_Factory())
jump.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)

imc = make("IMC_OnFoot", IA, unreal.InputMappingContext, unreal.InputMappingContext_Factory())

def modifier(cls, **values):
    m = unreal.new_object(cls, outer=imc)                    # the mapping context must own the object
    for k, v in values.items():
        m.set_editor_property(k, v)
    return m

def mapping(action, key_name, modifiers=()):
    m = unreal.EnhancedActionKeyMapping()
    m.set_editor_property("action", action)
    m.set_editor_property("key", key(key_name))
    m.set_editor_property("modifiers", list(modifiers))
    return m

swizzle = lambda: modifier(unreal.InputModifierSwizzleAxis, order=unreal.InputAxisSwizzle.YXZ)   # X input becomes Y
negate  = lambda: modifier(unreal.InputModifierNegate)
rows = [
    mapping(move, "W", [swizzle()]),
    mapping(move, "S", [swizzle(), negate()]),
    mapping(move, "D"),
    mapping(move, "A", [negate()]),
    mapping(move, "Gamepad_Left2D", [modifier(unreal.InputModifierDeadZone, lower_threshold=0.2)]),
    mapping(jump, "SpaceBar"),
    mapping(jump, "Gamepad_FaceButton_Bottom"),
]
data = unreal.InputMappingContextMappingData()
data.set_editor_property("mappings", rows)
imc.set_editor_property("default_key_mappings", data)        # new name; "mappings" is deprecated
for a in (move, jump, imc):
    unreal.EditorAssetLibrary.save_loaded_asset(a, only_if_is_dirty=False)

check = imc.get_editor_property("default_key_mappings").get_editor_property("mappings")
assert len(check) == len(rows) and all(str(c.key.key_name) != "None" for c in check)
```

(Names checked against the 5.9 reference, not run.)

- `InputMappingContext.mappings` is deprecated: "Use the DefaultKeyMappings struct instead" (doc [py-InputMappingContext]). `imc.map_key(action, key)` still exists and returns a mapping, but what Python gets is a copy, so changes to it must be written back as a whole (inference from the struct rule in section 4.3).
- Key names (doc [cpp-ekeys], all of these are on Epic's list): `W`, `SpaceBar`, `LeftShift`, `LeftMouseButton`, `MouseScrollUp`, `Mouse2D`, `Gamepad_Left2D`, `Gamepad_Right2D`, `Gamepad_FaceButton_Bottom`, `Gamepad_LeftTrigger`. A wrong key name gives no error (memory), so test in game code that every key is valid with `FKey::IsValid()` (doc [cpp-fkey] for the function).
- Useful modifiers and triggers (doc, pages of the same name): `InputModifierNegate` (`x`, `y`, `z`), `InputModifierSwizzleAxis` (`order`), `InputModifierDeadZone` (`lower_threshold`, `upper_threshold`, `type`), `InputModifierScalar` (`scalar`), `InputTriggerHold` (`hold_time_threshold`, `is_one_shot`), `InputTriggerTap` (`tap_release_time_threshold`), `InputTriggerPressed`, `InputTriggerReleased`, `InputTriggerDown`.
- Alternative without assets: C++ can create actions and mapping contexts at run time with `NewObject` (memory). Then nothing has to be generated on the PC. Assets are better if the key binding screen of Enhanced Input is used.

## 13. Project settings

### 13.1 Write the ini files, not Python

- Most project settings are stored in `Config/Default<Category>.ini`: `DefaultEngine.ini`, `DefaultGame.ini`, `DefaultInput.ini`, `DefaultEditor.ini` and so on (doc [config]). These are text files, so the Linux machine can write them completely.
- Python has no function that saves a settings object to its ini file. The 5.9 reference has no `save_config` on `Object`, and it has no class for `RendererSettings` or `PythonScriptPluginSettings` (tested: both pages do not exist in the 5.9 Python reference).
- "A text edit does not reach the running editor" (web [vibeue]). So write the files before the editor starts.

Rules of the format (doc [config]):

| Form | Meaning |
|---|---|
| `[/Script/ModuleName.ClassName]` | Section of a settings class, without the `U` or `A` prefix |
| `Key=Value` | Sets a value. Later files in the hierarchy win |
| `+Array=Value` | Adds the value if it is not there yet |
| `.Array=Value` | Always adds it, also as a duplicate |
| `-Array=Value` | Removes exactly this value |
| `!Array=ClearArray` | Empties the array |
| `Struct=(A=1,B=2)` | Struct value on one line |

- A console command shows what the engine has really loaded: `GetIni Engine:/Script/Engine.RendererSettings r.VirtualTextures` (doc [config] for the command; the example values are mine).
- For a single run, override values on the command line: `-ini:Engine:[/Script/Engine.RendererSettings]:r.VirtualTextures=True`. Several values are separated by commas, each with its own section. "Command-line overrides do not work with arrays." (doc [config])
- Where console variables belong (doc [config]): "Any console variable starting with r." goes into `[/Script/Engine.RendererSettings]`, `s.` into `[/Script/Engine.StreamingSettings]`, `gc.` into `[/Script/Engine.GarbageCollectionSettings]`, `cook.` into `[/Script/UnrealEd.CookerSettings]`, and all others into `[ConsoleVariables]` in `DefaultEngine.ini`.
- Python's own `configparser` fails on these files because keys repeat (web [forum-ini]). Generate them with a small own writer.

### 13.2 Lines that belong to this topic

```ini
; Config/DefaultEngine.ini
[/Script/EngineSettings.GameMapsSettings]
GameDefaultMap=/Game/Maps/World.World
EditorStartupMap=/Engine/Maps/Entry

[/Script/Engine.RendererSettings]
r.Substrate=True
r.Substrate.ProjectGBufferFormat=0
r.VirtualTextures=True
r.Nanite.ProjectEnabled=True
r.GenerateMeshDistanceFields=True
r.DynamicGlobalIlluminationMethod=1
r.ReflectionMethod=1
r.Shadow.Virtual.Enable=1
r.RayTracing=True
r.SkinCache.CompileShaders=True
r.AllowStaticLighting=False

[/Script/PythonScriptPlugin.PythonScriptPluginSettings]
bRunPipInstallOnStartup=False
```

How sure each line is:

| Line | Evidence |
|---|---|
| `[/Script/EngineSettings.GameMapsSettings] GameDefaultMap` | doc [config] uses it as its example |
| `EditorStartupMap` | web: posted project files show it in this section (web [forum-startup-ini]), and a bug report uses this very value `/Engine/Maps/Entry` (web [forum-exit-crash]). Keep the startup map small. With a large map there, the 5.8.4 editor hung for ever in every start of one project; a light startup map and a later `load_level` avoided it (web [forum-startup-hang]). It also makes every full-editor job start faster |
| Section `[/Script/Engine.RendererSettings]` with console variable names as keys | doc [config]. The class page shows the same link: `Config=Engine, defaultconfig` and `ConsoleVariable="r...."` metadata (doc [cpp-renderer]) |
| `r.Substrate` | doc [cvars], default 0 |
| `r.Substrate.ProjectGBufferFormat` | web [forum-substrate], [forum-gbuffer]; not in the 5.9 variable list. 0 = Blendable (new projects), 1 = Adaptive, see 9.3 |
| `r.VirtualTextures`, `r.Nanite.ProjectEnabled`, `r.GenerateMeshDistanceFields`, `r.DynamicGlobalIlluminationMethod`, `r.ReflectionMethod`, `r.Shadow.Virtual.Enable`, `r.RayTracing`, `r.SkinCache.CompileShaders`, `r.AllowStaticLighting` | All in the 5.9 variable list (doc [cvars]). The values shown there are 0 for `r.VirtualTextures`, `r.RayTracing` and `r.SkinCache.CompileShaders`, and 1 for all others. Write every key you depend on, so that no default matters |
| `bRunPipInstallOnStartup` | web [vibeue] |

- Distance fields, static lighting (doc [rendersettings]), virtual textures (doc [vt-settings]) and several others need an editor restart after a change. In an unattended setup every job starts a new editor, so this is no problem, but shaders compile again after such a change.
- World Partition defaults are in the class `UWorldPartitionSettings`, which has `Config=Engine, defaultconfig` (doc [cpp-wpsettings]). The section is therefore `[/Script/Engine.WorldPartitionSettings]` (inference). `new_level(..., is_partitioned_world=True)` does not need it.

### 13.3 Python settings (doc [pysettings])

- "Startup Scripts" of the settings page run "before the first Tick after the Engine initializes". The scripting guide says that they run "after the default startup level is fully loaded" (doc [guide]). Do not build on either: use `-ExecutePythonScript`.
- "Developer Mode" writes the stub file at every start of the editor. It costs time in every job. Leave it off and call `unreal.generate_stub_file()` once (section 1.6).
- `UE_PYTHONPATH` is read even when the interpreter is isolated (doc [guide]). Use it, or put the scripts into `Content/Python` of the project, which is on the path automatically.

## 14. Probe script: settles the open points on the PC in one run

Run it once after the engine is installed. The first three lines run the same script in three modes; the results show what a commandlet can really do. The last lines record the exit codes for a script that fails on purpose. `probe_fail.py` contains one line: `raise RuntimeError("expected failure")`.

```powershell
$E = "C:/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
$P = "C:/work/Game/Game.uproject"
$T = "C:/work/Game/Tools"
$Common = "-unattended", "-nosplash", "-stdout", "-AllowStdOutLogVerbosity"

function Run($name, $arguments, $limitSeconds = 1800) {
    $env:PROBE_OUT = "C:/work/out/$name.json"
    Remove-Item $env:PROBE_OUT -ErrorAction SilentlyContinue
    $p = Start-Process -FilePath $E -ArgumentList (@($P) + $arguments + $Common + "-abslog=C:/work/logs/$name.log") -PassThru -NoNewWindow
    $null = $p.Handle                                   # keeps the exit code readable
    if (-not $p.WaitForExit($limitSeconds * 1000)) { taskkill /PID $p.Id /T /F | Out-Null; "$name TIMEOUT"; return }
    "{0} exit {1} result {2}" -f $name, $p.ExitCode, (Test-Path $env:PROBE_OUT)
}

New-Item -ItemType Directory -Force C:/work/out, C:/work/logs | Out-Null
Run "editor"      @("-ExecutePythonScript=$T/probe.py", "-RenderOffScreen")
Run "cmdlet_rhi"  @("-run=pythonscript", "-script=$T/probe.py", "-AllowCommandletRendering")
Run "cmdlet_null" @("-run=pythonscript", "-script=$T/probe.py")
Run "fail_editor"       @("-ExecutePythonScript=$T/probe_fail.py", "-RenderOffScreen")
Run "fail_editor_fatal" @("-ExecutePythonScript=$T/probe_fail.py", "-RenderOffScreen", "-ScriptErrorsAreFatal")
Run "fail_cmdlet"       @("-run=pythonscript", "-script=$T/probe_fail.py")
```

Points about this launcher: `Start-Process` joins the arguments with single spaces and does not add quotes; values with a space "need to be surrounded with escaped double quotes" (doc [ms-startprocess]). So keep every path free of spaces, or write `` "`"$path`"" ``. `$p.Handle` has to be read once, otherwise `ExitCode` can stay empty after `WaitForExit` (memory). Read the exit codes 4294967295 and -1 as the same value.

```python
# probe.py : run it once per engine install, in the three modes shown above.
import json, os, struct, sys, time, traceback
import unreal

OUT = os.environ.get("PROBE_OUT", "C:/work/out/probe.json")
TMP = os.path.dirname(OUT)
R = {"mode": unreal.SystemLibrary.get_command_line()}

def step(f):
    """Runs one check and writes the file at once, so a crash shows the last good step."""
    t = time.time()
    try:
        R[f.__name__] = {"ok": True, "value": f()}
    except BaseException:
        R[f.__name__] = {"ok": False, "error": traceback.format_exc()}
    R[f.__name__]["seconds"] = round(time.time() - t, 2)
    with open(OUT, "w", encoding="utf-8") as h:
        json.dump(R, h, indent=1, default=str)
    return f

def write_glb(path):
    """Box from (0,0,0) to (1,2,3) m in Blender axes, colour 0.5, three UV sets, one normal per face."""
    lo, hi = (0.0, 0.0, -2.0), (1.0, 3.0, 0.0)                 # the same box in glTF axes: (x, z, -y)
    pos, nrm, uvs, idx = [], [], [[], [], []], []
    for axis in range(3):
        for side in (0, 1):
            u, v = (axis + 1) % 3, (axis + 2) % 3
            ring = [(0, 0), (1, 0), (1, 1), (0, 1)]
            if not side:
                ring.reverse()                                  # keep the front side outside
            base = len(pos)
            for a, b in ring:
                p = [0.0] * 3
                p[axis], p[u], p[v] = (lo, hi)[side][axis], (lo, hi)[a][u], (lo, hi)[b][v]
                pos.append(p)
                nrm.append([(1.0 if side else -1.0) if i == axis else 0.0 for i in range(3)])
                for k in range(3):
                    uvs[k].append([(a + k) / 4.0, b / 2.0])     # every UV set has other values
            idx += [base, base + 1, base + 2, base, base + 2, base + 3]
    col = [[0.5, 0.25, 1.0, 1.0]] * len(pos)
    blob, views, accs = b"", [], []
    def add(rows, fmt, comp, kind, target, bounds=False):
        nonlocal blob
        raw = b"".join(struct.pack("<" + fmt, *r) for r in rows)
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(raw), "target": target})
        acc = {"bufferView": len(views) - 1, "componentType": comp, "count": len(rows), "type": kind}
        if bounds:
            acc["min"], acc["max"] = [min(c) for c in zip(*rows)], [max(c) for c in zip(*rows)]
        accs.append(acc)
        blob += raw + b"\0" * (-len(raw) % 4)
        return len(accs) - 1
    attr = {"POSITION": add(pos, "3f", 5126, "VEC3", 34962, True), "NORMAL": add(nrm, "3f", 5126, "VEC3", 34962)}
    for k in range(3):
        attr["TEXCOORD_%d" % k] = add(uvs[k], "2f", 5126, "VEC2", 34962)
    attr["COLOR_0"] = add(col, "4f", 5126, "VEC4", 34962)
    ind = add([[i] for i in idx], "H", 5123, "SCALAR", 34963)
    doc = {"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": "SM_Probe"}],
           "meshes": [{"name": "SM_Probe", "primitives": [{"attributes": attr, "indices": ind}]}],
           "accessors": accs, "bufferViews": views, "buffers": [{"byteLength": len(blob)}]}
    js = json.dumps(doc).encode()
    js += b" " * (-len(js) % 4)
    with open(path, "wb") as h:
        h.write(struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(blob)))
        h.write(struct.pack("<II", len(js), 0x4E4F534A) + js + struct.pack("<II", len(blob), 0x004E4942) + blob)

@step
def environment():
    unreal.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
    return {"engine": unreal.SystemLibrary.get_engine_version(), "python": sys.version,
            "interpreter": unreal.get_interpreter_executable_path(), "unattended": unreal.SystemLibrary.is_unattended()}

@step
def modules():
    """Which editor classes are missing at first, and does load_module bring them?"""
    want = {"StaticMeshEditor": "StaticMeshEditorSubsystem", "MaterialEditor": "MaterialEditingLibrary",
            "LevelEditor": "LevelEditorSubsystem", "LandscapeEditor": "LandscapeEditorSubsystem",
            "DataLayerEditor": "DataLayerEditorSubsystem", "WorldPartitionEditor": "HLODLayerFactory",
            "InputEditor": "InputAction_Factory", "PCGEditor": "PCGEditorSubsystem",
            "GeometryScriptingEditor": "GeometryScript_NewAssetUtils"}
    missing = lambda: [c for c in want.values() if not hasattr(unreal, c)]
    before, errors = missing(), []
    for m in want:
        try:
            unreal.load_module(m)
        except Exception as x:
            errors.append("%s: %s" % (m, x))
    return {"missing_before": before, "missing_after": missing(), "errors": errors}

@step
def names():
    want = {"WorldPartitionSubsystem": "get_runtime_partition set_streaming_enabled check_for_errors generate_streaming_descriptor",
            "PCGEditorSubsystem": "create_graph add_node try_add_edge execute_graph_instance get_native_node_schema",
            "LandscapeEditorSubsystem": "create_landscape import_heightmap_from_file",
            "MaterialEditingLibrary": "recompile_material get_material_error_expressions create_material_function_call",
            "StaticMeshEditorSubsystem": "set_nanite_settings set_collision_complexity get_simple_collision_count",
            "StaticMesh": "has_valid_nanite_data get_num_nanite_triangles",
            "GeometryScript_NewAssetUtils": "create_new_static_mesh_asset_from_mesh",
            "InterchangeManager": "import_asset wait_until_all_tasks_done"}
    return [c + "." + f for c, fs in want.items() for f in fs.split() if not hasattr(getattr(unreal, c, None), f)]

@step
def console_variables():
    keys = """r.Substrate r.Substrate.ProjectGBufferFormat r.VirtualTextures r.Nanite.ProjectEnabled r.RayTracing r.GenerateMeshDistanceFields r.Shadow.Virtual.Enable
              Editor.AsyncStaticMeshCompilation Editor.AsyncTextureCompilation"""
    return {k: unreal.SystemLibrary.get_console_variable_string_value(k) for k in keys.split()}

@step
def mesh_import():
    f = TMP + "/SM_Probe.glb"
    write_glb(f)
    params = unreal.ImportAssetParameters()
    params.set_editor_property("is_automated", True)
    params.set_editor_property("replace_existing", True)
    made = unreal.InterchangeManager.get_interchange_manager_scripted().import_asset(
        "/Game/Probe", unreal.InterchangeManager.create_source_data(f), params)
    mesh = [o for o in made if isinstance(o, unreal.StaticMesh)][0]
    smes = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    def build(on):
        ns = smes.get_nanite_settings(mesh)
        ns.enabled = on
        smes.set_nanite_settings(mesh, ns, True)
        return mesh.has_valid_nanite_data()
    build(False)
    background = build(True)                                    # default: meshes are built in the background
    unreal.SystemLibrary.execute_console_command(None, "Editor.AsyncStaticMeshCompilation 0")
    build(False)
    foreground = build(True)
    box = mesh.get_bounding_box()
    out = {"path": mesh.get_path_name(), "min": box.min.to_tuple(), "max": box.max.to_tuple(),
           "expected": "min (0,-200,0) max (100,0,300) if Blender (x,y,z) becomes (x,-y,z)*100",
           "uv_sets": smes.get_num_uv_channels(mesh, 0), "has_colours": smes.has_vertex_colors(mesh),
           "nanite_background": background, "nanite_foreground": foreground, "nanite_triangles": mesh.get_num_nanite_triangles()}
    for kind in (unreal.GeometryScriptLODType.SOURCE_MODEL, unreal.GeometryScriptLODType.RENDER_DATA):
        lod = unreal.GeometryScriptMeshReadLOD()
        lod.set_editor_property("lod_type", kind)
        dm = unreal.DynamicMesh()
        unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(mesh, dm, unreal.GeometryScriptCopyMeshFromAssetOptions(), lod)
        colours = unreal.GeometryScript_VertexColors.get_mesh_per_vertex_colors(dm)[1]
        first = unreal.GeometryScript_List.convert_color_list_to_array(colours)[0]
        out["colour_" + str(kind)] = [first.r, first.g, first.b]        # written: 0.5, 0.25, 1.0
    a, b, c = unreal.GeometryScript_MeshQueries.get_triangle_positions(dm, 0)[-3:]
    outwards = a - (box.min + box.max) * 0.5                             # from the middle of the box to its surface
    out["cross_CA_BA_points_out"] = (c - a).cross(b - a).dot(outwards) > 0
    out["saved"] = unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
    return out

@step
def substrate_material():
    mel, tools = unreal.MaterialEditingLibrary, unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset("M_Probe", "/Game/Probe", unreal.Material, unreal.MaterialFactoryNew(), overwrite_existing=True)
    conv = mel.create_material_expression(mat, unreal.MaterialExpressionSubstrateMetalnessToDiffuseAlbedoF0, -600, 0)
    slab = mel.create_material_expression(mat, unreal.MaterialExpressionSubstrateSlabBSDF, -300, 0)
    out = {"slab_inputs": list(mel.get_material_expression_input_names(slab)),
           "slab_outputs": list(mel.get_material_expression_output_names(slab)),
           "metalness_inputs": list(mel.get_material_expression_input_names(conv)),
           "metalness_outputs": list(mel.get_material_expression_output_names(conv)),
           "front": mel.connect_material_property(slab, "", unreal.MaterialProperty.MP_FRONT_MATERIAL)}
    out["errors"] = list(mel.recompile_material(mat))                    # raises without a renderer
    out["instructions"] = mel.get_statistics(mat).num_pixel_shader_instructions
    return out

@step
def pcg_nodes():
    pcg = unreal.get_editor_subsystem(unreal.PCGEditorSubsystem)
    out = {}
    for n in pcg.list_native_nodes():
        s = pcg.get_native_node_schema(n)
        out[str(n)] = {"in": [p.name for p in s.input_pins], "out": [p.name for p in s.output_pins], "schema": s.properties_schema}
    with open(TMP + "/pcg_nodes.json", "w", encoding="utf-8") as h:
        json.dump(out, h, indent=1)
    return len(out)

@step
def world_partition():
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not les.new_level("/Game/Probe/L_Probe", is_partitioned_world=True):
        raise RuntimeError("new_level returned False")
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    wps = unreal.get_world_subsystem(world, unreal.WorldPartitionSubsystem)
    out = {"streaming_at_start": wps.is_streaming_enabled()}
    wps.set_streaming_enabled(True)                            # before the grid functions, see 5.1
    out["streaming_now"] = wps.is_streaming_enabled()
    out["grids"] = [str(n) for n in wps.get_runtime_partition_names()]
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    util = unreal.EditorLoadingAndSavingUtils
    actors = [eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(i * 5000, 0, 0)) for i in range(20)]
    out["external"] = actors[0].is_package_external()
    out["dirty_after_spawn"] = util.is_package_dirty(actors[0].get_package())
    out["saved"] = util.save_dirty_packages(True, True)
    actors[0].set_actor_location(unreal.Vector(0, 100, 0), False, False)
    out["dirty_after_move"] = util.is_package_dirty(actors[0].get_package())   # False = save it with only_dirty=False
    out["saved_moved_actor"] = util.save_packages([actors[0].get_package()], only_dirty=False)
    out["problems"] = [m.message for m in wps.check_for_errors()]
    content = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())
    out["external_actor_files"] = sum(len(fs) for _, _, fs in os.walk(content + "__ExternalActors__/Probe"))
    return out

@step
def stub_file():
    unreal.generate_stub_file()                # poll unreal.is_stub_file_current() from a ticker (section 1.5)
    return unreal.is_stub_file_current()

unreal.log_display("PROBE_DONE " + OUT)
```

What was tested here on Linux: the file `SM_Probe.glb` that `write_glb` makes was parsed again. It has 24 vertices, 12 triangles that all face outwards, three UV sets, colours of 0.5 / 0.25 / 1.0, and bounds from (0, 0, -2) to (1, 3, 0) metres (tested). The script also ran completely against a stand-in for the `unreal` module, which finds mistakes in its own logic but not in the engine calls (tested). The launcher ran with PowerShell 7.7.1 on Linux against a stand-in program: all arguments arrived unchanged, exit codes and the time limit worked (tested). Nothing of this has run in Unreal.

How to read the results:

| Result | Meaning for the project |
|---|---|
| `mesh_import.min/max` equals the expected values | The axis rule of section 6.4 is right. Otherwise change the export script, not the import |
| `mesh_import.colour_...` is not 0.5 / 0.25 / 1.0 | Colours are converted. Correct the values in the exporter or in the material (section 6.6) |
| `modules.missing_before` names classes | Every commandlet job must load these modules first (section 1.6). `missing_after` must be empty |
| `mesh_import.cross_CA_BA_points_out` is true | The winding rule of section 10.2 holds for meshes in the engine. If it is false, turn the triangle order in the generator |
| `mesh_import.nanite_background` is false and `nanite_foreground` is true | The editor builds in the background, and the switch of section 7.4 works. Keep it in all mesh jobs |
| `mesh_import.nanite_foreground` is false in every mode | The switch is not enough: use the C++ helper of section 7.4 |
| `mesh_import.nanite_foreground` is false only in `cmdlet_null` | Nanite needs a renderer. Then add `-AllowCommandletRendering` to all mesh jobs |
| `substrate_material` fails only in `cmdlet_null` | As documented |
| `world_partition` fails or hangs in the commandlets | Do map work only in the full editor |
| `world_partition.dirty_after_move` is false | A changed actor is not marked as unsaved. Always save the touched packages with `only_dirty=False` (section 5.2) |
| Exit codes of the three `fail_...` runs | Fill in the table of section 2.1 with the real values |

## 15. Pitfalls, contradictions and open points

### 15.1 Short list of pitfalls

1. A script that ends without an exception is not proof of success. `save_asset`, `connect_material_expressions`, `add_edge`, `import_asset` and `fill_data_table_from_json_file` report failure only through their return value.
2. The setters of material instance parameters return `True` even for names that do not exist (section 9.4).
3. Structs are copies: read, change, write back (section 4.3).
4. Nothing ticks while a script runs. PCG generation, captures and streaming need the ticker pattern (section 1.5).
5. Static meshes and textures are built in the background by default. Switch that off in content jobs before you check the result (section 7.4).
6. `load_level` can throw away unsaved work. Pass the policy (section 5.1).
7. World Partition maps: only loaded actors are visible to a script. After `load_level` load what you need by descriptor (section 5.4).
8. `build_hlods`, `delete_hlods` and `build_mini_map` close and reopen the map. Python references to its objects are dead afterwards. The builder commandlets are cleaner in a pipeline (sections 5.3, 5.8).
9. Use forward slashes and paths without spaces everywhere, because `-script=` damages backslash paths when a space is present (section 1.4).
10. Do not use `-nullrhi` for jobs that touch materials, captures or landscapes, and never add `-NoShaderCompile`. It wins over `-AllowCommandletRendering` (section 1.2).
11. `unreal.EditorLoadingAndSavingUtils.reload_packages(packages)` has the default interaction mode INTERACTIVE and can ask questions. Pass `unreal.ReloadPackagesInteractionMode.ASSUME_POSITIVE` (doc [py-EditorLoadingAndSavingUtils]).
12. Free memory in long jobs: `unreal.collect_garbage()` every few hundred assets. One 5.9 project measured about 1.7 GB for a commandlet and 5 GB for a full editor with an empty project, and 16 to 19 s (warm) or 134 s (first start) for a project with 11,000 assets (web [vibeue]).
13. The first run after an engine or project change compiles many shaders. Give the first job a much longer time limit than later ones.
14. In PowerShell, `;` separates commands. Quote arguments such as `"-IncludeGraphNames=A;B"`.
15. Pinned names: the Python reference is marked Experimental. After an engine update, run the probe again before any content job.
16. A commandlet can lack editor classes such as `StaticMeshEditorSubsystem` until the job calls `unreal.load_module(...)`, and `set_lods` then answers -1 without an exception (section 1.6).
17. `spawn_actor_from_object` spawned nothing in a 5.9 commandlet (section 1.3). Check the returned actor.
18. Without `UE_PYTHONPATH` a job script cannot import a second file from its own folder (section 2.2).
19. A finished editor can still end with 0xC0000005 while it closes (section 2.1). Judge by the result file.
20. Do not set a large map as `EditorStartupMap` (section 13.2).

### 15.2 Contradictions between sources

| Topic | One source | Other source | What to do |
|---|---|---|---|
| Built-in Python | 3.11.8 (doc [guide]) | 3.13.17 (doc [rn59]) and a found `Python3/3.13/Win64/python.exe` (web [vibeue]) | Take 3.13. The probe prints it |
| Default of `load_level` for unsaved changes | Fail (doc [guide]) | Discard (doc [py-LevelEditorSubsystem]) | Always pass it |
| Exit code of `-ExecutePythonScript` after an exception | 0 (web [forum-exit], 2025) | 1 (web [vibeue], 5.9) | Judge by the result file, record the real code with the probe |
| Python plugin label | Experimental (doc [guide]) | Beta (doc [pl-PythonScriptPlugin]) | Beta is the plugin's own page |
| USD through Interchange | "production ready for asset import" (olddoc [rn58]) | Plugin page for 5.9: Experimental (doc [pl-InterchangeOpenUSD]) | Do not depend on it |
| FBX | "main data format" (olddoc [rn58]) | "currently Experimental" inside Interchange (doc [interchange]) | Legacy importer for FBX, GLB for static meshes |
| `delete_asset` | "Force Delete" without a check (doc [py-EditorAssetSubsystem]) | A modal window was seen (web [vibeue]) | Avoid deleting referenced assets in unattended runs |
| Label of Substrate | "production-ready" (olddoc [rn57]) | "(Beta)" in the help text of `r.Substrate` (doc [cvars]) | It is on in every new 5.9 project, so use it |
| When Startup Scripts run | Before the first tick (doc [pysettings]) | After the startup level is loaded (doc [guide]) | Use `-ExecutePythonScript` |
| PCG generation from Python | Samples with `generate(force=True)` (web [vibeue]) | Function removed (tested; doc [guide]) | `execute_graph_instance` |

### 15.3 Open points

- Whether Nanite data, distance fields and textures are built completely in a commandlet without a renderer. No official page says so. The probe answers it.
- Whether a World Partition map can be created and saved safely by Python in a commandlet. One project advises against it (web [vibeue-limits]).
- The exact colour conversion of `COLOR_0` from GLB to the Vertex Color node in 5.9.
- The winding rule for Geometry Script buffers (section 10.2). The probe answers it.
- Which editor classes a 5.9 commandlet lacks without `load_module`. The probe lists them.
- The names of the JSON parameters of the PCG nodes. The schema dump answers it.
- Whether `new_level(..., is_partitioned_world=True)` starts with streaming on. The probe prints it.
- Epic's notes say that long operations "can be awaited" (doc [rn59]), but I found no official page that shows `await` in a plain script. Section 1.5 names the internal package that one project uses. Polling `is_complete` works by the documented fields.
- Whether `Editor.AsyncStaticMeshCompilation 0` really makes the Nanite build finish inside `set_nanite_settings`. The probe compares both states.
- Whether the Substrate root node keeps an Ambient Occlusion input.
- The issue tracker of Epic could not be read from here, so known 5.9 bugs outside the forum and GitHub are not covered.

## 16. Links

The links below belong to the short names in square brackets.

[axes]: https://dev.epicgames.com/documentation/en-us/unreal-engine/coordinate-system-and-spaces-in-unreal-engine
[builders]: https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-builder-commandlet-reference
[cmdline]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-commandline-arguments-reference
[config]: https://dev.epicgames.com/documentation/en-us/unreal-engine/configuration-files-in-unreal-engine
[cpp-assetcompile]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FAssetCompilingManager
[cpp-dynsub]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UDynamicSubsystem
[cpp-ekeys]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/InputCore/EKeys
[cpp-fkey]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/InputCore/FKey
[cpp-metalness]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UMaterialExpressionSubstrateMeta-
[cpp-misc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FGenericPlatformMisc
[cpp-renderer]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/URendererSettings
[cpp-shadercompile]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FShaderCompilingManager
[cpp-slab]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UMaterialExpressionSubstrateSlab-
[cpp-wpsettings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UWorldPartitionSettings
[cvars]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference
[fbx-options]: https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-import-options-reference-in-unreal-engine
[fbx-static]: https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-static-mesh-pipeline-in-unreal-engine
[forum-59-report]: https://forums.unrealengine.com/t/2885384
[forum-blendable]: https://forums.unrealengine.com/t/2719356
[forum-cmdlet-smes]: https://forums.unrealengine.com/t/1706547
[forum-darkmetal]: https://forums.unrealengine.com/t/2741166
[forum-exit]: https://forums.unrealengine.com/t/raising-exception-during-executepythonscript-does-not-change-exit-code-of-the-editor/2556296
[forum-exit-crash]: https://forums.unrealengine.com/t/editor-intermittently-crashes-with-0xc0000005-after-log-file-closed-heap-free-during-static-destruction-of-a-slate-notification-after-icu-teardown/2852372
[forum-gbuffer]: https://forums.unrealengine.com/t/2673913
[forum-gltf-preset]: https://forums.unrealengine.com/t/2740512
[forum-ini]: https://forums.unrealengine.com/t/how-do-i-query-project-engine-settings-config-from-python/1145757
[forum-ix-cmdlet]: https://forums.unrealengine.com/t/interchange-with-python-in-an-unreal-commandlet/724404
[forum-merge]: https://forums.unrealengine.com/t/static-mesh-merging-requires-rhi/2731294
[forum-offset]: https://forums.unrealengine.com/t/interchange-gltf-skinned-mesh-gets-import-offset-applied-twice-bones-only-once/2875623
[forum-pivot]: https://forums.unrealengine.com/t/interchange-framework-unusable-due-to-lack-of-pivot-handling-settings/1262778
[forum-savelog]: https://forums.unrealengine.com/t/2727128
[forum-startup-hang]: https://forums.unrealengine.com/t/2851690
[forum-startup-ini]: https://forums.unrealengine.com/t/2654371
[forum-substrate]: https://forums.unrealengine.com/t/691314
[forum-vcol]: https://forums.unrealengine.com/t/vertex-colors-are-interpreted-as-srgb-instead-of-linear-when-building-a-static-mesh-from-mesh-description/2729016
[forum-vcol-fbx]: https://forums.unrealengine.com/t/importing-vertex-colors-and-encoding/558856
[forum-vcol-gltf]: https://forums.unrealengine.com/t/are-there-issues-with-importing-vertex-color-from-blender/283092
[forum-winding]: https://forums.unrealengine.com/t/understanding-vertices-in-procedural-mesh-component/365994
[forum-winding2]: https://forums.unrealengine.com/t/weird-winding-order-of-triangles-in-procedural-mesh/421710
[gltf-attr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/GLTFCore/GLTF__EMeshAttributeType
[gltf-export]: https://dev.epicgames.com/documentation/en-us/unreal-engine/exporting-unreal-engine-content-to-gltf
[gltf-front]: https://bake3d.ai/guides/animated-glb-unreal
[gltf-old]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GLTFImportOptions?application_version=5.0
[gs-guide]: https://dev.epicgames.com/documentation/en-us/unreal-engine/geometry-scripting-users-guide-in-unreal-engine
[gs-ref]: https://dev.epicgames.com/documentation/en-us/unreal-engine/geometry-scripting-reference-in-unreal-engine
[guide]: https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python
[interchange]: https://dev.epicgames.com/documentation/en-us/unreal-engine/importing-assets-using-interchange-in-unreal-engine
[kb-axes]: https://forums.unrealengine.com/t/knowledge-base-maya-to-unreal-engine-the-ultimate-coordinate-conversion-cheat-sheet/2665872
[ms-startprocess]: https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.management/start-process?view=powershell-5.1
[nanite]: https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-virtualized-geometry-in-unreal-engine
[obj-2026]: https://www.versluis.com/2026/04/working-definitive-obj-settings-for-blender-to-unreal-engine-exports/
[ofpa]: https://dev.epicgames.com/documentation/en-us/unreal-engine/one-file-per-actor-in-unreal-engine
[pcg-wp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-with-world-partition-in-unreal-engine
[pl-DataValidation]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/DataValidation
[pl-EditorScriptingUtilities]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/EditorScriptingUtilities
[pl-EnhancedInput]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/EnhancedInput
[pl-GeometryScripting]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/GeometryScripting
[pl-Interchange]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Interchange
[pl-InterchangeOpenUSD]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/InterchangeOpenUSD
[pl-MeshModelingToolset]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/MeshModelingToolset
[pl-PCG]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PCG
[pl-PCGGeometryScriptInterop]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PCGGeometryScriptInterop
[pl-PCGPythonInterop]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PCGPythonInterop
[pl-PythonAutomationTest]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PythonAutomationTest
[pl-PythonFoundationPackages]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PythonFoundationPackages
[pl-PythonScriptPlugin]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PythonScriptPlugin
[pl-USDImporter]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/USDImporter
[pl-Water]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Water
[py-AssetImportTask]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AssetImportTask?application_version=5.9
[py-AssetRegistry]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AssetRegistry?application_version=5.9
[py-AssetTools]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AssetTools?application_version=5.9
[py-AsyncFunctionResult]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AsyncFunctionResult?application_version=5.9
[py-DataAssetFactory]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/DataAssetFactory?application_version=5.9
[py-DataLayerCreationParameters]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/DataLayerCreationParameters?application_version=5.9
[py-DataLayerEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/DataLayerEditorSubsystem?application_version=5.9
[py-DataTable]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/DataTable?application_version=5.9
[py-DataTableFunctionLibrary]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/DataTableFunctionLibrary?application_version=5.9
[py-DynamicMesh]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/DynamicMesh?application_version=5.9
[py-EditorActorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/EditorActorSubsystem?application_version=5.9
[py-EditorAssetSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/EditorAssetSubsystem?application_version=5.9
[py-EditorLevelUtils]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/EditorLevelUtils?application_version=5.9
[py-EditorLoadingAndSavingUtils]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/EditorLoadingAndSavingUtils?application_version=5.9
[py-EditorPythonScripting]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/EditorPythonScripting?application_version=5.9
[py-GeometryScriptCollisionGenerationMethod]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeometryScriptCollisionGenerationMethod?application_version=5.9
[py-GeometryScriptCopyMeshToAssetOptions]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeometryScriptCopyMeshToAssetOptions?application_version=5.9
[py-GeometryScriptSimpleMeshBuffers]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeometryScriptSimpleMeshBuffers?application_version=5.9
[py-GeometryScript_AssetUtils]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeometryScript_AssetUtils?application_version=5.9
[py-GeometryScript_EditorTextureUtils]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeometryScript_EditorTextureUtils?application_version=5.9
[py-GeometryScript_MeshBooleans]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeometryScript_MeshBooleans?application_version=5.9
[py-GeometryScript_MeshEdits]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeometryScript_MeshEdits?application_version=5.9
[py-GeometryScript_NewAssetUtils]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeometryScript_NewAssetUtils?application_version=5.9
[py-GeometryScript_Normals]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeometryScript_Normals?application_version=5.9
[py-GeometryScript_Primitives]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeometryScript_Primitives?application_version=5.9
[py-GeometryScript_VertexColors]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeometryScript_VertexColors?application_version=5.9
[py-HLODLayer]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/HLODLayer?application_version=5.9
[py-InputMappingContext]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/InputMappingContext?application_version=5.9
[py-InstancedFoliageActor]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/InstancedFoliageActor?application_version=5.9
[py-InstancedStaticMeshComponent]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/InstancedStaticMeshComponent?application_version=5.9
[py-InterchangeGenericCommonMeshesProperties]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/InterchangeGenericCommonMeshesProperties?application_version=5.9
[py-InterchangeGenericMeshPipeline]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/InterchangeGenericMeshPipeline?application_version=5.9
[py-InterchangeGenericTexturePipeline]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/InterchangeGenericTexturePipeline?application_version=5.9
[py-InterchangeManager]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/InterchangeManager?application_version=5.9
[py-InterchangeUsdPipeline]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/InterchangeUsdPipeline?application_version=5.9
[py-InterchangeUsdTranslatorSettings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/InterchangeUsdTranslatorSettings?application_version=5.9
[py-Landscape]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/Landscape?application_version=5.9
[py-LandscapeEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LandscapeEditorSubsystem?application_version=5.9
[py-LevelEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LevelEditorSubsystem?application_version=5.9
[py-LevelInstanceSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LevelInstanceSubsystem?application_version=5.9
[py-LogSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LogSubsystem?application_version=5.9
[py-MapCheckSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MapCheckSubsystem?application_version=5.9
[py-MaterialEditingLibrary]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialEditingLibrary?application_version=5.9
[py-MaterialExpressionSubstrateHorizontalMixing]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialExpressionSubstrateHorizontalMixing?application_version=5.9
[py-MaterialExpressionSubstrateShadingModels]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialExpressionSubstrateShadingModels?application_version=5.9
[py-MaterialExpressionSubstrateSlabBSDF]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialExpressionSubstrateSlabBSDF?application_version=5.9
[py-MaterialExpressionSubstrateVerticalLayering]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialExpressionSubstrateVerticalLayering?application_version=5.9
[py-MaterialProperty]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialProperty?application_version=5.9
[py-MaterialSamplerType]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialSamplerType?application_version=5.9
[py-MaterialSubSurfaceType]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialSubSurfaceType?application_version=5.9
[py-MaterialUsage]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialUsage?application_version=5.9
[py-MeshBuildSettings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MeshBuildSettings?application_version=5.9
[py-MeshNaniteSettings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MeshNaniteSettings?application_version=5.9
[py-NaniteShapePreservation]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/NaniteShapePreservation?application_version=5.9
[py-ObjectBase]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/_ObjectBase?application_version=5.9
[py-PCGEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PCGEditorSubsystem?application_version=5.9
[py-PCGGraph]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PCGGraph?application_version=5.9
[py-PCGLoadDataTableSettings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PCGLoadDataTableSettings?application_version=5.9
[py-StaticMesh]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StaticMesh?application_version=5.9
[py-StaticMeshEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StaticMeshEditorSubsystem?application_version=5.9
[py-SubobjectDataSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SubobjectDataSubsystem?application_version=5.9
[py-SystemLibrary]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SystemLibrary?application_version=5.9
[py-Texture2D]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/Texture2D?application_version=5.9
[py-TextureCompressionSettings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/TextureCompressionSettings?application_version=5.9
[py-TextureGroup]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/TextureGroup?application_version=5.9
[py-UsdStageOptions]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/UsdStageOptions?application_version=5.9
[py-WorldPartitionBlueprintLibrary]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/WorldPartitionBlueprintLibrary?application_version=5.9
[py-WorldPartitionSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/WorldPartitionSubsystem?application_version=5.9
[py-module]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/module/unreal?application_version=5.9
[pysettings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-settings-in-the-unreal-engine-project-settings
[rendersettings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/rendering-settings-in-the-unreal-engine-project-settings
[rn55]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-5-release-notes
[rn56]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-6-release-notes?application_version=5.6
[rn57]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-7-release-notes?application_version=5.7
[rn58]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-8-release-notes?application_version=5.8
[rn59]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes
[substrate]: https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-substrate-materials-in-unreal-engine
[svt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/streaming-virtual-texturing-in-unreal-engine
[units]: https://dev.epicgames.com/documentation/en-us/unreal-engine/units-of-measurement-in-unreal-engine
[vibeue]: https://github.com/kevinpbuckley/VibeUE/tree/5-9
[vibeue-809]: https://github.com/kevinpbuckley/VibeUE/issues/809
[vibeue-limits]: https://github.com/kevinpbuckley/VibeUE/tree/5-9
[vt-settings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-texturing-settings-and-properties-in-unreal-engine
[vtpools]: https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-texture-memory-pools-in-unreal-engine
[wp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine

## 17. Checked

An independent check on 2026-12-24, without Unreal. About 100 claims were compared with the 5.9 pages, the 5.9 Python reference, forum threads and small test runs. "Confirmed" means that the source says what this file says. It does not mean that it ran on a PC.

### 17.1 Confirmed

- **Names.** All 16 module functions, 121 classes and enums, 74 class functions and about 300 functions and properties of objects in the samples exist in the 5.9 Python reference, with the keyword names used here (tested by script). `PCGComponent.generate()` and `generate_local()` are gone in 5.9 (tested against 5.8).
- **Running scripts.** The texts quoted from the scripting guide, `set_keep_python_script_alive`, `register_ticker_callback`, `AsyncFunctionResult`, the module functions, and the flags `-unattended`, `-nullrhi`, `-RenderOffScreen`, `-nosplash`, `-stdout`, `-AllowStdOutLogVerbosity`, `-fullstdoutlogoutputs`, `-ABSLOG=`, `-forcelogflush`, `-AutoDeclinePackageRecovery`, `-AllowCommandletRendering` and `-AllowSoftwareRendering` (doc [cmdline]).
- **Plugins.** Labels, default state and `.uplugin` names of all plugins in section 3. The release-note statements in section 4 for 5.5 to 5.9.
- **World.** The World Partition numbers (12,800 and 25,600 cm), the One File Per Actor rules, the builder names, options and exit rule, the landscape limits and the height formula, the texts of the `WorldPartitionSubsystem` functions.
- **Import.** Interchange functions, pipelines, enum values and console variables; the FBX options; axes and units of Unreal; `TEXCOORD_0` to `TEXCOORD_7` and `COLOR_0` for glTF.
- **Nanite, textures, materials.** The Nanite page's rules, all struct fields, the default values of the console variables in sections 7, 8 and 13, the signatures of `MaterialEditingLibrary`, the Substrate node, input and property names.
- **Geometry Script and PCG.** All signatures and return values in sections 10 and 11, including `append_buffers_to_mesh`, `create_new_static_mesh_asset_from_mesh`, `get_mesh_per_vertex_colors`, `add_node_of_type`, `try_add_edge`, `spawn_graph_instance` and `execute_graph_instance`.
- **Data and input.** `create_asset(..., overwrite_existing=)`, the four `fill_data_table_from_*` functions, `DataTableFactory.struct` (a user also reports that creating a table this way works in 5.6, https://forums.unrealengine.com/t/1692747), the mapping context fields, all key names.
- **Ini rules.** Array operators, struct form, `GetIni`, the `-ini:` form and the section table for `r.`, `s.`, `gc.` and `cook.`.
- **Tested here.** The GLB writer of the probe gives 24 vertices, 12 triangles that face outwards and the stated bounds. The launcher passes all arguments unchanged. In PowerShell 7.7.1 the forms `-ini:Engine:[ConsoleVariables]:X=0` and `-script="... arg1 arg2"` arrive as one argument, and `-IncludeGraphNames=A;B` is cut at `;` unless it is quoted.

### 17.2 Corrected

| Section | Was | Now |
|---|---|---|
| 16 | The link `[cmdline]` led to an empty page | It leads to `unreal-engine-commandline-arguments-reference` |
| 1.3, 1.6, 7.1, 14, 15.1 | `StaticMeshEditorSubsystem` was used in commandlets without preparation | `unreal.load_module("StaticMeshEditor")` first; table of modules added; the probe lists the missing classes |
| 1.3, 5.2, 15.1 | `spawn_actor_from_object` was described without a limit | Reported to spawn nothing in a 5.9 commandlet; the sample checks the returned actor |
| 2.1, 15.1 | No word about crashes after the work is done | 0xC0000005 after "Log file closed" is possible; judge by the result file |
| 2.2, 15.1 | `import job_impl` was expected to work by itself | The launcher must set `UE_PYTHONPATH` |
| 2.2, 4.2 | `LogSavePackage` was called a new category of 5.9 | The category is older. Some failed saves show only `LogSavePackage: Warning` |
| 5.1, 5.2, 5.3, 14 | The probe asked for the grid before streaming was on | Switch streaming on first: that creates the Runtime Hash Set |
| 5.8, 5.9 | Missing details | `-AssetGatherAll`, the default cell size, `component_count` as `IntPoint`, the name and saving of layer info assets, the row order of height files |
| 6.2 | `AssetImportTask` was offered without a limit | Changed default pipeline settings can be ignored; skinned glTF is split by the shipped preset |
| 6.4 | Axis order of glTF "from memory" | Second source found (Epic support article for Maya). The page [gltf-front] is no proof |
| 6.6 | A thread was quoted as proof for washed-out glTF colours, and a conversion was stated as likely | The thread is about FBX; at that time the glTF importer read no vertex colours. The conversion is unconfirmed |
| 7.1, 7.2, 7.4 | Return value of `add_simple_collisions` ignored; no text for `VOXELIZE`; no evidence that 0 switches background builds off | Check added; the text of the enum page added; evidence from a sister variable added |
| 8.3, 9.1 | Missing details | Power-of-2 rule for virtual textures; rules for the inputs of Custom nodes |
| 9.3, 13.2 | The ini key of the GBuffer format was missing | `r.Substrate.ProjectGBufferFormat=0` (0 Blendable, 1 Adaptive) must be written into a hand-made project |
| 10.2 | Winding "from memory" | Rule in numbers with two sources, a test in the probe and `flip_normals` as a cure |
| 12.3, 12.4, 13.2, 14 | Several points marked "memory" | Sources found: `Name` key and warnings (doc [py-DataTable]), key names (doc [cpp-ekeys]), `EditorStartupMap` (web), quoting of `Start-Process` (doc [ms-startprocess]) |

### 17.3 Nobody could confirm: test on the PC first

- The exit codes of `-run=pythonscript` and `-ExecutePythonScript` after an exception, with and without `-ScriptErrorsAreFatal`.
- Everything whose only source is `[vibeue]`, `[vibeue-809]` or `[vibeue-limits]`: the escape bug of `-script=` and its exit code 4294967295, "exits 1 on any error", the assertion with `-NoShaderCompile`, the package `_editor_asyncio`, the limits of commandlets in section 1.3, the measured behaviour of external actor files, the PCG pin labels, `bRunPipInstallOnStartup`.
- Whether Nanite data, distance fields and textures are built completely in a commandlet without a renderer, and whether `Editor.AsyncStaticMeshCompilation 0` makes the build finish inside the call.
- Whether Python can create and save a World Partition map in a commandlet, whether `new_level` starts with streaming on, and whether `set_streaming_enabled` asks for confirmation.
- The glTF axis order for exactly this engine version, the conversion of `COLOR_0`, and the winding rule for Geometry Script buffers.
- Whether the Substrate root node keeps an Ambient Occlusion input. The default of `r.Substrate.ProjectGBufferFormat` when the line is missing.
- The JSON parameter names of the PCG nodes, the texts of the message severity, and "a volume with scale 1 is 2 m wide".
- From memory only: the sRGB flag is reset when the compression changes; the direction of the green channel; which texture setting belongs to which map; the array form of JSON data tables; that setting scalars, vectors and textures of an instance compiles nothing.
- `await` in a plain script.
