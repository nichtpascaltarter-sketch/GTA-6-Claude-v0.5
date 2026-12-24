# Unreal Engine 5.9: rendering features, their labels and how to set them up

Research date: 2026-12-24. Engine: 5.9 for Windows, released on 2026-12-10 ([doc][rn59]). I found no 5.9.1 hotfix up to today ([web][f-released]).

## 1. How to read this file

Every fact has a tag with a link. The tag says how I know the fact.

| Tag | Meaning |
|---|---|
| `doc` | I read it on an official Epic page that is served for 5.9. |
| `doc, old data` | I read it in Epic's list of console variables. The page is served for 5.9, but its data is from about version 5.5. |
| `olddoc` | I read it on an official Epic page for another version (release notes of 5.5 to 5.8). |
| `web` | I read it on another page (forum, third-party reference). It is not confirmed by Epic for 5.9. |
| `tested` | I ran the request myself and saw the result. |
| `memory` | My own knowledge. Not confirmed. |

**How I read the labels.** Each Epic page has a hidden value called `readiness`. I asked Epic's own document server for about 540 pages (`tested`):

```
https://dev.epicgames.com/community/api/documentation/document.json?path=en-us/unreal-engine/<slug>&application_version=5.9
```

- The value is `production`, `ue_beta`, `ue_experimental` or `deprecated`.
- Pages with `ue_beta` and `ue_experimental` show a visible banner. Pages with `production` show **no label at all**.
- I therefore write "no label" when the page gives no Production-Ready, Beta or Experimental label. The hidden value is then `production`.
- I compared the hidden value with the visible page for five pages, and all five matched.

**What the labels mean.**

- Beta: "You should use caution when shipping with features in this state." Epic keeps assets backward compatible, and the APIs are stable ([doc][beta]).
- Experimental: "We do not recommend shipping projects with Experimental features." Assets may stop working, APIs may change, and Epic may remove the feature ([doc][exp]).

**Where default values come from.** Epic's list of console variables is served for 5.9, but it was last updated on 2025-03-24 and contains data from about version 5.5 ([doc][cvars]). The third-party list on unrealdirective.com covers 5.4 to 5.8 only ([web][ud]). A third source are engine logs that users posted in Epic's forum. The engine writes every value that it takes from an ini file into its log. I read logs of 5.6.0 ([web][log56]), 5.7.4 ([web][log574]), 5.8.0 ([web][log580]) and of 5.8.3 and 5.8.4 ([web][log584]). A search for a public 5.9 log found nothing (`tested`). So none of these is a 5.9 source. Get the real 5.9 values on the PC with this console command ([doc][cmds]):

```
DumpCVars -showhelp -csv=C:\Temp\cvars59.csv
DumpCCmds -showhelp -csv=C:\Temp\ccmds59.csv
```

If `-csv` has no path, the file goes into the project's log folder ([doc][cmds]).

## 2. Short answer

1. **Build the game on the features without a warning label.** These are Nanite, Lumen with hardware ray tracing, MegaLights for local lights, Virtual Shadow Maps for the sun, Temporal Super Resolution, Sky Atmosphere, Volumetric Clouds, Volumetric Fog, Local Fog Volumes, DBuffer decals, runtime virtual textures, Groom and PSO precaching. The Path Tracer is there for reference pictures.
2. **Write every setting into `DefaultEngine.ini` by hand.** The New Project wizard writes 14 rendering lines into new projects, among them Substrate, Lumen, Virtual Shadow Maps, and ray tracing with the skin cache (section 4.1). A project file that a script writes does not get these lines. MegaLights, hardware tracing for Lumen, the Path Tracer and virtual textures are not even in the wizard's list. Section 4 has the full block.
3. **Substrate is on by default for projects that the editor creates, but its page still says Beta.** The console variable itself is off by default. Decide before the first material is made, and write the line in either case.
4. **Never set `r.RayTracing` without `r.SkinCache.CompileShaders`.** The second one is 0 by default. On 5.8 the process then ended with exit code 3 after two seconds ([web][gh-ml]).
5. **Use "Hit Lighting for Reflections" for car mirrors and shop windows** (`r.Lumen.HardwareRayTracing.LightingMode=2`). Planar reflections do not work while Lumen is on ([doc][planar]).
6. **Keep these behind switches:** Nanite Foliage with assemblies and Dynamic Wind, Nanite tessellation, Heterogeneous Volumes, Gaussian Splats, order-independent transparency, Lumen World Cache. Never switch on LumenPT.
7. **Put scalable variables into `DefaultScalability.ini`, not into `DefaultEngine.ini`.** A value in `DefaultEngine.ini` has a higher priority, so the quality levels can no longer change it ([doc][scal-lyra]). The engine log then has the words `was ignored as it is lower priority` ([web][log574]).
8. **On the first run on the PC, dump all console variables and copy `Engine\Config\BaseScalability.ini`.** That closes most open points of this file.

## 3. Labels at a glance

"Setting" names are from Project Settings > Engine > Rendering unless the cell says something else. The label links to the page that I read. All of these pages are served for 5.9.

| Feature | Label in 5.9 | Page updated | Needs | Switched on with |
|---|---|---|---|---|
| Nanite static meshes | [no label][nanite] | 2026-06-09 | DirectX 12, SM6 | per mesh: Enable Nanite Support |
| Nanite skeletal meshes | [no label][nanite] | 2026-06-09 | same | per mesh |
| Nanite landscape | [no label][nanite-land] | 2026-01-07 | same | Landscape: Enable Nanite, then Build Data |
| Nanite splines | [no label][nanite-content] | 2026-01-12 | same | on by default since 5.4 |
| Nanite tessellation (run time) | [**"experimental"** in the text][nanite-content] | 2026-01-12 | same | `r.Nanite.AllowTessellation=1`, `r.Nanite.Tessellation=1` |
| Nanite static displacement | [**"experimental"** in the text][nanite-content] | 2026-01-12 | same | per mesh: Displacement Maps, Trim Relative Error |
| Nanite Foliage (assemblies, voxels, skinning) | [**Experimental**][nanite-foliage] | 2026-06-18 | same | `r.Nanite.Foliage=True`, restart |
| Nanite Assemblies page | [no label][nanite-assemblies] | 2026-01-14 | Nanite Foliage | asset type |
| Dynamic Wind for Nanite Foliage | [**Experimental**][wind] | 2026-11-09 | Nanite Foliage, plugin `DynamicWind` | plugin |
| Lumen global illumination and reflections | [no label][lumen] | 2026-11-11 | DirectX 12; for hardware tracing SM6 and inline ray tracing | Dynamic Global Illumination Method, Reflection Method |
| Lumen hit lighting | [no label][lumen-perf] | 2026-11-11 | hardware ray tracing | Ray Lighting Mode |
| Lumen Lite (Medium quality) | no label in the 5.9 pages; ["(Beta)" in the 5.8 notes][rn58] | - | - | quality level 1 |
| Lumen World Cache | page is withdrawn, label unknown (see 5.2) | - | hardware ray tracing | `r.Lumen.WorldCache.Supported=1` |
| MegaLights | [no label][megalights]; ["Production Ready" in the 5.8 notes][rn58] | 2026-11-11 | hardware ray tracing, SM6 | Direct Lighting > MegaLights |
| Virtual Shadow Maps | [no label][vsm]; the settings page still says ["(Beta)"][rendset] | 2026-11-11 | DirectX 12, SM 6.6 atomics | Shadow Map Method |
| Hardware ray tracing | [no label][hwrt] | 2026-11-11 | DirectX 12, SM6, skin cache | Support Hardware Ray Tracing |
| Ray-traced shadows (old method) | [**deprecated** in 5.9][rn59] | - | hardware ray tracing | Ray Traced Shadows |
| Substrate | [**Beta**][substrate]; overview page has [no label][substrate-over] | 2026-06-17 | SM6 for the adaptive format | Enable Substrate materials |
| Temporal Super Resolution | [no label][tsr] | 2025-03-23 | SM5 or higher | Anti-Aliasing Method |
| Path Tracer | [no label][pt] | 2026-11-11 | hardware ray tracing | Path Tracing |
| Sky Atmosphere | [no label][sky] | 2026-11-11 | - | place the actor |
| Volumetric Clouds | [no label][cloud] | 2026-11-09 | - | place the actor |
| Volumetric Fog | [no label][vfog] | 2026-11-11 | shadow quality High or better | checkbox on Exponential Height Fog |
| Local Fog Volumes | [no label][lfv] | 2026-11-11 | - | Support Local Fog Volumes |
| Heterogeneous Volumes | [**Experimental**][hv] | 2026-11-11 | Sparse Volume Textures (also [**Experimental**][svt]) | place the actor |
| Light units, auto exposure | [no label][units], [no label][ae] | 2026-11-11, 2026-12-18 | - | Extend default luminance range |
| Groom (hair strands) | [no label][groom] | 2026-12-18 | skin cache, plugin `HairStrands` | plugin |
| Subsurface Profile skin | [no label][sss] | 2026-12-18 | temporal anti-aliasing for Burley | material |
| Water plugin | [no label][water]; the plugin itself is marked [Experimental in 5.5 to 5.8][ud-water] | 2025-07-29 | plugin `Water` | plugin |
| Decals | [no label][decals] | 2026-10-21 | - | DBuffer Decals, on by default |
| Runtime virtual textures | [no label][rvt] | 2025-12-05 | - | Enable virtual texture support |
| Gaussian Splats | [**Experimental**][splat] | 2026-12-14 | plugin `GaussianSplat` | plugin |
| HDR display output | [no label][hdr]; the page calls its interface blending "experimental" | 2026-12-18 | exclusive fullscreen, see 5.22 | user settings |
| Niagara | [no label][niagara-scal] | 2026-12-18 | - | on by default |
| Niagara Fluids | [no label][nfluids]; the parent page says [**Beta**][fluidsim] | 2026-10-20 | plugin `NiagaraFluids` | plugin |
| Motion blur | [no label][mblur] | 2026-12-18 | - | post process |
| Ray-traced translucency | [no label][rt-ppv] | - | Lumen with hardware ray tracing | Translucency Method |
| Order-independent transparency (AVBOIT) | [**Experimental**][oit] | 2026-11-09 | SM6 | `r.OIT.Method=1` |
| Planar reflections | [no label][planar] | 2026-11-11 | Lumen must be off | Support global clip plane |
| PSO precaching | [no label][pso] | 2025-12-05 | - | on by default |

Other items on Epic's Experimental list that touch this game: World Partitioned Navigation Mesh, Automatic Navigation Link Generation, Mass Avoidance, Mover, Gameplay Camera System, Day Sequence, Hair Card Generator, PCG Biome, and "Scripting the Unreal Editor Using Python" ([doc][exp]). Items on the Beta list: Geometry Scripting, Large World Coordinates, PCG with GPU Processing, Celestial Vault, GPU Lightmass, Multi-Process Cooking ([doc][beta]).

The two lists agree with the table: Nanite Foliage, Dynamic Wind, Heterogeneous Volumes and Sparse Volume Textures stand on the Experimental list ([doc][exp]), Substrate and Fluid Simulation stand on the Beta list ([doc][beta]). The lists are not complete. Gaussian Splats and order-independent transparency are missing there, although both pages show the Experimental banner. So check the page of a feature, not only the list.

## 4. The block for `Config/DefaultEngine.ini`

Epic's project settings page explains the settings but does not name one ini key ([doc][rendset]). I took the key names from three places: a complete `DefaultEngine.ini` that a user posted in August 2026 ([web][f-ini]), Epic's feature pages, and the third-party variable list ([web][ud]). I could not run this block, because no Unreal Engine is on this machine.

Write comments on their own lines. Do not put a comment behind a value.

```ini
[/Script/Engine.RendererSettings]
; Lumen
r.DynamicGlobalIlluminationMethod=1
r.ReflectionMethod=1
r.AllowStaticLighting=False
r.GenerateMeshDistanceFields=True
r.Lumen.HardwareRayTracing=True
; 0 surface cache, 1 hit lighting for everything, 2 hit lighting for reflections
r.Lumen.HardwareRayTracing.LightingMode=2
r.Lumen.TranslucencyReflections.FrontLayer.EnableForProject=True
r.Lumen.Reflections.HardwareRayTracing.Translucent.Refraction.EnableForProject=False
r.Lumen.TraceMeshSDFs=0
r.Lumen.ScreenTracingSource=0
r.LumenScene.FarField=1
; Hardware ray tracing. The editor aborts when r.RayTracing is on and the first line is missing.
r.SkinCache.CompileShaders=1
r.RayTracing=True
r.RayTracing.RayTracingProxies.ProjectEnabled=True
r.PathTracing=True
; Old ray-traced shadows, deprecated in 5.9
r.RayTracing.Shadows=False
r.RayTracing.Shadows.Supported=0
; Shadows and direct light
r.Shadow.Virtual.Enable=1
r.MegaLights.EnableForProject=True
; Geometry
r.Nanite.ProjectEnabled=True
; Materials
r.Substrate=True
r.Substrate.ProjectGBufferFormat=0
r.DBuffer=True
r.VirtualTextures=True
r.Refraction.Blur=False
; Anti-aliasing: 4 is Temporal Super Resolution
r.AntiAliasingMethod=4
; Exposure and light units: 2 is lumens
r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True
r.DefaultFeature.LocalExposure.HighlightContrastScale=0.8
r.DefaultFeature.LocalExposure.ShadowContrastScale=0.8
r.DefaultFeature.LightUnits=2
r.LegacyLuminanceFactors=False
; First-person view
r.FirstPerson.SelfShadow=1
r.DistanceFields.DefaultVoxelDensity=0.200000

[SystemSettings]
; Saves one shader version of every translucent material while AVBOIT is not used
r.AVBOIT.Support=0

[/Script/WindowsTargetPlatform.WindowsTargetSettings]
DefaultGraphicsRHI=DefaultGraphicsRHI_DX12
-D3D12TargetedShaderFormats=PCD3D_SM5
+D3D12TargetedShaderFormats=PCD3D_SM6

[/Script/HardwareTargeting.HardwareTargetingSettings]
TargetedHardwareClass=Desktop
AppliedTargetedHardwareClass=Desktop
DefaultGraphicsPerformance=Maximum
AppliedDefaultGraphicsPerformance=Maximum
```

Optional lines. Add them only when the feature is wanted:

```ini
[/Script/Engine.RendererSettings]
; Experimental. Needed before any Nanite Assembly asset is loaded.
r.Nanite.Foliage=True
; Sharper normals for mirrors and car paint. 1 is the default.
r.GBufferFormat=3
; Fog in local fog volumes also on glass and water. Default 0.
r.LocalFogVolume.ApplyOnTranslucent=True
; Runtime displacement of Nanite meshes. The text of Epic's page calls it experimental.
r.Nanite.AllowTessellation=1
r.Nanite.Tessellation=1
```

### 4.1 Where each line comes from

**What the wizard writes.** Two users posted logs of projects that they had just made with 5.8 ([web][log580], [web][log584]). Both logs show the same 14 project lines:

```ini
r.ReflectionMethod=1
r.GenerateMeshDistanceFields=True
r.DynamicGlobalIlluminationMethod=1
r.Lumen.TraceMeshSDFs=0
r.Shadow.Virtual.Enable=1
r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True
r.AllowStaticLighting=False
r.SkinCache.CompileShaders=True
r.RayTracing=True
r.RayTracing.RayTracingProxies.ProjectEnabled=True
r.Substrate=True
r.Substrate.ProjectGBufferFormat=0
r.DefaultFeature.LocalExposure.HighlightContrastScale=0.8
r.DefaultFeature.LocalExposure.ShadowContrastScale=0.8
```

The block above contains all of them. Everything else in the block is an addition for this game. In particular `r.Lumen.HardwareRayTracing` and `r.MegaLights.EnableForProject` are not in the wizard's list. (The logs show nine more lines before these. They also stand at the start of the 5.7.4 log, so I take them for lines from the engine's own `BaseEngine.ini`.) I found no such log for 5.9.

**The table.**

"Posted file" means that the line stands in the posted project file ([web][f-ini]). Its values are the ones of that user.

The column "Default" shows what happens without the line. The first value is from Epic's own list with data of about 5.5 ([doc, old data][cvars]). The second value is from the third-party list for 5.8 (linked, `web`). A dash means that the key is not in that list or that the value there cannot be used. Where the two disagree, Epic's list may contain values of the project from which it was written (my guess). Write the line in every case.

