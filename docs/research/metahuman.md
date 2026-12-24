# MetaHumans in Unreal Engine 5.9, made by scripts

Research date: 2026-12-24. Nothing in this file was run inside Unreal, because the machine that wrote it has no Unreal. The draft scripts use only names that exist on the 5.9 API pages, and they still need a first run on the Windows PC.

How each fact is known:

- `doc` = read on an official page that shows version 5.9 (the MetaHuman pages have no other version by default).
- `olddoc` = official page for another version.
- `web` = forum, blog or a search summary.
- `tested` = I ran the request or the comparison myself.
- `memory` = my own knowledge, not confirmed.
- `inference` = my conclusion from the facts next to it, not a statement by Epic.

## 1. What the project should do

1. Make every important person as a MetaHuman Character asset from a small job file, with one Python script per person. Start the full editor for it, not a commandlet, and do not pass `-nullrhi`.
2. Ask the user for one manual session: install the core data, sign in once through the auto-rig button, accept the consent page. After that the scripts can run alone as long as the stored login is valid.
3. Run the order create, body, face, skin, eyes, **rig, then textures**, clothes, build, verify, save. Rigging starts the sign-in, and a skin change after the download throws the textures away.
4. Never trust a return value. The cloud and build calls return nothing. Check the assets on disk and scan the log for the lines in section 13.
5. Keep an unrigged source asset for each person and rig a copy. Python cannot remove a body rig.
6. Use `UE Optimized` with quality `HIGH` for story characters and `MEDIUM` for people at normal distance. Use `UE Cine` only for a few close-up shots, because it needs 1 to 2 GB per character.
7. Build street crowds with a MetaHuman Collection, the Crowd pipeline and Mass. All of this is Experimental, so keep it behind the project's own interface and keep a plain fallback.
8. MetaHumans have no ready feature for sweat, wet skin, dirt, blood or wounds. Wet skin for the whole body can use the roughness and specular values of the finished skin material. Drops, dirt, blood and wounds need the project's own overlay material (section 14).
9. Make speech animation before packaging, from sound files, with MetaHuman Animator. It runs on the PC without the cloud, and no page asks for a sign-in for it.

## 2. What ships with the engine and what must be added

### Plugins

| Plugin in the editor | Label in the docs | Comes with | Used for | Source |
|---|---|---|---|---|
| MetaHuman Creator | **Beta** | engine, plus extra content | Character asset, wardrobe, rigging, assembly | [plugins overview][plug] `doc` |
| MetaHuman Crowds | **Experimental** | engine | Collections, Crowd pipeline, Mass | [plugins overview][plug] `doc` |
| MetaHuman Creator - UAF Support | **Experimental** | engine | Assembly for the new Unreal Animation Framework | [plugins overview][plug] `doc` |
| MetaHuman Animator | the page gives no label | engine | Face animation from sound, video, depth | [plugins overview][plug] `doc` |
| MetaHuman Animator Markerless Motion Capture | the 5.9 notes say **Beta**, the plugin page still says **Experimental**; one performer, fixed camera, Windows only | Fab, free | Body animation from one video | [5.9 notes][rn59mh], [plugins overview][plug] `doc` |
| MetaHuman Depth Processing | the page gives no label | Fab | Only for depth footage and Mesh to MetaHuman identities | [plugins overview][plug] `doc` |

Internal names for the `.uproject` file. The API pages print a "Plugin" and a "Module" line for each class, and I read the names there (`doc`, for example [MetaHumanCharacterEditorSubsystem][py-sub]). An editor log from 5.6 shows the same mount names (`web`, [forum log][f-log56]).

| `.uproject` plugin name | Important modules |
|---|---|
| `MetaHumanCharacter` | `MetaHumanCharacter`, `MetaHumanCharacterEditor`, `MetaHumanCharacterPalette`, `MetaHumanCharacterPaletteEditor`, `MetaHumanDefaultPipeline`, `MetaHumanDefaultEditorPipeline` |
| `MetaHumanCrowd` | `MetaHumanCrowd`, `MetaHumanCrowdEditor` |
| `MetaHuman` (this is MetaHuman Animator) | `MetaHumanPerformance`, `MetaHumanAnimatorScripting`, `MetaHumanIdentity` |
| `MetaHumanCoreTech`, `MetaHumanSDK` | shared code |
| `MetaHumanGenerator` | toolset for AI agents. `unreal.MetaHumanGeneratorSubsystemWrapper.is_optional_content_installed()` tells a script whether the core data is there ([class][py-gen] `doc`) |

Assembled characters can also need Groom, RigLogic, Live Link, Live Link Control Rig and Control Rig ([settings page][req] `doc`). Clothing needs Chaos Cloth Asset and an editor for it. The [asset setup][pset] page still names the plugin Chaos Cloth Asset Editor (`doc`), but in 5.9 that plugin is called "Chaos Cloth Asset Editor (Deprecated)", and Epic writes: "please use the Chaos Cloth Asset Editor Core and Chaos Cloth Asset Usd Dataflow Nodes plugins instead" ([Plugin Index][pi-cloth] `doc`). So do not list `ChaosClothAssetEditor` in the `.uproject` file. The new names are `ChaosClothAssetEditorCore` and `ChaosClothAssetUsdDataflowNodes`. The 5.6 log above still shows the old name, next to `HairStrands`, `ChaosCloth`, `ChaosClothAsset`, `TextureGraph` and `RigLogic` related mounts (`web`).

One entry pulls in most of these. The Plugin Index lists as dependencies of `MetaHumanCharacter`: Editor Scripting Utilities, Python Editor Script Plugin, Live Link, Live Link Control Rig, RigLogic, MetaHuman SDK, Groom, Dataflow, MetaHuman Animator, Texture Graph, Chaos Cloth Asset, Chaos Cloth Asset Editor Core, Chaos Outfit Asset, IK Rig and Geometry Script ([Plugin Index][pi-mhc] `doc`). `MetaHumanCrowd` depends on MetaHuman Creator, MassAI, MassCrowd, MassGameplay, Mover, Mover Integrations and SmartObjects ([Plugin Index][pi-mhcrowd] `doc`). Chaos Cloth Asset USD Dataflow Nodes is not in either list.

The preview plugins `MetaHumanAnimatorToolset`, `MetaHumanCalibrationProcessingToolset`, `MetaHumanDepthGeneratorToolset` and `MetaHumanToolsetCore` were removed in the final 5.9. Do not list them ([5.9 notes][rn59mh] `doc`).

### Core data

- The option is called **MetaHuman Creator Core Data**. It is not installed by default and holds presets, grooms, texture models and files for other programs ([getting started][start] `doc`).
- Open projects must be closed while it installs ([getting started][start] `doc`).
- Epic gives no size. Users report 5.5 GB for 5.6, 6 GB for 5.7.1 ([forum][f-core] `web`) and about 16 GB of download with 35 GB of free space for 5.8 ([write-up][arcnel] `web`). Plan 40 GB of free space (`inference`).
- The content appears under the mount point `/MetaHumanCharacter`. The docs name one folder of the extra data, `/MetaHumanCharacter/Optional/Animation/TemplateAnimations` ([page][rt-creator] `doc`). The folders for hair, clothes and presets are not in the docs, so the first job on the PC must list everything below `/MetaHumanCharacter/Optional` with the Asset Registry. The settings object also knows folders: `presets_directories`, `wardrobe_paths` and `texture_synthesis_model_dir` ([MetaHumanCharacterEditorSettings][py-set] `doc`).

```python
# mh_list_content.py    DRAFT, never run. Prints where presets, hair and clothes are.
import unreal
settings = unreal.get_default_object(unreal.MetaHumanCharacterEditorSettings)
for d in settings.presets_directories:
    unreal.log("MHLIST PRESETS %s" % d.path)
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)                       # True = wait until the search is done
for a in registry.get_assets_by_path("/MetaHumanCharacter", recursive=True) or []:
    unreal.log("MHLIST %s %s" % (a.asset_class_path.asset_name, a.package_name))
```

- Epic's sample scripts are in `Engine/Plugins/MetaHuman/MetaHumanCharacter/Content/Python/examples/` ([scripting guide][guide] `doc`). The most useful are `example_create_asset.py`, `example_sculpt_body.py`, `example_sculpt_face.py`, `example_auto_rig.py`, `example_download_textures.py`, `example_add_grooms.py`, `example_add_clothing.py` and `example_assembly.py`. The first job on the PC should copy that folder into the project's log folder so that the cloud side can read it.

### Content from Fab

| Item | Needed? | Source |
|---|---|---|
| Hair and clothes from the MetaHuman channel | Yes, unless the project makes its own clothes. Each item has its own price and licence. | [own wardrobe items][wi], [buying from Fab][buyfab] `doc` |
| MetaHuman Crowd Sample (free) | Optional. It has a working crowd and an example Blueprint for near people. | [Fab][fab-crowd] `web`, [create crowds][crowd2] `doc` |
| MetaHuman Animator Markerless Motion Capture, MetaHuman Depth Processing | No. Speech from sound works without them. | [plugins overview][plug] `doc` |
| MetaHuman Groom Starter Kit for Maya or Houdini | Only to make own hairstyles | [groom kit][groomkit] `doc` |
| MetaHuman Fashion Starter Kit | No. It is a show room with light, cameras and a few walk and idle clips. | [fashion kit][fashion] `doc` |

How an item gets into the project:

- **In the editor by hand:** open the Fab window from the **Window** menu, get the item, open the library, click **Add to Project**. Assembled characters go to `/Game/MetaHumans`, everything else to `/Game/Fab/MetaHumans` ([buying from Fab][buyfab] `doc`).
- **From a file:** on fab.com the user can download a MetaHuman package (`.mhpkg`) and import it with **Import** or by dragging it into the Content Browser ([own wardrobe items][wi] `doc`). The engine has the import class `MetaHumanPackageFactory` in the plugin `MetaHumanSDK` ([class][py-pkg] `doc`), so a script should be able to do it. No page shows that (`inference`). Epic says that a popup appears after the import. The switch `automated` of the import task means "Avoid dialogs" ([import task][py-task] `doc`), but test whether it also stops this popup.

```python
# DRAFT, never run. Imports one MetaHuman package file.
import unreal
task = unreal.AssetImportTask()
task.filename = "C:/Work/Downloads/Suit.mhpkg"
task.destination_path = "/Game/Fab/MetaHumans"
task.automated = True
task.replace_existing = True
task.save = True
task.factory = unreal.MetaHumanPackageFactory()
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
unreal.log("MHIMPORT %s" % list(task.imported_object_paths))
```

- **By an AI agent (new in 5.9, Experimental):** the Fab toolset can search Fab, list the user's library and install items that are free or that the user owns, also in the format `metahuman`. It needs a signed-in Fab session ([5.9 notes][rn59], [FabToolset][py-fab] `doc`). The notes say that the licence is accepted "as part of the flow". In this project the user should read and accept each licence personally, so an agent should only install what is already in the user's library (`inference`).
- **Known trap for C++ projects:** in October 2026 the Fab plugin of a Launcher engine 5.8.4 updated itself to 0.0.22, and after that every C++ build stopped with a `RulesError` about `FabToolset`. The reporter's ways out are `-DisablePlugin=Fab` for the build, or removing the module from `Fab.uplugin` ([forum][f-fab] `web`). I found no such report for 5.9. If it happens, switch the Fab plugin off in the `.uproject` file first, because that does not change the engine (`inference`).

### Hardware

- Epic recommends 16 fast cores and 32 GB of memory, and says that big textures can need more. The graphics card should be at least an RTX 3070 with 8 GB ([hardware page][hw] `doc`). A workstation RTX card is above that.
- Hair strands need Shader Model 6, and MetaHuman Animator needs DirectX 12 ([hardware page][hw] `doc`).

### Project settings

These lines come from the [settings page][req] (`doc`). The editor must be restarted after the change.

```ini
; Config/DefaultEngine.ini
[/Script/Engine.RendererSettings]
r.GPUSkin.Support16BitBoneIndex=True
r.GPUSkin.UnlimitedBoneInfluences=True
r.SkinCache.CompileShaders=True

[ConsoleVariables]
r.SkinCache.DefaultBehavior=0
SkeletalMesh.UseExperimentalChunking=1
fx.Niagara.ForceLastTickGroup=1
```

The page says that the lines go under these two sections, but it does not say which line belongs where. The split above is mine (`inference`). It also says that Unreal writes them "on the first import of a MetaHuman from Quixel Bridge". This project does not use Bridge, so it must write them itself (`inference`).

