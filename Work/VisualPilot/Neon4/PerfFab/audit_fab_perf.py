"""Offline forensic profiler & asset auditor for OceanSurvival PerfFab (Neon 4).
Read-only against Saved/, Source/, and Content/. Never launches UE or edits game files.
"""
import csv
import glob
import os
import re
import statistics
import struct
from collections import defaultdict
from pathlib import Path

ROOT = Path(r"c:\Users\Admin\.gemini\antigravity\scratch\OceanSV")
OUT_DIR = ROOT / "Work" / "VisualPilot" / "Neon4" / "PerfFab"


def parse_fab_log(log_path: Path):
    text = log_path.read_text(encoding="utf-8", errors="replace")
    lines = text.splitlines()

    # 1. Extract frame ranges per OceanStills view & OceanProfile
    # Example: [2026.12.22-06.50.47:167][803]LogTemp: Display: OceanProfile MomDa1 13 2.7035 2.3389 37.9675
    view_frames = defaultdict(list)
    profile_rows = defaultdict(list)
    placed = []
    warnings = []
    vsm_msgs = []
    oceanfab_msgs = []

    frame_re = re.compile(r"^\[[^\]]+\]\[\s*(\d+)\](.*)$")
    prof_re = re.compile(r"OceanProfile\s+(\S+)\s+(\d+)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)")
    prep_re = re.compile(r"OceanStills preparing\s+(\S+)")

    cur_view = None
    for line in lines:
        m = frame_re.match(line)
        fnum = int(m.group(1)) if m else None
        body = m.group(2) if m else line

        pm = prep_re.search(body)
        if pm:
            cur_view = pm.group(1)

        op = prof_re.search(body)
        if op:
            vname = op.group(1)
            sample_i = int(op.group(2))
            gt, rt, gpu = float(op.group(3)), float(op.group(4)), float(op.group(5))
            profile_rows[vname].append((fnum, sample_i, gt, rt, gpu))
            if fnum is not None:
                view_frames[vname].append(fnum)

        if "Archipelago placed " in body:
            placed.append(body.strip())
        if "OceanFab:" in body:
            oceanfab_msgs.append(body.strip())
        if "VirtualShadowMap" in body or "VSM" in body or "overflow" in body.lower():
            vsm_msgs.append(f"[{fnum}] {body.strip()}")
        if ("Warning:" in body or "Error:" in body) and any(
            k in body for k in ("Ocean", "Material", "Shader", "Nanite", "Shadow", "Texture", "Fab", "Megaplant", "PN_", "Beech", "Kite", "Soul", "RockEnv", "MWAM")
        ):
            warnings.append(f"[{fnum}] {body.strip()}")

    return {
        "view_frames": dict(view_frames),
        "profile_rows": dict(profile_rows),
        "placed": placed,
        "oceanfab": oceanfab_msgs,
        "vsm": vsm_msgs,
        "warnings": warnings,
    }


def analyze_csv(csv_path: Path, view_frames: dict):
    with csv_path.open("r", encoding="utf-8", errors="replace") as f:
        reader = csv.reader(f)
        header = next(reader)
        rows = []
        for row in reader:
            if not row or row[0].startswith("["):
                continue
            rows.append(row)

    # Find indices for key GPU, RHI, Render, Nanite, Shadow, Memory columns
    col_idx = {name.strip(): i for i, name in enumerate(header)}

    # Note: CSV profiler starts at frame 0 relative to capture start; check frame offset via FrameTime/GPU matching
    # Let's see how many rows exist and what columns are GPU/*
    gpu_cols = [c for c in header if c.startswith("GPU/") or c in ("FrameTime", "RenderThreadTime", "GameThreadTime", "GPU", "GPUTime", "RHIThreadTime")]
    nanite_cols = [c for c in header if "Nanite" in c or "Shadow" in c or "VSM" in c or "Draw" in c or "Primitive" in c or "Triangle" in c or "VRAM" in c or "Memory" in c or "Texture" in c]

    def get_vals(row_indices, col_name):
        i = col_idx.get(col_name)
        if i is None:
            return []
        out = []
        for r_i in row_indices:
            if 0 <= r_i < len(rows) and i < len(rows[r_i]):
                try:
                    out.append(float(rows[r_i][i]))
                except ValueError:
                    pass
        return out

    # Align CSV row indices to engine frame numbers using total frames = 795 (ended at engine frame 795!)
    # From log: [795] Capture Stop requested, Frames: 795 -> CSV row k corresponds to engine frame k!
    summary = {}
    for vname, fnums in view_frames.items():
        valid_f = [fn for fn in fnums if 0 <= fn < len(rows)]
        if not valid_f:
            continue
        pass_medians = {}
        for c in gpu_cols:
            vals = get_vals(valid_f, c)
            if vals:
                med = statistics.median(vals)
                if med >= 0.05:
                    pass_medians[c] = round(med, 3)
        extra_medians = {}
        for c in nanite_cols:
            vals = get_vals(valid_f, c)
            if vals:
                med = statistics.median(vals)
                if abs(med) >= 0.01:
                    extra_medians[c] = round(med, 3)
        summary[vname] = {
            "frames": (min(valid_f), max(valid_f), len(valid_f)),
            "gpu_passes_sorted": sorted(pass_medians.items(), key=lambda kv: -kv[1]),
            "extra": extra_medians,
        }

    return header, len(rows), summary