| Key | Default | Source and meaning |
|---|---|---|
| `r.DynamicGlobalIlluminationMethod` | 1 / [1][ud-gi] | 0 none, 1 Lumen, 2 screen space, 3 plugin ([doc, old data][cvars]). Posted file. |
| `r.ReflectionMethod` | 1 / [1][ud-refl] | 0 none, 1 Lumen, 2 screen space ([doc][api-refl]). Posted file. |
| `r.AllowStaticLighting` | 1 / [1][ud-static] | Off saves shader versions and lets material ambient occlusion work with Lumen ([doc][lumen]). Posted file. |
| `r.Lumen.HardwareRayTracing` | 0 / - | In 5.9 it is the only switch between software and hardware tracing. The switches for single parts of Lumen are gone ([doc][rn59]). Posted file. |
| `r.Lumen.HardwareRayTracing.LightingMode` | 0 / [0][ud-ray] | Values from the 5.9 type `ELumenRayLightingMode`: SurfaceCache 0, HitLighting 1, HitLightingForReflections 2 ([doc][api-ray]). The posted file has 0. |
| `r.Lumen.TranslucencyReflections.FrontLayer.EnableForProject` | 0 / [0][ud-front] | Mirror reflections on the front layer of glass. Epic calls the setting High Quality Translucency Reflections ([doc][lumen]). |
| `r.LumenScene.FarField` | 0 / - | Distant global illumination. Needs World Partition with built HLOD1 ([doc][lumen-tech]). |
| `r.SkinCache.CompileShaders` | 0 / [1][ud-skin] | Hardware ray tracing requires it ([doc][hwrt]). A user test on 5.8 confirms the default 0. In the same test the editor wrote exactly `r.SkinCache.CompileShaders=1` when Support Hardware Ray Tracing was ticked ([web][gh-ml]). The posted file has `True`. See 5.5. |
| `r.RayTracing` | 0 / [0][ud-rt] | Support Hardware Ray Tracing ([doc][hwrt]). Posted file. |
| `r.RayTracing.RayTracingProxies.ProjectEnabled` | - / - | Generate Ray Tracing Proxies. Epic recommends it, because meshes then have several ray tracing levels of detail that can be streamed. Needs a restart ([doc][hwrt]). Posted file. |
| `r.PathTracing` | 1 / [0][ud-pt] | Compiles extra shader versions of the materials ([doc][hwrt]). |
| `r.RayTracing.Shadows.Supported` | - / - | New in 5.9. 0 stops the compilation of the old ray-traced shadow shaders ([doc][rn59]). See 5.5. |
| `r.Shadow.Virtual.Enable` | 1 / [1][ud-vsm] | Projects from before 5.0 must opt in with this variable ([doc][vsm]). Posted file. |
| `r.MegaLights.EnableForProject` | - / [0][ud-ml] | MegaLights is off without this line. |
| `r.Substrate` | 0 / [0][ud-sub] | Off without this line, although the editor switches it on for new projects ([doc][substrate-over]). The posted file has the line twice, first `True` and then `False`. |
| `r.Substrate.ProjectGBufferFormat` | - / - | The key exists ([web][ud-subgb]), but no page explains its numbers. The posted file has 0, and Epic says that new projects use the Blendable format ([doc][substrate-over]). New 5.8 projects have 0 as well ([web][log584]). So 0 is Blendable (my conclusion) and 1 should be Adaptive (not confirmed). |
| `r.DBuffer` | 1 / [1][ud-dbuf] | Default decal method of all UE5 projects ([doc][decal-mat]). |
| `r.VirtualTextures` | 0 / [0][ud-vt] | Enable virtual texture support ([doc][rvt-quick]). |
| `r.AntiAliasingMethod` | 4 / [2][ud-aa] | 0 none, 1 FXAA, 2 TAA, 3 MSAA, 4 TSR, 5 SMAA ([doc][api-aa]). Epic's page says that TSR is on by default ([doc][tsr]), and the wizard does not write this line. So 4 is the right default (my conclusion). |
| `r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange` | 1 / [0][ud-ae] | Changes the exposure limits to EV100. Epic says to decide it at the start of a project ([doc][units]). Posted file. |
| `r.DefaultFeature.LightUnits` | 1 / [1][ud-lu] | 0 unitless, 1 candelas, 2 lumens ([doc, old data][cvars]). Epic's page says the default is candelas ([doc][units]). Posted file has 2. |
| `r.Refraction.Blur` | 1 / [1][ud-blur] | Rough refraction, which means blurred glass. Posted file has False. Set it to True if frosted glass is wanted. |
| `r.AVBOIT.Support` | 1 ([doc][oit]) | Epic names this line for projects that do not use the method. It can only be changed in a configuration file, and Epic's example uses the section `[SystemSettings]` ([doc][oit]). |
| `DefaultGraphicsRHI`, `D3D12TargetedShaderFormats` | - | The Path Tracer page asks for DirectX 12 and for SM6 in the D3D12 Targeted Shader Formats ([doc][pt]). Posted file. |

**Lines without a row.** `r.GenerateMeshDistanceFields`, `r.Lumen.TraceMeshSDFs` and the two lines for local exposure are from the wizard's list. `r.Lumen.ScreenTracingSource`, `r.Lumen.Reflections.HardwareRayTracing.Translucent.Refraction.EnableForProject`, `r.LegacyLuminanceFactors`, `r.FirstPerson.SelfShadow`, `r.DistanceFields.DefaultVoxelDensity` and the section for the hardware class are from the posted file. `r.Nanite.ProjectEnabled` (1) and `r.RayTracing.Shadows` (0) repeat the default ([doc, old data][cvars]). The 5.7.4 log confirms the names of all of these keys except `r.FirstPerson.SelfShadow` ([web][log574]).

**The section accepts any console variable.** The logs show that the engine also takes variables from `[/Script/Engine.RendererSettings]` that are not project settings, for example `r.Shaders.RemoveUnusedInterpolators` ([web][log584]). The 5.9 page of the Rendering settings has no entry for this one ([doc][rendset]).

### 4.2 Lines that do not belong here

- Do not write any variable of a scalability group into `DefaultEngine.ini`. Examples are `r.VolumetricFog.*`, `r.Lumen.Reflections.DownsampleFactor` and `r.Shadow.Virtual.SMRT.*`. The order of priority is: built-in value, scalability, game settings, project settings, `[SystemSettings]` and `[ConsoleVariables]`, device profile, and so on. A project setting therefore beats the quality menu ([doc][scal-lyra]). A 5.7.4 log shows the message for this case ([web][log574]):

```
LogConsoleManager: Warning: Setting the console variable 'r.Streaming.PoolSize' with 'SetByScalability' was ignored as it is lower priority than the previous 'SetByProjectSetting'. Value remains '3900'
```

- Old names do nothing and give no error. In 5.9 `r.MegaLights.MinSampleWeight` became `r.LightCulling.MinSampleWeight`, `r.MegaLights.LightAttenuationFalloff` became `r.LightCulling.LightAttenuationFalloff`, and `r.LumenScene.GPUDrivenUpdate` was removed ([doc][rn59]). The statement that old names give no error is from a third party ([web][irender]).

## 5. Feature by feature

### 5.1 Nanite

**Label:** no label on the [overview][nanite], [technical][nanite-tech] and [content][nanite-content] pages. The text of the content page calls tessellation and static displacement experimental. Nanite Foliage and Dynamic Wind have the Experimental banner.

**Needs**

- DirectX 12 with SM6 and a current driver ([doc][nanite]).
- The deferred renderer. Forward rendering, stereo rendering for VR, MSAA and Lighting Channels do not work with Nanite ([doc][nanite]).

**Limits**

- A scene can hold at most 16 million instances. All streamed-in instances count, also those without Nanite ([doc][nanite]).
- Only the blend modes Opaque and Masked work. With any other material the mesh gets the **default material**, and a warning goes to the Output Log ([doc][nanite]). An unattended check should search the log for this.
- Morph targets do not work ([doc][nanite]).
- Tangents are not stored but calculated in the pixel shader. Explicit Tangents stores them for one mesh ([doc][nanite-tech]).
- Clamp World Position Offset with the material setting Max World Position Offset Displacement ([doc][nanite-content]).
- An average Nanite mesh uses 14.4 bytes per triangle on disk, which is 13.8 MB for one million triangles ([doc][nanite-tech]).

**Mesh settings.** Shape Preservation has the values None, Preserve Area and Voxelize. Epic recommends Preserve Area for foliage without Nanite Foliage, real geometry instead of masked cards, and little World Position Offset ([doc][nanite-content]). Voxelize belongs to Nanite Foliage ([doc][nanite-foliage]).

**Nanite Foliage (Experimental)**

- Switch on: Project Settings > Rendering > Nanite Foliage, then restart. The variable is `r.Nanite.Foliage` ([doc][wind]), its default is 0 ([web][ud-nf]).
- If a Nanite Assembly asset is loaded without this setting, **a pop-up warning appears** ([doc][nanite-foliage]). That can stop an unattended run. Write the line before the first assembly is loaded.
- It consists of assemblies (repeated parts), voxels (for the distance) and skinning (for wind) ([doc][nanite-foliage]).
- An assembly can hold up to 65,000 part instances ([doc][nanite-foliage]). In Epic's example the largest tree went from 3.5 GB to about 29 MB on disk ([doc][nanite-foliage]).
- Voxelize writes its data into the alpha channel of the vertex colours and overwrites what was there ([doc][nanite-foliage]).

**Dynamic Wind (Experimental)**

- Plugin `DynamicWind` ([doc][wind]). It is off by default in 5.7 and 5.8 ([web][ud-plug]).
- It bends plants with bones instead of World Position Offset. Forces and push capsules bend plants near a car or a person ([doc][wind]).
- `DynamicWind.Mode` 1 is force based and the default, 0 is the older parametric mode ([doc][wind]).

**Tessellation ("experimental" in the text)**

```ini
; ConsoleVariables.ini or the project's ini files, as Epic's page writes it
r.Nanite.AllowTessellation=1
r.Nanite.Tessellation=1
```

- The first line is read-only at run time ([doc][nanite-content]). The third-party list knows `r.Nanite.AllowTessellation` only for 5.4, so it may no longer exist ([web][ud-tess]). Writing it does no harm: for an unknown name the engine only creates a dummy variable and writes `deferred - dummy variable created` into the log ([web][log584]).
- Material: Enable Tessellation, a value from 0 to 1 at the Displacement input, Magnitude, Center, and Displacement Fade ([doc][nanite-content]).
- Cracks appear at UV seams and hard edges. Pixel Depth Offset is ignored. A separate normal map is needed. For landscapes use a Magnitude that is 64 times smaller. Keep the Magnitude small, because it makes culling and Virtual Shadow Maps slower ([doc][nanite-content]).

**Splines.** Nanite spline meshes work by default since 5.4. If a road mesh gets too coarse far away, raise Max Edge Length Factor in the mesh settings ([doc][nanite-content]).

**Landscape.** Switch on Enable Nanite and build the data. `Landscape.RenderNanite` is 1 by default ([doc][nanite-land]).

**Nanite in ray tracing.** `r.RayTracing.Nanite.Mode` decides which geometry the rays hit ([doc][hwrt]):

| Value | Meaning |
|---|---|
| 0 (default) | Fallback mesh, or the ray tracing proxy when Generate Ray Tracing Proxies is on |
| 1 | Triangles streamed out from Nanite. Epic calls it experimental ([doc][nanite]) and warns of large cost and hitches ([doc][megalights]). |
| 2 | Cluster acceleration structures (CLAS). Needs DirectX 12, SM6 and a supported NVIDIA graphics card. On other devices the engine logs a warning and uses the fallback mesh. Off by default. |

Mode 2 is worth a test on the PC. Its memory pool is `r.RayTracing.Nanite.CLASBufferSize` (512 MB, at most 2048 MB) ([doc][nanite-tech]).

**Variables for scaling**

| Variable | Default | Source |
|---|---|---|
| `r.Nanite.MaxPixelsPerEdge` | 1 (2 halves the detail) | [doc, old data][cvars] |
| `r.Nanite.Streaming.StreamingPoolSize` | 512 MB, without the root pages. Raise it on a card with much memory. | [doc, old data][cvars] |
| `r.Nanite.MaxCandidateClusters` | 16777216 | [doc, old data][cvars] |
| `r.Nanite.MaxVisibleClusters` | 4194304 | [doc, old data][cvars] |
| `r.Nanite.PrimaryRaster.TimeBudgetMs` | 0, which means off | [doc, old data][cvars] |
| `r.Nanite.ShadowRaster.TimeBudgetMs` | 0, which means off | [doc, old data][cvars] |
| `r.Nanite.DicingRate` | 2 pixels, for tessellation | [doc, old data][cvars] |
| `NaniteStats` | console command, shows the counters | [doc][nanite-tech] |

When one of the two cluster buffers overflows, geometry is missing or blinks. Nothing adjusts them automatically ([doc][nanite-tech]).

### 5.2 Lumen

**Label:** no label on the [overview][lumen], [technical details][lumen-tech] and [performance guide][lumen-perf].

**Needs**

- Hardware tracing needs DirectX 12, SM6, inline ray tracing and at least an NVIDIA RTX 2000 or AMD RX 6000 card ([doc][lumen-tech]). Since 5.9 inline ray tracing (DXR 1.1) is required ([doc][rn59]).
- Lumen does not work with forward shading, with lightmaps for global illumination, or in VR ([doc][lumen-tech]).

**Settings**

| Project setting | Key | Note |
|---|---|---|
| Use Hardware Ray Tracing when available | `r.Lumen.HardwareRayTracing` | In 5.9 the only switch. Lumen cannot use hardware tracing for reflections and software tracing for the rest ([doc][lumen-perf]). |
| Ray Lighting Mode | `r.Lumen.HardwareRayTracing.LightingMode` | 0 Surface Cache, 2 Hit Lighting for Reflections, 1 Hit Lighting ([doc][api-ray]). |
| High Quality Translucency Reflections | `r.Lumen.TranslucencyReflections.FrontLayer.EnableForProject` | Mirror reflections on the front layer of glass. The post process volume must switch it on as well ([doc][lumen]). |
| Ray Traced Translucent Refractions | `r.Lumen.Reflections.HardwareRayTracing.Translucent.Refraction.EnableForProject` | Compiles shaders again and costs time ([doc][lumen]). |
| Software Ray Tracing Mode | `r.Lumen.TraceMeshSDFs` | 0 Global Tracing, 1 Detail Tracing ([doc, old data][cvars]). Only for software tracing. |

**Limits**

- Walls should be at least 10 cm thick, or light leaks through ([doc][lumen-tech]).
- Lumen places 12 cards on a mesh by default. Max Lumen Mesh Cards in the build settings raises the number for complex rooms ([doc][lumen-tech]).
- Updating the ray tracing scene becomes expensive above 100,000 instances ([doc][lumen]).
- Epic does not recommend Hit Lighting for games "unless materials are trivial and optimized with Ray Tracing Quality Switch nodes" ([doc][lumen-perf]). A high-end card allows it, but it must be measured.
- The Medium level of reflection quality switches Lumen Reflections off and uses screen space reflections ([doc][lumen-perf]). Mirrors then show only what is on the screen.
- Small glowing meshes can be missing as a light source. Set the flag Emissive Light Source on them ([doc][lumen-tech]).

**Quality levels** ([doc][lumen-perf])

| Level of `sg.GlobalIlluminationQuality` and `sg.ReflectionQuality` | Meaning |
|---|---|
| 4 Cinematic | for rendered films |
| 3 Epic | 30 pictures per second on consoles, 8 ms at 1080p |
| 2 High | 60 pictures per second on consoles, 4 ms at 1080p |
| 1 Medium | "Lumen Lite", for Switch 2 and slower PCs. `r.Lumen.FinalGatherMethod 0` |
| 0 Low | Lumen is off |

**Far distance.** `r.LumenScene.FarField=1` in `DefaultEngine.ini` extends global illumination and reflections. It needs World Partition with a built HLOD1. It starts at Max Trace Distance (200 m) and ends at `r.LumenScene.FarField.MaxTraceDistance` (10 km). Set `r.RayTracing.Culling.Radius` to the same distance as Max Trace Distance ([doc][lumen-tech]).

**Memory.** `r.DistanceFields.SupportEvenIfHardwareRayTracingSupported=0` saves the memory of the distance fields. Lumen can then no longer switch to software tracing at run time ([doc][lumen-tech]).

**Variables for scaling** ([doc][lumen-perf])

- `r.Lumen.Reflections.DownsampleFactor` (1 or 2), `r.Lumen.Reflections.DownsampleCheckerboard`
- `r.Lumen.Reflections.MaxRoughnessToTraceClamp`, `r.Lumen.Reflections.MaxRoughnessToTraceForFoliage` (0 saves much)
- `r.Lumen.ScreenProbeGather.DownsampleFactor`, `r.Lumen.ScreenProbeGather.TracingOctahedronResolution`
- `r.LumenScene.DirectLighting.UpdateFactor`, `r.LumenScene.Radiosity.UpdateFactor`
- `r.Lumen.HardwareRayTracing.MaxIterations`
- `r.Lumen.Reflections.Allow=0` replaces Lumen Reflections with screen space reflections
- `r.Lumen.HardwareRayTracing.HitLighting.Allowed` permits hit lighting for one quality level. It is 1 at Epic in 5.8 ([web][log580]).
- `r.Lumen.TranslucencyReflections.FrontLayer.Allow` is 1 at Epic, but the 5.6 engine sets it to 0 at High ([web][log56]). Glass then loses its mirror reflections below Epic.

**Lumen World Cache: do not use it as the base.** Epic announced it for 5.9 in a forum post ([web][f-roadmap]), and the 5.9 release notes mention it only by name ([doc][rn59]). Its page exists in the search index, but the document server sends every request to the Lumen overview (`tested`, 2026-12-24). The text that I saw through the search tool ([web][lwc]) says:

- It is off by default. `r.Lumen.WorldCache.Supported=1` under `[SystemSettings]` and a restart switch it on.
- It replaces the surface cache and works for characters and moving foliage.
- It does not support water, ray-traced translucency, light through foliage and skin, and Far Field.

Those limits rule it out for an open world with water and distant views. Test it again after Epic publishes the page.

**LumenPT: do not switch it on.** It is a path-traced form of Lumen without a page. A user who set `r.LumenPT.Supported=1` together with MegaLights and the World Cache got six global shader compile errors and a crash at the start of the editor in the 5.9 Preview. The errors were in the Substrate parts of the shaders ([web][f-lumenpt]). Other users got it to run, but they say that the picture is very noisy ([web][f-roadmap]).

