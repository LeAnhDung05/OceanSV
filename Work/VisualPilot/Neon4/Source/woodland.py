"""N1 Fractured Mossy Rock (`slab`) & Standalone 3D Dry Fallen Leaves (`dry_leaves_3d`).

Key upgrades vs A0 (`MossSlab`):
- DELETED all 12 baked-in flat leaves from `slab()`! `MossSlab` is now PURE `kind = 8`
  (`Solid` material slot 0 only — clean, empty rock top surface so Astra controls foliage
  placement cleanly and the rock never pulls in a `Leaves` slot or leaf cutout cards!).
- Replaced the 3 lumpy 10x6 ellipsoids with 3 interlocked fractured tropical volcanic/sandstone
  slabs sculpted via crisp beveled geological cleavage planes, stepped ledges, moisture-retaining
  crevices, worn beveled edges, and a wide flared buried anchor skirt extending to Z = -22 cm
  (zero floating rock edge on sloped trails!).
- Continuous world-scaled planar/triplanar-aligned UV0 (zero polar pinching!).
- Clean mineral vertex color (Dye): neutral weathered gray-basalt on exposed vertical facets,
  paler worn micro-edges, and crevice/shelf moss affinity encoded cleanly in G - B without
  washing the entire stone in muddy green.
- Provides `dry_leaves_3d()` (separate standalone helper, NOT part of `slab()`) for crisp
  curled 3D fallen dry leaves on forest-edge soil, plus `rock_metrics()` for Astra B3.
"""
from random import Random

from geometry import Shape, X, Y, Z, LEAF, np, direction, tint, sin, cos, pi, tau, unit

ROCK_KIND = 8


def _icosphere(subdiv=3):
    """Build unit icosphere vertices and outward-facing CCW triangle indices."""
    phi = (1.0 + 5.0 ** 0.5) * 0.5
    raw = [
        (-1,  phi, 0), ( 1,  phi, 0), (-1, -phi, 0), ( 1, -phi, 0),
        ( 0, -1,  phi), ( 0,  1,  phi), ( 0, -1, -phi), ( 0,  1, -phi),
        ( phi, 0, -1), ( phi, 0,  1), (-phi, 0, -1), (-phi, 0,  1),
    ]
    verts = [unit(np.array(p, float)) for p in raw]
    faces = [
        (0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11),
        (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8),
        (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9),
        (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1),
    ]
    for _ in range(subdiv):
        mid_cache = {}
        new_faces = []

        def midpoint(a, b):
            key = (a, b) if a < b else (b, a)
            if key in mid_cache:
                return mid_cache[key]
            idx = len(verts)
            verts.append(unit((verts[a] + verts[b]) * 0.5))
            mid_cache[key] = idx
            return idx

        for a, b, c in faces:
            ab = midpoint(a, b)
            bc = midpoint(b, c)
            ca = midpoint(c, a)
            new_faces.extend([(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)])
        faces = new_faces
    return np.array(verts, dtype=float), faces


def _smin(a, b, k):
    """Smooth minimum for beveled worn rock plane intersections (never razor-sharp CG edges)."""
    h = max(0.0, k - abs(a - b)) / k
    return min(a, b) - h * h * k * 0.25