MetaHuman Animator needs **DirectX 12** as the default graphics interface of the project. Performance processing does not work without it ([recommended settings][recset] `doc`).

## 3. What the user has to do by hand

Do these steps once. Use the normal Windows account that also runs the scripts.

1. **Core data.** Open the Epic Games Launcher, choose **Unreal Engine**, then **Library**. On the 5.9 tile click the small arrow next to **Launch**, then **Options**. Tick **MetaHuman Creator Core Data** and click **Apply** ([getting started][start] `doc`). Close all Unreal projects first.
   If the launcher hangs on "Initializing", close all Epic programs, delete the folder `%LOCALAPPDATA%\EpicGamesLauncher\Saved\webcache_4430` (the number can differ) and start it again ([forum][f-core] `web`).
2. **Browser.** Make Chrome or Edge the default browser in Windows. One user reported that the sign-in page did not open with the browser Arc ([forum][f-login] `web`).
3. **Start Unreal normally, not as administrator.** Users reported that the sign-in fails when Unreal runs as administrator ([forum][f-login] `web`). The unattended jobs must therefore also run without administrator rights.
4. **Sign in.** Open the project. In the Content Browser right-click an empty place, choose **MetaHuman**, then **MetaHuman Character**, and give it a name such as `MHC_LoginTest`. Double-click it. Click **Create Full Rig** ([creating a character][create] `doc` for these button names). The browser opens. Sign in to Epic, tick the agreement on the **MetaHuman Consent** page and accept it ([forum, Epic staff][f-login] `web`).
5. **Check.** Wait for the message that the rig is ready, then click **Download Texture Sources**. If both work, close the editor.
6. **Clothes, hair and the crowd sample from Fab (only if wanted).** Open the project, choose **Window > Fab** and sign in there. Search in the MetaHuman channel, read the licence of each item, get it, then open the library and click **Add to Project** ([buying from Fab][buyfab] `doc`). The crowd sample is free. In the launcher it can be added from the library to the engine or to the project. Fab's own data names a build for 5.8 and one for 5.9 (`MetaHumanCrowdSample_5.9`, distributed as a code plugin, status ready) ([Fab listing data][fab-crowd-api] `tested`).
7. **Again later.** Repeat step 4 when a job reports that the login is gone. A log from 5.6 shows a refresh token that lives 180 days ([log 5.6][f-log56] `web`), so put a reminder in the calendar for five months after the sign-in.

The user accepts the licence and the consent page personally. A script must not click them.

## 4. Sign-in and cloud services

| Step | Needs the internet and an Epic sign-in? | Source |
|---|---|---|
| Create the asset, change body, face, skin, eyes, makeup, teeth, hair, clothes | No. Body data never leaves the PC. Preview textures are made locally. | [data use][data], [scripting guide][guide] `doc` |
| Auto-rig (`request_auto_rigging`) | **Yes.** The face mesh is uploaded, processed and not kept by Epic. | [data use][data], [scripting guide][guide] `doc` |
| High-resolution textures (`request_texture_sources`) | **Yes**, with the login that the auto-rig step made. | [scripting guide][guide] `doc` |
| Assembly (`build_meta_human`) | The docs name no cloud call for it. It needs the rig and the downloaded textures. | [assembly][asm], [scripting guide][guide] `doc` |
| Speech animation from sound | No cloud. The models run on the PC and the sound is not sent to Epic. No page that I read asks for a sign-in for it. | [data use][data] `doc` |

Facts for the unattended runs:

- Epic writes: "The editor must be signed in to an Epic account with MetaHuman Cloud access. Sign-in is handled by the editor; the first request_auto_rigging call against a session triggers the sign-in flow." ([scripting guide][guide] `doc`)
- Epic also writes that a caller "cannot sign in on the user's behalf" (class page of [MetaHumanAnimatorScriptingSubsystem][py-mhas], function `generate_identity_rig`, `doc`).
- The login opens the default browser. The log then waits with `authorization_pending`. A job without a person would wait there until it times out ([log 5.6][f-log56] `web`).
- The access token lives 2 hours (7,200 seconds) and the refresh token 180 days (15,552,000 seconds) ([log 5.6][f-log56] `web`).
- **A later editor start can sign in alone.** In a user's log from 5.7 the online part of Unreal starts at 13:26:11, and at 13:26:12 the user is signed in with a refresh token that was already 5.7 hours old. No browser was used ([log 5.7][f-log57] `web`, the age is my calculation). The end date of that token was still counted from the first sign-in, so using it does not seem to extend the 180 days (`inference`). I found no statement by Epic that promises this for scripts.
- Rig first, textures second. Users who asked for textures first got `User not logged in, please autorig before downloading source face textures` ([forum][f-login] `web`).
- The error `Eula Not Accepted` means that the account has not accepted the MetaHuman Consent page. It was still reported for 5.8.4 on 2 November 2026 ([forum][f-eula] `web`).
- A firewall must allow `https://mh-texture-synthesis-service.eeeb.live.use1a.on.epicgames.com`, `https://mh-uemhc-autorig-service.eeeb.live.use1a.on.epicgames.com` and `http://s3.us-east-1.amazonaws.com/` ([getting started][start] `doc`).

Python can ask whether a login is stored, before it starts a cloud step. The function belongs to MetaHuman Animator, so that plugin must be on ([MetaHumanIdentity][py-ident] `doc`). The page says that the function only checks for a stored session and sends no request, so the answer can be true for a token that is no longer valid. Using it for the Creator login is my idea and is not tested (`inference`).

```python
identity = unreal.MetaHumanIdentity()
if not identity.is_logged_in_to_service():
    raise RuntimeError("No Epic login stored. The user must sign in once by hand.")
```

## 5. Running the jobs without a person

| Question | Answer | Source |
|---|---|---|
| Does Epic allow scripts without the editor window? | Yes. `blocking = True` is "the supported pattern for batch and commandlet contexts". | [scripting guide][guide] `doc` |
| Can nearly all steps be scripted? | Yes, "nearly all editing and assembly operations", in the editor or on a compute farm. | [5.7 notes][rn57mh] `olddoc` |
| And for Collections and crowds? | "Agents and scripts can also edit the assets without user interaction." (new in 5.9) | [5.9 notes][rn59mh] `doc` |
| Full editor mode | `UnrealEditor-Cmd.exe Project.uproject -ExecutePythonScript="script.py args"`. It loads everything, runs the script and closes. It needs the Editor Scripting Utilities plugin. | [Python page][ue-python] `doc` |
| Commandlet mode | `UnrealEditor-Cmd.exe Project.uproject -run=pythonscript -script="script.py"`. It opens no window and loads no level. | [Python page][ue-python] `doc` |
| Is assembly proven to work in a commandlet? | I found no page and no report that shows a finished assembly in a commandlet or with `-nullrhi`. | search result, open point |

My reading (`inference`): assembly bakes textures with Texture Graph, and the docs of MetaHuman Animator say that one function "fails under -nullrhi" because it needs a renderer. So the safe choice is the full editor with a real graphics device. If a commandlet is tried later, add `-AllowCommandletRendering`, without which a commandlet does not render (`web`, search summary of several projects).

"Unreal Editor shuts down immediately after running your Python script" ([Python page][ue-python] `doc`). This matters: a call that works in the background is cut off when the script ends. Use only blocking calls in one-shot scripts. Epic says the same for MetaHuman Animator: "reserve blocking processing for short runs or unattended commandlet-style jobs" ([batch page][mha-batch] `doc`).

```powershell
# DRAFT command line for one person (PowerShell). It was only parsed, never run with Unreal.
$ue   = "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$ueArgs = @(
  "`"$proj`"",
  "-ExecutePythonScript=`"$($script -replace '\\','/') $($job -replace '\\','/')`"",
  "-unattended", "-nosplash", "-nopause", "-stdout", "-FullStdOutLogOutput",
  "-abslog=`"$log`""
)
$p = Start-Process -FilePath $ue -ArgumentList $ueArgs -PassThru -NoNewWindow
$null = $p.Handle                                  # without this line ExitCode can stay empty
if (-not $p.WaitForExit(60 * 60 * 1000)) {
  taskkill /PID $p.Id /T /F | Out-Null             # /T also ends the helper programs that this editor started
  throw "MetaHuman job timed out"
}
```

Epic uses the flags `-Unattended -NoSplash -stdout -FullStdOutLogOutput` in its own command line on the [DNA page][dna] (`doc`). `-ABSLOG` is documented as "Absolute log filename" ([command-line reference][cmdref] `doc`). `-nopause` is `memory`: it is not on that page (unconfirmed: test on the PC first). The job does not depend on it. Use forward slashes in the script path, as Epic advises ([Animator scripting page][mha-py] `doc`). Keep the project and the job files in folders without spaces, because the script and its arguments stand in one text (`inference`).

**The exit code does not show a Python error.** A studio reported that an exception stops the script and the editor then closes with exit code 0. The answer in the thread says that the function to end with a chosen code is not available in Python by default, and that a small own C++ function can offer it ([forum][f-exit] `web`, May 2025). Epic's page about MetaHuman Animator says that a blocking call "returns an exit code" ([automation page][mha-auto] `doc`), so the two sources do not agree. The safe way: the script writes a small JSON result file, PowerShell reads that file, and a missing file counts as a failure.

Time limits: one user saw the rig stop at 75 percent with `HTTP request timed out after 300.00 seconds` ([forum][f-log57] `web`). Give each job at least 60 minutes, start one person per editor process, and try a failed cloud step again up to three times with a pause (`inference`).

## 6. The scripting interface of the Character asset

All calls below belong to the editor subsystem [MetaHumanCharacterEditorSubsystem][py-sub] (`doc`, page version 5.9). I compared the signatures of 5.8 and 5.9 and they are the same (`tested`).

```python
sub = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
```

| Purpose | Call | Returns |
|---|---|---|
| Open the asset for editing | `try_add_object_to_edit(character)` | bool |
| Close it again | `remove_object_to_edit(character)` | nothing |
| Read the body sliders | `get_body_constraints(character, scale_measurement_ranges_with_height=False)` | list of `MetaHumanCharacterBodyConstraint` |
| Set the body sliders | `set_body_constraints(character, body_constraints)`, then `commit_body_state(character)` | nothing |
| Read the face as numbers | `get_face_model_coefficients(character)` | list of float |
| Set the face from numbers | `set_face_model_coefficients(character, coefficients)`, then `commit_face_state(character)` | nothing |
| Move face points | `get_face_landmarks(character)`, `translate_face_landmarks(character, landmark_indices, deltas)`, then `commit_face_state` | list of Vector, nothing |
| Skin | `commit_skin_settings(character, skin_settings)` | nothing |
| Eyes | `commit_eyes_settings(character, eyes_settings)` | nothing |
| Makeup | `commit_makeup_settings(character, makeup_settings)` | nothing |
| Teeth and eyelashes | `commit_head_model_settings(character, head_model_settings)` | nothing |
| Rig in the cloud | `request_auto_rigging(character, params)` | nothing |
| Textures from the cloud | `request_texture_sources(character, params)` | nothing |
| Remove the face rig | `remove_face_rig(character)` | nothing |
| Is it ready to build? | `can_build_meta_human(character, log_error=False)` | bool |
| Build the game assets | `build_meta_human(character, params)` | nothing |
| Put it in the level | `spawn_meta_human_actor(character, keep_transient=False)` | Actor |
| Fill the list of item parameters | `assemble_for_preview(character)` | nothing |
| Edit the preview collection | `get_preview_collection(character)`, then `on_edit_preview_collection(character)` | MetaHumanCollection, nothing |
| Import a face or body | `import_from_face_dna`, `import_from_template`, `import_from_identity`, `import_body_whole_rig` | `ImportErrorCode` |

The asset is made with `unreal.MetaHumanCharacter` and `unreal.MetaHumanCharacterFactoryNew` ([factory][py-fact] `doc`).

Important rules:

- "Direct property writes on the asset ... serialize immediately to the asset and are the right choice for headless or batch scripts that do not open the character in the editor." ([scripting guide][guide] `doc`) `eyes_settings` and `makeup_settings` can be written. `skin_settings` and `head_model_settings` are read-only on the asset, so use the commit calls for them ([MetaHumanCharacter][py-char] `doc`).
- `build_meta_human` needs the character opened for editing, or the build fails ([subsystem page][py-sub] `doc`).
- A new skin commit makes the textures again and drops the downloaded ones ([subsystem page][py-sub], [creating a character][create] `doc`).
- After rigging, the shape of face and body and the texture choice are locked. Hair and clothes can always change ([creating a character][create] `doc`).
- `remove_body_rig` does **not** exist in the Python page of 5.9 (`tested`). Epic support said in the forum that it was missing in 5.8.0 and planned for 5.8.2 ([forum][f-bodyrig] `web`). It does exist in C++, see section 8.
- A user reported that editing a rigged asset again from Python crashed Unreal 5.7 ([forum][f-bodyrig] `web`). Work on a fresh copy for every attempt.

### Body sliders

The names match the labels in the editor. The four global sliders are Masculine/Feminine, Muscularity, Fat and Height. The groups are Upper Torso, Lower Torso, Neck and Arms, Legs, and Hands ([body tool][body] `doc`). Read the real names and limits once on the PC and store them as a JSON file, because each entry carries `name`, `min_measurement` and `max_measurement` ([constraint struct][py-cons] `doc`). An entry with `is_active = False` is ignored ([scripting guide][guide] `doc`).

### Faces

The API has no named sliders for nose, jaw and so on. It has face points and one list of numbers. Epic recommends the numbers for "interpolating or blending between two known characters" and for "driving faces procedurally" ([scripting guide][guide] `doc`). Each preset is itself a MetaHuman Character asset ([presets][presets] `doc`). So a script can load two or three presets, mix their number lists with weights, and set the result on a new character. This gives many believable faces without touching a slider (`inference`). Random numbers without a mix can give broken faces, so stay between presets (`inference`).

### Skin, eyes, teeth, makeup

| Struct | Useful fields | Source |
|---|---|---|
| `MetaHumanCharacterSkinSettings` | `skin`, `freckles`, `accents`, `desired_texture_sources_resolutions`, `texture_material_overrides` | [page][py-skin] `doc` |
| `MetaHumanCharacterSkinProperties` | `u`, `v` (skin tone), `face_texture_index`, `body_texture_index`, `roughness` (0.85 to 1.15), palm, fingernail and toenail values, `show_top_underwear` | [page][py-skinp] `doc` |
| Freckles | density, strength, saturation, tone shift, mask `NONE`, `TYPE1`, `TYPE2`, `TYPE3` | [page][py-freck] `doc` |
| Accents | redness, saturation, lightness for scalp, forehead, nose, under eyes, cheeks, lips, chin, ears | [page][py-accent] `doc` |
| Eyes | left and right separately: iris pattern `IRIS001` to `IRIS009`, iris colours, limbal ring, pupil, cornea, sclera with veins | [page][py-eyes] `doc` |
| Teeth | length, spacing, overbite, worn down, receding gums, colour, plaque | [page][py-teeth] `doc` |
| Eyelashes | `NONE`, `SHORT_SPARSE`, `SHORT_FINE`, `SHORT_THIN`, `LONG_SLIGHT_CURL`, `LONG_CURL`, `LONG_THICK_CURL` | [page][py-lash] `doc` |
| Makeup | foundation, eyes, blush, lips | [page][py-makeup] `doc` |

`face_texture_index` and `body_texture_index` choose the skin sample, and with it age and wrinkles. The docs do not list which number looks how old. Render one picture per number once and keep the sheet as a reference (`inference`).

### Texture resolution

- The download size is set per group in `skin_settings.desired_texture_sources_resolutions`. The groups are `face_albedo`, `face_normal`, `face_cavity`, `face_animated_maps`, `body_albedo`, `body_normal`, `body_cavity` and `body_masks` ([struct][py-texres] `doc`).
- The values are `RequestTextureResolution.RES2K`, `RES4K` and `RES8K` ([enum][py-reqres] `doc`).
- Before the download the character has only small preview textures and cannot be built ([creating a character][create] `doc`).
- 8K sources can push memory above 32 GB while building ([skin page][skin] `doc`).

### Rig type

| Enum value | Meaning | Source |
|---|---|---|
| `MetaHumanRigType.JOINTS_ONLY` (0) | No blend shapes. Lower quality of movement, much smaller. | [enum][py-rigtype], [creating a character][create] `doc` |
| `MetaHumanRigType.JOINTS_AND_BLEND_SHAPES` (1) | Full rig. Better face movement, larger. | [enum][py-rigtype], [creating a character][create] `doc` |

Two pitfalls:

- The scripting guide writes `JOINTS_AND_BLENDSHAPES`, but the 5.9 API page has `JOINTS_AND_BLEND_SHAPES`. Use the name from the API page and catch an `AttributeError`.
- Without own parameters, `request_auto_rigging` makes the **small** rig (`JOINTS_ONLY`), shows progress messages and does **not** wait. `request_texture_sources` does not wait either. So a script must always pass `blocking = True` and the rig type ([subsystem page][py-sub] `doc`). With `blocking = True` the call comes back "only after the cloud operation completes or fails" ([scripting guide][guide] `doc`).

## 7. Draft script: one person from one job file

This is a draft. All names were checked against the 5.9 API pages by a small program, but it never ran in Unreal.

```python
# mh_make_person.py <job.json>      DRAFT, run with -ExecutePythonScript in the full editor
import json, sys, traceback
import unreal