### 5.3 MegaLights

**Label:** no label on the [page][megalights]. The notes of 5.8 say it "is now entering Production Ready status" ([olddoc][rn58]).

**Switch on:** Project Settings > Rendering > Direct Lighting > MegaLights. The setting is only visible when Support Hardware Ray Tracing is on ([doc][megalights]). Key: `r.MegaLights.EnableForProject=True`, default 0 ([web][ud-ml]).

**Needs:** hardware ray tracing, SM6 and wave operations ([doc][megalights]).

**What it does.** It handles all local lights at an almost constant cost, so all lights can have shadows ([doc][megalights]). Each light has Allow MegaLights and MegaLights Shadow Method (Default, Ray Tracing, Virtual Shadow Map). Default means Ray Tracing.

**Limits**

- Directional lights are off by default (`r.MegaLights.DirectionalLights 1` switches them on). Epic recommends normal deferred light and Virtual Shadow Maps for the sun, and MegaLights only for dim directional lights such as moonlight ([doc][megalights]).
- "Water, Clouds, Heterogenous Volumes and Local Volumetrics aren't supported" ([doc][megalights]).
- Shadow quality depends on the simplified ray tracing meshes ([doc][megalights]).
- Alpha-masked surfaces only get correct shadows from screen traces. `r.MegaLights.HardwareRayTracing.EvaluateMaterialMode 1` adds them to ray tracing at a noticeable cost ([doc][megalights]).
- Light functions need the Light Function Atlas ([doc][megalights]).
- Keep the range of lights short and do not place lights inside geometry, or noise and ghosting appear ([doc][megalights]).

**Variables** ([doc][megalights])

| Variable | Use |
|---|---|
| `r.MegaLights.Allowed 0` | off for one quality level or device profile |
| `r.MegaLights.NumSamplesPerPixel`, `r.MegaLights.DownsampleMode` | the two main quality settings |
| `r.LightCulling.LightAttenuationFalloff`, `r.LightCulling.MinSampleWeight` | cut weak lights earlier. Names are new in 5.9. |
| `r.MegaLights.HardwareRayTracing.FarField` | shadows beyond the ray tracing scene. Goes into `DefaultEngine.ini` and needs HLOD1. |
| `r.MegaLights.SimpleLightMode` | 2 handles all Niagara light particles, 0 none |
| `r.MegaLights.Volume.GridPixelSize`, `r.MegaLights.Volume.GridSizeZ` | light in fog |
| `r.MegaLights.FrontLayerTranslucency.SpecularOnly` | cheaper light on glass |
| `r.MegaLights.Visualize 1`, `r.MegaLights.Debug 1` | find missing shadows |

The values of each quality level stand in the shadow quality group of `Engine\Config\BaseScalability.ini` ([doc][megalights]). `r.MegaLights.Supported=0` removes all MegaLights shaders and was added in 5.8 ([olddoc][rn58]). Section 9 lists three known bugs.

### 5.4 Virtual Shadow Maps

**Label:** no label on the [page][vsm]. The page says that they "are still actively being developed" and are targeted at high-end desktops and new consoles. The project settings page still prints "Virtual Shadow Maps (Beta)" ([doc][rendset]).

**Switch on:** Project Settings > Rendering > Direct Lighting > Shadow Map Method, or `r.Shadow.Virtual.Enable=1`. New projects use them by default ([doc][vsm]).

**Needs:** DirectX 12 with SM 6.6 atomics ([doc][vsm]).

**Limits and cost**

- Pages of the shadow map are cached. A moving light redraws all of its pages. World Position Offset, Pixel Depth Offset and skeletal animation redraw their pages in every frame ([doc][vsm]). This matters for a moving sun and for trees in the wind.
- Per object: World Position Offset Disable Distance and Shadow Cache Invalidation Behavior (Auto, Always, Rigid, Static) reduce the redraws ([doc][vsm]).
- Large shadow casters such as buildings must be Nanite meshes ([doc][vsm]).

**Variables**

| Variable | Use | Source |
|---|---|---|
| `r.Shadow.Virtual.SMRT.RayCountDirectional`, `.RayCountLocal` | soft shadows, 8 rays at Epic. 0 gives hard shadows. | [doc][vsm] |
| `r.Shadow.Virtual.SMRT.SamplesPerRayDirectional`, `.SamplesPerRayLocal` | 4 to 8 work well | [doc][vsm] |
| `r.Shadow.Virtual.ResolutionLodBiasDirectional`, `.ResolutionLodBiasLocal` | resolution. There are also versions with `Moving` at the end. | [doc][vsm] |
| `r.Shadow.Virtual.ProjectionResolutionScale` | new in 5.9, 0.1 to 1, default 1 | [doc][rn59] |
| `r.Shadow.Virtual.Cache 0` | cache off, for tests | [doc][vsm] |
| `r.Shadow.Virtual.Stats 1` | shows the page counters | [doc][vsm] |

### 5.5 Hardware ray tracing and ray-traced shadows

**Label:** no label on the [page][hwrt]. Single parts are marked experimental there: Vulkan ray tracing, switching ray tracing at run time, and hair in ray tracing.

**Switch on**

```ini
[/Script/Engine.RendererSettings]
r.SkinCache.CompileShaders=1
r.RayTracing=True
r.RayTracing.RayTracingProxies.ProjectEnabled=True
```

- When someone ticks the setting in the editor, **a pop-up asks to switch on the skin cache** ([doc][hwrt]). A script never sees that question, so it must write both lines.
- The 5.9 pages call the setting "Skin Cache Shader Support" and say to choose "an option that includes skin cache shaders" ([doc][pt]). Older pages say "Support Compute Skin Cache". It is now probably a list instead of a check box. A user saw that the 5.8 editor wrote `r.SkinCache.CompileShaders=1` after the pop-up was answered with Yes ([web][gh-ml]). Use the same line.
- The skin cache variable is 0 by default ([doc, old data][cvars]). With ray tracing on and the variable left at 0, the process ends with **exit code 3** after two seconds. The log says: "Ray tracing requires skin cache to be enabled. Set r.SkinCache.CompileShaders>=1." A user tested this on 5.8 with an editor in `-RenderOffScreen` mode ([web][gh-ml]). I have no test on 5.9.
- The project must target SM6 ([doc][hwrt]).
- The skin cache has a memory limit for the whole scene, `r.SkinCache.SceneMemoryLimitInMB`. It is 128 MB ([doc, old data][cvars]) and has the same value in the logs of 5.6 and 5.7.4 ([web][log574]). Raise it for a street with many people, and check whether everybody still appears in reflections (my recommendation).

**Hardware Ray Tracing Mode.** Each platform has its own setting under Project Settings > Platforms > Windows > Hardware Ray Tracing Mode ([doc][rt-perf]):

| Mode | Meaning |
|---|---|
| Disabled | no ray tracing |
| Inline | only passes without material shaders, for example Lumen with the surface cache. **No hit lighting.** |
| Simplified Material | inline passes and simple material shaders for parts of Lumen |
| Full | every feature |

Hit lighting and the Path Tracer need Full (my conclusion from the table). The ini key for Windows is not documented. In the posted file the Linux section contains `RayTracingMode=Disabled` ([web][f-ini]), so the key is probably also `RayTracingMode` under `[/Script/WindowsTargetPlatform.WindowsTargetSettings]`. Check it on the PC:

```powershell
Select-String -Path "$UE\Engine\Config\*.ini","$UE\Engine\Config\Windows\*.ini" -Pattern "RayTracingMode"
```

**Ray-traced shadows (old method).**

- "Legacy RT shadows are officially deprecated by Megalights. The feature remains available, but will likely be removed for UE6" ([doc][rn59]).
- The project setting is Ray Traced Shadows (`r.RayTracing.Shadows`, default 0 ([web][ud-rts])). Each light has Cast Ray Traced Shadows with Disabled, Use Project Setting and Enabled ([doc][hwrt]).
- `r.RayTracing.Shadows.Supported` is new in 5.9 and can prevent the compilation of the shaders ([doc][rn59]). Its default is unclear. The notes also say that old ray tracing features "are not compiled in by default", but the upgrade list names only ambient occlusion, translucency and skylight. A third-party guide says that ray-traced shadows are off unless the variable is set ([web][uc]). Write the value explicitly.
- For the sun use Virtual Shadow Maps, for all other lights MegaLights.

**Variables**

| Variable | Default | Source |
|---|---|---|
| `r.RayTracing.Culling.Radius` | 30000 (300 m) | [doc][rt-perf] |
| `r.RayTracing.Culling.Angle` | 1 degree | [doc][rt-perf] |
| `r.RayTracing.DynamicGeometry.MaxUpdatePrimitivesPerFrame` | start with 10,000 to 30,000 | [doc][rt-perf] |
| `r.RayTracing.UseReferenceBasedResidency` | on | [doc][rt-perf] |
| `r.RayTracing.ResidentGeometryMemoryPoolSizeInMB` | not given | [doc][rt-perf] |
| `r.RayTracing.Enable` | 1. Switches ray tracing at run time, experimental. The start value goes into `WindowsEngine.ini`. | [doc][hwrt] |
| `r.RayTracing.Geometry.*` | one switch for each kind of geometry, for measuring | [doc][rt-perf] |

The same page has a tip about the open world City Sample, a city with many reflecting surfaces: the culling radius was "increased to 15000" (150 m) and the angle reduced to 0.5 ([doc][rt-perf]). The word "increased" does not fit the default of 30000 on that page, so the tip is probably from an older version. Start with the default radius and test the smaller angle (my recommendation).

When ray tracing proxies are used, Platforms > Windows > Generate Nanite Fallback Meshes can be switched off to save memory. Meshes that Niagara reads need Allow CPUAccess then ([doc][rt-perf]).

### 5.6 Substrate

**Label:** the [main page][substrate] has the **Beta** banner. The [overview page][substrate-over] has no label. The notes of 5.7 called it production-ready and enabled by default for new projects ([olddoc][rn57]). The Path Tracer page still says "Substrate is experimental and still actively being developed" ([doc][pt]). The help text of the variable says "Beta" ([web][ud-sub]).

**Is it on by default now?** Yes for a project that the editor creates: "Substrate is enabled by default for any newly created project." No for existing projects, unless their settings opt in ([doc][substrate-over]). The variable `r.Substrate` itself is 0 ([web][ud-sub]). A project folder that a script writes counts as a project without the line. So write `r.Substrate=True` or `r.Substrate=False`.

**Two storage formats** ([doc][substrate-over])

| | Blendable GBuffer (0, see 4.1) | Adaptive GBuffer (1, not confirmed) |
|---|---|---|
| Aim | speed, 60 Hz projects. Default for new projects. | visual quality |
| Cost | same as without Substrate | depends on the materials on the screen |
| Cooking time | no extra time | about 15 % more |
| Decals | works with and without DBuffer | forces DBuffer decals |
| Platform | all | SM6 on Windows |

**Notes**

- Old materials keep working. The engine converts them when it compiles the shaders, and the asset does not change ([doc][substrate-over]). Materials made by script with the normal material node therefore also work.
- **Conversion is a one-way street.** A material that was converted to Substrate nodes cannot be turned back. It is drawn black in a project without Substrate ([doc][substrate-over]). The scripts should therefore build materials with the normal nodes until the decision for Substrate is final (my recommendation).
- The Blendable format does not support haziness, glints, F90 and per-pixel diffusion for skin ([doc][substrate-over]).
- `r.Substrate.BytesPerPixel` is 80 by default. A more complex material is simplified automatically ([doc][substrate-over]).
- Epic names the vertical layer operator as "ideal for creating car paints, wood varnishes, and wetness on a surface" ([doc][substrate-over]).
- Start with format 0. Test format 1 when car paint and wet roads are being tuned.

### 5.7 Temporal Super Resolution, anti-aliasing and dynamic resolution

**Label:** [no label][tsr].

**Switch on:** Anti-Aliasing Method, `r.AntiAliasingMethod=4` ([doc][tsr]). It works on SM5 and SM6 and with every graphics card ([doc][tsr]).

**Limits**

- A screen percentage below 50 % is only sensible for displays above 4K or for exceptions with dynamic resolution ([doc][tsr]).
- Splats, some particles and other things without motion vectors leave trails (see 5.24).

**Variables**

| Variable | Use | Source |
|---|---|---|
| `r.ScreenPercentage` | internal resolution | [doc][tsr] |
| `sg.AntiAliasingQuality` | 0 to 4 | [doc][tsr] |
| `r.TSR.History.ScreenPercentage` | 200 at Epic and Cinematic. 100 saves memory and time. | [doc][tsr] |
| `r.TSR.ShadingRejection.Flickering` | on from High | [doc][tsr] |
| `r.TSR.ShadingRejection.Flickering.FrameRateCap` | 60 | [doc][tsr] |
| `r.TSR.ThinGeometryDetection` | 0. Nanite Foliage switches it on automatically. | [doc][tsr-thin] |
| `r.TSR.Visualize` | debug views | [doc][tsr] |

**Dynamic resolution** ([doc][dynres]): `r.DynamicRes.OperationMode` 0 off, 1 depends on the user settings, 2 always on. `SetDynamicResolutionEnabled(true)` in `UGameUserSettings` switches it on in mode 1. Limits are `r.DynamicRes.MinScreenPercentage` (50), `r.DynamicRes.MaxScreenPercentage` (100) and `r.DynamicRes.FrameTimeBudget` (33.3 ms). The same page contradicts itself about Windows: its table of platforms has "PC/Win64 (DX12 and Vulkan)", but its questions and answers say "only supported for Xbox One, PlayStation 4, and Nintendo Switch". So test on the PC first whether it changes the resolution at all.

For automatic screenshots keep `r.ScreenPercentage` at 100 and dynamic resolution off, or the pictures cannot be compared (my recommendation).

### 5.8 Path Tracer

**Label:** [no label][pt].

**Needs** ([doc][pt]): Windows 10 1809 or later, a card with DXR, DirectX 12, SM6, Support Hardware Ray Tracing, the skin cache and the setting Path Tracing (`r.PathTracing=True`).

**Use in the game:** reference pictures to compare with the real-time picture. From C++, Blueprint or Python: `UKismetRenderingLibrary::EnablePathTracing(bool)` and `RefreshPathTracingOutput()` ([doc][py-rend]). The console way is `ShowFlag.PathTracing 1`.

**Limits** ([doc][pt])

- Moving objects, animated people and effects blur in the viewport. The Movie Render Queue solves this. A high-resolution screenshot in a **size that differs from the viewport** also works, because it takes all samples without letting time run.
- Hair, Single Layer Water and Substrate are called experimental in the text.
- Very bright base colours make indoor pictures slow. Keep the base colour below 0.8.
- Heavy hair can cause a graphics card time-out. Lower `r.HairStrands.RaytracingProceduralSplits` (default 4).

**Reference picture without a click** ([doc][pt]): set `r.HighResScreenshotDelay` to the same number as Samples Per Pixel, then run `HighResShot 3840x2160` (syntax: [doc][cmds]). Leave `r.PathTracing.ProgressDisplay` at 1. If the progress bar is missing in the picture, all samples are done.

**Settings and variables:** the post process volume has Max Bounces, Samples Per Pixel, Max Path Intensity and Denoiser ([doc][rt-ppv]). The plugin `NNEDenoiser` is on by default ([doc][pt]). `r.PathTracing.Denoiser.Name` chooses the denoiser, `r.PathTracing.ApproximateCaustics` is 1 ([doc][pt]). Against time-outs lower `r.PathTracing.DispatchSize` (2048) ([doc, old data][cvars]).

### 5.9 Sky Atmosphere

**Label:** [no label][sky].

**Switch on**

1. Place a Sky Atmosphere actor and a Directional Light with **Atmosphere Sun Light** on. With two directional lights, set Atmosphere Sun Light Index to 0 for the sun and 1 for the moon ([doc][sky]). In C++ the fields are `bAtmosphereSunLight` and `AtmosphereSunLightIndex` ([doc][api-dir]).
2. Place a Sky Light with Real Time Capture (`bRealTimeCapture`, `SetRealTimeCapture(bool)`) ([doc][api-skylight]), so that the light of the sky follows the time of day.
3. Place an Exponential Height Fog. To let the atmosphere colour the fog, switch on Support Sky Atmosphere Affecting Height Fog and set the fog's inscattering colours to black ([doc][sky]). The key is `r.SupportSkyAtmosphereAffectsHeightFog`, default 1 ([doc, old data][cvars]).

**Limits:** a sky dome mesh needs the material flag Is Sky ([doc][sky]).

**Variables** ([doc][sky])

| Variable | Use |
|---|---|
| `r.SkyAtmosphere.FastSkyLUT` | 0 gives film quality and is slower |
| `r.SkyAtmosphere.AerialPerspectiveLUT.FastApplyOnOpaque` | 0 gives film quality and is slower |
| `r.SkyAtmosphere.FastSkyLUT.Width`, `.Height` | raise when sun shafts look blocky. Epic suggests 256 as a start with cloud shadows ([doc][cloud]). |
| `r.SkyAtmosphere.AerialPerspectiveLUT.Width` | fog on objects |
| `r.SkyAtmosphere.SampleCountMax` | upper limit of the samples |

### 5.10 Volumetric Clouds

**Label:** [no label][cloud].

