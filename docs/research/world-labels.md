# Unreal Engine 5.9: labels and set-up of world-building, simulation, animation, audio and UI features

State of 2026-12-24. The target is a Windows 11 PC with the installed (Epic Launcher) build of Unreal Engine 5.9. Scripts start every program there and nobody clicks anything. All files are written on a Linux machine without Unreal, so nothing in this file was run inside Unreal.

**Source marks.** Every fact carries a mark that is also its link.

- `doc`: read on an official Epic page for 5.9.
- `olddoc`: read on an official Epic page for another version.
- `web`: read on another web page.
- `tested`: I sent the request or ran the search myself.
- memory: my own knowledge, not confirmed. Check it on the PC before you rely on it.

**Code marks.** Commands copied from Epic's pages are marked `doc`. Scripts that I composed from documented signatures say so. They have not been run.

## 1. The short answer

1. Epic no longer calls anything "Production Ready" in the 5.9 release notes. The notes contain no such phrase ([tested][rn59]). A 5.9 page shows an Experimental banner, a Beta banner, or no label at all.
2. **Build on these. They have no label in 5.9:** World Partition, One File Per Actor, Data Layers, Level Instances, HLOD, Landscape, PCG on the CPU, StateTree, Smart Objects, motion matching, Control Rig, IK Rig, Chaos destruction (plugins still tagged Beta), Chaos Cloth, MetaSounds, Enhanced Input, Common UI, Save Game, String Tables, SunPosition and GeoReferencing.
3. **Use these behind your own C++ interface.** They are Experimental, and the engine has nothing better for the job: Mass Gameplay, Mass AI, Mass Crowd, ZoneGraph and the Chaos Vehicles plugin. ZoneGraph is "only in maintenance mode" ([web][fmassroad]), so keep an own lane graph as the master data.
4. **Leave these out:** Mover, the Unreal Animation Framework, Mesh Terrain, Modular Vehicles, Chaos Flesh, the Gameplay Cameras plugin, the PCG GPU Static Mesh Spawner for anything with collision, Iris and Online Services.
5. **Mass Traffic is not part of the engine.** It ships only inside the City Sample project ([doc][city]). An Epic engineer calls it "not an official plugin for the engine" ([web][ftraffic2]). Write your own light traffic on an own lane graph.
6. Almost every asset can be made by script in 5.9. Python can create World Partition grids, landscapes, PCG graphs, StateTrees, MetaSounds, widgets, IK rigs, Control Rigs, chooser tables and Blueprint graphs. Animation Blueprints can be written as text with an Experimental tool. Section 5 lists the calls. The one gap I found: Python cannot add animations to a Pose Search database, but C++ can (section 9.2).
7. Four plugins that are on by default can disturb an unattended Windows project. Turn them off in the `.uproject`:
   - `ModelContextProtocol` (Unreal MCP) opens a local HTTP server on port 8000 each time the editor starts ([doc][mcp]).
   - `AllToolsets` stopped the build of a blank C++ project for one user of 5.9 ([web][fmutable]).
   - `Fab` updates itself and has broken C++ builds in 5.8 ([web][ffab]).
   - `AndroidFileServer` writes a random token into `DefaultEngine.ini` by itself ([web][fafs]).
8. The Game Animation Sample exists for 5.9 and is free, but Epic flags it "NoAI" on Fab ([tested][fabgasp]). Read section 9.4 before any of its files go near an AI tool.
9. A default 5.9 project already loads many Beta and Experimental plugins through dependencies, for example Water through Chaos Cloth ([doc][p-ChaosCloth]). An Experimental tag in the plugin list is therefore not a reason to panic.
10. Epic's best example of a generated city is **City Sample PCG**, a plugin inside the City Sample project. It builds a city with 18 PCG graphs and without outside software. It has no traffic and no pedestrians ([doc][cspcg]). Section 6.9 lists what can be learned from it.

## 2. How to read the labels

| Label | What Epic promises |
|---|---|
| Experimental | "We do not recommend shipping projects with Experimental features." Backward compatibility of assets is not guaranteed, and the APIs may change or be removed ([doc][exp]). |
| Beta | Use caution when shipping. Epic supports backward compatibility for assets, and the APIs are stable ([doc][beta]). |
| No label | The page shows neither banner. I found no statement by Epic that "no label" means Production Ready. |

There are five places to look, and they do not always agree:

1. the banner on the documentation page ("Learn to use this Experimental feature, but use caution when shipping with it"),
2. the two list pages [Experimental Features][exp] and [Beta Features][beta],
3. the banner on the plugin's page in the [Plugin Index][pidx],
4. the headings of the [5.9 release notes][rn59],
5. the release notes of older versions, where the phrase "Production Ready" still appears.

The tables in section 3 use sources 1 and 3. I read them by script from the 5.9 pages. Section 4 lists the disagreements.

**All plugins counted.** I read all 889 plugin pages of the index by script ([tested][pidx]):

| Label in the Plugin Index | On by default | Off | Sum |
|---|---|---|---|
| None | 129 | 251 | 380 |
| Beta | 30 | 193 | 223 |
| Experimental | 19 | 262 | 281 |
| Deprecated | 0 | 5 | 5 |
| Sum | 178 | 711 | 889 |

`AllToolsets` is not in the index, so this count does not contain it.

## 3. Label tables

How to read the columns:

- **Page label**: the banner on the linked 5.9 page. "None" means that the page gives no label.
- **Plugin**: the exact name for the `.uproject`, then the label in the Plugin Index, then the default state (ON = enabled by default).
- **C++ modules**: names for `Build.cs`. Module names come from the Plugin Index or the API reference.

### 3.1 World

| Feature | Page label | Plugin | C++ modules | Decision |
|---|---|---|---|---|
| World Partition | None [doc][wp] | none, part of the engine | `Engine`; editor `WorldPartitionEditor` | use |
| One File Per Actor | None [doc][ofpa] | none | `Engine` | use, comes with World Partition |
| Data Layers | None [doc][dlay] | none | `Engine`; editor `DataLayerEditor` | use, few runtime layers |
| External Data Layers | None, but behind an Experimental preference [doc][dlay] | `GameFeatures`: Beta, off [doc][p-GameFeatures] | not needed | skip |
| Level Instances, Packed Level Actors | None. The page calls them a "Production-ready process used across Epic Games' own large open-world titles" [doc][li] | none | `Engine`; editor `LevelInstanceEditor` | use |
| HLOD | None. Standalone HLOD is experimental [doc][hlod] | `WorldPartitionHLODUtilities`: none, ON [doc][p-WorldPartitionHLODUtilities] | `WorldPartitionHLODUtilities` (editor) | use |
| PCG framework | None [doc][pcg] | `PCG`: none, ON [doc][p-PCG] | `PCG`, `PCGCompute`; editor `PCGEditor` | use |
| PCG on the GPU | Beta. The GPU Static Mesh Spawner is "experimental" [doc][pcgg] | part of `PCG` | `PCGCompute` | small ground detail only |
| PCG runtime generation | None [doc][pcgm] | part of `PCG` | `PCG` | small ground detail only |
| PCG shape grammar | None [doc][pcgs] | one node needs `PCGGeometryScriptInterop`: Beta, off [doc][p-PCGGeometryScriptInterop] | `PCGGeometryScriptInterop` | use for facades and fences |
| PCG Primitives (ready subgraphs and examples) | None on the page that describes it [doc][cspcg] | `PCGPrimitives`: Experimental, off [doc][p-PCGPrimitives] | none, content only | try it in a test project |
| PCG Biome | Experimental [doc][pcgb] | `PCGBiomeCore`: Experimental, off [doc][p-PCGBiomeCore] | not needed | skip |
| PCG Editor Mode | Experimental [doc][pcge] | part of `PCG` | not needed | skip, it needs a person |
| Procedural Vegetation Editor | No banner, but the text says "PVE is experimental" [doc][pve] | no page in the Plugin Index under that name | not needed | skip |
| Landscape | None [doc][land] | none; `LandscapePatch`: none, off [doc][p-LandscapePatch] | `Landscape`, `Foliage`; editor `LandscapeEditor` | use |
| Mesh Terrain | Experimental [doc][mesht] | `MeshPartition` and `MeshTerrainMode`: Experimental, off [doc][p-MeshPartition] | `MeshPartition` | skip |
| Fast Geometry Streaming | No documentation page found, only a knowledge base article [web][kbfastgeo]. Old notes say Experimental [olddoc][rn56] | `FastGeoStreaming`: Experimental, off [doc][p-FastGeoStreaming] | not needed | skip at first, measure later |
| Water | None [doc][water] | `Water`: Experimental, off, but loaded by `ChaosCloth` [doc][p-Water] | `Water` | only if the map needs it |

### 3.2 Crowds, behaviour and navigation

| Feature | Page label | Plugin | C++ modules | Decision |
|---|---|---|---|---|
| Mass Entity | None as a banner; the hub page carries the tag "experimental" [doc][masse] | none, engine module | `MassEntity`, `MassCore`, `MassSignals` | use behind an interface |
| Mass Gameplay | None. ISM animation and replication are "considered experimental" [doc][massg] | `MassGameplay`: Experimental, off [doc][p-MassGameplay] | `MassCommon`, `MassActors`, `MassLOD`, `MassMovement`, `MassRepresentation`, `MassSimulation`, `MassSmartObjects`, `MassSpawner` | use behind an interface |
| Mass AI | No page found | `MassAI`: Experimental, off [doc][p-MassAI] | `MassAIBehavior`, `MassNavigation`, `MassZoneGraphNavigation`, `MassNavMeshNavigation` | use behind an interface |
| Mass Avoidance | Experimental [doc][massa] | part of `MassAI` | `MassNavigation` | use behind an interface |
| Mass Crowd | No page found, only API pages [doc][mcrowd] | `MassCrowd`: Experimental, off [doc][p-MassCrowd] | `MassCrowd` | use behind an interface |
| MetaHuman Crowds | Experimental [doc][mhc] | `MetaHumanCrowd`: Experimental, off [doc][p-MetaHumanCrowd] | `MetaHumanCrowd` | test later in a second project |
| ZoneGraph | No page found, only API pages [doc][zg]. "Maintenance mode" according to an Epic engineer in 2025 [web][fmassroad] | `ZoneGraph`, `ZoneGraphAnnotations`: Experimental, off [doc][p-ZoneGraph] | `ZoneGraph`, `ZoneGraphAnnotations` | only as an export of an own lane graph |
| Mass Traffic | not in the engine, see 7.4 | none | none | own code |
| StateTree | None [doc][st] | `StateTree`: none, off [doc][p-StateTree]; `GameplayStateTree`: none, ON [doc][p-GameplayStateTree] | `StateTreeModule`, `GameplayStateTreeModule` | use |
| Smart Objects | None [doc][so] | `SmartObjects`: none, off [doc][p-SmartObjects]; `GameplayBehaviorSmartObjects`, `GameplayInteractions`: Experimental, off [doc][p-GameplayInteractions] | `SmartObjectsModule` | use the core, skip the two extras |
| Navigation system | None [doc][nav] | none | `NavigationSystem`, `Navmesh`, `AIModule` | use |
| World Partitioned Navigation Mesh | Experimental [doc][navwp] | none | `NavigationSystem` | test early |
| Navigation invokers | None [doc][navinv] | none | `NavigationSystem` | use as the fallback |
| Automatic navigation links | Experimental [doc][navlink] | none | `NavigationSystem` | skip |

### 3.3 Movement and animation

| Feature | Page label | Plugin | C++ modules | Decision |
|---|---|---|---|---|
| Character Movement Component | None [doc][cmc]; "Battle-hardened with many shipped projects" [doc][movercmc] | none | `Engine` | use |
| Mover | Experimental [doc][mover] | `Mover`: Experimental, off [doc][p-Mover] | `Mover` | skip |
| Motion matching (Pose Search) | None; two channels and a few settings are experimental [doc][mm] | `PoseSearch`: none, off [doc][p-PoseSearch] | `PoseSearch` | use |
| Chooser | Experimental banner on the page [doc][choo] | `Chooser`: none, off [doc][p-Chooser] | `Chooser` | use |
| Unreal Animation Framework (UAF) | No page found; "Experimental" in the 5.9 notes [doc][rn59] | `UAF`: Experimental, off, but loaded by `IKRig` [doc][p-UAF] | `UAF` | do not author for it |
| Motion Warping | None [doc][mw] | `MotionWarping`: Beta, off [doc][p-MotionWarping] | `MotionWarping` | use |
| Animation Warping | None [doc][posew] | `AnimationWarping`: none, off, loaded by `PoseSearch` [doc][p-AnimationWarping] | `AnimationWarpingRuntime` | use |
| Control Rig | None [doc][cr] | `ControlRig`: none, ON [doc][p-ControlRig] | `ControlRig` | use |
| Modular Control Rigs | Experimental [doc][crmod] | `ControlRigModules`: Beta, ON [doc][p-ControlRigModules] | not needed | skip |
| Full Body IK | None [doc][fbik] | `FullBodyIK`: none, off, loaded by `IKRig` [doc][p-FullBodyIK] | `FullBodyIK`, `PBIK` | use |
| IK Rig and IK Retargeter | None [doc][ikr] | `IKRig`: none, ON [doc][p-IKRig] | `IKRig` | use |
| Ragdoll, physical animation | None [doc][pda] | none; `PhysicsControl`: none, off [doc][p-PhysicsControl] | `Engine`, `PhysicsCore`; `PhysicsControl` | use |
| Animation Budget Allocator | None [doc][aba] | `AnimationBudgetAllocator`: none, off [doc][p-AnimationBudgetAllocator] | `AnimationBudgetAllocator` | use |
| Animation Sharing | None [doc][ashare] | `AnimationSharing`: none, ON [doc][p-AnimationSharing] | `AnimationSharing` | optional |

### 3.4 Physics

| Feature | Page label | Plugin | C++ modules | Decision |
|---|---|---|---|---|
| Chaos Vehicles | None [doc][veh] | `ChaosVehiclesPlugin`: Experimental, off [doc][p-ChaosVehiclesPlugin] | `ChaosVehicles` (plugin); `ChaosVehiclesCore`, `ChaosVehiclesEngine` (engine) | use |
| Chaos Modular Vehicles | None [doc][mveh] | `ChaosModularVehicle`: Experimental, off [doc][p-ChaosModularVehicle]; `ChaosModularVehicleExamples`: Beta, off [doc][p-ChaosModularVehicleExamples] | not needed | skip |
| Destruction, Geometry Collections | None [doc][destr] | `GeometryCollectionPlugin`, `Fracture`, `PlanarCut`: Beta, off [doc][p-GeometryCollectionPlugin]; `ChaosEditor`, `ChaosSolverPlugin`: Beta, ON [doc][p-ChaosEditor] | `GeometryCollectionEngine`, `FieldSystemEngine`, `ChaosSolverEngine` | use for chosen props |
| Chaos Cloth | None [doc][clo] | `ChaosCloth`: none, ON [doc][p-ChaosCloth] | `ChaosCloth`, `ClothingSystemRuntimeCommon`, `ClothingSystemRuntimeInterface` | use for the main characters |
| Cloth assets (Panel Cloth) | None [doc][pclo] | `ChaosClothAsset`: none, off [doc][p-ChaosClothAsset]; editing also needs `ChaosClothAssetDataflowNodes`, `ChaosClothAssetEditorCore`: none, off | `ChaosClothAssetEngine` | later |
| Chaos Flesh | None [doc][flesh] | `ChaosFlesh`: Experimental, off [doc][p-ChaosFlesh] | not needed | skip |

### 3.5 Audio

| Feature | Page label | Plugin | C++ modules | Decision |
|---|---|---|---|---|
| MetaSounds | None on the hub [doc][ms]; Beta on the quick start [doc][msq] and on the Builder API page [doc][msb] | `Metasound`: none, ON [doc][p-Metasound] | `MetasoundEngine`, `MetasoundFrontend`, `MetasoundGraphCore`, `MetasoundStandardNodes` | use |
| Sound Attenuation | None [doc][att] | none | `Engine`, `AudioMixer` | use |
| Convolution reverb | None [doc][conv] | `Synthesis`: none, ON [doc][p-Synthesis] | `Synthesis` | use |
| Audio Modulation | None [doc][amod] | `AudioModulation`: none, off [doc][p-AudioModulation] | `AudioModulation` | use |
| Audio Gameplay Volumes | Beta [doc][agv] | `AudioGameplayVolume`: Beta, off [doc][p-AudioGameplayVolume] | `AudioGameplayVolume` | use |
| Soundscape | Beta [doc][ssc] | `Soundscape`: Beta, off [doc][p-Soundscape] | `Soundscape` | use |
| Audio Link | Beta [doc][alink] | none, engine modules | `AudioLinkCore`, `AudioLinkEngine` | not needed |
| Binaural spatialization | None [doc][spat] | `Spatialization`: none, off [doc][p-Spatialization] | `Spatialization` | optional, headphones only |

### 3.6 Input, UI, gameplay, text and sun