def parse_uasset_strings(path: Path):
    """Extract ASCII/UTF-8 package & symbol strings from UE5 .uasset binary safely offline."""
    data = path.read_bytes()
    # Extract printable ASCII runs of length >= 4
    strings = re.findall(rb"[ -~]{4,}", data)
    decoded = [s.decode("ascii", errors="ignore") for s in strings]
    refs = sorted({s for s in decoded if s.startswith("/Game/") or s.startswith("/Engine/") or s.startswith("/ProceduralVegetation") or s.startswith("/Script/")})
    return len(data), decoded, refs


def audit_fab_catalog():
    """Parse FabGrove.h, FabAccents.h, ArchipelagoGrove.h and inspect every real .uasset on disk."""
    files = [
        ROOT / "Source/OceanSurvival/Visuals/FabGrove.h",
        ROOT / "Source/OceanSurvival/Visuals/FabAccents.h",
        ROOT / "Source/OceanSurvival/Visuals/ArchipelagoGrove.h",
    ]
    entries = []
    pat = re.compile(r'\{\s*"([^"]+)"\s*,\s*TEXT\(\s*"([^"]+)"\s*\)')
    for fp in files:
        kind = "SkeletalNanite" if fp.name == "ArchipelagoGrove.h" else "StaticMesh"
        txt = fp.read_text(encoding="utf-8", errors="replace")
        for m in pat.finditer(txt):
            entries.append((m.group(1), m.group(2), kind, fp.name))

    mesh_reports = []
    referenced_mats = defaultdict(set)

    for key, pkg, kind, src_file in entries:
        rel = pkg.replace("/Game/", "") + ".uasset"
        uasset = ROOT / "Content" / rel
        if not uasset.exists():
            mesh_reports.append((key, pkg, kind, 0, False, [], {}))
            continue
        size_b, decoded, refs = parse_uasset_strings(uasset)
        joined = set(decoded)
        mat_refs = [
            r for r in refs
            if r.startswith("/Game/") and r != pkg
            and any(tag in r for tag in ("/MI_", "/M_", "Material", "Mat_", "mat_", "Master", "Inst"))
        ]
        # Broader material ref detection: anything in refs that isn't a texture/skeleton/script
        all_game_refs = [r for r in refs if (r.startswith("/Game/") or r.startswith("/ProceduralVegetation")) and r != pkg]
        flags = {
            "has_NaniteResources": ("NaniteResources" in joined or "FMeshNaniteSettings" in joined or "bEnabled" in joined and "NaniteSettings" in joined),
            "has_NaniteString": any("Nanite" in s for s in decoded),
            "has_LODScreenSize": "ScreenSize" in joined,
            "has_PreserveArea": "PreserveArea" in joined,
            "num_LOD_markers": sum(1 for s in decoded if re.fullmatch(r"LOD\d+", s)),
            "lod_names": sorted({s for s in decoded if re.fullmatch(r"LOD\d+", s)}),
        }
        for r in all_game_refs:
            referenced_mats[r].add(key)
        mesh_reports.append((key, pkg, kind, size_b, True, all_game_refs, flags))

    # Inspect all referenced Material / MaterialInstance assets
    mat_audit = {}
    queue = list(referenced_mats.keys())
    visited = set()
    while queue:
        pkg = queue.pop(0)
        if pkg in visited or not pkg.startswith("/Game/"):
            continue
        visited.add(pkg)
        rel = pkg.replace("/Game/", "") + ".uasset"
        uasset = ROOT / "Content" / rel
        if not uasset.exists():
            continue
        size_b, decoded, refs = parse_uasset_strings(uasset)
        # Skip pure textures
        is_tex = any(s == "Texture2D" for s in decoded[:80]) and not any(s in ("Material", "MaterialInstanceConstant", "MaterialFunction") for s in decoded[:120])
        if is_tex:
            continue
        cls = "Unknown"
        for c in ("MaterialInstanceConstant", "MaterialFunction", "Material"):
            if c in decoded:
                cls = c
                break
        if cls == "Unknown":
            continue

        # Extract shader feature signatures
        features = sorted({
            feat for feat in (
                "BLEND_Masked", "BLEND_Translucent", "BLEND_Opaque",
                "MSM_TwoSidedFoliage", "MSM_Subsurface", "MSM_SubsurfaceProfile",
                "TwoSided", "WorldPositionOffset", "SimpleGrassWind", "PivotPainter",
                "PixelDepthOffset", "DitherTemporalAA", "SpeedTree", "DynamicWind",
                "SubsurfaceColor", "FuzzyShading", "PerInstanceFadeAmount",
                "PerInstanceRandom", "MaterialExpressionCustom", "RuntimeVirtualTexture",
                "bUseMaterialAttributes", "MaterialExpressionSceneDepth",
                "MaterialExpressionNoise", "MaterialExpressionTextureSample",
                "MaterialExpressionTextureSampleParameter2D", "MaterialExpressionMaterialFunctionCall",
                "OpacityMaskClipValue", "MaxWorldPositionOffsetDisplacement",
                "bCastRayTracedShadows", "DitherOpacityMask", "AllowNegativeEmissiveColor",
                "Foliage", "Wind", "Interactive", "Bending", "Player", "MPC_"
            )
            if any(feat in s for s in decoded)
        })
        # Count TextureSample nodes roughly & list texture refs
        tex_refs = sorted({r for r in refs if r.startswith("/Game/") and (
            "/T_" in r or "Texture" in r or "_D" in r or "_N" in r or "_R" in r or "_BC" in r or "_ORM" in r or "_A" in r or "_BaseColor" in r or "_Normal" in r or "_Opacity" in r or "_Roughness" in r
        )})
        parent_refs = sorted({r for r in refs if (r.startswith("/Game/") or r.startswith("/ProceduralVegetation") or r.startswith("/Engine/")) and r != pkg and r not in tex_refs})
        for pr in parent_refs:
            if pr.startswith("/Game/") and pr not in visited:
                queue.append(pr)

        mat_audit[pkg] = {
            "class": cls,
            "size_kb": round(size_b / 1024, 1),
            "used_by_species": sorted(referenced_mats.get(pkg, set())),
            "features": features,
            "tex_refs_count": len(tex_refs),
            "tex_refs": tex_refs[:20],
            "parent_or_func_refs": parent_refs[:25],
        }

    return mesh_reports, mat_audit


