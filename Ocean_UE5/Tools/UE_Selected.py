"""Run inside Unreal Editor with Python support. Does not change or save assets."""
import datetime
import json
from pathlib import Path
import unreal

def path_of(obj):
    return obj.get_path_name() if obj else None

def main():
    selected = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_selected_level_actors()
    if not selected:
        unreal.log_warning("Select one or more actors in the level first.")
        return
    result = {"scope": "selected editor actors only, StaticMeshComponent and subclasses", "actors": []}
    for actor in selected:
        entry = {"actor": path_of(actor), "components": []}
        result["actors"].append(entry)
        for comp in actor.get_components_by_class(unreal.StaticMeshComponent):
            item = {"component": path_of(comp)}
            entry["components"].append(item)
            try:
                item["type"] = comp.get_class().get_name()
                item["mesh"] = path_of(comp.get_editor_property("static_mesh"))
                item["materials_by_slot"] = [path_of(comp.get_material(i)) for i in range(comp.get_num_materials())]
                if isinstance(comp, unreal.InstancedStaticMeshComponent):
                    item["instance_count"] = comp.get_instance_count()
            except Exception as exc:
                item["error"] = str(exc)
    base = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir())) / "VisualPilot"
    base.mkdir(parents=True, exist_ok=True)
    output = base / ("selected_" + datetime.datetime.now().strftime("%Y%m%d_%H%M%S_%f") + ".json")
    with output.open("x", encoding="utf-8") as f:
        json.dump(result, f, ensure_ascii=False, indent=2)
    unreal.log("Selection exported to " + str(output))

if __name__ == "__main__":
    main()