job = json.load(open(sys.argv[1], encoding="utf-8"))
result = {"ok": False, "step": "start", "name": job["name"], "assets": []}
sub = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
lib = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
ch = None

def step(text):
    result["step"] = text
    unreal.log("MHJOB %s %s" % (job["name"], text))

try:
    step("create")
    folder, name = job["source_folder"], "MHC_" + job["name"]
    path = folder + "/" + name
    if lib.does_asset_exist(path):
        lib.delete_asset(path)                      # always start from a fresh, unrigged asset
    if job.get("preset"):                           # a preset is a MetaHuman Character asset, so copy it
        ch = lib.duplicate_asset(job["preset"], path)
    else:
        ch = tools.create_asset(name, folder, unreal.MetaHumanCharacter,
                                unreal.MetaHumanCharacterFactoryNew())
    if ch is None:
        raise RuntimeError("asset was not created")
    if not sub.try_add_object_to_edit(ch):
        raise RuntimeError("try_add_object_to_edit returned False")

    step("body")                                    # each value is 0..1 between the allowed limits
    by_name = {str(c.name).lower().replace(" ", "_"): c for c in sub.get_body_constraints(ch)}
    for key, part in job.get("body", {}).items():
        c = by_name[key]
        c.is_active = True
        c.target_measurement = c.min_measurement + part * (c.max_measurement - c.min_measurement)
    sub.set_body_constraints(ch, list(by_name.values()))
    sub.commit_body_state(ch)

    step("face")                                    # mix of presets: [["/path/PresetA", 0.6], ["/path/PresetB", 0.4]]
    mixed = None
    for preset_path, weight in job.get("face_mix", []):
        other = unreal.load_asset(preset_path)
        if not sub.try_add_object_to_edit(other):
            raise RuntimeError("cannot open preset " + preset_path)
        values = [weight * v for v in sub.get_face_model_coefficients(other)]
        mixed = values if mixed is None else [a + b for a, b in zip(mixed, values)]
        sub.remove_object_to_edit(other)
    if mixed:
        sub.set_face_model_coefficients(ch, mixed)
        sub.commit_face_state(ch)

    step("skin")                                    # commit the skin before the texture download
    size = getattr(unreal.RequestTextureResolution, job.get("texture_size", "RES4K"))
    skin = ch.skin_settings.copy()
    face = skin.skin
    face.u, face.v = job["skin_uv"]
    face.face_texture_index = job["face_texture_index"]
    face.body_texture_index = job["body_texture_index"]
    skin.skin = face
    wanted = unreal.MetaHumanCharacterTextureSourceResolutions()
    for field in ("face_albedo", "face_normal", "face_cavity", "face_animated_maps",
                  "body_albedo", "body_normal", "body_cavity", "body_masks"):
        wanted.set_editor_property(field, size)
    skin.desired_texture_sources_resolutions = wanted
    sub.commit_skin_settings(ch, skin)

    step("rig")                                     # cloud, needs the stored Epic login
    rig = unreal.MetaHumanCharacterAutoRiggingRequestParams()
    rig.blocking = True
    rig.report_progress = False
    rig.rig_type = (unreal.MetaHumanRigType.JOINTS_AND_BLEND_SHAPES if job.get("full_rig", True)
                    else unreal.MetaHumanRigType.JOINTS_ONLY)
    sub.request_auto_rigging(ch, rig)               # returns nothing, also when it fails

    step("textures")                                # cloud, uses the same login
    tex = unreal.MetaHumanCharacterTextureRequestParams()
    tex.blocking = True
    tex.report_progress = False
    sub.request_texture_sources(ch, tex)
    if not ch.get_editor_property("has_high_resolution_textures"):
        raise RuntimeError("textures missing, read LogMetaHumanCharacterEditor")

    step("wardrobe")                                # [["Hair", "/path/WI_Hair"], ["Outfits", "/path/WI_Suit"]]
    collection, filled = ch.internal_collection, set()
    look = collection.default_instance
    for slot, item_path in job.get("wardrobe", []):
        key = collection.try_add_item_from_wardrobe_item(slot, unreal.load_asset(item_path))
        if key is None:
            raise RuntimeError("slot %s refused %s" % (slot, item_path))
        if slot not in filled:                      # the first item replaces what the preset already wears
            look.set_single_slot_selection(slot, key)
            filled.add(slot)
        elif not look.try_add_slot_selection(unreal.MetaHumanPipelineSlotSelection(slot, key)):
            raise RuntimeError("slot %s takes only one item" % slot)

    step("can_build")
    if not sub.can_build_meta_human(ch, True):
        raise RuntimeError("can_build_meta_human is False: rig or textures are missing")

    step("build")
    b = unreal.MetaHumanCharacterEditorBuildParameters()
    b.pipeline_type = unreal.MetaHumanDefaultPipelineType.OPTIMIZED
    b.pipeline_quality = getattr(unreal.MetaHumanQualityLevel, job.get("quality", "HIGH"))
    b.absolute_build_path = job["build_folder"]     # for example /Game/MetaHumans
    b.name_override = job["name"]
    sub.build_meta_human(ch, b)                     # returns nothing

    step("verify")
    target = job["build_folder"] + "/" + job["name"]
    found = [str(a) for a in lib.list_assets(target, recursive=True)]
    if not any("/BP_" in a for a in found) or not any("/SKM_" in a for a in found):
        raise RuntimeError("no Blueprint or no skeletal mesh below " + target)
    lib.save_loaded_asset(ch, only_if_is_dirty=False)
    lib.save_directory(job["build_folder"], only_if_is_dirty=True, recursive=True)
    result.update(ok=True, assets=found)
except Exception:
    result["error"] = traceback.format_exc()
    unreal.log_error(result["error"])
finally:
    if ch is not None:
        sub.remove_object_to_edit(ch)
    json.dump(result, open(job["result_file"], "w", encoding="utf-8"), indent=1)
```

Three things to test first on the PC: the real slot names (`collection.get_slot_names()` returns them), that the result really lands in `<build_folder>/<name>`, and whether the preset copy is already rigged. A rigged copy cannot change its face or body ([creating a character][create] `doc`).

## 8. A small C++ helper closes the gaps in Python

The C++ class [UMetaHumanCharacterEditorSubsystem][cpp-sub] has functions that the Python page does not have (`doc`, 5.9 for both pages, compared by me):

| C++ function | Why it helps |
|---|---|
| `EMetaHumanCharacterRigState GetRiggingState(InCharacter) const` | A true answer after rigging: `Unrigged`, `RigPending`, `Rigged` ([enum][cpp-rig] `doc`) |
| `bool IsAutoRiggingFace(InCharacter) const` | Shows a request that is still running |
| `bool IsRequestingHighResolutionTextures(InCharacter) const` | The same for textures |
| `void RemoveBodyRig(InCharacter)` | Makes the asset editable again, together with `RemoveFaceRig` |
| `bool RemoveTexturesAndRigs(InCharacter)` | Turns a finished person into a small preset |
| `void SetMetaHumanBodyType(InCharacter, EMetaHumanBodyType, EBodyMeshUpdateMode)` | Chooses one of the fixed bodies |

The asset class [UMetaHumanCharacter][cpp-char] also has `HasFaceDNA()`, `HasBodyDNA()`, `HasHighResolutionTextures()`, `NeedsToDownloadTextureSources()` and `IsCharacterValid()` (`doc`).

A function library in the project's **editor** module can pass them to Python:

```cpp
// MHScriptHelpers.h    DRAFT, not compiled
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MHScriptHelpers.generated.h"

class UMetaHumanCharacter;

