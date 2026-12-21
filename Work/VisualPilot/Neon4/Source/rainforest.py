"""N1 Hero Broad-Leaf Taro (Colocasia / Alocasia) — 3 distinct botanical leaf forms.

Units: cm, +X north, +Y east, +Z up, local pivot (0,0,0), buried rhizome to Z=-18 cm.
Slot parity: single slot 'Leaves' (kind=1).
UV0 convention:
  - Blade lamina: u in [0, 1] arc-length across width, v in [0, 1] arc-length base->tip.
  - Petiole & integrated underside midrib keel: u in [0, 1] around stem, v in [-2.0, -0.02]
    so Leaves16.hlsl (N1_SpeciesMode==1) cleanly shades fleshy stems separately from thin lamina.
"""
from random import Random
from math import sin, cos, pi, tau, exp, sqrt
import numpy as np
from geometry import Shape, X, Y, Z, LEAF, direction, unit, tint


def _taro_midrib_point(origin, f, side, up, length, h, droop, t, sway_phase):
    """Smooth parabolic botanical midrib curve with graceful natural drip-tip cascade (zero kink)."""
    arch = length * (0.24 * sin(t * pi * 0.90) + 0.03 * sin(t * pi * 1.8))
    tip_sag = -droop * (t ** 2.15)
    lat_sway = side * (length * 0.028 * sin(t * pi * 1.25 + sway_phase) * t)
    return origin + f * (length * (0.95 * t + 0.05 * sin(t * pi * 0.5))) + up * (h * t + arch + tip_sag) + lat_sway


