"""Generate photogrammetry-grade N1+ 2048x2048 PBR texture sets for Ocean Survival VisualPilot.

All maps are 2048x2048, seamlessly tileable where needed, DirectX (+Y down) tangent normals,
sRGB Diffuse, Linear Normal & Masks, with ZERO baked directional lighting shadows, ZERO Voronoi
cobblestone grids, ZERO woven plaid fibers, and ZERO flat floating confetti dots!

Outputs in Work/VisualPilot/Neon4/Textures/:
  1. N1_Bamboo_{diff,nor,mask}.png      — Culm rind locked 1:1 to UV0.y = node_k + frac
  2. N1_Grass_{diff,nor,mask}.png       — Crisp macro parallel-vein monocot grass blade PBR
  3. N1_Rock_{diff,nor,mask}.png        — Stratified fractured volcanic basalt/sandstone
  4. N1_SoilPath_{diff,nor,mask}.png    — Compacted laterite footpath + 3D-domed gravel/pebbles/fissures
  5. N1_SoilLitter_{diff,nor,mask}.png  — Dense 3-layer overlapping bamboo needles, leaf shards, twigs & moss
  6. N1_SoilDamp_{diff,nor,mask}.png    — Water-washed alluvial silt, runoff rills, wet pebbles & puddle basins
  7. N1_SoilMoisture_mask.png           — Decoupled macro/micro moisture, puddle & cloddy verge control mask
"""
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Textures"
OUT.mkdir(parents=True, exist_ok=True)


def tile_value_noise(u, v, px, py, seed=0):
    """Exact periodic/tileable bilinear value noise in [0, 1] with integer periods (px, py)."""
    px = max(1, int(px))
    py = max(1, int(py))
    x = u * px
    y = v * py
    ix = np.floor(x).astype(np.int64)
    iy = np.floor(y).astype(np.int64)
    fx = (x - ix).astype(np.float32)
    fy = (y - iy).astype(np.float32)
    sx = fx * fx * (3.0 - 2.0 * fx)
    sy = fy * fy * (3.0 - 2.0 * fy)

    ix0 = ix % px
    iy0 = iy % py
    ix1 = (ix0 + 1) % px
    iy1 = (iy0 + 1) % py

    def h(a, b):
        n = (a * 374761393 + b * 668265263 + seed * 1442695041) & 0xFFFFFFFF
        n = ((n ^ (n >> 13)) * 1274126177) & 0xFFFFFFFF
        return (((n ^ (n >> 16)) & 0xFFFFFF) / float(0x1000000)).astype(np.float32)

    n00 = h(ix0, iy0)
    n10 = h(ix1, iy0)
    n01 = h(ix0, iy1)
    n11 = h(ix1, iy1)
    return (n00 * (1.0 - sx) + n10 * sx) * (1.0 - sy) + (n01 * (1.0 - sx) + n11 * sx) * sy


def tile_fbm(u, v, bx, by, octaves=4, seed=17, lacunarity=2, gain=0.5):
    total = np.zeros_like(u, dtype=np.float32)
    amp = 1.0
    norm = 0.0
    fx, fy = int(bx), int(by)
    for k in range(octaves):
        total += amp * tile_value_noise(u, v, fx, fy, seed + k * 131)
        norm += amp
        amp *= gain
        fx *= lacunarity
        fy *= lacunarity
    return total / norm


def tile_ridged(u, v, bx, by, octaves=4, seed=29, gain=0.52):
    total = np.zeros_like(u, dtype=np.float32)
    amp = 1.0
    norm = 0.0
    fx, fy = int(bx), int(by)
    for k in range(octaves):
        n = tile_value_noise(u, v, fx, fy, seed + k * 173)
        r = 1.0 - np.abs(2.0 * n - 1.0)
        r = r * r
        total += amp * r
        norm += amp
        amp *= gain
        fx *= 2
        fy *= 2
    return total / norm


def height_to_normal_dx(height, strength=90.0, tile_u=True, tile_v=True):
    """Exact DirectX (+Y down) tangent normal with crisp calibrated PBR micro-relief."""
    h = height.astype(np.float32)
    if tile_u:
        gx = 0.5 * (np.roll(h, -1, axis=1) - np.roll(h, 1, axis=1))
    else:
        gx = np.gradient(h, axis=1)
    if tile_v:
        gy = 0.5 * (np.roll(h, -1, axis=0) - np.roll(h, 1, axis=0))
    else:
        gy = np.gradient(h, axis=0)

    nx = -gx * strength
    ny = +gy * strength  # DirectX / UE green channel points down (+V)
    nz = np.ones_like(nx, dtype=np.float32)
    inv = 1.0 / np.sqrt(nx * nx + ny * ny + nz * nz)
    rgb = np.stack([nx * inv * 0.5 + 0.5, ny * inv * 0.5 + 0.5, nz * inv * 0.5 + 0.5], axis=-1)
    return np.clip(rgb * 255.0 + 0.5, 0, 255).astype(np.uint8)


def save_rgb(path, arr01):
    img = np.clip(arr01 * 255.0 + 0.5, 0, 255).astype(np.uint8)
    Image.fromarray(img).save(path, optimize=True)


def save_rgba(path, r, g, b, a):
    rgba = np.stack([r, g, b, a], axis=-1)
    img = np.clip(rgba * 255.0 + 0.5, 0, 255).astype(np.uint8)
    Image.fromarray(img).save(path, optimize=True)


def make_grid(size):
    lin = np.linspace(0.0, 1.0, size, endpoint=False, dtype=np.float32)
    return np.meshgrid(lin, lin)


def _box_blur_tile(arr, passes=1):
    out = arr
    for _ in range(passes):
        out = (
            out * 0.25
            + (np.roll(out, 1, 0) + np.roll(out, -1, 0) + np.roll(out, 1, 1) + np.roll(out, -1, 1)) * 0.125
            + (np.roll(np.roll(out, 1, 0), 1, 1) + np.roll(np.roll(out, 1, 0), -1, 1)
               + np.roll(np.roll(out, -1, 0), 1, 1) + np.roll(np.roll(out, -1, 0), -1, 1)) * 0.0625
        )
    return out