UCLASS()
class UMHScriptHelpers : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    /** 0 = not rigged, 1 = waiting, 2 = rigged, -1 = no character */
    UFUNCTION(BlueprintCallable, Category = "MetaHuman")
    static int32 GetRigState(UMetaHumanCharacter* Character);

    UFUNCTION(BlueprintCallable, Category = "MetaHuman")
    static bool RemoveAllRigs(UMetaHumanCharacter* Character);
};
```

```cpp
// MHScriptHelpers.cpp    DRAFT, not compiled
#include "MHScriptHelpers.h"
#include "Editor.h"
#include "MetaHumanCharacter.h"
#include "MetaHumanCharacterEditorSubsystem.h"

int32 UMHScriptHelpers::GetRigState(UMetaHumanCharacter* Character)
{
    auto* Sub = GEditor ? GEditor->GetEditorSubsystem<UMetaHumanCharacterEditorSubsystem>() : nullptr;
    return (Sub && Character) ? static_cast<int32>(Sub->GetRiggingState(Character)) : -1;
}

bool UMHScriptHelpers::RemoveAllRigs(UMetaHumanCharacter* Character)
{
    auto* Sub = GEditor ? GEditor->GetEditorSubsystem<UMetaHumanCharacterEditorSubsystem>() : nullptr;
    if (!Sub || !Character) { return false; }
    Sub->RemoveFaceRig(Character);
    Sub->RemoveBodyRig(Character);
    return true;
}
```

In the editor module's `Build.cs` add `"UnrealEd"`, `"MetaHumanCharacter"` and `"MetaHumanCharacterEditor"`, and list the plugin `MetaHumanCharacter` in the `.uproject` file. The docs do not show whether every function is exported for other modules. A linker error `LNK2019` would mean that it is not, and then only the Python route is left (open point).

The build parameters exist in C++ as `FMetaHumanCharacterEditorBuildParameters` with one extra field, `PipelineOverride`, for an own pipeline class ([struct][cpp-build] `doc`).

## 9. Hair, clothes and the wardrobe

- The character has an own collection, `internal_collection`. Things are put into named slots ([scripting guide][guide] `doc`).
- The guide names the slots `Hair` and `Outfits`. The page about folders lists Hair, Eyebrows, Eyelashes, Mustaches, Beards and Peachfuzz for groom bindings, Top Garment for outfits, and SkeletalMesh for fixed meshes ([hair and clothing][hc] `doc`). Ask `get_slot_names()` for the real list.
- A slot for hair takes one item. Clothing slots can take several ([hair and clothing][hc] `doc`).
- `set_single_slot_selection(slot_name, item_key)` replaces what is in the slot. `try_add_slot_selection(selection)` adds one more item and returns `False` when the slot takes only one ([MetaHumanInstance][py-inst] `doc`). A copy of a preset can already wear hair or clothes, so use the first call for the first item (`inference`).
- Both calls work on the character's own collection. For a separate Collection asset they refuse, and the session handle of section 16 is needed ([MetaHumanInstance][py-inst] `doc`).
- Item settings, for example hair `Melanin` or a shirt colour, are read with `get_instance_parameters(item_path)`. The list is empty until `assemble_for_preview` has run ([scripting guide][guide] `doc`).
- Changes that must survive a new build of the pipeline go through `get_preview_collection` and `on_edit_preview_collection` ([scripting guide][guide] `doc`).

```python
sub.assemble_for_preview(ch)                         # fills the parameter list
item = unreal.MetaHumanPaletteItemPath(key)          # key from try_add_item_from_wardrobe_item
for p in ch.internal_collection.default_instance.get_instance_parameters(item):
    unreal.log("%s %s" % (p.name, p.type))
    if str(p.name) == "Melanin":
        p.set_float(0.8)
