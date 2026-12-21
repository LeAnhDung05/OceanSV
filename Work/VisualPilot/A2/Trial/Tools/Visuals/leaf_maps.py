"""Generate ultra-detailed 2048x2048 botanical PBR texture sets for UE 5.9 M_Leaves16.

Outputs in Content/Art/Surfaces/:
  1. TropicalLeaf19_diff.png  (sRGB albedo multiplier: midrib, 18 curved lateral veins, reticulated cell net)
  2. TropicalLeaf19_nor.png   (DirectX/UE tangent normal: sculpted midrib trough, arched ribs, quilted lamina)
  3. TropicalLeaf19_mask.png  (Linear RGBA: R=organic serrated margin alpha, G=SSS thickness, B=roughness, A=AO)
  4. CanopySpray19_diff.png   (sRGB 22-leaf overlapping botanical branchlet inside diamond UV domain)
  5. CanopySpray19_nor.png    (DirectX/UE tangent normal of 22 individually tilted veined tropical leaves)
  6. CanopySpray19_mask.png   (Linear RGBA: R=crisp multi-leaf silhouette alpha, G=SSS thickness, B=roughness, A=AO)
"""
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "Content/Art/Surfaces"
OUT.mkdir(parents=True, exist_ok=True)


def value_noise_2d(u, v, freq_x, freq_y, seed=0):
    """Smooth vectorized bilinear value noise in [0, 1]."""
    x = u * freq_x
    y = v * freq_y
    ix = np.floor(x).astype(np.int64)
    iy = np.floor(y).astype(np.int64)
    fx = x - ix
    fy = y - iy
    sx = fx * fx * (3.0 - 2.0 * fx)
    sy = fy * fy * (3.0 - 2.0 * fy)

    def h(px, py):
        n = (px * 374761393 + py * 668265263 + seed * 1442695041) & 0xFFFFFFFF
        n = ((n ^ (n >> 13)) * 1274126177) & 0xFFFFFFFF
        return ((n ^ (n >> 16)) & 0xFFFFFF) / float(0x1000000)

    n00 = h(ix, iy)
    n10 = h(ix + 1, iy)
    n01 = h(ix, iy + 1)
    n11 = h(ix + 1, iy + 1)
    return (n00 * (1 - sx) + n10 * sx) * (1 - sy) + (n01 * (1 - sx) + n11 * sx) * sy


def fbm_2d(u, v, base_fx, base_fy, octaves=4, seed=11):
    total = np.zeros_like(u, dtype=np.float32)
    amp = 0.5
    norm = 0.0
    for k in range(octaves):
        total += amp * value_noise_2d(u, v, base_fx * (2 ** k), base_fy * (2 ** k), seed + k * 97)
        norm += amp
        amp *= 0.5
    return total / norm


def height_to_normal_dx(height, strength=12.0):
    """Convert scalar heightfield [0..1] to DirectX/UE tangent normal (RGB uint8, Y flipped for DX)."""
    gy, gx = np.gradient(height.astype(np.float32))
    nx = -gx * strength
    ny = +gy * strength  # DirectX normal green channel points down (+V)
    nz = np.ones_like(nx, dtype=np.float32)
    inv = 1.0 / np.sqrt(nx * nx + ny * ny + nz * nz)
    rgb = np.stack([(nx * inv * 0.5 + 0.5), (ny * inv * 0.5 + 0.5), (nz * inv * 0.5 + 0.5)], axis=-1)
    return np.clip(rgb * 255.0 + 0.5, 0, 255).astype(np.uint8)


def save_rgb(path, arr_float01):
    img = np.clip(arr_float01 * 255.0 + 0.5, 0, 255).astype(np.uint8)
    Image.fromarray(img, mode="RGB").save(path, optimize=True)


def save_rgba(path, r, g, b, a):
    rgba = np.stack([r, g, b, a], axis=-1)
    img = np.clip(rgba * 255.0 + 0.5, 0, 255).astype(np.uint8)
    Image.fromarray(img, mode="RGBA").save(path, optimize=True)