**Switch on:** place a Volumetric Cloud actor with a material of the Volume domain. Switch on Cast Cloud Shadows on the sun for cloud shadows on the ground and for sun shafts ([doc][cloud]).

**Limits**

- Epic recommends only one octave of multiple scattering for games ([doc][cloud]).
- `r.PostProcessing.PropagateAlpha` together with alpha holdout forces the expensive way ([doc][cloud]).
- MegaLights do not light clouds ([doc][megalights]).

**Variables** ([doc][cloud])

| Variable | Use |
|---|---|
| `r.VolumetricRenderTarget.Mode` | 0 recommended and right for flying through clouds, 1 sharper for views from the ground, 2 sharp but no crossing with solid meshes |
| `r.VolumetricRenderTarget 0` | film quality, full resolution |
| `r.VolumetricCloud.ViewRaySampleMaxCount` | samples along the view |
| `r.VolumetricCloud.ReflectionRaySampleMaxCount` | samples in reflections |
| `r.VolumetricCloud.Shadow.ReflectionRaySampleMaxCount` | shadow samples in reflections |
| `r.VolumetricCloud.SampleMinCount`, `r.VolumetricCloud.DistanceToSampleMaxCount` | samples near the camera |

### 5.11 Volumetric Fog

**Label:** [no label][vfog].

**Switch on:** the checkbox Volumetric Fog on the Exponential Height Fog. In C++ it is `bEnableVolumetricFog` ([doc][api-fog]).

**Limits**

- **It is off at the shadow quality levels Low and Medium** ([doc][vfog]).
- Fast lights such as headlights and muzzle flashes leave trails. Set their Volumetric Scattering Intensity to 0 ([doc][vfog]).
- Point and spot lights with Cast Volumetric Shadow cost about three times more ([doc][vfog]). Lights that use MegaLights light the fog through MegaLights ([doc][vfog]).
- The page lists as not supported: IES profiles, light functions on rect lights, distance field shadows, and Source Radius ([doc][vfog]).
- Translucent materials calculate fog at the corners of the mesh. Switch on Compute Fog Per-Pixel for large flat glass or water ([doc][vfog]).

**Sun shafts without thick fog:** keep the density low, raise Volumetric Scattering Intensity of the sun, and set Scattering Distribution to nearly 0.9 ([doc][vfog]).

**Variables:** `r.VolumetricFog.GridSizeZ` (more slices) ([doc][vfog]), `r.VolumetricFog.GridPixelSize` (8) ([doc, old data][cvars]), `r.VolumetricFog.InjectRayTracedLights` (0) ([doc][hwrt]).

### 5.12 Local Fog Volumes

**Label:** [no label][lfv].

**Switch on:** the setting Support Local Fog Volumes (`r.SupportLocalFogVolumes`, default 1 ([web][ud-lfv])), then place the actor. For fog on glass and water also Local Fog Volume Apply on Translucent (`r.LocalFogVolume.ApplyOnTranslucent`, default 0). Both need an editor restart ([doc][lfv]).

**Limits:** the shape is a sphere with one uniform scale. There are no shadows inside, unless Volumetric Fog is on. At most 32 volumes count in one view ([doc][lfv]).

**Variables** ([doc][lfv]): `r.LocalFogVolume.TileMaxInstanceCount` 32, `r.LocalFogVolume.TilePixelSize` 128, `r.LocalFogVolume.RenderIntoVolumetricFog` 1, `r.LocalFogVolume.GlobalStartDistance` 1000 cm, `r.LocalFogVolume.MaxDensityIntoVolumetricFog` 0.01, `r.LocalFogVolume.TileDebug` 0.

**Use:** mist over the swamp and the water, steam, smoke in one place. It is cheap compared with Volumetric Fog.

### 5.13 Heterogeneous Volumes

**Label:** [**Experimental**][hv], and so are [Sparse Volume Textures][svt]. The notes of 5.7 had called them Beta ([olddoc][rn57]).

**Switch on:** place a Heterogeneous Volume actor and give it a material that reads a Sparse Volume Texture (made from a VDB file). Two project settings exist: Shadow Casting and Composite with Translucency (restart) ([doc][hv]). Their keys are probably `r.HeterogeneousVolumes.Shadows` and `r.Translucency.HeterogeneousVolumes`. Both are 0 in the 5.7.4 log ([web][log574]).

**Limits:** shadows on the world and indirect light are experimental. MegaLights does not support them ([doc][megalights]).

**Variables** ([doc][hv]): `r.HeterogeneousVolumes.DownsampleFactor`, `.MaxStepCount`, `.Shadows.Resolution`, `.IndirectLighting`, and `.OrthoGrid.*` and `.FrustumGrid.*` for the Path Tracer (shading rate 4 for the game, 1 for film). `r.HeterogeneousVolumes.Allowed` belongs to the effects quality since 5.8. The 5.8 notes write `.Allow` ([olddoc][rn58]), but the engine log shows `.Allowed` ([web][log580]).

**Use:** only single hero smoke columns. For normal smoke use Niagara sprites.

### 5.14 Light units and auto exposure

**Label:** no label on [light units][units] and [auto exposure][ae].

**Units** ([doc][units])

| Light | Unit |
|---|---|
| Directional Light | lux |
| Sky Light, emissive materials | cd/m² |
| Point, Spot, Rect Light | Unitless, Candelas (default), Lumens, EV, Nits. 1 cd = 625 unitless. |

- Real units only work for lights with Inverse Squared Falloff ([doc][units]).
- Setting: Project Settings > Rendering > Default Settings > Light Units ([doc][units]). Key: `r.DefaultFeature.LightUnits` 0, 1 or 2 ([web][ud-lu]).
- In code set the unit on every light, so that the project default does not matter: `ULocalLightComponent::SetIntensityUnits(ELightUnits NewIntensityUnits)` ([doc][api-local]). The type has Unitless, Candelas, Lumens, EV and Nits ([doc][api-lu]).

**Exposure** ([doc][ae])

```
Exposure = 1 / (2 ^ (EV100 + ExposureCompensation))
EV100 = log2(Aperture^2 / ShutterSpeed * 100 / ISO)
```

- **Extended range:** the setting "Extend default luminance range in Auto Exposure settings" (`r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True`) lets real sun values such as 100,000 lux work. Min Brightness and Max Brightness become Min EV100 and Max EV100.
- **Decide this at the start.** Changing it later "will break existing exposure configurations" ([doc][units]).
- Equal values for Min EV100 and Max EV100 switch the adaptation off ([doc][ae]). That is useful for repeatable screenshots.
- Local Exposure "should always be set up when using Lumen Global Illumination" ([doc][ae]). The posted project file has 0.8 for both contrast values ([web][f-ini]).
- The tone curve is a new project setting in 5.9 ([doc][rn59]). Values are Filmic 0, StandardACES 1, Default 2 ([doc][api-tone]).
- Since 5.8 a warning appears on the screen when the exposure leaves the supported range ([olddoc][rn58]).

### 5.15 Hair strands (Groom)

**Label:** [no label][groom]. The Hair Card Generator is Experimental ([doc][exp]).

**Switch on** ([doc][groom-setup])

- Support Compute Skin Cache in the project settings.
- Plugins in the `.uproject` file: `HairStrands` for rendering and `AlembicHairImporter` for importing. Both are off by default. Restart.

```json
{ "Name": "HairStrands", "Enabled": true },
{ "Name": "AlembicHairImporter", "Enabled": true }
```

**Needs and limits**

- Strands run on Windows with DirectX 11, DirectX 12 or Vulkan ([doc][groom-platform]).
- Epic expects 30 pictures per second or more for one person's hair at 1080p. The page names the card "RTX-2090Ti", which does not exist; it probably means the RTX 2080 Ti ([doc][groom-platform]). Use strands only for people near the camera. The levels of detail go from strands to cards to meshes.
- Hair does not support static lighting ([doc][groom-platform]).
- Materials need the Hair shading model and the flag Use with Hair Strands ([doc][groom-mat]).
- Hair in ray tracing is experimental ([doc][hwrt]).

**Variables**

- Switches, all 1 by default: `r.HairStrands.Enable`, `.Strands`, `.Cards`, `.Meshes`, `.Simulation`, `.Binding` ([doc, old data][cvars]).
- Quality: `r.HairStrands.Visibility.MSAA.SamplePerPixel` 4, `r.HairStrands.SkyLighting.SampleCount` 16, `r.HairStrands.DeepShadow.Resolution` 2048 ([doc, old data][cvars]).
- Savings: `r.HairStrands.SkyAO 0`, `r.HairStrands.SkyLighting.IntegrationType 2` (one fast sample), `r.HairStrands.Raytracing 0`, `r.HairStrands.Shadow.CastShadowWhenNonVisible 0` ([doc][groom-scal]).

### 5.16 Skin and eyes

**Label:** [no label][sss].

- Use the shading model Subsurface Profile for skin. Epic calls it the highest quality model for human skin ([doc][shading]). Give the material a Subsurface Profile asset.
- The Opacity input sets how much light scatters. Metallic is not available ([doc][sss]).
- Enable Burley in the profile gives more accurate results for high-end skin ([doc][sss]).
- Start values: Roughness about 0.4 and Specular 0.35 ([doc][skin]).
- A scene can use at most 255 profiles ([doc][sss]).
- Skin at full resolution needs a 64-bit scene colour format with alpha. The default FloatRGBA is right ([doc][sss]).
- Epic does not recommend building an eye material without much experience. Use the eye from Epic's Digital Humans sample or a MetaHuman ([doc][shading]).

**Variables:** `r.SSS.Scale` (0 is off), `r.SSS.SampleSet`, `r.SSS.Checkerboard` ([doc][sss]); `r.SSS.HalfRes`, `r.SSS.Quality`, `r.SSS.Burley.Quality` ([doc, old data][cvars]).

### 5.17 Water

**Label:** [no label][water]. The plugin file itself says Experimental in 5.5 to 5.8 and is off by default ([web][ud-water]). Check the 5.9 file on the PC (section 11). In 5.9 the plugin still lies in the folder `Engine\Plugins\Experimental\Water` ([doc][api-water]).

**Switch on**

```json
{ "Name": "Water", "Enabled": true }
```

Then restart ([doc][water]). A level needs one **Water Zone** actor. Without it no water surface appears ([doc][water-mesh]). Rivers, lakes and oceans are spline actors.

**Limits**

- Water is not in the ray tracing scene. `r.RayTracing.Geometry.Water` is 0 by default ([doc][water-scal]). So water does not appear in the reflection of a car mirror (my conclusion).
- MegaLights and the Lumen World Cache do not support water ([doc][megalights], [web][lwc]).
- The underwater effect needs Generate Collision on the water body ([doc][water-mesh]).
- Materials need the flag Used with Water ([doc][water-mesh]).
- 5.9 fixed a Niagara function that searched the nearest water body and was unreliable with World Partition ([doc][rn59]).

**Material:** the shading model is Single Layer Water, with blend mode Opaque or Masked. The node Single Layer Water Material has the inputs Scattering Coefficients, Absorption Coefficients, PhaseG and Color Scale Behind Water ([doc][slw]).

**Floating boats:** the Buoyancy component uses spheres (pontoons). The mesh must be the root component, simulate physics, and have a fixed Mass (kg) ([doc][water-buoy]).

**Variables** ([doc][water-scal])

| Variable | Default | Use |
|---|---|---|
| `r.Water.WaterMesh.LODCountBias`, `.TessFactorBias`, `.LODScaleBias` | 0 | density of the water mesh |
| `r.Water.WaterMesh.LODMorphEnabled` | 1 | smooth steps |
| `r.Water.EnableUnderwaterPostProcess` | 1 | underwater look |
| `r.Water.EnableShallowWaterSimulation` | 1 | ripples around objects |
| `r.Water.ShallowWaterRenderTargetSize` | 1024 | their resolution |
| `r.Water.ShallowWaterMaxDynamicForces` | 6 | boats and swimmers at the same time |
| `r.Water.ShallowWaterMaxImpulseForces` | 3 | bullets and splashes at the same time |
| `r.Water.OverrideWavesTime` | -1 | a value from 0 up freezes the waves at that time, good for repeatable screenshots |

### 5.18 Wet surfaces and rain

**There is no 5.9 page about rain, wetness or weather.** I searched the table of contents and the text of about 550 pages (`tested`). The documentation mentions wetness in these places only:

| Building block | What the page says |
|---|---|
| Substrate vertical layer | "ideal for creating car paints, wood varnishes, and wetness on a surface". Coverage Weight lets a puddle fade out at its edge ([doc][substrate-over]). |
| Material Parameter Collection | global values for all materials, for example snow amount or wetness. At most 1024 single values and 1024 vectors in one collection, and at most two collections in one material ([doc][mpc]). |
| Decals | wet layers through a mask in screen space ([doc][decal-actors]) |
| Niagara collisions on the graphics card | The depth buffer is the cheap way, with low accuracy. A particle that leaves the screen disappears at once. The way with ray tracing is experimental ([doc][niagara-rt]). |

**Approach for the game** (my proposal, not from a page):

1. One collection `MPC_Weather` with the values Rain, Wetness and PuddleLevel. C++ changes them over time.
2. Every ground and building material reads Wetness. It lowers Roughness, darkens Base Color, and flattens the normal in puddles. A height map decides where puddles stand.
3. A camera-bound Niagara emitter for the rain with collisions against the depth buffer, and a splash emitter on the ground.
4. A top-down depth capture or a height field as a roof mask, so that it does not rain inside.
5. Lumen reflections make wet roads mirror the lights. Keep Roughness below 0.4 there, because Lumen traces dedicated reflection rays only below that value by default ([doc][lumen-perf]).

### 5.19 Decals

**Label:** no label on the [overview][decals] and [material][decal-mat] pages.

- DBuffer decals are the default for all UE5 projects (`r.DBuffer`, default 1) ([doc][decal-mat]). They force a full depth pass first ([doc, old data][cvars]).
- Material: domain Deferred Decal, blend mode Translucent or Alpha Composite. **Modulate compiles without an error and silently becomes Translucent** ([doc][decal-mat]).
- The receiving material decides with Decal Response what it accepts. The default is Color Normal Roughness ([doc][decal-mat]).
- Each component has Receives Decals ([doc][decal-mat]). Switch it off on cars and people, so that road markings do not paint them.
- Mesh decals (road markings as thin meshes) have no sort order ([doc][mesh-decals]). A mesh decal cannot be a Nanite mesh itself, because its material is translucent. Nanite surfaces can receive projected decals ([doc][nanite]).
- Many different Sort Order values cost performance ([doc][decal-actors]).

**Variables** ([doc, old data][cvars]): `r.Decal.FadeScreenSizeMult` 1, `r.Decal.FadeDurationScale` 1, `r.Decal.StencilSizeThreshold` 0.1, `r.DecalDepthBias` 0.005.

### 5.20 Runtime virtual textures

**Label:** [no label][rvt].

**Switch on:** Project Settings > Rendering > Virtual Textures > Enable virtual texture support, then restart ([doc][rvt-quick]). Key: `r.VirtualTextures=True`, default 0 ([web][ud-vt]).

**Parts:** a Runtime Virtual Texture asset, a Runtime Virtual Texture Volume with bounds, a Runtime Virtual Texture Output node in the ground material, and a Sample node in the meshes that should blend in ([doc][rvt]).

**Limits**

- Objects that write into it should have the mobility Static. It is a cache and is not redrawn completely in every frame ([doc][rvt]).
- Use the YCoCg material type against colour banding. It needs 25 % more memory ([doc][rvt]).
- For a large world bake the low mip levels (Build in the volume), or far actors must stay loaded ([doc][rvt]).

**Memory:** Project Settings > Engine > Virtual Texture Pool. In a packaged game `r.VT.PoolAutoGrow` and `r.VT.PoolSizeScale` help, and `r.VT.Residency.Notify 1` shows when a pool is full ([doc][vt-pools]). `r.VT.MaxUploadsPerFrame` is 64 in the editor and 8 in the game ([doc][rvt]).

**Use:** blend roads, sand and rocks into the landscape, and store the wetness mask of the ground.

### 5.21 Gaussian Splats

**Label:** [**Experimental**][splat]. New in 5.9.

**Switch on:** `{ "Name": "GaussianSplat", "Enabled": true }` in the `.uproject` file. The name comes from the 5.9 Python API ([doc][py-splat]). In the editor the plugin asks for a confirmation of the experimental state ([doc][splat]), so the file is the better way.

**Limits** ([doc][splat-ref])

- No collision, no shadows, no light from the scene. They do not appear in Lumen, in reflections or in ray tracing.
- They do not write depth or motion vectors. They are drawn over glass and water.
- Splat actors are not sorted against each other.
- One asset must fit into 4 GiB, which is about 101, 63, 39 or 25 million splats for the colour degrees 0 to 3.
- File types: binary `.ply` and `.spz` ([doc][splat]).

**Use in this game:** none for now. The missing collision, lighting and reflections do not fit a day and night cycle.

### 5.22 HDR output

**Label:** [no label][hdr]. The page is marked as updated on 2026-12-18, but its text is old.

The page names these variables ([doc][hdr]). It does not say into which file they go; `[SystemSettings]` in `DefaultEngine.ini` is my proposal.

```ini
[SystemSettings]
r.AllowHDR=1
r.HDR.EnableHDROutput=1
; 3 = ACES 1000 nits PQ, 4 = ACES 2000 nits PQ
r.HDR.Display.OutputDevice=3
; 2 = Rec. 2020
r.HDR.Display.ColorGamut=2
```

