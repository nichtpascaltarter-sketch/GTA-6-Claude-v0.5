"""Builds a map from a scene's data (Tools/world/scene.py says what is in it). Runs inside the editor, through job.py.

The map is made anew every time: Tools/content/build.py takes the old one's files away before the editor starts.
"""
import json

import unreal

import assets

SHAPES = {"cube": "/Engine/BasicShapes/Cube", "sphere": "/Engine/BasicShapes/Sphere", "cylinder": "/Engine/BasicShapes/Cylinder",
          "cone": "/Engine/BasicShapes/Cone"}   # each one metre in size
FEET = 0.92   # a player start's own place is this high above the ground


def spot(at):
    """The map's metres (east, north, up) as Unreal's centimetres: its Y axis points south."""
    return unreal.Vector(at[0] * 100.0, at[1] * -100.0, at[2] * 100.0)


def turned(turn, tilt=0.0):
    """Counter-clockwise from east, seen from above; Unreal turns clockwise."""
    return unreal.Rotator(roll=0.0, pitch=tilt, yaw=-turn)


def from_compass(deg):
    return unreal.Rotator(roll=0.0, pitch=0.0, yaw=deg - 90.0)


def place(actors, made, name, folder, always_loaded=False):
    if not made:
        raise RuntimeError("could not place " + name)
    made.set_actor_label(name)
    made.set_folder_path(folder)
    if always_loaded:
        made.set_editor_property("is_spatially_loaded", False)
    actors.append(made)
    return made


def build(job):
    with open(job["data"], encoding="utf-8") as f:
        data = json.load(f)
    path = data["map"]
    name = path.rsplit("/", 1)[1]
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        raise RuntimeError("the old %s is still there" % path)

    plain = assets.plain_material()
    surfaces = {}
    for key, m in data["materials"].items():
        surfaces[key] = assets.instance("/Game/Maps/%s_Surfaces/MI_%s" % (name, key.replace(" ", "_")), plain,
                                        {"Metallic": m["metallic"], "Roughness": m["roughness"], "Nits": m["nits"]}, {"Color": m["color"]})
        yield
    shapes = {key: unreal.load_asset(where) for key, where in SHAPES.items()}

    if not unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).new_level(path, is_partitioned_world=True):
        raise RuntimeError("could not make " + path)
    yield
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    cells = unreal.get_world_subsystem(world, unreal.WorldPartitionSubsystem)
    cells.set_streaming_enabled(True)
    editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors = []

    sky = place(actors, editor.spawn_actor_from_class(unreal.load_class(None, "/Script/Borderline.BLSky"), spot((0, 0, 0))), "Sky", "sky")
    sky.set_editor_property("city", {"nyc": unreal.BLCity.NEW_YORK, "miami": unreal.BLCity.MIAMI}[data["sky"]["city"]])
    sky.set_editor_property("starts_at", data["sky"]["clock"])
    sky.set_editor_property("cloud_cover", data["sky"]["clouds"])
    sky.set_editor_property("visibility_m", data["sky"]["visibility_m"])

    at = data["start"]["at"]
    place(actors, editor.spawn_actor_from_class(unreal.PlayerStart, spot((at[0], at[1], at[2] + FEET)), from_compass(data["start"]["compass"])),
          "Start", "sky", always_loaded=True)

    for i, t in enumerate(data["things"]):
        a = place(actors, editor.spawn_actor_from_class(unreal.StaticMeshActor, spot(t["at"]), turned(t["turn"], t["tilt"])), t["name"], t["group"])
        a.set_actor_scale3d(unreal.Vector(*t["size"]))
        c = a.static_mesh_component
        c.set_static_mesh(shapes[t["shape"]])
        c.set_material(0, surfaces[t["material"]])
        if not t["solid"]:
            c.set_collision_profile_name("NoCollision")
        if i % 50 == 49:
            yield

    for lamp in data["lamps"]:
        kind = unreal.SpotLight if lamp["cone"] else unreal.PointLight
        a = place(actors, editor.spawn_actor_from_class(kind, spot(lamp["at"]), unreal.Rotator(roll=0.0, pitch=-90.0, yaw=0.0)), lamp["name"], lamp["group"])
        c = a.light_component
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
        c.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
        c.set_editor_property("intensity", lamp["lumens"])
        c.set_editor_property("use_temperature", True)
        c.set_editor_property("temperature", lamp["kelvin"])
        c.set_editor_property("attenuation_radius", lamp["radius_m"] * 100.0)
        c.set_editor_property("source_radius", lamp["source_m"] * 100.0)
        if lamp["cone"]:
            c.set_editor_property("inner_cone_angle", lamp["cone"][0])
            c.set_editor_property("outer_cone_angle", lamp["cone"][1])
    for _ in range(30):
        yield

    own_files = save(world, actors)
    broken = [str(m.message) for m in cells.check_for_errors() if m.severity == unreal.WorldPartitionCheckSeverity.ERROR]
    if broken:
        raise RuntimeError("; ".join(broken[:10]))
    return {"map": path, "things": len(data["things"]), "lamps": len(data["lamps"]), "surfaces": len(surfaces), "own_files": own_files}


def save(world, actors):
    """Saves the map and every actor's own file, whether the editor thinks it changed or not. Returns how many have one."""
    files = {world.get_package().get_name(): world.get_package()}
    for a in actors:
        if not a.is_package_external():
            raise RuntimeError("%s has no file of its own" % a.get_actor_label())
        files[a.get_package().get_name()] = a.get_package()
    util = unreal.EditorLoadingAndSavingUtils
    if not util.save_packages(list(files.values()), only_dirty=False) or not util.save_dirty_packages(True, True):
        raise RuntimeError("could not save the map: the log says why (LogSavePackage)")
    left = [p.get_name() for p in list(util.get_dirty_map_packages()) + list(util.get_dirty_content_packages())]
    if left:
        raise RuntimeError("not saved: %s" % left[:10])
    return len(files) - 1