def build_tropical_leaf(size=2048):
    print(f"Generating TropicalLeaf19 ({size}x{size})...")
    lin = np.linspace(0.0, 1.0, size, dtype=np.float32)
    u, v = np.meshgrid(lin, lin)  # u in [0,1] across blade, v in [0,1] base->tip
    dx = u - 0.5
    ax = np.abs(dx)  # 0 at midrib, 0.5 at margin
    side_sign = np.where(dx >= 0.0, 1.0, -1.0).astype(np.float32)

    # Organic fBm perturbations for natural biological imperfection
    warp = (fbm_2d(u, v, 6, 10, 4, seed=101) - 0.5).astype(np.float32)
    fine_noise = fbm_2d(u, v, 28, 48, 4, seed=211).astype(np.float32)
    micro_cell = fbm_2d(u, v, 110, 175, 3, seed=317).astype(np.float32)

    # 1. Sculpted central midrib tapering from thick stem base (v=0) to sharp tip (v=1)
    mid_center = 0.0045 * np.sin(v * 6.8 + 0.3) + 0.0028 * warp
    mid_dist = np.abs(dx - mid_center)
    mid_half_w = 0.026 * ((1.0 - 0.78 * v) ** 1.15) + 0.0025
    midrib = np.clip(1.0 - mid_dist / mid_half_w, 0.0, 1.0) ** 1.6
    # Subtle concave central channel flanked by raised woody midrib ridges
    mid_groove = np.exp(-((mid_dist / (mid_half_w * 0.42)) ** 2))
    mid_shoulder = np.exp(-(((mid_dist - mid_half_w * 0.85) / (mid_half_w * 0.55)) ** 2))

    # 2. 18 pairs of asymmetric curved pinnate secondary lateral veins
    # Veins curve gently upward as they sweep from midrib (ax=0) toward margin (ax=0.5)
    asym = 0.014 * side_sign  # natural left/right botanical offset along stem
    vein_coord = v - 0.36 * ax - 0.42 * (ax ** 2) * (1.0 - 0.35 * v) + asym + 0.011 * warp
    vein_freq = 16.5
    vein_phase = vein_coord * vein_freq
    vein_frac = np.abs(np.mod(vein_phase + 0.5, 1.0) - 0.5)  # 0 at rib crest, 0.5 mid-bay
    rib_w = (0.085 - 0.038 * ax) * (1.0 - 0.25 * v)
    sec_vein = np.clip(1.0 - vein_frac / rib_w, 0.0, 1.0) ** 1.75
    sec_vein *= np.clip(ax / 0.022, 0.0, 1.0) * np.clip((0.495 - ax) / 0.035, 0.0, 1.0)

    # Quilted/pillowed convex lamina cushions between secondary ribs (iconic tropical leaf catch-light!)
    pillow = np.maximum(0.0, np.sin(np.clip(vein_frac * 2.0, 0.0, 1.0) * np.pi)) ** 0.78
    pillow *= np.clip(ax / 0.035, 0.0, 1.0) * np.clip((0.48 - ax) / 0.05, 0.0, 1.0)

    # 3. Tertiary cross-veins & reticulated cellular venation network
    t_wave1 = np.abs(np.sin((u * 82.0 + v * 58.0 + 2.6 * warp) * np.pi))
    t_wave2 = np.abs(np.sin((u * 66.0 - v * 94.0 + 2.4 * fine_noise) * np.pi))
    t_vein = np.clip(1.0 - np.minimum(t_wave1, t_wave2) / 0.16, 0.0, 1.0) ** 1.8
    # Quaternary fine polygonal cell parenchyma
    q_wave1 = np.abs(np.sin((u * 235.0 + v * 170.0 + 3.2 * fine_noise) * np.pi))
    q_wave2 = np.abs(np.sin((u * 190.0 - v * 250.0 + 3.0 * micro_cell) * np.pi))
    q_net = np.clip(1.0 - np.minimum(q_wave1, q_wave2) / 0.22, 0.0, 1.0) ** 1.5

    # 4. Botanical serrated / gently undulating margin cutout (keeps 96% blade solid, organic edges!)
    serration = 0.011 * (0.5 + 0.5 * np.sin(vein_phase * 2.0 * np.pi)) + 0.005 * np.sin(v * 115.0 + warp * 8.0)
    # Two subtle organic insect/wind edge nicks
    nick1 = 0.028 * np.exp(-(((u - 0.96) / 0.045) ** 2 + ((v - 0.42) / 0.018) ** 2))
    nick2 = 0.024 * np.exp(-(((u - 0.04) / 0.045) ** 2 + ((v - 0.68) / 0.016) ** 2))
    edge_limit = 0.494 - serration * np.clip(np.sin(v * np.pi) * 1.4, 0.0, 1.0) - nick1 - nick2
    alpha = np.clip((edge_limit - ax) / 0.0085, 0.0, 1.0)
    # Taper clean pointed drip-tip and petiole base slightly
    alpha *= np.clip((1.0 - v) / 0.006, 0.0, 1.0) * np.clip(v / 0.005, 0.0, 1.0)

    # 5. Sculpted Heightfield -> 2K Tangent Normal Map
    # Lamina drapes gently outward from midrib, quilted pillows puff between sunken/raised lateral ribs
    camber = -0.18 * (ax ** 1.4)
    height = (
        0.50
        + camber
        + 0.145 * pillow
        + 0.115 * midrib
        - 0.055 * mid_groove
        + 0.032 * mid_shoulder
        + 0.068 * sec_vein
        + 0.018 * t_vein * (1.0 - midrib)
        + 0.009 * q_net * (1.0 - midrib)
        + 0.016 * (micro_cell - 0.5)
    )
    normal_rgb = height_to_normal_dx(height, strength=26.0)
    Image.fromarray(normal_rgb, mode="RGB").save(OUT / "TropicalLeaf19_nor.png", optimize=True)

    # 6. Neutral sRGB Albedo Multiplier (white-balanced ~0.88..1.25 so species Dye tint shines cleanly!)
    base = np.ones((size, size, 3), dtype=np.float32) * 0.88
    # Chlorophyll mottling & subtle cell light variation
    base *= (0.91 + 0.16 * fine_noise + 0.06 * micro_cell)[..., None]
    # Bright celadon-lime sculpted midrib & arching lateral veins
    vein_tint = np.array([1.14, 1.24, 0.86], dtype=np.float32)
    rib_tint = np.array([1.06, 1.14, 0.88], dtype=np.float32)
    base = base * (1.0 - 0.65 * midrib[..., None]) + vein_tint * (0.65 * midrib[..., None])
    base = base * (1.0 - 0.42 * sec_vein[..., None]) + rib_tint * (0.42 * sec_vein[..., None])
    base *= (1.0 + 0.075 * t_vein + 0.035 * q_net)[..., None]
    # Subtle warm sunlit margin & weathered organic tip/nick edges
    margin_band = np.clip((ax - (edge_limit - 0.045)) / 0.045, 0.0, 1.0)
    tip_age = np.clip((v - 0.86) / 0.14, 0.0, 1.0) * (0.4 + 0.6 * fine_noise)
    warm_edge = np.array([1.08, 0.86, 0.54], dtype=np.float32)
    base = base * (1.0 - 0.30 * margin_band[..., None]) + base * warm_edge * (0.30 * margin_band[..., None])
    base = base * (1.0 - 0.38 * tip_age[..., None]) + np.array([0.62, 0.44, 0.22], dtype=np.float32) * (0.38 * tip_age[..., None])
    # A few tiny realistic natural leaf spots
    spot_mask = np.clip((fine_noise - 0.77) / 0.14, 0.0, 1.0) * np.clip((micro_cell - 0.62) / 0.25, 0.0, 1.0) * (1.0 - midrib)
    base = base * (1.0 - 0.55 * spot_mask[..., None]) + np.array([0.42, 0.30, 0.14], dtype=np.float32) * (0.55 * spot_mask[..., None])
    save_rgb(OUT / "TropicalLeaf19_diff.png", base)

    # 7. Linear Packed Masks (R=Alpha, G=SSS Thickness/Transmission, B=Roughness, A=AO)
    # Thickness = 1 where thin translucent lamina glows backlit, low on thick woody midrib & ribs!
    transmission = np.clip(0.94 - 0.76 * midrib - 0.48 * sec_vein - 0.16 * t_vein - 0.20 * tip_age - 0.15 * margin_band, 0.10, 0.98)
    # Waxy glossy lamina pillows (0.25) vs slightly rougher veins (0.46) & weathered margins (0.64)
    roughness = np.clip(0.27 + 0.18 * midrib + 0.12 * sec_vein + 0.08 * (1.0 - pillow) + 0.22 * margin_band + 0.28 * tip_age + 0.08 * (micro_cell - 0.5), 0.16, 0.85)
    # Crevice AO right alongside midrib groove & lateral vein troughs
    ao = np.clip(1.0 - 0.28 * mid_shoulder - 0.18 * sec_vein * (1.0 - midrib) - 0.12 * t_vein - 0.14 * spot_mask, 0.45, 1.0)
    save_rgba(OUT / "TropicalLeaf19_mask.png", alpha, transmission, roughness, ao)


