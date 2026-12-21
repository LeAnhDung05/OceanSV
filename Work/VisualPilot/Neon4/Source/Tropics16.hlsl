// N1 Photorealistic Bamboo Culms, Dry Sheaths, Eroded Rootlets & Fractured Mossy Rocks (Isolated Trial Copy: M_Tropics16_N1)
// Strictly FP32-only (Metal SM6 Nanite safe). Zero Emissive. Non-metals strictly Metallic = 0.
//
// Key N1 upgrades vs A0 (`Tropics16.hlsl`):
//   1. BAMBOO (`kind == 7`): REMOVED A0's mismatched procedural `nodePhase = frac(p.y * 2.85 + ...)`!
//      Reads dedicated 2K `N1_Bamboo_{diff,nor,mask}` locked 1:1 to `UV0.y = node_k + local_frac` so
//      dark sheath scar & discontinuous powdery white wax collar align EXACTLY with 3D sculpted double-ring nodes!
//   2. BAMBOO SHEATHS & ROOTLETS (`kind == 2`):
//      - `Coord.y < -0.005f`: Dry papery tan-ochre culm sheaths wrapping lower nodes (fine fibrous veins, matte-dry roughness).
//      - `Coord.y >= -0.005f`: Tropical hardwood/palm bark & subtle damp downhill rootlets.
//   3. FRACTURED MOSSY ROCK (`kind == 8`, `MossSlab`):
//      Reads dedicated 2K `N1_Rock_{diff,nor,mask}` + rotated detail normal. Exposed facets remain clean
//      neutral weathered basalt/sandstone with pale worn bevels; velvety moss grows ONLY inside upward
//      ledges & moisture-retaining crevices — ZERO flat muddy green wash across vertical stone!
//
// Texture bindings for Astra 6.3 (`M_Tropics16_N1`):
//   NEW pins (3 textures for Bamboo):
//     BambooTint <- T_N1_Bamboo_diff (sRGB)
//     BambooBump <- T_N1_Bamboo_nor  (Linear Normal, DirectX +Y down)
//     BambooMask <- T_N1_Bamboo_mask (Linear RGBA: R=powdery wax bloom, G=sheath scar, B=roughness, A=AO)
//   REUSED Crag pins (swapped on isolated trial copy for MossSlab):
//     CragTint       <- T_N1_Rock_diff (sRGB)
//     CragBump       <- T_N1_Rock_nor  (Linear Normal, DirectX +Y down)
//     CragRough      <- T_N1_Rock_mask (Linear RGBA/RGB: R=crevice depth, G=moss pocket, B=roughness)
//     CragBumpDetail <- T_N1_Rock_nor  (Linear Normal at 3.2x rotated DetailUV)

float2 Field = float2(WorldCM.x, WorldCM.y) * 0.01f;
float3 SurfaceColor = Dye;
float3 Slope = float3(0.0f, 0.0f, 1.0f);
float Gloss = 0.68f;
float Metal = 0.0f;
float AmbientOcc = 1.0f;
float2 p = float2(Coord.x, Coord.y);
float uvFoot = length(fwidth(p));
float nearDetail = 1.0f - smoothstep(0.004f, 0.065f, uvFoot);
float ultraClose = 1.0f - smoothstep(0.0015f, 0.022f, uvFoot);

float worldHash = frac(sin(dot(floor(Field * 0.65f), float2(127.1f, 311.7f))) * 43758.5453f);
float randVal = (InstRand > 0.0001f) ? InstRand : worldHash;

