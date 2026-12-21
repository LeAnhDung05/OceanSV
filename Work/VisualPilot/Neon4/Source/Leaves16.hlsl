// N1+ Photorealistic Tropical Foliage, Macro Grass & 3D Litter Shader (Isolated Trial Copy: M_Leaves16_N1)
// Strictly FP32-only (Metal SM6 Nanite safe). Zero Emissive, Metallic = 0.
//
// Routing by `LeafClass` parameter + Vertex UV1.x (`Attrib.x` = kind):
//   - LeafClass > 1.5  (`DryLeaves3D` 3D forest-floor micro-debris — NEVER untextured flat tris!):
//       * `Coord.y < -0.85`: Half-embedded 3D trail pebbles (mineral grit normal, stone roughness, 0 SSS)
//       * `-0.85 <= Coord.y < -0.02`: 3D fallen woody twigs (fibrous bark normal, matte wood roughness, 0 SSS)
//       * `Coord.y >= -0.02` & `Attrib.x > 10.5`: 3D curled fallen bamboo leaves (2K N1_Grass parallel veins!)
//       * `Coord.y >= -0.02` & `Attrib.x <= 10.5`: 3D curled decayed broadleaf shards (2K N1_Taro pinnate veins!)
//   - 0.5 < LeafClass <= 1.5 (`Bamboo` crown leaves):
//       * Solid geometric bamboo leaves shaded with 2K parallel-vein `N1_Grass_{diff,nor,mask}` (Coverage = 1)
//   - LeafClass <= 0.5:
//       * `Attrib.x < 9.5`: Broad tropical leaf (`Taro`) reading 2K `N1_Taro_{diff,nor,mask}` (petiole when `Coord.y < -0.005`)
//       * `10.5 < Attrib.x <= 11.5`: Dedicated Macro Monocot Grass (`FineGrass`, `Sedge`, `ShadeGrass`, `Grass`)
//         reading 2K parallel-vein `N1_Grass_{diff,nor,mask}` with bold rib relief & root-contact grounding!
//       * `9.5 < Attrib.x <= 10.5`: Cutout ferns (`FernTint`, `FernBump`, `FernMask`, `FernRough`).
//       * `Attrib.x > 11.5`: Overhead 24-leaf canopy spray atlas (`CanopyTint`, `CanopyBump`, `CanopyMask`).

float2 Field = float2(WorldCM.x, WorldCM.y) * 0.01f;
float2 p = float2(Coord.x, Coord.y);
float f = length(fwidth(p));
float closeLeaf = 1.0f - smoothstep(0.006f, 0.075f, f);
float ultraLeaf = 1.0f - smoothstep(0.0018f, 0.026f, f);
float topFace = saturate(FaceSign);

float worldHash = frac(sin(dot(floor(Field * 0.9f), float2(127.1f, 311.7f))) * 43758.5453f);
float randVal = (InstRand > 0.0001f) ? InstRand : worldHash;

float3 SurfaceColor = Dye;
float3 Slope = float3(0.0f, 0.0f, 1.0f);
float Gloss = 0.46f;
float Coverage = 1.0f;
float thickness = 0.72f;
float mapAO = 1.0f;
float isDryDebris = step(1.5f, LeafClass);
float isBambooCrown = step(0.5f, LeafClass) * (1.0f - isDryDebris);

// Subtle rain/dew bead field (waxy hydrophobic beads on living upper surfaces only)
float2 beadUV = float2(p.x * 16.0f, abs(p.y) * 28.0f);
float2 beads = frac(beadUV) - 0.5f;
float beadKey = frac(sin(dot(floor(beadUV), float2(13.57f, 5.83f))) * 1319.7f);
float dewDrop = closeLeaf * topFace * (1.0f - isDryDebris)
              * smoothstep(0.76f, 0.92f, beadKey + 0.18f * Moisture)
              * (1.0f - smoothstep(0.025f, 0.22f, length(beads)));