| Feature | Page label | Plugin | C++ modules | Decision |
|---|---|---|---|---|
| Enhanced Input | None; "enabled by default" [doc][ei] | `EnhancedInput`: none, ON [doc][p-EnhancedInput] | `EnhancedInput` | use |
| Common UI | None [doc][cui] | `CommonUI`: none, off [doc][p-CommonUI] | `CommonUI`, `CommonInput` | use |
| Common UI together with Enhanced Input | Experimental [doc][cuiei] | part of `CommonUI` | `CommonInput` | use after a test, see section 4 |
| UMG Viewmodel | Beta [doc][vm] | `ModelViewViewModel`: Beta, off, loaded by `Metasound` [doc][p-ModelViewViewModel] | `ModelViewViewModel`, `FieldNotification`, `UMG` | use |
| Gameplay Ability System | None [doc][gas] | `GameplayAbilities`: none, off, loaded by `SmartObjects` [doc][p-GameplayAbilities] | `GameplayAbilities`, `GameplayTags`, `GameplayTasks` | not needed |
| Gameplay Camera System | Experimental [doc][gcam] | `GameplayCameras`: Experimental, ON [doc][p-GameplayCameras] | not needed | do not use |
| Camera shakes | None [doc][shake] | `EngineCameras`: none, ON [doc][p-EngineCameras] | `Engine`, `EngineCameras` | use |
| Save Game system | None [doc][save] | none | `Engine` | use |
| Level Streaming Persistence | No page found | `LevelStreamingPersistence`: Experimental, off [doc][p-LevelStreamingPersistence] | not needed | skip |
| Localization | None [doc][loc]. The Localization Dashboard is "still classed as experimental" but "stable" [doc][loct] | none | `Core` | use the commandlet |
| String Tables | None [doc][strt] | none | `Core`, `Engine` | use |
| SunPosition | None [doc][sun] | `SunPosition`: none, off [doc][p-SunPosition] | `SunPosition` | use |
| GeoReferencing | None [doc][geo] | `GeoReferencing`: none, off [doc][p-GeoReferencing] | `GeoReferencing` | use |
| Iris | Experimental [doc][iris] | `Iris`: Beta, off [doc][p-Iris] | `IrisCore` | not needed |
| Online Services | Beta [doc][onl] | `OnlineServices`: none, off [doc][p-OnlineServices] | not needed | not needed |

### 3.7 Tools that the scripts need

| Feature | Page label | Plugin | C++ modules | Decision |
|---|---|---|---|---|
| Python in the editor | Experimental [doc][pyed] | `PythonScriptPlugin`: Beta, off, loaded by `Niagara` [doc][p-PythonScriptPlugin] | `PythonScriptPlugin` (editor) | use |
| Editor Scripting Utilities | None [doc][edscr] | `EditorScriptingUtilities`: Beta, off, loaded by `PCG` [doc][p-EditorScriptingUtilities] | `EditorScriptingUtilities` (editor) | use |
| Geometry Scripting | Beta on the introduction page [doc][geos] | `GeometryScripting`: none, off [doc][p-GeometryScripting] | `GeometryScriptingCore`; editor `GeometryScriptingEditor` | use |
| Functional tests | None [doc][ftest] | `FunctionalTestingEditor`: none, off [doc][p-FunctionalTestingEditor]; `PythonAutomationTest`: Beta, off [doc][p-PythonAutomationTest] | `FunctionalTesting` | use, in the editor only |
| Gauntlet | None [doc][gaunt] | `Gauntlet`: Beta, off [doc][p-Gauntlet] | `Gauntlet` | not needed, see section 20 |
| Unreal MCP | Experimental [doc][mcp] | `ModelContextProtocol`: Experimental, ON [doc][p-ModelContextProtocol] | `ModelContextProtocol` | switch off |
| Toolsets for AI agents | Experimental [doc][mcp] | `AllToolsets`: no page in the Plugin Index; on since 5.9 Preview 2 [web][prev2] | not needed | switch off |
| Fab window | no 5.9 page checked | `Fab`: none, ON [doc][p-Fab] | not needed | switch off in the game project |
| Android File Server | None [doc][afs] | `AndroidFileServer`: none, ON [doc][p-AndroidFileServer] | not needed | switch off, the game is for Windows |

## 4. "Production Ready" in older notes, and where Epic's pages disagree

### 4.1 The last explicit statement per feature

The phrase only appears in the notes of 5.0 to 5.8. All rows are quotes or close paraphrases.

| Feature | Statement | Version |
|---|---|---|
| Control Rig | "now Production-Ready and enabled by default" | 5.0 [olddoc][rn50] |
| StateTree | "now considered production ready" | 5.1 [olddoc][rn51] |
| Animation Warping | "now production ready" | 5.1 [olddoc][rn51] |
| Audio Modulation | "no longer a Beta feature" | 5.1 [olddoc][rn51] |
| Motion Matching | "becomes Production Ready in Unreal Engine 5.4" | 5.4 [olddoc][rn54] |
| Chaos Destruction | "now Production Ready with Unreal Engine 5.4" | 5.4 [olddoc][rn54] |
| MetaSounds | "now production-ready and out of Beta" | 5.4 [olddoc][rn54] |
| Choosers | "have arrived and are production ready in 5.5" | 5.5 [olddoc][rn55] |
| Geometry Scripting | moved "out of 'Beta' status" | 5.5 [olddoc][rn55] |
| PCG framework | "now Production Ready with the release of UE 5.7" | 5.7 [olddoc][rn57] |
| Chaos Cloth | "With UE 5.8, Chaos cloth is production ready" | 5.8 [olddoc][rn58] |
| Common UI | "Bring Common UI out of beta, it is now production ready" | 5.8 [olddoc][rn58] |
| Physics Control | "now marked as ready for production use" | 5.8 [olddoc][rn58] |
| Iris | "now production-ready for licensees in UE 5.8" | 5.8 [olddoc][rn58] |

I searched the release notes from 5.0 to 5.9 and found **no** such sentence for World Partition, One File Per Actor, Data Layers, Level Instances, HLOD, Smart Objects, Enhanced Input, the Gameplay Ability System or Chaos Vehicles (tested, same pages). For these the honest status is "no label".

### 4.2 Conflicts

| Feature | Source A | Source B | How I would treat it |
|---|---|---|---|
| Chooser | 5.9 page: Experimental [doc][choo] | Plugin Index: no label [doc][p-Chooser]; 5.5 notes: production ready [olddoc][rn55] | usable |
| Common UI with Enhanced Input | Page: Experimental, "We do not recommend attempting to ship titles with this feature at this time". That sentence starts with "As of UE 5.2" [doc][cuiei] | 5.9 notes: "Common UI and Input Routing (Beta)" [doc][rn59] | the page text is old; use it, but test it |
| UMG Viewmodel | Page and plugin: Beta [doc][vm] | 5.9 notes heading: "UMG View Models and In-World Widgets (Experimental)" [doc][rn59] | the heading seems to cover new parts only (my reading); use the plain viewmodel |
| Iris | Page: Experimental [doc][iris]; plugin: Beta [doc][p-Iris] | 5.8 notes: production-ready [olddoc][rn58] | irrelevant for one player |
| Destruction | Plugins: Beta [doc][p-GeometryCollectionPlugin] | 5.4 notes: Production Ready [olddoc][rn54] | usable |
| MetaSounds | Quick start and Builder API pages: Beta [doc][msb] | 5.4 notes: production-ready [olddoc][rn54] | usable; the Builder API is Beta |
| Python in the editor | Page: Experimental [doc][pyed] | Plugin: Beta [doc][p-PythonScriptPlugin] | there is no other way for unattended authoring |
| Geometry Scripting | Introduction page: Beta [doc][geos] | Plugin: no label [doc][p-GeometryScripting]; 5.5 notes: out of Beta [olddoc][rn55] | usable |
| Chaos Vehicles, Modular Vehicles, Chaos Flesh, Mass Gameplay | Pages: no label | Plugins: Experimental [doc][p-ChaosVehiclesPlugin] | trust the plugin tag |
| Default state of Unreal MCP | Set-up page: on by default, the server starts with the editor [doc][mcp] | PCG guide for language models: "disabled by default", and the server does not start on its own [doc][pcgllm] | the release post says that it starts with the editor [web][rel59]; so name the plugin in the `.uproject` |

## 5. Making assets by script in 5.9

These Python classes are documented for 5.9. This answers the question "can a graph be authored from text or code" for each system. The Python API site serves 5.8 unless the address ends in `?application_version=5.9` ([tested][pymod]).

The entry points are module functions: `unreal.get_editor_subsystem(cls)`, `unreal.get_engine_subsystem(cls)` and `unreal.get_world_subsystem(world, cls)` ([doc][pymod]).

| System | Class | Main calls |
|---|---|---|
| World Partition | world subsystem `WorldPartitionSubsystem` [doc][py-WorldPartitionSubsystem] | `add_runtime_partition(name, partition_class)`, `get_runtime_partition(name)`, `add_hlod_setup(partition_name, setup_name)`, `set_hlod_setup_layers(...)`, `check_for_errors()`, `repair_errors()` |
| Data Layers | editor subsystem `DataLayerEditorSubsystem` [doc][py-DataLayerEditorSubsystem] | `create_data_layer_instance(parameters)`, `add_actors_to_data_layer(actors, data_layer)`, `set_data_layer_initial_runtime_state(...)` |
| Level Instances | world subsystem `LevelInstanceSubsystem` [doc][py-LevelInstanceSubsystem] | `create_level_instance_from_actors(actors, level_package_name, creation_type, pivot_type, pivot_actor)`, `edit_level_instance(...)`, `commit_level_instance(...)` |
| Landscape | editor subsystem `LandscapeEditorSubsystem` [doc][py-LandscapeEditorSubsystem] | `create_landscape(...)`, `import_heightmap_from_file(...)`, `set_heightmap_data(...)`, `import_weightmap_from_file(...)`, `create_target_layer_info(...)` |
| PCG graphs | editor subsystem `PCGEditorSubsystem` [doc][py-PCGEditorSubsystem]; asset class `PCGGraph` [doc][py-PCGGraph] | `create_graph`, `add_node(... json_params ...)`, `connect_node_pins`, `set_graph_params`, `spawn_graph_instance`, `execute_graph_instance` |
| StateTree | editor subsystem `StateTreeEditingSubsystem` [doc][py-StateTreeEditingSubsystem], `StateTreeEditorData` [doc][py-StateTreeEditorData], `StateTreeState` [doc][py-StateTreeState] | `add_sub_tree`, `add_child_state`, `add_task`, `add_transition`, `copy_states` and `paste_states` (states as text), `compile_with_result` |
| Smart Objects | editor subsystem `SmartObjectsEditorSubsystem` [doc][py-SmartObjectsEditorSubsystem] | `build_world_partition_collections(world)`, `set_binding(...)` |
| Mass entity configs | editor subsystem `MassEntityConfigEditorSubsystem` [doc][py-MassEntityConfigEditorSubsystem] | `add_assorted_fragment(trait, fragment_type, values_text)`, `add_assorted_tag(trait, tag_type)` |
| MetaSounds | engine subsystem `MetaSoundBuilderSubsystem` [doc][py-MetaSoundBuilderSubsystem], editor subsystem `MetaSoundEditorSubsystem` [doc][py-MetaSoundEditorSubsystem] | `create_source_builder(...)`, builder calls, then `build_to_asset(builder, author, asset_name, package_path)` |
| Widgets | editor subsystem `WidgetBlueprintEditorSubsystem` [doc][py-WidgetBlueprintEditorSubsystem] | `create_widget_blueprint(folder_path, asset_name, parent_class)`, `create_and_add_widget(...)`, `compile_widget_blueprint(...)`, `export_widget_preview_to_png(...)` |
| Viewmodel bindings | editor subsystem `MVVMEditorSubsystem` [doc][py-MVVMEditorSubsystem] | `add_view_model(widget_blueprint, view_model)`, `add_binding(widget_blueprint)` |
| IK rigs and retargeting | `IKRigToolset` [doc][py-IKRigToolset], `IKRetargeterToolset` [doc][py-IKRetargeterToolset], `IKRetargetBatchOperation` [doc][py-IKRetargetBatchOperation] | `create_ik_rig(package_path, asset_name)`, `apply_auto_generated_retarget_definition(ik_rig)`, `apply_auto_fbik(ik_rig)`, `duplicate_and_retarget(...)`, `run_batch_retarget_with_results(inputs)` |
| Chooser tables | asset class `ChooserTable` [doc][py-ChooserTable] | `add_column(column_type)`, `add_row(result_type)`, `auto_populate_all()` |
| Destruction, cloth (Dataflow) | editor subsystem `DataflowScriptingSubsystem` [doc][py-DataflowScriptingSubsystem] | `create_asset_with_dataflow(asset_class, asset_path, template_path)`, `add_node(...)`, `add_link(...)` |
| Motion matching | factories `PoseSearchSchemaFactory` [doc][py-PoseSearchSchemaFactory] and `PoseSearchDatabaseFactory` [doc][py-PoseSearchDatabaseFactory]; asset `PoseSearchSchema` [doc][py-PoseSearchSchema] | `skeletons`, `channels` and `sample_rate` of the schema are writable properties. The database needs a small C++ helper, see section 9.2 |
| Control Rig graphs | factory `ControlRigBlueprintFactory` [doc][py-ControlRigBlueprintFactory], `RigVMBlueprint` [doc][py-RigVMBlueprint], `RigVMController` [doc][py-RigVMController] | `create_new_control_rig_asset(desired_package_path)`, `get_controller()`, `add_unit_node_from_struct_path(...)`, `add_link(...)`, `export_nodes_to_text(...)`, `import_nodes_from_text(text)`, `generate_python_commands()` |
| Blueprint graphs | `BlueprintToolset` [doc][py-BlueprintToolset], plugin `BlueprintToolsets`, Experimental, off [doc][p-BlueprintToolsets] | `create`, `add_variable`, `create_node`, `connect_pins`, `compile_blueprint(blueprint, warnings_as_errors=False)` |
| Animation Blueprints | factory `AnimBlueprintFactory` [doc][py-AnimBlueprintFactory]; `UAnimBlueprintDslToolset` [doc][abpdsl], plugin `AnimBlueprintToolset`, Experimental, off [doc][p-AnimBlueprintToolset] | the graph as text, see below |

**Blueprint and Animation Blueprint graphs as text.** 5.9 contains `GraphDsl`, an "S-expression language runtime for authoring and editing Unreal graph assets". It is Experimental and off ([doc][p-GraphDsl]). Two classes use it: `UBlueprintDslToolset` ([doc][bpdsl]) and `UAnimBlueprintDslToolset`, which covers "AnimGraphs, state machines, and transition rules" ([doc][abpdsl]). Both have these static functions:

| Function | What it does |
|---|---|
| `Docs()` | returns the grammar and the reference of the dialect. I found the grammar on no web page. |
| `Schema(AssetPath, NodeType)` | returns the form of one node type |
| `Read(AssetPath, Scope, bIncludePositions)` | returns the graph as text and a revision |
| `Write(AssetPath, Dsl, Scope)` | "Transactionally applies a DSL document" |
| `Edit(AssetPath, Edits, Revision, Scope)` | exact text replacements |

They are made for AI agents, and the Python pages of the two classes list no functions. Python has `call_method`, which "allows calling methods that don't have Python glue" ([doc][pyobj]). Composed, not run:

```python
tool = unreal.get_default_object(unreal.AnimBlueprintDslToolset)
unreal.log(tool.call_method("Docs"))                      # save this once as a text file and commit it
result = tool.call_method("Write", args=("/Game/Anim/ABP_Hero", graph_text, scope))   # Docs() explains scope
for w in result.warnings:                                 # unreal.GraphDslWriteResult
    unreal.log_warning(w)
```

Sources: [doc][pymod], [doc][py-GraphDslWriteResult]. Keep the text file as the master and write in one direction only. In 5.8.4 the older tool of this kind changed Blueprints although it should only read them ([web][fdsl58]), and in 5.9.0 `Diff` crashed the editor in one case ([web][fdsl59]).

Three rules for unattended runs:

- Python raises a `RuntimeError` when the World Partition calls refuse to work, so let the script fail loudly ([doc][py-WorldPartitionSubsystem]).
- PCG generation and other asynchronous jobs only advance while the editor ticks ([doc][py-PCGEditorSubsystem]). My conclusion is that a plain Python commandlet, which has no editor tick, cannot wait for them. Use the PCG builder commandlet from section 6.6 or a full editor with a tick callback.
- `MVVMEditorSubsystem.remove_binding` silently did nothing in 5.9 Preview 2. Epic's way out was `MVVMToolset.RemoveWidgetViewBinding` with the `BindingId` ([web][prev2]). The final notes do not mention a fix ([tested][rn59]). Check the result after each call.

The toolset plugins, for example `BlueprintToolsets` and `PCGToolset`, are written for AI agents that work through Unreal MCP. These two are Experimental and off by default ([doc][p-BlueprintToolsets], [doc][p-PCGToolset]). The collecting plugin `AllToolsets` is on since 5.9 Preview 2 and loads every default toolset ([web][prev2], [doc][mcp]). Epic writes that such work should be supervised and not run fully on its own ([doc][pcgllm]). Prefer C++ base classes with small Blueprint children over generated Blueprint graphs.

## 6. World building

### 6.1 World Partition

**Set-up facts**

- World Partition needs no plugin. A new world uses the class `WorldPartitionRuntimeHashSet` with one main partition of type Loose Hierarchical Grid: cell size 12,800 cm, loading range 25,600 cm, 2D ([doc][wp]).
- Epic's advice is to start with a single partition, because more than one can cost performance ([doc][wp]).
- Epic's own city, the Big City map in City Sample, uses one partition with a cell size and a loading range of 12,800 cm each ([doc][wp]).
- The template maps Blank, First Person, Third Person, Top Down and Vehicle Advanced use World Partition but have **Enable Streaming switched off**. A script must call `set_streaming_enabled(True)` ([doc][wp]).
- Runtime Cell Transformers rewrite a cell when it is generated. The ISM transformer merges static mesh actors into instances. The FastGeo transformer needs the Experimental plugin `FastGeoStreaming` ([doc][wp]). Epic has a guide for it in its knowledge base, which my tool could not read because the page needs JavaScript ([web][kbfastgeo]). A crash of FastGeo with hardware ray tracing in 5.6 was reported as fixed for 5.7 ([web][ffastgeo]). Try it only after the city streams well without it.
- Cooking runs the streaming generation, so no extra build step is needed for the cells ([doc][wp]).