- The better way is the user setting, because it asks the display first: `EnableHDRDisplayOutput(bool, int32 DisplayNits = 1000)` in `UGameUserSettings` ([doc][api-gus]).
- The page says that a borderless window or a window does not work for HDR, only exclusive fullscreen ([doc][hdr]). A paragraph on the same page says that DirectX 12 could extend this. Test it on the PC.
- Since 5.8 the brightness of the interface is 203 nits instead of 300 (`r.HDR.UI.Luminance`), and there are user settings for paper white and interface brightness ([olddoc][rn58]).
- Screenshots for the automatic checks should be made with HDR off (my recommendation).

### 5.23 Niagara and Niagara Fluids

**Label:** Niagara has [no label][niagara-scal]. [Niagara Fluids][nfluids] has no label, but the parent page [Fluid Simulation][fluidsim] is **Beta**, and the plugin was marked Beta in 5.5 to 5.8 ([web][ud-plug]).

**Niagara rules for performance** ([doc][niagara-scal])

- Use Effect Types to limit and remove effects for each quality level.
- Use pooling for short effects such as sparks and hits.
- Use fixed bounds, except for small effects that travel far, such as bullet traces.
- Avoid warm-up time. It causes stutter.
- Combine several looks into one emitter with several renderers, because every emitter costs time on the processor.

**Niagara Fluids:** plugin `NiagaraFluids`, off by default ([web][ud-plug]). 2D simulations suit games, 3D simulations suit single hero effects and films. Results can be baked into flipbooks ([doc][nfluids-ref]). "Fluids scenes can be graphically intensive, and may result in a GPU crash on Windows" ([doc][nfluids]). Bake fire and explosions into flipbooks and do not run 3D fluids in the game.

### 5.24 Motion vectors and motion blur

**Label:** [no label][mblur]. Epic has no page about motion blur in games. The page only explains the method for films.

- The engine stores one motion vector for each pixel. Shadows and reflections cannot be blurred ([doc][mblur]).
- **Velocity Pass** (`r.VelocityOutputPass`): 0 during the depth pass, 1 during the base pass, 2 after the base pass ([doc][api-vel]). The default is most likely 0: Epic's decal page ([doc][decal-mat]) and Epic's old list ([doc, old data][cvars]) say so, and the logs of 5.6 ([web][log56]) and 5.7.4 ([web][log574]) have 0 as well. Only the third-party list says 1 ([web][ud-vel]). Write the line if it matters.
- **Output Velocities Due to Vertex Deformation** (`r.Velocity.EnableVertexDeformation`, 2 is automatic) gives correct motion vectors for plants that move with World Position Offset ([doc][rendset]).
- Material flags: Has Pixel Animation for scrolling textures, Output Depth and Velocity for translucent materials. In Python they are `has_pixel_animation` and `output_translucent_velocity` ([doc][py-mat]).
- Single Layer Water writes motion vectors since 5.8 (`r.Water.SingleLayer.VelocityOutputPass`, default 1) ([olddoc][rn58]).

**Variables** ([doc, old data][cvars])

| Variable | Default | Meaning |
|---|---|---|
| `r.MotionBlurQuality` | 4 | 0 off, 1 low, 2 medium, 3 high, 4 very high. Belongs to the post process quality group ([doc][scal-ref]). |
| `r.MotionBlur.Amount` | -1 | -1 uses the post process volume. 0 switches blur off for screenshots. |
| `r.MotionBlur.Max` | -1 | longest blur in percent of the screen width |
| `r.MotionBlur.TargetFPS` | -1 | 0 follows the current frame rate |
| `r.MotionBlur.HalfResGather` | 0 | half resolution under strong motion |

In a post process volume the fields are `MotionBlurAmount`, `MotionBlurMax`, `MotionBlurTargetFPS` and `MotionBlurPerObjectSize` ([doc][api-pps]).

### 5.25 Translucency and glass

**Label:** no label on [ray tracing properties][rt-ppv] and [lit translucency][littrans]. Order-independent transparency (AVBOIT) is [**Experimental**][oit].

**Three ways to draw glass**

| Way | Set-up | Use |
|---|---|---|
| Normal glass with sharp reflections | Lighting Mode **Surface ForwardShading**, and High Quality Translucency Reflections in the project and in the post process volume | all car windows and shop windows |
| Thin tinted glass | Shading Model **Thin Translucent**, Lighting Mode Surface ForwardShading, node Thin Translucent Material ([doc][littrans]) | car side windows, bottles, sunglasses |
| Ray-traced glass | post process volume: Translucency Method = Ray Traced, with Max Primary Hit Events and Max Secondary Hit Events ([doc][rt-ppv]) | photo mode and close views, after measuring |

**Notes**

- Normal translucent surfaces take their light from a low-resolution volume. Its size is 64. Twice the size costs eight times more ([doc][littrans]). **The names on Epic's page are out of date.** The page writes `r.TranslucencyLightingVolumeDim`, `...InnerDistance` (1500) and `...OuterDistance` (5000 cm) ([doc][littrans]). The engine logs of 5.7.4 and 5.8 have a dot in the name: `r.TranslucencyLightingVolume.Dim`, `.Blur`, `.InnerDistance` and `.OuterDistance` ([web][log574], [web][log580]). `.Dim` belongs to the effects quality.
- Four project settings add light types to forward-shaded glass. All are 0 in the logs of 5.6 and 5.7.4 ([web][log574]): `r.Translucent.UsesRectLights`, `r.Translucent.UsesShadowedLocalLights`, `r.Translucent.UsesIESProfiles`, `r.Translucent.UsesLightFunctionAtlas`. Switch them on only when glass at night looks wrong, because they probably make the shader more expensive (my recommendation).
- The method Legacy Ray Tracing is deprecated and needs `r.RayTracing.Translucency.Supported=1` ([doc][rt-ppv]).
- Only the front layer of glass gets mirror reflections ([doc][lumen]).
- With Substrate, rough refraction makes the distortion pass more expensive ([doc][substrate-over]).
- 5.9.0 has a known bug with rect lights on Substrate glass with ray-traced translucency (section 9).

**AVBOIT (Experimental)** ([doc][oit])

```ini
[SystemSettings]
r.OIT.Method=1
r.AVBOIT.NonNanite=1
```

It sorts overlapping glass and smoke correctly. It needs SM6. Materials that read the scene colour behind them show the background twice. `r.AVBOIT.Support` is on by default, so every translucent material gets one more shader version even without the method. Epic gives `r.AVBOIT.Support=0` in `DefaultEngine.ini` to avoid that.

### 5.26 Planar reflections and car mirrors

**Planar reflections: no label, but they do not work with Lumen.** "Planar Reflections are composited in the same pass as Reflection Captures, which the renderer skips when Lumen Global Illumination and Reflections are enabled" ([doc][planar]). They also need Support global clip plane for Planar Reflections (`r.AllowGlobalClipPlane`, default 0) and a restart, and they draw the whole scene a second time ([doc][planar]).

**Car mirrors: Epic has no page about them** (`tested`). There are two ways.

**Way A: Lumen reflections (recommended for all cars).** "Hardware Ray Tracing is the only way to achieve high quality mirror reflections" ([doc][lumen-tech]).

- Material: Metallic 1, Roughness near 0.
- Ray Lighting Mode "Hit Lighting for Reflections" in the project or in a post process volume ([doc][reflenv]).
- `r.GBufferFormat=3` (High Precision Normals) and Use High Precision Tangent Basis on the mirror mesh reduce wobbling reflections ([doc][reflenv]).
- The mirror shows only what is in the ray tracing scene: simplified meshes, no water, and nothing beyond the culling radius.
- Spots in the mirror: raise Lumen Scene Lighting Quality. Small black objects: raise Lumen Scene Detail ([doc][lumen-tech]).

**Way B: one Scene Capture 2D (only for the car of the player, in the first-person view).** Each capture draws the scene once more.

| Field of `USceneCaptureComponent2D` ([doc][api-sc2d], [doc][api-sc]) | Value for a mirror |
|---|---|
| `TextureTarget` | for example 512 x 256 |
| `FOVAngle` | about 40 |
| `bCaptureEveryFrame` | true only while the player looks at the mirror. Otherwise call `CaptureScene()` every second or third frame. |
| `MaxViewDistanceOverride` | 15000 (150 m) |
| `LODDistanceFactor` | above 1 for simpler meshes |
| `HiddenActors` | the player's car, if it blocks the view |
| `bAlwaysPersistRenderingState` | true. Keeps the rendering state although not every frame is captured ([doc][api-sc]). |
| `PostProcessSettings` | Lumen surface cache resolution is already 0.5 for scene captures ([doc][lumen]). Switch off motion blur. |
| `CaptureSource` | `SCS_FinalColorLDR` for an unlit mirror material |

Mirror the picture in the material with U = 1 - U. The numbers in this table are my proposals.

### 5.27 PSO precaching and shader stutter

**Label:** [no label][pso].

**What it is.** The first use of a new combination of shaders can take 100 ms or more ([doc][pso-over]). Precaching creates these combinations early in the background. It is on by default ([doc][pso]).

**Rules for the game** ([doc][pso])

1. Keep the loading screen until the count is zero:

```cpp
#include "ShaderPipelineCache.h"
// true when no precompile job is waiting
const bool bReady = FShaderPipelineCache::NumPrecompilesRemaining() == 0;
```

   Blueprint and Python use `UKismetRenderingLibrary::NumPrecompilingPSOsRemaining` ([doc][py-rend]).
2. Epic expects less than one minute for the first start with an empty driver cache on a medium processor.
3. Precaching does not cover every case. A bundled cache can add the rest. Ray tracing combinations cannot be bundled ([doc][pso-bundle]).

**Variables** ([doc][pso]; default values partly [doc, old data][cvars])

| Variable | Use |
|---|---|
| `r.PSOPrecaching` | main switch, 1 |
| `r.PSOPrecache.ProxyCreationWhenPSOReady` | 1: an object waits until its shaders are ready |
| `r.PSOPrecache.ProxyCreationDelayStrategy` | 0 does not draw it meanwhile, 1 draws it with the default material |
| `r.PSOPrecache.GlobalShaders` | shaders of the engine |
| `r.pso.PrecompileThreadPoolPercentOfHardwareThreads` | 75. The engine cannot change it while the game runs. A lower value leaves more time for the game, but loading takes longer. |
| `r.PSOPrecache.KeepInMemoryUntilUsed` | keeps the newest ones in memory, helps on NVIDIA cards |
| `r.PSOPrecache.Validation` | 1 counts, 2 writes every miss into the log |
| `r.PSO.RuntimeCreationHitchThreshold` | 20 ms. Longer jobs count as stutter. |

**Test for stutter on the PC**

```
<Game>.exe -clearPSODriverCache -corelimit=8 -processaffinity=8 -ExecCmds="r.PSOPrecache.Validation 2"
```

`-clearPSODriverCache`, `-corelimit=n` and `-processaffinity=n` are from Epic's page. Use the first one in **every** test, or the driver cache of the last run hides the stutter ([doc][pso]). Set `r.PSOPrecache.Validation=2` better in an ini file, because it should be active from the start (my recommendation).

**Bundled cache** ([doc][pso-bundle])

```ini
; Config/DefaultEngine.ini
[DevOptions.Shaders]
NeedsShaderStableKeys=true

; Config/DefaultGame.ini
[/Script/UnrealEd.ProjectPackagingSettings]
bShareMaterialShaderCode=True
bSharedMaterialNativeLibraries=True
```

1. Set `r.ShaderPipelineCache.Enabled=1`. Package the game.
2. Play it with `-logPSO`. Files with the ending `.rec.upipelinecache` appear in `Saved\CollectedPSOs`.
3. Copy them and the `.shk` files from `Saved\Cooked\Windows\<Project>\Metadata\PipelineCaches` into one folder, for example `C:\PSOCache`.
4. Run the tool:

```
Engine\Binaries\Win64\UnrealEditor-Cmd.exe <Project> -run=ShaderPipelineCacheTools expand C:\PSOCache\*.rec.upipelinecache C:\PSOCache\*.shk C:\PSOCache\<Prefix>_<Project>_PCD3D_SM6.spc
```

5. Copy the `.spc` file to `Build\Windows\PipelineCaches` and package again.
6. The packaging log must contain `Wrote <N> binary PSOs` with N above 0. The game log must contain `Opened FPipelineCacheFile` with the same number of entries.

This is work for a later milestone. Precaching and the loading screen come first.

## 6. Scalability groups

### 6.1 The groups

There are twelve groups. The 5.9 type `FQualityLevels` in `Scalability.h` has one field for each ([doc][api-ql]). The matching console variables start with `sg.` ([doc, old data][cvars]). Each group except the resolution has five levels: **0 low, 1 medium, 2 high, 3 epic, 4 cinematic**. The default is 3 ([doc, old data][cvars]).

| Console variable | Section in the ini file | Setter in `UGameUserSettings` ([doc][api-gus]) | What it controls |
|---|---|---|---|
| `sg.ResolutionQuality` | no section, value 10 to 100 | `SetResolutionScaleValueEx(float)` | internal resolution in percent |
| `sg.ViewDistanceQuality` | `[ViewDistanceQuality@n]` | `SetViewDistanceQuality` | `r.ViewDistanceScale` ([doc][scal-ref]) |
| `sg.AntiAliasingQuality` | `[AntiAliasingQuality@n]` | `SetAntiAliasingQuality` | `r.TSR.*` ([doc][tsr]) |
| `sg.ShadowQuality` | `[ShadowQuality@n]` | `SetShadowQuality` | shadow maps, MegaLights ([doc][megalights]), Volumetric Fog ([doc][vfog]) |
| `sg.GlobalIlluminationQuality` | `[GlobalIlluminationQuality@n]` | `SetGlobalIlluminationQuality` | Lumen Global Illumination ([doc][lumen-perf]) |
| `sg.ReflectionQuality` | `[ReflectionQuality@n]` | `SetReflectionQuality` | Lumen Reflections ([doc][lumen-perf]) |
| `sg.PostProcessQuality` | `[PostProcessQuality@n]` | `SetPostProcessingQuality` | motion blur, depth of field, bloom ([doc][scal-ref]) |
| `sg.TextureQuality` | `[TextureQuality@n]` | `SetTextureQuality` | texture memory, anisotropic filtering ([doc][scal-ref]) |
| `sg.EffectsQuality` | `[EffectsQuality@n]` | `SetVisualEffectQuality` | light on translucency, refraction, detail mode ([doc][scal-ref]) |
| `sg.FoliageQuality` | `[FoliageQuality@n]` | `SetFoliageQuality` | density of grass and plants ([doc][scal-ref]) |
| `sg.ShadingQuality` | `[ShadingQuality@n]` | `SetShadingQuality` | hair, anisotropic materials ([web][log580]) |
| `sg.LandscapeQuality` | `[LandscapeQuality@n]` | `SetLandscapeQuality` | empty at Epic in 5.8 ([web][log580]) |

Pay attention to two names: the setter for effects is called `SetVisualEffectQuality`, and the setter for post processing is called `SetPostProcessingQuality`.

### 6.2 `Config/DefaultScalability.ini`

The engine's values stand in `Engine\Config\BaseScalability.ini`. A project changes them in `Config/DefaultScalability.ini` ([doc][scal-lyra]):

- A section has the name `[Group@Level]`. The level is a number from 0 to 3. The Cinematic level is written `@Cine` (Epic staff, 2016, [web][f-cine]).
- Each line is `variable=value`. A section with the same name changes or adds single variables, and the other lines of the engine stay valid.
- A line that starts with `-` removes a line of the engine. The rest of the line must be **exactly** the same as in `BaseScalability.ini`.
- For Windows only, use `Config/Windows/WindowsScalability.ini`.
- Lines that start with `PerfIndexThresholds` belong to the automatic benchmark.

Example (my proposal, the first two lines are a fix from a forum thread, see section 9):

```ini
; Config/DefaultScalability.ini

[GlobalIlluminationQuality@1]
; Medium: keep people and animals in ray tracing, or they lose their shadows
r.RayTracing.Geometry.SkeletalMeshes=1
r.MeshCardRepresentation.SkeletalMesh=1

[TextureQuality@3]
; megabytes; for a card with much memory
r.Streaming.PoolSize=6000

[TextureQuality@Cine]
r.Streaming.PoolSize=10000

[PostProcessQuality@Cine]
; moves a variable: first remove the engine's exact line, then write your own
;-r.BloomQuality=5
;r.BloomQuality=5
```

Copy `BaseScalability.ini` from the PC into the notes of the project before the first change. No page shows its 5.9 content.

### 6.3 Order of priority

A value with a higher number wins ([doc][scal-lyra]). Type only the name of a variable into the console, for example `r.ScreenPercentage`, and the engine prints the value and who set it last, in the form `= 123 LastSetBy: Constructor`. With a question mark after the name it prints the help text ([doc][cvcpp]).

The names and the order in this table are those of the enumeration `EConsoleVariableFlags` of 5.9 ([doc][api-ecvf]). The Lyra page lists only eleven of these sixteen steps ([doc][scal-lyra]).

