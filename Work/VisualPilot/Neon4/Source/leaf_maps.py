"""Generate N1 2048x2048 botanical PBR texture set specifically for Colocasia/Taro broad leaves.

Outputs in Work/VisualPilot/Neon4/Textures/:
  - N1_Taro_diff.png  (sRGB RGB — calibrated neutral albedo multiplier for UE M_Leaves16 Dye)
  - N1_Taro_nor.png   (Linear RGB DirectX +Y-down tangent normal: peltate hub, basal ear veins,
                       11 arching lateral veins, quilted lamina cushions, fine cellular net)
  - N1_Taro_mask.png  (Linear RGBA: R=clean margin alpha, G=vascular SSS transmission,
                       B=velvet-waxy cuticle roughness, A=vein crevice AO)
"""
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Textures"
OUT.mkdir(parents=True, exist_ok=True)


def value_noise_2d(u, v, freq_x, freq_y, seed=0):
    """Smooth vectorized bilinear value noise in [0, 1]."""
    x = u * freq_x
    y = v * freq_y
    ix = np.floor(x).astype(np.int64)
    iy = np.floor(y).astype(np.int64)
    fx = (x - ix).astype(np.float32)
    fy = (y - iy).astype(np.float32)
    sx = fx * fx * (3.0 - 2.0 * fx)
    sy = fy * fy * (3.0 - 2.0 * fy)

    def h(px, py):
        n = (px * 374761393 + py * 668265263 + seed * 1442695041) & 0xFFFFFFFF
        n = ((n ^ (n >> 13)) * 1274126177) & 0xFFFFFFFF
        return (((n ^ (n >> 16)) & 0xFFFFFF) / float(0x1000000)).astype(np.float32)

    n00 = h(ix, iy)
    n10 = h(ix + 1, iy)
    n01 = h(ix, iy + 1)
    n11 = h(ix + 1, iy + 1)
    return (n00 * (1.0 - sx) + n10 * sx) * (1.0 - sy) + (n01 * (1.0 - sx) + n11 * sx) * sy


def fbm_2d(u, v, base_fx, base_fy, octaves=4, seed=11):
    total = np.zeros_like(u, dtype=np.float32)
    amp = 0.5
    norm = 0.0
    for k in range(octaves):
        total += amp * value_noise_2d(u, v, base_fx * (2 ** k), base_fy * (2 ** k), seed + k * 97)
        norm += amp
        amp *= 0.5
    return total / norm


def height_to_normal_dx(height, strength=20.0):
    """Convert scalar heightfield [0..1] to DirectX/UE tangent normal (RGB uint8, +Y down)."""
    gy, gx = np.gradient(height.astype(np.float32))
    nx = -gx * strength
    ny = +gy * strength  # DirectX / UE green channel points down (+V)
    nz = np.ones_like(nx, dtype=np.float32)
    inv = 1.0 / np.sqrt(nx * nx + ny * ny + nz * nz)
    rgb = np.stack([(nx * inv * 0.5 + 0.5), (ny * inv * 0.5 + 0.5), (nz * inv * 0.5 + 0.5)], axis=-1)
    return np.clip(rgb * 255.0 + 0.5, 0, 255).astype(np.uint8)


def save_rgb(path, arr_float01):
    img = np.clip(arr_float01 * 255.0 + 0.5, 0, 255).astype(np.uint8)
    Image.fromarray(img).save(path, optimize=True)


def save_rgba(path, r, g, b, a):
    rgba = np.stack([r, g, b, a], axis=-1)
    img = np.clip(rgba * 255.0 + 0.5, 0, 255).astype(np.uint8)
    Image.fromarray(img).save(path, optimize=True)