**Main limits**

- An actor that another actor references directly is loaded together with it and is excluded from the transformers. Use soft references ([doc][wp]).
- Blueprint actors that contain logic are not transformed either ([doc][wp]). Keep scenery free of logic.
- An actor that a Level Blueprint references becomes always loaded ([doc][wp]). Do not use Level Blueprints.
- A far-away reference pushes the whole group of actors to a high grid level, where cells are large ([doc][wp]).

Grid set-up by script. Composed from the documented signatures, not run:

```python
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
wp = unreal.get_world_subsystem(world, unreal.WorldPartitionSubsystem)
wp.set_streaming_enabled(True)                     # raises RuntimeError when refused
name = wp.get_runtime_partition_names()[0]
grid = wp.get_runtime_partition(name)              # RuntimePartitionLHGrid
grid.set_editor_property("cell_size", 12800)
grid.set_editor_property("loading_range", 25600)
for message in wp.check_for_errors():
    unreal.log_warning(str(message))
```

Sources: [doc][py-WorldPartitionSubsystem], [doc][py-RuntimePartitionLHGrid], [doc][py-UnrealEditorSubsystem], [doc][pymod].

Useful console commands ([doc][wp]): `wp.Runtime.ToggleDrawRuntimeHash2D`, `wp.Runtime.ToggleDrawRuntimeHash3D`, `wp.Runtime.HashSet.ShowDebugDisplayLevel`.

Convert an old level, exactly as on Epic's page ([doc][wp]):

```bat
UnrealEditor.exe Project -run=WorldPartitionConvertCommandlet Map.umap -AllowCommandletRendering
```

### 6.2 One File Per Actor

- It is an editor feature. Each actor is saved in its own file, and cooking puts the actors back into the level files ([doc][ofpa]). The files are in `Content/__ExternalActors__/<level path>`, and a second folder `Content/__ExternalObjects__` holds other objects of the level ([web][fextact], [web][fexthlod]). Both belong into the repository: without them the level is broken ([web][fextact]).
- It is on by default when World Partition is on ([doc][ofpa]).
- Consequence for Git: a generated city produces a very large number of small binary files. Prefer Packed Level Actors, instanced meshes and PCG over single actors (my conclusion).

### 6.3 Data Layers

- They need World Partition. There are Editor layers and Runtime layers. Runtime layers have the states Unloaded, Loaded and Activated. C++ uses `UDataLayerManager` ([doc][dlay]).
- Each unique combination of runtime layers in a cell creates its own streaming level. Many layers therefore multiply the streaming levels and slow streaming down ([doc][dlay]).
- Landscape and foliage get their layers only from the active Actor Editor Context at creation time. They cannot be reassigned with the usual methods ([doc][dlay]).
- Good uses in this game are mission states and changed places. Do not use them for day and night (my advice).

### 6.4 Level Instances and Packed Level Actors

- A Packed Level Actor keeps only the static meshes of a level, as instanced meshes in a Blueprint. Epic recommends it for dense, visual-only set-ups such as facades ([doc][li]).
- A Level Instance is Embedded by default. Its actors join the grid of the world, so no Level Blueprint works inside it ([doc][li]).
- Embedding silently falls back to Standalone when the source level does not use One File Per Actor and lacks actor metadata. The streaming generation log reports it ([doc][li]).
- Standalone instances add a level to stream for each instance. Avoid many of them ([doc][li]).
- Property Overrides, Actor Filters and Editor Paths are experimental ([doc][li]).

Composed from the documented signature, not run:

```python
li = unreal.get_world_subsystem(world, unreal.LevelInstanceSubsystem)
new_actor = li.create_level_instance_from_actors(
    actors, "/Game/Levels/LI_Block01",
    creation_type=unreal.LevelInstanceCreationType.LEVEL_INSTANCE,
    pivot_type=unreal.LevelInstancePivotType.CENTER_MIN_Z)
```

Source: [doc][py-LevelInstanceSubsystem]. The call fails when the package name already exists ([doc][li]). The other values of `LevelInstanceCreationType` are on its page ([doc][py-LevelInstanceCreationType]).

### 6.5 HLOD

- Layer types are Instancing, Merged Mesh, Simplified Mesh, Approximated Mesh, Custom HLOD Actor and a custom builder ([doc][hlod]).
- Epic calls the Instancing type ideal for trees and for Nanite meshes, which keep their full quality ([doc][hlod]).
- An actor takes part only when it is visible, spatially loaded, has "Include Actor in HLOD" on, and has at least one static mesh component that is not Movable ([doc][hlod]).
- On Runtime Hash Set worlds, the cell size and the loading range of an HLOD level belong to the **HLOD Setup of the runtime partition**, not to the HLOD Layer asset. By default each HLOD Setup doubles the cell size and the loading range of the partition below it ([doc][hlod]).
- An Instancing layer cannot be a parent layer. The editor clears it and logs an error ([doc][hlod]).
- "Force Ray Tracing Far Field" puts the HLOD meshes into the ray tracing far field, which matters for hardware Lumen in a city ([doc][hlod], [doc][py-HLODLayer]).
- Landscape HLOD textures are at most 1024 pixels wide by default ([doc][hlod]).
- `wp.Editor.HLOD.DumpStats` writes a CSV file to `Saved/Logs/WorldPartition` ([doc][hlod]). It is a good number to track from build to build.

### 6.6 Builder commandlets

These are the unattended way to build a partitioned world. The general form is ([doc][wpb]):

```bat
UnrealEditor.exe <Project> <Target> -run=WorldPartitionBuilderCommandlet -Builder=<BuilderClassName> [-AllowCommandletRendering] [-SCCProvider=<Provider>] [builder arguments]
```

- `<Target>` is a map name, a package path, a comma-separated list, a content folder such as `/Game/Maps`, a collection, or `*` for every map ([doc][wpb]).
- When a map fails, the commandlet logs a warning, goes on with the next map, and at the end "exits with a non-zero exit code" ([doc][wpb]). Check the exit code in the script.
- `-SCCProvider=None` runs without revision control. `-Unattended` shows no dialogs. `-log=Build.log` names the log file ([doc][wpb]).
- A rendering builder fails without `-AllowCommandletRendering` ([doc][wpb]).
- The commandlet saves its settings in an `.ini` file next to the map package after a successful run ([doc][wpb]). Expect that file in `git status`.

| Step | Builder | Rendering | Useful arguments |
|---|---|---|---|
| PCG | `PCGWorldPartitionBuilder` | used in Epic's example | `-IncludeGraphNames=PCG_A;PCG_B`, `-GenerateComponentEditingModeNormal`, `-IterativeCellLoading`, `-IterativeCellSize=25600`, `-AssetGatherAll` |
| Landscape | `WorldPartitionLandscapeBuilder` | required | `-IterativeCellSize=` |
| Navigation | `WorldPartitionNavigationDataBuilder` | not needed | none for the build. `-CleanPackages` "Deletes all navigation data packages instead of building them", so use it only in a separate run before the build |
| Smart Objects | `WorldPartitionSmartObjectCollectionBuilder` | not needed | none |
| Runtime virtual textures, only when the ground material streams them | `WorldPartitionRuntimeVirtualTextureBuilder` | required | none |
| HLOD | `WorldPartitionHLODsBuilder` | required for geometry | `-SetupHLODs`, `-BuildHLODs`, `-RebuildHLODs`, `-DeleteHLODs`, `-ReportOnly`, `-DumpStats` |
| Editor minimap | `WorldPartitionMiniMapBuilder` | required | none |

All rows: [doc][wpb]. The PCG builder generates **only** components whose editing mode is "Load As Preview", unless you pass one of the `-GenerateComponentEditingMode...` arguments. An error during generation fails the job ([doc][wpb]).

Example, taken from Epic's page and shortened to this project's case:

```bat
UnrealEditor.exe "C:\Work\MyGame\MyGame.uproject" "/Game/Maps/City" -run=WorldPartitionBuilderCommandlet -AllowCommandletRendering -Builder=WorldPartitionHLODsBuilder -SCCProvider=None -Unattended -log=HLOD.log
```

Run the steps in this order: PCG, landscape, navigation, smart objects, HLOD, minimap. The order is my advice. HLOD must see the final geometry.

### 6.7 Landscape or mesh terrain

| | Landscape | Mesh Terrain |
|---|---|---|
| Label | none [doc][land] | Experimental, "new experimental technology" [doc][mesht] |
| Plugins | none | `MeshPartition` and `MeshTerrainMode`, both Experimental and off [doc][p-MeshPartition], [doc][p-MeshTerrainMode] |
| Shape | height field only | overhangs, tunnels, cliffs, uneven resolution [doc][mesht] |
| Set-up by script | `LandscapeEditorSubsystem`, documented [doc][py-LandscapeEditorSubsystem] | builder `WorldPartitionMeshPartitionBuilder` [doc][wpb] |

Use Landscape. A coastal city is mostly flat, and bridges or tunnels can be meshes.

Limits of the scripted landscape ([doc][py-LandscapeEditorSubsystem]):

- In a World Partition world, `create_landscape` allows at most **16 components per axis**.
- The resolution per axis is `component_count * sections_per_component * quads_per_section + 1`. The largest layout, 16 components with 2 sections of 255 quads, gives 8161 vertices (my calculation).
- The class carries the sentence "The API is experimental: it may change or be removed in a later release without deprecation."
- The parameter `location` is the world-space **centre** of the landscape. The actor itself sits at the min XY corner. So give the middle of the map, not its corner.
- An axis may have at most 8192 vertices. `sections_per_component` is 1 or 2, and `quads_per_section` is 7, 15, 31, 63, 127 or 255.
- The height range is `Location.Z ± 256 * Scale.Z` in centimetres. Values outside are clamped.
- A height file holds **stored values, not centimetres**: `32768 + (Height - Location.Z) * 128 / Scale.Z`, with `Height` in centimetres. The map pipeline must write this number.
- `import_heightmap_from_file` takes 16-bit `.png`, `.r16` or `.raw`. It raises an error on a size mismatch, on a locked edit layer, and when streaming proxies are not loaded.
- A non-square `.r16` carries no size and cannot be imported. Use `.png` for a rectangle.
- `flip_y=True` is only for files whose first row is the landscape's **max Y** edge. A raster with north at the top has north in its first row. With the axes of section 15.2 (north is -Y) that is the min Y edge, so leave `flip_y` off.
- The merged result updates only when the landscape ticks or on the next merged read. Reading the merged result raises an error in a commandlet and with `-NullRHI`. Reading one edit layer by its name does not need rendering, as far as the page says.

```python
# signatures from the 5.9 documentation; the numbers are an example, not run
sub = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
land = sub.create_landscape(unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0),   # location is the centre
                            unreal.Vector(100, 100, 100),          # 1 m per quad, +-256 m
                            unreal.IntPoint(16, 16), 2, 63)         # 2017 x 2017 vertices
sub.import_heightmap_from_file(land, "Layer", r"D:\data\height.r16")   # first row = north = min Y, no flip_y
```

The first edit layer is named "Layer" ([doc][py-LandscapeEditorSubsystem]). Test the direction of the rows once with a known point.

### 6.8 PCG

**Label.** The hub page, the overview, the generation modes page, the World Partition page and the shape grammar page have no label ([doc][pcg], [doc][pcgo], [doc][pcgm], [doc][pcgwp], [doc][pcgs]). Epic called the framework Production Ready in 5.7 ([olddoc][rn57]). GPU processing is Beta ([doc][pcgg]).

**GPU nodes.** The page lists Attribute Partition, Copy Points, Cull Points Outside Actor Bounds, Custom HLSL, Data Count, Normal to Density, Static Mesh Spawner and Transform Points ([doc][pcgg]).

The GPU Static Mesh Spawner "is experimental". Its instances exist only in GPU memory at runtime. They have **no collision, no navigation, no ray tracing, no distance field lighting, no HLOD and no baked light** ([doc][pcgg]). Use it for grass and litter only. Buildings and street furniture must come from the CPU path.

**Runtime generation.** Set the generation trigger of the component to "Generate at Runtime" ([doc][pcgm]). The main console variables and defaults are ([doc][pcgm]):

| Variable | Default |
|---|---|
| `pcg.RuntimeGeneration.BasePoolSize` | 100 partition actors |
| `pcg.RuntimeGeneration.NumGeneratingComponents` | 16 |
| `pcg.FrameTime` | 16.667 ms per frame |
| `pcg.EditorFrameTime` | 50 ms per frame |

- When the pool runs out it doubles, which Epic calls an expensive operation to avoid during gameplay ([doc][pcgd]). Measure with `pcg.RuntimeGeneration.EnableDebugOverlay 1`. The overlay works in Editor and Development builds, not in Test or Shipping ([doc][pcgd]).
- `pcg.FrameTime` at 16.667 ms is far too much for a 60 fps game. Set about 2 to 3 ms in the project's `Config/DefaultEngine.ini` (my advice). Section 17 shows the line.

**Shape grammar from data.** A grammar is a text string, for example `{[A,P]:2,[BL,P]:1}*,[G,P]`. It can also arrive as a point attribute. The nodes are Subdivide Segment, Duplicate Cross-Sections, Spline to Segment and Primitive Cross-Section. The last one needs the Geometry Script Interop plugin ([doc][pcgs]). This fits a pipeline that turns map data into facades and fences.

**Authoring a graph from code.** Composed from the documented signatures, not run. The node and pin names must come from `list_native_nodes()` and `get_native_node_schema(node_name)`:

```python
import json, unreal
pcg = unreal.get_editor_subsystem(unreal.PCGEditorSubsystem)
for n in pcg.list_native_nodes():
    unreal.log(str(n))                                   # exact native type names
g = pcg.create_graph("PCG_StreetTrees", "/Game/PCG")     # unsaved asset
a = pcg.add_node(g, "<native type>", "Sampler", json.dumps({}))
b = pcg.add_node(g, "<native type>", "Spawner", json.dumps({}))
pcg.connect_node_pins(a, "Out", b, "In")
unreal.EditorAssetLibrary.save_loaded_asset(g)
```

Source: [doc][py-PCGEditorSubsystem]. Only values that differ from the default belong into `json_params`. Epic advises to duplicate and change an example graph instead of starting from nothing. Examples lie in the content of the PCG Primitives plugin and in the `SampleContent` folder of the PCG plugin ([doc][pcgllm]).

**In C++.** The module is `PCG`. An own node needs a settings class based on `UPCGSettings` ([doc][pcgset]) and a class based on `IPCGElement`, which does the work ([doc][pcgel]). A C++ node that reads the map data directly is easier to test than a large graph (my advice).

**New in 5.9.** NavMesh Sampler, Editor Switch, Trapezoidal Decomposition, Find Closest Point on Spline and a reworked Execute Python Script node ([doc][rn59]). The Python node comes from `PCGPythonInterop`, which is Beta and off ([doc][p-PCGPythonInterop]).

### 6.9 Epic's own generated city: City Sample PCG

The City Sample project contains a second city that is made only with PCG. The first one was made with Houdini ([doc][cspcg]). All facts in this section come from that page unless another source is named.

- 18 PCG graphs run in a fixed order: terrain, districts, roads, highways, lots, ground, parking, buildings, rooftops, city edge and outer forest. The whole city can be generated again "within a few minutes".
- Splines steer everything: the city shape, the main roads and the highways.
- It has **no** Mass AI, no traffic and no traffic lights.
- It uses Mesh Terrain and the PCG Primitives plugin. Both are Experimental ([doc][mesht], [doc][p-PCGPrimitives]).
- Level streaming is off in the demo level, and the generated actors are not partitioned. Each graph has an option for that. The grid is 128 m by default. The partitioned city has about 2,600 actors, and the building graph makes one actor per building.
- Collision of the buildings has its own switch, because each unusual shape needs an own stored static mesh.
- Two ready subgraphs suit a city made from map data. `Assign_CitySample_Buildings` takes footprints as splines and can read the height from the attribute `@data.MaxHeight`. `Assign_ShapeGrammarDefinition` lays modular meshes along a spline, for example for roads, sidewalks and fences.

My advice: copy the order of the steps, the 128 m grid and the idea of one actor per building. Keep Landscape as the ground, because Mesh Terrain is Experimental. More about City Sample, Fab and MCP is in `docs/research/mcp-fab-citysample.md`.

## 7. Crowds and traffic

### 7.1 Mass Entity

- Mass Entity is an engine module, not a plugin. The modules are `MassEntity`, `MassSignals` and `MassCore` ([doc][massent], [doc][masssig], [doc][masscore]). There is no `MassEntity` page in the 5.9 Plugin Index (tested). Do not list it in the `.uproject`.
- The hub page has no banner, but it carries the tag "experimental" ([doc][masse]). The old Beta heading was in the 5.1 notes ([olddoc][rn51]).
- `MassInsights` (Beta) is on by default and records Mass work for Unreal Insights ([doc][p-MassInsights]).

### 7.2 Mass Gameplay, Mass AI, Mass Crowd

All three plugins are Experimental and off ([doc][p-MassGameplay], [doc][p-MassAI], [doc][p-MassCrowd]). They bring ZoneGraph, ZoneGraph Annotations, Smart Objects, StateTree, Pose Search and NavCorridor as dependencies ([doc][p-MassGameplay], [doc][p-MassAI]).

What they do:

