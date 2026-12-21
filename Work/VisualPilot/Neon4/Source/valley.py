"""N1+ Grass Forms 2 & 3 — Sedge (`sedge(0)`), Pleated ShadeGrass (`sedge(1)`), & Reed (`sedge(2)`).

Key upgrades for close-up (0.5 m) & mid-range (2 m) photorealism:
- `sedge(0)` (Sedge — #1 most common grass in plot):
    * 42 lush cascading blades (9 segments each), with TRUE 5-vertex M/W-keeled botanical cross-section
      on the 20 primary broad sedge blades (deep central V-trough + twin raised longitudinal ridges!)
      that catches crisp grazing sunlight/shadow facets.
    * 10 low curled basal dry-straw thatch blades grounding the clump crown into soil.
    * 3 authentic tropical Cyperus umbrella-sedge seed stalks with radiating star-bracts & spikelets!
    * Canopy radius tightly bounded <= 36.1 cm (preserves 0 rock-overlap clearance).
- `sedge(1)` (ShadeGrass — Tropical Pleated Palm-Grass / Setaria palmifolia):
    * Completely replaces flat stiff 3-vert spears with 28 rich 5-vertex-wide LONGITUDINALLY PLEATED
      corrugated blades (9 segments each), pinched sheathing base swelling into a gracefully draped,
      wavy-margined lance-ovate blade with realistic gravity arch and twist!
    * 8 low curled weathered basal leaves grounding the crown into forest humus.
    * Deep velvety rainforest emerald-jade palette (zero plastic lime glare!).
    * Canopy radius tightly bounded <= 32.6 cm (preserves 0 rock-overlap clearance).
- Emits kind = 11 (Grass branch in Leaves16.hlsl) reading dedicated 2K parallel-vein N1_Grass_* maps.
"""
from random import Random

from geometry import Shape, X, Y, Z, np, direction, tint, sin, cos, pi, tau

GRASS_KIND = 11


def _up_perp(fwd, lat):
    v = np.cross(lat, fwd)
    n = float(np.linalg.norm(v))
    if n < 1e-6:
        return Z
    v = v / n
    return v if v[2] >= 0.0 else -v


