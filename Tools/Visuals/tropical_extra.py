"""Vietnamese forged Dao Phay cleaver and iconic wild desert-island flora. Author in cm."""
from random import Random
from math import sin, cos, pi, tau
import numpy as np
from geometry import Shape, X, Y, Z, LEAF, WOOD, STONE, PAINT, direction, unit, tint, rotate
import survivor

def cleaver_shape(local=False):
    """Authentic Vietnamese hand-forged Dao Phay (rolled iron socket handle + wide forged steel blade)."""
    m = Shape()
    center, axis, r = survivor.grip_space('Axe')
    frame = survivor.basis(axis, X)
    # Match Axe cutting plane so the ground bevel faces forward-left in first-person view.
    blade = frame @ rotate(Z, -0.77)
    g = Random(4921)

    def along(t):
        return center + axis * t

    # 1. Rolled tubular iron socket handle (cán sắt cuộn ống) with authentic back seam slit
    # Grip centre is t=0; butt ends below pinky at t=-7.4 cm, forged neck begins at t=+6.4 cm.
    handle_t = np.linspace(-7.4, 6.6, 22)
    sides = 24
    dark_iron = tint(0x282524)
    seam_iron = tint(0x161414)
    # Open seam faces the spine side (-blade[:,0], angle = pi)
    ang_vals = np.linspace(-pi + 0.085, pi - 0.085, sides)
    rings_outer = []
    rings_inner = []
    for j, t in enumerate(handle_t):
        u_len = (t + 7.4) / 14.0
        # Slight traditional taper: thicker at butt (1.58 cm), snug at neck (1.36 cm)
        rad = r * (1.03 - 0.13 * u_len)
        # Gentle pinch on the last 2 cm transitioning into blade bolster
        pinch = max(0.0, (u_len - 0.78) / 0.22)
        rx = rad * (1.0 + 0.18 * pinch)
        ry = rad * (1.0 - 0.56 * pinch)
        o_ring = []
        i_ring = []
        for k, a in enumerate(ang_vals):
            hammer = 1.0 + 0.018 * sin(t * 2.9 + a * 5.0) + 0.012 * cos(t * 5.3 - a * 3.0)
            ca, sa = cos(a), sin(a)
            p_out = along(t) + blade @ np.array([ca * rx * hammer, sa * ry * hammer, 0.0])
            p_in = along(t) + blade @ np.array([ca * (rx - 0.20), sa * (ry - 0.20), 0.0])
            tone = dark_iron * (0.88 + 0.24 * (0.5 + 0.5 * sin(t * 3.7 + a * 2.0)))
            if k in (0, sides - 1):
                tone = seam_iron
            # flex = 1.0 activates Forged Vietnamese Carbon Steel shader in Tropics16.hlsl; v=0.06 keeps it forged dark iron
            o_ring.append(m.v(p_out, tone, STONE, (0.04 + 0.18 * u_len, 0.06), wind=1.0))
            i_ring.append(m.v(p_in, seam_iron, STONE, (0.04 + 0.18 * u_len, 0.02), wind=1.0))
        rings_outer.append(o_ring)
        rings_inner.append(i_ring)
        if j > 0:
            for k in range(1, sides):
                m.quad(rings_outer[j - 1][k - 1], rings_outer[j - 1][k], rings_outer[j][k], rings_outer[j][k - 1])
                m.quad(rings_inner[j - 1][k], rings_inner[j - 1][k - 1], rings_inner[j][k - 1], rings_inner[j][k])
            # Bridge the rolled seam edges along the back of the socket
            m.quad(rings_outer[j - 1][0], rings_inner[j - 1][0], rings_inner[j][0], rings_outer[j][0])
            m.quad(rings_inner[j - 1][-1], rings_outer[j - 1][-1], rings_outer[j][-1], rings_inner[j][-1])
    # Close butt rim and deep recessed bore cap
    for k in range(1, sides):
        m.quad(rings_inner[0][k - 1], rings_outer[0][k - 1], rings_outer[0][k], rings_inner[0][k])
    bore = m.v(along(-5.8), seam_iron * 0.5, STONE, (0.02, 0.01), wind=1.0)
    for k in range(1, sides):
        m.indices.append((bore, rings_inner[0][k], rings_inner[0][k - 1]))
    # Seal upper socket throat into blade tang
    throat = m.v(along(6.8), seam_iron, STONE, (0.22, 0.08), wind=1.0)
    for k in range(1, sides):
        m.indices.append((throat, rings_outer[-1][k - 1], rings_outer[-1][k]))

    # 2. Wide hand-forged rectangular cleaver blade (lưỡi dao phay bản rộng đầu bằng)
    # Runs from t = 6.2 cm (forged neck/choil curve) to t = 30.8 cm (flat rectangular tip).
    # Width runs from spine x_spine (~ -1.35 cm) to ground cutting edge x_edge (~ +7.45 cm).
    n_len = 28
    n_wid = 16
    ts = np.linspace(6.2, 30.8, n_len)
    # Build two mirrored faces (left +Y, right -Y) joined cleanly at spine, cutting edge, choil, and squared tip
    pos_face = []
    neg_face = []
    for i, t in enumerate(ts):
        u = i / (n_len - 1)  # 0 at socket neck -> 1 at flat tip
        # Spine stays straight with slight traditional forward taper near tip
        x_spine = -1.32 - 0.16 * u
        # Curved choil/heel sweeps smoothly out from the socket (u = 0..0.19), then flares slightly to flat tip
        if u < 0.20:
            s_choil = u / 0.20
            ease = 1.0 - (1.0 - s_choil) ** 2.4
            x_edge = 0.85 + 6.35 * ease
        else:
            x_edge = 7.20 + 0.55 * ((u - 0.20) / 0.80)
        # Subtle chamfer on the very last tip slice so edge feels sharp yet solid
        if i == n_len - 1:
            x_edge -= 0.14
            x_spine += 0.06
        row_p = []
        row_n = []
        for j in range(n_wid):
            v = j / (n_wid - 1)  # 0 = flat forged spine -> 1 = razor ground edge
            x = x_spine + (x_edge - x_spine) * v
            # Forged cross-section profile: thick hammered bolster & spine, gradual flat taper, crisp ground bevel
            bolster_thick = 0.42 * max(0.0, 1.0 - u / 0.14) ** 1.5
            spine_half = 0.26 - 0.07 * u + bolster_thick
            if v < 0.66:
                half_y = spine_half * (1.0 - 0.34 * (v / 0.66))
                # Subtle organic hammered thickness ripples on forged upper blade
                half_y += 0.012 * sin(t * 2.1 + v * 17.0) * cos(t * 1.4 - v * 9.0)
            else:
                bevel_t = (v - 0.66) / 0.34
                half_y = spine_half * 0.66 * (1.0 - 0.90 * bevel_t)
            if i == n_len - 1:
                half_y *= 0.28

            # Organic hammered transition line between dark forged iron (v < ~0.64) and ground steel bevel (v > ~0.64)
            bevel_line = 0.63 + 0.038 * sin(u * 23.0 + 0.7) + 0.022 * cos(u * 47.0 - 1.1)
            # No shiny ground bevel right on the blunt heel neck (u < 0.09)
            bevel_mask = np.clip((v - bevel_line) / 0.055, 0.0, 1.0) * np.clip((u - 0.07) / 0.07, 0.0, 1.0)
            dark_col = tint(0x211E1D) * (0.90 + 0.20 * g.random())
            bright_col = tint(0xD2D7DC) * (0.94 + 0.12 * g.random())
            col = dark_col * (1.0 - bevel_mask) + bright_col * bevel_mask

            # Encode exact blade UV: u along length (0.20..1.0), v across spine->edge (0.0..1.0)
            uv = (0.20 + 0.80 * u, v)
            pt_p = along(t) + blade @ np.array([x, +half_y, 0.0])
            pt_n = along(t) + blade @ np.array([x, -half_y, 0.0])
            row_p.append(m.v(pt_p, col, STONE, uv, wind=1.0))
            row_n.append(m.v(pt_n, col, STONE, uv, wind=1.0))
        pos_face.append(row_p)
        neg_face.append(row_n)
        if i > 0:
            for j in range(1, n_wid):
                m.quad(pos_face[i - 1][j - 1], pos_face[i][j - 1], pos_face[i][j], pos_face[i - 1][j])
                m.quad(neg_face[i - 1][j], neg_face[i][j], neg_face[i][j - 1], neg_face[i - 1][j - 1])
            # Stitch spine (j=0) and cutting edge (j=n_wid-1) cleanly
            m.quad(neg_face[i - 1][0], neg_face[i][0], pos_face[i][0], pos_face[i - 1][0])
            m.quad(pos_face[i - 1][-1], pos_face[i][-1], neg_face[i][-1], neg_face[i - 1][-1])
    # Stitch heel/neck root (i=0) and squared flat cleaver tip (i=n_len-1)
    for j in range(1, n_wid):
        m.quad(pos_face[0][j - 1], pos_face[0][j], neg_face[0][j], neg_face[0][j - 1])
        m.quad(neg_face[-1][j - 1], neg_face[-1][j], pos_face[-1][j], pos_face[-1][j - 1])

    return m if local else survivor.transform(m, 'Axe', fixed_tool=True)