```

Hair settings that exist: Dye Color, Melanin, Redness, Roughness, Whiteness, Lightness, Ombre with shift, contrast and intensity, Highlights with balance, intensity and four variations ([hair overrides][ho] `doc`).

Own clothes:

| Kind | Asset | Fits all bodies? | Moves with physics? | Source |
|---|---|---|---|---|
| Outfit asset | `ChaosOutfitAsset`, made from one or more Chaos Cloth Assets | Yes, it is resized for each body | Yes, when it has a simulation mesh | [outfit asset][outfit], [clothing guide][cloth1] `doc` |
| Fixed mesh | `SkeletalMesh` | No, it fits the body it was made for | Only through its own Animation Blueprint | [wardrobe items][wi] `doc` |

- The wardrobe starts with "grooms and an outfit", so with one outfit ([hair and clothing][hc] `doc`). The guide for old characters also says that the new Creator does not bring the variety of outfits that the web version had ([migration guide][migr] `doc`). A game with many people therefore needs clothes from Fab or its own models. This is the largest piece of missing content.
- An outfit can have several source bodies of different size. The docs recommend 1000 to 2500 points for the resize step, default 1500 ([outfit asset][outfit] `doc`).
- Skin below clothes is removed with a **Body Hidden Face Map**: white stays, black is removed ([test and configure][outfit2] `doc`). Without it, skin shows through when the body bends (`inference`).
- Names used by Epic: `MHC_` character, `CA_` cloth asset, `OA_` outfit asset, `WI_` wardrobe item ([creating a character][create], [outfit from FBX][outfit3], [outfit asset][outfit], [folder rules for Fab][fabfmt] `doc`). The default folder for outfits is `/Game/Outfits` ([asset setup][pset] `doc`).
- Own hair needs an Alembic file with the attributes `groom_width`, `groom_rootuv`, `groom_group_id`, `groom_id` and `groom_guides`, then a groom asset, a groom binding and a wardrobe item. For the MetaHuman Creator the binding must have `SKM_MH_Groom_Head` as source **and** as target mesh ([groom kit][groomkit] `doc`).
- The wardrobe item class is [MetaHumanWardrobeItem][py-wi] with `principal_asset` and `set_pipeline_from_class(pipeline_class)`, made with `MetaHumanWardrobeItemFactory` (`doc`).

## 10. Assembly: pipelines, quality levels and files

`MetaHumanCharacterEditorBuildParameters` ([page][py-build] `doc`):

| Field | Values |
|---|---|
| `pipeline_type` | `MetaHumanDefaultPipelineType.CINEMATIC` (0), `OPTIMIZED` (1), `UEFN` (2) |
| `pipeline_quality` | `MetaHumanQualityLevel.LOW` (0), `MEDIUM` (1), `HIGH` (2), `CINEMATIC` (3) |
| `absolute_build_path` | target folder, for example `/Game/MetaHumans` |
| `name_override` | "used instead of the character name for the final unpacking folder". Set it, or the folder gets the name of the asset with its `MHC_` prefix. |
| `common_folder_path` | folder for the shared files |
| `animation_system_name` | normal Animation Blueprint, or the experimental new framework |
| `enable_wardrobe_item_validation` | off by default in the struct |

`CINEMATIC` quality on the optimized pipeline is "silently treated as HIGH". The cinematic pipeline ignores the quality field ([scripting guide][guide] `doc`).

| | UE Cine | UE Optimized High | Medium | Low |
|---|---|---|---|---|
| Epic's purpose | films, close-ups | close-ups in a game, wrinkles visible | 3 or 4 people at a normal distance | far crowds |
| Average size | 1 to 2 GB | under 100 MB | under 100 MB | under 100 MB |
| Largest texture | up to 8K | 2K | 2K or less | 2K or less |
| Hair | strands on LOD 0 | strands possible | cards | cards only |
| Correctives for body shape | yes | yes | reduced by LOD | none |
| Physics for soft parts | yes | yes | reduced by LOD | none |

Sources: [assembly][asm], [materials and textures][mat], [assets overview][assets] `doc`. The hair cell for Medium comes from the known issue about "Card Grooms on Medium UE Optimized Quality" ([known issues][known] `doc`). The two "reduced by LOD" cells follow from the sentence that the optimized characters switch correctives by LOD (`inference`).

- The result is `/Game/MetaHumans/<Name>/BP_<Name>` with the folders Face, Body, Clothing and Grooms, the meshes `SKM_<Name>_FaceMesh` and `SKM_<Name>_BodyMesh`, and a shared folder `Common` with the skeletons ([assets overview][assets] `doc`).
- Material baking is on by default. An unbaked character keeps all settings but has a "significant runtime GPU cost" ([unbaked assembly][unbaked] `doc`).
- Texture sizes can be set for each output texture. Animated wrinkle maps are not in that list, because they are not baked. Their size comes from the texture download ([assembly][asm] `doc`).
- With **Scalable Normals** a character has 3 own maps of 1K, one scatter map of 512, and 7 maps of 512 that all people share. Epic gives 10 MB on disk (3 MB of its own, 7 MB shared) instead of 60 MB for the Cine assembly with 4K maps ([scalable normals][scal] `doc`). This is a good saving for a game with many people.
- Virtual textures make assets with the ending `_VT`. The setting is ignored when the project has virtual textures off or allows static lighting (`r.AllowStaticLighting`) ([virtual textures][vt], [settings class][py-set] `doc`).
- Since 5.6 the characters stand on zero height. Older ones were 2 cm higher, so shoes can sink into the ground ([offset page][offset] `doc`).
- Assets made in 5.9 open only in 5.9 or later. Characters from older versions should be assembled again ([upgrade page][up59] `doc`).
- Since 5.8 the rig data of a mesh is a separate asset of the type DNA (`UDNA`). A clean-up script must not delete it. The packaged game starts the rig about 50 times faster than before. Characters made in 5.9 need no conversion ([DNA page][dna] `doc`, the clean-up rule is my conclusion).

### Finer control over a build

The build pipeline has more settings than the build parameters: how many levels of detail stay (`lod_properties`), the largest size per texture (`max_texture_resolutions`), `bake_materials`, `scalable_normals`, `optimize_bone_counts`, and `hair_properties` ([MetaHumanDefaultEditorPipelineBase][py-edpipe] `doc`). The asset keeps one pipeline object per class in `pipelines_per_class` "to track pipeline properties" ([MetaHumanCharacter][py-char] `doc`). Changing that object from Python before the build should work, but no page shows it (`inference`, open point). Material and texture switches in the editor are hidden until **Enable Experimental Workflows** is on in the Project Settings ([assembly][asm] `doc`).

## 11. Polygons, bones and textures per level of detail

All numbers come from the page [platforms and levels of detail][lod] (`doc`). Epic calls them a guide, not a promise for each character.

| Level of detail | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| Head vertices | 24,000 | 12,000 | 6,000 | 2,500 | 1,300 | 560 | 270 | 130 |
| Blend shapes | 669 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Head joints | 713 | 529 | 397 | 283 | 84 | 70 | 41 | 26 |
| Head skin influences | 12 | 12 | 12 | 8 | 8 | 8 | 4 | 4 |
| Animated wrinkle maps | yes | yes | no | no | no | no | no | no |
| Body vertices | 30,500 | 7,600 | 3,350 | 1,507 | - | - | - | - |
| Body correctives | yes | yes | no | no | - | - | - | - |
| Body skin influences | 8 | 8 | 8 | 4 | - | - | - | - |
| Hair strands | 50,000 | 25,000 | - | - | - | - | - | - |
| Hair card vertices | 30,000 | 15,000 | 10,000 | 3,000 | 1,500 | - | - | - |
| Hair mesh vertices | - | - | - | - | - | 500 | 250 | 100 |
| Beard strands | 10,000 | 5,000 | - | - | - | - | - | - |
| Beard card vertices | 15,000 | 7,000 | 3,000 | 1,000 | 500 | - | - | - |
| Physics | yes | yes | yes | no | no | no | no | no |

On a PC at Epic or Cinematic quality the best level is 0, with ray tracing, strands and cards, and textures up to 8192. At Medium and lower quality there is no ray tracing ([same page][lod] `doc`).

Skin material by level: LOD 1 has no micro detail normals (pores), from LOD 2 on the wrinkle maps are off, LOD 3 has a baked normal map, and from LOD 4 on the skin is a simple lit material. The material quality of the player's settings counts too: with Medium and Low there is no light inside the skin (subsurface scattering) and no animated wrinkle map ([materials and textures][mat] `doc`).

Fixed sizes of baked maps: normal for the far levels 256, scatter 512, animated colour 512, animated normal 1K ([materials and textures][mat] `doc`).

The Blueprint has a **LODSync** component. It keeps all parts on the same level: Num LODs 8, Forced LOD -1, Min LOD 0. A minimum of 1 switches some animation features off and uses cards for hair ([level of detail guide][lodctl], [LODSync][lodsync] `doc`). Epic warns that a Forced LOD of 0 or 1 for a crowd costs much speed ([level of detail guide][lodctl] `doc`).

The **MetaHuman** component decides which animation parts run on which level: Enable Body Correctives, Facial Animation LOD Threshold, Enable Neck Correctives with its threshold, the neck control rig, and rigid bodies. A threshold is the **last** level where the part still runs: 2 means levels 0, 1 and 2. A value of -1 means that it always runs. Epic says that the neck correctives take "a significant hit" for a small visible gain, so switch them off for everybody except the player and close-ups ([MetaHuman component][mhcomp] `doc`).

For a street with many people, force the level by distance with LODSync, and let only the people near the camera run face animation (`inference`).

## 12. Hair: strands or cards

- Strands look best and need Shader Model 6. The assembled character uses strands on the near levels, cards after that and a simple mesh at the end ([hardware page][hw], [assets overview][assets] `doc`).
- One hairstyle with strands has up to 50,000 strands per person, with cards up to 30,000 vertices ([levels of detail][lod] `doc`).
- Console variables for hair and skin, all from the [settings page][req] (`doc`):

| Variable | Epic's value | Effect | Use it in this project? (`inference`) |
|---|---|---|---|
| `r.HairStrands.SkyAO` | 0 | no sky shadow of hair on the face, saves graphics time | yes, if a picture test shows no difference |
| `r.HairStrands.Visibility.MSAA.SamplePerPixel` | 2 | samples per pixel, more is better and slower | keep the default first, then measure |
| `r.HairStrands.UseCardsInsteadOfStrands` | 1 | all hair uses cards or meshes. **Hair without cards is not drawn at all.** | only as a low quality option |
| `r.HairStrands.MinLOD` | 3 | **the cook removes the strand levels from the packaged game** | no, the player would lose the strand hair |
| `r.SSS.HalfRes` | 1 | light inside the skin in half resolution | low and medium quality |
| `r.SSS.Burley.Quality` | 0 | simpler light inside the skin | low quality |
| `r.HairStrands.Voxelization.Raymarching.SteppingScale` (also `.Shadow` and `.RayTracing`) | 1 | finer hair shadows, more time and memory | cutscenes on a strong card |
| `r.HairStrands.Voxelization.Virtual.VoxelWorldSize`, `...VoxelPageCountPerDim` | 0.1 and 4 | finer hair shadows | cutscenes on a strong card |

- Rule for the project (`inference`): the player and the people in a conversation keep strands. Everybody else uses cards. In a crowd the pipeline turns hair into meshes made of cards anyway.
- Card hair can be made from strands with the Hair Card Generator in Dataflow. It is **Experimental** ([hair cards][cards] `doc`).

## 13. Log lines and checks

The calls return nothing, so the runner should search the log. The lines below were posted by users of 5.6 to 5.8 (`web`, [5.7 log][f-log57], [5.6 log][f-log56], [login thread][f-login], [consent thread][f-eula]). The wording in 5.9 can differ.

| Text in the log | Meaning | What the runner should do |
|---|---|---|
| `LogEOSAuth: UserAuthGenerated: Login complete: EOS_Success` | Signed in | go on |
| `LogMetaHumanAuth: Display: User name is` | Signed in. The line contains the account name, so remove it before a log leaves the PC. | go on |
| `EOS_Auth_InvalidRefreshToken`, `LaunchAccountPortalWithPlatformBrowser`, `authorization_pending` | The stored login is gone and a browser waits for a person | stop the job, tell the user to do step 4 of section 3 |
| `Auto-Rigging of Face failed with code 'Eula Not Accepted'` | Consent page not accepted | stop, tell the user |
| `Auto-Rigging of Face failed with code 'Server Error'` | Cloud trouble | wait and try again |
| `User not logged in, please autorig before downloading source face textures` | Wrong order or no login | rig first |
| `Download of source face textures failed with code 'Server Error'` | Cloud trouble | wait and try again |
| `HTTP request timed out after 300.00 seconds` with `/v1/autorigs/` | The rig took too long | try again |

Checks after each job:

1. `can_build_meta_human(ch, True)` is `True` before the build ([subsystem page][py-sub] `doc`).
2. `has_high_resolution_textures` is `True` ([MetaHumanCharacter][py-char] `doc`).
3. The target folder has one `BP_` asset and at least two `SKM_` assets.
4. A test map loads the Blueprint, a camera takes a picture of face and full body, and the picture is not black or grey. This finds missing textures that no log line reports (`inference`).

## 14. Wrinkles, sweat, wet skin, dirt and wounds

| Wish | What 5.9 offers | Source |
|---|---|---|
| Wrinkles and age | Yes. The texture index of face and body, and animated wrinkle maps on LOD 0 and 1. | [skin page][skin], [levels of detail][lod] `doc` |
| Freckles, red skin, makeup | Yes, see section 6. | `doc` |
| Tattoos | Not built in for the normal character. Epic names tattoos as an example for an own slot with an own item pipeline in C++ (`UMetaHumanItemPipeline` with `BuildItem()` and `AssembleItem()`). | [collections][coll] `doc` |
| Sweat, wet skin, rain, dirt, blood, wounds | **Nothing.** I searched all 202 saved MetaHuman pages for these words and found no feature. | `tested` |

Ways to add them, simplest first. The facts with a source are documented. The rest is `inference` or `memory`.

1. **Wet skin over the whole body: use the values that the finished material already has.** The assembled skin materials (`MI_Face_Skin_Baked_LOD0` and so on, and `MI_Body_Baked`) "provide parameters that enable you to make global adjustments to BaseColor, Specular, Roughness, Scatter and Normal values" ([materials and textures][mat] `doc`). The game makes a dynamic copy of the material and lowers the roughness for sweat or rain (`inference`). The page does not list the parameter names, so print them once on the PC with `unreal.MaterialEditingLibrary.get_scalar_parameter_names(material)`.
2. **Drops, dirt, blood: an overlay material** on the skeletal mesh component. It is one see-through layer on top of the finished skin with masks that the game controls with a few numbers. It needs no change to the MetaHuman files, so it survives a new assembly. The property is `overlay_material` in Python and `OverlayMaterial` in C++, set with `set_overlay_material(new_overlay_material)`. Epic describes it as "Translucent material to blend on top of this mesh. Mesh will be rendered twice", so it costs a second draw of the mesh. `overlay_material_max_draw_distance` limits that to near people ([MeshComponent][py-meshcomp] `doc`).
3. **Wounds that stay where the hit was:** a mask texture per person that the game paints at run time and that the overlay material reads. The engine function for the painting exists: `UKismetRenderingLibrary::DrawMaterialToRenderTarget` ([class page][cpp-krl] `doc`). The whole technique with a MetaHuman is `memory` (unconfirmed: test on the PC first).
4. **Wet clothes and hair:** lower roughness and a darker colour in the clothing material, driven by the same number as the rain (`memory`, unconfirmed: test on the PC first).
5. **Own skin material before assembly (material override).** There are two cases ([material overrides][matov] `doc`):
   - A child instance of the MetaHuman base material is baked and gives normal optimized materials. A child instance can only change what the parent offers as a parameter ("To make Material attributes editable in a Material instance, you must designate certain attributes as parameters", [material instances][matinst] `doc`), so it cannot add wounds.
   - A completely own material is put on the character, but then "the texture and material baking workflow does not execute during assembly". It can do everything, and it costs the most graphics time.

## 15. How body and clothes move

- The body mesh drives everything. The face, the outfit and other parts copy its pose. Correctives keep the shape of shoulders, elbows and hips when the joints bend ([assets overview][assets], [MetaHuman component][mhcomp] `doc`).
- Soft parts move with a small physics solver (RBAN) on LOD 0 to 2. The Low quality has none ([levels of detail][lod], [assembly][asm] `doc`).
- Outfit assets are Chaos cloth. They move with physics only when the source has a simulation mesh. Without one, the cloth just follows the skin ([outfit asset][outfit], [clothing guide][cloth1] `doc`).
- MetaHuman expects four levels of detail (0 to 3) for an outfit. Epic's tutorial makes them with 50, 30 and 10 percent of the triangles ([outfit from FBX][outfit3] `doc`).
- A tight shirt does not need cloth physics. A coat, a skirt, a scarf or a loose jacket does (`inference`).

## 16. Crowds of many different people

Status: MetaHuman Crowds, Collections and Instances are **Experimental** ([crowds][crowd], [collections][coll] `doc`). Epic speaks of "tens to thousands" of characters ([5.8 notes][rn58mh] `olddoc`).

How it works ([getting started][crowd1], [create crowds][crowd2] `doc`):

1. A **MetaHuman Collection** uses the Crowd pipeline (`BP_CrowdPipeline`). Its slots take these assets: Head and Body take a `MetaHumanCharacter`. Hair, Eyebrows, Beard and Mustache take a `GroomBindingAsset`. Top Garment, Bottom Garment and Shoes take a `ChaosOutfitAsset` or a `SkeletalMesh`.
2. The build makes special light assets. Hair becomes meshes made of cards. There is no hair physics and no body corrective for far people.
3. A **MetaHuman Instance** is one look: a choice per slot, plus colours.
4. **Mass** places and moves the people. Near people are full actors. Far people are copies of an instanced skinned mesh with animation that was baked for the graphics card.
5. The change between both kinds depends on the distance and on a highest number per level. Epic's example is 10 full actors and hundreds of instanced people.
6. The page also speaks of "platform spawn count limits" on the overview page. That table is **not** on the 5.9 overview page (`tested`). The project must measure its own limits.

With 4 heads, 6 hairstyles, 5 tops, 4 trousers and 3 shoes there are already 1,440 looks before any colour change (own calculation: 4 x 6 x 5 x 4 x 3).

### Calls for the Collection (new in 5.9)

Since 5.9 a script edits a Collection only through a session. Direct changes on the asset are refused ([5.9 notes][rn59mh], [MetaHumanCollectionEditingSubsystem][py-coled] `doc`).

| Call | Note | Source |
|---|---|---|
| `open_collection_session(collection, client_label)` | The label must not be empty or start with `<`. | [page][py-coled] `doc` |
| `set_pipeline_from_class(pipeline_class)` | on the handle | [page][py-colh] `doc` |
| `get_staged_pipeline()` | its `editor_pipeline` is a `MetaHumanCrowdEditorPipeline` | [page][py-colh], [crowd pipeline][py-crowdp] `doc` |
| `add_principal_asset(slot_name, SoftObjectPath)` | adds a head, a hair, a shirt | [page][py-colh] `doc` |
| `create_target_skeleton_from_template(package_path, asset_name='')` | A Crowd Collection "can't be built until Target Skeleton is set". | [page][py-crowded] `doc` |
| `add_compatible_skeletons_from_collection(collection)` | call it after the heads and bodies were added | [page][py-crowded] `doc` |
| `build_preview()` | can take minutes, fills the parameter list | [page][py-colh] `doc` |
| `apply_changes()` | Builds the final assets and waits. It returns a bool and closes every handle. | [page][py-colh] `doc` |

```python
# mh_make_crowd.py    DRAFT, never run
import random
import unreal

LABEL = "crowd-build-script"
tools = unreal.AssetToolsHelpers.get_asset_tools()
editing = unreal.get_editor_subsystem(unreal.MetaHumanCollectionEditingSubsystem)

def build_collection(folder, name, pipeline_class, parts):
    """parts = {"Head": ["/Game/People/MHC_A.MHC_A", ...], "Top Garment": [...], ...}  full object paths"""
    col = tools.create_asset(name, folder, unreal.MetaHumanCollection, unreal.MetaHumanCollectionFactory())
    h = editing.open_collection_session(col, LABEL)
    h.set_pipeline_from_class(pipeline_class)
    for slot, paths in parts.items():
        for p in paths:
            if h.add_principal_asset(slot, unreal.SoftObjectPath(p)).is_null():
                raise RuntimeError("slot %s refused %s" % (slot, p))
    pipe = h.get_staged_pipeline().get_editor_property("editor_pipeline")
    if pipe.create_target_skeleton_from_template(folder, name + "_Skeleton") is None:
        raise RuntimeError("target skeleton was not created")
    if not pipe.add_compatible_skeletons_from_collection(h.get_staged_collection()):
        raise RuntimeError("skeletons are not compatible")
    pipe.set_editor_property("enable_nanite_on_instanced_meshes", True)
    if not h.apply_changes():                         # waits for the full build, then the handle is closed
        raise RuntimeError("apply_changes failed, read the log")
    unreal.EditorAssetLibrary.save_directory(folder, only_if_is_dirty=True, recursive=True)
    return col