# ============================================================================
# 1. N1_Bamboo (Preserved verified A2 hero bamboo culm texture)
# ============================================================================
def build_bamboo(size=2048):
    print(f"Generating N1_Bamboo ({size}x{size})...")
    u, v = make_grid(size)

    warp_u = (tile_fbm(u, v, 6, 4, 3, seed=101) - 0.5) * 0.024
    fib_coarse = tile_fbm((u + warp_u) % 1.0, v, 44, 6, 3, seed=113)
    fib_fine = tile_fbm((u + warp_u * 0.6) % 1.0, v, 160, 14, 3, seed=127)
    micro_silica = tile_fbm(u, v, 280, 36, 2, seed=139)
    mottle = tile_fbm(u, v, 8, 6, 4, seed=151)
    fleck = tile_fbm(u, v, 32, 22, 3, seed=167)

    d_node = np.minimum(v, 1.0 - v)
    scar_wobble = 0.0045 * (tile_fbm(u, v, 8, 2, 3, seed=179) - 0.5)
    d_scar = np.abs(d_node - 0.012 + scar_wobble)

    sheath_scar = np.exp(-((d_scar / 0.013) ** 2)) * (0.76 + 0.24 * fib_coarse)
    ridge_band = np.exp(-(((d_node - 0.032) / 0.015) ** 2))

    wax_zone_bot = np.clip((0.18 - v) / 0.14, 0.0, 1.0) * np.clip((v - 0.016) / 0.022, 0.0, 1.0)
    wax_zone_top = np.clip((v - 0.83) / 0.13, 0.0, 1.0) * np.clip((0.984 - v) / 0.022, 0.0, 1.0)
    wax_breakup = np.clip((mottle * 0.55 + fleck * 0.60 - 0.30) / 0.42, 0.0, 1.0)
    wax_bloom = np.clip((wax_zone_bot * 1.05 + wax_zone_top * 0.78) * (0.38 + 0.62 * wax_breakup), 0.0, 1.0)
    mid_bloom = np.clip((mottle - 0.64) / 0.26, 0.0, 1.0) * np.clip((fleck - 0.52) / 0.30, 0.0, 1.0) * 0.38
    wax_mask = np.clip(wax_bloom + mid_bloom, 0.0, 1.0)

    lichen = np.clip((fleck - 0.72) / 0.16, 0.0, 1.0) * np.clip((mottle - 0.46) / 0.32, 0.0, 1.0)
    scratch = np.clip((fib_fine - 0.72) / 0.18, 0.0, 1.0) * np.clip((mottle - 0.44) / 0.34, 0.0, 1.0) * 0.40

    base = np.ones((size, size, 3), dtype=np.float32) * 0.87
    base *= (0.92 + 0.10 * fib_coarse + 0.06 * fib_fine + 0.03 * micro_silica)[..., None]
    warm = np.array([1.05, 1.00, 0.88], dtype=np.float32)
    cool = np.array([0.92, 1.02, 0.96], dtype=np.float32)
    base *= (cool * (1.0 - mottle[..., None]) + warm * mottle[..., None])

    wax_col = np.array([0.88, 0.89, 0.82], dtype=np.float32)
    base = base * (1.0 - 0.62 * wax_mask[..., None]) + wax_col * (0.62 * wax_mask[..., None])
    scar_col = np.array([0.30, 0.22, 0.13], dtype=np.float32)
    base = base * (1.0 - 0.82 * sheath_scar[..., None]) + scar_col * (0.82 * sheath_scar[..., None])
    base = base * (1.0 - 0.26 * scratch[..., None]) + np.array([0.78, 0.74, 0.56], dtype=np.float32) * (0.26 * scratch[..., None])
    base = base * (1.0 - 0.45 * lichen[..., None]) + np.array([0.64, 0.71, 0.56], dtype=np.float32) * (0.45 * lichen[..., None])
    save_rgb(OUT / "N1_Bamboo_diff.png", base)

    height = (
        0.50
        - 0.22 * sheath_scar
        + 0.15 * ridge_band
        + 0.055 * (fib_coarse - 0.5)
        + 0.038 * (fib_fine - 0.5)
        + 0.018 * (micro_silica - 0.5)
        + 0.035 * lichen
        - 0.022 * scratch
    )
    Image.fromarray(height_to_normal_dx(height, strength=95.0, tile_u=True, tile_v=True)).save(
        OUT / "N1_Bamboo_nor.png", optimize=True
    )

    rough = np.clip(
        0.33 + 0.08 * (fib_coarse - 0.5) + 0.06 * (mottle - 0.5)
        + 0.40 * wax_mask + 0.46 * sheath_scar + 0.26 * lichen + 0.16 * scratch,
        0.24, 0.90
    )
    ao = np.clip(1.0 - 0.50 * sheath_scar - 0.09 * (1.0 - fib_coarse) * 0.5, 0.46, 1.0)
    save_rgba(OUT / "N1_Bamboo_mask.png", wax_mask, sheath_scar, rough, ao)
    print("  Saved N1_Bamboo_{diff,nor,mask}.png")