def body_cleaver():
    """Third-person held Vietnamese Dao Phay aligned with explorer right hand."""
    m = cleaver_shape(local=True)
    for row in m.vertices:
        row[:3] = rotate(Y, pi / 2) @ row[:3] + [0, 25, 85]
    return m


def sea_almond(far=False):
    """Cây Bàng Biển (Terminalia catappa) — iconic tiered coastal tropical umbrella tree."""
    m = Shape()
    g = Random(9401 if not far else 9402)
    bark = tint(0x69543F)
    height = 760.0
    lean = direction(0.4) * 58.0

    # Buttressed furrowed coastal trunk
    pts = [-Z * 55.0, Z * 20.0, lean * 0.25 + Z * 220.0, lean * 0.65 + Z * 470.0, lean + Z * height]
    rads = [42.0, 29.0, 22.0, 16.0, 8.5]
    m.tube(pts, rads, bark, WOOD, 5 if far else 8)
    if not far:
        for k in range(5):
            d = direction(k * tau / 5 + 0.3)
            m.tube([d * 68.0 - Z * 28.0, d * 36.0 + Z * 22.0, Z * 86.0], [10.0, 13.0, 15.0], bark * 0.85, WOOD, 5)

    # Characteristic horizontal pagoda branch tiers with broad green & russet-gold leaves
    tiers = [(370.0, 320.0, 5), (540.0, 285.0, 6), (700.0, 210.0, 5)]
    palette = [0x316025, 0x3D712C, 0x4E8232, 0x264F21, 0x7A7F28, 0xA45A22, 0x8F361E]
    for tier_idx, (tz, reach_base, bcount) in enumerate(tiers):
        origin = lean * (tz / height) + Z * tz
        for k in range(bcount):
            ang = k * tau / bcount + tier_idx * 0.55 + g.uniform(-0.22, 0.22)
            d = direction(ang)
            side = np.cross(Z, d)
            reach = reach_base * g.uniform(0.82, 1.16)
            mid = origin + d * (reach * 0.52) + Z * g.uniform(12.0, 34.0)
            tip = origin + d * reach + Z * g.uniform(28.0, 62.0)
            m.tube([origin, mid, tip], [11.5 - tier_idx * 1.8, 7.2, 2.4], bark, WOOD, 4 if far else 5, wind=0.18)

            # Rosettes of broad obovate Sea Almond leaves along outer half of each tier
            clusters = 3 if far else 7
            for c in range(clusters):
                frac = 0.42 + 0.58 * (c / max(1, clusters - 1))
                hub = origin * (1 - frac) + tip * frac + side * g.uniform(-44.0, 44.0) + Z * g.uniform(6.0, 26.0)
                if far:
                    col = tint(g.choice(palette[:5]))
                    m.leaf(hub, d * 95.0 + Z * 22.0, side, Z * 18.0, 62.0, col, 3, 0.16, 0.34, False, cluster=True)
                else:
                    n_leaves = 7
                    for l in range(n_leaves):
                        la = ang + (l - (n_leaves - 1) * 0.5) * 0.78 + g.uniform(-0.18, 0.18)
                        ld = direction(la)
                        lside = np.cross(Z, ld)
                        # ~14% warm russet/amber leaves — signature Terminalia catappa look!
                        c_hex = g.choice(palette[5:]) if g.random() < 0.14 else g.choice(palette[:5])
                        col = tint(c_hex) * g.uniform(0.82, 1.18)
                        l_len = g.uniform(36.0, 56.0)
                        m.leaf(hub, ld * l_len + Z * g.uniform(-8.0, 14.0), lside, Z * g.uniform(7.0, 16.0),
                               l_len * 0.37, col, 6, 0.14, 0.36, detail=True)
    return m


