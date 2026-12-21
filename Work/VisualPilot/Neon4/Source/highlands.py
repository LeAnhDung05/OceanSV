"""N1 Hero Tropical Bamboo Clump (Bambusa / Dendrocalamus) — multi-age culms, node-locked UV, flared slope base.

Units: cm, +X north, +Y east, +Z up, local pivot (0,0,0), buried culm base to Z=-90 cm.
Slots:
  - Slot 0 'Solid': culms (kind=7), dry papery culm sheaths & subtle eroded rootlets (kind=2).
  - Slot 1 'Leaves': curved 5-segment olive-green bamboo foliage sprays (kind=1).
UV0 convention on culms (kind=7):
  - u = theta / tau in [0, 1] around culm circumference (seamless wrap).
  - v = float(node_k) + local_t so integer v = 0, 1, 2, ... sits EXACTLY on every geometric 3D node ring!
    This eliminates A0's phase-mismatched zigzag shader node artifact completely.
UV0 convention on sheaths vs roots (kind=2):
  - v < 0 (-1.0..0.0): papery dry culm sheaths hugging low nodes.
  - v >= 0: weathered fine eroded surface rootlets.

Note: far=True branch is preserved identically to A0 for distant skyline compatibility.
"""
from random import Random
from math import sin, cos, pi, tau, exp
import numpy as np
from geometry import Shape, X, Y, Z, LEAF, WOOD, PAINT, direction, unit, tint, rotate, rng, rand


# Deterministic N1 clump layout (8 culms: 2 young, 4 mature olive, 2 older yellow-olive)
# Format: (age_class 0=young/1=mature/2=aged, angle_rad, base_dist_cm, lean_cm, height_cm, radius_cm, hex_col)
_CLUMP_SPEC = [
    (1, 0.00, 20.0, 118.0, 1080.0, 5.85, 0x627731),  # mature olive center-north
    (0, 2.38, 16.0,  72.0,  860.0, 4.35, 0x7a963f),  # young fresh shoot (inner)
    (1, 4.78, 30.0, 162.0, 1190.0, 6.45, 0x556c2b),  # tall mature dominant culm
    (2, 0.92, 42.0, 198.0, 1020.0, 6.20, 0x8f883b),  # aged ochre-olive outer culm
    (1, 3.28, 36.0, 145.0, 1120.0, 5.60, 0x5f7430),  # mature olive-jade
    (0, 5.56, 25.0,  88.0,  790.0, 4.10, 0x7f9943),  # young slender culm with crisp sheaths
    (2, 1.85, 48.0, 210.0,  960.0, 5.95, 0x857f38),  # aged leaning outer culm
    (1, 4.02, 44.0, 174.0, 1050.0, 5.40, 0x596e2c),  # mature west-south culm
]


def _internode_fractions(age_class, g, height=1000.0):
    """Realistic botanical bamboo internode spacing: tight near base (12-18 cm), longest mid-culm, tighter near tip.

    Node 0 always emerges cleanly just above ground (Z = +6..+15 cm) across every culm age
    so every culm displays its sculpted double-ring basal node & papery sheath at 0.5 m & 2 m.
    """
    weights = [
        0.26, 0.34, 0.44, 0.56, 0.70, 0.86, 1.00, 1.12, 1.18, 1.16,
        1.10, 1.02, 0.94, 0.85, 0.76, 0.68, 0.60, 0.52, 0.44, 0.36
    ]
    jittered = [w * g.uniform(0.86, 1.15) * (0.94 if age_class == 0 else 1.0) for w in weights]
    cum = np.cumsum([0.0] + jittered)
    z_first = g.uniform(6.0, 11.5) if age_class == 0 else g.uniform(8.0, 15.0)
    t0 = float(np.clip((90.0 + z_first) / max(600.0, height), 0.088, 0.145))
    return t0 + (1.0 - t0) * (cum / cum[-1])


def _culm_curve(base, lean, a, height, t):
    """Graceful arching bamboo culm centerline with subtle organic S-sway."""
    return (
        base
        + Z * (height * t)
        + lean * (0.42 * t + 0.58 * (t ** 2.65))
        + direction(a + 1.45) * (7.5 * sin(4.6 * t + a * 0.7) * t)
    )