// ============================================================================
// BRANCH A: 3D Forest-Floor Micro-Debris (`DryLeaves3D`, LeafClass > 1.5)
// Real textured fallen bamboo leaves, decayed broadleaves, woody twigs & soil pebbles!
// ============================================================================
if (LeafClass > 1.5f)
{
    Coverage = 1.0f;
    if (p.y < -0.85f)
    {
        // Half-embedded 3D trail pebbles: mineral micro-grain normal & stone roughness, ZERO SSS
        float2 stoneP = float2(p.x * 18.0f, (p.y + 1.45f) * 18.0f);
        float grit1 = sin(stoneP.x * 3.1f + cos(stoneP.y * 2.7f)) * cos(stoneP.y * 3.5f - sin(stoneP.x * 2.3f));
        float grit2 = sin(stoneP.x * 9.4f - stoneP.y * 7.8f) * closeLeaf;
        SurfaceColor = Dye * (0.90f + 0.14f * grit1 + 0.08f * grit2);
        Slope = normalize(float3(
            GrassBump.yx * 0.65f + float2(0.18f * grit1 + 0.10f * grit2, 0.14f * grit2),
            0.85f
        ));
        Gloss = clamp(0.66f + 0.14f * grit1 - 0.34f * Moisture, 0.22f, 0.88f);
        thickness = 0.0f;
        mapAO = saturate(0.84f + 0.12f * grit1);
    }
    else if (p.y < -0.02f)
    {
        // 3D fallen woody twigs: longitudinal bark striations & matte weathered wood roughness, ZERO SSS
        float barkV = abs(p.y);
        float barkFib = sin(p.x * 42.0f + 1.8f * sin(barkV * 16.0f)) * 0.55f
                      + sin(p.x * 115.0f - barkV * 24.0f) * 0.35f * closeLeaf;
        SurfaceColor = Dye * (0.88f + 0.18f * barkFib);
        Slope = normalize(float3(
            GrassBump.xy * 0.95f + float2(0.16f * barkFib, 0.04f * sin(barkV * 35.0f)),
            max(0.32f, GrassBump.z)
        ));
        Gloss = clamp(0.84f - 0.08f * barkFib - 0.30f * Moisture, 0.32f, 0.94f);
        thickness = 0.0f;
        mapAO = saturate(0.76f + 0.16f * barkFib);
    }
    else if (Attrib.x > 10.5f)
    {
        // 3D curled fallen bamboo needles: crisp 2K parallel monocot venation from N1_Grass_*
        SurfaceColor = Dye * lerp(float3(1.0f, 1.0f, 1.0f), GrassTint * 1.20f, 0.88f);
        Slope = normalize(float3(GrassBump.xy * 1.38f, max(0.28f, GrassBump.z)));
        float gRough = (GrassMask.b > 0.02f) ? GrassMask.b : GrassRough.r;
        Gloss = lerp(0.82f, clamp(gRough + 0.16f, 0.46f, 0.88f), topFace);
        thickness = 0.12f;
        mapAO = saturate(((GrassMask.a > 0.02f) ? GrassMask.a : 0.92f) * 0.88f);
    }
    else
    {
        // 3D curled decayed broadleaf shards: crisp 2K pinnate venation from N1_Taro_* (NO Taro alpha clip!)
        SurfaceColor = Dye * lerp(float3(1.0f, 1.0f, 1.0f), LeafTint * 1.22f, 0.86f);
        Slope = normalize(float3(LeafBump.xy * 1.35f, max(0.28f, LeafBump.z)));
        Gloss = lerp(0.84f, clamp(LeafMask.b + 0.20f, 0.46f, 0.88f), topFace);
        thickness = 0.14f;
        mapAO = saturate(LeafMask.a * 0.86f);
    }
}
// ============================================================================
// BRANCH B: Bamboo Crown Leaves (0.5 < LeafClass <= 1.5)
// Real monocot parallel bamboo venation, waxy sheen & backlit canopy glow!
// ============================================================================
else if (LeafClass > 0.5f)
{
    Coverage = 1.0f;
    float microRibB = sin((saturate(p.x) - 0.5f) * 160.0f) * ultraLeaf;
    SurfaceColor = Dye * lerp(float3(1.0f, 1.0f, 1.0f), GrassTint * 1.20f, 0.86f) * (0.97f + 0.045f * microRibB);
    SurfaceColor *= lerp(float3(1.07f, 1.09f, 0.95f), float3(1.0f, 1.0f, 1.0f), topFace);
    Slope = normalize(float3(
        GrassBump.xy * 1.28f + float2(0.06f * microRibB, 0.0f) + beads * dewDrop * 0.65f,
        max(0.28f, GrassBump.z)
    ));
    float gRoughB = (GrassMask.b > 0.02f) ? GrassMask.b : GrassRough.r;
    Gloss = lerp(0.74f, clamp(gRoughB * 0.94f, 0.26f, 0.72f), topFace);
    Gloss = lerp(Gloss, 0.12f, dewDrop * 0.65f);
    thickness = saturate(max(0.22f, GrassMask.g) * 0.86f);
    mapAO = (GrassMask.a > 0.02f) ? GrassMask.a : 0.96f;
}
// ============================================================================
// BRANCH 1: Broad Tropical Leaf — Taro (`kind == 1`, Attrib.x < 9.5)
// ============================================================================
else if (Attrib.x < 9.5f)
{
    if (p.y < -0.005f)
    {
        float stemV = abs(p.y);
        float fiber = sin(p.x * 64.0f + 1.4f * sin(stemV * 14.0f)) * closeLeaf;
        float fineFib = sin(p.x * 160.0f + 0.8f * sin(stemV * 24.0f)) * ultraLeaf;
        float groove = exp(-28.0f * (p.x - 0.5f) * (p.x - 0.5f));
        float baseSoil = 1.0f - smoothstep(0.0f, 0.35f, stemV);

        float3 stalkCol = Dye * (0.94f + 0.045f * fiber + 0.025f * fineFib);
        stalkCol *= lerp(float3(1.0f, 1.0f, 1.0f), float3(0.78f, 0.74f, 0.62f), baseSoil * 0.45f);
        SurfaceColor = stalkCol;
        Slope = normalize(float3(0.075f * fiber + 0.035f * fineFib, 0.025f * groove, 1.0f));
        Gloss = clamp(0.36f + 0.06f * baseSoil - 0.14f * Moisture * 0.6f, 0.18f, 0.68f);
        Coverage = 1.0f;
        thickness = 0.24f;
        mapAO = saturate(0.86f + 0.14f * smoothstep(0.0f, 0.28f, stemV) - 0.08f * groove);
    }
    else
    {
        float2 bUV = saturate(p);
        float mottle = 0.5f + 0.25f * sin(24.0f * bUV.x + 2.8f * cos(11.0f * bUV.y))
                     + 0.25f * cos(16.0f * bUV.y - 2.4f * bUV.x);

        float3 bladeCol = Dye * lerp(float3(1.0f, 1.0f, 1.0f), LeafTint * 1.12f, 0.94f);
        bladeCol *= (0.95f + 0.08f * mottle);
        bladeCol *= lerp(float3(1.08f, 1.12f, 0.96f), float3(1.0f, 1.0f, 1.0f), topFace);

        float3 nBase = float3(LeafBump.xy * 1.08f + beads * dewDrop * (0.75f + 1.6f * Moisture), max(0.28f, LeafBump.z));
        Slope = normalize(nBase);

        float upperRough = clamp(LeafMask.b, 0.24f, 0.78f);
        Gloss = lerp(0.76f, upperRough, topFace);
        Gloss = lerp(Gloss, 0.10f, dewDrop * 0.78f);

        Coverage = LeafMask.r;
        thickness = saturate(LeafMask.g);
        mapAO = LeafMask.a;
        SurfaceColor = bladeCol;
    }
}
// ============================================================================
// BRANCH 2: Overhead 24-Leaf Canopy Spray Atlas (`kind == 12`, Attrib.x > 11.5)
// ============================================================================
else if (Attrib.x > 11.5f)
{
    float stain = 0.5f + 0.25f * sin(26.0f * p.x + 3.0f * cos(12.0f * p.y)) + 0.25f * cos(15.0f * p.y - 2.5f * p.x);
    float distBoost = smoothstep(0.055f, 0.22f, f) * 0.20f;
    Coverage = saturate(CanopyMask.r + distBoost);
    SurfaceColor = Dye * (CanopyTint * 1.24f) * (0.92f + 0.14f * stain);
    Slope = normalize(float3(CanopyBump.xy * 1.15f, max(0.28f, CanopyBump.z)));
    thickness = saturate(CanopyMask.g * 0.90f);
    Gloss = lerp(0.80f, clamp(CanopyMask.b * 0.96f, 0.26f, 0.62f), topFace);
    mapAO = CanopyMask.a;
}
// ============================================================================
// BRANCH 3: Dedicated Macro Monocot Grass (`kind == 11`, 10.5 < Attrib.x <= 11.5)
// Reads upgraded 2K parallel-vein N1_Grass_{diff,nor,mask} with bold rib relief & root grounding!
// ============================================================================
else if (Attrib.x > 10.5f)
{
    float2 gUV = saturate(p);
    // Crisp high-frequency capillary striation reinforcing 2K N1_Grass_nor at 0.5 m macro close-up
    float microRib = sin((gUV.x - 0.5f) * 210.0f + 1.2f * sin(gUV.y * 8.0f)) * ultraLeaf;
    float dryTip = smoothstep(0.78f, 0.98f, gUV.y);
    float rootCollar = 1.0f - smoothstep(0.0f, 0.26f, gUV.y);

    // Rich botanical vascular rib contrast (paler translucent ribs vs deeper chlorophyll valleys!)
    SurfaceColor = Dye * lerp(float3(1.0f, 1.0f, 1.0f), GrassTint * 1.24f, 0.96f) * (0.96f + 0.055f * microRib);
    // Slightly paler dusty-matte reverse face on real sedge/palm-grass blades
    SurfaceColor *= lerp(float3(1.08f, 1.10f, 0.94f), float3(1.0f, 1.0f, 1.0f), topFace);
    // Subtle earthy humus-contact warming right at soil emergence so tufts never look floating-lime
    SurfaceColor = lerp(SurfaceColor, SurfaceColor * float3(0.84f, 0.76f, 0.62f), rootCollar * 0.42f);

    // Bold parallel vascular rib normal (unmistakable in Game AND WorldNormal at 0.5 m & 2 m!)
    Slope = normalize(float3(
        GrassBump.xy * 1.50f + float2(0.095f * microRib, 0.0f) + beads * dewDrop * (0.45f + 0.90f * Moisture),
        max(0.24f, GrassBump.z)
    ));

    Coverage = GrassMask.r;
    // Vascular SSS: thin lamina between ribs glows golden-green backlit; thick keel & dry tips stay opaque
    thickness = saturate(max(0.14f, GrassMask.g) * (1.0f - 0.36f * dryTip) * (1.0f - 0.45f * rootCollar));

    // Wide calibrated monocot cuticle roughness: waxy sheen (0.25..0.38) on ribs vs rough dry straw tips (0.84)
    float texRough = (GrassMask.b > 0.02f) ? GrassMask.b : GrassRough.r;
    Gloss = lerp(0.76f, clamp(texRough, 0.25f, 0.86f), topFace);
    Gloss = lerp(Gloss, 0.11f, dewDrop * 0.68f);
    mapAO = (GrassMask.a > 0.02f) ? GrassMask.a : 1.0f;
}
// ============================================================================
// BRANCH 4: Cutout Ferns (`kind == 10`, 9.5 < Attrib.x <= 10.5)
// ============================================================================
else
{
    Coverage = FernMask.r;
    SurfaceColor = Dye * FernTint;
    Slope = normalize(float3(FernBump.xy * 1.05f + beads * dewDrop * 0.45f, max(0.28f, FernBump.z)));
    thickness = 0.86f;
    Gloss = lerp(0.78f, clamp(FernRough.r * 0.72f, 0.26f, 0.56f), topFace);
    mapAO = 1.0f;
}