# The docs do not give the folder of BP_CrowdPipeline. Search its name with the Asset Registry first, then:
# pipeline_class = unreal.EditorAssetLibrary.load_blueprint_class("/found/folder/BP_CrowdPipeline")

def make_instances(col, folder, count, seed):
    rng = random.Random(seed)                         # the same seed gives the same people again
    order = {"Body": 0, "Head": 1}                    # the body decides which heads fit, so it comes first
    slots = sorted((str(s) for s in col.get_slot_names()), key=lambda s: order.get(s, 2))
    made = []
    for i in range(count):
        factory = unreal.MetaHumanInstanceFactory()
        factory.set_editor_property("collection", col)
        inst = tools.create_asset("MHI_%04d" % i, folder, unreal.MetaHumanInstance, factory)
        h = editing.open_instance_session(inst, LABEL)
        for slot in slots:
            keys = list(h.get_staged_instance().get_allowed_item_keys_for_slot(slot))
            if keys and not h.set_slot_selection(unreal.MetaHumanPipelineSlotSelection(slot, rng.choice(keys))):
                raise RuntimeError("instance %d: slot %s failed" % (i, slot))
        if not h.apply_changes():
            raise RuntimeError("instance %d failed" % i)
        made.append(inst)
    return made
```

Rules behind this draft (`doc`):

- "In a Crowd Collection the Body determines which Heads are compatible, so select those items first", and ask `get_allowed_item_keys_for_slot` for the rest ([MetaHumanInstance][py-inst]).
- Open the handle again at the start of every script run and do not keep it. It closes after a successful `apply_changes`, and also when Unreal cleans its memory while nothing is waiting ([handle][py-hbase]).
- `apply_changes` refuses while another client, for example a person in the editor, has open changes ([page][py-colh]). So close the Collection in the editor before a job starts.
- `unpack_collection(collection)` writes the built assets into their own files ([page][py-coled]).

### Placing the crowd

- Make a **Mass Entity Config** with the trait **MetaHuman Crowd Visualization** ([trait][py-trait] `doc`). Its main fields are `character_instances`, `high_res_template_actor`, `low_res_template_actor`, `lod_params`, `params`, `anim_blend_time`, `max_blend_tracks` and `steady_state_tracks_per_sequence`. Add the trait **CrowdMember** for walking.
- The full actor for near people must implement the interface `MetaHumanCharacterActorInterface`. For actors that Mass drives, add `MetahumanMassCrowdActorBlueprintInterface`, through which Mass sends animations and the walking path ([create crowds][crowd2], [first interface][py-if1], [second interface][py-if2] `doc`; the small h in `Metahuman` is right). The Fab sample has a finished example Blueprint.
- Put a **MetaHumanMassSpawner** into the map ([spawner][py-spawn] `doc`), with `entity_types`, `count` and `spawn_data_generators`. `auto_spawn_on_begin_play` is **off** in the default, so switch it on or start it from code. The value **Spawning Count Scale** (`spawning_count_scale`) multiplies the number of people. It does not follow the player's quality setting by itself: "Set this from a scalability CVar or Blueprint logic" ([create crowds][crowd2] `doc`).
- If the people should walk, the map needs a NavMesh Bounds Volume ([create crowds][crowd2] `doc`).
- For looks made by the game at run time, write a child of `MetaHumanCrowdAppearanceProvider` ([page][py-appear] `doc`). "MetaHuman Instances can be assembled at runtime in cooked builds", and clothes and hair can be swapped then ([instances][inst] `doc`). Each Instance has `should_cook_as_assembled` with `PIPELINE_DEFAULT`, `YES` or `NO`. It decides whether the finished look is already stored in the packaged game ([MetaHumanInstance][py-inst] `doc`). The build of the Collection itself runs only in the editor ([collections][coll] `doc`).
- To measure, call `MetaHumanCrowdStatsLibrary.gather_meta_human_crowd_stats(world)`. It returns the numbers of entities, visible people, actors and instanced meshes ([page][py-stats] `doc`).

### The sample

- Fab has the free **MetaHuman Crowd Sample**: a plugin named `MetaHumanCrowdContent` with the map `MAP_Plaza` ([Fab][fab-crowd], [sample tutorial][crowd3] `web` and `doc`). A tester said that it supports only 5.8 ([write-up][arcnel] `web`). That is out of date: Fab's data has a build `MetaHumanCrowdSample_5.9` for engine 5.9 with the status ready ([Fab listing data][fab-crowd-api] `tested`).
- A user made this work in an own map ([forum guide][f-crowd] `web`): green NavMesh, a Nav Modifier Volume with the area class `Crowd_NavAreaSpawn`, target actors `BP_SO_NavTarget` with the tag `PlazaSpawnpoints`, a `BP_CrowdSpawner` with a count above 0 and the config `DA_MHMassCrowdConfig_Plaza`, and the game mode `GM_MHCrowd`. "A green NavMesh alone is NOT enough."
- Several users could not make people walk between two far targets. One of them says that a zone graph works better ([forum guide][f-crowd] `web`).
- Speed seen by testers: 1,000 people at 50 to 60 frames per second inside the editor ([test][gaku] `web`), and 1,000 people on a gaming laptop ([write-up][arcnel] `web`).
- The cost is mostly the processor, not the graphics card. A user measured 300 people as normal actors: 91 frames per second without animated curves in the material and 64 with them. Epic's answer: switch on **Enable Material Parameter Caching** on the face mesh in own Blueprints. It is already on in MetaHuman Blueprints ([5.8 thread][f-58] `web`).

### Fallback without the experimental plugin

Assemble 12 to 20 people as `UE Optimized`, quality `LOW` or `MEDIUM`, use the project's own spawner with a pool of actors, limit the number, and force the level of detail by distance. This uses only the Character asset and normal actors (`inference`).

## 17. Nanite and Mutable

**Nanite**

- Nanite works for skeletal meshes in 5.9, but "Deformation with Morph Targets is not supported with Nanite" ([Nanite page][nanite], [Nanite content page][nanite2] `doc`). The full face rig uses 669 blend shapes, which are morph targets. A face with the full rig therefore cannot use Nanite without losing them (`inference`).
- Epic's developer wrote in August 2026: "We can't enable Nanite on the face mesh by default because it doesn't support translucency, and some sections (e.g. the eye shell) have translucent materials on." ([5.8 thread][f-58] `web`)
- The Crowd pipeline has the switch `enable_nanite_on_instanced_meshes` for the far people ([page][py-crowded] `doc`). This is the right place for Nanite.
- One MetaHuman page still says that Nanite does not support skeletal meshes ([settings page][req] `doc`). That sentence is old.

**Mutable**

- Mutable left Beta in 5.9 and got scripting for Python (`CustomizableObjectScriptingSubsystem`). The plugin `MutablePopulation` was removed ([UE 5.9 notes][rn59] `doc`).
- No MetaHuman page mentions Mutable (`tested`, search over all saved pages). Epic's own way to many different people is the Collection.
- Use Mutable only if the player needs a deep clothes and body editor that the Collection cannot offer. The docs of its scripting class say that baking is not available in a commandlet ([page][py-mut] `doc`).

## 18. Animation interfaces

- The body skeleton is `metahuman_base_skel`. The face skeleton is `Face_Archetype_Skeleton`, in `/Game/MetaHumans/Common/Face/` after the first assembly ([assets overview][assets], [known issues][known] `doc`).
- The **Body** component plays the animation. Face and clothes follow it ([assets overview][assets] `doc`).
- Epic ships the retargeter `RTG_MH_IKRig` and the IK rig `IK_MH_IKRig`. The docs write the folder as `/Engine/Plugins/MetaHumanCreator/Animation/Retargeting/` ([assets overview][assets], also named in [retarget page][rt-creator] and [runtime retargeting][rt] `doc`). The real plugin folder has another name (section 2), so search the two asset names.
- Any animation for another skeleton can drive a MetaHuman at run time. The target's Animation Blueprint has the node **Retarget Pose From Mesh** with a retargeter asset ([runtime retargeting][rt] `doc`).
- The **Game Animation Sample** is Epic's free example for Motion Matching. It has a character for all MetaHuman body types. The page writes its name as `CPB_Sandbox_MetaHuman_Bodies` ([sample page][gas] `doc`).
- To add an own MetaHuman to the sample: duplicate `CBP_SandboxCharacter_Metahuman_Kellan` in `Content/Blueprints/RetargetedCharacters`, replace its Body (with all children) and its LODSync by those of the own MetaHuman, attach Body below Mesh, set the Anim Class of Body to `ABP_GenericRetarget`, and add the component tag `RTG_UEFN_to_Metahuman_nrw` ([MetaHuman in the sample][gas-mh] `doc`). The map variable `IKRetargeter_Map` in `ABP_GenericRetarget` connects the tag with the retargeter asset ([sample page][gas] `doc`).
- There is a 5.9 version of the sample. Fab's data has `GameAnimationSample_5.9` for engine 5.9, for Windows and Mac, as a complete project, published on 10 December 2026. The listing is marked as not usable with AI (NoAI) ([Fab listing data][fab-gasp-api] `tested`).
- The new Unreal Animation Framework is Experimental, and so is the MetaHuman face rig on it ([5.9 notes][rn59mh] `doc`). With both UAF and Anim Mixer on, the editor crashes in the second pass of body processing ([known issues][known] `doc`). Do not enable them in the first version of the game.

**Suggested set-up** (`inference`): one Animation Blueprint with Motion Matching runs on the UEFN mannequin or directly on `metahuman_base_skel`. All people share it. Retarget the clips once offline to the MetaHuman skeleton, so that no retarget node runs for each person in a crowd.

## 19. Speech from sound files only

- MetaHuman Animator turns a `SoundWave` into face animation, head movement and blinks. It works offline in the editor, on the PC, without a cloud ([audio driven animation][audio], [data use][data] `doc`). The notes for 5.8 call it an "Editor-only solution; not a runtime or player-facing feature" (they say it in the item about Linux and macOS, [5.8 notes][rn58mh] `olddoc`). So make all speech animations before packaging.
- The sound should have at least 16 kHz, one speaker per file, no noise and no echo ([recommendations][audiorec] `doc`). So use the clean voice file, before any radio or room effect.
- The result always has 30 frames per second ([known issues][known] `doc`).
- Moods: `AUTO_DETECT`, `NEUTRAL`, `HAPPINESS`, `CONFIDENCE`, `EXCITEMENT`, `PLAYFULNESS`, `SADNESS`, `BOREDOM`, `ANGER`, `FEAR`, `DISGUST`, `CONFUSION`, `SURPRISE` ([enum][py-mood] `doc`). The strength goes from 0 to 1 ([page][py-aparams] `doc`).
- The output can be the full face or the mouth only: `AudioDrivenAnimationOutputControls.FULL_FACE` or `MOUTH_ONLY` ([enum][py-outctl] `doc`).
- Body movement does not come from the sound. Add gestures from a library (`inference`).

There are two ways to script it:

| Way | Good for | Note |
|---|---|---|
| `MetaHumanPerformance` asset with `set_blocking_processing(True)` and `start_pipeline()` | **one-shot scripts** | The call waits. The functions are on the 5.9 page ([page][py-perf] `doc`), and Epic names this route for unattended jobs ([batch page][mha-batch] `doc`). Only one can run at a time. |
| `MetaHumanAnimatorScriptingSubsystem.generate_animation_from_audio(...)` | tools in an open editor, AI agents | New in 5.9. It works in the background and gives an async result ([page][py-mhas] `doc`). With `-ExecutePythonScript` the editor would close before it ends (`inference`). |

Epic ships finished scripts in `Engine/Plugins/MetaHuman/MetaHumanAnimator/Content/Python/`, among them `process_audio_performance.py` and `export_performance.py` ([Animator scripting page][mha-py] `doc`). Try these first and compare them with the draft below.

```python
# mh_speech.py <job.json>     DRAFT, never run. One sound file becomes one face animation.
import json, sys, traceback
import unreal