| Number | Name | Where the value comes from |
|---|---|---|
| 1 | `SetByConstructor` | built into the engine |
| 2 | `SetByScalability` | scalability groups |
| 3 | `SetByGameSetting` | `GameUserSettings` |
| 4 | `SetByProjectSetting` | `[/Script/Engine.RendererSettings]` and similar sections in `DefaultEngine.ini` |
| 5 | `SetBySystemSettingsIni` | `[SystemSettings]` and `[ConsoleVariables]` in `DefaultEngine.ini` |
| 6 | `SetByPluginLowPriority` | plugins that are loaded or unloaded while the program runs |
| 7 | `SetByDeviceProfile` | device profiles |
| 8 | `SetByPluginHighPriority` | plugins, with a higher priority than device profiles |
| 9 | `SetByGameOverride` | important values from a subclass of `UGameUserSettings` |
| 10 | `SetByConsoleVariablesIni` | `Engine\Config\ConsoleVariables.ini` |
| 11 | `SetByHotfix` | later corrections that an online game receives |
| 12 | `SetByPreview` | platform preview in the editor |
| 13 | `SetByCommandline` | some command-line options; others use the priority of the console ([doc][api-ecvf]) |
| 14 | `SetByCode` | debugging tools |
| 15 | `SetByTemp` | temporary changes |
| 16 | `SetByConsole` | typed into the console |

What follows from this:

- A variable of a group in `DefaultEngine.ini` blocks the quality menu for this variable. The log then has the warning `was ignored as it is lower priority` (full text in 4.2).
- A value that was typed into the console, or sent with `-ExecCmds`, stays until the program ends. The quality levels cannot change it any more. Use a new process for each quality level in the automatic tests (my recommendation).
- Device profiles can set the groups, for example `+CVars=sg.PostProcessQuality=2`, and then change single variables ([doc][scal-lyra]).

### 6.4 Setting the quality while the game runs

```cpp
#include "GameFramework/GameUserSettings.h"

// Level: 0 low, 1 medium, 2 high, 3 epic, 4 cinematic
void ApplyGraphicsQuality(int32 Level)
{
    UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
    if (Settings == nullptr)
    {
        return;
    }
    Settings->SetOverallScalabilityLevel(Level);
    // Set the resolution after the overall level. No source says whether the level changes it
    // (unconfirmed: test on the PC first). This order is safe in both cases.
    Settings->SetResolutionScaleValueEx(100.0f);
    Settings->SetDynamicResolutionEnabled(false);
    Settings->SetFrameRateLimit(60.0f);   // 0 means no limit
    Settings->SetVSyncEnabled(false);
    Settings->ApplySettings(false);       // applies everything and writes GameUserSettings.ini
}
```

| Function (5.9, [doc][api-gus]) | Note |
|---|---|
| `static UGameUserSettings* GetGameUserSettings()` | the one object of the game |
| `SetOverallScalabilityLevel(int32)`, `GetOverallScalabilityLevel()` | all groups at once. -1 means mixed values. |
| `SetShadowQuality(int32)` and the other setters of 6.1 | one group |
| `SetResolutionScaleValueEx(float)`, `SetResolutionScaleNormalized(float)` | percent, or 0 to 1 |
| `SetScreenResolution(FIntPoint)`, `SetFullscreenMode(EWindowMode::Type)` | 0 fullscreen, 1 borderless window, 2 window ([doc][py-window]) |
| `SetVSyncEnabled(bool)`, `SetFrameRateLimit(float)`, `SetDynamicResolutionEnabled(bool)` | timing |
| `ApplySettings(bool bCheckForCommandLineOverrides)` | applies all and saves. `true` lets the command line win. |
| `ApplyNonResolutionSettings()`, `ApplyResolutionSettings(bool)` | one half each |
| `ConfirmVideoMode()`, `RevertVideoMode()` | "keep this resolution?" question |
| `RunHardwareBenchmark(int32 WorkScale, float CPUMultiplier, float GPUMultiplier)`, then `ApplyHardwareBenchmarkResults()` | finds good levels. Defaults are 10, 1.0 and 1.0 ([doc][py-gus]). |
| `EnableHDRDisplayOutput(bool, int32)`, `SetHDRPaperWhiteNits(float)`, `SetHDRUILuminanceSeparate(bool)`, `SetHDRUILuminanceNits(float)`, `SupportsHDRDisplayOutput()` | HDR, see 5.22 |
| `LoadSettings(bool)`, `SaveSettings()`, `SetToDefaults()` | file |

- Python has the same functions with small letters: `unreal.GameUserSettings.get_game_user_settings()`, `set_overall_scalability_level(3)`, `apply_settings(False)` ([doc][py-gus]).
- A game can have its own class with more settings. Derive from `UGameUserSettings` and write `GameUserSettingsClassName=/Script/<Module>.<ClassWithoutU>` under `[/Script/Engine.Engine]` in `DefaultEngine.ini` (section: [doc][scal-lyra]; key name: [doc][api-engine]; the form of the value stands in `BaseEngine.ini` and in Lyra of 5.4: [web][cvwiki]).
- Start values for new players stand in `Config/DefaultGameUserSettings.ini`. The player's own values are saved in `GameUserSettings.ini` on the PC ([doc][scal-lyra]).
- **The saved file lives on between two automatic runs.** A test that changed the quality therefore changes the next test. Set all values at the start of each test, or call `SetToDefaults()` first (my recommendation).

### 6.5 Real values

No Epic page shows the content of `BaseScalability.ini`. The engine logs from the forum do, because the engine writes each value that it sets into the log. The table joins three sources:

- **Low and Medium:** Epic's scalability page. It was updated in September 2025, but its values are old ([doc][scal-ref]). For example, it gives 0.03 for `r.Shadow.RadiusThreshold` at Epic, while the engine sets 0.01.
- **High:** a log of 5.6.0 ([web][log56]). A dash means that the log has no line for this level. The value is then probably the same as at Epic.
- **Epic:** a log of a packaged 5.8.0 game ([web][log580]). The logs of 5.8.3 and 5.8.4 have the same values, only `pcg.Quality` is missing there ([web][log584]).

An empty cell means that I found no value. The 5.9 values can differ. Copy the real file on the PC (section 8).

| Group | Variable | Low | Medium | High (5.6) | Epic (5.8) |
|---|---|---|---|---|---|
| ViewDistance | `r.ViewDistanceScale` | | | 0.8 | 1.0 |
| AntiAliasing | `r.TSR.History.ScreenPercentage` | | | 100 | 200 |
| Shadow | `r.Shadow.Virtual.MaxPhysicalPages` | | | 2048 | 4096 |
| Shadow | `r.Shadow.Virtual.ResolutionLodBiasDirectional` | | | 0.0 | -1.5 |
| Shadow | `r.Shadow.Virtual.SMRT.RayCountDirectional` | | | - | 8 |
| Shadow | `r.Shadow.Virtual.SMRT.RayCountLocal` | | | 4 | 8 |
| Shadow | `r.Shadow.RadiusThreshold` | 0.06 | 0.05 | 0.04 | 0.01 |
| Shadow | `r.VolumetricFog.GridPixelSize` | | | 16 | 8 |
| Shadow | `r.VolumetricFog.GridSizeZ` | | | 64 | 128 |
| Shadow | `r.MegaLights.NumSamplesPerPixel` | | | | 4 |
| Shadow | `r.MegaLights.DownsampleMode` | | | | 2 |
| Shadow | `r.MegaLights.FrontLayerTranslucency.SpecularOnly` | | | | 1 |
| Shadow | `r.MegaLights.Volume.GridPixelSize` | | | | 8 |
| Shadow | `r.MegaLights.Volume.GridSizeZ` | | | | 128 |
| GlobalIllumination | `r.Lumen.FinalGatherMethod` | | 0 ([doc][lumen-perf]) | | 1 |
| GlobalIllumination | `r.Lumen.ScreenProbeGather.DownsampleFactor` | | | 32 | 16 |
| GlobalIllumination | `r.LumenScene.DirectLighting.UpdateFactor` | | | 64 | 32 |
| GlobalIllumination | `r.LumenScene.Radiosity.UpdateFactor` | | | 128 | 64 |
| GlobalIllumination | `r.LumenScene.SurfaceCache.AtlasSize` | | | | 4096 |
| GlobalIllumination | `r.Lumen.HardwareRayTracing.HitLighting.Allowed` | | | | 1 |
| GlobalIllumination | `r.RayTracing.Geometry.SkeletalMeshes` | | 0 ([web][f-mlgi]) | | 1 |
| GlobalIllumination | `r.MeshCardRepresentation.SkeletalMesh` | | 0 ([web][f-mlgi]) | | 1 |
| Reflection | `r.Lumen.Reflections.DownsampleFactor` | | | 2 | 1 |
| Reflection | `r.Lumen.Reflections.MaxRoughnessToTraceForFoliage` | | | 0.2 | 0.4 |
| Reflection | `r.Lumen.TranslucencyReflections.FrontLayer.Allow` | | | 0 | 1 |
| PostProcess | `r.MotionBlurQuality` | 0 | 3 | 3 | 4 |
| PostProcess | `r.DepthOfFieldQuality` | 0 | 1 | - | 2 |
| Texture | `r.Streaming.PoolSize` (MB) | 200 | 400 | 800 | 1000 |
| Texture | `r.Streaming.LimitPoolSizeToVRAM` | | | 1 | 0 |
| Texture | `r.MaxAnisotropy` | 0 | 2 | 4 | 8 |
| Effects | `r.TranslucencyLightingVolume.Dim` | 24 | 32 | 48 | 64 |
| Effects | `r.DetailMode` | 0 | 1 | 1 | 3 |
| Effects | `r.HeterogeneousVolumes.MaxStepCount` | | | 96 | 256 |
| Effects | `fx.Niagara.QualityLevel` | | | 2 | 3 |
| Effects | `r.SkyAtmosphere.SampleCountMax` | | | 64 | 128 |
| Foliage | `foliage.DensityScale`, `grass.DensityScale` | 0 | 0.4 | 0.8 | 1.0 |
| Foliage | `pcg.Quality` | | | | 3 |
| Shading | `r.HairStrands.Visibility.MSAA.SamplePerPixel` | | | - | 4 |
| Shading | `r.HairStrands.SkyLighting.IntegrationType` | | | - | 2 |

What follows from this:

- **A texture pool of 1000 MB is small for a workstation card.** Raise `r.Streaming.PoolSize` in `DefaultScalability.ini` (example in 6.2).
- The group Shading holds the hair and the anisotropic materials. The group Landscape has no line at all at Epic in 5.8 ([web][log580]).
- The density of plants only changes when Enable Density Scaling is on for the plant type ([doc][scal-ref]).
- Low removes all grass. A player who hides in grass is then visible or not, depending on the quality. Do not use grass as a hiding place in the rules of the game ([doc][scal-dev] warns about this).

## 7. Exact names for scripts

All names are from the 5.9 Python reference unless the cell says something else. The page title of the Python reference is "Unreal Python 5.9 (Experimental)".

### 7.1 Nanite on a static mesh

```python
import unreal

sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
mesh = unreal.load_asset("/Game/Models/SM_House")

s = sub.get_nanite_settings(mesh)
s.enabled = True
s.shape_preservation = unreal.NaniteShapePreservation.PRESERVE_AREA   # for trees and hedges
s.fallback_target = unreal.NaniteFallbackTarget.RELATIVE_ERROR
s.fallback_relative_error = 1.0
sub.set_nanite_settings(mesh, s, apply_changes=True)

assert mesh.has_valid_nanite_data()
unreal.log(f"Nanite triangles: {mesh.get_num_nanite_triangles()}")
unreal.EditorAssetLibrary.save_loaded_asset(mesh)
```

The names of the class, the methods and the fields are documented ([doc][py-smes], [doc][py-nanite], [doc][py-sm]). I could not run the script.

| Object | Names |
|---|---|
| [`MeshNaniteSettings`][py-nanite] | `enabled`, `shape_preservation`, `keep_percent_triangles`, `trim_relative_error`, `fallback_target`, `fallback_percent_triangles`, `fallback_relative_error`, `generate_fallback`, `explicit_tangents`, `lerp_u_vs`, `max_edge_length_factor`, `position_precision`, `normal_precision`, `target_minimum_residency_in_kb`, `displacement_maps`, `displacement_uv_channel` |
| [`MeshRayTracingProxySettings`][py-rtproxy] | `enabled`, `fallback_target`, `fallback_percent_triangles`, `fallback_relative_error`, `foliage_over_occlusion_bias` |
| [`StaticMesh`][py-sm] | `nanite_settings`, `ray_tracing_proxy_settings`, `support_ray_tracing` |
| [`SkeletalMesh`][py-sk] | `nanite_settings`, `support_ray_tracing`, `ray_tracing_min_lod` |

The old name `b_preserve_area` was renamed to `shape_preservation` and is deprecated ([doc][py-nanite]). Old scripts need a change.

### 7.2 Materials

Fields of [`unreal.Material`][py-mat]: `blend_mode`, `material_domain`, `shading_model`, `two_sided`, `translucency_lighting_mode`, `refraction_method`, `material_decal_response`, `is_sky`, `has_pixel_animation`, `output_translucent_velocity`, `allow_front_layer_translucency`, `compute_fog_per_pixel`, `enable_tessellation`, `max_world_position_offset_displacement`, `used_with_nanite`, `used_with_skeletal_mesh`, `used_with_instanced_static_meshes`, `used_with_spline_meshes`, `used_with_hair_strands`, `used_with_niagara_sprites`, `used_with_niagara_ribbons`, `used_with_niagara_mesh_particles`, `used_with_heterogeneous_volumes`.

| Enumeration | Values with numbers |
|---|---|
| [`BlendMode`][py-blend] | `BLEND_OPAQUE` 0, `BLEND_MASKED` 1, `BLEND_TRANSLUCENT` 2, `BLEND_ADDITIVE` 3, `BLEND_MODULATE` 4, `BLEND_ALPHA_COMPOSITE` 5, `BLEND_ALPHA_HOLDOUT` 6, `BLEND_TRANSLUCENT_COLORED_TRANSMITTANCE` 7 |
| [`MaterialDomain`][py-domain] | `MD_SURFACE` 0, `MD_DEFERRED_DECAL` 1, `MD_LIGHT_FUNCTION` 2, `MD_VOLUME` 3, `MD_POST_PROCESS` 4, `MD_UI` 5 |
| [`MaterialShadingModel`][py-shading] | `MSM_UNLIT` 0, `MSM_DEFAULT_LIT` 1, `MSM_SUBSURFACE` 2, `MSM_CLEAR_COAT` 4, `MSM_SUBSURFACE_PROFILE` 5, `MSM_TWO_SIDED_FOLIAGE` 6, `MSM_HAIR` 7, `MSM_CLOTH` 8, `MSM_EYE` 9, `MSM_SINGLE_LAYER_WATER` 10, `MSM_THIN_TRANSLUCENT` 11 |
| [`TranslucencyLightingMode`][py-tlm] | `TLM_SURFACE` 4, `TLM_SURFACE_PER_PIXEL_LIGHTING` 5 (this is Surface ForwardShading) |
| [`RefractionMode`][py-refr] | `RM_INDEX_OF_REFRACTION` 0, `RM_PIXEL_NORMAL_OFFSET` 1, `RM_2D_OFFSET` 2, `RM_NONE` 3, `RM_INDEX_OF_REFRACTION_FROM_F0` 4 |
| [`MaterialDecalResponse`][py-mdr] | `MDR_NONE` 0, `MDR_COLOR_NORMAL_ROUGHNESS` 1, `MDR_COLOR` 2, `MDR_COLOR_NORMAL` 3, `MDR_COLOR_ROUGHNESS` 4, `MDR_NORMAL` 5, `MDR_NORMAL_ROUGHNESS` 6, `MDR_ROUGHNESS` 7 |

### 7.3 Post process volume, exposure and textures

- Every field of [`unreal.PostProcessSettings`][py-pps] has a second field with `override_` in front of it ([doc][py-pps]). There is one exception: the switch for `mega_lights` is **`override_b_mega_lights`** (C++ `bOverride_bMegaLights`); a field `override_mega_lights` does not exist ([doc][py-pps]). The second fields are off by default, and a value counts only when its second field is `True` ([doc][api-pps]).
- Useful fields: `lumen_ray_lighting_mode`, `lumen_scene_lighting_quality`, `lumen_scene_detail`, `lumen_max_reflection_bounces`, `lumen_front_layer_translucency_reflections`, `mega_lights`, `translucency_type`, `auto_exposure_method`, `auto_exposure_min_brightness`, `auto_exposure_max_brightness`, `auto_exposure_bias`, `motion_blur_amount`, `tonemapping_method`.
- The mode for one volume has other numbers than the project setting: Default 0, Surface Cache 1, **Hit Lighting for Reflections 2**, Hit Lighting 3 ([doc][api-rayo]).
- Reference pictures: `unreal.RenderingLibrary.enable_path_tracing(True)` and `refresh_path_tracing_output()` ([doc][py-rend]).
- Shaders ready: `unreal.RenderingLibrary.num_precompiling_ps_os_remaining()` returns the number of waiting jobs ([doc][py-rend]).
- Runtime virtual texture types: `BASE_COLOR` 0, `BASE_COLOR_NORMAL_ROUGHNESS` 2, `BASE_COLOR_NORMAL_SPECULAR` 3, `WORLD_HEIGHT` 6, `DISPLACEMENT` 7, and two types with YCoCg colours, 4 and 5 ([doc][py-rvt]).

### 7.4 Plugin names for the `.uproject` file