// Per-instance organic HueShift & Value modulation (rich natural olive/emerald/straw diversity!)
float grassFlag = (1.0f - isDryDebris) * (1.0f - isBambooCrown) * step(10.5f, Attrib.x) * (1.0f - step(11.5f, Attrib.x));
float hueSpread = lerp(0.022f, 0.032f, grassFlag) * (1.0f - 0.55f * isDryDebris);
float hueAngle = lerp(-hueSpread, hueSpread, randVal) * 6.2831853f;
float cosH = cos(hueAngle);
float sinH = sin(hueAngle);
float3 kAxis = float3(0.57735f, 0.57735f, 0.57735f);
SurfaceColor = max(float3(0.004f, 0.004f, 0.004f),
    SurfaceColor * cosH + cross(kAxis, SurfaceColor) * sinH + kAxis * dot(kAxis, SurfaceColor) * (1.0f - cosH));
float brightMult = lerp(lerp(0.86f, 0.80f, grassFlag), lerp(1.12f, 1.15f, grassFlag), frac(randVal * 3.173f + 0.21f));
SurfaceColor *= brightMult * LeafLight;

// Natural humid canopy shade modulation & rain darkening
float humid = 0.5f + 0.26f * sin(0.302f * Field.x + 0.471f * Field.y) + 0.24f * cos(0.72f * Field.x - 0.37f * Field.y);
SurfaceColor *= lerp(float3(0.91f, 0.96f, 0.99f), float3(1.09f, 1.03f, 0.90f), humid);
SurfaceColor *= (1.0f - lerp(0.15f, 0.26f, isDryDebris) * Moisture);