def wild_pandanus(far=False):
    """Dứa Dại Đảo Hoang (Pandanus tectorius) — prop-root coastal screw pine with bright orange fruit."""
    m = Shape()
    g = Random(9411 if not far else 9412)
    bark = tint(0x887458)
    fork = X * 16.0 + Z * 92.0

    # Iconic arching stilt/prop roots anchoring into sand and coastal rock
    for i in range(6 if far else 10):
        d = direction(i * 2.4 + 0.2)
        spread = g.uniform(54.0, 88.0)
        m.tube([d * spread - Z * 36.0, d * (spread * 0.62) + Z * 36.0, fork], [4.6, 5.4, 6.4], bark, WOOD, 4 if far else 5)

    # Forked ringed trunks with spiral sword-leaf crowns + signature orange pandanus fruit
    branches = 2 if far else 4
    for j in range(branches):
        bd = direction(j * 2.4 + 0.5)
        end = fork + bd * g.uniform(64.0, 108.0) + Z * g.uniform(118.0, 224.0)
        m.tube([fork - Z * 14.0, (fork + end) * 0.52 + Z * 14.0, end], [13.5, 10.2, 8.0], bark, WOOD, 5)
        if not far and j < 2:
            # Bright tropical orange-gold wild pandanus fruit hanging below leaf rosette
            fruit_pos = end + bd * 18.0 - Z * 24.0
            m.tube([end, fruit_pos + Z * 10.0], [1.8, 1.4], bark * 0.8, WOOD, 4)
            m.ellipsoid(fruit_pos, [11.5, 11.5, 13.5], tint(0xE07A22), PAINT, 10, 7, jitter=0.09)
        leaf_count = 14 if far else 44
        for i in range(leaf_count):
            t = i / max(1, leaf_count - 1)
            d = direction(i * 2.39996 + j)
            col = tint(0x8F6D36 if t < 0.14 else g.choice([0x4C7D2E, 0x628E36, 0x3A6E3B, 0x73993D]))
            reach = (138.0 - 52.0 * t) * g.uniform(0.86, 1.12)
            lift = -104.0 + 188.0 * t
            m.leaf(end, d * reach + Z * lift, np.cross(Z, d), Z * g.uniform(24.0, 56.0),
                   g.uniform(4.4, 8.2), col, 3 if far else 6, 0.05, 0.38, detail=(not far), cluster=far)
    return m