def _add_sedge_blade(m, foot, away, side, h, reach, w_max, curl, twist, col,
                     five_vert=False, broken=False, break_t=0.58, dry=False, thatch=False, g=None):
    """Crisp 9-segment tropical sedge blade (3-vert V-keel or 5-vert true Cyperus M-fold)."""
    ts = [0.0, 0.10, 0.22, 0.34, 0.47, 0.60, 0.72, 0.83, 0.93, 1.0]
    if broken:
        ts = sorted(set([0.0, 0.12, 0.25, max(0.33, break_t - 0.07),
                         break_t, min(0.89, break_t + 0.05), 0.75, 0.86, 0.94, 1.0]))

    sway_sign = g.uniform(-1.0, 1.0) if g else 0.0
    n_rows = len(ts)
    prev = None

    for row, t in enumerate(ts):
        if thatch:
            fwd_d = reach * (0.26 * t + 0.74 * (t ** 1.48))
            up_d = h * (1.22 * t - 0.65 * (t ** 1.92))
        elif not broken or t <= break_t:
            fwd_d = reach * (0.15 * t + 0.85 * (t ** 1.75))
            up_d = h * (1.28 * t - curl * 0.46 * (t ** 2.35))
        else:
            dt = (t - break_t) / max(0.05, 1.0 - break_t)
            fwd_b = reach * (0.15 * break_t + 0.85 * (break_t ** 1.75))
            up_b = h * (1.28 * break_t - curl * 0.46 * (break_t ** 2.35))
            rem = h * (1.0 - break_t) * 0.80
            fwd_d = fwd_b + rem * (0.64 * dt + 0.14 * dt * dt)
            up_d = max(8.0, up_b - rem * (0.44 * dt + 0.26 * dt * dt))

        lat_drift = side * (h * 0.062 * sin(2.7 * t) * t * sway_sign)
        mid = foot + away * fwd_d + Z * up_d + lat_drift

        width = w_max * (0.76 + 0.30 * sin(pi * (t ** 0.64))) * (1.0 - 0.88 * (t ** 2.65))
        if dry or thatch:
            width *= 0.84

        tw = twist * (t ** 1.18)
        lat = side * cos(tw) + away * sin(tw)
        upv = _up_perp(away, lat)
        keel = upv * (width * 0.46 * (1.0 - 0.66 * t))

        z_above = max(0.0, float(mid[2]))
        if z_above <= 1.5 or row <= 2 or thatch:
            wind = 0.0
        else:
            wind = float(min(0.25, 0.25 * ((z_above / max(12.0, h)) ** 1.72)))

        root_ao = 0.35 + 0.65 * min(1.0, (t / 0.42) ** 0.75)
        sun_tip = 1.0 + 0.17 * (t ** 1.75)
        c_mid = np.clip(col * root_ao * sun_tip, 0.005, 0.99)
        if broken and t > break_t:
            crease = max(0.0, 1.0 - abs(t - break_t) * 15.0)
            dmix = min(0.62, (t - break_t) * 1.05)
            straw = tint(0xc29e52)
            c_mid = np.clip(c_mid * (1.0 - dmix) + straw * dmix + 0.05 * crease, 0.005, 0.99)

        if row < n_rows - 1:
            if five_vert:
                # Authentic M-keeled Cyperus cross-section: recessed central V-channel,
                # twin raised lateral longitudinal ridges, slightly drooping sharp margins!
                pts = [
                    mid - lat * width + keel * 0.18,
                    mid - lat * (width * 0.48) + keel * 0.82,
                    mid - keel * 0.56,
                    mid + lat * (width * 0.48) + keel * 0.82,
                    mid + lat * width + keel * 0.18,
                ]
                mults = (0.88, 1.09, 0.84, 1.11, 0.90)
                us = (0.0, 0.26, 0.50, 0.74, 1.0)
                ring = [m.v(p, np.clip(c_mid * k_m, 0.005, 0.99), GRASS_KIND, (u_v, t), wind)
                        for p, k_m, u_v in zip(pts, mults, us)]
                if prev is not None:
                    for i in range(4):
                        m.quad(prev[i], prev[i + 1], ring[i + 1], ring[i])
                prev = ring
            else:
                v_l = m.v(mid - lat * width + keel, np.clip(c_mid * 0.88, 0.005, 0.99), GRASS_KIND, (0.0, t), wind)
                v_c = m.v(mid - keel * 0.48,        c_mid,                             GRASS_KIND, (0.5, t), wind)
                v_r = m.v(mid + lat * width + keel, np.clip(c_mid * 1.10, 0.005, 0.99), GRASS_KIND, (1.0, t), wind)
                if prev is not None:
                    m.quad(prev[0], prev[1], v_c, v_l)
                    m.quad(prev[1], prev[2], v_r, v_c)
                prev = (v_l, v_c, v_r)
        else:
            v_tip = m.v(mid, np.clip(c_mid * 1.06, 0.005, 0.99), GRASS_KIND, (0.5, 1.0), wind)
            if prev is not None:
                for i in range(len(prev) - 1):
                    m.indices.append((prev[i], prev[i + 1], v_tip))