def _sculpt_fractured_slab(m, center, radii, yaw, planes, seed, skirt_z=-22.0):
    """Sculpt one angular fractured geological rock slab with worn beveled edges & buried skirt."""
    g = Random(seed)
    verts, faces = _icosphere(subdiv=2)  # 162 verts, 320 tris per slab -> 3 slabs = 960 tris? Let's use subdiv=3 for crisp bevels!
    verts, faces = _icosphere(subdiv=3)  # 642 verts, 1280 tris per slab -> 3 slabs = 3,840 tris (ultra crisp at 0.5 m!)

    cy, sy = cos(yaw), sin(yaw)
    rot = np.array([[cy, -sy, 0.0], [sy, cy, 0.0], [0.0, 0.0, 1.0]])
    rx, ry, rz = radii

    # Pre-normalize geological fracture/cleavage cutting planes: (normal, distance, bevel_k)
    norm_planes = [(unit(np.array(pn, float)), float(pd), float(bk)) for pn, pd, bk in planes]

    # Deterministic multi-frequency strata & fracture surface relief
    p_off = np.array([g.uniform(0, 10), g.uniform(0, 10), g.uniform(0, 10)])

    world_pts = []
    crevice_vals = []
    edge_wear_vals = []

    for d in verts:
        # 1. Start from anisotropic block direction in local normalized space
        # Find minimum distance to fracture planes via smooth-min (creates real planar rock faces + worn beveled edges!)
        r_dist = 1.18
        plane_hits = []
        for pn, pd, bk in norm_planes:
            proj = float(np.dot(d, pn))
            if proj > 0.08:
                cand = pd / proj
                plane_hits.append(cand)
                r_dist = _smin(r_dist, cand, bk)

        # Measure how close this vertex sits to an intersection ridge between 2+ cleavage planes (worn rock edge!)
        plane_hits.sort()
        if len(plane_hits) >= 2:
            gap = abs(plane_hits[1] - plane_hits[0])
            edge_wear = max(0.0, min(1.0, 1.0 - gap / 0.26))
        else:
            edge_wear = 0.0

        p_loc = d * r_dist

        # 2. Sedimentary / volcanic bedding micro-step & fractured micro-chisel relief
        strata_phase = p_loc[2] * 5.8 + 0.35 * p_loc[0] - 0.28 * p_loc[1] + p_off[2]
        strata_step = 0.032 * sin(strata_phase) + 0.014 * sin(strata_phase * 2.3 + 0.7)
        crag_hi = (
            0.036 * sin(p_loc[0] * 4.7 + p_loc[1] * 3.1 + p_off[0])
            + 0.024 * cos(p_loc[1] * 6.3 - p_loc[2] * 5.2 + p_off[1])
            + 0.015 * sin(p_loc[0] * 9.8 - p_loc[1] * 8.4 + p_loc[2] * 6.1)
        )
        # Sharp narrow cleavage crack groove cutting diagonally across slab
        crack_coord = p_loc[0] * 1.15 - p_loc[1] * 0.72 + 0.16 * sin(p_loc[1] * 3.8 + p_off[0])
        crack_groove = max(0.0, 1.0 - abs(crack_coord - 0.12) / 0.14) ** 2.2
        crack_groove2 = max(0.0, 1.0 - abs(p_loc[1] * 1.25 + p_loc[0] * 0.55 + 0.22) / 0.13) ** 2.2
        crevice = min(1.0, crack_groove + 0.80 * crack_groove2 + max(0.0, -strata_step * 9.0))

        # Apply subtle displacement inward along crevices and outward along crisp crag ridges
        p_loc = p_loc * (1.0 + strata_step + crag_hi - 0.075 * crack_groove - 0.055 * crack_groove2)

        # Scale into real cm and rotate into cluster frame
        p_cm = np.array([p_loc[0] * rx, p_loc[1] * ry, p_loc[2] * rz])
        p_w = center + rot @ p_cm

        # 3. Buried wide ground-anchor skirt: flare gently below Z = 2 cm down to skirt_z = -22 cm
        # so rocks seat solidly into sloped trails with ZERO hovering gap!
        if p_w[2] < 2.0:
            below = min(1.0, (2.0 - p_w[2]) / max(8.0, rz))
            flare = 1.0 + 0.16 * (below ** 0.85)
            p_w[0] = center[0] + (p_w[0] - center[0]) * flare
            p_w[1] = center[1] + (p_w[1] - center[1]) * flare
            p_w[2] = max(skirt_z, 2.0 - below * (2.0 - skirt_z))

        world_pts.append(p_w)
        crevice_vals.append(crevice)
        edge_wear_vals.append(edge_wear)

    world_pts = np.array(world_pts, dtype=float)

    # Compute exact smooth-faceted face/vertex normals BEFORE UV & moss assignment
    v_norms = np.zeros_like(world_pts)
    for a, b, c in faces:
        n = np.cross(world_pts[b] - world_pts[a], world_pts[c] - world_pts[a])
        v_norms[a] += n
        v_norms[b] += n
        v_norms[c] += n
    lens = np.linalg.norm(v_norms, axis=1, keepdims=True)
    v_norms = v_norms / np.maximum(lens, 1e-8)

    # Emit triangles with distortion-free box/planar-dominant UVs per triangle so zero UV seam stretching occurs!
    # For each face, pick dominant cardinal projection axis (world-scaled 1.0 m = 100 cm tile) -> zero polar pinch!
    vert_cache = {}
    for a, b, c in faces:
        fn = unit(np.cross(world_pts[b] - world_pts[a], world_pts[c] - world_pts[a]))
        af = np.abs(fn)
        if af[2] >= af[0] and af[2] >= af[1]:
            proj_id = 2  # top/bottom XY
        elif af[0] >= af[1]:
            proj_id = 0  # side YZ
        else:
            proj_id = 1  # side XZ

        tri_ids = []
        for idx in (a, b, c):
            key = (idx, proj_id)
            if key not in vert_cache:
                pw = world_pts[idx]
                vn = v_norms[idx]
                crev = crevice_vals[idx]
                wear = edge_wear_vals[idx]

                # 1.0 m (= 100 cm) physical texel scale -> 2K N1_Rock texture has crisp 0.5 mm/texel detail at 0.5 m!
                if proj_id == 2:
                    u, v = pw[0] / 100.0 + 0.5, pw[1] / 100.0 + 0.5
                elif proj_id == 0:
                    u, v = pw[1] / 100.0 + 0.5, pw[2] / 100.0 + 0.5
                else:
                    u, v = pw[0] / 100.0 + 0.5, pw[2] / 100.0 + 0.5

                # Natural weathered tropical basalt/sandstone mineral palette (clean neutral mineral, NOT green mud!)
                # Encode moss affinity cleanly in (G - B) ONLY inside upward pockets & damp crevices (never vertical faces!)
                up_slope = max(0.0, float(vn[2]))
                moss_pocket = (
                    max(0.0, min(1.0, (up_slope - 0.52) / 0.36)) * (0.45 + 0.55 * crev)
                    + 0.42 * crev * max(0.0, min(1.0, (up_slope - 0.20) / 0.45))
                )
                moss_pocket = max(0.0, min(1.0, moss_pocket)) * (1.0 if pw[2] > 3.5 else 0.0)
                # Subtle soil-contact darkening near buried base (never pitch black!)
                damp_base = max(0.0, min(1.0, (4.0 - pw[2]) / 12.0))

                # Neutral warm volcanic gray base + pale worn bevel edge + subtle crevice depth
                mineral = tint(0x9a958b) * (0.94 + 0.14 * wear - 0.16 * crev) * (1.0 - 0.18 * damp_base)
                # Mossy crevice tint (G noticeably > B so both legacy & N1 shaders pick it up cleanly!)
                moss_col = tint(0x637d3a) * (0.86 + 0.22 * up_slope)
                col = mineral * (1.0 - moss_pocket * 0.72) + moss_col * (moss_pocket * 0.72)
                col = np.clip(col, 0.005, 0.99)

                vert_cache[key] = m.v(pw, col, ROCK_KIND, (float(u), float(v)), 0.0)
            tri_ids.append(vert_cache[key])
        m.indices.append((tri_ids[0], tri_ids[1], tri_ids[2]))