def heart(m, origin, angle, length, h, width, col, stage=1, seed=0):
    """Build one sculpted Taro blade (stage 0=young furled, 1=mature sagging heart, 2=aged lightly torn).

    Preserves the A0 signature heart(m, origin, angle, length, h, width, col) with optional kwargs.
    """
    g = Random(31091 + seed * 97 + int(abs(angle) * 1000))
    f = direction(angle)
    across = np.cross(Z, f)
    up = Z

    # 20 densely-sampled longitudinal stations (extra edge loops through curved arch -> butter-smooth at 0.5 m!)
    if stage == 0:
        ts = np.array([0.00, 0.06, 0.13, 0.21, 0.30, 0.39, 0.48, 0.57, 0.66, 0.74, 0.82, 0.89, 0.95, 1.00], dtype=float)
    else:
        ts = np.array([0.00, 0.05, 0.10, 0.16, 0.22, 0.28, 0.34, 0.40, 0.46, 0.52,
                       0.58, 0.64, 0.70, 0.76, 0.81, 0.86, 0.91, 0.955, 1.00], dtype=float)

    # 9 vertices across width (u_s in [-1..+1]) -> smooth folded V-midrib + cambered quilted wings + undulating edges
    us = np.array([-1.0, -0.78, -0.52, -0.24, 0.0, 0.24, 0.52, 0.78, 1.0], dtype=float)

    # Asymmetric left/right wing fullness and natural twist/droop per stage
    asym_l = 1.0 + g.uniform(0.03, 0.10) * (1.0 if seed % 2 == 0 else -1.0)
    asym_r = 2.0 - asym_l
    sway_phase = g.uniform(-0.8, 0.8)
    roll_bias = g.uniform(-0.14, 0.14)
    droop = length * (0.12 if stage == 0 else (0.28 if stage == 1 else 0.39))

    # Precompute midrib centerline & exact cumulative arc length for distortion-free V UV!
    mid_pts = [_taro_midrib_point(origin, f, across, up, length, h, droop, float(t), sway_phase) for t in ts]
    seg_lens = [0.0]
    for k in range(1, len(mid_pts)):
        seg_lens.append(seg_lens[-1] + float(np.linalg.norm(mid_pts[k] - mid_pts[k - 1])))
    total_arc = max(1e-4, seg_lens[-1])
    v_arc = [s / total_arc for s in seg_lens]

    # Precompute smooth local Darboux frame (tangent, right, normal) along curved midrib
    tangents = []
    normals = []
    for k in range(len(mid_pts)):
        p0 = mid_pts[max(0, k - 1)]
        p1 = mid_pts[min(len(mid_pts) - 1, k + 1)]
        tang = unit(p1 - p0)
        tangents.append(tang)
        nrm = unit(np.cross(tang, across))
        if nrm[2] < 0.0:
            nrm = -nrm
        normals.append(nrm)

    # For aged stage==2: pick a real geometric edge tear notch along one lateral vein (clean silhouette with textures OFF!)
    tear_side = 1.0 if (seed % 2 == 0) else -1.0
    tear_t_center = g.uniform(0.44, 0.68)

    grid_ids = []
    for j, t in enumerate(ts):
        mp = mid_pts[j]
        tang = tangents[j]
        nrm = normals[j]
        right = unit(np.cross(nrm, tang))
        if np.dot(right, across) < 0.0:
            right = -right

        # True cordate / sagittate Taro silhouette width profile
        if stage == 0:
            # Young unfurling shoot: slender furled trumpet tapering sharply to pointed tip
            w_base = width * 0.44 * (0.04 + sin(pi * t) ** 0.72) * (1.06 - 0.34 * t)
        else:
            # Mature / aged broad heart-peltate blade: wide rounded basal ear lobes tapering gracefully to drip-tip
            sinus_swell = 1.0 + 0.32 * exp(-((t - 0.16) / 0.16) ** 2)
            w_base = width * (0.025 + sin(pi * t) ** 0.62) * (1.24 - 0.74 * t) * sinus_swell
            if stage == 2:
                w_base *= 1.04

        # Compute 3D cross-section points first so we can assign exact arc-length U!
        row_pts = []
        row_cols = []
        row_tear = False
        for i, u_s in enumerate(us):
            au = abs(u_s)
            wing_scale = asym_l if u_s < 0.0 else asym_r
            w_eff = w_base * wing_scale

            if stage == 0:
                # Furled young shoot rolls tightly inward into a translucent botanical cone (170° near base -> 65° near tip)
                furl_max = (1.55 - 0.82 * t) * pi * 0.62
                ang = u_s * furl_max
                rad = max(0.35, w_eff * 0.68)
                # Center sits on bottom of unfurling cone, edges curl upward & inward!
                q = mp + right * (rad * sin(ang)) + nrm * (rad * (1.0 - cos(ang)) * 0.92)
                q += tang * (-0.12 * w_eff * au * (1.0 - t))
            else:
                # True peltate/cordate ear lobes sweep BACKWARD behind petiole attachment near t=0..0.28!
                lobe_back = (1.0 - min(1.0, t / 0.38)) ** 1.65 * (sin(au * pi) ** 0.85) * width * 0.46
                # Subtle organic ruffled margin wave + inter-vein quilting
                ruffle = (au ** 1.7) * (1.85 * sin(t * 21.0 + seed * 1.7 + u_s * 1.9) + 0.95 * cos(t * 35.0 - u_s * 2.4))
                # Gentle V-fold along midrib (concave upper trough) transitioning to convex camber & drooping margins
                v_trough = 0.24 * w_eff * (au ** 0.85) - 0.46 * w_eff * (au ** 2.15)
                # Asymmetric wing roll
                twist_lift = right * 0.0 + nrm * (u_s * w_eff * (roll_bias + 0.11 * sin(t * 4.2 + seed)))
                # Aged leaf margin curls slightly further downward and carries an organic wind-tear indentation
                tear_indent = 0.0
                if stage == 2 and u_s * tear_side > 0.35:
                    dt_tear = abs(t - tear_t_center)
                    if dt_tear < 0.11:
                        # Sharp natural V-split along a lateral vein!
                        tear_f = (1.0 - dt_tear / 0.11) ** 1.4
                        tear_indent = 0.56 * tear_f * ((au - 0.35) / 0.65)
                        if dt_tear < 0.045 and au > 0.72:
                            row_tear = True
                w_local = w_eff * (1.0 - tear_indent)
                sag_edge = -0.14 * w_eff * (au ** 2.0) * (1.4 if stage == 2 else 0.75)

                q = (
                    mp
                    + right * (u_s * w_local)
                    - tang * (lobe_back + 0.18 * w_local * (au ** 1.6))
                    + nrm * (v_trough + sag_edge + ruffle)
                    + twist_lift
                )

            # Clean neutral-calibrated botanical vertex color (NO over-darkened shadows or neon clipping!)
            if stage == 0:
                # Fresh luminous olive-lime young shoot
                base_c = col * np.array([1.14, 1.18, 0.88]) * (0.76 + 0.28 * t)
            elif stage == 1:
                # Balanced healthy rainforest olive-emerald mature leaf
                base_c = col * (0.78 + 0.26 * t) * (1.06 - 0.12 * (au ** 1.4))
            else:
                # Weathered older leaf: olive core warming subtly toward ochre-tan on margins & tip
                age_edge = min(1.0, 0.55 * (au ** 1.8) + 0.45 * max(0.0, (t - 0.68) / 0.32))
                base_c = col * np.array([0.92, 0.90, 0.76]) * (1.0 - 0.38 * age_edge) + tint(0x8e7434) * (0.38 * age_edge)
                base_c *= (0.74 + 0.24 * t)

            # Subtle natural bright midrib highlight at u_s == 0
            if i == 4:
                base_c = base_c * np.array([1.10, 1.14, 0.92])
            row_pts.append(q)
            row_cols.append(np.clip(base_c, 0.005, 0.99))

        # Exact cumulative arc-length U across this cross-section row (keeps UV checkerboard square!)
        row_arc = [0.0]
        for i in range(1, len(row_pts)):
            row_arc.append(row_arc[-1] + float(np.linalg.norm(row_pts[i] - row_pts[i - 1])))
        row_tot = max(1e-4, row_arc[-1])

        row_ids = []
        for i, q in enumerate(row_pts):
            # Center vertex (i=4) stays anchored cleanly at u=0.5 so 2K midrib normal aligns 100% with 3D midrib!
            if i <= 4:
                left_tot = max(1e-4, row_arc[4])
                u_uv = 0.5 * (row_arc[i] / left_tot)
            else:
                right_tot = max(1e-4, row_tot - row_arc[4])
                u_uv = 0.5 + 0.5 * ((row_arc[i] - row_arc[4]) / right_tot)
            # Smooth root-pinned wind ramp along blade (petiole tip carries low sway, drip-tip flutters softly)
            w_val = 0.045 + 0.26 * (t ** 1.45) + 0.04 * (abs(us[i]) ** 1.6) * t
            if stage == 0:
                w_val *= 0.65
            row_ids.append(m.v(q, row_cols[i], LEAF, (u_uv, v_arc[j]), w_val))
        grid_ids.append((row_ids, row_tear))

    # Stitch quads cleanly (for aged stage==2, leave an open physical split along the single torn vein cell!)
    for j in range(1, len(grid_ids)):
        prev_row, prev_tear = grid_ids[j - 1]
        curr_row, curr_tear = grid_ids[j]
        for i in range(1, len(us)):
            if stage == 2 and (prev_tear and curr_tear):
                # Open the outer edge quad on the torn side -> crisp geometric tear visible in clay & backlit sky!
                if (tear_side > 0 and i >= 7) or (tear_side < 0 and i <= 2):
                    continue
            m.quad(prev_row[i - 1], curr_row[i - 1], curr_row[i], prev_row[i])

    # Integrated sculpted underside midrib keel that follows the EXACT curved midrib points (ZERO floating gap!)
    keel_count = len(ts) - 1  # tapers cleanly to zero before the very tip
    keel_pts = []
    keel_rads = []
    for k in range(keel_count):
        t = float(ts[k])
        r = (0.92 if stage != 0 else 0.62) * ((1.0 - t) ** 1.35) + 0.08
        # Offset slightly BELOW the lamina normal so top surface shows clean V-groove while underside shows raised vascular keel
        keel_pts.append(mid_pts[k] - normals[k] * (r * 0.72))
        keel_rads.append(r)

    # Custom continuous petiole-to-midrib underside keel with v < 0 (isolated fleshy stem shading in Leaves16!)
    last_ring = None
    keel_arc = 0.0
    for k, kp in enumerate(keel_pts):
        tang = tangents[k]
        nrm = normals[k]
        right = unit(np.cross(nrm, tang))
        if k > 0:
            keel_arc += float(np.linalg.norm(kp - keel_pts[k - 1]))
        t = float(ts[k])
        r = keel_rads[k]
        ring = []
        sides = 5
        for s_i in range(sides + 1):
            a = tau * s_i / sides
            p_k = kp + right * (r * cos(a)) + nrm * (r * sin(a) * 0.78)
            v_stem = -0.02 - keel_arc / max(10.0, length)
            c_k = col * np.array([1.15, 1.22, 0.85]) * (0.76 + 0.24 * t)
            ring.append(m.v(p_k, np.clip(c_k, 0.005, 0.99), LEAF, (s_i / sides, v_stem), 0.045 + 0.24 * (t ** 1.45)))
            if s_i and last_ring:
                m.quad(last_ring[s_i - 1], last_ring[s_i], ring[s_i], ring[s_i - 1])
        last_ring = ring


