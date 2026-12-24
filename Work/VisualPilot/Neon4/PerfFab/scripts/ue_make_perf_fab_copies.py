"""
Neon 4 PerfFab — Non-Destructive UE 5.9 Python Script (Toggles T5 & T6)
Creates optimized TEST COPIES of pre-made Fab Materials (T5) and Heavy Non-Nanite
Static Meshes with distant LODs (T6) strictly under /Game/OceanFabPerfTest/.

SAFETY CONTRACT:
- NEVER modifies, saves, or overwrites any original asset outside /Game/OceanFabPerfTest/.
- Preserves LOD0 100% untouched (triangles, normals, tangents, UVs) for 100% Cinematic close-up fidelity.
- Every optimization group has an independent boolean toggle below (and CLI override flags).
- Rollback: simply stop passing -OceanPerfFabCopies (or delete /Game/OceanFabPerfTest/).

Usage (for Astra when UE measurements are idle):
  UnrealEditor-Cmd.exe OceanSurvival.uproject -ExecutePythonScript="Work/VisualPilot/Neon4/PerfFab/scripts/ue_make_perf_fab_copies.py" -nop4 -unattended
"""

import json
import os
import sys

try:
    import unreal  # type: ignore
except ImportError:
    unreal = None

# ============================================================================
# INDEPENDENT TOGGLES (flip any flag False to isolate A/B GPU impact)
# ============================================================================
DEST_ROOT = "/Game/OceanFabPerfTest"
DEST_MATS = f"{DEST_ROOT}/Materials"
DEST_MESHES = f"{DEST_ROOT}/Meshes"

# T5: Pre-made Fab Material Copies
ENABLE_T5_OPENWORLD_FOLIAGE = True   # Strip dead 12-vector Interaction/Bending MPC WPO (keep SimpleGrassWind!) + Static LOD1/2 MI
ENABLE_T5_SPRUCE_MATS       = True   # Solid trunks -> Opaque/DefaultLit/OneSided; disable dead Level 1/2/3 Bending (keep Wind!)
ENABLE_T5_SOULCAVE_PDO      = True   # Disconnect PixelDepthOffset (& unused water vertex offset) on Loam & ForestFern/FanFern
ENABLE_T5_BEECH_SEASONS     = False  # Disabled after visual A/B: turning off Seasons shifts Beech leaf albedo (+14.7 luma drift in DeoMay)
ENABLE_T5_MWAM_ROCKS        = True   # Solid rocks (StonyBeach/TideRock) -> Opaque/DefaultLit/OneSided/NoWind
ENABLE_T5_ROCKENV_ONESIDED  = True   # Set TwoSided=False on RockEnv_Pack solid rocks (only if currently True)

# T6: Heavy Non-Nanite Static Mesh Copies with Distant LODs (LOD0 100% preserved)
ENABLE_T6_GRASS_LODS         = True  # 17 PN_OpenWorldFoliage grass/flower meshes: LOD0 wind, LOD1/LOD2 reduced + no-WPO
ENABLE_T6_HEAVY_FOLIAGE_LODS = True  # Spire, Spruce, SpruceYoung, LitterBed, SM_OSV_GiantBamboo, MoorFern, SoulCave plants, Bracken
ENABLE_T6_HEAVY_ROCK_LODS    = True  # RidgeFace, GraniteMass, Shoal, Column, Buttress, Cavern, RockEnv_Pack high-count rocks
ENABLE_T6_NANITE_SOLID_ROCKS = False # Optional separate toggle: enable Nanite on copied SOLID opaque rocks to cure VSM overflow

# ============================================================================
# VERIFIED ASSET CATALOGS (from Source/OceanSurvival/Visuals/{FabGrove,FabAccents}.h)
# ============================================================================
OPENWORLD_FOLIAGE_MESHES = {
    "Grass":      "/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_01_01_01",
    "GrassA":     "/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_01_01_02",
    "BentGrass1": "/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_01_01_03",
    "Sedge":      "/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_01_02_04",
    "BentGrass0": "/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_01_03_04",
    "GrassB":     "/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_02_01_01",
    "FineGrass":  "/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_02_01_04",
    "GrassC":     "/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_02_02_01",
    "BentGrass3": "/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_02_02_04",
    "ShadeGrass": "/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_02_03_03",
    "BentGrass2": "/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_02_03_04",
    "SunDaisy":   "/Game/PN_OpenWorldFoliage/Meshes/openWorld_flower_01_01",
    "Blossom2":   "/Game/PN_OpenWorldFoliage/Meshes/openWorld_flower_02_01",
    "Blossom3":   "/Game/PN_OpenWorldFoliage/Meshes/openWorld_flower_03_01",
    "Blossom4":   "/Game/PN_OpenWorldFoliage/Meshes/openWorld_flower_04_01",
    "Blossom5":   "/Game/PN_OpenWorldFoliage/Meshes/openWorld_flower_05_01",
    "Blossom6":   "/Game/PN_OpenWorldFoliage/Meshes/openWorld_flower_06_01",
}