def _add_cyperus_umbrella(m, foot, away, side, h, reach, col_stalk, col_bract, col_seed, g):
    """Authentic tropical Cyperus sedge flower culm with radiating star-bracts & seed cluster."""
    ts = [0.0, 0.20, 0.42, 0.64, 0.84, 1.0]
    prev = None
    top_pt = None
    top_wind = 0.22
    for row, t in enumerate(ts):
        fwd_d = reach * (0.12 * t + 0.88 * (t ** 1.8))
        up_d = h * (1.10 * t - 0.16 * (t ** 2.2))
        mid = foot + away * fwd_d + Z * up_d
        z_above = max(0.0, float(mid[2]))
        wind = 0.0 if (z_above <= 1.5 or row <= 1) else float(min(0.24, 0.24 * ((z_above / max(15.0, h)) ** 1.65)))
        w = 0.34 * (1.0 - 0.35 * t)
        root_ao = 0.38 + 0.62 * min(1.0, t / 0.35)
        c = np.clip(col_stalk * root_ao, 0.005, 0.99)
        v_l = m.v(mid - side * w, c * 0.90, GRASS_KIND, (0.22, t), wind)
        v_r = m.v(mid + side * w, c * 1.08, GRASS_KIND, (0.78, t), wind)
        if prev is not None:
            m.quad(prev[0], prev[1], v_r, v_l)
        prev = (v_l, v_r)
        top_pt = mid
        top_wind = wind

    # 5 radiating leafy star-bracts emerging from the umbel head
    for b_i in range(5):
        ba = b_i * (tau / 5.0) + g.uniform(-0.22, 0.22)
        bd = direction(ba)
        bs = np.cross(Z, bd)
        b_len = g.uniform(5.2, 8.8)
        b_w = g.uniform(0.44, 0.68)
        b_drop = g.uniform(0.6, 2.2)
        bc = np.clip(col_bract * g.uniform(0.90, 1.12), 0.005, 0.99)
        p0 = top_pt
        p1 = top_pt + bd * (b_len * 0.45) + Z * (0.7 - 0.2 * b_drop)
        p2 = top_pt + bd * b_len - Z * b_drop
        i0 = m.v(p0, bc * 0.85, GRASS_KIND, (0.5, 0.12), top_wind)
        il = m.v(p1 - bs * b_w, bc, GRASS_KIND, (0.08, 0.55), top_wind)
        ir = m.v(p1 + bs * b_w, np.clip(bc * 1.10, 0.005, 0.99), GRASS_KIND, (0.92, 0.55), top_wind)
        i2 = m.v(p2, np.clip(bc * 1.12, 0.005, 0.99), GRASS_KIND, (0.5, 0.98), top_wind)
        m.indices.append((i0, il, i2))
        m.indices.append((i0, i2, ir))

    # 4 compact golden-tan spikelets perched right in the star-bract center
    for sp_i in range(4):
        sa = sp_i * (tau / 4.0) + 0.4
        sd = direction(sa) * 0.55 + Z * 0.84
        sd = sd / float(np.linalg.norm(sd))
        sl = np.cross(Z, direction(sa))
        slen = g.uniform(2.0, 3.2)
        sc = np.clip(col_seed * g.uniform(0.88, 1.12), 0.005, 0.99)
        p0 = top_pt + Z * 0.15
        pm = p0 + sd * (slen * 0.5)
        p1 = p0 + sd * slen
        i0 = m.v(p0, sc * 0.86, GRASS_KIND, (0.5, 0.82), top_wind)
        il = m.v(pm - sl * 0.46, sc, GRASS_KIND, (0.15, 0.91), top_wind)
        ir = m.v(pm + sl * 0.46, np.clip(sc * 1.12, 0.005, 0.99), GRASS_KIND, (0.85, 0.91), top_wind)
        i1 = m.v(p1, np.clip(sc * 1.15, 0.005, 0.99), GRASS_KIND, (0.5, 0.99), top_wind)
        m.indices.append((i0, il, i1))
        m.indices.append((i0, i1, ir))


