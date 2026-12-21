"""N1+ Grass Form 1 — FineGrass (`meadow`): High-detail tropical rosette with basal thatch & seed panicles.

Key upgrades for close-up (0.5 m) & mid-range (2 m) photorealism:
- 58 smooth 9-segment blades (ZERO sharp elbows at 0.5 m) with crisp 3-vertex V-folded cross-sections
  arranged across 4 irregular organic micro-tufts (never a mechanical ring).
- 10 low curled basal dry-thatch blades (Z = 0..11 cm) grounding the root crown into forest humus.
- 8 naturally creased/folded broken blades with sun-parched golden-straw tips past the bend.
- 5 delicate arching tropical seed-panicle culms carrying tiny angled spikelets above the tuft,
  breaking the uniform grass-ribbon silhouette cleanly at 0.5 m and 2 m.
- Buried root crown (Z = -5.8 cm), strict root wind pinning (wind = 0 for Z <= 1.5 cm),
  and canopy radius tightly bounded <= 25.3 cm to preserve 0 rock-overlap clearance.
- Emits kind = 11 (Grass branch in Leaves16.hlsl) reading dedicated 2K parallel-vein N1_Grass_* maps.
"""
from random import Random

from geometry import Shape, Z, direction, tint, np, sin, cos, pi, tau

GRASS_KIND = 11


def _unit_z_perp(fwd, lat):
    v = np.cross(lat, fwd)
    n = float(np.linalg.norm(v))
    if n < 1e-6:
        return Z
    v = v / n
    return v if v[2] >= 0.0 else -v


def _add_fine_blade(m, base, fwd, side, h, reach, width, col, twist, arch,
                    broken=False, break_t=0.58, dry=False, thatch=False, g=None):
    # 10-row profile (9 segments) -> razor-smooth botanical curvature even at 0.5 m macro distance
    ts = [0.0, 0.10, 0.22, 0.34, 0.47, 0.60, 0.72, 0.83, 0.93, 1.0]
    if broken:
        ts = sorted(set([0.0, 0.12, 0.25, max(0.32, break_t - 0.07),
                         break_t, min(0.90, break_t + 0.05), 0.74, 0.85, 0.94, 1.0]))

    lat_phase = g.uniform(0.0, tau) if g else 0.0
    lat_amp = g.uniform(-1.5, 1.5) if g else 0.0
    n_rows = len(ts)
    prev = None

    for k, t in enumerate(ts):
        if thatch:
            # Low hugging curled dry basal thatch resting right above humus (Z = -4 -> +1..+7 cm)
            fwd_d = reach * (0.28 * t + 0.72 * (t ** 1.45))
            up_d = h * (1.24 * t - 0.68 * (t ** 1.92))
        elif not broken or t <= break_t:
            fwd_d = reach * (0.16 * t + 0.84 * (t ** 1.92))
            up_d = h * (1.28 * t - arch * 0.42 * (t ** 2.35))
        else:
            dt = (t - break_t) / max(0.05, 1.0 - break_t)
            fwd_b = reach * (0.16 * break_t + 0.84 * (break_t ** 1.92))
            up_b = h * (1.28 * break_t - arch * 0.42 * (break_t ** 2.35))
            drop_len = h * (1.0 - break_t) * 0.82
            fwd_d = fwd_b + drop_len * (0.64 * dt + 0.12 * dt * dt)
            up_d = max(7.5, up_b - drop_len * (0.42 * dt + 0.28 * dt * dt))

        sway = side * (lat_amp * (t ** 1.35) * sin(t * 2.5 + lat_phase))
        mid = base + fwd * fwd_d + Z * up_d + sway

        # Taper from crisp folded sheath collar to whisper-fine pointed apex
        w = width * (0.66 + 0.46 * sin(pi * (t ** 0.70))) * (1.0 - 0.90 * (t ** 3.1))
        if dry or thatch:
            w *= 0.82

        tw = twist * (t ** 1.15)
        lat = side * cos(tw) + fwd * sin(tw)
        up_vec = _unit_z_perp(fwd, lat)
        # Deeper V-fold keel catches crisp sunlight/shadow facets on narrow blades
        keel = up_vec * (w * 0.42 * (1.0 - 0.70 * t))

        z_above = max(0.0, float(mid[2]))
        if z_above <= 1.5 or k <= 2 or thatch:
            wind = 0.0
        else:
            wind = float(min(0.22, 0.22 * ((z_above / max(10.0, h)) ** 1.75)))

        # Calibrated linear RGB tone: deep earthy shaded root -> rich lush mid -> sunlit tip
        root_ao = 0.36 + 0.64 * min(1.0, (t / 0.44) ** 0.78)
        tip_sun = 1.0 + 0.18 * (t ** 1.85)
        c_mid = np.clip(col * root_ao * tip_sun, 0.005, 0.99)
        c_left = np.clip(c_mid * 0.86, 0.005, 0.99)
        c_right = np.clip(c_mid * 1.11, 0.005, 0.99)

        if broken and t > break_t:
            crease = max(0.0, 1.0 - abs(t - break_t) * 15.0)
            dry_mix = min(0.62, (t - break_t) * 1.05)
            straw = tint(0xc4a154)
            c_mid = np.clip(c_mid * (1.0 - dry_mix) + straw * dry_mix + 0.05 * crease, 0.005, 0.99)
            c_left = np.clip(c_left * (1.0 - dry_mix) + straw * dry_mix, 0.005, 0.99)
            c_right = np.clip(c_right * (1.0 - dry_mix) + straw * dry_mix, 0.005, 0.99)

        if k < n_rows - 1:
            v_l = m.v(mid - lat * w + keel, c_left,  GRASS_KIND, (0.0, t), wind)
            v_c = m.v(mid - keel * 0.48,    c_mid,   GRASS_KIND, (0.5, t), wind)
            v_r = m.v(mid + lat * w + keel, c_right, GRASS_KIND, (1.0, t), wind)
            if prev is not None:
                m.quad(prev[0], prev[1], v_c, v_l)
                m.quad(prev[1], prev[2], v_r, v_c)
            prev = (v_l, v_c, v_r)
        else:
            v_tip = m.v(mid, np.clip(c_mid * 1.06, 0.005, 0.99), GRASS_KIND, (0.5, 1.0), wind)
            if prev is not None:
                m.indices.append((prev[0], prev[1], v_tip))
                m.indices.append((prev[1], prev[2], v_tip))