- An entity can be shown as a high-resolution actor, a low-resolution actor, an instanced static mesh, an instanced skinned mesh, or nothing ([doc][massg], [doc][mrep]).
- There are four LOD levels, High, Medium, Low and Off. Each has a distance and a maximum count ([doc][massg]). That maximum count is the cap for expensive actors near the player.
- A `MassSpawner` actor places entities. Python can call `do_spawning()`, `do_despawning()`, `scale_spawning_count(scale)` and `get_count()` ([doc][py-MassSpawner]).
- Ready StateTree tasks exist for walking along lanes (`FMassZoneGraphPathFollowTask`), for standing (`FMassZoneGraphStandTask`), and for finding, claiming and using Smart Objects ([doc][maib]).
- Mass Crowd adds `UMassCrowdMemberTrait`, `UMassCrowdVisualizationTrait`, lane density and crossing states ([doc][mcrowd]).

Main limits:

- Animation of instanced static meshes is "considered experimental" ([doc][massg]). 5.9 adds layered animation on instanced **skinned** meshes: blend spaces plus manual layers. It is also Experimental ([doc][rn59]).
- `UMassVisualizationTrait` and `UMassDistanceVisualizationTrait` are "soft-deprecated". Use `MassStationaryVisualizationTrait` or `MassMovableVisualizationTrait` ([doc][mrep], [doc][py-MassMovableVisualizationTrait]).
- An Epic engineer wrote in April 2025 that he knows no date for Beta or production-ready Mass plugins, and that "some plugins may not ever become fully supported" ([web][fmassroad]).
- I found no general 5.9 how-to page for Mass Crowd or ZoneGraph, only the City Sample guide (section 7.4). Epic's older tutorial for Mass is now marked "LEGACY" and covers 5.2 ([web][fmass60]). Two complete examples exist for 5.9: City Sample (section 7.4) and MetaHuman Crowds.

**MetaHuman Crowds** is Epic's newest crowd set-up on top of Mass. It is Experimental ([doc][mhc]).

- Characters near the camera are full actors. Farther away they become instanced skinned meshes with baked animation, and very far away they are not drawn ([doc][mhcc]). You set the distances and the maximum number per level. Epic's example is 10 full actors and hundreds of instanced ones ([doc][mhcc]).
- The set-up is: a MetaHuman Collection with the crowd pipeline, MetaHuman Instances, a Mass Entity Config with the MetaHuman Crowd Visualization trait and the Crowd Member trait, and a `MetaHumanMassSpawner` actor ([doc][mhcc]).
- The spawner does not start by itself unless "Auto Spawn on Begin Play" is switched on ([doc][mhcc]).
- The steps are described for the editor window, but Python classes exist: `MetaHumanCollectionEditingSubsystem.open_collection_session(...)`, then `add_principal_asset`, `add_wardrobe_item`, `set_pipeline` and `apply_changes` ([doc][py-MetaHumanCollectionEditingSubsystem], [doc][py-MetaHumanCollectionSessionHandle]).
- The "MetaHuman Crowd Sample" on Fab is free, has a build for 5.9, and is flagged **NoAI** ([tested][fabmhc]).
- The plugin `MetaHumanCrowd` loads about 155 other plugins, among them Mover, Gameplay Cameras and Network Prediction (counted from the Plugin Index, [doc][p-MetaHumanCrowd]).

My advice: keep it out of the first version. Try it later in a second test project, because it could replace the whole visual part of an own crowd.

### 7.3 ZoneGraph

ZoneGraph is the lane network that Mass Crowd and City Sample use for pedestrians and cars. Three statements by an Epic engineer on the forum matter for the decision:

| Statement | Date |
|---|---|
| "ZoneGraph is currently only in maintenance mode for critical bug fixes with no plans for further development at this time." [web][fmassroad] | 2025-04-25 |
| "ZoneGraph does not support runtime generation or modification in its current state." Annotations can only mark lanes, for example as dangerous. [web][fzgq] | 2025-11-03 |
| Polygon shapes whose points use different lane profiles can lose the link between neighbouring lanes. He called it a bug that Epic will not work on. [web][fzgbug] | 2025-04-09 |

Building it from code is possible, but only in the editor:

- Lane profiles live in `UZoneGraphSettings`, a class with `Config=Plugins, defaultconfig` ([doc][zgs]). By Epic's naming rule that is the file `Config/DefaultPlugins.ini` with the section `[/Script/ZoneGraph.ZoneGraphSettings]` ([doc][cfg]). So lane widths, directions and tags can be written as text.
- An `AZoneShape` actor has a `ZoneShapeComponent`. Python can write its `points`, `lane_profile`, `shape_type`, `tags` and `polygon_routing_type` ([doc][py-ZoneShapeComponent]). Each point has `position`, `rotation`, `tangent_length`, `type` and `lane_profile` ([doc][py-ZoneShapePoint]).
- In C++, `UZoneGraphSubsystem::GetBuilder()` returns the builder ([doc][zgsub]). Its public function is `void BuildAll(const TArray<AZoneGraphData*>& AllZoneGraphData, const bool bForceRebuild)`. `RequestRebuild()` is protected, so own code cannot call it ([doc][zgb]). `GetRegisteredZoneGraphData()` lists the data actors that exist ([doc][zgsub]).
- I found no documented commandlet that builds ZoneGraph. Write a small editor module with one function that makes sure an `AZoneGraphData` actor is in the level, calls `BuildAll` and saves that actor. The subsystem's own function for creating missing data actors is protected ([doc][zgsub]). The builder is probably compiled only for the editor (memory; the API page does not say it, so unconfirmed: test on the PC first). Guard the code with `#if WITH_EDITOR` or keep it in the editor module.
- A stale graph is a known trap. One user lost most of the frame rate after a change of engine version, with the log line "Invalid lane location". Deleting and rebuilding the ZoneGraph data and recreating the entity configs fixed it ([web][fzg]). City Sample itself had no traffic and no crowd in 5.7 for one user until he ran its build step by hand. The log said "No locations found on zone graphs" ([web][fcity57]). A script should search the log for both lines.

My advice: do not make ZoneGraph the master data. Keep an **own lane graph** as a plain C++ structure and a data file that comes from the map pipeline. It can be tested on Linux without Unreal, it works at runtime, and the traffic can use it directly. Generate the ZoneGraph from it only for the Mass Crowd pedestrians.

### 7.4 Mass Traffic

**It is not part of the engine.**

- The 5.9 Plugin Index has 889 entries, and none has "traffic" in its name ([tested][pidx]).
- The 5.9 Python class index has no class with "MassTraffic" in its name ([tested][pyidx]).
- The City Sample page describes the traffic system as part of that project. It uses Mass and ZoneGraph, and it "does not run on StateTree behavior" ([doc][city]).
- The author of Epic's Mass tutorial wrote that it "is not an official plugin for the engine or supported outside of the City Sample project" ([web][ftraffic2]), and later that he does not expect "any further work on the plugin" ([web][fmassroad]).

City Sample itself:

- It is free on Fab and has a build for 5.9 for Windows and Mac. It is not flagged NoAI ([tested][fabcity]).
- Its page recommends 64 GB of system RAM and at least 8 GB of video memory ([doc][city]).
- The separate packs are older. City Sample Buildings goes up to 5.4 and is flagged NoAI ([tested][fabcityb]). City Sample Vehicles and City Sample Crowds go up to 5.3 ([tested][fabcityv], [tested][fabcityc]).
- Epic's set-up guide builds the lanes from point clouds with the editor widget `WBP_CitySampleZoneGraphBuilder` and its buttons "Build Zone Shapes" and "Do All The Things!" ([doc][csqs]). That needs a person at the screen.
- A person must download it with an Epic account. A script must not do that.

My advice for this project: write an own small traffic system on the own lane graph. Cars far away are instanced meshes that move along lanes. Only the few cars near the player become Chaos vehicles. Keep it behind an own interface such as `ITrafficSystem`. City Sample is a good place to read how lane changes, traffic lights and parked cars can be organised.

## 8. Behaviour and navigation

### 8.1 StateTree

- Enable `StateTree` and `GameplayStateTree` ([doc][stq]). The second one is on by default ([doc][p-GameplayStateTree]).
- For actors, choose the schema `StateTreeComponentSchema` and add a StateTree component. With another schema the asset does not appear in the component's list ([doc][stq]).
- In 5.9 a StateTree reports the completion state of each state and task. A forced transition no longer evaluates enter conditions. Global tasks keep their data when the tree switches roots ([doc][rn59]).
- From Python, `compile(state_tree)` is deprecated. Use `compile_with_result(state_tree)`, which returns the compiler's messages ([doc][py-StateTreeEditingSubsystem]).

### 8.2 Smart Objects

- A Smart Object holds slots and data, but no logic. The interactor implements the behaviour ([doc][soo]).
- The order of calls is find, claim, move to the slot, use, release ([doc][soo]).
- The SmartObject Persistent Collection keeps placed objects in the simulation while their cell is unloaded ([doc][soo]). Build it with `WorldPartitionSmartObjectCollectionBuilder` ([doc][wpb]) or with `SmartObjectsEditorSubsystem.build_world_partition_collections(world)` ([doc][py-SmartObjectsEditorSubsystem]).
- The plugin loads `GameplayAbilities`, `TargetingSystem` (Beta) and `WorldConditions` (Experimental) ([doc][p-SmartObjects]).

### 8.3 Navigation in World Partition

There are two ways. Only one is needed.

**A. World Partitioned Navigation Mesh (Experimental, [doc][navwp]).** The navigation mesh is built once and streams with the cells.

1. Set the runtime generation to Static.
2. Place one `NavMeshBoundsVolume` over the playable area.
3. Turn on "Is World Partitioned Navmesh" on the `RecastNavMesh-Default` actor.
4. Set the chunk size in the World Settings. Epic's example uses 25,600.
5. Build with the builder commandlet. Rendering is not needed ([doc][wpb]):

```bat
UnrealEditor.exe <Project> <Map> -run=WorldPartitionBuilderCommandlet -Builder=WorldPartitionNavigationDataBuilder -SCCProvider=None
```

`Static` means "No runtime generation, fully static navigation data" ([doc][rgt]). The Python property names are `runtime_generation`, `is_world_partitioned`, `tile_size_uu`, `fixed_tile_pool_size` and `tile_pool_size` on `RecastNavMesh` ([doc][py-RecastNavMesh]), and `navigation_data_chunk_grid_size` and `navigation_data_builder_loading_cell_size` on `WorldSettings` ([doc][py-WorldSettings]).

Pitfalls:

- Epic's two pages name the editor switch differently: `n.bNavmeshAllowPartitionedBuildingFromEditor` ([doc][navwp]) and `ai.nav.bNavmeshAllowPartitionedBuildingFromEditor` ([doc][wpb]). The commandlet does not need it.
- Dynamic building works only in the loaded area ([doc][navwp]).
- The log file is `Saved/Logs/WPNavigationBuilderLog.txt` when "Verbose" is on in the editor dialog ([doc][navwp]).

**B. Navigation invokers (no label, [doc][navinv]).** Tiles are built at runtime around chosen actors.

- Turn on "Generate Navigation Only Around Navigation Invokers", set runtime generation to Dynamic, and add a `NavigationInvokerComponent` to each actor. Epic's example uses 3,000 and 5,000 as radii ([doc][navinv]).
- The Python property is `generate_navigation_only_around_navigation_invokers` on `NavigationSystemV1` ([doc][py-NavigationSystemV1]).
- It costs CPU time while playing.

**Which one.** Pedestrians in a crowd follow ZoneGraph lanes and need no navigation mesh. Only enemies, police and companions near the player do. I would start with A, because it costs nothing at runtime, and keep B as the fallback in case the Experimental build step fails.

For build speed, Epic advises tiles of 32 to 128 cells per side, simple collision, and turning off "Can Ever Affect Navigation" on small props ([doc][navspeed]).

## 9. Movement and animation

### 9.1 Mover or Character Movement

Use the **Character Movement Component** (CMC).

| | Mover | Character Movement Component |
|---|---|---|
| Label | Experimental [doc][mover] | no label |
| Epic's words | "Yet untested" [doc][movercmc] | "Battle-hardened with many shipped projects" [doc][movercmc] |
| Needs | any actor with a root scene component [doc][movercmc] | an `ACharacter` with an upright capsule [doc][movercmc] |
| Future | meant to succeed CMC [doc][movercmc] | "we intend to support the CMC system for the foreseeable future" [doc][mover] |

An Epic engineer wrote in June 2026 that Mover should reach Beta "this year" and that the API and data format get locked at that point ([web][fmover]). The 5.9 pages still say Experimental ([doc][mover], [doc][p-Mover]).

Version 5.9 changed Mover's callback signatures, removed delegates, and turned `UMovementMixer` into the plain C++ class `FMovementMixer`. Assets that are saved again in 5.9 cannot be opened in 5.8 ([doc][mover59]). Old overrides may still compile while Mover no longer calls them ([doc][mover59]). That is the kind of silent failure an unattended project should avoid.

### 9.2 Motion matching and Chooser

- Enable `PoseSearch` ([doc][mm]). It loads Animation Warping, Blend Stack, Chooser, Animation Insights and Motion Warping ([doc][p-PoseSearch]).
- The parts are a Pose Search Schema (which bones and trajectory points count), one or more Pose Search Databases (which animations may play), and the Motion Matching node with a Pose History node in the Animation Blueprint ([doc][mm]).
- The channels "Crashing Legs" and "Permutation Time" are experimental, and Epic says that they "should not be relied upon in production" ([doc][mm]). Leave them out.
- A higher sample rate gives finer searches and costs more memory. Each channel adds to the cost of a query ([doc][mm]).
- A new schema is set up for the Mannequin bones `foot_l` and `foot_r`. Other skeletons need other bone names ([doc][mm]).
- `ChooserTable` picks the database that may be searched, for example only walk animations while walking. The Game Animation Sample works that way ([doc][gasp]). A script can fill the table ([doc][py-ChooserTable]).

What a script can make:

- **Schema:** fully in Python. `skeletons`, `channels` and `sample_rate` are writable ([doc][py-PoseSearchSchema]). C++ has `AddSkeleton`, `AddDefaultChannels` and `AddChannel` ([doc][pssc]).
- **Database:** Python can create it and set its `schema`, but its page shows no way to add animations. It lists only `get_animation_asset(index)` and `get_num_animation_assets()` ([doc][py-PoseSearchDatabase]). C++ has `UPoseSearchDatabase::AddAnimationAsset` ([doc][psdb]). The project therefore needs a small function in its own editor module, which Python then calls. Composed, not compiled:

```cpp
// In a UBlueprintFunctionLibrary of the project's editor module. Build.cs: "PoseSearch"
#include "PoseSearch/PoseSearchDatabase.h"

UFUNCTION(BlueprintCallable, Category = "Pipeline")
static void AddToPoseDatabase(UPoseSearchDatabase* Database, UAnimSequence* Sequence)
{
    FPoseSearchDatabaseAnimationAsset Entry;
    Entry.AnimAsset = Sequence;
    Database->AddAnimationAsset(Entry);
    Database->MarkPackageDirty();
}
```

  Sources: [doc][psdb], and [doc][py-PoseSearchDatabaseAnimationAsset] for the field `anim_asset`.

- **Animation Blueprint:** the asset with `AnimBlueprintFactory`, the graph as text with `UAnimBlueprintDslToolset` (section 5). This part is Experimental, so test it in the first week.

### 9.3 Unreal Animation Framework

- 5.9 introduces it as "an early look at the next generation of character animation". Motion Matching, Choosers, StateTree, montages and layer stacks are rebuilt on it. The heading says Experimental ([doc][rn59]).
- I found no documentation page for it, only the release notes and API pages. The plugin is Experimental and off ([doc][p-UAF]).
- An Epic engineer wrote in May 2026: "we are not recommending that teams use UAF unless there are really good, specific reasons", and that general use is still a long time away ([web][fuaf]).
- `UAF` is loaded anyway, because `IKRig` depends on it ([doc][p-IKRig]).
- Author normal Animation Blueprints. Section 5 shows how to write them as text.

### 9.4 Game Animation Sample Project

| Question | Answer |
|---|---|
| Does it exist for 5.9? | Yes. Fab lists the artifact `GameAnimationSample_5.9` for `UE_5.9`, Windows and Mac, status "ready" ([tested][fabgasp]). |
| Price and licence | Free. The licence is the Fab Standard License with the tiers Personal and Professional ([tested][fabgasp]). Commercial use inside a project is allowed. Giving the assets away on their own is not ([web][fabeula]). |
| AI flag | **"NoAI" is set** (`isAiForbidden: true`) ([tested][fabgasp]). |
| Contents | More than 500 animations, capsule-driven locomotion with motion matching, a simple traversal system ([tested][fabgasp]), `ABP_SandboxCharacter`, a chooser that selects the pose databases, and retargeters ([doc][gasp]). Version 5.8 added a powered ragdoll, get-up animations and multi-character matching ([web][rookies]). |
| Can it be moved into our project? | Yes. Epic's page describes migrating animations and systems ([doc][gasp]). |
| Pitfall | One node of the sample, Offset Root Bone, is marked experimental ([doc][gasp]). |

What the NoAI flag means. An Epic employee wrote on 2026-10-13 that the Fab EULA is binding. NoAI content may not be used in datasets for generative AI programs, in their development, or as training inputs to them. Tools that only arrange existing content or generate instructions for it fall outside that definition. In doubt, Epic recommends asking a lawyer ([web][fnoai]).

My advice:

