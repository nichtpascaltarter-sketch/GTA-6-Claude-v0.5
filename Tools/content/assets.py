"""Assets made by script: materials, and saving them so that nothing gets lost without a word. Runs inside the editor."""
import unreal

MEL = unreal.MaterialEditingLibrary
LIBRARY = unreal.EditorAssetLibrary


def load_or_make(path, asset_class, factory):
    """The asset at this path; a new, empty one when there is none."""
    if LIBRARY.does_asset_exist(path):
        asset = unreal.load_asset(path)
        if not isinstance(asset, asset_class):
            raise RuntimeError("%s is a %s" % (path, type(asset).__name__))
        return asset
    folder, name = path.rsplit("/", 1)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, asset_class, factory)
    if not asset:
        raise RuntimeError("could not make " + path)
    return asset


def save(asset):
    if not LIBRARY.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("could not save " + asset.get_path_name())


def node(material, kind, x, y, **properties):
    made = MEL.create_material_expression(material, kind, x, y)
    for name, value in properties.items():
        made.set_editor_property(name, value)
    return made


def link(a, output, b, socket):
    if not MEL.connect_material_expressions(a, output, b, socket):
        raise RuntimeError("no such link: %s.%s to %s.%s" % (a.get_name(), output, b.get_name(), socket))


def to_root(a, output, target):
    if not MEL.connect_material_property(a, output, target):
        raise RuntimeError("no such link: %s.%s to %s" % (a.get_name(), output, target))


def finish(material, used_on):
    """Compiles and saves a material. An error in it would only show as a grey pattern in the game."""
    for usage in used_on:
        MEL.set_base_material_usage(material, usage, True)
    errors = MEL.recompile_material(material)
    if errors:
        raise RuntimeError("%s: %s" % (material.get_path_name(), "; ".join(str(e) for e in errors)))
    save(material)


def plain_material():
    """M_Plain: a surface of one colour. Its own light, if any, has that colour too, in nits."""
    m = load_or_make("/Game/Materials/M_Plain", unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    color = node(m, unreal.MaterialExpressionVectorParameter, -700, 0, parameter_name="Color", default_value=unreal.LinearColor(0.18, 0.18, 0.18, 1.0))
    metallic = node(m, unreal.MaterialExpressionScalarParameter, -700, 220, parameter_name="Metallic", default_value=0.0)
    roughness = node(m, unreal.MaterialExpressionScalarParameter, -700, 320, parameter_name="Roughness", default_value=0.8)
    nits = node(m, unreal.MaterialExpressionScalarParameter, -700, 420, parameter_name="Nits", default_value=0.0)
    glow = node(m, unreal.MaterialExpressionMultiply, -400, 380)
    link(color, "", glow, "A")
    link(nits, "", glow, "B")
    to_root(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    to_root(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    to_root(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    to_root(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(m, (unreal.MaterialUsage.MATUSAGE_NANITE, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES))
    return m


def instance(path, parent, scalars, colors):
    """A material instance with these values. The editor takes unknown names without a word, so they are compared first."""
    known = {str(n) for n in MEL.get_scalar_parameter_names(parent)}, {str(n) for n in MEL.get_vector_parameter_names(parent)}
    unknown = (set(scalars) - known[0]) | (set(colors) - known[1])
    if unknown:
        raise RuntimeError("%s: %s has no %s" % (path, parent.get_name(), sorted(unknown)))
    mi = load_or_make(path, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    MEL.clear_all_material_instance_parameters(mi)
    for name, value in scalars.items():
        MEL.set_material_instance_scalar_parameter_value(mi, name, value)
    for name, value in colors.items():
        MEL.set_material_instance_vector_parameter_value(mi, name, unreal.LinearColor(value[0], value[1], value[2], 1.0))
    MEL.update_material_instance(mi)
    save(mi)
    return mi