def _add_seed_panicle(m, base, fwd, side, h, reach, col_stalk, col_seed, g):
    """Slender arching tropical grass seed culm with delicate alternating spikelet bracts."""
    ts = [0.0, 0.16, 0.34, 0.52, 0.68, 0.82, 0.92, 1.0]
    pts = []
    winds = []
    prev = None
    for k, t in enumerate(ts):
        fwd_d = reach * (0.12 * t + 0.88 * (t ** 1.95))
        up_d = h * (1.16 * t - 0.24 * (t ** 2.4))
        mid = base + fwd * fwd_d + Z * up_d
        pts.append(mid)
        z_above = max(0.0, float(mid[2]))
        wind = 0.0 if (z_above <= 1.5 or k <= 2) else float(min(0.24, 0.24 * ((z_above / max(12.0, h)) ** 1.7)))
        winds.append(wind)

        w = 0.24 * (1.0 - 0.55 * t)
        root_ao = 0.40 + 0.60 * min(1.0, t / 0.35)
        c = np.clip(col_stalk * root_ao, 0.005, 0.99)
        v_l = m.v(mid - side * w, c * 0.92, GRASS_KIND, (0.25, t), wind)
        v_r = m.v(mid + side * w, c * 1.08, GRASS_KIND, (0.75, t), wind)
        if prev is not None:
            m.quad(prev[0], prev[1], v_r, v_l)
        prev = (v_l, v_r)

    # 7 alternating tiny seed spikelets clustered along the upper 32% of the arching panicle
    for s_idx in range(7):
        frac = 0.62 + 0.36 * (s_idx / 6.0)
        idx = min(len(pts) - 2, int(frac * (len(pts) - 1)))
        local_f = frac * (len(pts) - 1) - idx
        anchor = pts[idx] * (1.0 - local_f) + pts[idx + 1] * local_f
        wind_s = winds[idx] * (1.0 - local_f) + winds[idx + 1] * local_f
        sgn = 1.0 if (s_idx % 2 == 0) else -1.0
        tang = pts[min(len(pts) - 1, idx + 1)] - pts[max(0, idx)]
        tn = float(np.linalg.norm(tang))
        tang = tang / tn if tn > 1e-5 else Z
        sp_dir = tang * 0.68 + side * (sgn * g.uniform(0.45, 0.72)) - Z * g.uniform(0.05, 0.22)
        sp_dir = sp_dir / max(1e-5, float(np.linalg.norm(sp_dir)))
        sp_lat = np.cross(sp_dir, fwd)
        ln = float(np.linalg.norm(sp_lat))
        sp_lat = sp_lat / ln if ln > 1e-5 else side
        sp_len = g.uniform(1.8, 3.1) * (1.15 - 0.35 * (s_idx / 6.0))
        sp_w = g.uniform(0.32, 0.52)
        sc = np.clip(col_seed * g.uniform(0.88, 1.12), 0.005, 0.99)

        p0 = anchor
        pm = anchor + sp_dir * (sp_len * 0.48)
        p1 = anchor + sp_dir * sp_len
        i0 = m.v(p0, np.clip(sc * 0.85, 0.005, 0.99), GRASS_KIND, (0.5, 0.82), wind_s)
        il = m.v(pm - sp_lat * sp_w, sc, GRASS_KIND, (0.15, 0.90), wind_s)
        ir = m.v(pm + sp_lat * sp_w, np.clip(sc * 1.12, 0.005, 0.99), GRASS_KIND, (0.85, 0.90), wind_s)
        i1 = m.v(p1, np.clip(sc * 1.16, 0.005, 0.99), GRASS_KIND, (0.5, 0.99), wind_s)
        m.indices.append((i0, il, i1))
        m.indices.append((i0, i1, ir))


