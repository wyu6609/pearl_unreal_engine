"""Build our own PBR, emitter and strip-light HDR assets inside Unreal Editor."""
import math
import os
import struct
import unreal as ue

tools = ue.AssetToolsHelpers.get_asset_tools()
mel = ue.MaterialEditingLibrary
directory = "/Game/Pearl"
assets = ue.EditorAssetLibrary

def material(name, unlit=False):
    path = directory + "/" + name
    if assets.does_asset_exist(path):
        return
    mat = tools.create_asset(name, directory, ue.Material, ue.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    def expr(cls, x, y, **props):
        node = mel.create_material_expression(mat, cls, x, y)
        for key, val in props.items():
            node.set_editor_property(key, val)
        return node
    def plug(node, prop, output=""):
        assert mel.connect_material_property(node, output, getattr(ue.MaterialProperty, "MP_" + prop))
    if unlit:
        mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
        glow = expr(ue.MaterialExpressionVectorParameter, -450, 0, parameter_name="Light", default_value=ue.LinearColor(0.5, 0.6, 0.9, 1))
        plug(glow, "EMISSIVE_COLOR")
    else:
        # Linear base color via vertex data, metal and roughness via the second UV channel.
        color = expr(ue.MaterialExpressionVertexColor, -640, -210)
        plug(color, "BASE_COLOR")
        params = expr(ue.MaterialExpressionTextureCoordinate, -760, 150, coordinate_index=1)
        for i, prop in enumerate(["METALLIC", "ROUGHNESS"]):
            mask = expr(ue.MaterialExpressionComponentMask, -390, i*185+40, r=(i==0), g=(i==1), b=False, a=False)
            assert mel.connect_material_expressions(params, "", mask, "")
            plug(mask, prop)
        pulse = expr(ue.MaterialExpressionTextureCoordinate, -760, 510, coordinate_index=2)
        power = expr(ue.MaterialExpressionComponentMask, -540, 510, r=True, g=False, b=False, a=False)
        mel.connect_material_expressions(pulse, "", power, "")
        multiply = expr(ue.MaterialExpressionMultiply, -260, 500)
        mel.connect_material_expressions(color, "", multiply, "A")
        mel.connect_material_expressions(power, "", multiply, "B")
        plug(multiply, "EMISSIVE_COLOR")
    mel.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
    ue.log("PEARL made " + path)

def studio():
    if assets.does_asset_exist(directory + "/Studio"):
        return
    # Lat-long RGBE environment. Long soft strip reflections on lacquer and glass.
    def radiance(a, b):
        h = max(0, math.sin(b))
        grey = 0.035 + h * 0.10
        rgb = [grey * 0.84, grey * 0.92, grey * 1.12]
        for az, el, width, height, energy in lights:
            dx = abs((a - az + math.pi) % math.tau - math.pi) / width
            dy = abs(b - el) / height
            if dx > 1.5 or dy > 1.5:
                continue
            f = 1/(1 + dx**36 + dy**22)
            for k in range(3):
                rgb[k] += f * energy[k]
        mult, exponent = math.frexp(max(rgb))
        scale = mult*256/max(rgb)
        return bytes([int(v*scale) for v in rgb] + [exponent+128])
    lights = [
        (0.18, 0.70, 0.78, 0.135, (4, 4.2, 4.5)),
        (-1.4, 0.32, 0.066, 0.56, (3.1, 3.25, 3.7)),
        (-1.75, 0.35, 0.026, 0.47, (5, 5.3, 6)),
        (1.83, 0.34, 0.71, 0.05, (5.7, 5.4, 5)),
        (-2.8, 0.85, 0.81, 0.078, (8.8, 9.6, 11.4)),
        (2.85, 0.18, 0.06, 0.49, (2.7, 3.4, 4.6)),
        (1.2, 1.34, 1.02, 0.15, (2.9, 3.25, 3.33)),
    ]
    path = ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()) + "Studio.hdr"
    w, h = 1024, 512
    with open(path, "wb") as f:
        f.write(b"#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y 512 +X 1024\n")
        for y in range(h):
            row = b"".join(radiance(math.tau*x/w, math.pi*(0.5-y/h)) for x in range(w))
            f.write(struct.pack(">BBH", 2, 2, w))
            for i in range(4):
                data = row[i::4]
                for j in range(0, w, 128):
                    f.write(bytes([128]) + data[j:j+128])
    task = ue.AssetImportTask()
    task.set_editor_property("filename",path)
    task.set_editor_property("destination_path",directory)
    task.set_editor_property("automated",True)
    task.set_editor_property("save",True)
    tools.import_asset_tasks([task])
    cube = assets.load_asset(directory + "/Studio")
    assert isinstance(cube, ue.TextureCube), str(cube)
    ue.log("PEARL imported " + cube.get_path_name())

material("M_Hardware")
material("M_Light", True)
studio()
ue.log("PEARL material build complete")
