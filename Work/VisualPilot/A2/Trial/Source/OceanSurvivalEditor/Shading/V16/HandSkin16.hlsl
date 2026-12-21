// Ultra-Detail First-Person Human Hand, Keratin Fingernails & Full-Grain Leather Wrist Strap Shader (v18)
// MSM_SubsurfaceProfile + SSP_HumanSkin with dedicated PBR separation for leather cuff, stitched thread,
// left-hand brass/turquoise talisman, glossy fingernails, rhomboid skin micro-lines, knuckle folds & water droplets.
float2 p = Coord;
float pxFoot = max(length(ddx(p)), length(ddy(p)));
float microVis = 1.0 - smoothstep(0.0022, 0.015, pxFoot);
float macroVis = 1.0 - smoothstep(0.0045, 0.028, pxFoot);

float3 SurfaceColor = Dye;
float3 Slope = float3(0.0, 0.0, 1.0);
float Gloss = 0.50;
float Metal = 0.0;
float AmbientOcc = 1.0;
float SubsurfaceOpacity = 0.86;

// 1. Left-hand wrist charm (Attrib.x < 0.5: brushed brass ring or polished sea-turquoise cabochon)
if (Attrib.x < 0.5)
{
    float isGem = step(Dye.r, Dye.b);
    float microPolish = sin(p.x * 140.0 + p.y * 90.0) * 0.5 + 0.5;
    SurfaceColor = lerp(Dye * (0.94 + 0.16 * microPolish), Dye * (0.90 + 0.22 * microPolish), isGem);
    Metal = lerp(0.86, 0.0, isGem);
    Gloss = lerp(0.28 + 0.08 * microPolish, 0.16, isGem);
    Slope = normalize(float3(0.04 * (microPolish - 0.5), 0.04 * cos(p.y * 110.0), 1.0));
    SubsurfaceOpacity = 0.0;
}
// 2. Full-grain weathered leather wrist wrap & contrasting hemp thread stitching (Attrib.x > 3.5)
else if (Attrib.x > 3.5)
{
    // Pale stitch thread has much higher green/blue luminance than dark oiled saddle leather
    float isThread = smoothstep(0.24, 0.42, Dye.g);
    // Pebbled full-grain leather cell pattern (Voronoi-style organic dimples + wear creases)
    float2 cellUV = p * float2(46.0, 38.0);
    float2 cIdx = floor(cellUV);
    float2 cFrac = frac(cellUV) - 0.5;
    float cSeed = frac(sin(dot(cIdx, float2(127.1, 311.7))) * 43758.5453);
    float2 cOff = cFrac + 0.30 * float2(cSeed - 0.5, frac(cSeed * 7.13) - 0.5);
    float pebble = 1.0 - smoothstep(0.18, 0.52, length(cOff));
    float crease = 1.0 - smoothstep(0.0, 0.14, abs(sin(p.x * 22.0 + 1.8 * sin(p.y * 9.0))));
    float wear = smoothstep(0.35, 0.85, 0.5 + 0.32 * sin(p.x * 14.0 - p.y * 8.0) + 0.22 * cos(p.y * 21.0));

    float3 leatherCol = Dye * (0.86 + 0.16 * pebble + 0.12 * wear) * (1.0 - 0.24 * crease) * lerp(1.0, 0.76, Damp);
    float3 threadCol = Dye * (0.88 + 0.22 * sin(p.x * 180.0 + p.y * 120.0)) * lerp(1.0, 0.82, Damp);
    SurfaceColor = lerp(leatherCol, threadCol, isThread);

    float2 leatherNorm = (-cOff * pebble * 0.95 + float2(0.14 * crease, 0.06 * sin(p.y * 65.0)) + FabricBump.xy * 0.28) * macroVis;
    float2 threadNorm = (FabricBump.xy * 0.72 + float2(0.18 * sin(p.x * 220.0), 0.14 * cos(p.y * 190.0))) * macroVis;
    Slope = normalize(float3(lerp(leatherNorm, threadNorm, isThread), 1.0));
    Gloss = lerp(lerp(0.54 - 0.10 * wear + 0.08 * crease, 0.28, Damp), lerp(0.86, 0.52, Damp), isThread);
    AmbientOcc = saturate(1.0 - 0.26 * (1.0 - pebble) * (1.0 - isThread) - 0.28 * crease * (1.0 - isThread));
    SubsurfaceOpacity = 0.0;
}
// 3. Human hand epidermis & keratin fingernails (Attrib.x in 0.5..3.5)
else
{
    // Detect baked fingernail patches cleanly via UV domain [0..1] x [-1..1] + pale ivory-pink tint (Dye.b > 0.19)
    float inNailUV = step(-0.02, p.x) * step(p.x, 1.02) * step(abs(p.y), 1.02);
    float isNail = smoothstep(0.182, 0.218, Dye.b) * inNailUV;

    // --- Fingernail keratin shading ---
    float lunula = (1.0 - smoothstep(0.06, 0.28, p.x + 0.12 * p.y * p.y)) * smoothstep(0.0, 0.05, p.x);
    float freeTip = smoothstep(0.79, 0.93, p.x + 0.05 * p.y * p.y);
    float cuticleAO = 1.0 - smoothstep(0.0, 0.11, p.x);
    float nailRidge = sin(p.y * 74.0 + 1.4 * sin(p.x * 12.0)) * microVis;
    float3 nailCol = Dye * float3(1.02, 0.93, 0.89);
    nailCol = lerp(nailCol, nailCol * 1.12 + float3(0.06, 0.05, 0.045), lunula * 0.55);
    nailCol = lerp(nailCol, float3(0.80, 0.72, 0.62), freeTip * 0.68);
    nailCol *= 1.0 - 0.18 * cuticleAO;
    float3 nailNorm = normalize(float3(0.014 * nailRidge, 0.032 * nailRidge, 1.0));
    float nailRough = clamp(lerp(0.17, 0.09, Damp) + 0.04 * freeTip, 0.08, 0.26);

    // --- Human skin epidermis shading ---
    float broadTone = sin(p.x * 11.5 + 1.8 * cos(p.y * 9.2)) * cos(p.y * 7.8 - 1.3 * sin(p.x * 14.0));
    float capillaries = 0.5 + 0.5 * sin(22.0 * p.y + 6.5 * p.x + 1.4 * broadTone);
    // Multi-scale rhomboid skin micro-lines (crossed dermal grid visible up close without dotty artifacts)
    float rhombA = sin((p.x * 195.0 + p.y * 148.0) + 1.5 * sin(p.y * 38.0));
    float rhombB = sin((p.x * 162.0 - p.y * 204.0) + 1.3 * cos(p.x * 42.0));
    float skinMesh = (rhombA * 0.55 + rhombB * 0.45) * microVis;
    // Joint & knuckle crease folds (parallel primary & secondary wrinkles)
    float creaseA = 1.0 - smoothstep(0.0, 0.15, abs(sin(p.x * 28.0 + 0.65 * sin(p.y * 8.0))));
    float creaseB = 1.0 - smoothstep(0.0, 0.11, abs(sin(p.x * 56.0 + 1.1 * sin(p.y * 11.0))));
    float skinLines = saturate(creaseA * 0.78 + creaseB * 0.38);

    // Filtered micro skin pores (natural 0.22-0.32 normal relief)
    float2 dermis = p * float2(64.0, 74.0);
    float2 dcell = floor(dermis);
    float2 duv = frac(dermis) - 0.5;
    float2 jitter = frac(sin(float2(dot(dcell, float2(47.1, 41.7)), dot(dcell, float2(37.3, 89.2)))) * 361.67);
    duv += 0.44 * (jitter - 0.5);
    float pore = microVis * (1.0 - smoothstep(0.05, 0.28, length(duv)));

    // Subtle tropical sun freckles / organic skin flecks on forearm & back of hand
    float2 freckCell = floor(p * 26.0);
    float freckSeed = frac(sin(dot(freckCell, float2(91.7, 211.3))) * 19412.7);
    float freckDot = macroVis * smoothstep(0.88, 0.98, freckSeed) * (1.0 - smoothstep(0.08, 0.34, length(frac(p * 26.0) - 0.5)));

    float3 skinCol = Dye * float3(1.04, 0.915, 0.825);
    skinCol *= 0.96 + 0.048 * broadTone;
    skinCol *= 1.0 + float3(0.056, 0.010, -0.014) * (capillaries - 0.5) * macroVis;
    skinCol *= 1.0 - 0.036 * skinLines * macroVis - 0.022 * pore - 0.018 * abs(skinMesh);
    skinCol = lerp(skinCol, skinCol * float3(0.82, 0.74, 0.66), freckDot * 0.38);
    skinCol *= SkinLight * lerp(1.0, 0.86, Damp);

    // Dynamic survival DirtAmount settling naturally into knuckle creases & palm grain
    float dirtNoise = 0.5 + 0.30 * sin(p.x * 19.0 - p.y * 14.0 + 2.1 * broadTone) + 0.20 * cos(p.y * 37.0 + p.x * 23.0);
    float grime = saturate(DirtAmount) * (1.0 - 0.55 * Damp) * smoothstep(0.30, 0.82, dirtNoise + 0.36 * skinLines);
    float3 earthGrime = float3(0.145, 0.105, 0.072);
    skinCol = lerp(skinCol, skinCol * 0.60 + earthGrime * 0.46, grime * 0.58);

    // Glistening micro-water / sweat droplets when wet (swimming, waterfall mist, or rain)
    float wetFactor = saturate(Damp + Moisture * 0.45);
    float2 dropUV = p * float2(18.0, 22.0);
    float2 dropFrac = frac(dropUV) - 0.5;
    float dropSeed = frac(sin(dot(floor(dropUV), float2(37.1, 83.7))) * 8473.1);
    float waterBead = microVis * smoothstep(0.25, 0.85, wetFactor) * smoothstep(0.80, 0.94, dropSeed)
                    * (1.0 - smoothstep(0.04, 0.24, length(dropFrac)));

    float2 normalXY = float2(0.026 * skinMesh + 0.042 * skinLines, 0.020 * rhombB * microVis + 0.018 * broadTone) * macroVis
                    + 0.078 * pore * duv
                    + dropFrac * waterBead * 1.45;
    float3 skinNorm = normalize(float3(normalXY * 0.90, 1.0));
    float skinRough = lerp(0.49 + 0.038 * broadTone + 0.032 * skinLines - 0.02 * skinMesh, 0.18, wetFactor);
    skinRough = lerp(skinRough, 0.80, grime * 0.65);
    skinRough = lerp(skinRough, 0.08, waterBead * 0.85);
    float skinAO = saturate(1.0 - 0.22 * skinLines * macroVis - 0.08 * pore);

    SurfaceColor = lerp(skinCol, nailCol, isNail);
    Slope = normalize(lerp(skinNorm, nailNorm, isNail));
    Gloss = lerp(skinRough, nailRough, isNail);
    AmbientOcc = lerp(skinAO, 1.0 - 0.28 * cuticleAO, isNail);
    SubsurfaceOpacity = lerp(lerp(0.86, 0.40, grime), 0.24, isNail);
}