def _add_pleated_shade_blade(m, foot, away, side, h, reach, w_max, curl, twist, col,
                             broken=False, break_t=0.58, dry=False, thatch=False, g=None):
    """5-vertex longitudinally pleated tropical palm-grass / Setaria palmifolia blade.

    Eliminates stiff triangular spears: pinched narrow petiole-like base swells into a lush
    5-vertex accordion-pleated lance-ovate blade with wavy margins & graceful gravity droop!
    """
    ts = [0.0, 0.10, 0.21, 0.33, 0.46, 0.59, 0.72, 0.84, 0.93, 1.0]
    if broken:
        ts = sorted(set([0.0, 0.12, 0.25, max(0.34, break_t - 0.07),
                         break_t, min(0.89, break_t + 0.05), 0.75, 0.86, 0.94, 1.0]))

    wave_ph = g.uniform(0.0, tau) if g else 0.0
    wave_freq = g.uniform(8.0, 11.5) if g else 9.0
    sway_sign = g.uniform(-1.0, 1.0) if g else 0.0
    n_rows = len(ts)
    prev = None

    for row, t in enumerate(ts):
        if thatch:
            fwd_d = reach * (0.26 * t + 0.74 * (t ** 1.45))
            up_d = h * (1.20 * t - 0.64 * (t ** 1.90))
        elif not broken or t <= break_t:
            # Graceful tropical S-curve drape: rises cleanly to 24..31 cm, then arches gracefully outward!
            fwd_d = reach * (0.14 * t + 0.86 * (t ** 1.65))
            up_d = h * (1.36 * t - curl * 0.48 * (t ** 2.25))
        else:
            dt = (t - break_t) / max(0.05, 1.0 - break_t)
            fwd_b = reach * (0.14 * break_t + 0.86 * (break_t ** 1.65))
            up_b = h * (1.36 * break_t - curl * 0.48 * (break_t ** 2.25))
            rem = h * (1.0 - break_t) * 0.78
            fwd_d = fwd_b + rem * (0.62 * dt + 0.14 * dt * dt)
            up_d = max(8.0, up_b - rem * (0.46 * dt + 0.26 * dt * dt))

        lat_drift = side * (h * 0.075 * sin(2.9 * t + 0.4) * t * sway_sign)
        mid = foot + away * fwd_d + Z * up_d + lat_drift

        # Authentic palm-grass lance-ovate profile: pinched sheathing petiole -> lush broad mid -> fine acuminate tip
        swelling = (0.24 + 0.86 * (sin(pi * (t ** 0.74)) ** 1.15)) * (1.0 - 0.92 * (t ** 4.2))
        width = w_max * swelling
        if dry or thatch:
            width *= 0.82

        tw = twist * (t ** 1.20)
        lat = side * cos(tw) + away * sin(tw)
        upv = _up_perp(away, lat)

        # True 5-vertex pleated corrugation (W-profile: raised midrib, sunken inner pleats, raised outer ribs, wavy drooping edges!)
        pleat = upv * (width * 0.26 * sin(pi * (t ** 0.75)))
        ruffle_l = upv * (width * 0.24 * sin(t * wave_freq + wave_ph) * sin(pi * t))
        ruffle_r = upv * (width * 0.24 * sin(t * wave_freq + wave_ph + 1.35) * sin(pi * t))

        z_above = max(0.0, float(mid[2]))
        if z_above <= 1.5 or row <= 2 or thatch:
            wind = 0.0
        else:
            wind = float(min(0.24, 0.24 * ((z_above / max(12.0, h)) ** 1.70)))

        root_ao = 0.34 + 0.66 * min(1.0, (t / 0.44) ** 0.78)
        sun_tip = 1.0 + 0.14 * (t ** 1.7)
        c_mid = np.clip(col * root_ao * sun_tip, 0.005, 0.99)
        if broken and t > break_t:
            crease = max(0.0, 1.0 - abs(t - break_t) * 15.0)
            dmix = min(0.60, (t - break_t) * 1.02)
            straw = tint(0xb8964e)
            c_mid = np.clip(c_mid * (1.0 - dmix) + straw * dmix + 0.05 * crease, 0.005, 0.99)

        if row < n_rows - 1:
            pts = [
                mid - lat * width - pleat * 0.55 + ruffle_l,       # wavy outer left margin
                mid - lat * (width * 0.52) + pleat * 0.78,         # raised left pleat crest
                mid - pleat * 0.42,                                 # recessed central midrib trough
                mid + lat * (width * 0.52) + pleat * 0.78,         # raised right pleat crest
                mid + lat * width - pleat * 0.55 + ruffle_r,       # wavy outer right margin
            ]
            # Subtle per-pleat linear shading contrast reinforces longitudinal folds at 2 m!
            mults = (0.86, 1.10, 0.84, 1.12, 0.88)
            us = (0.0, 0.25, 0.50, 0.75, 1.0)
            ring = [m.v(p, np.clip(c_mid * k_m, 0.005, 0.99), GRASS_KIND, (u_v, t), wind)
                    for p, k_m, u_v in zip(pts, mults, us)]
            if prev is not None:
                for i in range(4):
                    m.quad(prev[i], prev[i + 1], ring[i + 1], ring[i])
            prev = ring
        else:
            v_tip = m.v(mid, np.clip(c_mid * 1.06, 0.005, 0.99), GRASS_KIND, (0.5, 1.0), wind)
            if prev is not None:
                for i in range(len(prev) - 1):
                    m.indices.append((prev[i], prev[i + 1], v_tip))


