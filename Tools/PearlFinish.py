"""Adapt the locally installed Concept Car shader, keeping Epic content local."""
import unreal as ue

assets = ue.EditorAssetLibrary
mat = ue.MaterialEditingLibrary
prefix = "/Game/ConceptCar/Car/Assets/"
if not assets.does_asset_exist(prefix + 'M_PearlCoat'):
    paint = assets.duplicate_asset(prefix + "M_CarPaint",prefix + "M_PearlCoat")
    if not paint:
        raise RuntimeError("Could not create the local Concept Car paint variant")
    # The template's fully metallic body is a show-car finish. Keep the flake
    # normals and clear coat while allowing the white base to scatter light.
    metal = mat.get_material_property_input_node(paint,ue.MaterialProperty.MP_METALLIC)
    assert isinstance(metal,ue.MaterialExpressionConstant)
    metal.set_editor_property("r",0.19)
    paint.set_editor_property("two_sided",True)
    mat.recompile_material(paint)
    assert assets.save_loaded_asset(paint, False)
    ue.log("PEARL coat ready")

if not assets.does_asset_exist(prefix + "M_PearlGlass"):
    glass = assets.duplicate_asset(prefix + "M_Glass",prefix + "M_PearlGlass")
    glass.set_editor_property("blend_mode",ue.BlendMode.BLEND_TRANSLUCENT)
    glass.set_editor_property("two_sided",True)
    glass.set_editor_property("translucency_lighting_mode",ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    opacity = mat.create_material_expression(glass,ue.MaterialExpressionScalarParameter,-410,330)
    opacity.set_editor_property("parameter_name","Tint")
    opacity.set_editor_property("default_value",0.58)
    assert mat.connect_material_property(opacity,"",ue.MaterialProperty.MP_OPACITY)
    mat.recompile_material(glass)
    assert assets.save_loaded_asset(glass, False)
    ue.log("PEARL glass ready")