def _culm_girth(radius, age_class, t):
    """Tapered culm radius with gentle basal rhizome flare below Z=+16 cm (no skinny bottom, anchors into slopes!)."""
    # Natural upward taper
    r = radius * (1.0 - 0.86 * (t ** 1.85))
    # Basal flare below t=0.11 (Z <= ~18 cm) down into soil (Z=-90 cm) -> smooth grounded rhizome collar!
    if t < 0.115:
        flare = ((0.115 - t) / 0.115) ** 1.45
        r *= 1.0 + (0.20 if age_class == 0 else 0.28) * flare
    return max(0.45, r)


def _add_sheath(m, node_pos, tang, radial_dir, girth, height_cm, peel_cm, col, seed):
    """Thin, tight-hugging sun-dried pale straw culm sheath wrapping ~220 deg around a lower node."""
    g = Random(seed)
    up = tang
    side = unit(np.cross(up, radial_dir))
    fwd = unit(np.cross(side, up))

    n_u = 11  # smooth wrap around 16-sided culm
    n_v = 8   # smooth gentle papery tip peel
    arc_half = pi * g.uniform(0.54, 0.68)

    rows = []
    for j in range(n_v + 1):
        v = j / n_v
        half_ang = arc_half * (1.0 - 0.88 * (v ** 1.32))
        # Hug tightly along lower 60%, then delicate papery flare only near pointed triangular tip
        peel = 0.14 + peel_cm * (max(0.0, (v - 0.45) / 0.55) ** 2.15)
        row = []
        for i in range(n_u):
            u_s = (i / (n_u - 1)) * 2.0 - 1.0
            ang = u_s * half_ang
            dir_r = fwd * cos(ang) + side * sin(ang)
            curl = 0.20 * (abs(u_s) ** 1.8) * sin(v * 9.0 + seed) + 0.22 * (v ** 2.2) * (abs(u_s) ** 2.0)
            rad = girth * (1.135 - 0.095 * min(1.0, v * 3.2)) + peel + curl
            p = node_pos + up * (0.35 + v * height_cm) + dir_r * rad
            # Sun-dried pale parchment-straw bamboo sheath gradient (linear RGB from tint!)
            c = col * (0.78 + 0.26 * v) * (0.94 + 0.06 * cos(ang))
            row.append(m.v(p, np.clip(c, 0.005, 0.99), WOOD, (i / (n_u - 1), -1.0 + 0.96 * v), 0.012 * v * v))
        rows.append(row)
    for j in range(1, n_v + 1):
        for i in range(1, n_u):
            m.quad(rows[j - 1][i - 1], rows[j - 1][i], rows[j][i], rows[j][i - 1])


def _add_eroded_rootlet(m, origin, radial_dir, culm_r, col, seed):
    """Smooth 9-segment tapered soil-hugging rhizome rootlet curving gently down into soil (ZERO 90-deg knees!)."""
    g = Random(seed)
    side = unit(np.cross(Z, radial_dir))
    reach = g.uniform(10.0, 17.5)
    sway = g.uniform(-2.6, 2.6)
    base_r = g.uniform(1.05, 1.48)
    pts = []
    rads = []
    for k in range(9):
        t = k / 8.0
        if t <= 0.52:
            u = t / 0.52
            # Emerges tangent to flared rhizome collar and slides smoothly down into topsoil
            out_d = culm_r * 0.78 + reach * (0.35 * u + 0.50 * (u ** 1.65))
            z_off = -2.2 * u - 11.5 * (u ** 1.85)
        else:
            u = (t - 0.52) / 0.48
            out_d = culm_r * 0.78 + reach * (0.85 + 0.30 * u)
            z_off = -13.7 - 33.0 * (u ** 1.15)
        lat = sway * sin(t * pi * 1.15)
        pts.append(origin + radial_dir * out_d + side * lat + Z * z_off)
        rads.append(max(0.20, base_r * ((1.0 - 0.78 * t) ** 1.25)))
    m.tube(pts, rads, np.clip(col, 0.005, 0.99), WOOD, sides=7, wind=0.0, repeat=0.85, cap=False)