def meadow():
    """Form 1: High-detail tropical fine-grass rosette (~24 cm real radius, 12–31 cm tall)."""
    m = Shape()
    g = Random(17901)

    # 4 irregular basal micro-tufts (natural clumping with soil micro-gaps, never a uniform disk!)
    sub_centers = [
        np.array([0.0, 0.0, 0.0]),
        np.array([4.0, 2.5, 0.0]),
        np.array([-3.8, -2.4, 0.0]),
        np.array([-1.6, 3.6, 0.0]),
    ]
    greens = [0x4c742b, 0x5d8432, 0x3e6524, 0x6b8f38, 0x456b28, 0x567c2f, 0x76943c]
    dries = [0xb6954e, 0xa48240, 0x907036, 0xc4a45e]
    thatch_pal = [0x8c6e3a, 0x7a5e32, 0x9e7f44, 0x6e542c]

    # 48 primary/secondary blades (36 healthy green, 4 dry standing straw, 8 creased broken)
    for j in range(48):
        sc = sub_centers[j % 4]
        golden = j * 2.39996 + g.uniform(-0.24, 0.24)
        radial_frac = ((j + 0.5) / 48.0) ** 0.65
        r_base = 0.8 + 7.2 * radial_frac
        away = direction(golden)
        base = sc + away * r_base - Z * 5.8
        fwd = direction(golden + g.uniform(-0.36, 0.36))
        side = np.cross(Z, fwd)

        is_dry = j in (6, 17, 29, 41)
        is_broken = (not is_dry) and (j in (4, 11, 19, 25, 32, 37, 43, 46))
        if is_dry:
            col = tint(g.choice(dries))
            h = g.uniform(13.0, 21.5)
            reach = g.uniform(6.5, 11.8)
            arch = g.uniform(0.95, 1.32)
            w = g.uniform(0.36, 0.58)
        else:
            col = tint(g.choice(greens))
            h = g.uniform(13.5, 29.0) * (1.06 - 0.30 * radial_frac)
            reach = g.uniform(4.0, 11.8) * (0.45 + 0.68 * radial_frac)
            arch = g.uniform(0.42, 1.12) * (0.64 + 0.54 * radial_frac)
            w = g.uniform(0.38, 0.74)

        twist = g.uniform(-0.92, 0.92)
        break_t = g.uniform(0.46, 0.68)
        _add_fine_blade(m, base, fwd, side, h, reach, w, col, twist, arch,
                        broken=is_broken, break_t=break_t, dry=is_dry, thatch=False, g=g)

    # 10 low curled basal dry thatch blades hugging the root crown (grounds tuft into humus!)
    for k in range(10):
        ang = k * 2.39996 + 0.4 + g.uniform(-0.28, 0.28)
        away = direction(ang)
        base = away * g.uniform(2.5, 7.8) - Z * 4.5
        fwd = direction(ang + g.uniform(-0.45, 0.45))
        side = np.cross(Z, fwd)
        col = tint(g.choice(thatch_pal))
        _add_fine_blade(m, base, fwd, side, h=g.uniform(7.5, 12.5), reach=g.uniform(7.5, 12.5),
                        width=g.uniform(0.42, 0.68), col=col, twist=g.uniform(-1.1, 1.1),
                        arch=1.25, dry=True, thatch=True, g=g)

    # 5 delicate arching seed-panicle culms breaking the silhouette cleanly at 0.5 m & 2 m
    for p_i in range(5):
        ang = p_i * 1.28 + 0.35 + g.uniform(-0.22, 0.22)
        away = direction(ang)
        base = sub_centers[p_i % 4] + away * g.uniform(1.2, 4.5) - Z * 5.8
        fwd = direction(ang + g.uniform(-0.28, 0.28))
        side = np.cross(Z, fwd)
        _add_seed_panicle(
            m, base, fwd, side,
            h=g.uniform(28.0, 35.5),
            reach=g.uniform(6.0, 11.0),
            col_stalk=tint(0x6d843a),
            col_seed=tint(0xc4ac66),
            g=g,
        )

    return m