// ============================================================================
// Kind 1: Fallback solid stems / petioles
// ============================================================================
if (Attrib.x > 0.5f && Attrib.x < 1.5f)
{
    float fib = sin(p.x * 70.0f + 1.2f * sin(p.y * 16.0f)) * nearDetail;
    SurfaceColor *= (0.94f + 0.06f * fib);
    Slope = normalize(float3(0.07f * fib, 0.02f, 1.0f));
    Gloss = 0.40f;
}
// ============================================================================
// Kind 2: Dry papery bamboo culm sheaths (Coord.y < 0) OR bark & eroded rootlets
// ============================================================================
else if (Attrib.x >= 1.5f && Attrib.x < 2.5f)
{
    if (p.y < -0.005f)
    {
        // Dry papery bamboo culm sheath wrapping lower nodes (`UV0.y in [-1.0 .. -0.02]`)
        float sv = abs(p.y);
        float parallelFib = sin(p.x * 185.0f + 1.5f * sin(sv * 18.0f)) * 0.5f + 0.5f;
        float coarseRib = sin(p.x * 58.0f + 0.8f * sin(sv * 9.0f)) * 0.5f + 0.5f;
        float drySpot = 0.5f + 0.28f * sin(p.x * 17.0f + sv * 23.0f) + 0.22f * cos(sv * 31.0f - p.x * 13.0f);
        float tipFray = smoothstep(0.72f, 0.99f, sv);

        // Warm weathered straw-tan papery bamboo sheath with subtle mottled brown weathering
        float3 sheathCol = Dye * (0.90f + 0.14f * coarseRib + 0.06f * parallelFib);
        sheathCol *= lerp(float3(0.92f, 0.86f, 0.76f), float3(1.12f, 1.04f, 0.90f), drySpot);
        sheathCol = lerp(sheathCol, sheathCol * float3(0.78f, 0.68f, 0.52f), tipFray * 0.55f);
        SurfaceColor = sheathCol;
        Slope = normalize(float3((coarseRib - 0.5f) * 0.16f + (parallelFib - 0.5f) * 0.09f * nearDetail,
                                 (drySpot - 0.5f) * 0.05f, 1.0f));
        Gloss = clamp(0.78f + 0.08f * tipFray - 0.06f * coarseRib, 0.64f, 0.92f);
        AmbientOcc = saturate(0.72f + 0.28f * smoothstep(0.04f, 0.32f, sv) - 0.10f * (1.0f - coarseRib));
    }
    else
    {
        // Palm & hardwood bark + subtle damp bamboo downhill rootlets
        float mottling = sin(15.3f * p.x + 1.68f * sin(5.0f * p.y)) * cos(3.71f * p.y + sin(7.9f * p.x));
        float3 barkMacro = (0.16f + 1.20f * BarkTint) * lerp(float3(1.0f, 1.0f, 1.0f), 0.74f + 0.52f * BarkTintDetail, nearDetail * 0.65f);
        SurfaceColor *= barkMacro * (0.97f + 0.12f * mottling) * lerp(0.88f, 1.12f, randVal);

        float furrowWave = sin(58.0f * p.x + 1.15f * sin(7.0f * p.y) + 0.53f * sin(13.0f * p.x));
        float split = exp2(-26.0f * abs(furrowWave));
        float fineRidge = sin(146.0f * p.x + 2.1f * sin(18.0f * p.y)) * nearDetail;
        float patina = smoothstep(0.42f, 0.92f, 0.51f + 0.22f * mottling + 0.27f * cos(4.9f * p.y + 5.2f * p.x));

        Slope = normalize(BarkBump * float3(0.88f, 0.88f, 1.0f) + float3(BarkBumpDetail.xy * (0.55f * nearDetail + 0.20f * ultraClose), 0.0f));
        Slope = normalize(Slope + float3(split * 0.20f * sign(furrowWave) + 0.06f * fineRidge, 0.065f * mottling, 0.0f));

        SurfaceColor *= (1.0f - split * 0.34f) * (1.0f + 0.06f * fineRidge);
        SurfaceColor = lerp(SurfaceColor, SurfaceColor * float3(0.76f, 1.02f, 0.64f), patina * 0.44f);
        Gloss = clamp(BarkRough.r, 0.54f, 0.92f);
        AmbientOcc = saturate(1.0f - 0.38f * split);
    }
}
// ============================================================================
// Kind 3: Third-person fallback skin
// ============================================================================
else if (Attrib.x >= 2.5f && Attrib.x < 3.5f)
{
    float stain = sin(p.x * 16.0f + sin(p.y * 19.0f)) * cos(p.y * 8.5f + p.x * 3.1f);
    SurfaceColor *= float3(1.03f, 0.89f, 0.78f) * (0.96f + 0.04f * stain) * SkinLight * lerp(1.0f, 0.85f, Damp);
    Gloss = lerp(0.52f, 0.21f, Damp) + 0.03f * stain;
}
// ============================================================================
// Kind 6: Woven canvas / fabric
// ============================================================================
else if (Attrib.x > 5.5f && Attrib.x < 6.5f)
{
    float thread = dot(CanvasTint, float3(0.28f, 0.56f, 0.16f));
    float wear = 0.68f + 0.32f * smoothstep(0.02f, 0.22f, thread);
    SurfaceColor *= wear * (0.54f + 2.6f * thread) * lerp(1.0f, 0.65f, Damp);
    Slope = normalize(CanvasBump * float3(0.82f, 0.82f, 1.0f));
    Gloss = lerp(clamp(CanvasRough.r, 0.64f, 0.92f), 0.42f, Damp);
}
// ============================================================================
// Kind 9: Scanned boulders & river stones
// ============================================================================
else if (Attrib.x > 8.5f)
{
    float rockTone = lerp(0.88f, 1.12f, randVal);
    SurfaceColor = ScanTint * Dye * rockTone * (0.92f - 0.20f * Moisture);
    Slope = normalize(ScanBump + float3(CragBumpDetail.xy * 0.36f * nearDetail, 0.0f));
    float mossNoise = 0.5f + 0.28f * sin(Field.x * 2.9f + Field.y * 2.1f) + 0.22f * cos(Field.y * 5.7f - Field.x * 3.4f);
    float topMoss = smoothstep(0.58f, 0.86f, NormalWS.z + 0.12f * (mossNoise - 0.5f)) * smoothstep(0.32f, 0.74f, mossNoise + 0.22f * CragRough.g);
    SurfaceColor = lerp(SurfaceColor, float3(0.052f, 0.106f, 0.032f) * (0.76f + 0.48f * mossNoise), topMoss * 0.72f);
    Gloss = lerp(clamp(ScanRough.r * 0.78f, 0.30f, 0.80f), 0.88f, topMoss * 0.82f);
}
// ============================================================================
// Kind 8: N1 Fractured Mossy Rock (`MossSlab`) — Empty top, clean mineral + crevice moss!
// ============================================================================
else if (Attrib.x > 7.5f)
{
    float rockTone = lerp(0.90f, 1.10f, randVal);
    // Unpack 2K N1_Rock_mask: R=fracture crevice depth, G=moss spore pocket, B=dry mineral roughness
    float rockCrevice = CragRough.r;
    float rockMossSlot = CragRough.g;
    float rockBaseRough = clamp(CragRough.b, 0.44f, 0.90f);

    // Vertex moss affinity encoded cleanly in (Dye.g - Dye.b) on upward shelves & concave crevices
    float vtxMoss = saturate((Dye.g - Dye.b) * 3.2f);
    float worldNoise = 0.5f + 0.28f * sin(Field.x * 2.7f - Field.y * 2.1f) + 0.22f * cos(Field.y * 4.9f + Field.x * 3.6f);
    float upShelf = smoothstep(0.40f, 0.78f, NormalWS.z + 0.12f * (worldNoise - 0.5f));
    // Soft velvety forest moss clings organically to upper weathered shelves & damp pockets (NEVER neon crack lines!)
    float mossMask = saturate(
        upShelf * smoothstep(0.18f, 0.64f, rockMossSlot * 0.55f + rockCrevice * 0.35f + vtxMoss * 0.78f + 0.26f * worldNoise)
        + rockCrevice * vtxMoss * 0.42f * smoothstep(0.24f, 0.58f, NormalWS.z)
    );

    // Clean neutral mineral basalt/sandstone (normalize Dye luminance so vertex green channel doesn't tint bare stone green!)
    float dyeLuma = dot(Dye, float3(0.30f, 0.55f, 0.15f));
    float3 bareStone = CragTint * lerp(float3(dyeLuma, dyeLuma, dyeLuma), Dye, 0.35f) * rockTone * 1.18f;
    // Slight warm/cool mineral variation across fractured rock planes
    bareStone *= lerp(float3(0.94f, 0.96f, 0.99f), float3(1.06f, 1.02f, 0.95f), worldNoise);
    // Deep muted velvety tropical olive-emerald moss (natural botanical value, matte roughness 0.90)
    float3 mossAlbedo = float3(0.048f, 0.088f, 0.028f) * (0.80f + 0.38f * worldNoise + 0.22f * rockMossSlot);

    SurfaceColor = lerp(bareStone, mossAlbedo, mossMask * 0.82f);
    // Crisp fractured rock normal + rotated micro-grain; soften gently inside velvety moss tufts
    float3 rockNorm = normalize(float3(CragBump.xy * 1.05f + CragBumpDetail.xy * 0.44f * nearDetail, max(0.26f, CragBump.z)));
    float3 mossNorm = normalize(float3(CragBumpDetail.xy * 1.18f, 0.72f));
    Slope = normalize(lerp(rockNorm, mossNorm, mossMask * 0.55f));

    Gloss = lerp(rockBaseRough, 0.88f, mossMask * 0.88f);
    // Wet darkening & sheen on bare mineral faces when damp (moss stays matte velvet!)
    float dampRock = saturate(Moisture * 0.85f + rockCrevice * 0.22f * Moisture) * (1.0f - mossMask * 0.82f);
    SurfaceColor *= lerp(1.0f, 0.56f, dampRock);
    Gloss = lerp(Gloss, 0.18f, dampRock * 0.78f);
    AmbientOcc = saturate(1.0f - 0.38f * rockCrevice - 0.10f * mossMask * rockCrevice);
}
// ============================================================================
// Kind 7: N1 Hero Bamboo Culms — 1:1 locked to real 3D double-ring nodes!
// ZERO fake procedural `2.85 * p.y` zigzag bands!
// ============================================================================
else if (Attrib.x > 6.5f)
{
    // Integer internode index along culm (`Coord.y` = k at every real 3D node!)
    float internodeId = floor(p.y + 0.06f);
    float nodeRand = frac(sin(internodeId * 127.1f + randVal * 311.7f) * 43758.5453f);

    // Sample 2K N1_Bamboo maps directly at UV0 (wraps seamlessly in U and every 1.0 unit in V = exact 1 internode!)
    float waxBloom = BambooMask.r;
    float sheathScar = BambooMask.g;
    float baseRough = clamp(BambooMask.b, 0.24f, 0.90f);
    float mapAO = (BambooMask.a > 0.02f) ? BambooMask.a : 1.0f;

    // Natural per-internode olive-ochre-jade variation (breaks mechanical uniformity without fake stripes!)
    float3 internodeShift = lerp(float3(0.94f, 1.04f, 0.92f), float3(1.08f, 1.00f, 0.84f), nodeRand);
    // Subtle micro silica sheen shimmer at 0.5 m (organic broken grain, NOT zebra lines!)
    float microGrain = sin(p.x * 195.0f + 2.2f * sin(p.y * 8.0f + p.x * 11.0f)) * ultraClose * 0.025f;

    SurfaceColor = Dye * lerp(float3(1.0f, 1.0f, 1.0f), BambooTint * 1.14f, 0.92f) * internodeShift;
    SurfaceColor *= (1.0f + microGrain);
    // Modulate powdery silver-white wax collar organically per internode so adjacent nodes differ subtly
    float waxStrength = waxBloom * lerp(0.55f, 1.0f, frac(nodeRand * 5.71f));
    SurfaceColor = lerp(SurfaceColor, SurfaceColor * 0.72f + float3(0.24f, 0.25f, 0.20f), waxStrength * 0.42f);

    // DirectX 2K bamboo normal (sculpted sheath scar groove + organic broken silica micro-fibers)
    Slope = normalize(float3(BambooBump.xy * 1.06f + float2(microGrain * 1.4f, 0.0f), max(0.28f, BambooBump.z)));

    // Glossy waxy silica rind (0.30..0.44) contrasting crisply against chalky matte wax collar (0.74) & fibrous scar (0.84)
    Gloss = clamp(baseRough + 0.14f * waxStrength + 0.08f * sheathScar, 0.24f, 0.90f);
    AmbientOcc = saturate(mapAO * (1.0f - 0.14f * sheathScar));
}
// ============================================================================
// Kind 5: Knapped stone tools & hand-forged Dao Phay (preserved cleanly, FP32)
// ============================================================================
else if (Attrib.x > 4.5f && Attrib.x < 5.5f)
{
    if (Attrib.y > 0.5f)
    {
        float bevelLine = 0.63f + 0.036f * sin(p.x * 29.0f + 0.7f) + 0.020f * cos(p.x * 61.0f - 1.1f);
        float bladeZone = smoothstep(0.24f, 0.30f, p.x);
        float bevelMask = smoothstep(bevelLine - 0.024f, bevelLine + 0.030f, p.y) * bladeZone;
        float grind = 0.5f + 0.30f * sin(p.y * 320.0f + p.x * 86.0f) + 0.20f * cos(p.y * 560.0f - p.x * 48.0f);
        float3 forgedIron = float3(0.052f, 0.048f, 0.046f) * (0.82f + 0.30f * sin(p.x * 42.0f + cos(p.y * 27.0f)));
        float3 groundSteel = float3(0.70f, 0.74f, 0.78f) * (0.86f + 0.22f * grind);
        SurfaceColor = lerp(forgedIron, groundSteel, bevelMask);
        Metal = lerp(0.74f, 0.96f, bevelMask);
        Gloss = lerp(0.48f, 0.16f, bevelMask);
    }
    else
    {
        float grit = dot(CragTint, float3(0.30f, 0.55f, 0.15f));
        SurfaceColor *= 0.62f + 1.25f * grit;
        Slope = normalize(float3(CragBump.xy * 0.55f + CragBumpDetail.xy * 0.35f * nearDetail, 1.0f));
        Gloss = clamp(lerp(0.46f, 0.20f, Damp), 0.16f, 0.68f);
    }
}
// ============================================================================
// Kind 4: Twisted sisal/hemp rope lashing
// ============================================================================
else if (Attrib.x >= 3.5f)
{
    float twist = p.x * 84.0f + p.y * 42.0f + 1.4f * sin(p.y * 18.0f);
    float plyWave = sin(twist);
    float plyGroove = exp(-14.0f * abs(plyWave));
    SurfaceColor *= (0.88f + 0.14f * plyWave) * (1.0f - 0.32f * plyGroove) * lerp(1.0f, 0.80f, Damp * 0.70f);
    Slope = normalize(float3(0.22f * cos(twist), 0.14f * plyWave, 1.0f));
    Gloss = clamp(lerp(0.82f, 0.44f, Damp), 0.34f, 0.94f);
    AmbientOcc = saturate(1.0f - 0.42f * plyGroove);
}

