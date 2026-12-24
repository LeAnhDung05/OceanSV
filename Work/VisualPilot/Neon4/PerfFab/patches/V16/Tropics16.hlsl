// Ultra-Detail Tropical Bark, Bamboo Nodes, Wet-Line Mossy Rocks, Knapped Stone Tools, Twisted Rope & Forged Dao Phay (v20)
// Boosts close-up bark relief & crevice AO, adds sea/creek waterline wetness to rocks & roots, and strengthens RVT ground blending.
float2 Field = WorldCM.xy * 0.01;
float3 wPosM = WorldCM * 0.01;
float3 SurfaceColor = Dye;
float3 Slope = float3(0.0, 0.0, 1.0);
float Gloss = 0.70;
float Metal = 0.0;
float AmbientOcc = 1.0;
float2 p = Coord;
float uvFoot = length(fwidth(p));
float nearDetail = 1.0 - smoothstep(0.004, 0.075, uvFoot);
float ultraClose = 1.0 - smoothstep(0.0015, 0.026, uvFoot);

float worldHash = frac(sin(dot(floor(Field * 0.65), float2(127.1, 311.7))) * 43758.5453);
float randVal = (InstRand > 0.0001) ? InstRand : worldHash;

// Kind 1: Stems / leaf petioles
if (Attrib.x > 0.5 && Attrib.x < 1.5)
{
    float axis = abs(p.x - 0.5);
    float vein = abs(frac((p.y - 0.41 * axis) * 19.0) - 0.5);
    float mid = 1.0 - smoothstep(0.001, 0.027, axis);
    float rib = (1.0 - smoothstep(0.0, 0.09, vein)) * (1.0 - smoothstep(0.004, 0.045, fwidth(p.y)));
    float leafTone = 0.96 + 0.058 * sin(p.y * 19.0 + p.x * 7.0) + 0.043 * cos(p.y * 41.0 - p.x * 13.0);
    float closeLeaf = 1.0 - smoothstep(0.004, 0.056, uvFoot);
    float2 beads = frac(p * float2(15.0, 33.0)) - 0.5;
    float key = frac(sin(dot(floor(p * float2(15.0, 33.0)), float2(13.57, 5.83))) * 1319.7);
    float drop = closeLeaf * smoothstep(0.78, 0.91, key) * (1.0 - smoothstep(0.022, 0.23, length(beads)));
    SurfaceColor *= leafTone * (0.89 + 0.39 * mid + 0.13 * rib + 0.085 * closeLeaf * sin(89.0 * p.y + 6.0 * axis));
    Slope = normalize(float3(0.14 * sign(p.x - 0.5) * mid, 0.045 * rib, 1.0) + float3(beads * drop * 2.1, 0.0));
    Gloss = 0.38 - 0.10 * mid - 0.24 * drop;
}
// Kind 2: Palm & hardwood bark + fallen windfall roots + carved hardwood tool shafts
else if (Attrib.x >= 1.5 && Attrib.x < 2.5)
{
    float mottling = sin(15.3 * p.x + 1.68 * sin(5.0 * p.y)) * cos(3.71 * p.y + sin(7.9 * p.x));
    // Richer weathered tropical bark color (less pale chalky grey on close-up coconut trunks & windfalls)
    float3 barkMacro = (0.12 + 1.18 * BarkTint) * lerp(float3(1.0, 1.0, 1.0), 0.66 + 0.68 * BarkTintDetail, nearDetail * 0.78);
    SurfaceColor *= barkMacro * float3(0.92, 0.88, 0.82) * (0.97 + 0.16 * mottling) * lerp(0.84, 1.14, randVal);

    float furrowWave = sin(62.0 * p.x + 1.35 * sin(7.5 * p.y) + 0.58 * sin(14.0 * p.x));
    float split = exp2(-22.0 * abs(furrowWave));
    float fineRidge = sin(162.0 * p.x + 2.2 * sin(19.0 * p.y)) * nearDetail;
    float palmRing = exp2(-36.0 * abs(sin(23.0 * p.y + 0.45 * sin(6.0 * p.x)))) * nearDetail * 0.82;
    float patina = smoothstep(0.40, 0.90, 0.51 + 0.22 * mottling + 0.27 * cos(4.9 * p.y + 5.2 * p.x));

    // Stronger multi-scale bark normal & detail normal relief for crisp close-up foreground trunks
    Slope = normalize(BarkBump * float3(1.18, 1.18, 1.0) + float3(BarkBumpDetail.xy * (0.88 * nearDetail + 0.36 * ultraClose), 0.0));
    Slope = normalize(Slope + float3(split * 0.34 * sign(furrowWave) + 0.11 * fineRidge, 0.10 * mottling + 0.24 * palmRing, 0.0));

    SurfaceColor *= (1.0 - split * 0.42 - palmRing * 0.28) * (1.0 + 0.08 * fineRidge);
    SurfaceColor = lerp(SurfaceColor, SurfaceColor * float3(0.70, 1.02, 0.56), patina * 0.58);

    float colonies = sin(9.6 * Field.x - 13.2 * Field.y + p.y * 6.0) + 0.5 * cos(35.0 * p.x + 23.0 * p.y);
    float crust = smoothstep(0.64, 1.22, colonies + 0.41 * mottling + 0.24 * patina) * nearDetail;
    float flakes = smoothstep(0.08, 0.79, sin(51.0 * p.y + 1.73 * sin(29.0 * p.x)) * cos(86.0 * p.x + 9.0 * p.y));
    SurfaceColor = lerp(SurfaceColor, float3(0.132, 0.162, 0.088) * (0.58 + 0.54 * flakes), crust * (0.32 + 0.44 * flakes));
    Slope = normalize(Slope + crust * float3(0.22 * flakes, -0.14, 0.0));

    float rootClimber = saturate(1.0 - (WorldCM.z - RvtHeight) / 135.0) * step(0.002, dot(RvtColor, float3(1.0, 1.0, 1.0)));
    float trunkMoss = smoothstep(0.30, 0.72, 0.52 * NormalWS.z + 0.46 * rootClimber + 0.26 * patina + 0.22 * Moisture)
                    * smoothstep(0.26, 0.74, CragTint.g * 1.4 + 0.35 * mottling);
    SurfaceColor = lerp(SurfaceColor, float3(0.044, 0.102, 0.029) * (0.72 + 0.56 * flakes), trunkMoss * 0.68);
    Slope = normalize(lerp(Slope, normalize(CragBumpDetail * float3(1.22, 1.22, 1.0)), trunkMoss * 0.50));

    float shaftGloss = lerp(clamp(BarkRough.r, 0.58, 0.94), 0.48, ultraClose * (1.0 - split) * (1.0 - crust) * 0.42);
    Gloss = lerp(lerp(shaftGloss, 0.84, crust), 0.90, trunkMoss * 0.78);
    AmbientOcc = saturate(1.0 - 0.46 * split - 0.26 * palmRing - 0.16 * crust * (1.0 - flakes));
}
// Kind 3: Third-person fallback skin
else if (Attrib.x >= 2.5 && Attrib.x < 3.5)
{
    float stain = sin(p.x * 16.0 + sin(p.y * 19.0)) * cos(p.y * 8.5 + p.x * 3.1);
    float poresNear = 1.0 - smoothstep(0.003, 0.015, uvFoot);
    float fine = sin(p.x * 190.0 + sin(p.y * 88.0)) * cos(p.y * 148.0);
    float crease = 1.0 - smoothstep(0.0, 0.10, abs(sin(p.x * 26.0 + 0.7 * sin(p.y * 7.0))));
    float mottling = sin(11.0 * p.x + 2.0 * cos(p.y * 10.0)) * sin(8.0 * p.y - 1.7 * cos(19.0 * p.x));
    SurfaceColor *= float3(1.03, 0.89, 0.78) * (0.95 + 0.06 * mottling + 0.025 * stain);
    SurfaceColor *= 1.0 - 0.035 * crease * poresNear;
    SurfaceColor *= SkinLight * float3(1.06, 0.985, 0.965) * lerp(1.0, 0.85, Damp);
    Slope = normalize(float3(float2(0.016 * fine + 0.022 * crease, 0.014 * mottling) * poresNear, 1.0));
    Gloss = lerp(0.52, 0.21, Damp) + 0.03 * stain;
}
// Kind 6: Woven canvas / fabric
else if (Attrib.x > 5.5 && Attrib.x < 6.5)
{
    float thread = dot(CanvasTint, float3(0.28, 0.56, 0.16));
    float wear = 0.68 + 0.32 * smoothstep(0.02, 0.22, thread);
    SurfaceColor *= wear * (0.54 + 2.6 * thread) * lerp(1.0, 0.65, Damp);
    Slope = normalize(CanvasBump * float3(0.82, 0.82, 1.0));
    Gloss = lerp(clamp(CanvasRough.r, 0.64, 0.92), 0.42, Damp);
}
// Kind 9: Scanned boulders & river stones (Dual-scale grain + World-Aligned Top Moss + Sea/Creek Wetness)
else if (Attrib.x > 8.5)
{
    float rockTone = lerp(0.86, 1.14, randVal);
    SurfaceColor = ScanTint * Dye * rockTone * (0.90 - 0.22 * Moisture);
    float lichens = smoothstep(0.26, 0.80, ScanTint.g * 2.4 - ScanTint.b + 0.30 * CragTint.g);
    SurfaceColor *= 1.0 + lichens * float3(0.043, 0.16, -0.094);
    float seam = sin(12.4 * p.y + 1.68 * sin(6.87 * p.x) + CragTint.r * 2.5) + 0.71 * sin(8.1 * p.x);
    float split = (1.0 - smoothstep(0.021, 0.18, abs(seam))) * nearDetail;
    float fringe = smoothstep(0.34, 0.91, lichens * 0.53 + 0.39 * cos(8.0 * p.y + 1.3 * seam) + 0.34 * CragTint.g);
    SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(0.80, 1.24, 0.66), fringe) * (1.0 - 0.40 * split);
    Slope = normalize(ScanBump + float3(CragBump.xy * 0.18 + CragBumpDetail.xy * 0.48 * nearDetail + float2(-0.10, 0.16) * split * sign(seam), 0.0));

    float patinaMix = saturate(0.20 * split + 0.35 * fringe + 0.25 * CragRough.r);
    float mistBand = 1.0 - smoothstep(3.0, 26.0, length(Field - float2(-111.0, -74.0)));
    float stain = smoothstep(0.24, 0.77, lichens * 0.51 + split * 0.21 + fringe * 0.42 + 0.16 * mistBand);
    SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(0.64, 1.06, 0.56), stain);

    float mossNoise = 0.5 + 0.28 * sin(Field.x * 2.9 + Field.y * 2.1) + 0.22 * cos(Field.y * 5.7 - Field.x * 3.4);
    float topMoss = smoothstep(0.54, 0.84, NormalWS.z + 0.14 * (mossNoise - 0.5)) * smoothstep(0.26, 0.72, mossNoise + 0.25 * mistBand + 0.18 * CragTint.g);
    float3 mossAlbedo = float3(0.048, 0.100, 0.029) * (0.72 + 0.56 * CragTint.g) * (1.0 - 0.18 * Moisture);
    SurfaceColor = lerp(SurfaceColor, mossAlbedo, topMoss * 0.78);
    Slope = normalize(lerp(Slope, normalize(CragBumpDetail * float3(1.22, 1.22, 1.0)), topMoss * 0.60));

    float dampStone = saturate(Moisture * 0.82 + patinaMix * 0.85 + 0.32 * mistBand);
    SurfaceColor *= lerp(float3(1.06, 1.03, 0.98), float3(0.50, 0.58, 0.58), dampStone * (1.0 - topMoss * 0.6));
    Gloss = lerp(clamp(ScanRough.r * 0.74, 0.18, 0.74), 0.125, dampStone);
    Gloss = lerp(Gloss, 0.88, topMoss * 0.84);
    AmbientOcc = saturate(1.0 - 0.38 * split);
}
// Kind 8: Crag / mossy rock boulders
else if (Attrib.x > 7.5)
{
    float rockTone = lerp(0.88, 1.12, randVal);
    float cover = saturate((Dye.g - Dye.b) * 3.0);
    float mistBand = 1.0 - smoothstep(4.0, 28.0, length(Field - float2(-111.0, -74.0)));
    float mossNoise = 0.5 + 0.28 * sin(Field.x * 3.1 - Field.y * 2.4) + 0.22 * cos(Field.y * 5.3 + Field.x * 4.1);
    float worldTopMoss = smoothstep(0.54, 0.84, NormalWS.z + 0.15 * (mossNoise - 0.5));
    float moss = saturate(smoothstep(0.23, 0.63, cover + CragTint.g * 0.62 - 0.18) + worldTopMoss * (0.48 + 0.35 * mistBand));
    SurfaceColor = CragTint * Dye * rockTone * lerp(float3(0.52, 0.62, 0.68), float3(0.42, 0.86, 0.28), moss);
    Slope = normalize(CragBump * float3(1.08, 1.08, 1.0) + float3(CragBumpDetail.xy * 0.52 * nearDetail, 0.0));
    Gloss = lerp(clamp(CragRough.r * 0.42, 0.14, 0.44), 0.86, moss);
    Gloss = lerp(Gloss, 0.13, mistBand * (1.0 - moss * 0.75) * 0.72);
}
// Kind 7: Bamboo culms with authentic raised internode rings
else if (Attrib.x > 6.5)
{
    float lines = sin(54.0 * p.x + 1.62 * sin(13.0 * p.y + p.x)) + 0.44 * cos(p.x * 113.0 + sin(12.0 * p.y));
    float fineSilica = sin(265.0 * p.x + 0.8 * sin(19.0 * p.y)) * nearDetail;
    float dust = frac(sin(dot(floor(p * 47.0), float2(19.12, 74.82))) * 4136.25);
    dust = lerp(dust, 0.5, smoothstep(0.005, 0.025, uvFoot));
    float fibre = sin(69.3 * p.x + 0.35 * sin(14.0 * p.y) + 0.51 * sin(9.4 * p.x));
    float scar = smoothstep(0.62, 0.91, fibre * 0.57 + dust * 0.54 + 0.14 * lines);
    float aged = smoothstep(0.35, 0.91, 0.45 + 0.20 * sin(6.72 * p.y + cos(3.24 * p.x)) + 0.31 * cos(4.44 * p.x + 7.0 * p.y) + 0.22 * (randVal - 0.5));

    float nodePhase = frac(p.y * 2.85 + 0.04 * sin(p.x * 6.0) + randVal * 0.7);
    float nodeCrease = exp(-950.0 * (nodePhase - 0.50) * (nodePhase - 0.50));
    float nodeRidgeTop = exp(-280.0 * (nodePhase - 0.545) * (nodePhase - 0.545));
    float nodeRidgeBot = exp(-280.0 * (nodePhase - 0.455) * (nodePhase - 0.455));
    float nodeWax = smoothstep(0.30, 0.44, nodePhase) * (1.0 - smoothstep(0.45, 0.48, nodePhase));

    SurfaceColor *= 0.98 + 0.058 * lines + 0.048 * fineSilica + 0.17 * dust + 0.085 * fibre;
    SurfaceColor *= lerp(float3(0.90, 1.08, 0.94), float3(1.26, 1.06, 0.76), aged);
    SurfaceColor = lerp(SurfaceColor, SurfaceColor * 0.70 + float3(0.039, 0.026, 0.006), scar);
    SurfaceColor = lerp(SurfaceColor, float3(0.085, 0.068, 0.034), nodeCrease * 0.85);
    SurfaceColor = lerp(SurfaceColor, SurfaceColor * 0.82 + float3(0.24, 0.25, 0.21), nodeWax * 0.42 * nearDetail);
    Slope = normalize(float3(lines * 0.068 + fineSilica * 0.045, dust * 0.024 + (nodeRidgeTop - nodeRidgeBot) * 0.44, 1.0));

    float proximity = 1.0 - smoothstep(0.013, 0.125, uvFoot);
    float grove = saturate(0.5 + 0.26 * sin(Field.x * 5.1 + Field.y * 8.1) + 0.23 * sin(Field.y * 3.3) + 0.24 * (randVal - 0.5));
    float abrasion = smoothstep(0.57, 1.20, lines * 0.43 + scar * 0.43 + 0.29 * cos(5.0 * p.y + 2.7 * p.x));
    float bloom = proximity * smoothstep(0.53, 0.96, aged * 0.37 + grove * 0.41 + 0.53 * dust);
    SurfaceColor = lerp(SurfaceColor, SurfaceColor * 0.78 + float3(0.049, 0.054, 0.031), bloom);
    SurfaceColor *= lerp(float3(0.85, 0.98, 1.03), float3(1.18, 1.04, 0.82), grove);
    SurfaceColor += float3(0.045, 0.030, 0.012) * proximity * abrasion;
    float rind = smoothstep(0.47, 0.86, aged * 0.44 + 0.36 * bloom + 0.48 * abs(lines));
    float ridge = proximity * smoothstep(0.46, 0.92, abs(cos(129.0 * p.x + 1.4 * sin(p.y * 6.83))));
    SurfaceColor *= 0.91 + 0.09 * rind + 0.081 * ridge;
    Slope = normalize(Slope + float3(0.052 * ridge, 0.046 * aged, 0.0));
    Gloss = clamp(0.32 + 0.08 * dust + 0.14 * bloom + 0.09 * abrasion - 0.06 * ridge + 0.24 * nodeWax + 0.20 * nodeCrease, 0.22, 0.76);
    AmbientOcc = saturate(1.0 - 0.48 * nodeCrease - 0.12 * scar);
}
// Kind 5: Knapped flint/basalt stone tools OR Vietnamese hand-forged carbon steel Dao Phay (Attrib.y > 0.5)
else if (Attrib.x > 4.5 && Attrib.x < 5.5)
{
    if (Attrib.y > 0.5)
    {
        float bevelLine = 0.63 + 0.036 * sin(p.x * 29.0 + 0.7) + 0.020 * cos(p.x * 61.0 - 1.1)
                        + 0.012 * sin(p.x * 113.0 + p.y * 19.0);
        float bladeZone = smoothstep(0.24, 0.30, p.x);
        float bevelMask = smoothstep(bevelLine - 0.024, bevelLine + 0.030, p.y) * bladeZone;
        float quenchHalo = exp(-420.0 * (p.y - bevelLine) * (p.y - bevelLine)) * bladeZone;

        float2 hmUV1 = p * float2(32.0, 20.0);
        float2 hmCell1 = frac(hmUV1) - 0.5;
        float hmSeed1 = frac(sin(dot(floor(hmUV1), float2(127.1, 311.7))) * 43758.5453);
        float2 hmOff1 = hmCell1 + 0.30 * float2(hmSeed1 - 0.5, frac(hmSeed1 * 7.31) - 0.5);
        float dimple1 = exp(-11.5 * dot(hmOff1, hmOff1));

        float2 hmUV2 = p * float2(68.0, 44.0) + float2(3.7, 1.9);
        float2 hmCell2 = frac(hmUV2) - 0.5;
        float hmSeed2 = frac(sin(dot(floor(hmUV2), float2(269.5, 183.3))) * 29481.23);
        float2 hmOff2 = hmCell2 + 0.28 * float2(hmSeed2 - 0.5, frac(hmSeed2 * 5.17) - 0.5);
        float dimple2 = exp(-14.0 * dot(hmOff2, hmOff2));

        float scaleVar = 0.5 + 0.28 * sin(p.x * 42.0 + 1.8 * cos(p.y * 27.0)) + 0.22 * cos(p.y * 55.0 - p.x * 17.0);
        float fineForgeGrain = sin(p.x * 210.0 + cos(p.y * 165.0)) * 0.5 + 0.5;
        float grind = 0.5 + 0.30 * sin(p.y * 320.0 + p.x * 86.0) + 0.20 * cos(p.y * 560.0 - p.x * 48.0);
        float useScratch = smoothstep(0.92, 0.99, sin(p.x * 145.0 - p.y * 290.0 + 4.0 * sin(p.x * 19.0)));
        float razorEdge = smoothstep(0.935, 1.0, p.y) * bladeZone;

        float3 forgedIron = float3(0.052, 0.048, 0.046) * (0.74 + 0.44 * scaleVar + 0.14 * fineForgeGrain) * (1.0 - 0.20 * dimple1 - 0.10 * dimple2);
        forgedIron += float3(0.026, 0.014, 0.006) * (1.0 - bladeZone) * (0.42 + 0.58 * scaleVar);
        forgedIron += float3(0.024, 0.030, 0.042) * quenchHalo;
        float3 groundSteel = float3(0.70, 0.74, 0.78) * (0.85 + 0.24 * grind) + float3(0.16, 0.17, 0.18) * razorEdge + float3(0.08, 0.08, 0.09) * useScratch;

        SurfaceColor = lerp(forgedIron, groundSteel, bevelMask);
        Metal = lerp(0.74, 0.96, bevelMask);
        float2 forgedNorm = hmOff1 * dimple1 * 1.25 + hmOff2 * dimple2 * 0.55 + float2(0.065 * sin(p.x * 94.0), 0.065 * cos(p.y * 82.0));
        float2 bevelNorm = float2(0.045 * (grind - 0.5) + 0.05 * useScratch, 0.082 * (grind - 0.5));
        Slope = normalize(float3(lerp(forgedNorm, bevelNorm, bevelMask), 1.0));
        float forgedRough = clamp(lerp(0.55, 0.30, Damp) + 0.11 * (scaleVar - 0.5) - 0.09 * dimple1 - 0.05 * dimple2, 0.22, 0.72);
        float bevelRough = clamp(lerp(0.17, 0.10, Damp) + 0.065 * (grind - 0.5) - 0.05 * razorEdge, 0.09, 0.28);
        Gloss = lerp(forgedRough, bevelRough, bevelMask);
        AmbientOcc = saturate(1.0 - 0.22 * dimple1 * (1.0 - bevelMask) - 0.12 * dimple2 * (1.0 - bevelMask));
    }
    else
    {
        float2 flakeUV = p * float2(11.5, 9.2);
        float2 fCell = floor(flakeUV);
        float2 fFrac = frac(flakeUV) - 0.5;
        float fSeed = frac(sin(dot(fCell, float2(127.1, 311.7))) * 43758.5453);
        float2 fDelta = fFrac + 0.32 * float2(fSeed - 0.5, frac(fSeed * 9.13) - 0.5);
        float fRad = length(fDelta);
        float percussionRipple = sin(fRad * 46.0 + fSeed * 12.0) * (1.0 - smoothstep(0.18, 0.56, fRad));
        float flakeSeam = smoothstep(0.36, 0.54, fRad);

        float chip = sin(7.4 * p.y + 1.9 * sin(4.3 * p.x)) + cos(6.3 * p.x + 1.4 * cos(4.5 * p.y));
        float facet = sin(16.0 * p.y - 9.0 * p.x + 1.3 * chip);
        float edge = 1.0 - smoothstep(0.015, 0.10, abs(chip));
        float bevel = 1.0 - smoothstep(0.02, 0.12, abs(facet));
        float grit = dot(CragTint, float3(0.30, 0.55, 0.15));

        SurfaceColor *= 0.54 + 0.18 * chip + 1.88 * grit + 0.28 * edge + 0.16 * bevel + 0.09 * percussionRipple;
        SurfaceColor *= 1.0 - 0.24 * flakeSeam;
        float quartz = smoothstep(0.46, 0.90, 0.42 * edge + 0.25 * bevel + grit * 1.85 + 0.18 * cos(29.0 * p.y + 73.0 * p.x));
        float chalkEdge = smoothstep(0.58, 0.92, edge + 0.45 * flakeSeam) * smoothstep(0.35, 0.85, fSeed);
        SurfaceColor *= float3(1.12, 1.08, 1.01) * (0.82 + 0.38 * quartz + 0.09 * chip);
        SurfaceColor += float3(0.095, 0.086, 0.074) * quartz + float3(0.085, 0.080, 0.072) * chalkEdge;
        Slope = normalize(float3(CragBump.xy * 0.48 + CragBumpDetail.xy * 0.36 * nearDetail
            + float2(0.24 * edge + 0.14 * bevel + 0.16 * fDelta.x * percussionRipple, 0.14 * chip + 0.16 * fDelta.y * percussionRipple), 1.0));
        Gloss = clamp(lerp(0.42, 0.16, Damp) - 0.14 * edge - 0.06 * bevel + 0.07 * chip + 0.18 * chalkEdge, 0.14, 0.68);
        AmbientOcc = saturate(1.0 - 0.30 * flakeSeam - 0.12 * (1.0 - quartz));
    }
}
// Kind 4: 3-ply twisted sisal/hemp rope lashing, frayed coconut husk & braided fiber wraps
else if (Attrib.x >= 3.5)
{
    float twist = p.x * 84.0 + p.y * 42.0 + 1.4 * sin(p.y * 18.0);
    float plyWave = sin(twist);
    float plyGroove = exp(-14.0 * abs(plyWave));
    float subFibril = sin(p.x * 290.0 - p.y * 145.0 + 2.4 * plyWave) * nearDetail;
    float fissure = frac(sin(dot(floor(p * 52.0), float2(13.85, 8.94))) * 1231.87);
    float braid = sin(108.0 * p.x + 3.6 * sin(30.0 * p.y)) * cos(84.0 * p.y + 1.45 * sin(13.0 * p.x));
    float fiber = 1.0 - smoothstep(0.0, 0.26, abs(braid));

    SurfaceColor *= (0.84 + 0.20 * fissure + 0.14 * plyWave + 0.09 * subFibril + 0.09 * braid) * (1.0 - 0.34 * plyGroove);
    SurfaceColor *= lerp(1.0, 0.80, Damp * 0.70);
    Slope = normalize(float3(0.22 * cos(twist) + 0.09 * subFibril + 0.08 * fiber, 0.18 * (fissure - 0.5) + 0.14 * plyWave, 1.0));
    Gloss = clamp(lerp(0.82, 0.42, Damp) + 0.08 * fiber - 0.06 * plyWave, 0.34, 0.94);
    AmbientOcc = saturate(1.0 - 0.44 * plyGroove - 0.18 * fiber);
}