# ============================================================================
# 2. N1_Grass (UPGRADED — Macro-Scan Parallel Monocot Vascular Anatomy!)
# ============================================================================
def build_grass(size=2048):
    """Crisp macro monocot grass/sedge/palm-grass blade PBR with bold vascular ribs,
    fibrous pale root sheath, organic chlorophyll depth, weathered dry tips, and crisp normals!
    """
    print(f"Generating N1_Grass ({size}x{size})...")
    lin = np.linspace(0.0, 1.0, size, dtype=np.float32)
    u, v = np.meshgrid(lin, lin)

    # Gentle organic longitudinal curvature warp so ribs feel grown, never laser-ruled
    u_warp = (tile_fbm(u, v, 6, 4, 3, seed=203) - 0.5) * 0.0085
    uw = np.clip(u + u_warp, 0.0, 1.0)
    ax = np.abs(uw - 0.5)

    # Multi-scale organic longitudinal epidermal fibers & natural chlorophyll blotching
    cap_broad = tile_fbm(uw, v, 36, 4, 3, seed=211)
    cap_fine = tile_fbm(uw, v, 128, 8, 3, seed=223)
    cap_micro = tile_fbm(uw, v, 320, 18, 2, seed=239)
    chlor = tile_fbm(u, v, 8, 6, 4, seed=251)
    speck = tile_fbm(u, v, 48, 36, 3, seed=257)

    # 1. Prominent structural central mid-keel (raised walls flanking crisp narrow central vascular groove)
    keel_body = np.exp(-((ax / 0.056) ** 2))
    keel_groove = np.exp(-((ax / 0.014) ** 2))
    keel_wall = np.exp(-(((ax - 0.024) / 0.015) ** 2))

    # 2. Botanical parallel vascular bundle ribs (asymmetric primary + secondary + fine capillary bundles!)
    primary_ribs = np.zeros_like(u, dtype=np.float32)
    for pos, wid, amp in [
        (0.115, 0.013, 0.92),
        (0.225, 0.014, 1.00),
        (0.335, 0.013, 0.88),
        (0.430, 0.011, 0.72),
    ]:
        primary_ribs += amp * np.exp(-(((ax - pos) / wid) ** 2))

    sec_ribs = np.zeros_like(u, dtype=np.float32)
    for pos, wid, amp in [
        (0.068, 0.008, 0.55),
        (0.170, 0.008, 0.62),
        (0.280, 0.008, 0.60),
        (0.382, 0.007, 0.54),
        (0.464, 0.007, 0.45),
    ]:
        sec_ribs += amp * np.exp(-(((ax - pos) / wid) ** 2))

    # Fine translucent inter-vein striation ripples (organic spacing via warped high-freq phase)
    fine_wave = 0.5 + 0.5 * np.cos((ax * 62.0 + 0.55 * cap_broad) * 2.0 * np.pi)
    rib_total = np.clip(keel_wall * 1.10 + primary_ribs * 0.90 + sec_ribs * 0.55 + fine_wave * 0.24, 0.0, 1.45)

    # Inter-rib deep chlorophyll troughs (the thin glowing green lamina between vascular ridges!)
    trough_mask = np.clip(1.0 - (keel_body * 0.85 + primary_ribs * 0.75 + sec_ribs * 0.45), 0.0, 1.0)

    # 3. Clean blade alpha with subtle microscopic margin serration
    edge_serr = 0.0045 * (tile_fbm(u, v, 4, 64, 2, seed=263) - 0.5)
    alpha = np.clip((0.494 - edge_serr - np.abs(u - 0.5)) / 0.007, 0.0, 1.0)
    alpha *= np.clip((1.0 - v) / 0.004, 0.0, 1.0) * np.clip(v / 0.002, 0.0, 1.0)

    # 4. Fibrous pale basal sheath (v < 0.16), irregular weathered tip senescence (v > 0.80), edge dry ticks
    sheath_wob = 0.045 * (cap_broad - 0.5)
    base_sheath = np.clip((0.155 + sheath_wob - v) / 0.135, 0.0, 1.0)
    soil_collar = np.clip((0.055 + sheath_wob * 0.6 - v) / 0.055, 0.0, 1.0)
    tip_streak = np.clip((v - (0.76 + 0.12 * cap_broad - 0.05 * chlor)) / 0.18, 0.0, 1.0)
    edge_dry = np.clip((ax - 0.445) / 0.048, 0.0, 1.0) * np.clip((chlor - 0.36) / 0.45, 0.0, 1.0) * 0.55
    dry_mask = np.clip(np.maximum(tip_streak, edge_dry), 0.0, 1.0)

    # Subtle natural dark fungal/stomatal micro-specks (very sparse, realistic outdoor foliage!)
    micro_spot = np.clip((speck - 0.82) / 0.12, 0.0, 1.0) * np.clip((chlor - 0.45) / 0.40, 0.0, 1.0) * 0.55

    # 5. Rich high-contrast sRGB albedo multiplier (multiplied with linear vertex color Dye in Leaves16.hlsl!)
    # Neutral-warm botanical shade in troughs vs luminous pale translucent vascular ribs
    # Preserves BOTH rich emerald green on fresh blades AND warm golden-ochre on dry straw & fallen bamboo leaves!
    trough_col = np.array([0.70, 0.75, 0.63], dtype=np.float32)
    rib_col = np.array([0.98, 1.00, 0.84], dtype=np.float32)
    midrib_col = np.array([1.00, 1.00, 0.80], dtype=np.float32)

    rib_mix = np.clip(primary_ribs * 0.72 + sec_ribs * 0.42 + fine_wave * 0.18, 0.0, 1.0)
    base = trough_col * (1.0 - rib_mix[..., None]) + rib_col * rib_mix[..., None]
    base = base * (1.0 - 0.65 * keel_body[..., None]) + midrib_col * (0.65 * keel_body[..., None])
    # Subtle dark crease right inside the central keel channel & fine fiber modulation
    base *= (0.88 + 0.16 * cap_fine + 0.08 * cap_micro + 0.10 * (chlor - 0.5) - 0.16 * keel_groove)[..., None]

    # Pale fibrous straw-cream root sheath + earthy soil stain right at emergence
    sheath_col = np.array([0.90, 0.86, 0.62], dtype=np.float32) * (0.86 + 0.24 * cap_fine[..., None])
    base = base * (1.0 - 0.58 * base_sheath[..., None]) + sheath_col * (0.58 * base_sheath[..., None])
    base = base * (1.0 - 0.48 * soil_collar[..., None]) + np.array([0.42, 0.34, 0.22], dtype=np.float32) * (0.48 * soil_collar[..., None])

    # Sun-parched golden-tan dry tips & weathered micro-specks
    dry_col = np.array([0.88, 0.72, 0.38], dtype=np.float32) * (0.86 + 0.22 * cap_fine[..., None])
    base = base * (1.0 - 0.68 * dry_mask[..., None]) + dry_col * (0.68 * dry_mask[..., None])
    base = base * (1.0 - 0.45 * micro_spot[..., None]) + np.array([0.36, 0.30, 0.18], dtype=np.float32) * (0.45 * micro_spot[..., None])
    save_rgb(OUT / "N1_Grass_diff.png", base)

    # 6. Bold sculpted heightfield -> crisp DirectX tangent normal (catches grazing highlights!)
    height = (
        0.50
        + 0.155 * keel_wall
        - 0.145 * keel_groove
        + 0.115 * primary_ribs
        + 0.068 * sec_ribs
        + 0.036 * fine_wave
        + 0.032 * (cap_fine - 0.5)
        + 0.018 * (cap_micro - 0.5)
        - 0.030 * dry_mask * (cap_fine - 0.5)
    )
    Image.fromarray(height_to_normal_dx(height, strength=185.0, tile_u=False, tile_v=False)).save(
        OUT / "N1_Grass_nor.png", optimize=True
    )

    # 7. Calibrated RGBA Mask: R=alpha, G=vascular SSS, B=wide cuticle roughness, A=furrow AO
    sss = np.clip(
        0.96 * trough_mask + 0.24 * (1.0 - trough_mask) - 0.42 * dry_mask - 0.46 * base_sheath,
        0.14, 0.96
    )
    rough = np.clip(
        0.52
        - 0.20 * np.clip(primary_ribs * 0.8 + keel_wall * 0.7 + fine_wave * 0.25, 0.0, 1.0)
        + 0.08 * (cap_broad - 0.5)
        + 0.34 * dry_mask
        + 0.24 * base_sheath
        + 0.14 * micro_spot,
        0.25, 0.88
    )
    ao = np.clip(
        1.0
        - 0.32 * keel_groove
        - 0.18 * trough_mask * (1.0 - fine_wave) * 0.65
        - 0.12 * soil_collar,
        0.52, 1.0
    )
    save_rgba(OUT / "N1_Grass_mask.png", alpha, sss, rough, ao)
    print(f"  Saved N1_Grass_{{diff,nor,mask}}.png (diff std={base.std():.3f})")


# ============================================================================
# 3. N1_Rock (Preserved verified A2 hero fractured basalt/sandstone texture)
# ============================================================================
def build_rock(size=2048):
    print(f"Generating N1_Rock ({size}x{size})...")
    u, v = make_grid(size)

    wx = (tile_fbm(u, v, 4, 4, 4, seed=301) - 0.5) * 0.14
    wy = (tile_fbm(u, v, 4, 4, 4, seed=313) - 0.5) * 0.14
    uw = (u + wx) % 1.0
    vw = (v + wy) % 1.0

    strata_macro = tile_fbm(uw, (vw + 0.2 * uw) % 1.0, 4, 14, 4, seed=331)
    strata_ridge = tile_ridged(uw, (vw + 0.15 * wx) % 1.0, 6, 12, 4, seed=347)

    fiss_field1 = tile_fbm((u + wx * 0.9) % 1.0, (v + wy * 0.9) % 1.0, 5, 9, 4, seed=359)
    fiss_mask1 = np.clip((tile_fbm(u, v, 3, 3, 3, seed=367) - 0.36) / 0.38, 0.0, 1.0)
    crack1 = np.exp(-(((fiss_field1 - 0.50) / 0.018) ** 2)) * fiss_mask1

    fiss_field2 = tile_fbm((u + wy * 0.8 + 0.37) % 1.0, (v - wx * 0.8 + 0.21) % 1.0, 9, 5, 4, seed=379)
    fiss_mask2 = np.clip((tile_fbm(u, v, 4, 4, 3, seed=389) - 0.42) / 0.36, 0.0, 1.0)
    crack2 = np.exp(-(((fiss_field2 - 0.50) / 0.015) ** 2)) * fiss_mask2 * 0.78

    spall = tile_ridged(u, v, 10, 10, 4, seed=401)
    crag_mid = tile_fbm(u, v, 24, 24, 4, seed=419)
    grit_hi = tile_fbm(u, v, 88, 88, 3, seed=431)
    crystal = tile_fbm(u, v, 220, 220, 2, seed=443)
    pits = np.clip((0.24 - tile_fbm(u, v, 64, 64, 3, seed=457)) / 0.14, 0.0, 1.0) ** 1.6

    crevice = np.clip(crack1 + crack2 + np.clip((0.28 - strata_macro) / 0.24, 0.0, 1.0) * 0.42 + pits * 0.45, 0.0, 1.0)
    worn_edge = np.clip((spall - 0.62) / 0.30, 0.0, 1.0) * (0.55 + 0.45 * crag_mid) * (1.0 - crevice)

    moss_pocket = np.clip(
        crevice * 0.68 + np.clip((0.46 - strata_macro) / 0.34, 0.0, 1.0) * 0.50 + (crag_mid - 0.44) * 0.48,
        0.0, 1.0
    )
    moss_pocket = np.clip((moss_pocket - 0.30) / 0.52, 0.0, 1.0)

    mineral_var = tile_fbm(u, v, 5, 5, 3, seed=467)
    warm_stone = np.array([0.58, 0.54, 0.47], dtype=np.float32)
    cool_stone = np.array([0.45, 0.48, 0.50], dtype=np.float32)
    base = cool_stone * (1.0 - mineral_var[..., None]) + warm_stone * mineral_var[..., None]
    base *= (0.84 + 0.22 * strata_ridge + 0.12 * crag_mid + 0.09 * grit_hi + 0.05 * crystal)[..., None]
    base = base * (1.0 - 0.24 * worn_edge[..., None]) + np.array([0.72, 0.69, 0.63], dtype=np.float32) * (0.24 * worn_edge[..., None])
    quartz = np.clip((crystal - 0.76) / 0.20, 0.0, 1.0) * (1.0 - crevice)
    base += np.array([0.11, 0.105, 0.095], dtype=np.float32) * quartz[..., None]
    base *= (1.0 - 0.32 * crevice)[..., None]
    save_rgb(OUT / "N1_Rock_diff.png", base)

    height = (
        0.48
        + 0.22 * strata_ridge
        + 0.14 * spall
        + 0.11 * strata_macro
        + 0.09 * crag_mid
        + 0.055 * grit_hi
        + 0.025 * crystal
        - 0.26 * crack1
        - 0.18 * crack2
        - 0.11 * pits
    )
    Image.fromarray(height_to_normal_dx(height, strength=78.0, tile_u=True, tile_v=True)).save(
        OUT / "N1_Rock_nor.png", optimize=True
    )

    rough = np.clip(0.68 - 0.15 * worn_edge + 0.18 * crevice + 0.11 * (grit_hi - 0.5) - 0.12 * quartz, 0.42, 0.92)
    ao = np.clip(1.0 - 0.46 * crevice - 0.14 * (1.0 - strata_ridge) * 0.5, 0.42, 1.0)
    save_rgba(OUT / "N1_Rock_mask.png", crevice, moss_pocket, rough, ao)
    print("  Saved N1_Rock_{diff,nor,mask}.png")