- A person must accept the licence and download the sample in the launcher. A script must not do it. The new Experimental Fab Agent API of 5.9 can download free assets "with license acceptance handled as part of the flow" ([doc][rn59]). Do not use it here: an accepted licence is the owner's decision.
- Keep the assets out of a public Git repository.
- Let scripts on the PC use the files by path (migrate, retarget, fill databases). Do not upload the animation files or their contents to an AI service. The owner of the project should decide this point.

### 9.5 Control Rig, Full Body IK, IK Rig

- `ControlRig` is on by default ([doc][p-ControlRig]). Use it for foot placement and hands on doors, weapons and steering wheels.
- Full Body IK needs the plugin `FullBodyIK` ([doc][fbik]). List it by name although `IKRig` loads it already ([doc][p-IKRig]).
- IK Rig retargets between characters of different proportions, at runtime or offline into new animation sequences ([doc][ikr]). For a crowd, bake the retargeted animations offline (my advice).
- `IKRetargetBatchOperation.duplicate_and_retarget(...)` and `IKRigToolset.apply_auto_generated_retarget_definition(ik_rig)` make this scriptable ([doc][py-IKRetargetBatchOperation], [doc][py-IKRigToolset]).

### 9.6 Ragdolls and physical animation

- Every use of physics on a skeletal mesh needs a Physics Asset ([doc][pda]).
- The simple ragdoll uses "Set All Bodies Below Simulate Physics". "Set All Bodies Below Physics Blend Weight" blends between animation and physics ([doc][pda]).
- `UPhysicalAnimationComponent` in the module `Engine` drives bodies towards the animation ([doc][pcomp]).
- The `PhysicsControl` plugin offers motors and profiles for the same job. It has no label, is off, and Epic called it ready for production use in 5.8 ([doc][p-PhysicsControl], [olddoc][rn58]). Use it for stumbling and for hits by cars.
- Limit the number of active ragdolls with your own counter (my advice).

### 9.7 Cost of many characters

- `AnimationBudgetAllocator` keeps the animation time of many characters inside a budget. The mesh component must be `USkeletalMeshComponentBudgeted`, "Auto Calculate Significance" must be on, and the game must call "Enable Animation Budget" ([doc][aba]).
- The C++ constructor line is:

```cpp
AMyCharacter::AMyCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<USkeletalMeshComponentBudgeted>(ACharacter::MeshComponentName))
{
}
```

  Source: [doc][aba]. The switch for tests is `a.Budget.Enabled` ([doc][aba]).
- `SignificanceManager` ranks registered objects, so that far or hidden ones can do less work. It does not improve performance by itself, because the project writes the rules ([doc][signi]). **Trap:** the text on Epic's page spells the module "SignficanceManager". The correct module name is `SignificanceManager`, as in the code sample below it.
- `AnimationSharing` is on by default ([doc][p-AnimationSharing]). It evaluates one animation for a group of characters ([doc][ashare]). It is an alternative for background people who do not use Mass.

## 10. Physics

### 10.1 Chaos Vehicles

- Plugin `ChaosVehiclesPlugin`. The how-to pages have no label, but the plugin itself is tagged Experimental and lies in `Engine/Plugins/Experimental` ([doc][vehs], [doc][p-ChaosVehiclesPlugin]). It is the only wheeled vehicle system besides the Modular Vehicles, which are also Experimental.
- A car needs these parts ([doc][vehs]): a skeletal mesh, a Physics Asset, an Animation Blueprint with the parent class `VehicleAnimationInstance` and the Wheel Controller node, one or more wheel classes, and a Blueprint or C++ class derived from `WheeledVehiclePawn`.
- The Animation Blueprint only moves the wheels. If it cannot be generated (section 5), own C++ code can do the same with separate wheel meshes: each `UChaosVehicleWheel` reports `GetRotationAngle()`, `GetSteerAngle()` and `GetSuspensionOffset()` ([doc][cwheel]). That this is enough for a car is my conclusion.
- Only the bone name and the wheel class link a wheel to the mesh. The order of the wheels has no effect ([doc][vehs]).
- These values can be changed at runtime from C++ or Python: `set_max_engine_torque`, `set_drive_torque`, `set_brake_torque`, `set_suspension_params`, `set_wheel_friction_multiplier`, `set_traction_control_enabled`, `set_abs_enabled`, `set_downforce_coefficient` ([doc][py-ChaosWheeledVehicleMovementComponent]). So handling can be tuned from a text table.
- The physics needs a skeletal mesh, but the visible car does not have to be one. The 5.6 notes say that Epic's own vehicle template now uses "static mesh pieces attached to an empty skeleton" ([olddoc][rn56]). That is a good model for generated cars, because Nanite static meshes can form the body.

### 10.2 Chaos Modular Vehicles

- They are built from Geometry Collections under a Cluster Union. Epic says that they are more flexible "but with certain limitations", and that both systems "exist in tandem" ([doc][mveh]).
- The plugin is Experimental ([doc][p-ChaosModularVehicle]). Skip it.

### 10.3 Destruction

- Plugins: `GeometryCollectionPlugin` (Beta, off) brings `Fracture` and `PlanarCut`. `ChaosSolverPlugin` and `ChaosEditor` (both Beta) are on ([doc][p-GeometryCollectionPlugin], [doc][p-ChaosEditor]).
- Source meshes must be watertight and must not intersect each other. Otherwise they perform worse and behave unpredictably ([doc][gc]).
- Geometry Collections do not fully support Nanite on lower-end platforms and need a fallback mesh there ([doc][gc]).
- Pieces break apart when the strain on their connection graph is large enough ([doc][destrq]).
- `ChaosCaching` for recorded destruction is Experimental ([doc][p-ChaosCaching]).
- Use it for glass, fences, walls and street furniture. Do not make whole buildings breakable (my advice).

### 10.4 Cloth

- `ChaosCloth` is on by default, and Epic called Chaos Cloth production ready in 5.8 ([doc][p-ChaosCloth], [olddoc][rn58]).
- The newer cloth asset (Panel Cloth) is built with a Dataflow graph. It costs slightly more to render, because it is drawn by its own component ([doc][pclo]).
- For the first version, use the classic clothing data on the skeletal mesh for main characters, and no cloth simulation for the crowd (my advice).

### 10.5 Chaos Flesh

Epic writes that flesh simulations "can be computationally expensive to run in realtime" and offers a cache for playback ([doc][flesh]). The plugin is Experimental ([doc][p-ChaosFlesh]). Skip it.

A physics change in 5.9: ghost collisions on the inner edges of triangle meshes are removed. `p.Chaos.MeshContactGenerator.GuaranteeEdgeContactClassification 0` switches the fix off ([doc][rn59]). This helps cars that drive over road meshes.

## 11. Audio

| Part | What to know |
|---|---|
| MetaSounds | They replace Sound Cues for new work. Sound Cues still work ([doc][aud]). The plugin is on by default ([doc][p-Metasound]). |
| Audio Modulation | It is Epic's successor to Sound Classes and Sound Mixes ([doc][aud]). The plugin is off by default ([doc][amodo]). Control Buses and Control Bus Mixes set the volume groups: music, voices, effects, city. |
| Attenuation | The default function is Linear, and "Natural Sound" is one of the other choices ([doc][att]). The settings also hold air absorption (high notes fade faster with distance) and occlusion (muffling behind walls) ([doc][att]). |
| Panning or binaural | Binaural sound needs a plugin and headphones, because it "does not translate well over loudspeakers" ([doc][att]). Keep panning as the default and offer binaural sound as an option. Only mono and stereo sources can be placed in space ([doc][spat]). |
| Convolution reverb | Enable `Synthesis`, create an Impulse Response from a sound wave, and create a Submix Effect Preset of the class `SubmixEffectConvolutionReverbPreset` ([doc][conv]). Large spaces cost more, because the cost grows with the length of the impulse response ([doc][conv]). Use it for tunnels, car parks and halls. |
| Audio Gameplay Volumes | They are the newer replacement for Audio Volumes and use components: Attenuation, Filter, Reverb, Submix Override, Submix Send. A priority decides when volumes overlap. The work runs on the audio thread ([doc][agv]). Beta. |
| Soundscape | It plays ambient sounds around the player from Palettes and Colors. Gameplay Tags switch the palettes ([doc][sscq]). Beta. |
| Audio Link | It connects Unreal to an external audio engine and supports at most eight channels per source ([doc][alink]). It can be switched off with `au.audiolink.enabled` ([doc][alink]). Not needed. |

**Pitfalls**

- A Soundscape Palette does nothing until it is listed in the Soundscape Palette Collection of the Project Settings, and the tags must be registered as Gameplay Tags ([doc][sscq]). Both are configuration entries that a script has to write. The tags go into `Config/DefaultGameplayTags.ini` (section 17). The API site has no page for the Soundscape settings class (tested), so set the collection once on the PC and read the section name from the changed file.
- The MetaSound Builder API is Beta. From Blueprint it cannot add template nodes such as reroutes ([doc][msb]).

**A MetaSound from Python.** Composed from documented signatures, not run. The class and pin names must come from `find_node_classes` and `describe_node_class`:

```python
import unreal
sub = unreal.get_engine_subsystem(unreal.MetaSoundBuilderSubsystem)
result = sub.create_source_builder("CityHum", unreal.MetaSoundOutputAudioFormat.STEREO, False)
builder = result[0]                      # then: on_play, on_finished, audio outputs, result code
# add nodes and connections on the builder here
ed = unreal.get_editor_subsystem(unreal.MetaSoundEditorSubsystem)
ed.build_to_asset(builder, "script", "MS_CityHum", "/Game/Audio")
```

Sources: [doc][py-MetaSoundBuilderSubsystem], [doc][py-MetaSoundEditorSubsystem].

## 12. Input and UI

### 12.1 Enhanced Input

- It is on by default ([doc][ei]). Input Actions are data assets, and Input Mapping Contexts are added and removed at runtime ([doc][ei]). Use one context for walking, one for driving and one for menus (my advice).
- Input can be injected from the console. This is the simplest way to play the game in an unattended test ([doc][ei]):

```text
Input.+key Gamepad_Left2D X=0.7 Y=0.5
showdebug enhancedinput
showdebug devices
```

### 12.2 Common UI

- Set the Game Viewport Client Class to `CommonGameViewportClient` or to a child of it. Common UI needs it ([doc][cuiq]). In `Config/DefaultEngine.ini` this is ([doc][ueng], [doc][cvc], naming rule [doc][cfg]):

```ini
[/Script/Engine.Engine]
GameViewportClientClassName=/Script/CommonUI.CommonGameViewportClient
```

- The Default Gamepad Name must match the name in one of the controller data assets exactly. Otherwise the button icons do not appear ([doc][cuiq]).
- The bridge to Enhanced Input is the switch "Enable Enhanced Input Support" in the Common Input Settings ([doc][cuiei]). That page is Experimental and its warning dates from 5.2.
- In 5.9, activatable widgets change the active Enhanced Input modes by themselves, and the heading says Beta ([doc][rn59]). Do not manage the input mode by hand at the same time.
- `CommonUI.DeferInputConfigCacheUntilCommit` is on by default in 5.9. Switch it off only when menu input breaks ([doc][rn59]).

### 12.3 UMG Viewmodel

- Derive from `UMVVMViewModelBase`. Mark variables with `FieldNotify` and set them with `UE_MVVM_SET_PROPERTY_VALUE` ([doc][vm]).
- Custom getters must be `const`, and custom getters and setters must not be a `UFUNCTION` ([doc][vm]).
- 5.9 lets child widgets use the viewmodels of the parent class ([doc][rn59]).
- This split suits the project. The C++ viewmodel holds the logic and can be tested. The widget holds the look and can be made by script (section 5).

## 13. Abilities, cameras and saving

### 13.1 Gameplay Ability System

It has no label on its page ([doc][gas]). The plugin is loaded anyway, because `SmartObjects` depends on it ([doc][p-SmartObjects]). `UAbilitySystemGlobals::InitGlobalData` is called on first use ([doc][gasg]). A single-player game with weapons, health and a wanted level can do this in plain C++, which can be tested outside the engine. I would not use it.

### 13.2 Cameras

- The Gameplay Camera System is Experimental, but its plugin is on by default ([doc][gcamo], [doc][p-GameplayCameras]). Do not build on it. Use a spring arm, a camera component and an own `APlayerCameraManager` class (my advice).
- Camera shakes have no label ([doc][shake]). The patterns are Perlin Noise, Wave Oscillator, Sequence and Composite ([doc][shake]). A duration of 0 or less lets the shake run forever ([doc][shake]), which is a common mistake.
- The C++ classes are `UPerlinNoiseCameraShakePattern`, `UWaveOscillatorCameraShakePattern` and `UCompositeCameraShakePattern` in the module `EngineCameras` ([doc][engcam]).

### 13.3 Save Game

- Derive from `USaveGame`, create the object with `CreateSaveGameObject`, and write it with `AsyncSaveGameToSlot`. Epic recommends the asynchronous call, because it avoids a hitch ([doc][save]).
- `SaveDataToSlot` writes a plain byte array, and it works only synchronously ([doc][save]). It fits an own binary or JSON format with a version number.
- On development platforms the files are `Saved\SaveGames\*.sav` inside the project folder ([doc][save]). A packaged Shipping build writes to `%LOCALAPPDATA%\<Project>\Saved\SaveGames` ([web][fsavship], [web][fsavdir]). Development and Test builds do not ([web][fsavdir]). `-userdir=<folder>` moves the place for one run ([web][fsavdir]).
- The save system does not know World Partition. Unloaded actors are not in memory. Keep the state of the world in own C++ data with stable ids, not in actors (my advice). `LevelStreamingPersistence` is Experimental ([doc][p-LevelStreamingPersistence]).

## 14. Text and languages

- Keep all visible text in **CSV string tables**. They are plain text, so Git can merge them. String Table assets are binary and cannot be merged ([doc][strt]).

```cpp
// register once, for example in the module's StartupModule
LOCTABLE_FROMFILE_GAME("UI", "UI", "Text/UI.csv");   // path relative to Content
FText Title = LOCTABLE("UI", "MainMenu_Title");
```

```csv
Key,SourceString,Comment
"MainMenu_Title","New game","Main menu, first button"
```

  Source: [doc][strt]. The key names are examples.

- **Trap:** CSV string tables "aren't staged automatically". Add their folder to "Additional Non-Asset Directories to Package", or the packaged game shows no text ([doc][strt]). In the ini file this is the key `DirectoriesToAlwaysStageAsUFS`, and its paths are relative to `Content` ([doc][pkgs]). Section 17 shows the line.
- Gathering text loads the assets that contain it. Text in string tables avoids that and makes the step faster ([doc][locp]).
- The dashboard needs a person, but the pipeline has two script entry points. The missing spaces in Epic's examples are my correction:

```bat
UnrealEditor-Cmd.exe MyGame.uproject -run=GatherText -config=Config/Localization/Game_Gather.ini
RunUAT.bat Localize -UEProjectRoot="C:/Work" -UEProjectDirectory="MyGame" -UEProjectName="MyGame" -LocalizationProjectNames="Game"
```

  Sources: [doc][locp] for the commandlet, [doc][loct] for the UAT script. On Epic's page, a project outside the engine folder uses `-UEProjectRoot="Path/To/Project" -UEProjectDirectory=""` ([doc][loct]).
- The `.ini` files in `Config/Localization` are generated. Commit them when a script runs the pipeline ([doc][loct]).
- Test a language with `-culture=fr`, or set it at runtime with `SetCurrentCulture` ([doc][locc]).
- The ICU data sets differ in size: English about 1.8 MB, EFIGS (English, French, Italian, German, Spanish) about 2.4 MB, all languages about 15.3 MB ([doc][loco]).

## 15. Sun and map coordinates

### 15.1 SunPosition

- `SunPositionFunctionLibrary.get_sun_position(latitude, longitude, time_zone, is_daylight_saving_time, year, month, day, hours, minutes, seconds)` returns elevation, corrected elevation, azimuth, sunrise, sunset and solar noon ([doc][py-SunPositionFunctionLibrary]). Longitudes west of Greenwich are negative ([doc][sun]).
- The ready actor `BP_SunPosition` works together with the old `BP_Sky_Sphere` ([doc][sun]). With Sky Atmosphere, call the function yourself and turn the Directional Light.
- The Directional Light must be Movable to turn at runtime ([doc][sun]).

### 15.2 GeoReferencing

- Choose "Flat Planet" and a projected coordinate system, because the city is far smaller than "some hundreds of km" ([doc][geo]).
- The origin values must be whole numbers ([doc][geo]). Round the origin in the map pipeline once and use the same numbers everywhere.
- `EPSG:32617` is UTM zone 17 North, and `EPSG:4326` is latitude and longitude in WGS84 ([doc][geo]). UTM zone 17 North covers 84 to 78 degrees west ([tested][epsg]). Choose the zone of the real place.
- The plugin inverts the Y axis when it converts ([doc][geo]). Do not guess the axes. Ask it for the east, north and up vectors with `get_enu_vectors_at_engine_location(engine_coordinates)` ([doc][py-GeoReferencingSystem]).

Sun light from both plugins. The formula does not depend on the axes. Composed, not run:

```python
import math, unreal
geo = unreal.GeoReferencingSystem.get_geo_referencing_system(world)
east, north, up = geo.get_enu_vectors_at_engine_location(unreal.Vector(0, 0, 0))
sun = unreal.SunPositionFunctionLibrary.get_sun_position(LAT, LON, -5.0, False, 2026, 6, 21, 17, 30, 0)
el, az = math.radians(sun.corrected_elevation), math.radians(sun.azimuth)
to_sun = up * math.sin(el) + (north * math.cos(az) + east * math.sin(az)) * math.cos(el)
light.set_actor_rotation((to_sun * -1.0).rotator(), False)   # the light shines away from the sun
```