// Rain wetness on bamboo & bark (non-rock; rock handles its own moss-aware wetness above)
if ((Attrib.x > 1.5f && Attrib.x < 2.5f) || (Attrib.x > 6.5f && Attrib.x < 7.5f))
{
    Gloss = lerp(Gloss, 0.20f, Moisture * 0.76f);
    SurfaceColor *= (1.0f - 0.20f * Moisture);
}

// Gentle RVT Ground Blending at base contact (Bamboo = 14 cm, Bark = 18 cm, Rock = 24 cm)
// Never overwhelms sculpted bamboo nodes or fractures!
float blendHeight = (Attrib.x > 7.5f) ? 24.0f : ((Attrib.x > 6.5f) ? 14.0f : ((Attrib.x >= 1.5f && Attrib.x < 2.5f) ? 18.0f : 0.0f));
if (blendHeight > 0.5f)
{
    float heightAboveGround = float(WorldCM.z) - RvtHeight;
    float worldNoise = 0.5f * sin(Field.x * 4.7f + sin(Field.y * 3.9f)) + 0.5f * cos(Field.y * 8.3f - Field.x * 6.1f);
    float noisyHeight = heightAboveGround + worldNoise * 5.0f;
    float blendMask = pow(saturate(noisyHeight / blendHeight), 1.65f);
    float rvtHasColor = step(0.002f, dot(RvtColor, float3(1.0f, 1.0f, 1.0f)));
    float rvtInRange = step(-100.0f, heightAboveGround) * step(heightAboveGround, blendHeight * 3.5f);
    float rvtUse = (1.0f - blendMask) * rvtHasColor * rvtInRange;

    SurfaceColor = lerp(SurfaceColor, RvtColor * lerp(0.86f, 1.0f, blendMask), rvtUse * 0.78f);
    Gloss = lerp(Gloss, clamp(RvtRough, 0.42f, 0.92f), rvtUse * 0.75f);
    AmbientOcc *= lerp(0.68f, 1.0f, saturate(heightAboveGround / max(8.0f, blendHeight * 0.70f)) * rvtHasColor * rvtInRange + (1.0f - rvtHasColor * rvtInRange));
}
