"""N1+ Grass Form 4 — Grass (`tuft`): Rich multi-tier wild tropical trail-verge clump.

Key upgrades for close-up (0.5 m), mid-range (2 m) & establishing (8 m) photorealism:
- 50 lush 9-segment V-folded blades arranged across 4 organic sub-tufts (tall arching core
  34–58 cm, dense mid-tier filler 18–34 cm, weathered dry standing straw & 8 folded broken stalks).
- 12 low curled dry-thatch blades hugging the root crown (Z = 0..15 cm) so the clump integrates
  seamlessly into forest humus & trail verge soil.
- 4 tall slender arching grass seed panicles carrying delicate angled spikelets aloft (45–60 cm).
- Buried root base (Z = -6.0 cm), strict root wind pinning (wind = 0 at Z <= 1.5 cm),
  and canopy radius tightly bounded <= 31.5 cm (preserves 0 rock-overlap clearance).
- Emits kind = 11 (Grass branch in Leaves16.hlsl) reading dedicated 2K parallel-vein N1_Grass_* maps.
- Exports `grass_metrics()` computing exact measured radii, heights & wind-sway clearance.
"""
from random import Random

from geometry import Shape, Z, np, direction, tint, sin, cos, pi, tau

GRASS_KIND = 11


def _up_perp(fwd, lat):
    v = np.cross(lat, fwd)
    n = float(np.linalg.norm(v))
    if n < 1e-6:
        return Z
    v = v / n
    return v if v[2] >= 0.0 else -v


def _add_verge_blade(m, origin, fwd, side, h, span, bow, width, col, twist,
                     broken=False, break_t=0.56, dry=False, thatch=False, g=None):
    ts = [0.0, 0.10, 0.22, 0.34, 0.47, 0.60, 0.72, 0.83, 0.93, 1.0]
    if broken:
        ts = sorted(set([0.0, 0.12, 0.25, max(0.32, break_t - 0.07),
                         break_t, min(0.89, break_t + 0.05), 0.74, 0.85, 0.94, 1.0]))

    lat_amp = g.uniform(-2.0, 2.0) if g else 0.0
    lat_ph = g.uniform(0.0, tau) if g else 0.0
    n_rows = len(ts)
    prev = None

    for j, t in enumerate(ts):
        if thatch:
            fwd_d = span * (0.26 * t + 0.74 * (t ** 1.48))
            up_d = h * (1.20 * t - 0.64 * (t ** 1.92))
        elif not broken or t <= break_t:
            arc = 4.0 * t * (1.0 - t)
            fwd_d = span * (0.16 * t + 0.84 * (t ** 1.80))
            up_d = 1.12 * h * t + bow * arc - (0.18 * h * (t ** 2.65))
        else:
            dt = (t - break_t) / max(0.05, 1.0 - break_t)
            arc_b = 4.0 * break_t * (1.0 - break_t)
            fwd_b = span * (0.16 * break_t + 0.84 * (break_t ** 1.80))
            up_b = 1.12 * h * break_t + bow * arc_b - (0.18 * h * (break_t ** 2.65))
            rem = h * (1.0 - break_t) * 0.78
            fwd_d = fwd_b + rem * (0.58 * dt + 0.14 * dt * dt)
            up_d = max(8.5, up_b - rem * (0.45 * dt + 0.28 * dt * dt))

        sway = side * (lat_amp * (t ** 1.3) * sin(t * 2.3 + lat_ph))
        p = origin + fwd * fwd_d + Z * up_d + sway

        rad = width * (0.62 + 0.48 * sin(pi * (t ** 0.70))) * (1.0 - 0.88 * (t ** 3.1))
        if dry or thatch:
            rad *= 0.82

        tw = twist * (t ** 1.15)
        lat = side * cos(tw) + fwd * sin(tw)
        upv = _up_perp(fwd, lat)
        keel = upv * (rad * 0.44 * (1.0 - 0.68 * t))

        z_above = max(0.0, float(p[2]))
        if z_above <= 1.5 or j <= 2 or thatch:
            wind = 0.0
        else:
            wind = float(min(0.26, 0.26 * ((z_above / max(16.0, h)) ** 1.65)))

        root_ao = 0.34 + 0.66 * min(1.0, (t / 0.42) ** 0.75)
        tip_sun = 1.0 + 0.17 * (t ** 1.75)
        c_mid = np.clip(col * root_ao * tip_sun, 0.005, 0.99)
        c_l = np.clip(c_mid * 0.86, 0.005, 0.99)
        c_r = np.clip(c_mid * 1.11, 0.005, 0.99)
        if broken and t > break_t:
            crease = max(0.0, 1.0 - abs(t - break_t) * 15.0)
            dmix = min(0.62, (t - break_t) * 1.05)
            straw = tint(0xc4a254)
            c_mid = np.clip(c_mid * (1.0 - dmix) + straw * dmix + 0.05 * crease, 0.005, 0.99)
            c_l = np.clip(c_l * (1.0 - dmix) + straw * dmix, 0.005, 0.99)
            c_r = np.clip(c_r * (1.0 - dmix) + straw * dmix, 0.005, 0.99)

        if j < n_rows - 1:
            v_l = m.v(p - lat * rad + keel, c_l,   GRASS_KIND, (0.0, t), wind)
            v_c = m.v(p - keel * 0.46,      c_mid, GRASS_KIND, (0.5, t), wind)
            v_r = m.v(p + lat * rad + keel, c_r,   GRASS_KIND, (1.0, t), wind)
            if prev is not None:
                m.quad(prev[0], prev[1], v_c, v_l)
                m.quad(prev[1], prev[2], v_r, v_c)
            prev = (v_l, v_c, v_r)
        else:
            v_tip = m.v(p, np.clip(c_mid * 1.06, 0.005, 0.99), GRASS_KIND, (0.5, 1.0), wind)
            if prev is not None:
                m.indices.append((prev[0], prev[1], v_tip))
                m.indices.append((prev[1], prev[2], v_tip))