# ============================================================================
# Photogrammetry 3D-Height Sprite Compositing Helpers (Tile-Seamless, Fast!)
# ============================================================================
def _make_pebble_stamp(rad_x, rad_y, angle, facets, rng):
    """Build a crisp 3D-domed faceted stone stamp (h, alpha, collar, grain) with pure organic rock texture (ZERO sine stripes!)."""
    half = int(np.ceil(max(rad_x, rad_y) * 1.45)) + 2
    s = 2 * half + 1
    yy, xx = np.mgrid[-half:half + 1, -half:half + 1].astype(np.float32)
    ca, sa = float(np.cos(angle)), float(np.sin(angle))
    lx = xx * ca + yy * sa
    ly = -xx * sa + yy * ca

    # Angular multi-lobe weathered stone silhouette
    th = np.arctan2(ly, lx)
    r_mod = np.ones_like(th, dtype=np.float32)
    for k in range(2, facets + 2):
        amp = float(rng.uniform(0.05, 0.17)) / (k * 0.55)
        ph = float(rng.uniform(0.0, 2.0 * np.pi))
        r_mod += amp * np.cos(k * th + ph)
    dist = np.sqrt((lx / max(1.0, rad_x)) ** 2 + (ly / max(1.0, rad_y)) ** 2) / np.maximum(0.55, r_mod)

    # Pure organic multi-scale stone surface noise (ZERO sinusoidal ripples or halftone grid!)
    raw_n = rng.uniform(-1.0, 1.0, size=(s, s)).astype(np.float32)
    smooth_n = _box_blur_tile(raw_n, passes=3)
    fine_n = _box_blur_tile(raw_n, passes=1)

    inside = np.clip((1.02 - dist) / 0.16, 0.0, 1.0)
    dome = np.sqrt(np.clip(1.0 - np.minimum(1.0, dist * dist), 0.0, 1.0))
    # Subtle planar bevel cleavage (one flat-ish fractured top face + slight random tilt)
    tx, ty = float(rng.uniform(-0.22, 0.22)), float(rng.uniform(-0.22, 0.22))
    flat_cap = np.minimum(dome ** 0.72, 0.86 + tx * (lx / max(2.0, rad_x)) + ty * (ly / max(2.0, rad_y)))
    h = np.clip(flat_cap + 0.10 * smooth_n + 0.04 * fine_n, 0.0, 1.15) * inside
    collar = np.exp(-(((dist - 1.04) / 0.20) ** 2)) * (1.0 - inside * 0.85)
    # Organic dusty mineral color speckle (natural weathered earth-dusted stone, ZERO screen-dot grid!)
    grain = np.clip(0.96 + 0.22 * smooth_n + 0.14 * fine_n, 0.72, 1.18)
    return h, inside, collar, grain, half


def _make_leaf_or_twig_stamp(kind, length, width, bend, angle, rng):
    """Build a crisp 3D-profiled bamboo needle, decayed broadleaf shard, or bark twig stamp."""
    half = int(np.ceil(length * 0.62 + abs(bend) + width + 3))
    s = 2 * half + 1
    yy, xx = np.mgrid[-half:half + 1, -half:half + 1].astype(np.float32)
    ca, sa = float(np.cos(angle)), float(np.sin(angle))
    lx = xx * ca + yy * sa        # along length [-L/2, +L/2]
    ly = -xx * sa + yy * ca       # across width

    u = (lx / max(2.0, length)) + 0.5  # [0, 1] along spine
    u_cl = np.clip(u, 0.0, 1.0)
    # Curved centerline
    cy = bend * (4.0 * u_cl * (1.0 - u_cl) - 0.5)
    dy = ly - cy

    if kind == 0:
        # Slender curved lanceolate bamboo leaf / grass needle with raised midrib & curled edges
        w_prof = width * np.maximum(0.0, np.sin(np.pi * (u_cl ** 0.72))) * (1.0 - 0.25 * (u_cl ** 3))
        in_u = np.clip((u + 0.02) / 0.04, 0.0, 1.0) * np.clip((1.02 - u) / 0.04, 0.0, 1.0)
        nd = np.abs(dy) / np.maximum(0.65, w_prof)
        alpha = np.clip((1.04 - nd) / 0.22, 0.0, 1.0) * in_u
        # 3D leaf cross-section: raised central midrib + slightly cupped edges + longitudinal arch
        midrib = np.exp(-((nd / 0.16) ** 2))
        cup = 0.35 + 0.45 * np.maximum(0.0, np.sin(np.pi * u_cl)) + 0.28 * (nd * nd) + 0.22 * midrib
        h = np.clip(cup, 0.0, 1.25) * alpha
        vein = 0.88 + 0.18 * midrib + 0.08 * np.cos(nd * 14.0)
        ao_drop = np.clip((1.36 - nd) / 0.40, 0.0, 1.0) * np.clip((u + 0.06) / 0.10, 0.0, 1.0) * np.clip((1.06 - u) / 0.10, 0.0, 1.0)
    elif kind == 1:
        # Torn/curled decayed tropical broadleaf shard with organic crinkled surface (NO synthetic geometric V-chevrons!)
        w_prof = width * (np.maximum(0.0, np.sin(np.pi * (u_cl ** 0.65))) ** 0.82) * (0.86 + 0.18 * np.sin(u_cl * 8.5 + float(rng.uniform(0, 6.28))))
        in_u = np.clip((u + 0.03) / 0.06, 0.0, 1.0) * np.clip((1.03 - u) / 0.06, 0.0, 1.0)
        nd = np.abs(dy) / np.maximum(0.8, w_prof)
        alpha = np.clip((1.05 - nd) / 0.20, 0.0, 1.0) * in_u
        midrib = np.exp(-((nd / 0.12) ** 2))
        crinkle = _box_blur_tile(rng.uniform(-1.0, 1.0, size=(s, s)).astype(np.float32), passes=2)
        cup = 0.30 + 0.36 * np.maximum(0.0, np.sin(np.pi * u_cl)) + 0.32 * (np.maximum(0.0, nd) ** 1.6) + 0.14 * midrib + 0.14 * crinkle
        h = np.clip(cup, 0.0, 1.25) * alpha
        vein = np.clip(0.88 + 0.14 * midrib + 0.16 * crinkle - 0.10 * np.clip((nd - 0.72) / 0.28, 0.0, 1.0), 0.65, 1.18)
        ao_drop = np.clip((1.34 - nd) / 0.38, 0.0, 1.0) * np.clip((u + 0.07) / 0.11, 0.0, 1.0) * np.clip((1.07 - u) / 0.11, 0.0, 1.0)
    else:
        # Fallen woody twig / fibrous bark splinter with crisp cylindrical cross-section & bark ridges!
        w_prof = width * (1.0 - 0.32 * u_cl) * (0.92 + 0.12 * np.sin(u_cl * 9.0))
        in_u = np.clip((u + 0.015) / 0.03, 0.0, 1.0) * np.clip((1.015 - u) / 0.03, 0.0, 1.0)
        nd = np.abs(dy) / np.maximum(0.65, w_prof)
        alpha = np.clip((1.04 - nd) / 0.24, 0.0, 1.0) * in_u
        cyl = np.sqrt(np.clip(1.0 - np.minimum(1.0, nd * nd), 0.0, 1.0))
        bark_fib = 0.86 + 0.24 * np.sin(u_cl * 18.0 + nd * 4.0)
        h = np.clip((0.45 + 0.75 * cyl) * (0.88 + 0.14 * np.sin(u_cl * 7.0)), 0.0, 1.35) * alpha
        vein = bark_fib * (0.78 + 0.28 * cyl)
        ao_drop = np.clip((1.55 - nd) / 0.55, 0.0, 1.0) * np.clip((u + 0.04) / 0.08, 0.0, 1.0) * np.clip((1.04 - u) / 0.08, 0.0, 1.0)

    return h, alpha, vein, ao_drop, half


