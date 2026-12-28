"""Build optional high-resolution Pearl static meshes in a new UE content folder."""
import json
import os
from pathlib import Path
import re

import unreal as ue


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def check_bounds(mesh, record):
    # Interchange maps glTF (X, Y, Z) metres to (X, Z, Y) centimetres.
    # Check the imported result before applying any Nanite quantization.
    box = mesh.get_bounding_box()
    for key in ("min", "max"):
        side = getattr(box, key)
        actual = [side.x, side.y, side.z]
        expected = [x - c for x, c in zip(record["boundsCm"][key], record["originCm"])]
        require(all(abs(a - b) < .02 for a, b in zip(actual, expected)),
                f"{record['file']} {key} mismatch in cm: {actual} vs {expected}")


def main():
    source = Path(os.environ["PEARL_NANITE"]).resolve(strict=True)
    manifest = json.loads(source.read_text(encoding="utf-8"))
    require(manifest["version"] == 1 and manifest["meshes"], "Invalid assembly manifest")
    folder = manifest["folder"]
    require(re.fullmatch("[A-Za-z0-9_]{1,60}", folder), "Invalid destination")
    destination = "/Game/PearlNanite/" + folder
    assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    tools = ue.AssetToolsHelpers.get_asset_tools()
    report = source.with_name("imported.json")
    require(not report.exists() and not assets.does_directory_exist(destination),
            f"Use a fresh export folder to avoid replacing assets at {destination}")
    results = []
    for record in manifest["meshes"]:
        filename = record["file"]
        require(re.fullmatch(r"SM_Pearl_[a-zA-Z0-9_]+\.glb", filename), "Invalid mesh filename")
        path = (source.parent / filename).resolve(strict=True)
        require(path.parent == source.parent, "Mesh outside the source directory")
        task = ue.AssetImportTask()
        for key, value in dict(filename=str(path), destination_path=destination,
                               automated=True, replace_existing=False, save=True).items():
            task.set_editor_property(key, value)
        tools.import_asset_tasks([task])
        meshes = [obj for obj in task.get_objects() if isinstance(obj, ue.StaticMesh)]
        require(len(meshes) == 1, f"Expected one static mesh in {filename}, got {len(meshes)}")
        mesh = meshes[0]
        check_bounds(mesh, record)
        # The Python commandlet creates editor subsystems before the static
        # mesh editor module loads. Use the reflected mesh property instead.
        # Work on a copy so the final set sends one property-change event.
        settings = mesh.get_editor_property("nanite_settings").copy()
        # UE position precision is in powers of two per centimetre. Preserve
        # small chamfers without reducing source triangles on import. Retain
        # the full fallback mesh for hero shots and ray-traced reflections.
        for key, value in dict(enabled=True, explicit_tangents=True, position_precision=10, normal_precision=12,
                               fallback_target=ue.NaniteFallbackTarget.PERCENT_TRIANGLES,
                               fallback_percent_triangles=1., fallback_relative_error=0.,
                               keep_percent_triangles=1., trim_relative_error=0.).items():
            settings.set_editor_property(key, value)
        mesh.set_editor_property("nanite_settings", settings)
        attrs = {"OriginCm": record["originCm"], "Ranges": len(record["ranges"]),
                 "Source": filename, "Group": record.get("group", manifest["id"])}
        if len(record["ranges"]) == 1:
            r = record["ranges"][0]
            attrs.update(Name=r["source"]["name"], Section=r["sectionIndex"], ExplodeCm=r["explodeCm"])
        for key, value in attrs.items():
            assets.set_metadata_tag(mesh, "Pearl" + key, value if isinstance(value, str) else json.dumps(value))
        require(assets.save_loaded_asset(mesh, False), f"Save failed for {filename}")
        require(mesh.get_editor_property("nanite_settings").get_editor_property("enabled"),
                f"Nanite not enabled for {filename}")
        results.append(dict(file=filename, asset=mesh.get_path_name(),
                            sourceTriangles=record["triangles"], enabled=True))
        ue.log(f"PEARL NANITE {filename} -> {mesh.get_path_name()} ({record['triangles']} input triangles)")
    with report.open("x", encoding="utf-8") as output:
        json.dump(results, output, indent=2)
    ue.log(f"PEARL NANITE complete: {len(results)} mesh assets under {destination}")


main()