def _taro_petiole(m, root, neck, attach_dir, r_bot, r_top, col, wind_top, sides=8):
    """Build curved, grooved fleshy petiole running seamlessly from buried rhizome (Z=-18) into blade base."""
    # Smooth cubic Bezier arching gracefully outward from central rhizome cluster
    p0 = root
    p1 = root * 0.70 + neck * 0.30 + Z * 14.0
    p2 = root * 0.25 + neck * 0.75 + Z * 12.0 - attach_dir * 6.0
    p3 = neck + attach_dir * 1.4  # merges smoothly into peltate basal collar!

    n_seg = 10
    pts = []
    for k in range(n_seg + 1):
        t = k / n_seg
        omt = 1.0 - t
        pt = (omt ** 3) * p0 + 3 * (omt ** 2) * t * p1 + 3 * omt * (t ** 2) * p2 + (t ** 3) * p3
        pts.append(pt)

    last_ring = None
    arc = 0.0
    u_ref = None
    for j, p in enumerate(pts):
        t = j / n_seg
        axis = unit(pts[min(j + 1, n_seg)] - pts[max(j - 1, 0)])
        if j == 0:
            u_ref = unit(np.cross(axis, Z if abs(axis[2]) < 0.87 else Y))
        else:
            u_ref = unit(u_ref - axis * float(np.dot(u_ref, axis)))
            arc += float(np.linalg.norm(p - pts[j - 1]))
        v_ref = np.cross(axis, u_ref)
        # Flared sheathing base transitioning smoothly to slender petiole neck
        r = r_bot * ((1.0 - t) ** 1.35) + r_top * (1.0 - (1.0 - t) ** 1.35)
        if t < 0.28:
            r *= 1.0 + 0.34 * ((0.28 - t) / 0.28) ** 1.6
        ring = []
        for k in range(sides + 1):
            a = tau * k / sides
            # Subtle adaxial petiole groove (flattened channel on inner side of Taro stalk!)
            groove = 1.0 - 0.14 * max(0.0, cos(a)) ** 2.0
            q = p + r * groove * (u_ref * cos(a) + v_ref * sin(a))
            # Pin underground & base (Z <= 2 cm) completely static (wind = 0.0)
            w_val = 0.0 if q[2] <= 2.0 else wind_top * (max(0.0, (t - 0.18) / 0.82) ** 1.7)
            c_pet = col * (0.64 + 0.38 * t) * np.array([1.02, 1.12, 0.82])
            # v in [-2.0, -0.02] flags fleshy petiole in Leaves16.hlsl (N1_SpeciesMode == 1)
            v_uv = -1.95 + 1.90 * t
            ring.append(m.v(q, np.clip(c_pet, 0.005, 0.99), LEAF, (k / sides, v_uv), w_val))
            if k and last_ring:
                m.quad(last_ring[k - 1], last_ring[k], ring[k], ring[k - 1])
        last_ring = ring