def _stamp_wrap_indices(cx, cy, half, size):
    ys = (np.arange(cy - half, cy + half + 1) % size)
    xs = (np.arange(cx - half, cx + half + 1) % size)
    return ys, xs


def _scatter_pebbles_on_soil(size, base_h, base_col, base_rough, base_ao, density_field,
                             coarse_n, med_n, fine_n, seed, damp_mode=False):
    """Z-buffer composite 3D-domed pebbles, gravel & quartz grit cleanly onto a soil heightfield."""
    rng = np.random.default_rng(seed)
    h_out = base_h.copy()
    col_out = base_col.copy()
    rough_out = base_rough.copy()
    ao_out = base_ao.copy()
    grit_mask = np.zeros((size, size), dtype=np.float32)

    # Natural dust-coated tropical laterite/basalt/sandstone pebble palette (blends organically with dirt — NO white terrazzo confetti!)
    stone_pal = np.array([
        [0.52, 0.45, 0.35],  # earth-dusted buff sandstone
        [0.45, 0.39, 0.31],  # weathered volcanic gray-brown
        [0.57, 0.51, 0.42],  # muted pale dusty quartz pebble
        [0.37, 0.33, 0.28],  # dark weathered basalt chip
        [0.49, 0.34, 0.22],  # tropical laterite ironstone nodule
        [0.50, 0.41, 0.30],  # compacted ochre dirt clod
        [0.42, 0.32, 0.22],  # dark dry clay clod
    ], dtype=np.float32)
    if damp_mode:
        stone_pal *= np.array([0.62, 0.60, 0.58], dtype=np.float32)

    # Pre-generate compact template banks for blazing speed (36 unique faceted shapes!)
    coarse_bank = [
        _make_pebble_stamp(rng.uniform(11.0, 26.0), rng.uniform(8.0, 20.0),
                           rng.uniform(0, np.pi), int(rng.integers(3, 6)), rng)
        for _ in range(28)
    ]
    med_bank = [
        _make_pebble_stamp(rng.uniform(4.5, 11.5), rng.uniform(3.5, 9.0),
                           rng.uniform(0, np.pi), int(rng.integers(3, 6)), rng)
        for _ in range(28)
    ]
    fine_bank = [
        _make_pebble_stamp(rng.uniform(1.6, 4.4), rng.uniform(1.3, 3.6),
                           rng.uniform(0, np.pi), 3, rng)
        for _ in range(18)
    ]

    for bank, n_count, h_amp, p_bias in [
        (coarse_bank, coarse_n, 0.24, 0.58),
        (med_bank,    med_n,    0.16, 0.42),
        (fine_bank,   fine_n,   0.095, 0.22),
    ]:
        placed = 0
        attempts = 0
        max_attempts = n_count * 4
        while placed < n_count and attempts < max_attempts:
            attempts += 1
            cx = int(rng.integers(0, size))
            cy = int(rng.integers(0, size))
            # Cluster pebbles organically into natural gravel wash pockets (NEVER uniform polka dots!)
            if rng.random() > (1.0 - p_bias) + p_bias * float(density_field[cy, cx]):
                continue
            placed += 1
            sh, sa, sc, sg, half = bank[int(rng.integers(0, len(bank)))]
            ys, xs = _stamp_wrap_indices(cx, cy, half, size)
            sub_h = h_out[np.ix_(ys, xs)]
            local_base = float(sub_h[half, half])
            # Seat stone partly buried into soil surface so height relief integrates naturally
            stone_h = local_base - 0.025 + sh * h_amp * float(rng.uniform(0.75, 1.25))
            # True height-based blend mask (where stone protrudes above surrounding soil!)
            protrude = np.clip((stone_h - sub_h + 0.018) / 0.045, 0.0, 1.0) * sa

            c_pick = stone_pal[int(rng.integers(0, len(stone_pal)))] * float(rng.uniform(0.84, 1.16))
            stone_rgb = c_pick[None, None, :] * sg[..., None]
            r_val = float(rng.uniform(0.46, 0.72)) if not damp_mode else float(rng.uniform(0.28, 0.52))

            h_out[np.ix_(ys, xs)] = np.maximum(sub_h, stone_h * protrude + sub_h * (1.0 - protrude))
            sub_col = col_out[np.ix_(ys, xs)]
            col_out[np.ix_(ys, xs)] = sub_col * (1.0 - protrude[..., None]) + stone_rgb * protrude[..., None]
            sub_r = rough_out[np.ix_(ys, xs)]
            rough_out[np.ix_(ys, xs)] = sub_r * (1.0 - protrude) + r_val * protrude
            # Crisp subtle contact AO collar right where soil meets stone perimeter
            sub_ao = ao_out[np.ix_(ys, xs)]
            ao_out[np.ix_(ys, xs)] = np.minimum(sub_ao, 1.0 - 0.34 * sc * (1.0 - protrude * 0.8))
            sub_g = grit_mask[np.ix_(ys, xs)]
            grit_mask[np.ix_(ys, xs)] = np.maximum(sub_g, protrude)

    return np.clip(h_out, 0.0, 1.0), np.clip(col_out, 0.0, 1.0), np.clip(rough_out, 0.0, 1.0), np.clip(ao_out, 0.32, 1.0), grit_mask