def _bamboo_blade(m, origin, axis_dir, side, length, width, col, w0, w1, g):
    """Smooth 5-segment curved lanceolate bamboo leaf blade (eliminates faceted 2-3 step leaves)."""
    droop = length * g.uniform(0.22, 0.44)
    arch = length * g.uniform(0.10, 0.22)
    twist_max = g.uniform(-0.38, 0.38)
    ts = (0.0, 0.18, 0.40, 0.64, 0.84, 1.0)
    last = None
    for idx, t in enumerate(ts):
        p = origin + axis_dir * (length * t) + Z * (arch * sin(t * pi) - droop * (t ** 2.15))
        w = width * (0.08 + sin(t * pi) ** 0.72) * (1.12 - 0.34 * t)
        tw = twist_max * t
        s_vec = side * cos(tw) + Z * sin(tw)
        c_row = col * (0.76 + 0.30 * t)
        wf = w0 + (w1 - w0) * (t ** 1.3)
        if idx < len(ts) - 1:
            v_l = m.v(p - s_vec * w - Z * (w * 0.16), c_row * 0.93, LEAF, (0.0, t), wf)
            v_c = m.v(p, c_row * 1.06, LEAF, (0.5, t), wf)
            v_r = m.v(p + s_vec * w - Z * (w * 0.16), c_row * 0.95, LEAF, (1.0, t), wf)
            row = (v_l, v_c, v_r)
            if last is not None:
                m.quad(last[0], row[0], row[1], last[1])
                m.quad(last[1], row[1], row[2], last[2])
            last = row
        else:
            tip_id = m.v(p, c_row * 1.08, LEAF, (0.5, 1.0), wf)
            m.indices.append((last[0], tip_id, last[1]))
            m.indices.append((last[1], tip_id, last[2]))


def bamboo_contacts():
    """Return exact local ground-contact / attachment points for all 8 culms in cm (for Astra slope placement)."""
    g = Random(918204)
    contacts = []
    for i, (age_class, a, bdist, lean_mag, height, radius, chex) in enumerate(_CLUMP_SPEC):
        base = direction(a) * bdist - Z * 90.0
        lean = direction(a + 0.32) * lean_mag
        node_ts = _internode_fractions(age_class, g, height)
        # Solve t where culm centerline crosses Z = 0
        t_zero = float(np.interp(0.0, [_culm_curve(base, lean, a, height, t)[2] for t in np.linspace(0, 0.25, 60)],
                                 np.linspace(0, 0.25, 60)))
        p_ground = _culm_curve(base, lean, a, height, t_zero)
        p_first_node = _culm_curve(base, lean, a, height, float(node_ts[0]))
        r_ground = _culm_girth(radius, age_class, t_zero)
        # Rootlet tip bounds for culms that carry 2-3 downhill eroded rootlets
        has_rootlets = (i in (0, 2, 3, 6))
        contacts.append({
            "culm_index": i,
            "age_class": ["young", "mature", "aged"][age_class],
            "ground_center_cm": [round(float(p_ground[0]), 3), round(float(p_ground[1]), 3), 0.0],
            "flared_radius_at_ground_cm": round(float(r_ground), 3),
            "buried_base_z_cm": round(float(base[2]), 3),
            "first_node_z_cm": round(float(p_first_node[2]), 3),
            "second_node_z_cm": round(float(_culm_curve(base, lean, a, height, float(node_ts[1]))[2]), 3),
            "height_cm": round(float(height), 1),
            "lean_xy_cm": [round(float(lean[0]), 2), round(float(lean[1]), 2)],
            "eroded_rootlets": 3 if has_rootlets else 0,
            "rootlet_min_z_cm": -48.0 if has_rootlets else None,
        })
    return contacts