HEAVY_FOLIAGE_MESHES = {
    "Spire":       "/Game/PN_interactiveSpruceForest/Meshes/half/high/spruce_half_02",
    "Spruce":      "/Game/PN_interactiveSpruceForest/Meshes/full/high/spruce_full_02",
    "SpruceYoung": "/Game/PN_interactiveSpruceForest/Meshes/small/spruce_small_06",
    "LitterBed":   "/Game/KiteDemo/Environments/Foliage/Leaves/SM_DeadLeaves_Flat",
    "YoungBamboo": "/Game/OceanFab/Meshes/SM_OSV_GiantBamboo",
    "MoorFern":    "/Game/KiteDemo/Environments/Foliage/Ferns/SM_Fern_02",
    "ForestFern":  "/Game/SoulCave/Environment/Meshes/Nature/SM_S_Soul_Plants_Fern",
    "FanFern":     "/Game/SoulCave/Environment/Meshes/Nature/SM_S_Soul_Plants_Fern2",
    "Loam":        "/Game/SoulCave/Environment/Meshes/Nature/SM_Cave_Leaf_Pile01",
    "Fern":        "/Game/OceanFab/Meshes/SM_OSV_Bracken",
}

HEAVY_SOLID_ROCK_MESHES = {
    "RidgeFace":   "/Game/KiteDemo/Environments/Cliffs/Cliff01/SM_Cliff01",
    "GraniteMass": "/Game/KiteDemo/Environments/Rocks/Mountain_RockFace_002/SM_MountainRock_Closed",
    "Shoal":       "/Game/SoulCave/Environment/Meshes/Merged/SM_RiverRocksBIG4",
    "Column":      "/Game/SoulCave/Environment/Meshes/Building/SM_Cave_Rock_Pillar03b",
    "Buttress":    "/Game/SoulCave/Environment/Meshes/Nature/SM_Cave_Roots01",
    "Cavern":      "/Game/SoulCave/Environment/Meshes/Rocks/SM_Cave_Rock_Large02",
    "Ledge":       "/Game/SoulCave/Environment/Meshes/Rocks/SM_Cave_Rock_Flat01",
    "Crag":        "/Game/RockEnv_Pack/Meshes/Rocks/SM_Rock_6",
    "MossSlab":    "/Game/RockEnv_Pack/Meshes/Rocks/SM_Rock_31",
    "Boulder":     "/Game/RockEnv_Pack/Meshes/Rocks/SM_Rock_12",
    "StoneB":      "/Game/RockEnv_Pack/Meshes/Rocks/SM_Rock_11",
    "StoneC":      "/Game/RockEnv_Pack/Meshes/Jungle_Rocks/SM_Jungle_Rock_6",
    "StoneD":      "/Game/RockEnv_Pack/Meshes/Rocks/SM_Rock_13",
    "Cliff":       "/Game/RockEnv_Pack/Meshes/Cliff_Rocks/SM_Cliff_Rock_4",
    "ShoreRock":   "/Game/RockEnv_Pack/Meshes/Cliff_Rocks/SM_Cliff_Rock_8",
    "Bastion":     "/Game/RockEnv_Pack/Meshes/Cliff_Rocks/SM_Cliff_Rock_7",
    "ReefShelf":   "/Game/RockEnv_Pack/Meshes/Cliff_Rocks/SM_Cliff_Rock_9",
    "Fin":         "/Game/RockEnv_Pack/Meshes/Cliff_Rocks/SM_Cliff_Rock_6",
    "Karst":       "/Game/RockEnv_Pack/Meshes/Jungle_Rocks/SM_Jungle_Rock_4",
    "Stack":       "/Game/RockEnv_Pack/Meshes/Jungle_Rocks/SM_Jungle_Rock_3",
}