def taro():
    """Hero N1 Taro clump: 9 stems across 3 genuine developmental stages (2 young furled, 5 mature heart, 2 aged torn)."""
    m = Shape()
    g = Random(44192)
    # 9 leaves staggered around central rhizome (golden angle + natural jitter):
    #   stage 0 (young rolled shoots, central & upright): indices 0, 1
    #   stage 1 (mature sagging heart blades, mid & upper tier): indices 2, 3, 4, 5, 6
    #   stage 2 (aged lower outer blades with real geometric edge tear): indices 7, 8
    specs = [
        # (stage, angle_offset, stem_r, stem_h, blade_len, blade_rise, blade_w, hex_col)
        # Calibrated tropical Colocasia emerald-olive tones (stays lush & readable through UE FromSRGBColor!)
        (0, 0.25,  6.5,  54.0, 34.0,  18.0, 16.5, 0x6ea042),
        (0, 3.55,  8.0,  66.0, 41.0,  15.0, 19.0, 0x65973b),
        (1, 0.95, 22.0,  86.0, 66.0, -10.0, 31.0, 0x4c7e32),
        (1, 2.28, 30.0, 108.0, 78.0, -14.0, 36.5, 0x558837),
        (1, 3.85, 26.0,  94.0, 71.0,  -8.0, 34.0, 0x47772f),
        (1, 5.12, 34.0, 118.0, 82.0, -16.0, 38.0, 0x5c8f3b),
        (1, 1.62, 18.0,  76.0, 58.0,  -5.0, 28.0, 0x4f8134),
        (2, 4.48, 38.0,  62.0, 69.0, -20.0, 33.5, 0x587932),
        (2, 5.88, 35.0,  55.0, 64.0, -18.0, 31.0, 0x618035),
    ]
    for idx, (stage, ang, sr, sh, blen, brise, bw, chex) in enumerate(specs):
        a = ang + g.uniform(-0.18, 0.18)
        d = direction(a)
        root = d * g.uniform(1.5, 5.5) - Z * 18.0
        neck = d * (sr * g.uniform(0.92, 1.08)) + Z * (sh * g.uniform(0.94, 1.06))
        col = tint(chex) * g.uniform(0.90, 1.10)
        pet_col = tint(0x637e30) * g.uniform(0.92, 1.08)
        r_bot = 1.65 if stage == 0 else (2.35 if stage == 1 else 2.15)
        r_top = 0.72 if stage == 0 else (1.08 if stage == 1 else 0.96)
        _taro_petiole(m, root, neck, d, r_bot, r_top, pet_col, wind_top=0.045, sides=8)
        heart(m, neck, a, blen * g.uniform(0.94, 1.06), brise + g.uniform(-5.0, 5.0),
              bw * g.uniform(0.94, 1.06), col, stage=stage, seed=idx + 1)
    return m