def beach_hibiscus():
    """Cây Tra Biển / Bụp Biển (Hibiscus tiliaceus) — lush sprawling coastal shrub with yellow flowers."""
    m = Shape()
    g = Random(9421)
    bark = tint(0x63503C)
    leaf_tones = [0x2C5E26, 0x3B702E, 0x4E8435, 0x264D22]
    for b in range(7):
        d = direction(b * 2.4 + 0.15)
        side = np.cross(Z, d)
        reach = g.uniform(118.0, 215.0)
        h_tip = g.uniform(95.0, 185.0)
        mid = d * (reach * 0.48) + side * g.uniform(-24.0, 24.0) + Z * (h_tip * 0.45)
        tip = d * reach + side * g.uniform(-35.0, 35.0) + Z * h_tip
        m.tube([-Z * 25.0, d * 18.0 + Z * 14.0, mid, tip], [8.5, 6.2, 4.1, 1.8], bark, WOOD, 5, wind=0.15)
        for s in range(6):
            frac = 0.35 + 0.65 * (s / 5.0)
            hub = mid * (1 - frac) + tip * frac + side * g.uniform(-26.0, 26.0) + Z * g.uniform(-8.0, 22.0)
            for l in range(4):
                ld = direction(b * 2.4 + l * 1.57 + s * 0.6)
                ls = np.cross(Z, ld)
                col = tint(g.choice(leaf_tones)) * g.uniform(0.84, 1.16)
                m.leaf(hub, ld * g.uniform(25.0, 40.0) + Z * g.uniform(-6.0, 13.0), ls,
                       Z * g.uniform(5.0, 12.0), g.uniform(11.5, 17.5), col, 5, 0.12, 0.32, detail=True)
            # Signature tropical yellow Sea Hibiscus flower with maroon eye
            if (b + s) % 3 == 0:
                fpos = hub + Z * 9.0 + d * 8.0
                for p_idx in range(5):
                    pd = direction(p_idx * tau / 5 + s)
                    ps = np.cross(Z, pd)
                    m.leaf(fpos, pd * 7.8 + Z * 3.2, ps, Z * 1.4, 3.8, tint(0xF0BE28), 3, 0.18, 0.34, False)
                m.ellipsoid(fpos + Z * 1.5, [2.2, 2.2, 1.4], tint(0x5E1216), PAINT, 6, 4)
    return m