// Rain wetness darkening and gloss on natural outdoor materials
if ((Attrib.x > 1.5 && Attrib.x < 2.5) || (Attrib.x > 6.5 && Attrib.x < 8.5))
{
    Gloss = lerp(Gloss, 0.19, Moisture * 0.84);
    SurfaceColor *= 1.0 - 0.23 * Moisture;
}

// Analytical Sea & Creek Waterline Wetness Mask on outdoor rocks (Kind 8/9) and low shoreline roots (Kind 2)
[branch] if (Attrib.x > 7.5 || (Attrib.x >= 1.5 && Attrib.x < 2.5))
{
    float wNoise = 0.5 + 0.28 * sin(wPosM.x * 1.4 + wPosM.y * 1.2) + 0.22 * cos(wPosM.y * 2.7 - wPosM.x * 2.1);
    float seaWet = 1.0 - smoothstep(0.10, 1.20 + 0.30 * wNoise, wPosM.z);
    float creekWet = 0.0;
    float cs = -wPosM.x;
    [branch] if (cs > 24.0 && cs < 136.0 && wPosM.y > -98.0 && wPosM.y < -44.0)
    {
        float e36 = smoothstep(36.0, 54.0, cs);
        float e101 = smoothstep(101.0, 116.0, cs);
        float b86 = exp(-pow((cs - 86.0) / 3.8, 2.0));
        float cAxis = -73.8 + 9.1 * (1.0 - e36) + 1.75 * sin((cs - 57.0) * 0.19)
                    + 0.55 * sin(0.28 * cs + 0.47) + 1.04 * b86 - 0.85 * e101;
        float cWidth = 2.08 + 0.32 * sin(0.32 * cs) + 0.19 * sin(0.67 * cs)
                     + 2.58 * exp(-pow((cs - 114.0) / 5.0, 2.0)) + 0.86 * exp(-pow((cs - 32.0) / 6.0, 2.0));
        float cBank = abs(wPosM.y - cAxis) - cWidth;
        if (cBank < 4.5)
        {
            float cLevel = 0.071 * (cs - 31.0) + 0.31 * smoothstep(59.0, 61.0, cs)
                         + 0.51 * smoothstep(78.0, 79.6, cs) + 0.56 * smoothstep(92.5, 94.0, cs)
                         + 0.83 * smoothstep(103.5, 105.0, cs) + 25.4 * smoothstep(118.0, 120.0, cs);
            float bankProx = 1.0 - smoothstep(0.6, 3.8, cBank);
            creekWet = bankProx * (1.0 - smoothstep(0.06, 0.72 + 0.24 * wNoise, wPosM.z - cLevel));
        }
    }
    float waterWet = saturate(max(seaWet, creekWet));
    SurfaceColor *= lerp(1.0, 0.42, waterWet);
    Gloss = lerp(Gloss, 0.115, waterWet * 0.92);
}