Sources: [doc][py-GeoReferencingSystem], [doc][py-SunPositionFunctionLibrary]. That the azimuth is in degrees and clockwise from north is my assumption, and Epic's pages do not say it (unconfirmed: test on the PC first). Check it with one known sunrise.

## 16. Not needed for one player

- **Iris** is the replication system for multiplayer. The page is Experimental, the plugin is Beta and off ([doc][iris], [doc][p-Iris]).
- **Online Services** has a Beta label and its plugins are off ([doc][onl], [doc][p-OnlineServices]).
- **Mass replication** is experimental ([doc][massg]). The new "Mass Characters" plugin of 5.9 is Experimental and made for replicated crowds ([doc][rn59]).

## 17. Rules for the `.uproject`, ini files, and defaults that surprise

**Fields**

- An entry in `Plugins` has `Name` and `Enabled`. Optional fields are `Optional`, `PlatformAllowList`, `PlatformDenyList`, `SupportedTargetPlatforms`, `TargetAllowList`, `TargetDenyList`, `TargetConfigurationAllowList`, `TargetConfigurationDenyList`, `TargetsToExplicitlyLoad`, `Activate`, `RequestedVersion`, `Description` and `MarketplaceURL` ([doc][plugd]).
- With `"Optional": true` the engine silently ignores a missing plugin ([doc][plugd]). Do not use it for plugins that the game needs, because the error would be hidden.
- A Boolean field loses the leading "b" of the C++ name ([doc][plug]).
- Target names are `Game`, `Server`, `Client`, `Editor` and `Program` ([doc][btt]). Configuration names are `Debug`, `DebugGame`, `Development`, `Test` and `Shipping` ([doc][bcf]).
- `DisableEnginePluginsByDefault` exists as a project field ([doc][projd]). I would not use it: 178 plugins of the index are on by default in 5.9 ([tested][pidx]), and the editor relies on many of them.
- **Keep editor and test plugins out of the game.** With the launcher version of 5.5, packaging Lyra as Shipping stopped with `Missing precompiled manifest for 'CQTest'`. The text adds that this test module was not flagged "for being included in a precompiled build". Switching off the plugin that needed it was the way out ([web][fcqt]). `"TargetAllowList": ["Editor"]` keeps a plugin on for the editor only ([doc][plugd]).
- A target can add or remove plugins as well: `EnablePlugins`, `DisablePlugins` and `OptionalPlugins` in `*.Target.cs` ([doc][tgt]).

**Where project settings go**

The `UCLASS` line of a settings class names its file. `Config=Engine` means `Config/DefaultEngine.ini` in the project. The section is `[/Script/ModuleName.ClassName]`, and the class name loses its leading U or A ([doc][cfg]). The table applies this rule to the 5.9 API pages:

| For | File in `Config` | Section | Keys |
|---|---|---|---|
| Start map, game mode | `DefaultEngine.ini` | `[/Script/EngineSettings.GameMapsSettings]` | `GameDefaultMap`, `EditorStartupMap`, `GlobalDefaultGameMode`, `GameInstanceClass` [doc][gms] |
| Viewport client | `DefaultEngine.ini` | `[/Script/Engine.Engine]` | `GameViewportClientClassName` [doc][ueng] |
| Console variables | `DefaultEngine.ini` | `[SystemSettings]` | any console variable [doc][cvar] |
| Navigation mesh | `DefaultEngine.ini` | `[/Script/NavigationSystem.RecastNavMesh]` | `bIsWorldPartitioned`, `TileSizeUU`, `bFixedTilePoolSize`, `TilePoolSize` [doc][rnm] |
| Packaging | `DefaultGame.ini` | `[/Script/UnrealEd.ProjectPackagingSettings]`, an exception | `MapsToCook`, `DirectoriesToAlwaysCook`, `DirectoriesToAlwaysStageAsUFS` [doc][pkgs] |
| Common Input | `DefaultGame.ini` | `[/Script/CommonInput.CommonInputSettings]` | `bEnableEnhancedInputSupport`, `InputData` [doc][cis] |
| Enhanced Input | `DefaultInput.ini` | `[/Script/EnhancedInput.EnhancedInputDeveloperSettings]` | `bEnableDefaultMappingContexts`, `DefaultMappingContexts` [doc][eis] |
| Gameplay Tags | `DefaultGameplayTags.ini` | `[/Script/GameplayTags.GameplayTagsSettings]` | `ImportTagsFromConfig` [doc][gts], `GameplayTagList` [doc][gtl] |
| Mass actor spawning | `DefaultMass.ini` | `[/Script/MassSimulation.MassSimulationSettings]` | `DesiredActorSpawningTimeSlicePerTick`, in seconds per frame [doc][mss] |
| Mass Crowd | `DefaultPlugins.ini` | `[/Script/MassCrowd.MassCrowdSettings]` | `CrowdTag`, `CrossingTag`, `SlotSize`, `SlotOffset` [doc][mcs] |
| ZoneGraph | `DefaultPlugins.ini` | `[/Script/ZoneGraph.ZoneGraphSettings]` | lane profiles and tags. The page does not show the key names [doc][zgs] |
| Smart Objects | `DefaultSmartObjects.ini` | `[/Script/SmartObjectsModule.SmartObjectSettings]` | default tag policies [doc][sos] |

- **Exception:** the packaging class lies in the module `DeveloperToolSettings`, but it overrides the name of its section ([doc][pkgs]). Epic's notes write `[/Script/UnrealEd.ProjectPackagingSettings]` ([olddoc][rn58]).
- For plugins, Epic's page writes `[/Script/PluginName.ClassName]` ([doc][cfg]). The module name is what counts, as Epic's own example `[/Script/SmartObjectsModule.SmartObjectSettings]` shows ([olddoc][rn54]). The plugin is called `SmartObjects`.
- The engine loads every line, whether a matching variable exists in the code or not ([doc][cfg]). So a spelling mistake most likely gives no error (my conclusion). Check a value with the console command `GetIni Windows@Engine:SystemSettings pcg.FrameTime`, whose form is `GetIni [Platform@]IniFile:Section Key` ([doc][cfg]).
- Epic shows `[SystemSettings]` in the engine's own `BaseEngine.ini` ([doc][cvar]). The project's `DefaultEngine.ini` is loaded after it and wins ([doc][cfg]).
- For a single run, a value can be set on the command line, for example `-ini:Engine:[SystemSettings]:pcg.FrameTime=4`. This does not work with arrays ([doc][cfg]).
- A running editor can take console commands from another program. The plugin `CmdLinkServer` (no label, on) "Listens to and runs console commands from CmdLink" ([doc][p-CmdLinkServer]). In 5.4 the variables `console.CmdLink.enable` and `console.CmdLink.key` controlled the pipe to `CmdLink.exe` ([web][wcmdl]). I found no Epic page that explains its use, so test it before a script depends on it.

Composed from the documented keys and the documented syntax for arrays and structs, not run ([doc][cfg], [doc][ddir], [doc][gtr]):

```ini
; Config/DefaultEngine.ini
[/Script/Engine.Engine]
GameViewportClientClassName=/Script/CommonUI.CommonGameViewportClient

[SystemSettings]
pcg.FrameTime=2.5

[/Script/NavigationSystem.RecastNavMesh]
bIsWorldPartitioned=True
```

```ini
; Config/DefaultGame.ini
[/Script/CommonInput.CommonInputSettings]
bEnableEnhancedInputSupport=True

[/Script/UnrealEd.ProjectPackagingSettings]
+DirectoriesToAlwaysStageAsUFS=(Path="Text")
```

```ini
; Config/DefaultGameplayTags.ini
[/Script/GameplayTags.GameplayTagsSettings]
ImportTagsFromConfig=True
+GameplayTagList=(Tag="Soundscape.Harbour",DevComment="Palette switch")
```

**Defaults that surprise an unattended project**

| Default | Effect | What to do |
|---|---|---|
| `ModelContextProtocol` is on and starts by itself | Every editor start opens `http://127.0.0.1:8000/mcp`. Commandlets do not start it ([doc][mcp]). Even a Shipping build can host the server when it is started with `-ModelContextProtocolStartServer` ([doc][mcp]). | Disable the plugin. Nothing in the list below depends on it. If an agent on the PC shall drive the editor later, turn it on again and choose the port with `-ModelContextProtocolPort=<port>` ([doc][mcp]). |
| `AllToolsets` is on since 5.9 Preview 2 ([web][prev2]) | It loads every default toolset for AI agents ([doc][mcp]). With it, one user could not build a blank C++ project in 5.9: "Two headers with the same name is not allowed", both from the Mutable plugin ([web][fmutable]). Another user built a minimal C++ project with all default plugins without that error ([web][ffab59]). In Preview 2 a cook ended with an error when `DirectoriesToNeverCook` named a plugin folder ([web][prev2]). | Disable the plugin. That helped in both reports. |
| `Fab` is on ([doc][p-Fab]) | The plugin updates itself apart from the engine. Version 0.0.22 broke every C++ build with the launcher version of 5.8.4 ([web][ffab]). With 5.9.0, version 0.0.23 only prints a warning ([web][ffab59]). | Disable the plugin in the game project. Use a separate project for Fab downloads. |
| `AndroidFileServer` is on ([doc][p-AndroidFileServer], [doc][afs]) | At the first start its settings class makes a random `SecurityToken` and writes it into the default config file ([web][fafs] for 5.8.4, [web][wtoken] shows the code of 5.4). In Epic's Lyra project the section stands in `Config/DefaultEngine.ini` ([web][wtoken]). So the PC would change a file that belongs to the repository, and the next `git pull` can stop (my conclusion). I found no statement for 5.9. | Disable the plugin. The game is for Windows. |
| `GameplayCameras` is Experimental and on | It is only loaded, not used ([doc][p-GameplayCameras]). | Leave it, but do not author for it. |
| `ChaosCloth` loads `Water`, `Buoyancy` and `ChaosCaching`, all Experimental ([doc][p-ChaosCloth]) | The log and the plugin list show Experimental names. | Ignore it. |
| `IKRig` loads `UAF` ([doc][p-IKRig]) | The same. | Ignore it. |
| Enabling a plugin in the editor window can ask for a confirmation when the plugin is not production-ready ([doc][plugw]) | A dialog would block an unattended run. | Write the `.uproject` as text. |
| Plugin configuration files are not packaged with the project ([doc][plug]) | Settings in a plugin's own `Config` folder are missing in the game. | Put all settings into the project's `Config` folder. |
| The Vehicle and Third Person templates have World Partition streaming off ([doc][wp]) | The whole world loads at once. | Call `set_streaming_enabled(True)`. |

The 19 Experimental plugins that are on by default in 5.9 ([tested][pidx]): `LevelSequenceNavigatorBridge`, `SequenceNavigator`, `DerivedDataBuildController`, `UbaController`, `GameplayCameras`, `NFORDenoise`, `SequenceValidator`, `EditorDataStorage`, `ToolPresets`, `AppleImageUtils`, `BackChannel`, `AdvancedRenamer`, `GlobalConfigurationData`, `ModelContextProtocol`, `WorldMetrics`, `DumpGPUServices`, `LoreSourceControl`, `SlateDebugger`, `UMGWidgetPreview`. Only the four plugins at the top of the table gave me a reason to switch them off.

## 18. Open questions for the PC

These points cannot be settled from the documentation. Each one needs a short test on the Windows PC.

1. Does the Launcher build contain the compiled Win64 Shipping libraries of the Experimental plugins (Mass, ZoneGraph, Chaos Vehicles)? Package an empty project with the full plugin list in the first week. If a library is missing, the log says `Missing precompiled manifest for '<Module>'` ([web][fcqt]). I found no such report for these plugins.
2. What are the exact native PCG node type names? Run `list_native_nodes()` and `get_native_node_schema(node_name)` once and commit the output as a text file. Then graphs can be written on Linux.
3. Does the Experimental partitioned navigation mesh build a whole district without errors, and how long does it take?
4. Does `BuildAll` of the ZoneGraph builder run inside a commandlet, or does it need the full editor?
5. Does Common UI work without trouble together with Enhanced Input after the 5.9 changes?
6. May NoAI content (Game Animation Sample, MetaHuman Crowd Sample, City Sample Buildings) be used in a project where an AI agent writes the scripts? Epic's answer points to the licence text and to a lawyer. The owner of the project has to decide.
7. Do the ini lines of section 17 take effect? `GetIni` prints the value that is in force ([doc][cfg]). Two names are still open: the section of the Soundscape settings and the keys of the ZoneGraph lane profiles. Set each once on the PC and compare the changed file.
8. Which dependencies in the Plugin Index are optional? The index does not say so. The list of loaded plugins in the first editor log gives the answer.
9. Does `UAnimBlueprintDslToolset` work from a plain Python script, and does its language know the nodes Motion Matching and Pose History? Write one small Animation Blueprint, compile it and look at the warnings.

## 19. What was checked, and how

- The label tables were read by script from the 5.9 pages and from all 889 Plugin Index pages on 2026-12-24.
- The plugin list in section 20 was checked against the Plugin Index: every name matches a `.uplugin` file name. The one exception is `AllToolsets`, which has no page there. Its name comes from a user's report ([web][fmutable]) and from Epic's list of fixes ([web][prev2]). With all dependencies the list loads 107 plugins. Other plugins that are on by default come on top.
- The Python signatures come from the 5.9 API pages. The composed scripts were **not** run.
- The Fab data (versions, price, licence tiers, NoAI flag) comes from the public listing data of the shop, requested on 2026-12-24. I did not sign in and did not accept any licence.
- Forum statements are quoted as written. I took a writer for an Epic employee when he answered in an "Epic Pro Support" thread or spoke for the team.
- Not reachable: `issues.unrealengine.com` answered with an error 403, and Epic's knowledge base pages show their text only with JavaScript.
- Not covered in depth: water rendering, foliage rendering, lighting and packaging. Other files deal with these.

## 20. The exact "Plugins" array for the new 5.9 project

```json
"Plugins": [
  { "Name": "PCG", "Enabled": true },
  { "Name": "PCGGeometryScriptInterop", "Enabled": true },
  { "Name": "GeometryScripting", "Enabled": true },
  { "Name": "PythonScriptPlugin", "Enabled": true, "TargetAllowList": ["Editor"] },
  { "Name": "EditorScriptingUtilities", "Enabled": true, "TargetAllowList": ["Editor"] },
  { "Name": "StateTree", "Enabled": true },
  { "Name": "GameplayStateTree", "Enabled": true },
  { "Name": "SmartObjects", "Enabled": true },
  { "Name": "ZoneGraph", "Enabled": true },
  { "Name": "ZoneGraphAnnotations", "Enabled": true },
  { "Name": "MassGameplay", "Enabled": true },
  { "Name": "MassAI", "Enabled": true },
  { "Name": "MassCrowd", "Enabled": true },
  { "Name": "PoseSearch", "Enabled": true },
  { "Name": "Chooser", "Enabled": true },
  { "Name": "AnimationWarping", "Enabled": true },
  { "Name": "MotionWarping", "Enabled": true },
  { "Name": "ControlRig", "Enabled": true },
  { "Name": "IKRig", "Enabled": true },
  { "Name": "FullBodyIK", "Enabled": true },
  { "Name": "PhysicsControl", "Enabled": true },
  { "Name": "AnimationBudgetAllocator", "Enabled": true },
  { "Name": "SignificanceManager", "Enabled": true },
  { "Name": "ChaosVehiclesPlugin", "Enabled": true },
  { "Name": "GeometryCollectionPlugin", "Enabled": true },
  { "Name": "ChaosCloth", "Enabled": true },
  { "Name": "Niagara", "Enabled": true },
  { "Name": "EnhancedInput", "Enabled": true },
  { "Name": "CommonUI", "Enabled": true },
  { "Name": "ModelViewViewModel", "Enabled": true },
  { "Name": "Metasound", "Enabled": true },
  { "Name": "Synthesis", "Enabled": true },
  { "Name": "AudioModulation", "Enabled": true },
  { "Name": "AudioGameplayVolume", "Enabled": true },
  { "Name": "Soundscape", "Enabled": true },
  { "Name": "Spatialization", "Enabled": true },
  { "Name": "EngineCameras", "Enabled": true },
  { "Name": "SunPosition", "Enabled": true },
  { "Name": "GeoReferencing", "Enabled": true },
  { "Name": "FunctionalTestingEditor", "Enabled": true, "TargetAllowList": ["Editor"] },
  { "Name": "PythonAutomationTest", "Enabled": true, "TargetAllowList": ["Editor"] },
  { "Name": "ModelContextProtocol", "Enabled": false },
  { "Name": "AllToolsets", "Enabled": false },
  { "Name": "Fab", "Enabled": false },
  { "Name": "AndroidFileServer", "Enabled": false }
]
```

The file around it starts with `"FileVersion": 3` and `"EngineAssociation": "5.9"`. The first field is documented ([doc][projd]), the second says which engine opens the project ([doc][ibr]). Both values stand in a project file that a user made for the launcher version of 5.9 ([web][flore]). Plugins that are already on by default are listed on purpose, so that the project does not depend on Epic's defaults.