def _scatter_litter_carpet(size, base_h, base_col, base_rough, base_ao, seed, total_count=4600, damp_mode=False):
    """Back-to-front 3-tier photogrammetry forest detritus mat: bamboo needles, decayed leaves, twigs & clods."""
    rng = np.random.default_rng(seed)
    h_out = base_h.copy()
    col_out = base_col.copy()
    rough_out = base_rough.copy()
    ao_out = base_ao.copy()
    litter_mask = np.zeros((size, size), dtype=np.float32)

    # Layer palettes: deep wet decomposed -> mid weathered chestnut -> top crisp straw/ochre needles & twigs
    pal_deep = np.array([
        [0.24, 0.175, 0.115], [0.28, 0.205, 0.130], [0.21, 0.155, 0.102],
        [0.31, 0.230, 0.148], [0.26, 0.200, 0.125],
    ], dtype=np.float32)
    pal_mid = np.array([
        [0.38, 0.280, 0.172], [0.43, 0.320, 0.195], [0.34, 0.250, 0.155],
        [0.47, 0.355, 0.218], [0.36, 0.285, 0.168], [0.30, 0.225, 0.140],
    ], dtype=np.float32)
    pal_top = np.array([
        [0.54, 0.425, 0.260], [0.60, 0.485, 0.300], [0.48, 0.365, 0.220],
        [0.56, 0.455, 0.285], [0.44, 0.340, 0.205], [0.64, 0.525, 0.335],
    ], dtype=np.float32)
    pal_twig = np.array([
        [0.32, 0.240, 0.165], [0.38, 0.295, 0.205], [0.26, 0.195, 0.135],
        [0.44, 0.355, 0.255], [0.35, 0.270, 0.185],
    ], dtype=np.float32)

    if damp_mode:
        pal_deep *= 0.72
        pal_mid *= 0.72
        pal_top *= 0.70
        pal_twig *= 0.74

    # Pre-generate diverse rotated banks of bamboo needles (kind=0), leaf shards (kind=1), twigs (kind=2)
    needle_bank = [
        _make_leaf_or_twig_stamp(0, rng.uniform(24.0, 66.0), rng.uniform(3.4, 7.8),
                                 rng.uniform(-7.0, 7.0), rng.uniform(0, 2.0 * np.pi), rng)
        for _ in range(42)
    ]
    broad_bank = [
        _make_leaf_or_twig_stamp(1, rng.uniform(18.0, 44.0), rng.uniform(9.0, 20.0),
                                 rng.uniform(-5.0, 5.0), rng.uniform(0, 2.0 * np.pi), rng)
        for _ in range(36)
    ]
    twig_bank = [
        _make_leaf_or_twig_stamp(2, rng.uniform(32.0, 108.0), rng.uniform(2.2, 5.8),
                                 rng.uniform(-9.0, 9.0), rng.uniform(0, 2.0 * np.pi), rng)
        for _ in range(28)
    ]

    # 3 back-to-front depth tiers -> authentic multi-layer overlapping forest detritus!
    tiers = [
        (int(total_count * 0.42), pal_deep, 0.08, 0.14, 0.84, 0.14),  # buried wet humus mulch
        (int(total_count * 0.36), pal_mid,  0.16, 0.17, 0.74, 0.20),  # weathered mid litter
        (int(total_count * 0.22), pal_top,  0.24, 0.20, 0.62, 0.26),  # crisp top needles & sticks!
    ]
    for tier_idx, (n_items, pal, h_lift, h_amp, r_base, shadow_amt) in enumerate(tiers):
        for i in range(n_items):
            cx = int(rng.integers(0, size))
            cy = int(rng.integers(0, size))
            roll = rng.random()
            if roll < 0.50:
                sh, sa, sv, s_ao, half = needle_bank[int(rng.integers(0, len(needle_bank)))]
                c_pick = pal[int(rng.integers(0, len(pal)))] * float(rng.uniform(0.86, 1.14))
                r_val = r_base - 0.06 + float(rng.uniform(-0.05, 0.08))
            elif roll < 0.84:
                sh, sa, sv, s_ao, half = broad_bank[int(rng.integers(0, len(broad_bank)))]
                c_pick = pal[int(rng.integers(0, len(pal)))] * float(rng.uniform(0.84, 1.14))
                r_val = r_base + float(rng.uniform(-0.04, 0.08))
            else:
                sh, sa, sv, s_ao, half = twig_bank[int(rng.integers(0, len(twig_bank)))]
                c_pick = pal_twig[int(rng.integers(0, len(pal_twig)))] * float(rng.uniform(0.84, 1.16))
                r_val = min(0.94, r_base + 0.14)

            ys, xs = _stamp_wrap_indices(cx, cy, half, size)
            sub_h = h_out[np.ix_(ys, xs)]
            sub_col = col_out[np.ix_(ys, xs)]
            sub_r = rough_out[np.ix_(ys, xs)]
            sub_ao = ao_out[np.ix_(ys, xs)]

            # Soft ambient-occlusion shadow cast gently onto ALREADY-LAID underlayer beneath the new leaf!
            under_shadow = 1.0 - shadow_amt * s_ao * (1.0 - sa)
            sub_ao = sub_ao * under_shadow
            sub_col = sub_col * (1.0 - shadow_amt * 0.45 * s_ao * (1.0 - sa))[..., None]

            # Composite new leaf/twig on top with real 3D height & crisp vein variation!
            new_h = np.minimum(0.98, sub_h * 0.62 + (0.28 + h_lift) * 0.38 + sh * h_amp)
            h_out[np.ix_(ys, xs)] = sub_h * (1.0 - sa) + new_h * sa
            leaf_rgb = c_pick[None, None, :] * sv[..., None]
            col_out[np.ix_(ys, xs)] = sub_col * (1.0 - sa[..., None]) + leaf_rgb * sa[..., None]
            rough_out[np.ix_(ys, xs)] = sub_r * (1.0 - sa) + r_val * sa
            # Top leaves have clean high AO on their upper ridge, slightly darker at curled base edge
            leaf_ao = 0.80 + 0.20 * np.clip(sh, 0.0, 1.0)
            ao_out[np.ix_(ys, xs)] = sub_ao * (1.0 - sa) + leaf_ao * sa
            sub_m = litter_mask[np.ix_(ys, xs)]
            litter_mask[np.ix_(ys, xs)] = np.maximum(sub_m, sa * (0.45 + 0.275 * tier_idx))

    return (
        np.clip(h_out, 0.0, 1.0),
        np.clip(col_out, 0.0, 1.0),
        np.clip(rough_out, 0.42, 0.96),
        np.clip(ao_out, 0.34, 1.0),
        litter_mask,
    )