def main():
    print("=== 1. PARSING FabNative.log & CSV GPU PROFILE ===")
    log_data = parse_fab_log(ROOT / "Saved/Logs/FabNative.log")
    print(f"OceanFab msgs ({len(log_data['oceanfab'])}):")
    for m in log_data["oceanfab"]:
        print(" ", m)
    print(f"Placed models logged: {len(log_data['placed'])}")
    print(f"VSM / overflow msgs ({len(log_data['vsm'])}):")
    for m in log_data["vsm"][:25]:
        print(" ", m)

    print("\n=== OceanProfile per view (GameThread / RenderThread / GPU ms median) ===")
    for vname, rows in log_data["profile_rows"].items():
        gts = [r[2] for r in rows]
        rts = [r[3] for r in rows]
        gpus = [r[4] for r in rows]
        f0, f1 = rows[0][0], rows[-1][0]
        print(f"  {vname:14s} frames=[{f0:3d}..{f1:3d}] n={len(rows):2d} | GT={statistics.median(gts):5.2f} RT={statistics.median(rts):5.2f} GPU={statistics.median(gpus):5.2f} ms (avgFPS={1000.0/statistics.mean(gpus):.1f})")

    csv_files = sorted(glob.glob(str(ROOT / "Saved/Profiling/CSV/*.csv")))
    if csv_files:
        csv_path = Path(csv_files[-1])
        print(f"\n=== CSV GPU Breakdown: {csv_path.name} ===")
        header, nrows, csv_sum = analyze_csv(csv_path, log_data["view_frames"])
        print(f"CSV rows={nrows}, cols={len(header)}")
        for vname in ("RungTre0", "BoSuoi0", "DeoMay0", "BaiDau0", "MomDa0", "BaiBien0", "RungTre1", "BoSuoi1", "DeoMay1"):
            if vname not in csv_sum:
                continue
            info = csv_sum[vname]
            print(f"\n--- {vname} frames={info['frames']} ---")
            for k, v in info["gpu_passes_sorted"][:22]:
                print(f"    {k:45s}: {v:7.3f} ms")
            print("    [Key counters]:")
            for k in sorted(info["extra"].keys()):
                if any(t in k for t in ("Draw", "Prim", "Nanite", "VSM", "VirtualShadow", "VRAM", "Pool", "Visible", "Shader", "Shadow")):
                    print(f"      {k:45s}: {info['extra'][k]}")

    print("\n=== 2. AUDITING ALL FAB MESHES & MATERIALS ===")
    mesh_reports, mat_audit = audit_fab_catalog()
    print(f"Total catalog+accents+plants entries: {len(mesh_reports)}")
    print("Top 25 largest mesh .uasset files:")
    for key, pkg, kind, size_b, exists, grefs, flags in sorted(mesh_reports, key=lambda x: -x[3])[:25]:
        print(f"  {key:15s} | {kind:14s} | {size_b/1024/1024:6.2f} MB | LODs={flags.get('lod_names')} | Nanite={flags.get('has_NaniteString')} | {pkg}")

    print(f"\nMaster Materials & Functions found ({sum(1 for m in mat_audit.values() if m['class']!='MaterialInstanceConstant')} masters/funcs, {len(mat_audit)} total):")
    for pkg, info in sorted(mat_audit.items()):
        if info["class"] != "MaterialInstanceConstant":
            print(f"\n  [{info['class']}] {pkg} ({info['size_kb']} KB)")
            print(f"    Features: {', '.join(info['features'])}")
            print(f"    TexRefs ({info['tex_refs_count']}): {info['tex_refs'][:8]}")
            print(f"    Parent/Funcs: {info['parent_or_func_refs'][:8]}")

    # Write machine-readable JSON dump in PerfFab for downstream scripts
    import json
    dump = {
        "oceanfab_msgs": log_data["oceanfab"],
        "vsm_msgs": log_data["vsm"],
        "placed_count": len(log_data["placed"]),
        "placed": log_data["placed"],
        "profile_summary": {
            v: {
                "frames": [rows[0][0], rows[-1][0]],
                "n": len(rows),
                "gt_med_ms": round(statistics.median(r[2] for r in rows), 3),
                "rt_med_ms": round(statistics.median(r[3] for r in rows), 3),
                "gpu_med_ms": round(statistics.median(r[4] for r in rows), 3),
                "gpu_mean_ms": round(statistics.mean(r[4] for r in rows), 3),
            }
            for v, rows in log_data["profile_rows"].items()
        },
        "csv_summary": csv_sum if csv_files else {},
        "meshes": [
            {
                "key": k, "package": p, "kind": kd, "size_mb": round(sb / 1024 / 1024, 3),
                "exists": ex, "refs": gr, "flags": fl
            }
            for k, p, kd, sb, ex, gr, fl in mesh_reports
        ],
        "materials": mat_audit,
    }
    (OUT_DIR / "audit_data.json").write_text(json.dumps(dump, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"\nWrote {OUT_DIR / 'audit_data.json'}")


if __name__ == "__main__":
    main()