| Plugin | Label, default | Reason |
|---|---|---|
| `PCG` | none, ON | Places buildings, trees and street furniture from map data. |
| `PCGGeometryScriptInterop` | Beta, off | Gives PCG the mesh nodes and the cross-section node of the shape grammar, for facades. |
| `GeometryScripting` | none, off | Builds and repairs meshes by script, for example houses from footprints. |
| `PythonScriptPlugin` | Beta, off | Every unattended authoring step runs through it. Editor only. |
| `EditorScriptingUtilities` | Beta, off | Asset and actor helper functions for the Python scripts. Editor only. |
| `StateTree` | none, off | Behaviour of pedestrians, police and mission characters. |
| `GameplayStateTree` | none, ON | The StateTree component and its schema for actors. |
| `SmartObjects` | none, off | Benches, doors, counters and other places that characters can use. |
| `ZoneGraph` | Experimental, off | Lanes for the Mass pedestrians. Mass needs it anyway. Export it from the own lane graph. |
| `ZoneGraphAnnotations` | Experimental, off | Marks lanes as dangerous or closed. Mass needs it anyway. |
| `MassGameplay` | Experimental, off | Spawning, LOD and instanced drawing of many people. |
| `MassAI` | Experimental, off | Lane following, avoidance and StateTree for Mass. |
| `MassCrowd` | Experimental, off | Pedestrian lanes, density and waiting at crossings. |
| `PoseSearch` | none, off | Motion matching for the player and the near characters. |
| `Chooser` | none, off | Selects the animation database by state (walk, run, crouch). |
| `AnimationWarping` | none, off | Adjusts stride, slope and direction. `PoseSearch` needs it. |
| `MotionWarping` | Beta, off | Aligns climbing and car entry with the target. `PoseSearch` needs it. |
| `ControlRig` | none, ON | Foot placement and hands on wheels, doors and weapons. |
| `IKRig` | none, ON | Retargets one animation set to all body shapes. |
| `FullBodyIK` | none, off | Solver for Control Rig. `IKRig` needs it. |
| `PhysicsControl` | none, off | Powered ragdoll, stumbling and hits by cars. |
| `AnimationBudgetAllocator` | none, off | Caps the animation time of a crowd per frame. |
| `SignificanceManager` | none, off | Ranks characters and cars by importance, so that far ones do less work. |
| `ChaosVehiclesPlugin` | Experimental, off | The only complete system for wheeled cars. |
| `GeometryCollectionPlugin` | Beta, off | Breakable glass, fences and props. |
| `ChaosCloth` | none, ON | Clothes of the main characters. |
| `Niagara` | none, ON | Smoke, sparks, rain, dust and tyre marks. |
| `EnhancedInput` | none, ON | Keyboard, mouse and gamepad with contexts for walking and driving. |
| `CommonUI` | none, off | Menus that work with mouse and gamepad. |
| `ModelViewViewModel` | Beta, off | Separates tested C++ logic from the widgets. |
| `Metasound` | none, ON | Engine sounds, weapons, city hum, music. |
| `Synthesis` | none, ON | Convolution reverb for tunnels and halls. |
| `AudioModulation` | none, off | Volume groups and options menu. |
| `AudioGameplayVolume` | Beta, off | Muffled sound and reverb inside buildings. |
| `Soundscape` | Beta, off | Birds, insects, distant traffic by district and time of day. |
| `Spatialization` | none, off | Binaural option for headphones. |
| `EngineCameras` | none, ON | Camera shake patterns. |
| `SunPosition` | none, off | Real sun path for the place and date. |
| `GeoReferencing` | none, off | Converts between map coordinates and world positions. |
| `FunctionalTestingEditor` | none, off | Functional tests in maps. Editor only, see section 17. |
| `PythonAutomationTest` | Beta, off | Tests written in Python. Editor only. |
| `ModelContextProtocol` | Experimental, ON | **Switched off.** Otherwise each editor start opens an HTTP server on port 8000. |
| `AllToolsets` | no index page, ON [web][prev2] | **Switched off.** It stopped the build of a blank C++ project for one user [web][fmutable], and the game does not need it. |
| `Fab` | none, ON | **Switched off.** It updates itself and has broken C++ builds before [web][ffab]. |
| `AndroidFileServer` | none, ON | **Switched off.** It writes a random token into a default config file by itself [web][fafs], see section 17. The game is for Windows. |

Labels and defaults: [Plugin Index][pidx], one page per plugin, linked in section 3 or here: [`SignificanceManager`][p-SignificanceManager], [`Niagara`][p-Niagara], [`PCGGeometryScriptInterop`][p-PCGGeometryScriptInterop], [`ZoneGraphAnnotations`][p-ZoneGraphAnnotations].

**Left out on purpose:** `Mover`, `UAF` (loaded only as a dependency), `MeshPartition`, `MeshTerrainMode`, `ChaosFlesh`, `ChaosModularVehicle`, `GameplayInteractions`, `GameplayBehaviorSmartObjects`, `LevelStreamingPersistence`, `MetaHumanCrowd`, `Iris`, `OnlineServices`, `Gauntlet`. For the last one, `docs/research/automation.md` recommends an own small test class in the game that needs neither Gauntlet nor AutomationTool.

If an AI agent shall drive this project's editor through MCP, section 2.2 of `docs/research/mcp-fab-citysample.md` shows entries that are limited to the Editor target.

**Add later, one at a time and with a measurement:** `AnimBlueprintToolset` with `"TargetAllowList": ["Editor"]` (Animation Blueprints from text, needed as soon as the first one is generated), `PCGPrimitives` (ready subgraphs for roads and buildings), `FastGeoStreaming` (streaming speed), `ChaosClothAsset` (better clothes), `PCGPythonInterop` (Python inside PCG), `Water` as a direct entry when the coast uses it, `MovieRenderPipeline` (trailers), `HairStrands` and `RigLogic` (MetaHumans).

<!-- link targets -->