def slab():
    """N1 Fractured Mossy Rock (`MossSlab`): 3 interlocked fractured slabs, ZERO baked leaves, pure Solid slot."""
    m = Shape()

    # Slab 1: Broad central fractured volcanic shoulder slab (top ~24 cm, stepped cleavage shelf)
    planes_main = [
        (( 0.08,  0.14,  0.98), 0.72, 0.14),   # gently tilted natural upper bedding shelf
        ((-0.52,  0.34,  0.78), 0.78, 0.13),   # stepped bevel shoulder
        (( 0.86,  0.22,  0.46), 0.86, 0.12),   # crisp fractured east cleavage face
        ((-0.88, -0.26,  0.38), 0.88, 0.12),   # fractured west face
        (( 0.18, -0.92,  0.34), 0.82, 0.12),   # angled south facet
        ((-0.14,  0.91,  0.38), 0.84, 0.12),   # north cleavage facet
        (( 0.42, -0.62,  0.66), 0.80, 0.11),   # broken corner facet
        (( 0.00,  0.00, -1.00), 0.95, 0.18),   # grounded bottom base
    ]
    _sculpt_fractured_slab(
        m,
        center=np.array([-2.0, 1.5, 4.5]),
        radii=(33.0, 24.5, 25.5),
        yaw=0.22,
        planes=planes_main,
        seed=5101,
        skirt_z=-22.0,
    )

    # Slab 2: Secondary lower wedged angular ledge tucked tightly on the east side
    planes_east = [
        ((-0.18, -0.10,  0.97), 0.68, 0.13),   # tilted shelf
        (( 0.78,  0.36,  0.50), 0.82, 0.11),   # fractured outer flank
        (( 0.24, -0.88,  0.40), 0.78, 0.12),
        ((-0.82,  0.18,  0.54), 0.86, 0.13),
        ((-0.12,  0.90,  0.42), 0.80, 0.12),
        (( 0.56, -0.42,  0.71), 0.76, 0.11),
        (( 0.00,  0.00, -1.00), 0.95, 0.18),
    ]
    _sculpt_fractured_slab(
        m,
        center=np.array([25.5, -6.0, 1.5]),
        radii=(21.5, 17.5, 19.0),
        yaw=-0.48,
        planes=planes_east,
        seed=5209,
        skirt_z=-22.0,
    )

    # Slab 3: Compact angular buttress rock wedged on the west-north shoulder
    planes_west = [
        (( 0.22,  0.16,  0.96), 0.70, 0.13),
        ((-0.84, -0.18,  0.50), 0.80, 0.11),
        ((-0.24,  0.88,  0.40), 0.82, 0.12),
        (( 0.80, -0.28,  0.52), 0.86, 0.13),
        (( 0.12, -0.90,  0.42), 0.78, 0.12),
        ((-0.48,  0.54,  0.69), 0.77, 0.11),
        (( 0.00,  0.00, -1.00), 0.95, 0.18),
    ]
    _sculpt_fractured_slab(
        m,
        center=np.array([-27.0, 5.5, 0.5]),
        radii=(19.5, 16.5, 17.0),
        yaw=0.74,
        planes=planes_west,
        seed=5317,
        skirt_z=-22.0,
    )

    # ZERO baked leaves! Rock surface stays 100% clean mineral & crevice moss (`kind = 8`, Solid slot only).
    return m