def _add_verge_plume(m, origin, fwd, side, h, span, col_stalk, col_seed, g):
    """Tall slender arching trail-verge grass seed plume with feathery alternating spikelets."""
    ts = [0.0, 0.16, 0.34, 0.52, 0.68, 0.82, 0.92, 1.0]
    pts = []
    winds = []
    prev = None
    for k, t in enumerate(ts):
        fwd_d = span * (0.12 * t + 0.88 * (t ** 1.92))
        up_d = h * (1.14 * t - 0.22 * (t ** 2.35))
        mid = origin + fwd * fwd_d + Z * up_d
        pts.append(mid)
        z_above = max(0.0, float(mid[2]))
        wind = 0.0 if (z_above <= 1.5 or k <= 2) else float(min(0.28, 0.28 * ((z_above / max(18.0, h)) ** 1.65)))
        winds.append(wind)

        w = 0.28 * (1.0 - 0.55 * t)
        root_ao = 0.38 + 0.62 * min(1.0, t / 0.35)
        c = np.clip(col_stalk * root_ao, 0.005, 0.99)
        v_l = m.v(mid - side * w, c * 0.90, GRASS_KIND, (0.24, t), wind)
        v_r = m.v(mid + side * w, c * 1.08, GRASS_KIND, (0.76, t), wind)
        if prev is not None:
            m.quad(prev[0], prev[1], v_r, v_l)
        prev = (v_l, v_r)

    for s_idx in range(9):
        frac = 0.58 + 0.40 * (s_idx / 8.0)
        idx = min(len(pts) - 2, int(frac * (len(pts) - 1)))
        local_f = frac * (len(pts) - 1) - idx
        anchor = pts[idx] * (1.0 - local_f) + pts[idx + 1] * local_f
        wind_s = winds[idx] * (1.0 - local_f) + winds[idx + 1] * local_f
        sgn = 1.0 if (s_idx % 2 == 0) else -1.0
        tang = pts[min(len(pts) - 1, idx + 1)] - pts[max(0, idx)]
        tn = float(np.linalg.norm(tang))
        tang = tang / tn if tn > 1e-5 else Z
        sp_dir = tang * 0.65 + side * (sgn * g.uniform(0.45, 0.72)) - Z * g.uniform(0.06, 0.24)
        sp_dir = sp_dir / max(1e-5, float(np.linalg.norm(sp_dir)))
        sp_lat = np.cross(sp_dir, fwd)
        ln = float(np.linalg.norm(sp_lat))
        sp_lat = sp_lat / ln if ln > 1e-5 else side
        sp_len = g.uniform(2.4, 4.2) * (1.18 - 0.36 * (s_idx / 8.0))
        sp_w = g.uniform(0.38, 0.62)
        sc = np.clip(col_seed * g.uniform(0.88, 1.12), 0.005, 0.99)

        p0 = anchor
        pm = anchor + sp_dir * (sp_len * 0.46)
        p1 = anchor + sp_dir * sp_len
        i0 = m.v(p0, sc * 0.85, GRASS_KIND, (0.5, 0.82), wind_s)
        il = m.v(pm - sp_lat * sp_w, sc, GRASS_KIND, (0.14, 0.90), wind_s)
        ir = m.v(pm + sp_lat * sp_w, np.clip(sc * 1.12, 0.005, 0.99), GRASS_KIND, (0.86, 0.90), wind_s)
        i1 = m.v(p1, np.clip(sc * 1.16, 0.005, 0.99), GRASS_KIND, (0.5, 0.99), wind_s)
        m.indices.append((i0, il, i1))
        m.indices.append((i0, i1, ir))