job = json.load(open(sys.argv[1], encoding="utf-8"))
result = {"ok": False, "line": job["line"]}
tools = unreal.AssetToolsHelpers.get_asset_tools()
try:
    sound = unreal.load_asset(job["sound"])
    perf = tools.create_asset("PERF_" + job["line"], job["work_folder"],
                              unreal.MetaHumanPerformance, unreal.MetaHumanPerformanceFactoryNew())
    perf.set_editor_property("input_type", unreal.DataInputType.AUDIO)
    perf.set_editor_property("audio", sound)
    perf.set_editor_property("downmix_channels", True)
    perf.set_editor_property("audio_driven_animation_output_controls",
                             unreal.AudioDrivenAnimationOutputControls.FULL_FACE)
    mood = unreal.AudioDrivenAnimationSolveOverrides()
    mood.mood = getattr(unreal.AudioDrivenAnimationMood, job.get("mood", "AUTO_DETECT"))
    mood.mood_intensity = float(job.get("mood_intensity", 1.0))     # the struct's own default is 0.0
    perf.set_editor_property("audio_driven_animation_solve_overrides", mood)

    if not perf.can_process():
        raise RuntimeError("can_process is False")
    perf.set_blocking_processing(True)
    error = perf.start_pipeline(True)
    if error != unreal.StartPipelineErrorType.NONE:
        raise RuntimeError("start_pipeline: %s" % error)
    if not perf.contains_animation_data():
        raise RuntimeError("no animation data")

    export = unreal.MetaHumanPerformanceExportUtils.get_export_animation_sequence_settings(perf)
    export.set_editor_property("show_export_dialog", False)          # the default is True and would open a window
    export.set_editor_property("package_path", job["out_folder"])
    export.set_editor_property("asset_name", "AS_" + job["line"])
    export.set_editor_property("auto_save_anim_sequence", True)
    export.set_editor_property("target_skeleton_or_skeletal_mesh", unreal.load_asset(job["face_skeleton"]))
    anim = unreal.MetaHumanPerformanceExportUtils.export_animation_sequence(perf, export)
    if anim is None:
        raise RuntimeError("export failed")
    result.update(ok=True, asset=anim.get_path_name())
except Exception:
    result["error"] = traceback.format_exc()
    unreal.log_error(result["error"])
finally:
    json.dump(result, open(job["result_file"], "w", encoding="utf-8"), indent=1)