def build_taro_leaf(size=2048):
    """Generate 2K Colocasia/Taro heart-peltate PBR maps aligned 1:1 with rainforest.py UV0."""
    print(f"Generating N1_Taro ({size}x{size})...")
    lin = np.linspace(0.0, 1.0, size, dtype=np.float32)
    u, v = np.meshgrid(lin, lin)  # u in [0,1] across width (0.5 = midrib), v in [0,1] base->tip
    dx = u - 0.5
    ax = np.abs(dx)
    side_sign = np.where(dx >= 0.0, 1.0, -1.0).astype(np.float32)

    warp = (fbm_2d(u, v, 5, 7, 4, seed=401) - 0.5).astype(np.float32)
    fine = fbm_2d(u, v, 24, 34, 4, seed=509).astype(np.float32)
    velvet = fbm_2d(u, v, 110, 150, 3, seed=613).astype(np.float32)

    # 1. Peltate hub (petiole attachment) at (u=0.5, v=0.14) + central tapering midrib toward v=1.0
    hub_r = np.sqrt((dx * 1.15) ** 2 + ((v - 0.14) * 1.35) ** 2)
    hub = np.clip(1.0 - hub_r / 0.055, 0.0, 1.0) ** 1.7

    mid_shift = 0.004 * np.sin(v * 6.2 + 0.4) + 0.003 * warp
    mid_dist = np.abs(dx - mid_shift)
    # Thick fleshy midrib from hub forward, tapering to fine needle at drip-tip
    mid_w = (0.028 * np.clip(1.0 - 0.84 * np.clip((v - 0.10) / 0.90, 0.0, 1.0), 0.10, 1.0) ** 1.15 + 0.0022)
    mid_mask_v = np.clip((v - 0.06) / 0.08, 0.0, 1.0)
    midrib = (np.clip(1.0 - mid_dist / mid_w, 0.0, 1.0) ** 1.55) * mid_mask_v
    mid_groove = np.exp(-((mid_dist / (mid_w * 0.40)) ** 2)) * mid_mask_v
    mid_shoulder = np.exp(-(((mid_dist - mid_w * 0.88) / (mid_w * 0.52)) ** 2)) * mid_mask_v

    # 2. Posterior basal veins sweeping backward/outward into the two heart ear-lobes (iconic Taro!)
    # Two strong ribs radiating from (u=0.5, v=0.14) along v_basal(ax) = 0.14 - 0.24*ax + 0.22*ax^2
    basal_curve1 = 0.14 - 0.22 * ax + 0.18 * (ax ** 2) + 0.008 * warp
    basal_dist1 = np.abs(v - basal_curve1)
    basal_w1 = 0.017 * (1.0 - 0.65 * (ax / 0.5)) + 0.003
    basal_vein1 = (np.clip(1.0 - basal_dist1 / basal_w1, 0.0, 1.0) ** 1.6) * np.clip(ax / 0.02, 0.0, 1.0) * np.clip((0.46 - ax) / 0.06, 0.0, 1.0)

    basal_curve2 = 0.15 + 0.04 * ax + 0.36 * (ax ** 2) + 0.009 * warp
    basal_dist2 = np.abs(v - basal_curve2)
    basal_w2 = 0.014 * (1.0 - 0.60 * (ax / 0.5)) + 0.003
    basal_vein2 = (np.clip(1.0 - basal_dist2 / basal_w2, 0.0, 1.0) ** 1.65) * np.clip(ax / 0.03, 0.0, 1.0) * np.clip((0.47 - ax) / 0.05, 0.0, 1.0)
    basal_vein = np.maximum(basal_vein1, 0.88 * basal_vein2)

    # 3. 9-10 pairs of bold arching pinnate primary lateral veins (authentic Colocasia spacing!)
    asym = 0.018 * side_sign
    # Veins sweep gently upward and curve gracefully near the margin into a sub-marginal collecting vein
    vein_coord = v - 0.28 * ax - 0.52 * (ax ** 2.1) * (1.0 - 0.30 * v) + asym + 0.012 * warp
    vein_freq = 10.5
    vein_phase = vein_coord * vein_freq
    vein_frac = np.abs(np.mod(vein_phase + 0.5, 1.0) - 0.5)
    rib_w = (0.072 - 0.030 * ax) * (1.0 - 0.22 * v)
    sec_vein = np.clip(1.0 - vein_frac / rib_w, 0.0, 1.0) ** 1.75
    sec_vein *= np.clip((v - 0.16) / 0.10, 0.0, 1.0)
    sec_vein *= np.clip(ax / 0.022, 0.0, 1.0) * np.clip((0.472 - ax) / 0.038, 0.0, 1.0)

    # Sub-marginal collecting vein running parallel ~3% inside the leaf edge
    collect_dist = np.abs(ax - (0.468 + 0.006 * np.sin(vein_phase * 2.0 * np.pi)))
    collect_vein = np.clip(1.0 - collect_dist / 0.009, 0.0, 1.0) ** 1.7 * np.clip(v / 0.08, 0.0, 1.0) * np.clip((0.97 - v) / 0.06, 0.0, 1.0)

    primary_veins = np.maximum(np.maximum(midrib, hub), np.maximum(basal_vein, np.maximum(sec_vein, 0.52 * collect_vein)))

    # Iconic Taro quilted/pillowed convex lamina cushions billowing gently between lateral ribs!
    pillow = np.maximum(0.0, np.sin(np.clip(vein_frac * 2.0, 0.0, 1.0) * np.pi)) ** 0.72
    pillow *= np.clip((v - 0.14) / 0.12, 0.0, 1.0) * np.clip(ax / 0.038, 0.0, 1.0) * np.clip((0.465 - ax) / 0.05, 0.0, 1.0)

    # 4. Fine tertiary cross-vein rungs connecting adjacent lateral ribs + polygonal cell net
    t_wave1 = np.abs(np.sin((u * 58.0 + v * 46.0 + 2.2 * warp) * np.pi))
    t_wave2 = np.abs(np.sin((u * 48.0 - v * 68.0 + 2.0 * fine) * np.pi))
    t_vein = np.clip(1.0 - np.minimum(t_wave1, t_wave2) / 0.14, 0.0, 1.0) ** 1.9 * (1.0 - primary_veins * 0.85)

    q_wave1 = np.abs(np.sin((u * 185.0 + v * 145.0 + 2.8 * fine) * np.pi))
    q_wave2 = np.abs(np.sin((u * 155.0 - v * 205.0 + 2.6 * velvet) * np.pi))
    q_net = np.clip(1.0 - np.minimum(q_wave1, q_wave2) / 0.22, 0.0, 1.0) ** 1.5 * (1.0 - primary_veins * 0.90)

    # 5. Clean softly-undulating Taro margin cutout (no cheesy circular holes — real tears are 3D geometry!)
    wave_edge = 0.006 * (0.5 + 0.5 * np.sin(vein_phase * 2.0 * np.pi)) + 0.003 * warp
    edge_limit = 0.495 - wave_edge * np.clip(np.sin(v * np.pi) * 1.3, 0.0, 1.0)
    alpha = np.clip((edge_limit - ax) / 0.007, 0.0, 1.0)
    alpha *= np.clip((1.0 - v) / 0.005, 0.0, 1.0) * np.clip(v / 0.004, 0.0, 1.0)

    # 6. Sculpted Heightfield -> 2K DirectX Tangent Normal Map
    # On Taro upper lamina, veins sit slightly recessed inside plump quilted emerald pillows,
    # while the fleshy central midrib & peltate hub arch prominently!
    camber = -0.14 * (ax ** 1.45)
    height = (
        0.50
        + camber
        + 0.155 * pillow
        + 0.110 * hub
        + 0.095 * midrib
        - 0.052 * mid_groove
        + 0.028 * mid_shoulder
        + 0.048 * basal_vein
        - 0.026 * sec_vein       # Taro lateral veins subtly channel into plump upper pillows!
        + 0.015 * collect_vein
        + 0.012 * t_vein
        + 0.007 * q_net
        + 0.011 * (velvet - 0.5)
    )
    normal_rgb = height_to_normal_dx(height, strength=62.0)
    Image.fromarray(normal_rgb).save(OUT / "N1_Taro_nor.png", optimize=True)

    # 7. Clean Neutral-Calibrated sRGB Albedo Multiplier (ZERO muddy blotches or baked shadows!)
    # Base stays around ~0.82-0.94 so vertex Dye & species green calibrate cleanly without over-darkening.
    base = np.ones((size, size, 3), dtype=np.float32) * 0.84
    base *= (0.93 + 0.11 * fine + 0.04 * velvet)[..., None]

    # Pale yellow-celadon peltate hub, midrib, basal ear veins & lateral ribs (hallmark of Colocasia!)
    hub_tint = np.array([0.96, 1.00, 0.72], dtype=np.float32)
    rib_tint = np.array([0.93, 0.99, 0.76], dtype=np.float32)
    base = base * (1.0 - 0.58 * np.maximum(midrib, hub)[..., None]) + hub_tint * (0.58 * np.maximum(midrib, hub)[..., None])
    base = base * (1.0 - 0.44 * np.maximum(basal_vein, sec_vein)[..., None]) + rib_tint * (0.44 * np.maximum(basal_vein, sec_vein)[..., None])
    base *= (1.0 + 0.055 * collect_vein + 0.045 * t_vein + 0.022 * q_net)[..., None]

    # Delicate warm sunlit margin rim & very light natural tip drying (NO big muddy brown spots!)
    margin_band = np.clip((ax - (edge_limit - 0.032)) / 0.032, 0.0, 1.0)
    tip_age = np.clip((v - 0.89) / 0.11, 0.0, 1.0) * (0.45 + 0.55 * fine)
    base = base * (1.0 - 0.18 * margin_band[..., None]) + (base * np.array([1.05, 0.95, 0.74], dtype=np.float32)) * (0.18 * margin_band[..., None])
    base = base * (1.0 - 0.28 * tip_age[..., None]) + np.array([0.66, 0.54, 0.30], dtype=np.float32) * (0.28 * tip_age[..., None])
    save_rgb(OUT / "N1_Taro_diff.png", base)

    # 8. Linear Packed Masks (R=Alpha, G=Vascular SSS Transmission, B=Velvet-Waxy Roughness, A=AO)
    # Thick veins block backlighting (0.16..0.42); thin inter-vein lamina cushions glow richly (0.90+)!
    transmission = np.clip(
        0.93 - 0.75 * np.maximum(midrib, hub) - 0.52 * basal_vein - 0.44 * sec_vein
        - 0.22 * collect_vein - 0.12 * t_vein - 0.22 * tip_age,
        0.12, 0.96
    )
    # Real Colocasia upper surface has a famous silky-matte hydrophobic velvet sheen (0.44..0.58),
    # slightly smoother on thick structural midrib (0.36) and rougher at weathered dry tips (0.72).
    roughness = np.clip(
        0.49 - 0.11 * np.maximum(midrib, hub) - 0.05 * sec_vein + 0.07 * pillow
        + 0.12 * margin_band + 0.22 * tip_age + 0.06 * (velvet - 0.5),
        0.32, 0.84
    )
    ao = np.clip(
        1.0 - 0.24 * mid_shoulder - 0.15 * sec_vein * (1.0 - midrib) - 0.10 * basal_vein * (1.0 - hub) - 0.07 * t_vein,
        0.58, 1.0
    )
    save_rgba(OUT / "N1_Taro_mask.png", alpha, transmission, roughness, ao)
    print("  Saved N1_Taro_{diff,nor,mask}.png")


# Keep legacy alias if anything imports build_tropical_leaf
build_tropical_leaf = build_taro_leaf


if __name__ == "__main__":
    build_taro_leaf(2048)