def tuft():
    """Form 4: Rich multi-tier wild tropical trail-verge grass clump (~31 cm radius, 16–58 cm tall)."""
    m = Shape()
    g = Random(30914)

    tufts = [
        np.array([0.0, 0.0, 0.0]),
        np.array([6.8, 3.6, 0.0]),
        np.array([-6.2, -4.2, 0.0]),
        np.array([-2.8, 5.4, 0.0]),
    ]
    greens = [0x4c6f28, 0x5c7f30, 0x406222, 0x6b8a36, 0x76923e, 0x395a1e]
    dries = [0xbe9d52, 0xaa8842, 0x987638, 0xc9a85e]
    thatch_pal = [0x886a38, 0x74582e, 0x9a7b42, 0x6a5028]
    dry_ids = {3, 10, 17, 24, 31, 38, 44, 48}
    broken_ids = {6, 13, 20, 27, 34, 40, 46, 49}

    for k in range(50):
        sc = tufts[k % 4]
        a = k * 2.39996 + g.uniform(-0.30, 0.30)
        r_off = g.uniform(1.0, 7.6)
        origin = sc + direction(a) * r_off - Z * 6.0
        out_xy = origin[:2]
        out_ang = float(np.arctan2(out_xy[1], out_xy[0])) if np.linalg.norm(out_xy) > 0.5 else a
        fwd = direction(out_ang + g.uniform(-0.55, 0.55))
        side = np.cross(Z, fwd)

        is_dry = k in dry_ids
        is_broken = (not is_dry) and (k in broken_ids)
        if is_dry:
            col = tint(g.choice(dries))
            h = g.uniform(22.0, 42.0)
            span = g.uniform(9.5, 16.5)
            bow = g.uniform(4.5, 10.5)
            width = g.uniform(0.52, 0.88)
        else:
            col = tint(g.choice(greens))
            tier = k % 3
            if tier == 0:
                h = g.uniform(36.0, 56.0)
                span = g.uniform(8.5, 17.0)
            elif tier == 1:
                h = g.uniform(24.0, 38.0)
                span = g.uniform(8.0, 15.5)
            else:
                h = g.uniform(16.0, 26.0)
                span = g.uniform(6.5, 13.5)
            bow = g.uniform(6.0, 13.5)
            width = g.uniform(0.58, 1.15)

        twist = g.uniform(-1.05, 1.05)
        break_t = g.uniform(0.45, 0.66)
        _add_verge_blade(m, origin, fwd, side, h, span, bow, width, col, twist,
                         broken=is_broken, break_t=break_t, dry=is_dry, thatch=False, g=g)

    # 12 low curled dry-thatch blades grounding the verge clump into trail soil
    for k in range(12):
        a = k * 2.39996 + 0.5 + g.uniform(-0.30, 0.30)
        away = direction(a)
        side = np.cross(Z, away)
        origin = away * g.uniform(3.2, 10.0) - Z * 4.8
        _add_verge_blade(m, origin, away, side, h=g.uniform(9.5, 15.5), span=g.uniform(9.5, 15.5),
                         bow=3.0, width=g.uniform(0.54, 0.90), col=tint(g.choice(thatch_pal)),
                         twist=g.uniform(-1.15, 1.15), dry=True, thatch=True, g=g)

    # 4 tall feathery arching seed plumes rising naturally out of the verge clump
    for p_i in range(4):
        a = p_i * 1.58 + 0.4 + g.uniform(-0.25, 0.25)
        away = direction(a)
        side = np.cross(Z, away)
        origin = tufts[p_i % 4] + away * g.uniform(1.0, 4.2) - Z * 6.0
        _add_verge_plume(
            m, origin, away, side,
            h=g.uniform(50.0, 64.0),
            span=g.uniform(9.0, 15.5),
            col_stalk=tint(0x6b8238),
            col_seed=tint(0xc9b06a),
            g=g,
        )

    return m


def grass_metrics():
    """Return exact measured radii, heights & wind-sway clearance (cm) for all 4 N1 grass species."""
    import montane
    import valley

    specs = [
        ("FineGrass", montane.meadow),
        ("Sedge", lambda: valley.sedge(0)),
        ("ShadeGrass", lambda: valley.sedge(1)),
        ("Grass", tuft),
    ]
    out = {}
    for name, fn in specs:
        v, f = fn().finish()
        xy = np.linalg.norm(v[:, :2], axis=1)
        z = v[:, 2]
        wind = v[:, 9]
        root_mask = z <= -0.5
        base_r = float(xy[root_mask].max()) if np.any(root_mask) else 0.0
        canopy_r = float(xy.max())
        max_h = float(z.max())
        min_z = float(z.min())
        max_wind = float(wind.max())
        sway_extra_cm = round(max_h * 0.22 * max(0.25, max_wind) + 4.0, 1)
        out[name] = {
            "verts": int(len(v)),
            "tris": int(len(f)),
            "kinds": np.unique(v[:, 8]).astype(int).tolist(),
            "base_radius_cm": round(base_r, 2),
            "canopy_radius_cm": round(canopy_r, 2),
            "height_cm": round(max_h, 2),
            "buried_z_min_cm": round(min_z, 2),
            "root_wind_max_at_z_le_0": round(float(wind[z <= 0.5].max()) if np.any(z <= 0.5) else 0.0, 4),
            "max_wind_weight": round(max_wind, 3),
            "wind_sway_extra_cm": sway_extra_cm,
            "recommended_rock_clearance_cm": round(canopy_r + sway_extra_cm, 1),
        }
    return out