def bamboo(far=False):
    if far:
        # Preserve A0 far skyline silhouette identically
        m = Shape()
        for i in range(4):
            a = i * 2.4
            base = direction(a) * rand(13, 55) - Z * 85
            lean = direction(a + .35) * rand(59, 213)
            height = rand(765, 1260)
            radius = rand(3.98, 7.13)
            pigment = tint(rng.choice([0x829041, 0xa59243, 0x6e762b, 0x53682d, 0x96a555]))
            def point_f(t):
                return base + Z * height * t + lean * (t * .52 + .48 * t ** 3) + direction(a + 1.4) * sin(5 * t) * 9
            m.tube([point_f(t) for t in [0, .63, 1]], [radius * 1.5, radius, 1.4], pigment, sides=4)
            for j in range(5):
                t = .34 + .65 * (j + rand(.1, .95)) / 5
                origin = point_f(t)
                d = direction(a + 2.4 * j + rand(-.55, .55))
                end = origin + d * rand(71, 172) + Z * rand(19, 122)
                middle = origin * .42 + end * .58 + Z * 21
                color = tint(rng.choice([0x658228, 0x889b30, 0x456623, 0x4e772c, 0x98ae42])) * rand(.54, 1.1)
                for k in range(4):
                    f_t = rand(0, 1)
                    p = (1 - f_t) * middle + f_t * end
                    ray = rotate(Z, rand(-1.6, 1.6)) @ d
                    m.leaf(p, ray * rand(23, 67) + Z * rand(-46, 24), np.cross(Z, ray), Z * rand(6, 16),
                           20, color * rand(.66, 1.33), 2, .22, .72, False)
        return m

    # Hero near bamboo clump (N1): isolated deterministic RNG, 16-sided smooth culms,
    # variable internodes, asymmetric sculpted 3D double-ring nodes locked 1:1 to UV0.y,
    # flared buried ground collar (Z=-90), dry papery sheaths, subtle eroded downhill rootlets!
    m = Shape()
    g = Random(918204)
    sides = 16

    for i, (age_class, a, bdist, lean_mag, height, radius, chex) in enumerate(_CLUMP_SPEC):
        base = direction(a) * bdist - Z * 90.0
        lean = direction(a + 0.32) * lean_mag
        pigment = tint(chex)
        node_ts = _internode_fractions(age_class, g, height)

        def pt(t):
            return _culm_curve(base, lean, a, height, t)

        def gr(t):
            return _culm_girth(radius, age_class, t)

        # Build continuous 16-sided culm shaft with buried anchor ring (t=0, Z=-90) and
        # anatomically sculpted asymmetric double-ring nodes at every k in 0..20!
        # UV0.y = node_index + local_frac -> integer v sits EXACTLY on every real geometric node!
        rings_spec = []
        # Deep buried collar rings (Z=-90 -> first node) with smooth basal rhizome flare
        t_first = float(node_ts[0])
        rings_spec.append((0.0,     -0.95, 1.00, 0.88, 0.0,  0.0))  # Z = -90 cm (buried)
        rings_spec.append((t_first * 0.48, -0.48, 1.00, 0.90, 0.0,  0.0))  # Z ~ -42 cm
        rings_spec.append((t_first * 0.86, -0.14, 1.00, 0.92, 0.0,  0.0))  # just below node 0

        for k in range(len(node_ts)):
            tk = float(node_ts[k])
            dt_span = float(node_ts[min(k + 1, len(node_ts) - 1)] - node_ts[max(k - 1, 0)]) * 0.5
            # Alternating bud orientation around each consecutive node (real Phyllostachys/Bambusa anatomy!)
            bud_ang = a + k * pi + g.uniform(-0.22, 0.22)
            # 5 sculpted anatomical rings per real node (sharp sheath scar + groove + asymmetric raised culm ridge + mid-internode waist):
            # (t_pos, uv_v, rad_scale, lum_mult, tilt_amp, bud_ang)
            s_pre = min(0.0038, dt_span * 0.14)
            s_grv = min(0.0014, dt_span * 0.05)
            s_top = min(0.0022, dt_span * 0.08)
            s_out = min(0.0052, dt_span * 0.18)

            # 1. Lower sheath-scar lip (slightly tilted, warm ochre-brown rim)
            rings_spec.append((max(0.0, tk - s_pre), float(k) - 0.045, 1.045, 0.90, 0.0012, bud_ang))
            # 2. Recessed nodal groove (sheath attachment line)
            rings_spec.append((max(0.0, tk - s_grv), float(k) - 0.012, 1.015, 0.72, 0.0014, bud_ang))
            # 3. Prominent asymmetric raised culm node ridge (strongest bulge on alternating bud side!)
            rings_spec.append((tk,                   float(k) + 0.000, 1.115, 1.18, 0.0016, bud_ang))
            # 4. Upper flare collar (powdery silver-wax ring zone just above/below node!)
            rings_spec.append((min(1.0, tk + s_top), float(k) + 0.032, 1.038, 1.02, 0.0008, bud_ang))
            # 5. Subtle mid-internode waist ring (gives gentle natural botanical concavity & prevents silhouette faceting)
            if k < len(node_ts) - 1:
                t_mid = 0.5 * (tk + float(node_ts[k + 1]))
                rings_spec.append((t_mid, float(k) + 0.500, 0.988, 1.00, 0.0, bud_ang))

        # Emit 16-sided vertex rings with seamless UV wrap (sides+1 vertices per ring so u goes 0.0 -> 1.0 cleanly!)
        first_ring = None
        prev_ring = None
        for r_idx, (t_c, v_uv, r_mul, lum, tilt_amp, bud_ang) in enumerate(rings_spec):
            # Local culm frame
            p_prev = pt(max(0.0, t_c - 0.005))
            p_next = pt(min(1.0, t_c + 0.005))
            tang = unit(p_next - p_prev)
            # Consistent world-aligned radial basis around culm axis
            rx = unit(np.cross(Y, tang)) if abs(tang[1]) < 0.9 else unit(np.cross(X, tang))
            ry = unit(np.cross(tang, rx))

            ring = []
            # Per-internode natural tone shift (breaks up mechanical repetition!)
            node_k = int(max(0, round(v_uv)))
            internode_var = 0.93 + 0.09 * sin(node_k * 1.73 + i * 2.1)
            for j in range(sides + 1):
                u_frac = j / sides
                theta = tau * u_frac
                # Subtle organic elliptical cross-section + asymmetric bud-side nodal swelling!
                ecc = 1.0 + 0.038 * cos(2.0 * theta + i * 1.1 + node_k * 0.4)
                asym_bud = 1.0 + (0.048 * max(0.0, cos(theta - bud_ang)) ** 2.0 if r_mul > 1.05 else 0.0)
                # Subtle rhizome root buttress fluting right at ground flare (t_c < 0.10)
                flute = 1.0 + (0.085 * cos(3.0 * theta + a + 0.6) + 0.055 * sin(5.0 * theta - a)) * max(0.0, (0.105 - t_c) / 0.105)
                # Asymmetric vertical tilt of each node ring around the circumference
                q_t = float(np.clip(t_c + tilt_amp * cos(theta - bud_ang), 0.0, 1.0))
                center = pt(q_t)
                rad = gr(q_t) * r_mul * ecc * asym_bud * flute
                radial = rx * cos(theta) + ry * sin(theta)
                pos = center + radial * rad

                # Clean olive-green bamboo vertex tint — NO crushing to pitch-black at base!
                # Calibrated for GroveAssets FromSRGBColor(ToFColor(false)) -> stay cleanly inside [0.22..0.98]
                base_warm = max(0.0, min(1.0, (q_t - 0.05) * 7.0))
                c = pigment * lum * internode_var * (0.86 + 0.14 * base_warm)
                if age_class == 0:
                    c *= np.array([1.05, 1.08, 0.92])
                elif age_class == 2:
                    c *= np.array([1.12, 1.01, 0.78])
                # Warm ochre tint specifically on sheath-scar & raised node lip (lum != 1.0)
                if r_mul > 1.08:
                    c = c * 0.74 + tint(0xa89b62) * 0.26
                elif lum < 0.80:
                    c = c * 0.56 + tint(0x5c4a2e) * 0.44

                ring.append(m.v(pos, np.clip(c, 0.005, 0.99), 7, (u_frac, v_uv), 0.0))
                if j and prev_ring is not None:
                    m.quad(prev_ring[j - 1], prev_ring[j], ring[j], ring[j - 1])
            if first_ring is None:
                first_ring = ring
            prev_ring = ring

        # Watertight caps at buried base (Z=-90) and upper tip so culms have zero open shells
        bot_center = m.v(pt(0.0), np.clip(pigment * 0.78, 0.005, 0.99), 7, (0.5, -0.98), 0.0)
        top_center = m.v(pt(1.0) + Z * 0.6, np.clip(pigment * 0.92, 0.005, 0.99), 7, (0.5, float(len(node_ts))), 0.0)
        for j in range(1, sides + 1):
            m.indices.append((bot_center, first_ring[j], first_ring[j - 1]))
            m.indices.append((top_center, prev_ring[j - 1], prev_ring[j]))

        # Dry papery sun-bleached straw culm sheaths hugging lowest 1-3 nodes
        sheath_nodes = [0, 1, 2] if age_class == 0 else ([0, 1] if age_class == 1 else [0])
        for sn in sheath_nodes:
            tk = float(node_ts[sn])
            p_n = pt(tk)
            tang = unit(pt(min(1.0, tk + 0.01)) - pt(max(0.0, tk - 0.01)))
            sheath_dir = direction(a + sn * 2.15 + g.uniform(-0.35, 0.35))
            sheath_h = g.uniform(13.0, 20.5) * (1.10 if age_class == 0 else 0.88)
            peel = g.uniform(0.8, 2.1) if age_class > 0 else g.uniform(0.35, 1.1)
            sheath_col = tint(0xc2a878 if age_class == 0 else (0xb29566 if age_class == 1 else 0x9e8256))
            _add_sheath(m, p_n, tang, sheath_dir, gr(tk), sheath_h, peel, sheath_col, seed=7000 + i * 31 + sn)

        # Subtle eroded surface rootlets ONLY on the downhill/outer side of 4 culms (NO 4 uniform dark spider legs!)
        if i in (0, 2, 3, 6):
            t_col = float(np.clip(92.0 / height, 0.075, node_ts[0]))
            p_col = pt(t_col)
            r_col = gr(t_col)
            erode_center = a + g.uniform(-0.45, 0.45)
            for rk in range(3):
                r_ang = erode_center + (rk - 1.0) * g.uniform(0.28, 0.46) + g.uniform(-0.10, 0.10)
                root_col = tint(0x7e6847) * g.uniform(0.90, 1.10)
                _add_eroded_rootlet(m, p_col + Z * g.uniform(0.0, 2.0), direction(r_ang), r_col, root_col, seed=8100 + i * 19 + rk)

        # Slender lower side shoots with curved 5-segment olive bamboo leaves (above node 3)
        for ix in range(2):
            nk = 3 + (i % 3) + ix * 3
            if nk >= len(node_ts) - 2:
                continue
            t_sh = float(node_ts[nk])
            ray = direction(a + 0.9 + ix * 2.45 + g.uniform(-0.2, 0.2))
            start = pt(t_sh) + ray * gr(t_sh)
            tip = start + ray * g.uniform(26.0, 44.0) + Z * g.uniform(22.0, 38.0)
            m.tube([start, (start + tip) * 0.5 + Z * 4.0, tip], [0.62, 0.36, 0.15], pigment, 7, 5, wind=0.18)
            for lf in range(7):
                d_lf = direction(a + 0.3 + ix * 2.45 + (lf - 3.0) * 0.36)
                o_lf = start + (tip - start) * (0.28 + 0.105 * lf)
                col_lf = tint(g.choice([0x5a7e2c, 0x678a32, 0x4b6e26, 0x76963a])) * g.uniform(0.85, 1.12)
                _bamboo_blade(m, o_lf, d_lf, np.cross(Z, d_lf), g.uniform(15.0, 24.0),
                              g.uniform(1.5, 2.2), col_lf, 0.05, 0.28, g)

        # Upper olive-green feathery bamboo crown branches & 5-segment curved lanceolate blades
        for j in range(11):
            t_br = 0.36 + 0.62 * (j + g.uniform(0.1, 0.9)) / 11.0
            origin = pt(t_br)
            d_br = direction(a + 2.4 * j + g.uniform(-0.5, 0.5))
            end = origin + d_br * g.uniform(75.0, 168.0) + Z * g.uniform(16.0, 118.0)
            mid = origin * 0.44 + end * 0.56 + Z * 20.0
            m.tube([origin, mid, end], [1.65, 0.92, 0.22], pigment, 7, 5, wind=0.25)
            b_col = tint(g.choice([0x587628, 0x6c842e, 0x486624, 0x51742b, 0x7b933a])) * g.uniform(0.82, 1.12)
            for k in range(14):
                f_b = g.uniform(0.08, 1.0)
                p_b = (1.0 - f_b) * mid + f_b * end
                ray_b = rotate(Z, g.uniform(-1.45, 1.45)) @ d_br
                _bamboo_blade(m, p_b, ray_b, np.cross(Z, ray_b), g.uniform(22.0, 44.0),
                              g.uniform(2.6, 4.4), b_col * g.uniform(0.84, 1.16), 0.20, 0.66, g)

    return m