// Grounding root shadow on grass tufts (anchors clump visually into dark forest humus!)
float baseOcc = grassFlag * (1.0f - smoothstep(0.0f, 0.42f, saturate(p.y)));
SurfaceColor *= (1.0f - 0.30f * baseOcc);

// Calibrated Backlit Subsurface Scattering (modulated strictly by 2K vascular mask.g; 0 on twigs & pebbles!)
float tipLight = smoothstep(0.24f, 0.92f, saturate(p.y));
float3 sssTint = float3(0.44f, 0.66f, 0.12f);
float3 Transmission = saturate(SurfaceColor * lerp(float3(0.86f, 1.04f, 0.54f), sssTint * 2.05f, 0.56f)
    * thickness * (1.0f - 0.32f * baseOcc) * (0.85f + 0.35f * tipLight) * LeafLight * 0.88f);

// Wet rain gloss & physically grounded roughness bounds (never plastic 0.05!)
Gloss = lerp(Gloss, lerp(0.42f, 0.16f, topFace), Moisture * lerp(0.72f, 0.60f, isDryDebris));
Gloss = clamp(Gloss, 0.14f, 0.92f);

// Grounding Ambient Occlusion fused with 2K vascular crevice AO
float rootAO = lerp(lerp(0.62f, 0.46f, grassFlag), 1.0f, smoothstep(0.0f, 0.40f, saturate(p.y)));
float AmbientOcc = saturate(lerp(rootAO, 0.90f, isDryDebris) * (1.0f - 0.22f * baseOcc) * lerp(0.62f, 1.0f, mapAO));