| Plugin | Name | Label |
|---|---|---|
| Groom | `HairStrands`, `AlembicHairImporter` | no label ([doc][groom]) |
| Water | `Water` ([doc][water]) | no label on the page |
| Dynamic Wind | `DynamicWind` ([doc][py-wind]) | Experimental ([doc][wind]) |
| Procedural Vegetation Editor | `ProceduralVegetationEditor` ([doc][py-pve]; the Plugin Index of 5.9 has no page for it) | Experimental ([doc][exp]) |
| Gaussian Splats | `GaussianSplat` ([doc][py-splat]) | Experimental ([doc][splat]) |
| Niagara Fluids | `NiagaraFluids` ([web][ud-plug]) | parent page Beta ([doc][fluidsim]) |
| Sun Position | `SunPosition` ([doc][py-sun]) | no label seen |
| Path tracer denoiser | `NNEDenoiser` ([doc][pt]) | on by default |
| Movie Render Queue and Graph | `MovieRenderPipeline` ([doc][py-mrq]) | "Production Ready" in the 5.8 notes ([olddoc][rn58]) |

## 8. Pitfalls for unattended runs

| Problem | What happens | What to do |
|---|---|---|
| Ray tracing without the skin cache | The process ends with exit code 3 in two seconds (tested by a user on 5.8, [web][gh-ml]) | Write `r.SkinCache.CompileShaders=1` next to `r.RayTracing=True`. Search the log for `Ray tracing requires skin cache`. |
| Questions in the editor window | A pop-up appears when ray tracing is ticked without the skin cache ([doc][hwrt]), when an assembly is loaded without Nanite Foliage ([doc][nanite-foliage]), when an experimental plugin is switched on ([doc][splat]), and after a graphics card crash ([doc][gpucrash]) | Change settings and plugins only in the files, before the editor starts. Start the programs with `-unattended`. |
| Errors in the engine's own shaders | The editor stops at the start picture and asks "retry or give up" ([web][f-lumenpt]) | Search the log for `errors encountered compiling global shaders`. Do not combine experimental switches. |
| Windows stops a long job on the graphics card | After 2 seconds Windows resets the driver. The log then has `DXGI_ERROR_DEVICE_REMOVED` ([doc][gpucrash]) | Set the two registry values below. Epic names the Path Tracer ([doc][pt]) and hardware ray tracing ([doc][gpucrash]) as cases that reach the limit more often. That the first frames after a big change do so too is unconfirmed: test on the PC first. |
| Shaders are still compiling | Objects show the default material or are missing | Wait until `num_precompiling_ps_os_remaining()` is 0, and in the editor also until the shader compiler is idle, then wait some more frames for Lumen and TSR. |
| Settings that need a restart | Substrate, ray tracing, proxies, Nanite Foliage, virtual textures, global clip plane, local fog volumes, all plugins | Write the files first, then start the editor once with enough time to build all shaders. |
| Wrong blend mode on a Nanite mesh | The mesh gets the default material, and only a log line tells it ([doc][nanite]) | Search the log for this warning after each import. |
| Quality levels do not work | A project setting blocks them (section 6.3) | Keep group variables out of `DefaultEngine.ini`. Search the log for `was ignored as it is lower priority` ([web][log574]). |
| Old variable names | They do nothing | Compare every name in the project with the `DumpCVars` file by script. The log line `deferred - dummy variable created` is only a hint, because the engine also writes it for variables of modules that load later, for example `D3D12.Bindless.ResourceDescriptorHeapSize` ([web][log584]). |
| Old Epic Games Launcher | With a launcher older than 0.132.0 the installation contains only "Core Components" ([web][f-released], Epic staff) | Update the launcher. Then use the three dots next to Launch > "Manage modules and plugins" and add "Engine Source" and "Templates & Feature Packs". |

**Registry values against the time-out** ([doc][gpucrash]). They need administrator rights and a restart of the PC:

```powershell
$k = 'HKLM:\SYSTEM\CurrentControlSet\Control\GraphicsDrivers'
New-ItemProperty -Path $k -Name 'TdrDelay'    -PropertyType DWord -Value 60 -Force
New-ItemProperty -Path $k -Name 'TdrDdiDelay' -PropertyType DWord -Value 60 -Force
```

Epic writes that a change of the registry is at one's own risk and recommends a backup first. So this step should have the owner's agreement. The engine prints the present values at each start, so a script can check them without administrator rights (next table).

**Lines in the log that prove the set-up.** These lines are from logs of 5.7.4, 5.8.0 and 5.8.4 that users posted ([web][log574], [web][log580], [web][log584]). The words can differ in 5.9.

| Line in the log | Meaning |
|---|---|
| `LogConfig: Applying CVar settings from Section [/Script/Engine.RendererSettings] File [Engine]` | The engine starts to read the section. |
| `LogConfig: Set CVar [[r.RayTracing:1]]` | The line from the ini file was accepted. There is one such line for each key. |
| `LogRHI: Using Highest Feature Level of D3D12: SM6` | DirectX 12 with SM6 is in use. |
| `LogD3D12RHI: D3D12 ray tracing tier 1.1 and bindless resources are supported.` | The card and the driver can do what Lumen and MegaLights need. |
| `LogRendererCore: Ray tracing is enabled (dynamic). Reason: r.RayTracing=1 and r.RayTracing.EnableOnDemand=1.` | Hardware ray tracing is on. |
| `LogRendererCore: Ray tracing shaders are enabled.` | The ray tracing shaders exist. |
| `LogD3D12RHI: NVIDIA Ray Tracing Cluster Operations supported and enabled` | `r.RayTracing.Nanite.Mode=2` can work. With a driver of August 2024 the line said `not supported on this device`. |
| `TDR settings OK - Level: Recover, Delay: 2, DdiDelay: 5` | The time-out values of Windows. These are the values without the registry change. |
| `LogRHI: Display: Encountered a new graphics PSO: ... (PSOPrecacheState: Missed)` | This combination was not precached, so it can cause stutter. |

The start check should fail when one of the first six lines is missing, or when a key of `DefaultEngine.ini` has neither a `Set CVar` line nor a `deferred` line (my recommendation). The log prints `True` as 1 and `False` as 0 (my conclusion from the logs).

**Finding the cause of a graphics card crash** ([doc][gpucrash])

- `-gpucrashdebugging` switches on everything. `-nogpucrashdebugging` switches everything off.
- Single parts: `-gpubreadcrumbs`, `-dred`, `-lightdred`, `-nvaftermath`. Each accepts `=0` or `=1`.
- NVIDIA Aftermath is always on and costs nothing. The log says `Writing Aftermath dump to:` with the path.
- Run performance tests without these options. Full DRED costs much time.

**First commands on the PC**

```powershell
# $UE is the engine folder, for example C:\Program Files\Epic Games\UE_5.9
Copy-Item "$UE\Engine\Config\BaseScalability.ini" .\notes\
Select-String -Path "$UE\Engine\Config\*.ini","$UE\Engine\Config\Windows\*.ini" -Pattern 'RayTracingMode|r\.SkinCache|r\.Substrate|r\.RayTracing'
# maturity marks inside the plugin files
Get-ChildItem "$UE\Engine\Plugins" -Recurse -Include Water.uplugin,NiagaraFluids.uplugin,HairStrands.uplugin,GaussianSplat.uplugin,DynamicWind.uplugin |
  Select-String -Pattern 'IsBetaVersion|IsExperimentalVersion|EnabledByDefault|VersionName'
```

Then start the project once and run `DumpCVars -showhelp -csv=<path>` ([doc][cmds]). Compare these names in the file: `r.SkinCache.CompileShaders`, `r.RayTracing.Shadows.Supported`, `r.VelocityOutputPass`, `r.Nanite.AllowTessellation`, `r.Lumen.WorldCache.Supported`, `r.AntiAliasingMethod`.

## 9. Known bugs that touch this project

All of these are reports from Epic's forum. Section 8 has the ones about the set-up.

| Bug | Versions | Way around |
|---|---|---|
| Shadows are missing when MegaLights is on in the project but a post process volume switches it off. Epic staff confirmed it (UE-386721) ([web][f-mlppv]). | 5.8 | `r.Visibility.LocalLightPrimitiveInteraction=1`, or never switch MegaLights off in a volume |
| At Medium global illumination, people cast no MegaLights shadows. `BaseScalability.ini` sets `r.RayTracing.Geometry.SkeletalMeshes=0` and `r.MeshCardRepresentation.SkeletalMesh=0` there ([web][f-mlgi]). | 5.8 | Set both to 1 in the project's `DefaultScalability.ini` (section 6.2) |
| With Substrate and MegaLights together, Subsurface Profile materials look wrong. One user report; Epic asked for more details ([web][f-sub42]). | not named, November 2026 | Test skin early with both on |
| Rect light highlights vanish on Substrate glass with ray-traced translucency (UE-423059, "Needs Triage") ([web][f-glass]). | 5.9.0 | Use normal glass (5.25) |
| Particles and masked materials vanish when Translucency Method is Ray Traced ([web][f-roadmap]). | 5.6 to 5.9, one user | Use ray-traced translucency only in the photo mode, and test rain and smoke with it |
| The graphics card crashes when many generated meshes without Nanite are replaced or streamed while Lumen uses hardware ray tracing ([web][f-sbt]). | 5.8.3 | `r.RayTracing.PersistentSBT=0` stopped it, but costs much processor time. Use Nanite meshes with proxies and saved assets instead of meshes made at run time. |
| Page fault in ray-traced reflections. Epic staff: a texture page table was removed from memory when bindless resources, virtual textures and full graphics memory came together ([web][f-pf]). | 5.7 | Epic staff proposed `D3D12.ResidencyManagement=0` as a test, but the reporter wrote on 5 August 2026 that it did not stop the crash. `r.RayTracing.PersistentSBT=0` only made it rarer. In his own tests it stayed away with `r.RayTracing.EnableMaterials=0`, or without landscape and skeletal meshes in the ray tracing scene ([web][f-pf]). |
| The game crashes when vehicles appear and disappear quickly, or when the player crosses a streamed map ([web][f-veh]). | 5.7.4 | Switch off Visible in Ray Tracing on vehicle parts, or reuse vehicles instead of deleting them (my idea). Epic staff suggest a test with `r.RayTracing.UseReferenceBasedResidency=0`. |
| Packaged games end shortly after the start, without a message. The console window shows `LLVM ERROR: out of memory`, but the saved log does not. Two users report it; one says that 5.8.1 solved it, the other still has it in 5.8.2 ([web][log580]). | 5.8.0 to 5.8.2 | `r.PSOPrecaching=0` stops the crash, but it also switches off the protection against stutter. The first user had a graphics driver of August 2024, so install a current driver first (my idea). |
| A 5.9 Preview build could not compile LumenPT together with MegaLights and the World Cache ([web][f-lumenpt]). | 5.9 Preview | Do not use LumenPT |

Vehicles that appear and disappear, a streamed map and many generated meshes are exactly what this game does. So build a long automatic drive test early, and let it search the log for `DXGI_ERROR_DEVICE_REMOVED` and `DXGI_ERROR_DEVICE_HUNG`.

One claim is withdrawn: a blog had reported that Lumen Reflections without Lumen Global Illumination silently fall back to screen space in 5.8. Epic closed the report because it could not be reproduced, and the blog corrected itself ([web][horizon]).

## 10. Where Epic's pages disagree

| Topic | Statement A | Statement B | What I use |
|---|---|---|---|
| Substrate | Beta banner ([doc][substrate]) | "production-ready" in the 5.7 notes ([olddoc][rn57]) | the 5.9 banner: Beta |
| Heterogeneous Volumes | Experimental ([doc][hv]) | Beta in the 5.7 notes ([olddoc][rn57]) | Experimental |
| Virtual Shadow Maps | no label ([doc][vsm]) | "(Beta)" on the settings page ([doc][rendset]) | no label |
| Nanite Foliage | Experimental ([doc][nanite-foliage]) | "Foliage using Nanite is considered Beta" on the content page ([doc][nanite-content]) | Experimental for assemblies and voxels. Normal Nanite trees with Preserve Area are the older, safer way. |
| Nanite tessellation | described without a label on the overview ([doc][nanite]) | "experimental" on the content page ([doc][nanite-content]) | experimental |
| Water | no label on the page ([doc][water]) | "Experimental" in the plugin files of 5.5 to 5.8 ([web][ud-water]) | treat it as Experimental |
| Niagara Fluids | no label ([doc][nfluids]) | parent page Beta ([doc][fluidsim]) | Beta |
| Lumen at Medium | Lumen Reflections are off, screen space is used ([doc][lumen-perf]) | "Lumen Lite" also covers reflections ([olddoc][rn58]) | test it on the PC |
| Length of the far field | 10 km ([doc][lumen-tech]) | 1 km ([doc][rt-perf]) | set `r.LumenScene.FarField.MaxTraceDistance` in the project |
| IES profiles in fog | not supported ([doc][vfog]) | supported for lights that use MegaLights ([doc][rn59]) | test it with MegaLights |
| Name of the decal variable | `r.Decal.NormalProjectionEnabled` ([doc][decal-mat]) | `r.Decal.NormalReprojectionEnabled` ([doc, old data][cvars]) | read it with `DumpCVars r.Decal` |
| `r.VelocityOutputPass` | 0 ([doc][decal-mat]), also in two engine logs ([web][log574]) | 1 ([web][ud-vel]) | 0 |
| Names of the light volume for glass | `r.TranslucencyLightingVolumeDim` ([doc][littrans]) | `r.TranslucencyLightingVolume.Dim` in the logs of 5.7.4 and 5.8 ([web][log580]) | the name with the dot |
| `r.LocalFogVolume.GlobalStartDistance` | 1000 cm ([doc][lfv]) | 2000 cm ([doc, old data][cvars]) | 1000 |
| Shader Model 6 | needed for Nanite, MegaLights and Path Tracer ([doc][pt]) | "DirectX 12 (SM6, Experimental)" on the Windows settings page ([doc][winset]) | old text, use SM6 |
| Dynamic resolution on Windows | the platform table has "PC/Win64 (DX12 and Vulkan)" ([doc][dynres]) | "only supported for Xbox One, PlayStation 4, and Nintendo Switch" in the questions of the same page ([doc][dynres]) | off by default. Test it on the PC before the menu offers it. |
| Collisions of particles with ray tracing | the page asks for Ray Traced Shadows ([doc][niagara-rt]) | these shadows are deprecated ([doc][rn59]) | use the depth buffer |

## 11. Open points and how to close them on the PC

1. **`r.RayTracing.Shadows.Supported`:** the default is unclear. Read it from the `DumpCVars` file. Until then the value stands in `DefaultEngine.ini`.
2. **Hardware Ray Tracing Mode for Windows:** the ini key (`RayTracingMode`?) and its default are not documented (unconfirmed: test on the PC first). If the default is not Full, hit lighting and the Path Tracer may not work. Search the engine's ini files (section 8). As a second way, set it once in the editor with Python or by hand and read the changed file.
3. **Scalability values of 5.9:** no page shows them. Section 6.5 has the values of 5.8 for Epic and of 5.6 for High. Copy `BaseScalability.ini` and compare.
4. **`r.Nanite.AllowTessellation`:** Epic's page uses it, the third-party list has it only for 5.4. Read it from the `DumpCVars` file.
5. **Skin cache on 5.9:** which other values the setting has, and whether the program still ends with exit code 3.
6. **HDR in a borderless window:** the page says no, but its text is old. Test it with `EnableHDRDisplayOutput`.
7. **Lumen World Cache:** the page is withdrawn. The 5.9 release notes mention it only by name ([doc][rn59]).
8. **Maturity marks in the plugin files** of Water, NiagaraFluids and HairStrands.

## 12. Links

All links to dev.epicgames.com open the page for 5.9, except the release notes of 5.7 and 5.8. The page of the Lumen World Cache (`lwc`) now leads to the Lumen overview.