// RVT Ground Blending (Bamboo = 20 cm, Trunks/Windfalls = 34 cm, Rocks = 48 cm) - branch-guarded outside blend envelope!
float blendHeight = (Attrib.x > 7.5) ? 48.0 : ((Attrib.x > 6.5) ? 20.0 : ((Attrib.x >= 1.5 && Attrib.x < 2.5) ? 34.0 : 0.0));
[branch] if (blendHeight > 0.5)
{
    float heightAboveGround = WorldCM.z - RvtHeight;
    [branch] if (heightAboveGround >= -120.0 && heightAboveGround <= blendHeight * 4.0)
    {
        float rvtHasColor = step(0.002, dot(RvtColor, float3(1.0, 1.0, 1.0)));
        if (rvtHasColor > 0.5)
        {
            float worldNoise = 0.5 * sin(WorldCM.x * 0.047 + sin(WorldCM.y * 0.039)) + 0.5 * cos(WorldCM.y * 0.083 - WorldCM.x * 0.061);
            float noisyHeight = heightAboveGround + worldNoise * 10.0;
            float blendMask = pow(saturate(noisyHeight / blendHeight), 1.38);
            float rvtUse = 1.0 - blendMask;

            SurfaceColor = lerp(SurfaceColor, RvtColor * lerp(0.80, 0.98, blendMask), rvtUse * 0.90);
            Gloss = lerp(Gloss, clamp(RvtRough, 0.35, 0.92), rvtUse * 0.86);
            AmbientOcc *= lerp(0.52, 1.0, saturate(heightAboveGround / max(10.0, blendHeight * 0.80)));
        }
    }
}