[aba]: https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-budget-allocator-in-unreal-engine
[abpdsl]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/AnimBlueprintToolset/UAnimBlueprintDslToolset
[afs]: https://dev.epicgames.com/documentation/en-us/unreal-engine/android-file-server-for-unreal-engine
[agv]: https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-gameplay-volumes-overview
[alink]: https://dev.epicgames.com/documentation/en-us/unreal-engine/audiolink-overview
[amod]: https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-modulation-in-unreal-engine
[amodo]: https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-modulation-overview-in-unreal-engine
[ashare]: https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-sharing-plugin-in-unreal-engine
[att]: https://dev.epicgames.com/documentation/en-us/unreal-engine/sound-attenuation-in-unreal-engine
[aud]: https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-in-unreal-engine-5
[bcf]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/EBuildConfiguration
[beta]: https://dev.epicgames.com/documentation/en-us/unreal-engine/beta-features
[bpdsl]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/BlueprintToolsets/UBlueprintDslToolset
[btt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/EBuildTargetType
[cfg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/configuration-files-in-unreal-engine
[choo]: https://dev.epicgames.com/documentation/en-us/unreal-engine/dynamic-asset-selection-in-unreal-engine
[cis]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/CommonInput/UCommonInputSettings
[city]: https://dev.epicgames.com/documentation/en-us/unreal-engine/city-sample-project-unreal-engine-demonstration
[clo]: https://dev.epicgames.com/documentation/en-us/unreal-engine/clothing-tool-in-unreal-engine
[cmc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/movement-components-in-unreal-engine
[conv]: https://dev.epicgames.com/documentation/en-us/unreal-engine/convolution-reverb-in-unreal-engine
[cr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/control-rig-in-unreal-engine
[crmod]: https://dev.epicgames.com/documentation/en-us/unreal-engine/modular-control-rigs-in-unreal-engine
[cspcg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/city-sample-pcg-for-unreal-engine
[csqs]: https://dev.epicgames.com/documentation/en-us/unreal-engine/city-sample-quick-start-for-generating-a-city-and-freeway-in-unreal-engine-5
[cui]: https://dev.epicgames.com/documentation/en-us/unreal-engine/common-ui-plugin-for-advanced-user-interfaces-in-unreal-engine
[cuiei]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-commonui-with-enhnaced-input-in-unreal-engine
[cuiq]: https://dev.epicgames.com/documentation/en-us/unreal-engine/common-ui-quickstart-guide-for-unreal-engine
[cvar]: https://dev.epicgames.com/documentation/en-us/unreal-engine/console-variables-cplusplus-in-unreal-engine
[cvc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/CommonUI/UCommonGameViewportClient
[cwheel]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ChaosVehicles/UChaosVehicleWheel
[ddir]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/CoreUObject/FDirectoryPath
[destr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/destruction-overview
[destrq]: https://dev.epicgames.com/documentation/en-us/unreal-engine/destruction-quick-start
[dlay]: https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-data-layers-in-unreal-engine
[edscr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-and-automating-the-unreal-editor
[ei]: https://dev.epicgames.com/documentation/en-us/unreal-engine/enhanced-input-in-unreal-engine
[eis]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/EnhancedInput/UEnhancedInputDeveloperSettings
[engcam]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/EngineCameras
[epsg]: https://epsg.io/32617
[exp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/experimental-features
[fabcity]: https://www.fab.com/listings/4898e707-7855-404b-af0e-a505ee690e68
[fabcityb]: https://www.fab.com/listings/008fe959-5511-428e-93bd-f99b1179f6d5
[fabcityc]: https://www.fab.com/listings/903037e9-e1ac-4f41-96e8-1683c6fa7ad4
[fabcityv]: https://www.fab.com/listings/2909157b-ddfa-4cef-a925-69dc2467021f
[fabeula]: https://www.fab.com/eula
[fabgasp]: https://www.fab.com/listings/880e319a-a59e-4ed2-b268-b32dac7fa016
[fabmhc]: https://www.fab.com/listings/5f481d73-afb1-4d94-ba6e-7cabf5d296fa
[fafs]: https://forums.unrealengine.com/t/ue-5-8-4-androidfileserver-creates-an-untracked-engine-configuration-file-during-project-less-startup/2846602
[fbik]: https://dev.epicgames.com/documentation/en-us/unreal-engine/control-rig-fullbody-ik-in-unreal-engine
[fcity57]: https://forums.unrealengine.com/t/ue-5-7-city-sample-broken/2701997
[fcqt]: https://forums.unrealengine.com/t/lyra-build-failed-missing-precompiled-manifest-for-cqtest/2374401
[fdsl58]: https://forums.unrealengine.com/t/unreal-mcp-read-graph-dsl-and-get-node-type-pins-silently-modify-blueprints-create-orphaned-events-and-remove-existing-nodes/2876706
[fdsl59]: https://forums.unrealengine.com/t/ue-5-9-editor-crash-blueprintdsltoolset-diff-on-a-revision-loaded-with-sourcecontrolhelpers-loadassetrevision-null-read-in-blueprintgraph/2884015
[ffab]: https://forums.unrealengine.com/t/fab-plugin-0-0-22-fabtoolset-module-breaks-every-c-project-build-on-launcher-engines-ubt-ruleserror/2846816
[ffab59]: https://forums.unrealengine.com/t/ue-5-9-0-fab-0-0-23-triggers-a-toolsetregistry-warning-in-a-blank-c-project/2885025
[fextact]: https://forums.unrealengine.com/t/what-is-saved-in-the-externalactors-folder/1959209
[fexthlod]: https://forums.unrealengine.com/t/distributed-hlod-build-leaves-untracked-files-in-externalactors-perforce-cleanup-needed/2697747
[ffastgeo]: https://forums.unrealengine.com/t/fastgeostreaming-with-raytracing/2653656
[flesh]: https://dev.epicgames.com/documentation/en-us/unreal-engine/chaos-flesh-overview
[flore]: https://forums.unrealengine.com/t/fixing-lorelib-is-not-available-on-this-platform-in-ue-5-9-on-apple-silicon-macos/2881708
[fmass60]: https://forums.unrealengine.com/t/tutorial-legacy-your-first-60-minutes-with-mass/794314
[fmassroad]: https://forums.unrealengine.com/t/mass-entity-roadmap-vision-and-more-questions/2527030
[fmover]: https://forums.unrealengine.com/t/question-about-the-next-steps-for-chaos-mover/2743117
[fmutable]: https://forums.unrealengine.com/t/c-mutable/2887219
[fnoai]: https://forums.unrealengine.com/t/noai-content-inputs-or-training-inputs/2838630
[fsavdir]: https://forums.unrealengine.com/t/how-to-point-saved-directory-on-pc-to-localappdata/2689924
[fsavship]: https://forums.unrealengine.com/t/where-do-sav-files-go-when-shipping-the-build-via-project-launcher/765654
[ftest]: https://dev.epicgames.com/documentation/en-us/unreal-engine/functional-testing-in-unreal-engine
[ftraffic2]: https://forums.unrealengine.com/t/tutorial-your-first-60-minutes-with-mass/794314/38
[fuaf]: https://forums.unrealengine.com/t/general-questions-on-uaf/2729521
[fzg]: https://forums.unrealengine.com/t/ue-5-6-mass-ai-severe-fps-drop-after-5-8-1-downgrade-invalid-lane-location-fixed-by-recreating-zonegraph-data/2742990
[fzgbug]: https://forums.unrealengine.com/t/issue-of-adjacent-links-being-registered-incorrectly-in-a-zonegraph/2575141
[fzgq]: https://forums.unrealengine.com/t/tutorial-zonegraph-quick-start-guide/573924
[gas]: https://dev.epicgames.com/documentation/en-us/unreal-engine/gameplay-ability-system-for-unreal-engine
[gasg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/GameplayAbilities/UAbilitySystemGlobals
[gasp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/game-animation-sample-project-in-unreal-engine
[gaunt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/gauntlet-automation-framework-in-unreal-engine
[gc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/geometry-collections-user-guide
[gcam]: https://dev.epicgames.com/documentation/en-us/unreal-engine/gameplay-camera-system
[gcamo]: https://dev.epicgames.com/documentation/en-us/unreal-engine/gameplay-camera-system-overview
[geo]: https://dev.epicgames.com/documentation/en-us/unreal-engine/georeferencing-a-level-in-unreal-engine
[geos]: https://dev.epicgames.com/documentation/en-us/unreal-engine/introduction-to-geometry-scripting-in-unreal-engine
[gms]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/EngineSettings/UGameMapsSettings
[gtl]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/GameplayTags/UGameplayTagsList
[gtr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/GameplayTags/FGameplayTagTableRow
[gts]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/GameplayTags/UGameplayTagsSettings
[hlod]: https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-hierarchical-level-of-detail-in-unreal-engine
[ibr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/installed-build-reference-guide-for-unreal-engine
[ikr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-ik-rig
[iris]: https://dev.epicgames.com/documentation/en-us/unreal-engine/iris-replication-system-in-unreal-engine
[kbfastgeo]: https://dev.epicgames.com/community/learning/knowledge-base/zqzP/unreal-engine-fast-geometry-streaming-guide
[land]: https://dev.epicgames.com/documentation/en-us/unreal-engine/landscape-outdoor-terrain-in-unreal-engine
[li]: https://dev.epicgames.com/documentation/en-us/unreal-engine/level-instancing-in-unreal-engine
[loc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/localizing-content-in-unreal-engine
[locc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/managing-the-active-culture-at-runtime
[loco]: https://dev.epicgames.com/documentation/en-us/unreal-engine/localization-overview-for-unreal-engine
[locp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/pipeline-optimization-for-localization-in-unreal-engine
[loct]: https://dev.epicgames.com/documentation/en-us/unreal-engine/localization-tools-in-unreal-engine
[maib]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/MassAIBehavior
[massa]: https://dev.epicgames.com/documentation/en-us/unreal-engine/mass-avoidance-in-unreal-engine
[masscore]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/MassCore
[masse]: https://dev.epicgames.com/documentation/en-us/unreal-engine/mass-entity-in-unreal-engine
[massent]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/MassEntity
[massg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-mass-gameplay-in-unreal-engine
[masssig]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/MassSignals
[mcp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-mcp-in-unreal-editor
[mcrowd]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/MassCrowd
[mcs]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/MassCrowd/UMassCrowdSettings
[mesht]: https://dev.epicgames.com/documentation/en-us/unreal-engine/mesh-terrain-in-unreal-engine
[mhc]: https://dev.epicgames.com/documentation/en-us/metahuman/metahuman-crowds-in-unreal-engine
[mhcc]: https://dev.epicgames.com/documentation/en-us/metahuman/create-metahuman-crowds-in-unreal-engine
[mm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/motion-matching-in-unreal-engine
[mover]: https://dev.epicgames.com/documentation/en-us/unreal-engine/mover-in-unreal-engine
[mover59]: https://dev.epicgames.com/documentation/en-us/unreal-engine/upgrade-to-mover-plugin-5-9-in-unreal-engine
[movercmc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/comparing-mover-and-character-movement-component-in-unreal-engine
[mrep]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/MassRepresentation
[ms]: https://dev.epicgames.com/documentation/en-us/unreal-engine/metasounds-in-unreal-engine
[msb]: https://dev.epicgames.com/documentation/en-us/unreal-engine/metasound-builder-api-in-unreal-engine
[msq]: https://dev.epicgames.com/documentation/en-us/unreal-engine/metasounds-quick-start
[mss]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/MassSimulation/UMassSimulationSettings
[mveh]: https://dev.epicgames.com/documentation/en-us/unreal-engine/chaos-modular-vehicles-overview
[mw]: https://dev.epicgames.com/documentation/en-us/unreal-engine/motion-warping-in-unreal-engine
[nav]: https://dev.epicgames.com/documentation/en-us/unreal-engine/navigation-system-in-unreal-engine
[navinv]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-navigation-invokers-in-unreal-engine
[navlink]: https://dev.epicgames.com/documentation/en-us/unreal-engine/automatic-navigation-link-generation
[navspeed]: https://dev.epicgames.com/documentation/en-us/unreal-engine/optimizing-navigation-mesh-generation-speed-in-unreal-engine
[navwp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partitioned-navigation-mesh
[ofpa]: https://dev.epicgames.com/documentation/en-us/unreal-engine/one-file-per-actor-in-unreal-engine
[onl]: https://dev.epicgames.com/documentation/en-us/unreal-engine/online-services-in-unreal-engine
[p-AndroidFileServer]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/AndroidFileServer
[p-AnimBlueprintToolset]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/AnimBlueprintToolset
[p-AnimationBudgetAllocator]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/AnimationBudgetAllocator
[p-AnimationSharing]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/AnimationSharing
[p-AnimationWarping]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/AnimationWarping
[p-AudioGameplayVolume]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/AudioGameplayVolume
[p-AudioModulation]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/AudioModulation
[p-BlueprintToolsets]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/BlueprintToolsets
[p-ChaosCaching]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ChaosCaching
[p-ChaosCloth]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ChaosCloth
[p-ChaosClothAsset]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ChaosClothAsset
[p-ChaosEditor]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ChaosEditor
[p-ChaosFlesh]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ChaosFlesh
[p-ChaosModularVehicle]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ChaosModularVehicle
[p-ChaosModularVehicleExamples]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ChaosModularVehicleExamples
[p-ChaosVehiclesPlugin]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ChaosVehiclesPlugin
[p-Chooser]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Chooser
[p-CmdLinkServer]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/CmdLinkServer
[p-CommonUI]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/CommonUI
[p-ControlRig]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ControlRig
[p-ControlRigModules]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ControlRigModules
[p-EditorScriptingUtilities]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/EditorScriptingUtilities
[p-EngineCameras]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/EngineCameras
[p-EnhancedInput]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/EnhancedInput
[p-Fab]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Fab
[p-FastGeoStreaming]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/FastGeoStreaming
[p-FullBodyIK]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/FullBodyIK
[p-FunctionalTestingEditor]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/FunctionalTestingEditor
[p-GameFeatures]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/GameFeatures
[p-GameplayAbilities]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/GameplayAbilities
[p-GameplayCameras]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/GameplayCameras
[p-GameplayInteractions]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/GameplayInteractions
[p-GameplayStateTree]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/GameplayStateTree
[p-Gauntlet]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Gauntlet
[p-GeoReferencing]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/GeoReferencing
[p-GeometryCollectionPlugin]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/GeometryCollectionPlugin
[p-GeometryScripting]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/GeometryScripting
[p-GraphDsl]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/GraphDsl
[p-IKRig]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/IKRig
[p-Iris]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Iris
[p-LandscapePatch]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/LandscapePatch
[p-LevelStreamingPersistence]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/LevelStreamingPersistence
[p-MassAI]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/MassAI
[p-MassCrowd]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/MassCrowd
[p-MassGameplay]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/MassGameplay
[p-MassInsights]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/MassInsights
[p-MeshPartition]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/MeshPartition
[p-MeshTerrainMode]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/MeshTerrainMode
[p-MetaHumanCrowd]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/MetaHumanCrowd
[p-Metasound]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Metasound
[p-ModelContextProtocol]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ModelContextProtocol
[p-ModelViewViewModel]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ModelViewViewModel
[p-MotionWarping]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/MotionWarping
[p-Mover]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Mover
[p-Niagara]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Niagara
[p-OnlineServices]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/OnlineServices
[p-PCG]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PCG
[p-PCGBiomeCore]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PCGBiomeCore
[p-PCGGeometryScriptInterop]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PCGGeometryScriptInterop
[p-PCGPrimitives]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PCGPrimitives
[p-PCGPythonInterop]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PCGPythonInterop
[p-PCGToolset]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PCGToolset
[p-PhysicsControl]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PhysicsControl
[p-PoseSearch]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PoseSearch
[p-PythonAutomationTest]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PythonAutomationTest
[p-PythonScriptPlugin]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/PythonScriptPlugin
[p-SignificanceManager]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/SignificanceManager
[p-SmartObjects]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/SmartObjects
[p-Soundscape]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Soundscape
[p-Spatialization]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Spatialization
[p-StateTree]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/StateTree
[p-SunPosition]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/SunPosition
[p-Synthesis]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Synthesis
[p-UAF]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/UAF
[p-Water]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/Water
[p-WorldPartitionHLODUtilities]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/WorldPartitionHLODUtilities
[p-ZoneGraph]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ZoneGraph
[p-ZoneGraphAnnotations]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex/ZoneGraphAnnotations
[pcg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-framework-in-unreal-engine
[pcgb]: https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-pcg-biome-core-and-sample-plugins-in-unreal-engine
[pcgd]: https://dev.epicgames.com/documentation/en-us/unreal-engine/pcg-runtime-generation-debugging-in-unreal-engine
[pcge]: https://dev.epicgames.com/documentation/en-us/unreal-engine/pcg-editor-mode-in-unreal-engine
[pcgel]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/PCG/IPCGElement
[pcgg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-with-gpu-processing-in-unreal-engine
[pcgllm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-pcg-and-llms-using-unreal-mcp-in-unreal-engine
[pcgm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-generation-modes-in-unreal-engine
[pcgo]: https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-overview-for-unreal-engine
[pcgs]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-shape-grammar-with-pcg-in-unreal-engine
[pcgset]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/PCG/UPCGSettings
[pcgwp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-with-world-partition-in-unreal-engine
[pclo]: https://dev.epicgames.com/documentation/en-us/unreal-engine/panel-cloth-editor-overview
[pcomp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/physics-components-in-unreal-engine
[pda]: https://dev.epicgames.com/documentation/en-us/unreal-engine/physics-driven-animation-in-unreal-engine
[pidx]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/PluginIndex
[pkgs]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Developer/DeveloperToolSettings/UProjectPackagingSettings
[plug]: https://dev.epicgames.com/documentation/en-us/unreal-engine/plugins-in-unreal-engine
[plugd]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Projects/FPluginReferenceDescriptor
[plugw]: https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-plugins-in-unreal-engine
[posew]: https://dev.epicgames.com/documentation/en-us/unreal-engine/pose-warping-in-unreal-engine
[prev2]: https://forums.unrealengine.com/t/preview-2-unreal-engine-5-9-preview/2852840/42
[projd]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Projects/FProjectDescriptor
[psdb]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/PoseSearch/UPoseSearchDatabase
[pssc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/PoseSearch/UPoseSearchSchema
[pve]: https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-vegetation-editor-in-unreal-engine
[py-AnimBlueprintFactory]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AnimBlueprintFactory?application_version=5.9
[py-BlueprintToolset]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/BlueprintToolset?application_version=5.9
[py-ChaosWheeledVehicleMovementComponent]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/ChaosWheeledVehicleMovementComponent?application_version=5.9
[py-ChooserTable]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/ChooserTable?application_version=5.9
[py-ControlRigBlueprintFactory]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/ControlRigBlueprintFactory?application_version=5.9
[py-DataLayerEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/DataLayerEditorSubsystem?application_version=5.9
[py-DataflowScriptingSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/DataflowScriptingSubsystem?application_version=5.9
[py-GeoReferencingSystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GeoReferencingSystem?application_version=5.9
[py-GraphDslWriteResult]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/GraphDslWriteResult?application_version=5.9
[py-HLODLayer]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/HLODLayer?application_version=5.9
[py-IKRetargetBatchOperation]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/IKRetargetBatchOperation?application_version=5.9
[py-IKRetargeterToolset]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/IKRetargeterToolset?application_version=5.9
[py-IKRigToolset]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/IKRigToolset?application_version=5.9
[py-LandscapeEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LandscapeEditorSubsystem?application_version=5.9
[py-LevelInstanceCreationType]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LevelInstanceCreationType?application_version=5.9
[py-LevelInstanceSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LevelInstanceSubsystem?application_version=5.9
[py-MVVMEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MVVMEditorSubsystem?application_version=5.9
[py-MassEntityConfigEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MassEntityConfigEditorSubsystem?application_version=5.9
[py-MassMovableVisualizationTrait]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MassMovableVisualizationTrait?application_version=5.9
[py-MassSpawner]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MassSpawner?application_version=5.9
[py-MetaHumanCollectionEditingSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCollectionEditingSubsystem?application_version=5.9
[py-MetaHumanCollectionSessionHandle]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaHumanCollectionSessionHandle?application_version=5.9
[py-MetaSoundBuilderSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaSoundBuilderSubsystem?application_version=5.9
[py-MetaSoundEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MetaSoundEditorSubsystem?application_version=5.9
[py-NavigationSystemV1]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/NavigationSystemV1?application_version=5.9
[py-PCGEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PCGEditorSubsystem?application_version=5.9
[py-PCGGraph]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PCGGraph?application_version=5.9
[py-PoseSearchDatabase]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PoseSearchDatabase?application_version=5.9
[py-PoseSearchDatabaseAnimationAsset]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PoseSearchDatabaseAnimationAsset?application_version=5.9
[py-PoseSearchDatabaseFactory]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PoseSearchDatabaseFactory?application_version=5.9
[py-PoseSearchSchema]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PoseSearchSchema?application_version=5.9
[py-PoseSearchSchemaFactory]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/PoseSearchSchemaFactory?application_version=5.9
[py-RecastNavMesh]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/RecastNavMesh?application_version=5.9
[py-RigVMBlueprint]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/RigVMBlueprint?application_version=5.9
[py-RigVMController]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/RigVMController?application_version=5.9
[py-RuntimePartitionLHGrid]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/RuntimePartitionLHGrid?application_version=5.9
[py-SmartObjectsEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SmartObjectsEditorSubsystem?application_version=5.9
[py-StateTreeEditingSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StateTreeEditingSubsystem?application_version=5.9
[py-StateTreeEditorData]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StateTreeEditorData?application_version=5.9
[py-StateTreeState]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StateTreeState?application_version=5.9
[py-SunPositionFunctionLibrary]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SunPositionFunctionLibrary?application_version=5.9
[py-UnrealEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/UnrealEditorSubsystem?application_version=5.9
[py-WidgetBlueprintEditorSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/WidgetBlueprintEditorSubsystem?application_version=5.9
[py-WorldPartitionSubsystem]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/WorldPartitionSubsystem?application_version=5.9
[py-WorldSettings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/WorldSettings?application_version=5.9
[py-ZoneShapeComponent]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/ZoneShapeComponent?application_version=5.9
[py-ZoneShapePoint]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/ZoneShapePoint?application_version=5.9
[pyed]: https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python
[pyidx]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/?application_version=5.9
[pymod]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/module/unreal?application_version=5.9
[pyobj]: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/_ObjectBase?application_version=5.9
[rel59]: https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274
[rgt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/NavigationSystem/ERuntimeGenerationType
[rn50]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5.0-release-notes?application_version=5.0
[rn51]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5.1-release-notes?application_version=5.1
[rn54]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-4-release-notes?application_version=5.4
[rn55]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-5-release-notes?application_version=5.5
[rn56]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-6-release-notes?application_version=5.6
[rn57]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-7-release-notes?application_version=5.7
[rn58]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-8-release-notes?application_version=5.8
[rn59]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes
[rnm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/NavigationSystem/ARecastNavMesh
[rookies]: https://www.therookies.co/blog/headlines/unreal-engines-game-animation-sample-project
[save]: https://dev.epicgames.com/documentation/en-us/unreal-engine/saving-and-loading-your-game-in-unreal-engine
[shake]: https://dev.epicgames.com/documentation/en-us/unreal-engine/camera-shakes-in-unreal-engine
[signi]: https://dev.epicgames.com/documentation/en-us/unreal-engine/significance-manager-in-unreal-engine
[so]: https://dev.epicgames.com/documentation/en-us/unreal-engine/smart-objects-in-unreal-engine
[soo]: https://dev.epicgames.com/documentation/en-us/unreal-engine/smart-objects-in-unreal-engine-overview
[sos]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/SmartObjectsModule/USmartObjectSettings
[spat]: https://dev.epicgames.com/documentation/en-us/unreal-engine/spatialization-overview-in-unreal-engine
[ssc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/soundscape-in-unreal-engine
[sscq]: https://dev.epicgames.com/documentation/en-us/unreal-engine/soundscape-quick-start
[st]: https://dev.epicgames.com/documentation/en-us/unreal-engine/state-tree-in-unreal-engine
[stq]: https://dev.epicgames.com/documentation/en-us/unreal-engine/statetree-quick-start-guide
[strt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/using-string-tables-for-text-in-unreal-engine
[sun]: https://dev.epicgames.com/documentation/en-us/unreal-engine/geographically-accurate-sun-positioning-tool-in-unreal-engine
[tgt]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-build-tool-target-reference
[ueng]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UEngine
[veh]: https://dev.epicgames.com/documentation/en-us/unreal-engine/chaos-vehicles
[vehs]: https://dev.epicgames.com/documentation/en-us/unreal-engine/how-to-set-up-vehicles-in-unreal-engine
[vm]: https://dev.epicgames.com/documentation/en-us/unreal-engine/umg-viewmodel-for-unreal-engine
[water]: https://dev.epicgames.com/documentation/en-us/unreal-engine/water-system-in-unreal-engine
[wcmdl]: https://indxzero.github.io/ue544cvarwiki/articles/console.cmdlink.key
[wp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine
[wpb]: https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-builder-commandlet-reference
[wtoken]: https://indxzero.github.io/ue544cvarwiki/articles/securitytoken
[zg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ZoneGraph
[zgb]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ZoneGraph/FZoneGraphBuilder
[zgs]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ZoneGraph/UZoneGraphSettings
[zgsub]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ZoneGraph/UZoneGraphSubsystem

## Checked

An independent checker opened the sources again on 2026-12-24 and compared them with this file. No program was run on Windows for this.

**Confirmed at the source**

1. The labels of all 237 linked Epic pages (`readiness` field of Epic's documentation server for 5.9). They match the tables of section 3.
2. The counts of section 2 from all 889 Plugin Index pages: 178 plugins are on by default, 223 are Beta, 281 are Experimental. The list of the 19 Experimental plugins that are on is exact. By the page field only `RawInput` is marked as deprecated, not five plugins; the sum of "None" and "Deprecated" is the same (385).
3. Section 20: every plugin name equals its `.uplugin` file name, except `AllToolsets`, which has no page. Every label and default state in the table is right. With all dependencies the enabled plugins are 107.
4. All C++ module names of section 3.
5. All Python classes and functions of sections 5 to 15, by name, and the signatures of `create_landscape`, `import_heightmap_from_file`, `create_graph`, `add_node`, `connect_node_pins`, `create_level_instance_from_actors`, `create_source_builder` (it returns a tuple whose first entry is the builder), `build_to_asset`, `get_sun_position` and `get_enu_vectors_at_engine_location`.
6. The numbers, templates, commands and limits of the World Partition page and of the HLOD page.
7. The builder commandlets: syntax, builder names, arguments, non-zero exit code, the "Load As Preview" rule of PCG, and which of them need rendering.
8. The PCG variables and their defaults (100, 16, 16.667 ms, 50 ms).
9. `UPoseSearchDatabase::AddAnimationAsset`, the field `AnimAsset`, `USkeletalMeshComponentBudgeted`, `a.Budget.Enabled`, `FZoneGraphBuilder::BuildAll` and `UZoneGraphSubsystem::GetBuilder()`.
10. The config file of every settings class in the table of section 17, the forms of `GetIni` and `-ini:`, and the rule for the section name.
11. The text tool classes `UBlueprintDslToolset` and `UAnimBlueprintDslToolset` with `Docs`, `Schema`, `Read`, `Write` and `Edit`.
12. `LOCTABLE_FROMFILE_GAME`, the CSV format, the sentence about staging, `-run=GatherText`, the `Localize` arguments and `Input.+key`.
13. The Fab data: versions, free price, tiers and NoAI flags of the six Epic listings. The artifacts `GameAnimationSample_5.9`, the MetaHuman Crowd Sample for 5.9 and City Sample for 5.9 have the status "ready".
14. The forum statements about ZoneGraph, Mass, Mass Traffic, UAF, NoAI content, Fab 0.0.22 and 0.0.23, the Mutable headers, `AndroidFileServer`, `CQTest` and the notes of Preview 2.
15. Former memory claims that now have a source: the folder `__ExternalActors__` (6.2) and the save folder of a Shipping build (13.3).

**Corrected**

1. `-CleanPackages` of the navigation builder deletes the navigation data **instead of** building it. The table had listed it as a useful argument of the build (6.6).
2. `flip_y=True` in the landscape example would mirror a map whose first row is north. It is now off (6.7).
3. The landscape limits lacked these facts: `location` is the centre, the file holds stored values and not centimetres, a non-square `.r16` is refused, the merged result cannot be read in a commandlet, and the class calls itself experimental (6.7).
4. The list of plugin entry fields lacked `SupportedTargetPlatforms`, `TargetsToExplicitlyLoad`, `Activate` and `Description` (17).
5. Added: the builder for streaming runtime virtual textures (6.6).

**Nobody could confirm (unconfirmed: test on the PC first)**

1. That the azimuth of `get_sun_position` is in degrees and clockwise from north (15.2).
2. That the ZoneGraph builder exists only in the editor, and whether `BuildAll` runs inside a commandlet (7.3).
3. The key names of the ZoneGraph lane profiles in the ini file, and the section of the Soundscape settings.
4. That `call_method` reaches the static functions of the text tools (5).
5. That the launcher version contains the Win64 Shipping libraries of Mass, ZoneGraph and Chaos Vehicles (18).
6. The native type names and pin names of PCG nodes (6.8).
7. That `console.CmdLink.enable` and `console.CmdLink.key` still exist. The only source describes 5.4 (17).
8. That `AndroidFileServer` still writes a token in 5.9. The reports are about 5.8.4 and 5.4 (17).
9. That `MVVMEditorSubsystem.remove_binding` works in the final 5.9 (5).