```

`StartPipelineErrorType` has `NONE` (0), `NO_FRAMES` (1), `DISABLED` (2) and `SUSPICIOUS_FRAME_RATE` (3) ([enum][py-perr] `doc`).

## 20. Licence

This is a summary for planning, not legal advice. The user must read and accept the terms.

- MetaHuman is part of the normal Unreal Engine licence since 5.6. No extra licence is needed. It is free below 1 million US dollars of yearly revenue, and above that the normal Unreal terms apply ([MetaHuman licence page][lic] `doc`; the page was last changed on 2 February 2026).
- The characters may be used in shipped games. They may also be used in other engines, and own MetaHuman assets may be sold ([MetaHuman licence page][lic] `doc`).
- For a game made with Unreal, the normal royalty is 5 percent, and 3.5 percent for a game that comes to the Epic Games Store at the same time as to other stores, or earlier ([trade press, 2024][roy-press] `web`). The limit of 1 million US dollars per product comes from a search summary of Epic's licence pages (`web`). The same summary says that the change log of 10 December 2026 took the terms of the 3.5 percent programme out of the licence text and points to separate programme terms. The licence text itself was not readable for me.
- The licence page still forbids to train AI with MetaHumans. Epic's change log says that this rule was removed from section 6(e) of the licence at the end of October 2026 ([change log][eula-log] `web`, read only through a search summary; [the plan was in the press on 27 October 2026][eula-press] `web`). People who already use the engine get the new rule only after they accept the new licence text (`web`, same search summary). The licence page still says: "You can use MetaHuman characters and animation in workflows that incorporate artificial intelligence technology" ([MetaHuman licence page][lic] `doc`). An AI agent that writes scripts is not training, so neither version touches the plan (`inference`). Check it again if somebody wants to train a model with these characters.
- The pages of `unrealengine.com` refused automated reading (error 403). I did not try to get around that. Somebody must read the current licence there by hand before a release.
- The Fab page of the crowd sample says "Allows usage with AI: No" ([Fab][fab-crowd] `web`). The same tag can stand on other Fab items. The user should read what the Fab licence says about it before an AI agent works on such files.
- Do not make the face of a real person without permission. Use presets, mixes and own shapes only.

## 21. Known problems in 5.9 that matter here

| Problem | What to do | Source |
|---|---|---|
| Building many characters one after another can eat all memory. Epic reports it for Linux. | One editor start per person, also on Windows. | [known issues][known] `doc` |
| Deleting the first assembled MetaHuman breaks animations on `Face_Archetype_Skeleton`. | Assemble a dummy person first, keep it for ever, and never clean its folder. | [known issues][known] `doc` |
| The hairstyle Long Messy Hair does not follow the head with Medium quality. | Do not use it for Medium people. | [known issues][known] `doc` |
| Thin seam lines between textures can be seen at all quality levels. No fix. | Check close-ups on test pictures. | [known issues][known] `doc` |
| Long takes with the option Per Vertex Solve can crash. | Leave it off. It is not needed for sound. | [known issues][known] `doc` |
| Rigging in the cloud can stop at 75 percent until a time limit of 300 seconds. | Try again later. One user solved it with a limit of 1000 seconds but did not name the setting. | [log 5.7][f-log57] `web` |
| The prepared wardrobe items are saved inside the character asset and make it large. | Keep source assets out of the game's cook folders. | [hair and clothing][hc] `doc` |

## 22. Where the docs disagree, and what is still open

**The docs disagree**

1. The scripting guide says "In Unreal Engine 5.8, Bake Material is supported only on the Cinematic pipeline. On other pipelines, the UI disables the option and shows a warning banner." The sentence stands in the part about export. The page about assembly says that optimized characters have "baked textures", and baking is on by default ([guide][guide], [assembly][asm], [unbaked assembly][unbaked] `doc`). I read it like this: optimized characters are always baked, and only the cinematic pipeline lets you choose. Test it.
2. `JOINTS_AND_BLENDSHAPES` in the guide, `JOINTS_AND_BLEND_SHAPES` on the API page.
3. Markerless capture is Experimental on the plugin page and Beta in the 5.9 notes.
4. The page [creating a character][create] downloads textures first and rigs second. The scripting guide and the forum say that the rig request makes the login. For scripts, rig first.
5. The same page says that body, head and materials are locked after rigging. The notes for 5.8 say that skin tone, roughness, accents and freckles can still change on a rigged character ([5.8 notes][rn58mh] `olddoc`). A script should set everything before the rig, then this does not matter.
6. The [settings page][req] says that Nanite does not support skeletal meshes. The [Nanite page][nanite] of 5.9 says that it does.
7. The page about MetaHuman Animator says that a blocking script returns an exit code. A studio found that a Python error still gives code 0 (section 5).
8. The licence page of MetaHuman still has the rule against AI training that Epic's change log says is gone (section 20).

**Still open, to be tested on the Windows PC**

1. Does the whole chain run in the full editor with nobody at the screen, from a scheduled job of the signed-in Windows user?
2. Does assembly also run with `-run=pythonscript -AllowCommandletRendering`?
3. Which presets, hairstyles and outfits does the 5.9 core data hold, and under which paths?
4. Can other modules link `GetRiggingState` and `RemoveBodyRig`?
5. Does `is_logged_in_to_service()` see the login that the Creator made?
6. Does the 5.9 build of the crowd sample open in the installed engine without a message? (Fab offers builds for 5.8 and 5.9, see section 16.)
7. How long do rig, download and assembly take for one person, and how much disk space does one person need?
8. Under which path is `BP_CrowdPipeline`, and what are the real slot names of a Character?
9. Does the popup after the import of a `.mhpkg` file stop an unattended run?

**First test job for the PC**, in this order: list the core data, copy Epic's example scripts and the ReadMe, print the slot names and body limits, print the login state, build one person with 2K textures and quality `LOW`, take a picture.

## 23. What I checked

| Check | Result |
|---|---|
| Names in this file and in the drafts: 177 pairs of class and member, 34 classes, all enum values, compared with the saved 5.9 Python pages, base classes included | passed, nothing missing |
| Python drafts parse without a syntax error (8 blocks) | passed |
| PowerShell draft parses, and the command line that it builds looks right | passed |
| Function list of the editor subsystem, 5.8 against 5.9 | the same |
| `remove_body_rig` on the Python page of 5.9 | not there. It is on the C++ page |
| Search in the 202 saved MetaHuman pages for sweat, wet, wound, blood, dirt, scar, bruise, and for Mutable. A control search for known words found its hits. | nothing found |
| Links of this file | all open, except the change log of the licence (error 403) |
| Any draft in Unreal | **not run**, there is no Unreal on this machine |
| C++ draft | **not compiled** |

I saved 202 MetaHuman pages with text and about 520 class pages. I searched all of them and read the ones that are named here. Another 40 addresses, mostly old names of the same pages, gave no text. I could not open three GitHub projects that automate MetaHumans, the licence pages of `unrealengine.com`, and a Medium article. Where I used a search summary instead, the fact is marked `web`.

<!-- MetaHuman documentation, 5.9 unless a version is in the address -->
[plug]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-plugins-overview-in-unreal-engine
[rn59mh]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-5-9-release-notes-in-unreal-engine
[rn58mh]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-5-8-release-notes-in-unreal-engine?application_version=5.8
[rn57mh]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-5-7-release-notes?application_version=5.7
[up59]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-5-9-upgrade-scenarios-in-unreal-engine
[known]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-known-issues-5-9-in-unreal-engine
[start]: https://dev.epicgames.com/documentation/en-us/metahuman/getting-started-with-metahuman-creator-in-unreal-engine
[hw]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-hardware-requirements-in-unreal-engine
[req]: https://dev.epicgames.com/documentation/en-us/metahuman/requirements-and-configuration-settings-for-metahumans-in-unreal-engine
[guide]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-creator-python-scripting-in-unreal-engine
[create]: https://dev.epicgames.com/documentation/en-us/metahuman/creating-a-metahuman-character-in-unreal-engine
[data]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-data-use
[presets]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-presets-in-unreal-engine
[body]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-creator-body-params-tool-in-unreal-engine
[skin]: https://dev.epicgames.com/documentation/en-us/metahuman/skin-material-tools
[matov]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-creator-material-overrides-in-unreal-engine
[hc]: https://dev.epicgames.com/documentation/en-us/metahuman/hair-and-clothing-tools
[ho]: https://dev.epicgames.com/documentation/en-us/metahuman/hair-overrides
[cards]: https://dev.epicgames.com/documentation/en-us/metahuman/hair-card-generator-in-dataflow-in-unreal-engine
[wi]: https://dev.epicgames.com/documentation/en-us/metahuman/tailoring-your-own-wardrobe-items
[cloth1]: https://dev.epicgames.com/documentation/en-us/metahuman/getting-started-for-creating-parametric-clothing-in-metahuman
[outfit]: https://dev.epicgames.com/documentation/en-us/metahuman/create-a-metahuman-parametric-outfit-asset
[outfit2]: https://dev.epicgames.com/documentation/en-us/metahuman/testing-and-configuring-your-parametric-outfit-asset
[outfit3]: https://dev.epicgames.com/documentation/en-us/metahuman/building-a-metahuman-parametric-outfit-with-an-fbx-export
[migr]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-creator-migration-guide-in-unreal-engine
[asm]: https://dev.epicgames.com/documentation/en-us/metahuman/assembly
[assets]: https://dev.epicgames.com/documentation/en-us/metahuman/assets-overview
[mat]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-materials-and-textures
[unbaked]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-creator-unbaked-assembly-in-unreal-engine
[scal]: https://dev.epicgames.com/documentation/en-us/metahuman/scalable-normals-assembly-in-metahuman-creator
[vt]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-virtual-texture-support-in-unreal-engine
[offset]: https://dev.epicgames.com/documentation/en-us/metahuman/base-skeleton-offset-update
[lod]: https://dev.epicgames.com/documentation/en-us/metahuman/platform-support-and-lod-specifications-for-metahumans
[lodctl]: https://dev.epicgames.com/documentation/en-us/metahuman/controlling-metahuman-levels-of-detail-lods-in-unreal-engine
[lodsync]: https://dev.epicgames.com/documentation/en-us/metahuman/lodsync-component-for-unreal-engine
[mhcomp]: https://dev.epicgames.com/documentation/en-us/metahuman/the-metahuman-component-for-unreal-engine
[crowd]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-crowds-in-unreal-engine
[crowd1]: https://dev.epicgames.com/documentation/en-us/metahuman/getting-started-with-metahuman-crowds-in-unreal-engine
[crowd2]: https://dev.epicgames.com/documentation/en-us/metahuman/create-metahuman-crowds-in-unreal-engine
[crowd3]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-crowd-sample-tutorial
[coll]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-collections-in-unreal-engine
[inst]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-instances-in-unreal-engine
[rt]: https://dev.epicgames.com/documentation/en-us/metahuman/runtime-retargeting
[rt-creator]: https://dev.epicgames.com/documentation/en-us/metahuman/retarget-metahuman-creator-animation
[audio]: https://dev.epicgames.com/documentation/en-us/metahuman/audio-driven-animation
[audiorec]: https://dev.epicgames.com/documentation/en-us/metahuman/audio-capture-recommendations
[mha-py]: https://dev.epicgames.com/documentation/en-us/metahuman/python-scripting-for-metahuman-animator
[mha-auto]: https://dev.epicgames.com/documentation/en-us/metahuman/scripting-and-automating-metahuman-animator-in-unreal-engine
[mha-batch]: https://dev.epicgames.com/documentation/en-us/metahuman/process-and-export-metahuman-animation-with-blueprints-in-unreal-engine
[buyfab]: https://dev.epicgames.com/documentation/en-us/metahuman/buying-metahumans-from-fab
[groomkit]: https://dev.epicgames.com/documentation/en-us/metahuman/groom-starter-kit
[fashion]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-fashion-starter-kit
[recset]: https://dev.epicgames.com/documentation/en-us/metahuman/recommended-unreal-engine-project-settings-in-unreal-engine
[pset]: https://dev.epicgames.com/documentation/en-us/metahuman/parametric-asset-setup-for-metahuman
[fabfmt]: https://dev.epicgames.com/documentation/en-us/metahuman/asset-format-and-structure-requirements-for-metahumans-on-fab
[dna]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-creator-dna-asset-reference-in-unreal-engine

<!-- Unreal Engine documentation, 5.9 -->
[rn59]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes
[ue-python]: https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python?application_version=5.9
[nanite]: https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-virtualized-geometry-in-unreal-engine?application_version=5.9
[nanite2]: https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-naniteenabled-content?application_version=5.9
[gas]: https://dev.epicgames.com/documentation/en-us/unreal-engine/game-animation-sample-project-in-unreal-engine?application_version=5.9
[gas-mh]: https://dev.epicgames.com/documentation/en-us/unreal-engine/adding-a-metahuman-to-the-game-animation-sample-project-in-unreal-engine?application_version=5.9

<!-- C++ reference, 5.9. The dash at the end belongs to the address. -->
[cpp-sub]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/MetaHumanCharacterEditor/UMetaHumanCharacterEditorSubsyst-
[cpp-build]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/MetaHumanCharacterEditor/FMetaHumanCharacterEditorBuildPa-
[cpp-char]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/MetaHumanCharacter/UMetaHumanCharacter
[cpp-rig]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/MetaHumanCharacter/EMetaHumanCharacterRigState

<!-- Python reference. Without application_version=5.9 the site shows 5.8. -->
[py-sub]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterEditorSubsystem?application_version=5.9
[py-char]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacter?application_version=5.9
[py-fact]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterFactoryNew?application_version=5.9
[py-cons]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterBodyConstraint?application_version=5.9
[py-skin]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterSkinSettings?application_version=5.9
[py-skinp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterSkinProperties?application_version=5.9
[py-freck]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterFrecklesProperties?application_version=5.9
[py-accent]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterAccentRegions?application_version=5.9
[py-eyes]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterEyesSettings?application_version=5.9
[py-teeth]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterTeethProperties?application_version=5.9
[py-lash]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterEyelashesType?application_version=5.9
[py-makeup]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterMakeupSettings?application_version=5.9
[py-texres]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterTextureSourceResolutions?application_version=5.9
[py-reqres]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/RequestTextureResolution?application_version=5.9
[py-rigtype]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanRigType?application_version=5.9
[py-build]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterEditorBuildParameters?application_version=5.9
[py-edpipe]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanDefaultEditorPipelineBase?application_version=5.9
[py-wi]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanWardrobeItem?application_version=5.9
[py-coled]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCollectionEditingSubsystem?application_version=5.9
[py-colh]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCollectionSessionHandle?application_version=5.9
[py-crowdp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCrowdPipeline?application_version=5.9
[py-crowded]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCrowdEditorPipeline?application_version=5.9
[py-trait]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanMassCrowdVisualizationTrait?application_version=5.9
[py-spawn]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanMassSpawner?application_version=5.9
[py-appear]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCrowdAppearanceProvider?application_version=5.9
[py-stats]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCrowdStatsLibrary?application_version=5.9
[py-mut]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/CustomizableObjectScriptingSubsystem?application_version=5.9
[py-ident]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanIdentity?application_version=5.9
[py-mhas]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanAnimatorScriptingSubsystem?application_version=5.9
[py-perf]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanPerformance?application_version=5.9
[py-aparams]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanPerformanceAudioParams?application_version=5.9
[py-mood]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AudioDrivenAnimationMood?application_version=5.9
[py-outctl]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AudioDrivenAnimationOutputControls?application_version=5.9
[py-perr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StartPipelineErrorType?application_version=5.9
[py-set]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterEditorSettings?application_version=5.9
[py-pkg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanPackageFactory?application_version=5.9
[py-task]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AssetImportTask?application_version=5.9
[py-fab]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/FabToolset?application_version=5.9
[py-gen]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanGeneratorSubsystemWrapper?application_version=5.9
[py-hbase]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanSessionHandleBase?application_version=5.9
[py-inst]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanInstance?application_version=5.9
[py-if1]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCharacterActorInterface?application_version=5.9
[py-if2]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetahumanMassCrowdActorBlueprintInterface?application_version=5.9

<!-- Forum, licence, tests by others -->
[lic]: https://www.metahuman.com/license
[eula-log]: https://www.unrealengine.com/eula-change-log/unreal
[fab-crowd]: https://www.fab.com/listings/5f481d73-afb1-4d94-ba6e-7cabf5d296fa
[f-log56]: https://forums.unrealengine.com/t/i-cant-create-a-full-rig-for-metahuman-on-unreal-engine-5-6/2550774
[f-log57]: https://forums.unrealengine.com/t/metahuman-auto-rigging-face-mesh-fails-with-server-error-after-300s-timeout-always-stuck-at-75-ue-5-7/2715284
[f-login]: https://forums.unrealengine.com/t/error-not-logged-in-5-6/2542895
[f-eula]: https://forums.unrealengine.com/t/ue5-6-metahuman-creator-eula-not-accepted-error/2540863
[f-core]: https://forums.unrealengine.com/t/fix-for-the-metahuman-creator-plugin-requires-that-the-metahuman-creator-core-data-be-installed/2682654
[f-bodyrig]: https://forums.unrealengine.com/t/metahuman-python-api-add-ability-to-edit-metahuman-creator-assets-in-place/2763639
[f-exit]: https://forums.unrealengine.com/t/raising-exception-during-executepythonscript-does-not-change-exit-code-of-the-editor/2556296
[f-fab]: https://forums.unrealengine.com/t/fab-plugin-0-0-22-fabtoolset-module-breaks-every-c-project-build-on-launcher-engines-ubt-ruleserror/2846816
[f-crowd]: https://forums.unrealengine.com/t/metahuman-crowd-step-by-step-spawn-setup-guide-5-8/2735777
[f-58]: https://forums.unrealengine.com/t/metahuman-5-8-released/2729288
[arcnel]: https://note.com/arcnel/n/n971d19572962?hl=en
[gaku]: https://note.com/creator_gaku/n/n61bbff67b601?hl=en

<!-- added by the independent checker -->
[pi-cloth]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ChaosClothAssetEditor
[pi-mhc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/MetaHumanCharacter
[pi-mhcrowd]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/MetaHumanCrowd
[fab-crowd-api]: https://www.fab.com/i/listings/5f481d73-afb1-4d94-ba6e-7cabf5d296fa/asset-formats/unreal-engine
[fab-gasp-api]: https://www.fab.com/i/listings/880e319a-a59e-4ed2-b268-b32dac7fa016/asset-formats/unreal-engine
[cmdref]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-command-line-arguments-reference
[py-meshcomp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MeshComponent?application_version=5.9
[cpp-krl]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UKismetRenderingLibrary
[matinst]: https://dev.epicgames.com/documentation/en-us/unreal-engine/creating-and-using-material-instances-in-unreal-engine
[roy-press]: https://www.gamedeveloper.com/business/epic-games-will-reduce-royalty-fees-for-devs-with-simultaneous-egs-launches
[eula-press]: https://www.gamedeveloper.com/programming/epic-is-updating-the-eula-to-allow-ai-training-on-outputs-from-unreal-engine-and-metahuman

## Checked

An independent checker opened the sources again on 2026-12-24 and compared them with this file. No program was run on Windows for this.

**Confirmed at the source**

1. The plugin names, titles, labels and default states of section 2 from the Plugin Index: `MetaHumanCharacter` Beta and off, `MetaHumanCrowd`, `MetaHumanGenerator` and `MetaHumanCharacterUAF` Experimental and off, `MetaHuman` (Animator) and `MetaHumanCoreTech` without a label and off, `MetaHumanSDK` without a label and **on**.
2. All 27 functions of the table in section 6 with their parameters, and the default requests: a rig request without own parameters is `JOINTS_ONLY`, shows progress and does not wait. `remove_body_rig` is missing on the Python page.
3. All enum numbers of sections 6, 10 and 19, among them the spelling `JOINTS_AND_BLEND_SHAPES`, and the names of freckle masks, iris patterns and eyelashes.
4. The build parameters with their default values (`enable_wardrobe_item_validation` is off), the pipeline fields of section 10, and the extra C++ field `PipelineOverride`.
5. The calls on the character's own collection: `try_add_item_from_wardrobe_item` returns a key or `None`, `get_slot_names`, `set_single_slot_selection`, `try_add_slot_selection`, `get_instance_parameters`, `set_float`.
6. The C++ functions of section 8, the include line `MetaHumanCharacterEditorSubsystem.h`, and the enum order `Unrigged` 0, `RigPending` 1, `Rigged` 2.
7. The quotes from the scripting guide about blocking calls, sign-in, direct writes and the quality `CINEMATIC`.
8. The project settings of section 2, all hair variables with Epic's values in section 12, and the whole table of section 11.
9. The three firewall addresses, "MetaHuman Creator Core Data", and that projects must be closed while it installs.
10. The Collection session: `open_collection_session`, `open_instance_session`, all calls of the table in section 16, and `get_staged_instance` and `set_slot_selection` (they stand on the base class `MetaHumanSessionHandleBase`). A successful `apply_changes` closes every script handle.
11. The crowd pipeline functions, the nine slots with their asset types, the two interfaces, the spawner fields, and that `auto_spawn_on_begin_play` is off by default.
12. `MetaHumanPerformance` with blocking processing, the export settings (the export dialog is on by default) and the example script paths of MetaHuman Animator.
13. The known issues of section 21, the 30 frames per second, and the meaning of the LOD thresholds.
14. The token times in the 5.6 log (7,200 and 15,552,000 seconds), and every log line of section 13 in the four forum threads.
15. The Python page: `-ExecutePythonScript` needs the Editor Scripting Utilities plugin, and the editor closes after the script.
16. The Mutable sentences of the 5.9 notes, and "Deformation with Morph Targets is not supported with Nanite".

**Corrected**

1. Section 2 listed the plugin Chaos Cloth Asset Editor. It is deprecated in 5.9. The new plugins are named, and the dependency lists of the two MetaHuman plugins were added.
2. Sections 3, 16, 18 and 22 said that no 5.9 build of the crowd sample and of the Game Animation Sample could be found. Fab's data has both, with the status ready.
3. Section 16 said that Spawning Count Scale follows the player's quality setting. It is a plain multiplier that the project must set itself.
4. Section 5 marked `-abslog` as memory. It is documented.
5. Section 14: the overlay material and the rule about material instances now have sources. The overlay draws the mesh twice.
6. Section 20: the royalty and the AI rule now have sources, with the way they were read.

**Nobody could confirm (unconfirmed: test on the PC first)**

1. That `-nopause` has any effect in 5.9.
2. That the whole chain, or only the assembly, runs in a commandlet or without a graphics device.
3. That the stored login is used again by a later unattended start. One user's log shows it for 5.7.
4. That `is_logged_in_to_service()` sees the login of the Creator.
5. That other modules can link `GetRiggingState`, `RemoveBodyRig` and `RemoveFaceRig`.
6. The folders of the core data for 5.9, the folder of `BP_CrowdPipeline`, and the real slot names of a Character.
7. That `automated = True` stops the popup after the import of a `.mhpkg` file.
8. That a change to `pipelines_per_class` from Python changes the build.
9. Painted wound masks and wet clothes on a MetaHuman.