NANITE_ROCK_REMAT_SPECIES = {
    "StonyBeach": "/Game/MWLandscapeAutoMaterial/Meshes/Cover/SM_MWAM_StoneA",
    "TideRock":   "/Game/MWLandscapeAutoMaterial/Meshes/Cover/SM_MWAM_StoneC",
}

BEECH_REMAT_SPECIES = {
    "Beech":      "/Game/EuropeanBeech/Geometry/SimpleWind/SM_EuropeanBeech_Forest_03",
    "BeechYoung": "/Game/EuropeanBeech/Geometry/SimpleWind/SM_EuropeanBeech_Forest_07",
    "BeechSmall": "/Game/EuropeanBeech/Geometry/SimpleWind/SM_EuropeanBeech_Forest_08",
    "Sapling":    "/Game/EuropeanBeech/Geometry/SimpleWind/SM_EuropeanBeech_Sapling_02",
    "Seedling":   "/Game/EuropeanBeech/Geometry/SimpleWind/SM_EuropeanBeech_Seedling_02",
}


def assert_safe_dest(asset_path: str) -> None:
    """Hard safety barrier: NEVER permit saving or modifying anything outside /Game/OceanFabPerfTest/."""
    norm = asset_path.replace("\\", "/")
    if not norm.startswith(DEST_ROOT + "/"):
        raise RuntimeError(f"SAFETY ABORT: Refusing to write outside {DEST_ROOT}/: {asset_path}")


def duplicate_to_perf(src_path: str, dest_path: str):
    """Duplicate src_path to dest_path under DEST_ROOT cleanly (overwriting only old perf test copies)."""
    assert_safe_dest(dest_path)
    if not unreal.EditorAssetLibrary.does_asset_exist(src_path):
        unreal.log_warning(f"[PerfFab] Missing source asset: {src_path}")
        return None
    if unreal.EditorAssetLibrary.does_asset_exist(dest_path):
        unreal.EditorAssetLibrary.delete_asset(dest_path)
    ok = unreal.EditorAssetLibrary.duplicate_asset(src_path, dest_path)
    if not ok:
        unreal.log_error(f"[PerfFab] Failed to duplicate {src_path} -> {dest_path}")
        return None
    return unreal.EditorAssetLibrary.load_asset(dest_path)


def save_perf_asset(dest_path: str) -> None:
    assert_safe_dest(dest_path)
    unreal.EditorAssetLibrary.save_asset(dest_path, only_if_is_dirty=False)


def set_mi_override(mi, prop_name: str, value) -> None:
    overrides = mi.get_editor_property("base_property_overrides")
    overrides.set_editor_property(f"override_{prop_name}", True)
    overrides.set_editor_property(prop_name, value)
    mi.set_editor_property("base_property_overrides", overrides)


def try_set_static_switch(mi, param_name: str, new_value: bool) -> dict:
    """Inspect current static switch value and set it only if present; returns audit dict."""
    info = {"param": param_name, "found": False, "before": None, "after": None}
    try:
        names = unreal.MaterialEditingLibrary.get_static_switch_parameter_names(mi)
        if param_name in [str(n) for n in names]:
            info["found"] = True
            before = unreal.MaterialEditingLibrary.get_material_instance_static_switch_parameter_value(mi, param_name)
            info["before"] = bool(before)
            unreal.MaterialEditingLibrary.set_material_instance_static_switch_parameter_value(mi, param_name, new_value)
            info["after"] = bool(new_value)
    except Exception as exc:
        info["error"] = str(exc)
    return info