# ============================================================================
# 4. N1_SoilPath, N1_SoilLitter, N1_SoilDamp & N1_SoilMoisture (UPGRADED!)
# ============================================================================
def build_soils(size=2048):
    """Three photogrammetry-grade 2K tropical ground surfaces + decoupled Moisture/Verge mask."""
    u, v = make_grid(size)

    # ------------------------------------------------------------------
    # Surface A: N1_SoilPath — Compacted sunlit laterite footpath with embedded pebbles & micro-fissures
    # ------------------------------------------------------------------
    print(f"Generating N1_SoilPath ({size}x{size})...")
    w_px = (tile_fbm(u, v, 5, 5, 3, seed=501) - 0.5) * 0.09
    w_py = (tile_fbm(u, v, 5, 5, 3, seed=509) - 0.5) * 0.09
    up, vp = (u + w_px) % 1.0, (v + w_py) % 1.0

    comp_macro = tile_fbm(up, vp, 4, 4, 4, seed=521)
    foot_track = tile_fbm(up, vp, 9, 4, 3, seed=533)
    earth_agg = tile_fbm(u, v, 22, 22, 4, seed=547)
    silt_mid = tile_fbm(u, v, 64, 64, 3, seed=557)
    silt_fine = tile_fbm(u, v, 192, 192, 3, seed=563)
    micro_sand = tile_fbm(u, v, 384, 384, 2, seed=569)

    # Organic discontinuous dry-clay desiccation micro-fissures (fine subtle fractures, never dark worm lines!)
    fiss_p1 = tile_fbm(up, vp, 10, 10, 4, seed=577)
    fiss_m1 = np.clip((comp_macro - 0.54) / 0.28, 0.0, 1.0)
    hairline1 = np.exp(-(((fiss_p1 - 0.50) / 0.008) ** 2)) * fiss_m1 * 0.62

    fiss_p2 = tile_fbm((u - w_py * 0.8 + 0.31) % 1.0, (v + w_px * 0.8 + 0.17) % 1.0, 16, 16, 3, seed=587)
    fiss_m2 = np.clip((earth_agg - 0.56) / 0.28, 0.0, 1.0)
    hairline2 = np.exp(-(((fiss_p2 - 0.50) / 0.008) ** 2)) * fiss_m2 * 0.42
    hairline = np.clip(hairline1 + hairline2, 0.0, 1.0)

    # Natural laterite clay / warm dusty ochre / iron-rich terracotta base
    clay_dark = np.array([0.36, 0.27, 0.180], dtype=np.float32)
    clay_warm = np.array([0.50, 0.38, 0.255], dtype=np.float32)
    dust_buff = np.array([0.59, 0.48, 0.345], dtype=np.float32)
    laterite = np.array([0.47, 0.29, 0.175], dtype=np.float32)

    p_diff = clay_dark * (1.0 - comp_macro[..., None]) + clay_warm * comp_macro[..., None]
    p_diff = p_diff * (0.80 + 0.20 * earth_agg + 0.14 * silt_mid + 0.10 * silt_fine + 0.06 * micro_sand)[..., None]
    p_diff = p_diff * (1.0 - 0.26 * foot_track[..., None]) + dust_buff * (0.26 * foot_track[..., None])
    iron_patch = np.clip((silt_mid - 0.56) / 0.30, 0.0, 1.0) * 0.34
    p_diff = p_diff * (1.0 - iron_patch[..., None]) + laterite * iron_patch[..., None]
    p_diff *= (1.0 - 0.22 * hairline)[..., None]

    p_h = np.clip(
        0.46 + 0.14 * (comp_macro - 0.5) + 0.10 * (foot_track - 0.5)
        + 0.16 * (earth_agg - 0.5) + 0.12 * (silt_mid - 0.5)
        + 0.08 * (silt_fine - 0.5) + 0.045 * (micro_sand - 0.5)
        - 0.14 * hairline,
        0.04, 0.92
    )
    p_rough = np.clip(0.86 - 0.10 * foot_track + 0.08 * (silt_mid - 0.5) + 0.08 * hairline, 0.64, 0.95)
    p_ao = np.clip(1.0 - 0.44 * hairline - 0.12 * (1.0 - earth_agg), 0.46, 1.0)

    # Embed 3,800 real 3D-domed pebbles, gravel wash pockets & quartz sand grit!
    gravel_pockets = np.clip((tile_fbm(up, vp, 6, 6, 3, seed=593) - 0.22) / 0.58, 0.0, 1.0)
    p_h, p_diff, p_rough, p_ao, p_grit = _scatter_pebbles_on_soil(
        size, p_h, p_diff, p_rough, p_ao, gravel_pockets,
        coarse_n=220, med_n=1250, fine_n=2500, seed=599, damp_mode=False
    )

    # Press ~380 sparse crushed dry rootlets / trail-edge bamboo splinters into the dirt
    p_h, p_diff, p_rough, p_ao, _ = _scatter_litter_carpet(
        size, p_h, p_diff, p_rough, p_ao, seed=607, total_count=360, damp_mode=False
    )

    # Add fine sparkling mineral quartz grains on top of compacted matrix
    quartz_p = np.clip((micro_sand - 0.78) / 0.18, 0.0, 1.0) * (1.0 - hairline)
    p_diff = np.clip(p_diff + np.array([0.14, 0.125, 0.102], dtype=np.float32) * quartz_p[..., None], 0.0, 1.0)
    p_rough = np.clip(p_rough - 0.16 * quartz_p, 0.44, 0.95)
    p_h = np.clip(p_h + 0.032 * quartz_p, 0.0, 1.0)

    # Normalize heightfield contrast cleanly across [0.05..0.96] for crisp trail-edge height-lerp!
    p_h_norm = np.clip((p_h - np.percentile(p_h, 2)) / max(1e-4, np.percentile(p_h, 98) - np.percentile(p_h, 2)), 0.04, 0.98)
    save_rgb(OUT / "N1_SoilPath_diff.png", p_diff)
    Image.fromarray(height_to_normal_dx(p_h, strength=138.0, tile_u=True, tile_v=True)).save(
        OUT / "N1_SoilPath_nor.png", optimize=True
    )
    save_rgba(OUT / "N1_SoilPath_mask.png", p_h_norm, np.clip(p_grit * 0.8 + quartz_p * 0.5, 0.0, 1.0), p_rough, p_ao)
    print(f"  Saved N1_SoilPath (diff mean={p_diff.mean():.3f}, std={p_diff.std():.3f})")

    # ------------------------------------------------------------------
    # Surface B: N1_SoilLitter — Dense 3-Layer Tropical Forest Detritus Carpet (NO flat chocolate void!)
    # ------------------------------------------------------------------
    print(f"Generating N1_SoilLitter ({size}x{size})...")
    w_lx = (tile_fbm(u, v, 6, 6, 3, seed=601) - 0.5) * 0.08
    w_ly = (tile_fbm(u, v, 6, 6, 3, seed=613) - 0.5) * 0.08
    ul, vl = (u + w_lx) % 1.0, (v + w_ly) % 1.0

    humus_clump = tile_fbm(ul, vl, 10, 10, 4, seed=631)
    crumb_mid = tile_fbm(u, v, 36, 36, 4, seed=647)
    crumb_fine = tile_fbm(u, v, 112, 112, 3, seed=661)
    soil_pores = tile_fbm(u, v, 256, 256, 2, seed=673)
    humus_moss = np.clip((humus_clump - 0.56) / 0.24, 0.0, 1.0) * np.clip((crumb_mid - 0.40) / 0.34, 0.0, 1.0) * 0.68

    # Lifted friable forest loam base (stays richly textured even under heavy bamboo canopy shade!) + natural mossy cushions
    loam_dark = np.array([0.24, 0.180, 0.122], dtype=np.float32)
    loam_warm = np.array([0.36, 0.270, 0.180], dtype=np.float32)
    moss_col = np.array([0.24, 0.33, 0.140], dtype=np.float32)

    l_diff = loam_dark * (1.0 - humus_clump[..., None]) + loam_warm * humus_clump[..., None]
    l_diff *= (0.78 + 0.26 * crumb_mid + 0.16 * crumb_fine + 0.08 * soil_pores)[..., None]
    l_diff = l_diff * (1.0 - 0.52 * humus_moss[..., None]) + moss_col * (0.52 * humus_moss[..., None])

    l_h = np.clip(
        0.34 + 0.14 * (humus_clump - 0.5) + 0.13 * (crumb_mid - 0.5)
        + 0.09 * (crumb_fine - 0.5) + 0.045 * (soil_pores - 0.5) + 0.06 * humus_moss,
        0.04, 0.72
    )
    l_rough = np.clip(0.90 + 0.05 * (1.0 - crumb_mid) + 0.04 * humus_moss, 0.78, 0.96)
    l_ao = np.clip(0.62 + 0.34 * crumb_mid, 0.44, 0.98)

    # First embed ~900 crumbly soil clods & tiny forest pebbles peeking through the loam
    l_h, l_diff, l_rough, l_ao, _ = _scatter_pebbles_on_soil(
        size, l_h, l_diff, l_rough, l_ao, humus_clump,
        coarse_n=75, med_n=360, fine_n=550, seed=683, damp_mode=True
    )

    # Then lay 5,400 back-to-front overlapping bamboo needles, decayed broadleaf shards & woody twigs!
    l_h, l_diff, l_rough, l_ao, l_mat = _scatter_litter_carpet(
        size, l_h, l_diff, l_rough, l_ao, seed=699, total_count=5400, damp_mode=False
    )

    l_h_norm = np.clip((l_h - np.percentile(l_h, 2)) / max(1e-4, np.percentile(l_h, 98) - np.percentile(l_h, 2)), 0.04, 0.98)
    save_rgb(OUT / "N1_SoilLitter_diff.png", l_diff)
    Image.fromarray(height_to_normal_dx(l_h, strength=152.0, tile_u=True, tile_v=True)).save(
        OUT / "N1_SoilLitter_nor.png", optimize=True
    )
    save_rgba(OUT / "N1_SoilLitter_mask.png", l_h_norm, np.clip(l_mat, 0.0, 1.0), l_rough, l_ao)
    print(f"  Saved N1_SoilLitter (diff mean={l_diff.mean():.3f}, std={l_diff.std():.3f})")

    # ------------------------------------------------------------------
    # Surface C: N1_SoilDamp — Rain-Washed Alluvial Silt, Runoff Rills, Wet Grit & Puddle Basins
    # ------------------------------------------------------------------
    print(f"Generating N1_SoilDamp ({size}x{size})...")
    w_dx = (tile_fbm(u, v, 4, 4, 3, seed=701) - 0.5) * 0.10
    w_dy = (tile_fbm(u, v, 4, 4, 3, seed=719) - 0.5) * 0.10
    ud, vd = (u + w_dx) % 1.0, (v + w_dy) % 1.0

    basin = tile_fbm(ud, vd, 5, 5, 4, seed=733)
    # 100% seamless periodic dendritic rain-runoff silt rills (integer wrap, ZERO diagonal tile seams!)
    rill_field = tile_ridged(ud, vd, 9, 9, 4, seed=743)
    mud_mid = tile_fbm(u, v, 32, 32, 4, seed=757)
    mud_micro = tile_fbm(u, v, 128, 128, 3, seed=773)
    silt_grit = tile_fbm(u, v, 280, 280, 2, seed=787)

    # Sharper natural shallow puddle pooling basins (water pools inside lowest 35% of basin!)
    puddle_film = np.clip((0.46 - basin - 0.08 * (mud_mid - 0.5)) / 0.22, 0.0, 1.0)
    mud_rim = 1.0 - puddle_film

    silt_a = np.array([0.31, 0.25, 0.185], dtype=np.float32)
    silt_b = np.array([0.21, 0.17, 0.125], dtype=np.float32)
    d_diff = silt_b * (1.0 - basin[..., None]) + silt_a * basin[..., None]
    d_diff *= (0.82 + 0.22 * rill_field + 0.14 * mud_mid + 0.08 * mud_micro + 0.06 * silt_grit)[..., None]

    d_h = np.clip(
        0.46 + 0.18 * (basin - 0.5)
        + 0.14 * (rill_field - 0.5) * (0.25 + 0.75 * mud_rim)
        + 0.09 * (mud_mid - 0.5) * (0.20 + 0.80 * mud_rim)
        + 0.05 * (mud_micro - 0.5) * (0.25 + 0.75 * mud_rim),
        0.04, 0.90
    )
    d_rough = np.clip(0.72 - 0.38 * puddle_film + 0.10 * (mud_mid - 0.5) * mud_rim, 0.22, 0.86)
    d_ao = np.clip(0.72 + 0.26 * np.clip(basin * 1.2, 0.0, 1.0) - 0.16 * (1.0 - rill_field) * mud_rim, 0.46, 1.0)

    # Scatter half-submerged wet pebbles & washed-in dark debris primarily along mud rims (not floating in puddles!)
    d_h, d_diff, d_rough, d_ao, _ = _scatter_pebbles_on_soil(
        size, d_h, d_diff, d_rough, d_ao, mud_rim,
        coarse_n=130, med_n=620, fine_n=1050, seed=797, damp_mode=True
    )
    d_h, d_diff, d_rough, d_ao, _ = _scatter_litter_carpet(
        size, d_h, d_diff, d_rough, d_ao, seed=803, total_count=850, damp_mode=True
    )

    # Smooth water surface tension inside saturated puddle basins
    d_h_smooth = _box_blur_tile(d_h, passes=3)
    d_h = d_h * (1.0 - 0.78 * puddle_film) + d_h_smooth * (0.78 * puddle_film)
    d_rough = d_rough * (1.0 - 0.82 * puddle_film) + 0.14 * (0.82 * puddle_film)

    d_h_norm = np.clip((d_h - np.percentile(d_h, 2)) / max(1e-4, np.percentile(d_h, 98) - np.percentile(d_h, 2)), 0.04, 0.98)
    save_rgb(OUT / "N1_SoilDamp_diff.png", d_diff)
    Image.fromarray(height_to_normal_dx(d_h, strength=124.0, tile_u=True, tile_v=True)).save(
        OUT / "N1_SoilDamp_nor.png", optimize=True
    )
    save_rgba(OUT / "N1_SoilDamp_mask.png", d_h_norm, puddle_film, d_rough, d_ao)
    print(f"  Saved N1_SoilDamp (diff mean={d_diff.mean():.3f}, std={d_diff.std():.3f})")

    # ------------------------------------------------------------------
    # Dedicated Moisture & Cloddy Trail-Verge Control Map: N1_SoilMoisture_mask.png (2K Linear RGBA)
    # ------------------------------------------------------------------
    print(f"Generating N1_SoilMoisture_mask ({size}x{size})...")
    m_macro = tile_fbm(u, v, 4, 4, 4, seed=809)
    m_micro = tile_fbm((u + 0.23) % 1.0, (v + 0.41) % 1.0, 18, 18, 4, seed=821)
    # Multi-scale organic verge breakup (medium trail scallops + fine irregular humus tongues!)
    m_verge_lo = tile_fbm((u + 0.61) % 1.0, (v + 0.17) % 1.0, 8, 8, 4, seed=839)
    m_verge_hi = tile_fbm((u + 0.11) % 1.0, (v + 0.73) % 1.0, 28, 28, 3, seed=845)
    m_verge = 0.64 * m_verge_lo + 0.36 * m_verge_hi
    m_crev = tile_fbm(u, v, 32, 32, 3, seed=853)

    r_ch = np.clip((m_macro - 0.20) / 0.58, 0.0, 1.0)
    g_ch = np.clip((m_micro - 0.24) / 0.52, 0.0, 1.0)
    b_ch = np.clip((m_verge - 0.18) / 0.64, 0.0, 1.0)
    a_ch = np.clip((m_crev - 0.20) / 0.60, 0.0, 1.0)
    save_rgba(OUT / "N1_SoilMoisture_mask.png", r_ch, g_ch, b_ch, a_ch)
    print("  Saved N1_SoilMoisture_mask.png")


if __name__ == "__main__":
    build_bamboo(2048)
    build_grass(2048)
    build_rock(2048)
    build_soils(2048)
    print("All polished N1+ 2K PBR texture sets generated cleanly!")
