"""Specular film for the clear polycarbonate covers in front of the LED optics."""
import unreal as ue

path = "/Game/Pearl"
assets = ue.EditorAssetLibrary
mel = ue.MaterialEditingLibrary
if not assets.does_asset_exist(path + "/M_Lens"):
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset("M_Lens", path, ue.Material, ue.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    edge = mel.create_material_expression(mat, ue.MaterialExpressionFresnel, -620, 150)
    edge.set_editor_property("exponent", 4.0)
    tint = mel.create_material_expression(mat, ue.MaterialExpressionConstant3Vector, -620, -150)
    tint.set_editor_property("constant", ue.LinearColor(.16,.22,.28,1))
    glint = mel.create_material_expression(mat, ue.MaterialExpressionMultiply, -280, 30)
    assert mel.connect_material_expressions(tint, "", glint, "A")
    assert mel.connect_material_expressions(edge, "", glint, "B")
    assert mel.connect_material_property(glint, "", ue.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    assert assets.save_loaded_asset(mat,False)