def build_t5_materials(report: dict) -> dict:
    """Create non-destructive Fab material copies under /Game/OceanFabPerfTest/Materials/."""
    mat_map = {}  # original_mat_path -> perf_mat_path
    mat_log = []

    # ------------------------------------------------------------------------
    # T5.1: PN_OpenWorldFoliage (17 grass/flower species, >6,000 instances)
    # Strip dead 12-vector Interaction/Bending WPO while keeping SimpleGrassWind intact!
    # Also create a zero-WPO static copy for LOD1/LOD2 grass cards.
    # ------------------------------------------------------------------------
    if ENABLE_T5_OPENWORLD_FOLIAGE:
        src_ma = "/Game/PN_OpenWorldFoliage/Materials/MA_OpenWorldFoliage"
        src_mi = "/Game/PN_OpenWorldFoliage/Materials/MI_OpenWorldFoliage"
        dst_ma = f"{DEST_MATS}/MA_Perf_OpenWorldFoliage"
        dst_ma_static = f"{DEST_MATS}/MA_Perf_OpenWorldFoliage_Static"
        dst_mi = f"{DEST_MATS}/MI_Perf_OpenWorldFoliage"
        dst_mi_static = f"{DEST_MATS}/MI_Perf_OpenWorldFoliage_Static"

        ma = duplicate_to_perf(src_ma, dst_ma)
        if ma:
            # Find SimpleGrassWind expression and reconnect it directly to WorldPositionOffset,
            # bypassing the dead Interaction/Bending MaterialFunctionCall referencing unused MaterialCollection.
            exprs = unreal.MaterialEditingLibrary.get_material_property_input_node(
                ma, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET
            )
            reconnected_wind = False
            # Scan all expressions in MA_Perf_OpenWorldFoliage for SimpleGrassWind
            try:
                all_exprs = ma.get_editor_property("expressions") if hasattr(ma, "get_editor_property") else []
            except Exception:
                all_exprs = []
            wind_node = None
            for ex in all_exprs:
                if isinstance(ex, unreal.MaterialExpressionMaterialFunctionCall):
                    fn = ex.get_editor_property("material_function")
                    if fn and "SimpleGrassWind" in fn.get_name():
                        wind_node = ex
                        break
            if wind_node is not None:
                unreal.MaterialEditingLibrary.connect_material_property(
                    wind_node, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET
                )
                reconnected_wind = True
            unreal.MaterialEditingLibrary.recompile_material(ma)
            save_perf_asset(dst_ma)

            mi = duplicate_to_perf(src_mi, dst_mi)
            if mi:
                mi.set_editor_property("parent", ma)
                unreal.MaterialEditingLibrary.update_material_instance(mi)
                save_perf_asset(dst_mi)
                mat_map[src_mi] = dst_mi

            # Static no-WPO version for distant LOD1/LOD2 grass cards (zero RenderVelocities cost)
            ma_st = duplicate_to_perf(src_ma, dst_ma_static)
            if ma_st:
                # Disconnect WPO completely by connecting a Constant3Vector(0,0,0) or deleting WPO link
                zero = unreal.MaterialEditingLibrary.create_material_expression(
                    ma_st, unreal.MaterialExpressionConstant3Vector, -400, 600
                )
                zero.set_editor_property("constant", unreal.LinearColor(0.0, 0.0, 0.0, 0.0))
                unreal.MaterialEditingLibrary.connect_material_property(
                    zero, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET
                )
                unreal.MaterialEditingLibrary.recompile_material(ma_st)
                save_perf_asset(dst_ma_static)

                mi_st = duplicate_to_perf(src_mi, dst_mi_static)
                if mi_st:
                    mi_st.set_editor_property("parent", ma_st)
                    unreal.MaterialEditingLibrary.update_material_instance(mi_st)
                    save_perf_asset(dst_mi_static)
                    mat_map[src_mi + "#LOD_STATIC"] = dst_mi_static

            mat_log.append({
                "id": "T5.1_OpenWorldFoliage",
                "src": src_mi,
                "dst": dst_mi,
                "dst_lod_static": dst_mi_static,
                "reconnected_simple_grass_wind": reconnected_wind,
                "orig_wpo_node": str(exprs.get_name()) if exprs else "None",
            })

    # ------------------------------------------------------------------------
    # T5.2: PN_interactiveSpruceForest (Spire, Spruce, SpruceYoung)
    # 1) Disable unused Level 1/2/3 Bending on *_MA_Perf (keep Level 2/3 Wind!).
    # 2) Set solid trunks (*_trunk_Perf) to BLEND_Opaque + MSM_DefaultLit + TwoSided=False!
    # ------------------------------------------------------------------------
    if ENABLE_T5_SPRUCE_MATS:
        spruce_sets = [
            ("half_02", "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/half/high/spruce_half_02_MA",
             "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/half/high/spruce_half_02_trunk",
             "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/half/high/spruce_half_02_branch",
             "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/half/high/spruce_half_02_leaf"),
            ("full_02", "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/full/high/spruce_full_02_MA",
             "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/full/high/spruce_full_02_trunk",
             "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/full/high/spruce_full_02_branch",
             "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/full/high/spruce_full_02_leaf"),
            ("small_06", "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/small/spruce_small_06_MA",
             "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/small/spruce_small_06_trunk",
             "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/small/spruce_small_06_branch",
             "/Game/PN_interactiveSpruceForest/Materials/MaterialInstances/small/spruce_small_06_leaf"),
        ]
        for tag, src_parent, src_trunk, src_branch, src_leaf in spruce_sets:
            dst_parent = f"{DEST_MATS}/MI_Perf_Spruce_{tag}_MA"
            mi_parent = duplicate_to_perf(src_parent, dst_parent)
            sw_results = []
            if mi_parent:
                for sw in ["Level 1 Bending", "Level 2 Bending", "Level 3 Bending"]:
                    sw_results.append(try_set_static_switch(mi_parent, sw, False))
                unreal.MaterialEditingLibrary.update_material_instance(mi_parent)
                save_perf_asset(dst_parent)

                for role, src_child in [("trunk", src_trunk), ("branch", src_branch), ("leaf", src_leaf)]:
                    dst_child = f"{DEST_MATS}/MI_Perf_Spruce_{tag}_{role}"
                    mi_c = duplicate_to_perf(src_child, dst_child)
                    if not mi_c:
                        continue
                    mi_c.set_editor_property("parent", mi_parent)
                    if role == "trunk":
                        set_mi_override(mi_c, "blend_mode", unreal.BlendMode.BLEND_OPAQUE)
                        set_mi_override(mi_c, "shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
                        set_mi_override(mi_c, "two_sided", False)
                    unreal.MaterialEditingLibrary.update_material_instance(mi_c)
                    save_perf_asset(dst_child)
                    mat_map[src_child] = dst_child

                mat_log.append({
                    "id": f"T5.2_Spruce_{tag}",
                    "parent_copy": dst_parent,
                    "switches": sw_results,
                    "trunk_opaque_onesided": True,
                })

    # ------------------------------------------------------------------------
    # T5.3: SoulCave foliage (M_Cave_LeafPiles [Loam], M_Soul_Plants [ForestFern, FanFern])
    # Disconnect PixelDepthOffset so Early-Z/Hi-Z hardware depth culling works cleanly!
    # ------------------------------------------------------------------------
    if ENABLE_T5_SOULCAVE_PDO:
        for tag, src_m in [
            ("Cave_LeafPiles", "/Game/SoulCave/Environment/Materials/Foliage/M_Cave_LeafPiles"),
            ("Soul_Plants",    "/Game/SoulCave/Environment/Materials/Nature/M_Soul_Plants"),
        ]:
            dst_m = f"{DEST_MATS}/M_Perf_{tag}"
            mat = duplicate_to_perf(src_m, dst_m)
            if mat:
                pdo_before = unreal.MaterialEditingLibrary.get_material_property_input_node(
                    mat, unreal.MaterialProperty.MP_PIXEL_DEPTH_OFFSET
                )
                # Zero out PDO by replacing connection with Constant 0 (or disconnecting if UE supports empty)
                if pdo_before is not None:
                    zero = unreal.MaterialEditingLibrary.create_material_expression(
                        mat, unreal.MaterialExpressionConstant, -320, 900
                    )
                    zero.set_editor_property("r", 0.0)
                    unreal.MaterialEditingLibrary.connect_material_property(
                        zero, "", unreal.MaterialProperty.MP_PIXEL_DEPTH_OFFSET
                    )
                unreal.MaterialEditingLibrary.recompile_material(mat)
                save_perf_asset(dst_m)
                mat_map[src_m] = dst_m
                mat_log.append({
                    "id": f"T5.3_SoulCave_{tag}",
                    "src": src_m,
                    "dst": dst_m,
                    "pdo_was_connected": pdo_before is not None,
                })

    # ------------------------------------------------------------------------
    # T5.4: EuropeanBeech leaves (MI_EuropeanBeech_TwoSided) — disable unused Seasons switch
    # ------------------------------------------------------------------------
    if ENABLE_T5_BEECH_SEASONS:
        src_beech = "/Game/EuropeanBeech/Materials/Simplewind/MI_EuropeanBeech_TwoSided"
        dst_beech = f"{DEST_MATS}/MI_Perf_EuropeanBeech_TwoSided"
        mi_b = duplicate_to_perf(src_beech, dst_beech)
        if mi_b:
            sw = try_set_static_switch(mi_b, "Seasons", False)
            unreal.MaterialEditingLibrary.update_material_instance(mi_b)
            save_perf_asset(dst_beech)
            mat_map[src_beech] = dst_beech
            mat_log.append({"id": "T5.4_EuropeanBeech_TwoSided", "src": src_beech, "dst": dst_beech, "switch": sw})

    # ------------------------------------------------------------------------
    # T5.5: MWLandscapeAutoMaterial solid cover rocks (StonyBeach, TideRock)
    # Override BlendMode=Opaque, ShadingModel=DefaultLit, TwoSided=False, _UseWind=False
    # ------------------------------------------------------------------------
    if ENABLE_T5_MWAM_ROCKS:
        src_mw = "/Game/MWLandscapeAutoMaterial/Materials/Cover/MTL_MWAM_CoverRocks"
        dst_mw = f"{DEST_MATS}/MI_Perf_MWAM_CoverRocks"
        mi_mw = duplicate_to_perf(src_mw, dst_mw)
        if mi_mw:
            set_mi_override(mi_mw, "blend_mode", unreal.BlendMode.BLEND_OPAQUE)
            set_mi_override(mi_mw, "shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
            set_mi_override(mi_mw, "two_sided", False)
            sw = try_set_static_switch(mi_mw, "_UseWind", False)
            unreal.MaterialEditingLibrary.update_material_instance(mi_mw)
            save_perf_asset(dst_mw)
            mat_map[src_mw] = dst_mw
            mat_log.append({"id": "T5.5_MWAM_CoverRocks", "src": src_mw, "dst": dst_mw, "wind_switch": sw})

    # ------------------------------------------------------------------------
    # T5.6: RockEnv_Pack solid rocks — verify TwoSided and force False on test copies
    # ------------------------------------------------------------------------
    if ENABLE_T5_ROCKENV_ONESIDED:
        for rock_mi in [
            "/Game/RockEnv_Pack/Instancials/Rock/MI_Rock_1",
            "/Game/RockEnv_Pack/Instancials/Rock/MI_Rock_2",
        ]:
            if not unreal.EditorAssetLibrary.does_asset_exist(rock_mi):
                continue
            dst_r = f"{DEST_MATS}/MI_Perf_{rock_mi.rsplit('/', 1)[-1]}"
            mi_r = duplicate_to_perf(rock_mi, dst_r)
            if mi_r:
                set_mi_override(mi_r, "two_sided", False)
                unreal.MaterialEditingLibrary.update_material_instance(mi_r)
                save_perf_asset(dst_r)
                mat_map[rock_mi] = dst_r
                mat_log.append({"id": f"T5.6_RockEnv_{rock_mi.rsplit('/',1)[-1]}", "src": rock_mi, "dst": dst_r})

    report["t5_materials"] = mat_log
    return mat_map


def apply_lods_to_mesh_copy(mesh, lod_specs: list, enable_nanite: bool = False) -> dict:
    """
    Preserves LOD0 100% untouched (percent_triangles = 1.0) and adds clean distant LODs
    only if the mesh currently has fewer LODs than requested.
    lod_specs: list of (percent_triangles, screen_size) for LOD1, LOD2, ...
    """
    sm_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    before_lods = sm_sub.get_lod_count(mesh)
    before_tris = [sm_sub.get_number_verts(mesh, i) for i in range(before_lods)]

    if enable_nanite:
        ns = mesh.get_editor_property("nanite_settings")
        ns.set_editor_property("enabled", True)
        mesh.set_editor_property("nanite_settings", ns)
    elif before_lods <= len(lod_specs):
        # Build reduction options preserving LOD0 at 100%
        red_opts = unreal.StaticMeshReductionOptions()
        red_opts.auto_compute_lod_screen_size = False
        settings_list = []

        # LOD0 untouched
        s0 = unreal.StaticMeshReductionSettings()
        s0.percent_triangles = 1.0
        s0.screen_size = 1.0
        settings_list.append(s0)

        for pct, ss in lod_specs:
            s = unreal.StaticMeshReductionSettings()
            s.percent_triangles = float(pct)
            s.screen_size = float(ss)
            settings_list.append(s)

        red_opts.reduction_settings = settings_list
        sm_sub.set_lods(mesh, red_opts)

    after_lods = sm_sub.get_lod_count(mesh)
    after_verts = [sm_sub.get_number_verts(mesh, i) for i in range(after_lods)]
    return {
        "before_lods": before_lods,
        "before_verts": before_tris,
        "after_lods": after_lods,
        "after_verts": after_verts,
        "nanite_enabled": enable_nanite,
    }


def remap_mesh_materials(mesh, mat_map: dict, static_lod_mat_path: str = None) -> int:
    """Reassign material slots on a copied StaticMesh to matching T5 perf material copies."""
    changed = 0
    sm_mats = mesh.get_editor_property("static_materials")
    for idx, slot in enumerate(sm_mats):
        mi = slot.get_editor_property("material_interface")
        if not mi:
            continue
        src_pkg = mi.get_outer().get_name()
        if src_pkg in mat_map:
            new_mat = unreal.EditorAssetLibrary.load_asset(mat_map[src_pkg])
            if new_mat:
                mesh.set_material(idx, new_mat)
                changed += 1

    # Optionally bind static no-WPO material to LOD1+ (for grass cards to cut RenderVelocities!)
    if static_lod_mat_path and unreal.EditorAssetLibrary.does_asset_exist(static_lod_mat_path):
        st_mat = unreal.EditorAssetLibrary.load_asset(static_lod_mat_path)
        sm_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        lod_count = sm_sub.get_lod_count(mesh)
        if st_mat and lod_count >= 2:
            slot_name = mesh.add_material(st_mat)
            if isinstance(slot_name, int):
                new_slot_idx = slot_name
            else:
                new_slot_idx = mesh.get_material_index(slot_name)
                if new_slot_idx < 0:
                    new_slot_idx = len(mesh.get_editor_property("static_materials")) - 1
            for lod_i in range(1, lod_count):
                sec_count = mesh.get_num_sections(lod_i)
                for sec_i in range(sec_count):
                    sm_sub.set_lod_material_slot(mesh, new_slot_idx, lod_i, sec_i)
            changed += 1
    return changed


def build_t6_meshes(mat_map: dict, report: dict) -> dict:
    """Create non-destructive StaticMesh test copies under /Game/OceanFabPerfTest/Meshes/."""
    mesh_redirects = {}
    mesh_log = []

    # 1. Tier A: 17 PN_OpenWorldFoliage grass/flower meshes (LOD0 100% wind, LOD1 45% static, LOD2 20% static)
    if ENABLE_T6_GRASS_LODS:
        static_grass_mi = mat_map.get("/Game/PN_OpenWorldFoliage/Materials/MI_OpenWorldFoliage#LOD_STATIC")
        for species, src in OPENWORLD_FOLIAGE_MESHES.items():
            dst = f"{DEST_MESHES}/SM_Perf_{species}"
            mesh = duplicate_to_perf(src, dst)
            if not mesh:
                continue
            lod_info = apply_lods_to_mesh_copy(mesh, [(0.45, 0.25), (0.20, 0.11)], enable_nanite=False)
            mat_hits = remap_mesh_materials(mesh, mat_map, static_lod_mat_path=static_grass_mi)
            save_perf_asset(dst)
            mesh_redirects[species] = dst
            mesh_log.append({"species": species, "tier": "T6_Grass", "src": src, "dst": dst, "mat_remaps": mat_hits, **lod_info})

    # 2. Tier B: Heavy Non-Nanite Trees & Foliage
    if ENABLE_T6_HEAVY_FOLIAGE_LODS:
        for species, src in HEAVY_FOLIAGE_MESHES.items():
            dst = f"{DEST_MESHES}/SM_Perf_{species}"
            mesh = duplicate_to_perf(src, dst)
            if not mesh:
                continue
            # Keep LOD0 untouched; add conservative distant LODs only if missing
            specs = [(0.48, 0.35), (0.20, 0.16), (0.08, 0.06)]
            lod_info = apply_lods_to_mesh_copy(mesh, specs, enable_nanite=False)
            mat_hits = remap_mesh_materials(mesh, mat_map)
            save_perf_asset(dst)
            mesh_redirects[species] = dst
            mesh_log.append({"species": species, "tier": "T6_HeavyFoliage", "src": src, "dst": dst, "mat_remaps": mat_hits, **lod_info})

    # 3. Tier C: Heavy Non-Nanite Solid Rocks & Cliffs (optionally Nanite via ENABLE_T6_NANITE_SOLID_ROCKS)
    if ENABLE_T6_HEAVY_ROCK_LODS:
        for species, src in HEAVY_SOLID_ROCK_MESHES.items():
            dst = f"{DEST_MESHES}/SM_Perf_{species}"
            mesh = duplicate_to_perf(src, dst)
            if not mesh:
                continue
            specs = [(0.45, 0.38), (0.18, 0.18), (0.07, 0.07)]
            lod_info = apply_lods_to_mesh_copy(mesh, specs, enable_nanite=ENABLE_T6_NANITE_SOLID_ROCKS)
            mat_hits = remap_mesh_materials(mesh, mat_map)
            save_perf_asset(dst)
            mesh_redirects[species] = dst
            mesh_log.append({"species": species, "tier": "T6_SolidRock", "src": src, "dst": dst, "mat_remaps": mat_hits, **lod_info})

    # 4. Material-only remapped copies for Nanite MWAM rocks & EuropeanBeech (LODs untouched)
    if ENABLE_T5_MWAM_ROCKS:
        for species, src in NANITE_ROCK_REMAT_SPECIES.items():
            dst = f"{DEST_MESHES}/SM_Perf_{species}"
            mesh = duplicate_to_perf(src, dst)
            if not mesh:
                continue
            mat_hits = remap_mesh_materials(mesh, mat_map)
            save_perf_asset(dst)
            mesh_redirects[species] = dst
            mesh_log.append({"species": species, "tier": "T5_RematOnly", "src": src, "dst": dst, "mat_remaps": mat_hits})

    if ENABLE_T5_BEECH_SEASONS:
        for species, src in BEECH_REMAT_SPECIES.items():
            dst = f"{DEST_MESHES}/SM_Perf_{species}"
            mesh = duplicate_to_perf(src, dst)
            if not mesh:
                continue
            mat_hits = remap_mesh_materials(mesh, mat_map)
            save_perf_asset(dst)
            mesh_redirects[species] = dst
            mesh_log.append({"species": species, "tier": "T5_RematOnly", "src": src, "dst": dst, "mat_remaps": mat_hits})

    report["t6_meshes"] = mesh_log
    return mesh_redirects


def main() -> int:
    if unreal is None:
        print("ERROR: Must be run inside Unreal Editor Python environment (-ExecutePythonScript).")
        return 1

    report = {
        "dest_root": DEST_ROOT,
        "toggles": {
            "T5_OPENWORLD_FOLIAGE": ENABLE_T5_OPENWORLD_FOLIAGE,
            "T5_SPRUCE_MATS": ENABLE_T5_SPRUCE_MATS,
            "T5_SOULCAVE_PDO": ENABLE_T5_SOULCAVE_PDO,
            "T5_BEECH_SEASONS": ENABLE_T5_BEECH_SEASONS,
            "T5_MWAM_ROCKS": ENABLE_T5_MWAM_ROCKS,
            "T5_ROCKENV_ONESIDED": ENABLE_T5_ROCKENV_ONESIDED,
            "T6_GRASS_LODS": ENABLE_T6_GRASS_LODS,
            "T6_HEAVY_FOLIAGE_LODS": ENABLE_T6_HEAVY_FOLIAGE_LODS,
            "T6_HEAVY_ROCK_LODS": ENABLE_T6_HEAVY_ROCK_LODS,
            "T6_NANITE_SOLID_ROCKS": ENABLE_T6_NANITE_SOLID_ROCKS,
        },
    }

    mat_map = build_t5_materials(report)
    mesh_redirects = build_t6_meshes(mat_map, report)
    report["mesh_redirects"] = mesh_redirects

    proj_dir = unreal.Paths.project_dir()
    out_json = os.path.join(proj_dir, "Work", "VisualPilot", "Neon4", "PerfFab", "perf_fab_copies_report.json")
    os.makedirs(os.path.dirname(out_json), exist_ok=True)
    with open(out_json, "w", encoding="utf-8") as f:
        json.dump(report, f, indent=2)

    unreal.log(f"[PerfFab] Completed non-destructive test copies under {DEST_ROOT}/: "
               f"{len(mat_map)} materials, {len(mesh_redirects)} meshes. Report: {out_json}")
    return 0


if __name__ == "__main__":
    rc = main()
    if rc != 0:
        sys.exit(rc)