def dry_leaves_3d():
    """Standalone 3D forest-floor micro-debris cluster: curled fallen bamboo & broad leaves,
    gnarled fallen woody twigs, and half-embedded tiny soil pebbles/bark chips!

    NOT part of `slab()`! All pieces sit flush on the terrain tangent (`Z = -0.5..+2.0 cm`,
    `wind = 0.0`, radius <= 44.5 cm inside CoverRadius=47 cm).
    Routing inside `Leaves16.hlsl` when `LeafClass > 1.5`:
      - `UV0.y < -0.8`: Embedded soil pebbles (mineral grit normal + stone roughness, 0 SSS)
      - `-0.8 <= UV0.y < -0.02`: Fallen woody twigs (fibrous bark normal + matte roughness, 0 SSS)
      - `UV0.y >= 0.0` & `kind == 11`: Curled fallen bamboo needles (parallel monocot N1_Grass_* veins!)
      - `UV0.y >= 0.0` & `kind == LEAF`: Curled decayed broadleaf shards (pinnate N1_Taro_* veins!)
    """
    m = Shape()
    g = Random(64019)
    GRASS_KIND = 11

    # Sun-dried weathered tropical forest-floor palette (natural straw-ochre, chestnut, umber-tan)
    bamboo_pal = [0xb99a5e, 0xa88a50, 0xc6a96c, 0x947844, 0x826b3e, 0xb09458]
    broad_pal = [0x8c6438, 0x7a542e, 0x9e7442, 0x6b4b2a, 0x85663a]
    twig_pal = [0x5e4630, 0x6d543a, 0x4e3b28, 0x796044]
    pebble_pal = [0x7e786e, 0x6d6962, 0x8d8476, 0x615d56]

    # 1. 26 curled 3D fallen leaves (18 slender lanceolate bamboo leaves + 8 cupped decayed broadleaves)
    for i in range(26):
        ang = i * 2.39996 + g.uniform(-0.34, 0.34)
        dist = 3.5 + 31.0 * (((i + 0.5) / 26.0) ** 0.60)
        origin = direction(ang) * dist + np.array([g.uniform(-2.6, 2.6), g.uniform(-2.6, 2.6), 0.0])
        yaw = g.uniform(0.0, tau)
        fwd = direction(yaw)
        side = np.cross(Z, fwd)

        is_bamboo = (i % 3 != 0)
        kind_id = GRASS_KIND if is_bamboo else LEAF
        length = g.uniform(10.5, 17.5) if is_bamboo else g.uniform(8.0, 12.5)
        half_w = g.uniform(1.05, 1.75) if is_bamboo else g.uniform(2.6, 4.2)
        curl_up = g.uniform(0.40, 1.15)
        arch_z = g.uniform(0.20, 0.85)
        bend_side = g.uniform(-2.0, 2.0)
        col = tint(g.choice(bamboo_pal if is_bamboo else broad_pal)) * g.uniform(0.86, 1.12)

        ts = [0.0, 0.16, 0.34, 0.52, 0.70, 0.86, 1.0]
        prev = None
        for row, t in enumerate(ts):
            if is_bamboo:
                w = half_w * sin(pi * (t ** 0.70)) * (1.0 - 0.35 * (t ** 3.0))
            else:
                # Organic ovate-broadleaf silhouette with slightly crinkled dried margin
                crinkle = 1.0 + 0.09 * sin(t * 14.0 + i)
                w = half_w * (sin(pi * (t ** 0.62)) ** 0.92) * crinkle
            z_spine = -0.18 + arch_z * sin(pi * t) + curl_up * 0.22 * ((2.0 * t - 1.0) ** 2)
            tw = 0.16 * sin(t * pi * 1.3 + i)
            lat = side * cos(tw) + Z * sin(tw)
            mid = origin + fwd * (length * (t - 0.5)) + side * (bend_side * ((t - 0.5) ** 2)) + Z * z_spine
            edge_lift = Z * (curl_up * (0.22 + 0.78 * sin(pi * t)))
            c = np.clip(col * (0.84 + 0.24 * t), 0.005, 0.99)

            if 0 < row < len(ts) - 1:
                vl = m.v(mid - lat * w + edge_lift, np.clip(c * 0.92, 0.005, 0.99), kind_id, (0.06, t), 0.0)
                vc = m.v(mid,                       c,                             kind_id, (0.50, t), 0.0)
                vr = m.v(mid + lat * w + edge_lift, np.clip(c * 1.08, 0.005, 0.99), kind_id, (0.94, t), 0.0)
                if prev is None:
                    v0 = m.v(origin - fwd * (length * 0.5) + side * (bend_side * 0.25) + Z * (-0.18 + curl_up * 0.20),
                             np.clip(c * 0.86, 0.005, 0.99), kind_id, (0.50, 0.02), 0.0)
                    m.indices.append((v0, vl, vc))
                    m.indices.append((v0, vc, vr))
                else:
                    m.quad(prev[0], prev[1], vc, vl)
                    m.quad(prev[1], prev[2], vr, vc)
                prev = (vl, vc, vr)
            elif row == len(ts) - 1 and prev is not None:
                vt = m.v(mid + Z * (curl_up * 0.18), np.clip(c * 1.08, 0.005, 0.99), kind_id, (0.50, 0.98), 0.0)
                m.indices.append((prev[0], prev[1], vt))
                m.indices.append((prev[1], prev[2], vt))

    # 2. 7 gnarled fallen woody twigs (5-sided 3D micro-tubes with natural kink, resting flush on soil)
    for ti in range(7):
        ang = ti * 2.39996 + 0.9 + g.uniform(-0.35, 0.35)
        dist = 6.0 + 26.0 * (((ti + 0.5) / 7.0) ** 0.65)
        center = direction(ang) * dist
        yaw = g.uniform(0.0, tau)
        fwd = direction(yaw)
        side = np.cross(Z, fwd)
        t_len = g.uniform(11.0, 21.0)
        r0 = g.uniform(0.32, 0.58)
        r1 = r0 * g.uniform(0.45, 0.72)
        kink = g.uniform(-2.2, 2.2)
        t_col = tint(g.choice(twig_pal)) * g.uniform(0.86, 1.14)

        n_seg = 6
        n_sides = 5
        rings = []
        for s_i in range(n_seg):
            u_t = s_i / float(n_seg - 1)
            rad = r0 * (1.0 - u_t) + r1 * u_t
            # Slight organic bend + subtle lift at broken end, always anchored into soil (-0.15 cm)
            spine = (
                center
                + fwd * (t_len * (u_t - 0.5))
                + side * (kink * sin(pi * u_t))
                + Z * (rad * 0.65 - 0.18 + 0.32 * sin(pi * u_t))
            )
            ring = []
            for k_s in range(n_sides):
                phi = k_s * (tau / n_sides)
                offs = side * (cos(phi) * rad) + Z * (sin(phi) * rad)
                shade = 0.78 + 0.28 * max(0.0, sin(phi))
                c = np.clip(t_col * shade, 0.005, 0.99)
                # UV0.y in [-0.65, -0.08] triggers woody twig shading in Leaves16.hlsl (LeafClass > 1.5)
                ring.append(m.v(spine + offs, c, LEAF, (k_s / float(n_sides), -0.08 - 0.55 * u_t), 0.0))
            rings.append(ring)
            if s_i > 0:
                for k_s in range(n_sides):
                    kn = (k_s + 1) % n_sides
                    m.quad(rings[s_i - 1][k_s], rings[s_i - 1][kn], rings[s_i][kn], rings[s_i][k_s])
        # Cap ends cleanly
        c0 = m.v(center - fwd * (t_len * 0.52) + Z * (r0 * 0.5 - 0.18), np.clip(t_col * 0.72, 0.005, 0.99), LEAF, (0.5, -0.10), 0.0)
        c1 = m.v(center + fwd * (t_len * 0.52) + Z * (r1 * 0.5 - 0.18), np.clip(t_col * 0.80, 0.005, 0.99), LEAF, (0.5, -0.60), 0.0)
        for k_s in range(n_sides):
            kn = (k_s + 1) % n_sides
            m.indices.append((c0, rings[0][kn], rings[0][k_s]))
            m.indices.append((c1, rings[-1][k_s], rings[-1][kn]))

    # 3. 7 tiny half-embedded faceted trail pebbles (Z = -0.55..+1.15 cm, mineral stone shading via UV0.y < -0.9)
    ico_v, ico_f = _icosphere(subdiv=1)  # 42 verts, 80 tris per pebble -> crisp beveled stone!
    for pi_i in range(7):
        ang = pi_i * 2.39996 + 1.8 + g.uniform(-0.35, 0.35)
        dist = 5.0 + 30.0 * (((pi_i + 0.5) / 7.0) ** 0.62)
        center = direction(ang) * dist
        yaw = g.uniform(0.0, tau)
        cy, sy = cos(yaw), sin(yaw)
        rx = g.uniform(1.5, 3.1)
        ry = g.uniform(1.2, 2.5)
        rz = g.uniform(0.85, 1.55)
        p_col = tint(g.choice(pebble_pal)) * g.uniform(0.88, 1.12)
        ph = g.uniform(0.0, tau)

        v_ids = []
        for dv in ico_v:
            # Slightly angular weathered stone facets (flatten underside cleanly)
            facet = 1.0 + 0.14 * sin(dv[0] * 4.2 + ph) * cos(dv[1] * 3.8 - ph)
            lx = dv[0] * rx * facet
            ly = dv[1] * ry * facet
            lz = (dv[2] * rz * facet) if dv[2] >= 0.0 else (dv[2] * rz * 0.45)
            wx = center[0] + cy * lx - sy * ly
            wy = center[1] + sy * lx + cy * ly
            wz = lz + 0.12  # half-embedded right into terrain surface!
            shade = 0.80 + 0.25 * max(0.0, float(dv[2]))
            # UV0.y in [-1.85, -1.05] routes cleanly to mineral pebble shader in Leaves16.hlsl
            u_p = 0.5 + 0.42 * float(dv[0])
            v_p = -1.45 + 0.36 * float(dv[1])
            v_ids.append(m.v(np.array([wx, wy, wz]), np.clip(p_col * shade, 0.005, 0.99), LEAF, (u_p, v_p), 0.0))
        for a, b, c in ico_f:
            m.indices.append((v_ids[a], v_ids[b], v_ids[c]))

    return m


def rock_metrics():
    """Return exact measured footprint, bbox, and clearance bounds for `MossSlab` (Astra B3)."""
    v, f = slab().finish()
    xy = np.linalg.norm(v[:, :2], axis=1)
    above = v[v[:, 2] >= 0.0]
    above_xy = np.linalg.norm(above[:, :2], axis=1) if len(above) else xy
    return {
        "verts": int(len(v)),
        "tris": int(len(f)),
        "kinds": np.unique(v[:, 8]).astype(int).tolist(),
        "material_slots": ["Solid (kind=8 only, 0 baked leaves)"],
        "bbox_min_cm": [round(float(v[:, i].min()), 2) for i in range(3)],
        "bbox_max_cm": [round(float(v[:, i].max()), 2) for i in range(3)],
        "above_ground_radius_xy_cm": round(float(above_xy.max()), 2),
        "full_radius_xy_cm": round(float(xy.max()), 2),
        "buried_skirt_z_cm": round(float(v[:, 2].min()), 2),
        "height_above_ground_cm": round(float(v[:, 2].max()), 2),
    }