def build_canopy_spray(size=2048):
    """Synthesize a crisp 2048x2048 22-leaf botanical branchlet packed inside the diamond UV domain |u-0.5| <= min(v, 1-v)."""
    print(f"Generating CanopySpray19 ({size}x{size})...")
    lin = np.linspace(0.0, 1.0, size, dtype=np.float32)
    u, v = np.meshgrid(lin, lin)

    # Composite buffers with depth-sorted overlapping individual tropical leaves
    col_buf = np.zeros((size, size, 3), dtype=np.float32)
    # Fill background with neutral foliage green for clean mipmap color bleeding (zero black fringes!)
    col_buf[:, :] = np.array([0.52, 0.66, 0.42], dtype=np.float32)
    h_buf = np.full((size, size), 0.20, dtype=np.float32)
    alpha_buf = np.zeros((size, size), dtype=np.float32)
    trans_buf = np.full((size, size), 0.55, dtype=np.float32)
    rough_buf = np.full((size, size), 0.45, dtype=np.float32)
    ao_buf = np.ones((size, size), dtype=np.float32)
    # Explicit per-leaf tilted tangent normal accumulation (stronger 3D canopy breakup!)
    nx_buf = np.zeros((size, size), dtype=np.float32)
    ny_buf = np.zeros((size, size), dtype=np.float32)

    fine_tex = fbm_2d(u, v, 36, 36, 3, seed=509).astype(np.float32)

    # 1. Central woody twig + 4 alternating lateral branchlets inside diamond
    def draw_twig(x0, y0, x1, y1, w0, w1):
        dx = x1 - x0
        dy = y1 - y0
        l2 = dx * dx + dy * dy + 1e-8
        t = np.clip(((u - x0) * dx + (v - y0) * dy) / l2, 0.0, 1.0)
        px = x0 + dx * t
        py = y0 + dy * t
        d = np.hypot(u - px, v - py)
        w = w0 * (1.0 - t) + w1 * t
        m = np.clip((w - d) / 0.0025, 0.0, 1.0)
        sel = m > 0.05
        if not np.any(sel):
            return
        alpha_buf[sel] = np.maximum(alpha_buf[sel], m[sel])
        bark_c = np.array([0.46, 0.36, 0.24], dtype=np.float32)
        col_buf[sel] = col_buf[sel] * (1.0 - m[sel, None]) + bark_c * m[sel, None]
        h_buf[sel] = np.maximum(h_buf[sel], 0.35 * m[sel])
        trans_buf[sel] = trans_buf[sel] * (1.0 - m[sel]) + 0.12 * m[sel]
        rough_buf[sel] = rough_buf[sel] * (1.0 - m[sel]) + 0.78 * m[sel]
        ao_buf[sel] = ao_buf[sel] * (1.0 - 0.35 * m[sel])

    draw_twig(0.50, 0.05, 0.50, 0.88, 0.009, 0.003)
    draw_twig(0.50, 0.28, 0.28, 0.47, 0.0055, 0.0022)
    draw_twig(0.50, 0.32, 0.72, 0.49, 0.0055, 0.0022)
    draw_twig(0.50, 0.54, 0.36, 0.66, 0.0045, 0.0020)
    draw_twig(0.50, 0.58, 0.64, 0.68, 0.0045, 0.0020)

    # 2. 24 individual overlapping tropical leaves carefully placed inside diamond |u-0.5| <= min(v, 1-v)
    # Format: (base_x, base_y, angle_deg_from_+Y, length, width, depth_layer 0..1, hue_mult)
    leaves = [
        # Back occluded layer (darker, deeper shadow, fills interior gaps naturally)
        (0.50, 0.16, -42, 0.19, 0.068, 0.18, (0.72, 0.78, 0.68)),
        (0.50, 0.18, +44, 0.19, 0.068, 0.20, (0.74, 0.80, 0.70)),
        (0.42, 0.34, -70, 0.21, 0.075, 0.24, (0.78, 0.84, 0.72)),
        (0.58, 0.36, +68, 0.21, 0.075, 0.26, (0.76, 0.82, 0.70)),
        (0.38, 0.44, -95, 0.22, 0.078, 0.28, (0.80, 0.86, 0.74)),
        (0.62, 0.46, +94, 0.22, 0.078, 0.30, (0.80, 0.85, 0.72)),
        (0.44, 0.54, -52, 0.20, 0.074, 0.34, (0.82, 0.88, 0.75)),
        (0.56, 0.56, +54, 0.20, 0.074, 0.36, (0.84, 0.89, 0.76)),
        # Mid lush layer (radiating cleanly toward diamond corners with zero flat border clips!)
        (0.47, 0.23, -26, 0.20, 0.076, 0.44, (0.88, 0.94, 0.80)),
        (0.53, 0.25, +28, 0.20, 0.076, 0.46, (0.90, 0.95, 0.82)),
        (0.36, 0.46, -96, 0.21, 0.074, 0.50, (0.92, 0.96, 0.82)),
        (0.64, 0.47, +95, 0.21, 0.074, 0.52, (0.91, 0.96, 0.80)),
        (0.35, 0.49, -62, 0.20, 0.075, 0.56, (0.94, 0.98, 0.84)),
        (0.65, 0.50, +62, 0.20, 0.075, 0.58, (0.94, 0.98, 0.84)),
        (0.40, 0.59, -40, 0.185, 0.070, 0.62, (0.96, 1.00, 0.85)),
        (0.60, 0.59, +40, 0.185, 0.070, 0.64, (0.95, 0.99, 0.84)),
        (0.47, 0.68, -22, 0.18, 0.066, 0.68, (0.98, 1.02, 0.86)),
        (0.53, 0.69, +22, 0.18, 0.066, 0.70, (0.98, 1.02, 0.86)),
        # Sunlit top foreground crown leaves (catch crisp specular & warm backlit SSS)
        (0.50, 0.35, -12, 0.21, 0.076, 0.76, (1.04, 1.08, 0.88)),
        (0.50, 0.43, +16, 0.21, 0.076, 0.80, (1.06, 1.10, 0.90)),
        (0.42, 0.50, -76, 0.20, 0.072, 0.84, (1.05, 1.08, 0.88)),
        (0.58, 0.52, +74, 0.20, 0.072, 0.86, (1.05, 1.09, 0.89)),
        (0.50, 0.62, -8, 0.20, 0.070, 0.90, (1.08, 1.12, 0.90)),
        (0.50, 0.76, +3, 0.17, 0.060, 0.95, (1.10, 1.14, 0.92)),
    ]

    for idx, (bx, by, deg, length, width, depth, tint_rgb) in enumerate(leaves):
        ang = np.deg2rad(deg)
        sa, ca = np.sin(ang), np.cos(ang)  # axis along leaf: (sa, ca), perp: (ca, -sa)
        du = u - bx
        dv = v - by
        ly = du * sa + dv * ca      # 0..length along leaf
        lx = du * ca - dv * sa      # -width..+width across leaf

        t = ly / length
        # Bounding box quick mask for speed
        in_box = (t > -0.02) & (t < 1.03) & (np.abs(lx) < width * 1.15)
        if not np.any(in_box):
            continue

        tb = np.clip(t[in_box], 0.0, 1.0)
        # Organic curved leaf axis bend
        curve_off = width * 0.14 * np.sin(tb * np.pi) * (1.0 if idx % 2 == 0 else -1.0)
        lxb = lx[in_box] - curve_off
        axb = np.abs(lxb)

        # Pointed elliptical/lanceolate tropical leaf contour with crisp micro-serrations
        half_w = width * (np.maximum(0.0, np.sin(tb * np.pi)) ** 0.72) * (1.12 - 0.34 * tb)
        teeth = 1.0 + 0.045 * np.sin(tb * 32.0 * np.pi) * np.sin(tb * np.pi)
        edge_d = half_w * teeth - axb
        l_alpha = np.clip(edge_d / 0.0028, 0.0, 1.0) * np.clip(tb / 0.04, 0.0, 1.0) * np.clip((1.0 - tb) / 0.04, 0.0, 1.0)

        # Diamond domain soft clamp so leaves never hard-clip on the polygon border
        ub = u[in_box]
        vb = v[in_box]
        diam_span = np.minimum(vb, 1.0 - vb) - 0.008
        diam_keep = np.clip((diam_span - np.abs(ub - 0.5)) / 0.012, 0.0, 1.0)
        l_alpha *= diam_keep

        vis = l_alpha > 0.02
        if not np.any(vis):
            continue

        # Sculpted per-leaf midrib + 9 arched lateral veins + quilted lamina
        u_norm = np.clip(axb / np.maximum(half_w, 1e-4), 0.0, 1.0)
        l_mid = np.clip(1.0 - axb / (width * 0.085 * (1.0 - 0.6 * tb) + 0.0012), 0.0, 1.0) ** 1.6
        l_vphase = (tb - 0.28 * u_norm - 0.16 * u_norm * u_norm) * 9.5
        l_vfrac = np.abs(np.mod(l_vphase + 0.5, 1.0) - 0.5)
        l_rib = np.clip(1.0 - l_vfrac / 0.14, 0.0, 1.0) ** 1.7 * np.clip(u_norm / 0.08, 0.0, 1.0)
        l_pillow = np.maximum(0.0, np.sin(np.clip(l_vfrac * 2.0, 0.0, 1.0) * np.pi)) ** 0.8

        # Soft drop shadow cast by this leaf onto lower leaves already in buffer!
        sh_mask = np.clip((half_w * 1.16 - axb) / 0.016, 0.0, 1.0) * np.clip(tb / 0.08, 0.0, 1.0) * np.clip((1.0 - tb) / 0.08, 0.0, 1.0) * diam_keep
        prev_a = alpha_buf[in_box]
        ao_drop = 1.0 - 0.34 * sh_mask * prev_a * (1.0 - l_alpha)

        # Per-leaf color with pale midrib, vein highlights, base-to-tip gradient & fine variation
        ft = fine_tex[in_box]
        shade = (0.76 + 0.28 * tb) * (0.90 + 0.18 * ft) * (0.68 + 0.32 * depth)
        l_col = np.array(tint_rgb, dtype=np.float32)[None, :] * shade[:, None]
        l_col = l_col * (1.0 - 0.45 * l_mid[:, None]) + np.array([1.05, 1.15, 0.78], dtype=np.float32) * (0.45 * l_mid[:, None]) * (0.7 + 0.3 * depth)
        l_col *= (1.0 + 0.10 * l_rib)[:, None]

        # Per-leaf 3D normal tilt (each leaflet tilted differently in 3D space + V-fold + ribs!)
        fold = np.sign(lxb) * 0.26 * (0.4 + 0.6 * u_norm)
        tilt_x = sa * 0.28 + ca * fold + ca * 0.12 * l_rib * np.sign(lxb)
        tilt_y = ca * 0.28 - sa * fold + sa * 0.10 * l_pillow

        l_height = 0.25 + 0.55 * depth + 0.08 * l_pillow + 0.05 * l_mid + 0.03 * l_rib
        l_trans = np.clip(0.88 - 0.65 * l_mid - 0.36 * l_rib, 0.16, 0.94)
        l_rough = np.clip(0.30 + 0.14 * l_mid + 0.10 * l_rib + 0.12 * (1.0 - depth) + 0.06 * (ft - 0.5), 0.20, 0.72)
        l_ao = np.clip((0.68 + 0.32 * depth) * (0.86 + 0.14 * tb) * (1.0 - 0.16 * l_rib), 0.42, 1.0)

        # Alpha-over composite onto buffers
        w_new = l_alpha
        w_old = 1.0 - w_new
        col_buf[in_box] = col_buf[in_box] * w_old[:, None] + l_col * w_new[:, None]
        h_buf[in_box] = h_buf[in_box] * w_old + l_height * w_new
        nx_buf[in_box] = nx_buf[in_box] * w_old + tilt_x * w_new
        ny_buf[in_box] = ny_buf[in_box] * w_old + tilt_y * w_new
        trans_buf[in_box] = trans_buf[in_box] * w_old + l_trans * w_new
        rough_buf[in_box] = rough_buf[in_box] * w_old + l_rough * w_new
        ao_buf[in_box] = ao_buf[in_box] * ao_drop * w_old + l_ao * w_new
        alpha_buf[in_box] = np.clip(prev_a * w_old + w_new, 0.0, 1.0)

    # Combine fine heightfield gradient + explicit per-leaflet 3D normal tilt into crisp 2K DirectX normal map
    gy, gx = np.gradient(h_buf)
    nx = np.clip(-gx * 16.0 + nx_buf, -0.88, 0.88)
    ny = np.clip(+gy * 16.0 - ny_buf, -0.88, 0.88)
    nz = np.sqrt(np.maximum(0.08, 1.0 - nx * nx - ny * ny))
    inv = 1.0 / np.sqrt(nx * nx + ny * ny + nz * nz)
    nrgb = np.stack([(nx * inv * 0.5 + 0.5), (ny * inv * 0.5 + 0.5), (nz * inv * 0.5 + 0.5)], axis=-1)
    Image.fromarray(np.clip(nrgb * 255.0 + 0.5, 0, 255).astype(np.uint8), mode="RGB").save(OUT / "CanopySpray19_nor.png", optimize=True)
    save_rgb(OUT / "CanopySpray19_diff.png", col_buf)
    save_rgba(OUT / "CanopySpray19_mask.png", alpha_buf, trans_buf, rough_buf, ao_buf)
    print("Done generating 2K TropicalLeaf19 & CanopySpray19 PBR sets!")


if __name__ == "__main__":
    build_tropical_leaf(2048)
    build_canopy_spray(2048)