def jungle_banyan(far=False):
    """Cây Si / Đa Rừng Cổ Thụ (Ficus benghalensis) — massive spreading rainforest crown with aerial roots."""
    m = Shape()
    g = Random(9431 if not far else 9432)
    bark = tint(0x5B4B3A)
    height = 980.0

    # Fluted multi-column trunk
    m.tube([-Z * 75.0, Z * 40.0, Z * 280.0, Z * 520.0, Z * 720.0], [58.0, 44.0, 36.0, 28.0, 16.0], bark, WOOD, 6 if far else 9)
    for r_i in range(4 if far else 7):
        d = direction(r_i * tau / (4 if far else 7) + 0.4)
        m.tube([d * 105.0 - Z * 42.0, d * 58.0 + Z * 48.0, d * 24.0 + Z * 230.0],
               [14.0, 17.0, 15.0], bark * 0.88, WOOD, 4 if far else 5)

    # Massive arching limbs + curtains of hanging aerial roots + dense layered crown
    limbs = 5 if far else 7
    foliage = [0x1D481E, 0x285A24, 0x376C2B, 0x487B2F, 0x244F26]
    for k in range(limbs):
        ang = k * tau / limbs + g.uniform(-0.22, 0.22)
        d = direction(ang)
        side = np.cross(Z, d)
        reach = g.uniform(360.0, 520.0)
        start = Z * g.uniform(430.0, 610.0)
        mid = start + d * (reach * 0.52) + Z * g.uniform(110.0, 195.0)
        tip = start + d * reach + Z * g.uniform(165.0, 290.0)
        m.tube([start, mid, tip], [19.0, 12.5, 4.5], bark, WOOD, 4 if far else 6, wind=0.12)

        # Hanging aerial roots dropping straight down from limbs to the jungle floor
        if not far:
            for ar in range(2):
                anchor = mid * (0.45 + 0.35 * ar) + tip * (0.55 - 0.35 * ar)
                sway = side * g.uniform(-18.0, 18.0)
                m.tube([anchor, anchor * 0.5 + sway + Z * 120.0, np.array([anchor[0], anchor[1], -30.0]) + sway],
                       [3.2, 2.4, 3.8], bark * 0.82, WOOD, 4, wind=0.06)

        # Dense umbrella leaf clouds along upper limb arc
        sprays = 4 if far else 13
        for s in range(sprays):
            frac = 0.26 + 0.74 * (s / max(1, sprays - 1))
            hub = mid * (1 - frac) + tip * frac + side * g.uniform(-90.0, 90.0) + Z * g.uniform(18.0, 82.0)
            col = tint(g.choice(foliage)) * g.uniform(0.78, 1.20)
            if far:
                m.leaf(hub, d * 165.0 + Z * 35.0, side, Z * 28.0, 118.0, col, 3, 0.14, 0.30, False, cluster=True)
            else:
                for l in range(4):
                    la = ang + (l - 1.5) * 0.95 + g.uniform(-0.25, 0.25)
                    ld = direction(la)
                    ls = np.cross(Z, ld)
                    m.leaf(hub, ld * g.uniform(74.0, 124.0) + Z * g.uniform(-16.0, 34.0), ls,
                           Z * g.uniform(15.0, 32.0), g.uniform(44.0, 70.0), col, 4, 0.14, 0.32, detail=True, cluster=True)
    return m


def build():
    return {
        'Cleaver': cleaver_shape(local=False),
        'BodyCleaver': body_cleaver(),
        'SeaAlmond': sea_almond(False),
        'SeaAlmondFar': sea_almond(True),
        'WildPandanus': wild_pandanus(False),
        'WildPandanusFar': wild_pandanus(True),
        'BeachHibiscus': beach_hibiscus(),
        'JungleBanyan': jungle_banyan(False),
        'JungleBanyanFar': jungle_banyan(True),
    }