def sedge(variant):
    """variant=0: Sedge (M-keeled + Cyperus seed heads); variant=1: Pleated ShadeGrass; variant=2: Reed."""
    m = Shape()
    g = Random(17270 + variant * 131)

    dries = [0xb6954c, 0xa2803e, 0x906e34, 0xc2a258]
    thatch_pal = [0x886b38, 0x765a2e, 0x997a42, 0x6b522a]

    if variant == 0:
        # Form 2 — High-detail spreading tropical sedge (~35.5 cm max radius, 22–42 cm tall)
        sub_centers = [
            np.array([0.0, 0.0, 0.0]),
            np.array([5.2, 3.0, 0.0]),
            np.array([-4.6, -3.2, 0.0]),
        ]
        palette = [0x527428, 0x628330, 0x466823, 0x6d8c36, 0x3d5f1f, 0x76943c]
        dry_ids = {5, 14, 23, 31, 38}
        broken_ids = {8, 17, 26, 35, 40}

        for j in range(42):
            sc = sub_centers[j % 3]
            a = j * 2.39996 + g.uniform(-0.24, 0.24)
            away = direction(a)
            side = np.cross(Z, away)
            s = ((j + 0.5) / 42.0) ** 0.60
            foot = sc + away * (7.2 * s) + side * g.uniform(-2.0, 2.0) - Z * 6.0

            is_dry = j in dry_ids
            is_broken = (not is_dry) and (j in broken_ids)
            color = tint(g.choice(dries)) if is_dry else tint(g.choice(palette))

            h = 33.5 * g.uniform(0.70, 1.18) * (1.06 - 0.26 * s)
            reach = min(22.5, h * (0.26 + 0.48 * s) * g.uniform(0.84, 1.08))
            w_max = g.uniform(0.72, 1.32)
            curl = g.uniform(0.65, 1.20) * (0.68 + 0.50 * s)
            if is_dry:
                h *= 0.78
                reach *= 0.85
                curl = min(1.38, curl * 1.22)

            twist = g.uniform(-1.05, 1.05)
            break_t = g.uniform(0.46, 0.68)
            use_5v = (j < 20) and (not is_dry)
            _add_sedge_blade(m, foot, away, side, h, reach, w_max, curl, twist, color,
                             five_vert=use_5v, broken=is_broken, break_t=break_t, dry=is_dry, thatch=False, g=g)

        # 10 low curled basal dry thatch blades grounding the clump
        for k in range(10):
            a = k * 2.39996 + 0.6 + g.uniform(-0.30, 0.30)
            away = direction(a)
            side = np.cross(Z, away)
            foot = away * g.uniform(3.2, 10.5) - Z * 4.8
            _add_sedge_blade(m, foot, away, side, h=g.uniform(9.0, 15.0), reach=g.uniform(9.5, 16.5),
                             w_max=g.uniform(0.65, 1.05), curl=1.25, twist=g.uniform(-1.2, 1.2),
                             col=tint(g.choice(thatch_pal)), five_vert=False, dry=True, thatch=True, g=g)

        # 3 authentic tropical Cyperus star-bract umbrella seed heads!
        for u_i in range(3):
            a = u_i * 2.15 + 0.5 + g.uniform(-0.25, 0.25)
            away = direction(a)
            side = np.cross(Z, away)
            foot = sub_centers[u_i % 3] + away * g.uniform(1.5, 5.2) - Z * 6.0
            _add_cyperus_umbrella(
                m, foot, away, side,
                h=g.uniform(32.0, 41.0),
                reach=g.uniform(7.5, 14.0),
                col_stalk=tint(0x5d7e30),
                col_bract=tint(0x638632),
                col_seed=tint(0xc2a65c),
                g=g,
            )

    elif variant == 1:
        # Form 3 — Pleated tropical forest palm-grass / Setaria palmifolia (~32.0 cm max radius)
        sub_centers = [
            np.array([0.0, 0.0, 0.0]),
            np.array([4.4, -2.6, 0.0]),
            np.array([-4.0, 2.8, 0.0]),
        ]
        # Rich deep velvety rainforest emerald-jade (ZERO neon plastic lime!)
        palette = [0x2e5a24, 0x38662a, 0x264e20, 0x427030, 0x325e27, 0x4b7734]
        dry_ids = {4, 12, 20, 26}
        broken_ids = {7, 16, 23}

        for j in range(28):
            sc = sub_centers[j % 3]
            a = j * 2.39996 + g.uniform(-0.26, 0.26)
            away = direction(a)
            side = np.cross(Z, away)
            s = ((j + 0.5) / 28.0) ** 0.58
            foot = sc + away * (6.2 * s) + side * g.uniform(-1.8, 1.8) - Z * 6.0

            is_dry = j in dry_ids
            is_broken = (not is_dry) and (j in broken_ids)
            color = tint(g.choice(dries)) if is_dry else tint(g.choice(palette))

            h = 33.5 * g.uniform(0.76, 1.18) * (1.06 - 0.22 * s)
            reach = min(21.5, h * (0.28 + 0.46 * s) * g.uniform(0.84, 1.10))
            w_max = g.uniform(1.65, 2.75)
            curl = g.uniform(0.76, 1.18) * (0.72 + 0.44 * s)
            if is_dry:
                h *= 0.78
                reach *= 0.85
                curl = min(1.42, curl * 1.18)

            twist = g.uniform(-0.95, 0.95)
            break_t = g.uniform(0.48, 0.68)
            _add_pleated_shade_blade(m, foot, away, side, h, reach, w_max, curl, twist, color,
                                     broken=is_broken, break_t=break_t, dry=is_dry, thatch=False, g=g)

        # 8 low curled weathered basal leaves tucked under the pleated canopy
        for k in range(8):
            a = k * 2.39996 + 0.3 + g.uniform(-0.30, 0.30)
            away = direction(a)
            side = np.cross(Z, away)
            foot = away * g.uniform(3.0, 9.0) - Z * 4.8
            _add_pleated_shade_blade(m, foot, away, side, h=g.uniform(8.5, 14.0), reach=g.uniform(8.5, 14.5),
                                     w_max=g.uniform(1.10, 1.75), curl=1.28, twist=g.uniform(-1.1, 1.1),
                                     col=tint(g.choice(thatch_pal)), dry=True, thatch=True, g=g)

    else:
        # Reed (variant 2) — tall stream-bank arching blades
        palette = [0x59782a, 0x698834, 0x4b6824, 0x76903c]
        dry_ids = {2, 9, 17, 22, 27}
        broken_ids = {6, 14, 20, 25}
        for j in range(30):
            a = j * 2.39996 + g.uniform(-0.24, 0.24)
            away = direction(a)
            side = np.cross(Z, away)
            s = ((j + 0.5) / 30.0) ** 0.56
            foot = away * (11.5 * s) + side * g.uniform(-2.4, 2.4) - Z * 6.0
            is_dry = j in dry_ids
            is_broken = (not is_dry) and (j in broken_ids)
            color = tint(g.choice(dries)) if is_dry else tint(g.choice(palette))
            h = 52.0 * g.uniform(0.74, 1.16) * (1.06 - 0.22 * s)
            reach = h * (0.24 + 0.44 * s) * g.uniform(0.85, 1.10)
            w_max = g.uniform(0.95, 1.55)
            curl = g.uniform(0.55, 1.05) * (0.65 + 0.52 * s)
            if is_dry:
                h *= 0.80
                curl = min(1.38, curl * 1.24)
            _add_sedge_blade(m, foot, away, side, h, reach, w_max, curl, g.uniform(-0.95, 0.95), color,
                             five_vert=(j < 12), broken=is_broken, break_t=g.uniform(0.46, 0.68),
                             dry=is_dry, thatch=False, g=g)

    return m