[rn59]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes
[rn58]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-8-release-notes?application_version=5.8
[rn57]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-7-release-notes?application_version=5.7
[beta]: https://dev.epicgames.com/documentation/en-us/unreal-engine/beta-features
[exp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/experimental-features
[cvars]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference
[cmds]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-commands-reference
[rendset]: https://dev.epicgames.com/documentation/en-us/unreal-engine/rendering-settings-in-the-unreal-engine-project-settings
[winset]: https://dev.epicgames.com/documentation/en-us/unreal-engine/windows-settings-in-the-unreal-engine-project-settings
[nanite]: https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-virtualized-geometry-in-unreal-engine
[nanite-tech]: https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-technical-details
[nanite-content]: https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-naniteenabled-content
[nanite-foliage]: https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-foliage
[nanite-assemblies]: https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-assemblies
[nanite-land]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-nanite-with-landscapes-in-unreal-engine
[wind]: https://dev.epicgames.com/documentation/en-us/unreal-engine/dynamic-wind-for-nanite-foliage-in-unreal-engine
[lumen]: https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine
[lumen-tech]: https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine
[lumen-perf]: https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-for-unreal-engine
[megalights]: https://dev.epicgames.com/documentation/en-us/unreal-engine/megalights-in-unreal-engine
[vsm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-shadow-maps-in-unreal-engine
[hwrt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/hardware-ray-tracing-in-unreal-engine
[rt-perf]: https://dev.epicgames.com/documentation/en-us/unreal-engine/ray-tracing-performance-guide-in-unreal-engine
[rt-ppv]: https://dev.epicgames.com/documentation/en-us/unreal-engine/ray-tracing-and-path-tracer-features-properties-in-unreal-engine
[substrate]: https://dev.epicgames.com/documentation/en-us/unreal-engine/substrate-materials-in-unreal-engine
[substrate-over]: https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-substrate-materials-in-unreal-engine
[tsr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine
[tsr-thin]: https://dev.epicgames.com/documentation/en-us/unreal-engine/thin-geometry-detection-with-temporal-super-resolution
[dynres]: https://dev.epicgames.com/documentation/en-us/unreal-engine/dynamic-resolution-in-unreal-engine
[pt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/path-tracer-in-unreal-engine
[sky]: https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine
[cloud]: https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-cloud-component-in-unreal-engine
[vfog]: https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine
[lfv]: https://dev.epicgames.com/documentation/en-us/unreal-engine/local-fog-volumes-in-unreal-engine
[hv]: https://dev.epicgames.com/documentation/en-us/unreal-engine/heterogeneous-volumes-in-unreal-engine
[svt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/sparse-volume-textures-in-unreal-engine
[units]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-physical-lighting-units-in-unreal-engine
[ae]: https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine
[groom]: https://dev.epicgames.com/documentation/en-us/unreal-engine/hair-rendering-and-simulation-in-unreal-engine
[groom-setup]: https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-a-project-for-grooms-in-unreal-engine
[groom-platform]: https://dev.epicgames.com/documentation/en-us/unreal-engine/groom-platform-support-in-unreal-engine
[groom-scal]: https://dev.epicgames.com/documentation/en-us/unreal-engine/groom-scalability-and-performance-with-unreal-engine
[groom-mat]: https://dev.epicgames.com/documentation/en-us/unreal-engine/groom-materials-in-unreal-engine
[sss]: https://dev.epicgames.com/documentation/en-us/unreal-engine/subsurface-profile-shading-model-in-unreal-engine
[skin]: https://dev.epicgames.com/documentation/en-us/unreal-engine/creating-human-skin-in-unreal-engine
[shading]: https://dev.epicgames.com/documentation/en-us/unreal-engine/shading-models-in-unreal-engine
[water]: https://dev.epicgames.com/documentation/en-us/unreal-engine/water-system-in-unreal-engine
[water-mesh]: https://dev.epicgames.com/documentation/en-us/unreal-engine/water-meshing-system-and-surface-rendering-in-unreal-engine
[water-scal]: https://dev.epicgames.com/documentation/en-us/unreal-engine/water-debugging-and-scalability-options-in-unreal-engine
[water-buoy]: https://dev.epicgames.com/documentation/en-us/unreal-engine/water-buoyancy-component-in-unreal-engine
[slw]: https://dev.epicgames.com/documentation/en-us/unreal-engine/single-layer-water-shading-model-in-unreal-engine
[mpc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-material-parameter-collections-in-unreal-engine
[decals]: https://dev.epicgames.com/documentation/en-us/unreal-engine/decals-in-unreal-engine
[decal-mat]: https://dev.epicgames.com/documentation/en-us/unreal-engine/decal-materials-in-unreal-engine
[decal-actors]: https://dev.epicgames.com/documentation/en-us/unreal-engine/decal-actors-in-unreal-engine
[mesh-decals]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-mesh-decals-in-unreal-engine
[rvt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/runtime-virtual-texturing-in-unreal-engine
[rvt-quick]: https://dev.epicgames.com/documentation/en-us/unreal-engine/runtimevirtual-texturing-quick-start-in-unreal-engine
[vt-pools]: https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-texture-memory-pools-in-unreal-engine
[splat]: https://dev.epicgames.com/documentation/en-us/unreal-engine/gaussian-splats-in-unreal-engine
[splat-ref]: https://dev.epicgames.com/documentation/en-us/unreal-engine/gaussian-splats-technical-reference-in-unreal-engine
[hdr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/high-dynamic-range-display-output-in-unreal-engine
[niagara-scal]: https://dev.epicgames.com/documentation/en-us/unreal-engine/scalability-and-best-practices-for-niagara
[niagara-rt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/gpu-raytracing-collisions-in-niagara-for-unreal-engine
[nfluids]: https://dev.epicgames.com/documentation/en-us/unreal-engine/niagara-fluids-in-unreal-engine
[nfluids-ref]: https://dev.epicgames.com/documentation/en-us/unreal-engine/niagara-fluids-reference-in-unreal-engine
[fluidsim]: https://dev.epicgames.com/documentation/en-us/unreal-engine/fluid-simulation-in-unreal-engine
[mblur]: https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-motion-blur
[littrans]: https://dev.epicgames.com/documentation/en-us/unreal-engine/lit-translucency-in-unreal-engine
[oit]: https://dev.epicgames.com/documentation/en-us/unreal-engine/adaptive-voxelbased-order-independent-transparency-in-unreal-engine
[planar]: https://dev.epicgames.com/documentation/en-us/unreal-engine/planar-reflections-in-unreal-engine
[reflenv]: https://dev.epicgames.com/documentation/en-us/unreal-engine/reflections-environment-in-unreal-engine
[pso]: https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine
[pso-over]: https://dev.epicgames.com/documentation/en-us/unreal-engine/optimizing-rendering-with-pso-caches-in-unreal-engine
[pso-bundle]: https://dev.epicgames.com/documentation/en-us/unreal-engine/manually-creating-bundled-pso-caches-in-unreal-engine
[scal-ref]: https://dev.epicgames.com/documentation/en-us/unreal-engine/scalability-reference-for-unreal-engine
[scal-dev]: https://dev.epicgames.com/documentation/en-us/unreal-engine/scalability-and-the-developer-for-unreal-engine
[scal-lyra]: https://dev.epicgames.com/documentation/en-us/unreal-engine/scalability-and-device-profiles-in-lyra-sample-game-for-unreal-engine
[gpucrash]: https://dev.epicgames.com/documentation/en-us/unreal-engine/dealing-with-a-gpu-crash-when-using-unreal-engine
[api-refl]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/EReflectionMethod__Type
[api-ray]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/ELumenRayLightingMode
[api-rayo]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/ELumenRayLightingModeOverride
[api-aa]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/EAntiAliasingMethod
[api-gus]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/UGameUserSettings
[api-ql]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FQualityLevels
[api-engine]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/UEngine
[api-vel]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/EVelocityOutputPass__Type
[api-tone]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/ETonemappingMethod
[api-lu]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/ELightUnits
[api-dir]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/UDirectionalLightComponent
[api-local]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/ULocalLightComponent
[api-skylight]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/USkyLightComponent
[api-fog]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/UExponentialHeightFogComponent
[api-sc]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/USceneCaptureComponent
[api-sc2d]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/USceneCaptureComponent2D
[api-pps]: https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FPostProcessSettings
[py-gus]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GameUserSettings?application_version=5.9
[py-window]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/WindowMode?application_version=5.9
[py-rend]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/RenderingLibrary?application_version=5.9
[py-smes]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StaticMeshEditorSubsystem?application_version=5.9
[py-nanite]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MeshNaniteSettings?application_version=5.9
[py-rtproxy]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MeshRayTracingProxySettings?application_version=5.9
[py-sm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StaticMesh?application_version=5.9
[py-sk]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SkeletalMesh?application_version=5.9
[py-mat]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/Material?application_version=5.9
[py-pps]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PostProcessSettings?application_version=5.9
[py-blend]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/BlendMode?application_version=5.9
[py-domain]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialDomain?application_version=5.9
[py-shading]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialShadingModel?application_version=5.9
[py-tlm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/TranslucencyLightingMode?application_version=5.9
[py-refr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/RefractionMode?application_version=5.9
[py-mdr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialDecalResponse?application_version=5.9
[py-rvt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/RuntimeVirtualTextureMaterialType?application_version=5.9
[py-splat]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GaussianSplat?application_version=5.9
[py-wind]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/DynamicWindSubsystem?application_version=5.9
[py-pve]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/ProceduralVegetation?application_version=5.9
[py-sun]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SunPositionFunctionLibrary?application_version=5.9
[py-mrq]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MoviePipelineQueueSubsystem?application_version=5.9
[ud]: https://unrealdirective.com/resources/console-variables/
[ud-plug]: https://unrealdirective.com/resources/engine-plugins/
[ud-water]: https://unrealdirective.com/resources/engine-plugins/water/
[ud-gi]: https://unrealdirective.com/resources/console-variables/r-dynamicglobalilluminationmethod/
[ud-refl]: https://unrealdirective.com/resources/console-variables/r-reflectionmethod/
[ud-static]: https://unrealdirective.com/resources/console-variables/r-allowstaticlighting/
[ud-ray]: https://unrealdirective.com/resources/console-variables/r-lumen-hardwareraytracing-lightingmode/
[ud-front]: https://unrealdirective.com/resources/console-variables/r-lumen-translucencyreflections-frontlayer-enableforproject/
[ud-skin]: https://unrealdirective.com/resources/console-variables/r-skincache-compileshaders/
[ud-rt]: https://unrealdirective.com/resources/console-variables/r-raytracing/
[ud-rts]: https://unrealdirective.com/resources/console-variables/r-raytracing-shadows/
[ud-pt]: https://unrealdirective.com/resources/console-variables/r-pathtracing/
[ud-vsm]: https://unrealdirective.com/resources/console-variables/r-shadow-virtual-enable/
[ud-ml]: https://unrealdirective.com/resources/console-variables/r-megalights-enableforproject/
[ud-sub]: https://unrealdirective.com/resources/console-variables/r-substrate/
[ud-subgb]: https://unrealdirective.com/resources/console-variables/r-substrate-projectgbufferformat/
[ud-dbuf]: https://unrealdirective.com/resources/console-variables/r-dbuffer/
[ud-vt]: https://unrealdirective.com/resources/console-variables/r-virtualtextures/
[ud-aa]: https://unrealdirective.com/resources/console-variables/r-antialiasingmethod/
[ud-ae]: https://unrealdirective.com/resources/console-variables/r-defaultfeature-autoexposure-extenddefaultluminancerange/
[ud-lu]: https://unrealdirective.com/resources/console-variables/r-defaultfeature-lightunits/
[ud-blur]: https://unrealdirective.com/resources/console-variables/r-refraction-blur/
[ud-nf]: https://unrealdirective.com/resources/console-variables/r-nanite-foliage/
[ud-tess]: https://unrealdirective.com/resources/console-variables/r-nanite-allowtessellation/
[ud-lfv]: https://unrealdirective.com/resources/console-variables/r-supportlocalfogvolumes/
[ud-vel]: https://unrealdirective.com/resources/console-variables/r-velocityoutputpass/
[uc]: https://docs.unrealcloud.io/guides/upgrade-to-5-9
[irender]: https://irendering.net/unreal-engine-5-9-rendering/
[horizon]: https://horizon.pm/blog/unreal-engine-58-lumen-reflections-bug-fixing-the-silent-screen-space-fallback
[gh-ml]: https://github.com/ehartye/agent-unreal/blob/main/skills/unreal-rendering/references/unreal-megalights.md
[lwc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-world-cache-in-unreal-engine
[f-released]: https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274
[f-ini]: https://forums.unrealengine.com/t/vulkan-device-not-be-created-at-the-project-supported/2742734
[f-lumenpt]: https://forums.unrealengine.com/t/lumenpt-crash-most-likely-issues-with-megalight/2854350
[f-roadmap]: https://forums.unrealengine.com/t/lighting-and-rendering-updates/2853016
[f-mlppv]: https://forums.unrealengine.com/t/shadows-sometimes-dont-appear-on-objects-in-5-8/2743431
[f-mlgi]: https://forums.unrealengine.com/t/ue-5-8-skeletal-meshes-lose-shadows-with-megalights-at-gi-medium-fix/2840756
[f-sub42]: https://forums.unrealengine.com/t/substrate-feedback-thread/691314?page=42
[f-sbt]: https://forums.unrealengine.com/t/lumen-hwrt-gpu-page-fault-persistent-sbt-raytracingscenemetadata-reference-s-a-released-index-buffer/2838275
[f-pf]: https://forums.unrealengine.com/t/page-fault-gpu-crash-in-lumen-reflections-hardware-raytracing/2832697
[f-veh]: https://forums.unrealengine.com/t/gpu-crash-pagefault-mmu-fault-in-lumen-hwrt-and-vsm-on-dynamic-skeletal-mesh-despawn-world-streaming/2743689
[f-glass]: https://forums.unrealengine.com/t/5-9-0-regression-rect-light-specular-highlight-disappears-on-substrate-glass-with-ray-traced-translucency/2881899
[f-cine]: https://forums.unrealengine.com/t/scalability-settings-cinematic/379171
[cvcpp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/console-variables-cplusplus-in-unreal-engine
[api-ecvf]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/EConsoleVariableFlags
[api-water]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Water
[cvwiki]: https://indxzero.github.io/ue544cvarwiki/articles/gameusersettingsclassname
[log56]: https://forums.unrealengine.com/t/i-cant-create-a-full-rig-for-metahuman-on-unreal-engine-5-6/2550774
[log574]: https://forums.unrealengine.com/t/riderlink-corruption/2735485
[log580]: https://forums.unrealengine.com/t/pso-precaching-causes-startup-crash-llvm-oom-in-packaged-builds-on-specific-devices/2730772
[log584]: https://forums.unrealengine.com/t/projects-crash-on-loading/2843146

## Checked

An independent checker opened the sources again on 2026-12-24 and compared them with this file. No program was run on Windows for this.

**Confirmed at the source**

1. The labels, dates and titles of all linked Epic pages in section 3 (`readiness` field of Epic's documentation server for 5.9). Substrate is Beta. Nanite Foliage, Dynamic Wind, Heterogeneous Volumes, Sparse Volume Textures, Gaussian Splats and AVBOIT are Experimental. MegaLights, Nanite, Lumen, Virtual Shadow Maps, TSR, Water and the Path Tracer show no label; the words "Production Ready" for MegaLights stand only in the 5.8 notes.
2. Every key of the ini block in section 4 stands in a posted project file, in an engine log or on an Epic page. The posted file writes `TargetedHardwareClass=EHardwareClass::Desktop` and `DefaultGraphicsPerformance=EGraphicsPreset::Maximum`; the block uses the short forms `Desktop` and `Maximum`.
3. The numbers of `ELumenRayLightingMode` (0, 1, 2) and of `ELumenRayLightingModeOverride` (0 to 3, in another order), `EAntiAliasingMethod` (TSR 4, SMAA 5), `ELightUnits`, `ETonemappingMethod` and `EVelocityOutputPass`.
4. The 5.9 release notes: ray-traced shadows are deprecated and sit behind `r.RayTracing.Shadows.Supported`, `r.Lumen.HardwareRayTracing` is the only switch left, `r.LumenScene.GPUDrivenUpdate` is gone, two MegaLights variables are now called `r.LightCulling.*`.
5. Hardware ray tracing needs the skin cache and SM6. `r.RayTracing.Nanite.Mode` has the values 0, 1 and 2, and 2 uses cluster acceleration structures on supported NVIDIA cards.
6. The limits of Nanite, the needs and distances of Lumen, the variables and limits of MegaLights and Virtual Shadow Maps, and the numbers of the ray tracing performance page.
7. The variables and defaults of TSR, dynamic resolution, Path Tracer, water, local fog volumes, volumetric fog and HDR.
8. The steps, flags and log lines for both kinds of PSO caches, `FShaderPipelineCache::NumPrecompilesRemaining()` (module `RenderCore`), `-clearPSODriverCache`, `-corelimit=n` and `-processaffinity=n`.
9. The registry values `TdrDelay` and `TdrDdiDelay` (60, decimal) and the default of 2 seconds.
10. The function names of `UGameUserSettings`, of the scene capture classes and of the light, sky and fog components in 5.9.
11. The Python names of section 7 (one exception below) and the plugin names of section 7.4.
12. The table of real scalability values in section 6.5, rebuilt from the four engine logs (5.6, 5.7.4, 5.8.0 and 5.8.4).
13. The bug reports of section 9. The launcher note of Epic staff about version 0.132.0 is in the release thread of 5.9.
14. Former memory claims that now have a source: the form of `GameUserSettingsClassName` (page about 5.4), the effect of the `override_` fields, the way the console shows a value, and the dummy variables for unknown names.

**Corrected**

1. `override_mega_lights` does not exist. The Python name is `override_b_mega_lights` (7.3).
2. The order of priority in 6.3 had 11 steps. The enumeration of 5.9 has 16. Preview, Hotfix, Temp and the two plugin steps were missing, so every number after 5 was wrong.
3. `Name ?` prints the help text. The value and `LastSetBy` appear when only the name is typed (6.3).
4. Dynamic resolution: Epic's own page contradicts itself about Windows. The file had presented it as working (5.7 and 10).
5. `D3D12.ResidencyManagement=0` was listed as the way around a page fault. The person who reported the crash wrote later that it did not help (9).
6. Water still lies in the `Experimental` folder of the 5.9 engine (5.17).

**Nobody could confirm (unconfirmed: test on the PC first)**

1. The ini key `RayTracingMode` for Windows and its default.
2. The default of `r.RayTracing.Shadows.Supported`.
3. Whether `SetOverallScalabilityLevel` changes the resolution scale.
4. That `r.Substrate.ProjectGBufferFormat=1` means the Adaptive format.
5. Whether `r.Nanite.AllowTessellation` still exists in 5.9.
6. The scalability values of 5.9 itself, and whether the section names with `@Cine` still count. The only source for `@Cine` is a forum answer of December 2016.
7. Whether dynamic resolution works on Windows.
8. The numbers of `MaterialDomain`, `TranslucencyLightingMode`, `RefractionMode` and `MaterialDecalResponse` in 7.2 were not checked again. The scripts should use the names.
9. That the first frames after a big change trigger the driver time-out more often.

