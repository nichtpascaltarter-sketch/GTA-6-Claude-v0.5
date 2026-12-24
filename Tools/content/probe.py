"""Asks the engine on the PC what the documentation leaves open. Runs inside the editor, through job.py and the step probe.

The results go to the public branch `evidence`: answers to our own questions (yes, no, a number, a short text), never lists
or texts that Epic wrote. What a question needs beyond that stays in the step's folder for large files on the PC.
"""
import ast
import json
import os

import unreal

import assets
import glb

FOLDER = "/Game/Probe"


def names(job):
    """Do all names exist that our own scripts use, and those that the job asks for? Returns the missing ones."""
    wanted = set(job.get("names", []))
    here = os.path.dirname(os.path.abspath(__file__))
    for file in sorted(os.listdir(here)):
        if file.endswith(".py"):
            with open(os.path.join(here, file), encoding="utf-8") as f:
                wanted |= used_names(ast.parse(f.read()))
    missing = sorted(n for n in wanted if not there(n))
    if missing:
        raise RuntimeError("%d of %d names are not in this engine: %s" % (len(missing), len(wanted), ", ".join(missing)))
    return {"asked": len(wanted)}


def used_names(tree):
    """Every unreal.Name and unreal.Name.part in a script."""
    found = set()
    for n in ast.walk(tree):
        chain = []
        while isinstance(n, ast.Attribute):
            chain.insert(0, n.attr)
            n = n.value
        if chain and isinstance(n, ast.Name) and n.id == "unreal":
            found.add(".".join(chain[:2]))
    return found


def there(name):
    at = unreal
    for part in name.split("."):
        at = getattr(at, part, None)
        if at is None:
            return False
    return True


def variables(job):
    """The values of console variables, by name."""
    return {name: unreal.SystemLibrary.get_console_variable_string_value(name) for name in job["variables"]}


def mesh_import(job):
    """A box of 1 x 2 x 3 metres comes in as .glb: do size, axes, UV sets, colours and Nanite arrive?"""
    file = job["folder"] + "/SM_Probe.glb"
    glb.box(file, "SM_Probe", (1.0, 2.0, 3.0), (0.5, 0.25, 1.0))
    how = unreal.ImportAssetParameters()
    how.set_editor_property("is_automated", True)
    how.set_editor_property("replace_existing", True)
    made = unreal.InterchangeManager.get_interchange_manager_scripted().import_asset(FOLDER, unreal.InterchangeManager.create_source_data(file), how)
    meshes = [m for m in made or [] if isinstance(m, unreal.StaticMesh)]
    if len(meshes) != 1:
        raise RuntimeError("the import made %d meshes" % len(meshes))
    mesh = meshes[0]
    yield
    editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    settings = editor.get_nanite_settings(mesh)
    settings.enabled = True
    editor.set_nanite_settings(mesh, settings, True)
    waited = 0
    while not mesh.has_valid_nanite_data() and waited < 600:
        waited += 1
        yield
    box = mesh.get_bounding_box()
    low, high = [round(v, 2) for v in box.min.to_tuple()], [round(v, 2) for v in box.max.to_tuple()]
    facts = {"axes_as_expected": low == [0.0, -200.0, 0.0] and high == [100.0, 0.0, 300.0], "min": low, "max": high,
             "uv_sets": editor.get_num_uv_channels(mesh, 0), "has_colours": editor.has_vertex_colors(mesh),
             "nanite": mesh.has_valid_nanite_data(), "nanite_waited_frames": waited, "nanite_triangles": mesh.get_num_nanite_triangles()}
    if facts["has_colours"]:
        lod = unreal.GeometryScriptMeshReadLOD()
        lod.set_editor_property("lod_type", unreal.GeometryScriptLODType.SOURCE_MODEL)
        copy = unreal.DynamicMesh()
        unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(mesh, copy, unreal.GeometryScriptCopyMeshFromAssetOptions(), lod)
        first = unreal.GeometryScript_List.convert_color_list_to_array(unreal.GeometryScript_VertexColors.get_mesh_per_vertex_colors(copy)[1])[0]
        facts["colour_written"], facts["colour_read"] = [0.5, 0.25, 1.0], [round(c, 4) for c in (first.r, first.g, first.b)]
    assets.save(mesh)
    if not (facts["nanite"] and facts["uv_sets"] == 3):
        raise RuntimeError("the mesh arrived incomplete: %s" % json.dumps(facts))
    return facts


def substrate(job):
    """Can a script make a Substrate material, and does it compile?"""
    m = assets.load_or_make(FOLDER + "/M_Probe", unreal.Material, unreal.MaterialFactoryNew())
    assets.MEL.delete_all_material_expressions(m)
    slab = assets.node(m, unreal.MaterialExpressionSubstrateSlabBSDF, -300, 0)
    metal = assets.node(m, unreal.MaterialExpressionSubstrateMetalnessToDiffuseAlbedoF0, -700, 0)
    assets.to_root(slab, "", unreal.MaterialProperty.MP_FRONT_MATERIAL)
    assets.finish(m, ())
    return {"slab_inputs": [str(n) for n in assets.MEL.get_material_expression_input_names(slab)],
            "metalness_outputs": [str(n) for n in assets.MEL.get_material_expression_output_names(metal)],
            "instructions": assets.MEL.get_statistics(m).num_pixel_shader_instructions}


def pcg_nodes(job):
    """Which of the PCG nodes that we want to use are there? The full list with every pin stays on the PC."""
    pcg = unreal.get_editor_subsystem(unreal.PCGEditorSubsystem)
    nodes = {}
    for name in pcg.list_native_nodes():
        schema = pcg.get_native_node_schema(name)
        nodes[str(name)] = {"in": [str(p.name) for p in schema.input_pins], "out": [str(p.name) for p in schema.output_pins],
                            "schema": str(schema.properties_schema)}
        if len(nodes) % 20 == 0:
            yield
    with open(job["folder"] + "/pcg_nodes.json", "w", encoding="utf-8") as f:
        json.dump(nodes, f, indent=1)
    wanted = job.get("nodes", [])
    return {"nodes": len(nodes), "missing": [n for n in wanted if n not in nodes]}


def clean_up(job):
    if unreal.EditorAssetLibrary.does_directory_exist(FOLDER) and not unreal.EditorAssetLibrary.delete_directory(FOLDER):
        raise RuntimeError("could not delete " + FOLDER)
    return {}
