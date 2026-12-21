// N1+ Photogrammetry Dual-Scale Tropical Ground & Moisture Shader (Isolated Trial Copy: M_Coast16_N1)
// Strictly FP32-only (Metal SM6 Nanite safe). Zero Emissive, Dielectric (Metallic = 0).
//
// Key N1+ upgrades vs N1 baseline:
//   1. TRUE DUAL-SCALE 4K-EQUIVALENT MICRO-DETAIL (ZERO extra textures, ZERO extra VRAM!):
//        Reuses already-resident 2K `T_N1_SoilPath_*` and `T_N1_SoilLitter_*` at rotated 3.4x `GroundDetailUV`
//        (0.706 m repeat = 0.34 mm/texel at 0.5 m camera!) for Albedo, DirectX Normal, Height, AND Crevice AO!
//        - Geometric linear albedo fusion preserves exact calibrated luminance while making every quartz sand
//          grain, pebble socket, bamboo needle, twig splinter & clay crack razor-sharp at 0.5 m & 2 m!
//   2. ZERO "AIRBRUSH RIBBON" FOOTPATH EDGE:
//        Replaces soft linear vertex-fade with a 3-scale height-lerp (macro 10 m trail scallops + 2.4 m soil
//        clods + 0.70 m interlocking pebbles/litter needles!) plus realistic worn trail-center compaction and
//        rain-washed gravel/mulch shoulder drift!
//   3. ANTI-CRUSH FOREST SHADE CALIBRATION + SHARP PUDDLE GLINTS:
//        Forest humus stays richly legible with overlapping twigs/needles/moss even under dense bamboo canopy
//        shadows, while decoupled early-darkening vs late-gloss moisture curves create unmistakable glistening
//        shallow rain puddles (`Roughness = 0.11`) beside matte damp silt (`0.74`) and dry dusty clay (`0.88`).

float heightM = Attrib.x;
float upZ = saturate(Attrib.y);
float2 p = float2(Coord.x, Coord.y) * 2.4f;
float pxFoot = max(length(ddx(p)), length(ddy(p)));
float nearLand = 1.0f - smoothstep(0.009f, 0.110f, pxFoot);
float ultraNear = 1.0f - smoothstep(0.003f, 0.038f, pxFoot);
float farFade = smoothstep(0.065f, 0.36f, pxFoot);

float variation = sin(p.x * 0.81f + sin(p.y * 0.67f)) * 0.11f + sin(p.y * 2.14f + 0.5f * p.x) * 0.08f;
float forest = smoothstep(1.85f, 3.35f, heightM + variation + SandTint.g * 0.24f);
float highland = smoothstep(274.0f, 321.0f, -p.x);
float cliff = (1.0f - smoothstep(0.52f + 0.16f * highland, 0.84f + 0.10f * highland, upZ)) * forest;

// ============================================================================
// 1. Coastal Beach Sand & Wet Swash Band (preserved cleanly outside forest!)
// ============================================================================
float swashPulse = 0.13f * sin(PhaseSeconds * 0.82f + p.y * 0.42f + p.x * 0.18f)
                 + 0.07f * cos(PhaseSeconds * 0.51f - p.x * 0.36f);
float band = 0.52f + 0.18f * Gale + swashPulse + 0.08f * sin(0.89f * p.y - 0.57f * p.x);
float dampMargin = heightM + variation * 0.34f + 0.05f * (SandTint.r - 0.41f);
float beachWet = (1.0f - smoothstep(0.02f, band + 0.32f, dampMargin)) * (1.0f - forest);
float wetGlaze = (1.0f - smoothstep(-0.04f, band * 0.78f + 0.10f, dampMargin)) * (1.0f - forest);

float3 beachCol = SandTint * float3(1.32f, 1.22f, 1.02f) + float3(0.068f, 0.054f, 0.032f);
beachCol *= lerp(1.0f, 0.48f, beachWet);
float3 beachNorm = normalize(float3(SandBump.xy * 0.78f + SandBumpDetail.xy * 0.38f * nearLand, max(0.30f, SandBump.z)));
beachNorm = normalize(lerp(beachNorm, float3(0.0f, 0.0f, 1.0f), wetGlaze * 0.48f));
float beachRough = lerp(clamp(max(0.82f, SandRough.r), 0.78f, 0.94f), 0.14f, wetGlaze);

// ============================================================================
// 2. N1+ DUAL-SCALE THREE-SURFACE FOREST & TRAIL GROUND (Path / Litter / Damp)
// ============================================================================
float macroHollow = MoistControl.r;    // Low-freq multi-meter drainage hollows
float microPuddle = MoistControl.g;    // Decoupled finer puddle pocket breakup
float vergeBreakup = MoistControl.b;   // Multi-scale organic trail-edge lobes
float humusPatch = MoistControl.a;     // Macro forest detritus / moss tonal variation

// Dual-scale heights: combine 2.4 m macro structure with rotated 0.70 m micro pebble/needle relief!
float hPath   = lerp(PathMask.r,  0.56f * PathMask.r  + 0.44f * PathMaskDetail.r, 0.78f);
float hLitter = lerp(SoilRough.r, 0.54f * SoilRough.r + 0.46f * SoilMaskDetail.r, 0.78f);
float hDamp   = MudRough.r;

float rPathDry   = clamp(lerp(PathMask.b,  PathMaskDetail.b, 0.45f * nearLand + 0.15f), 0.44f, 0.94f);
float rLitterDry = clamp(lerp(SoilRough.b, SoilMaskDetail.b, 0.45f * nearLand + 0.15f), 0.52f, 0.96f);
float rDampBase  = clamp(MudRough.b, 0.22f, 0.86f);

float aoPath   = lerp(1.0f, PathMask.a  * lerp(1.0f, PathMaskDetail.a, 0.55f * nearLand + 0.18f), step(0.02f, PathMask.a));
float aoLitter = lerp(1.0f, SoilRough.a * lerp(1.0f, SoilMaskDetail.a, 0.55f * nearLand + 0.18f), step(0.02f, SoilRough.a));
float aoDamp   = (MudRough.a > 0.02f) ? MudRough.a : 1.0f;

// 3-Scale Height-Lerped Trail Verge (ELIMINATES smooth airbrushed trail edge at 8 m & 2 m!)
float hasTrailMask = step(0.01f, BankMask.g);
float rawPathWeight = lerp(
    smoothstep(0.46f, 0.74f, vergeBreakup * 0.78f + 0.22f * (1.0f - macroHollow)),
    saturate(BankMask.g * 1.16f - 0.06f + (vergeBreakup - 0.5f) * 0.46f),
    hasTrailMask
);
// Crisp dual-scale height-lerp: raised litter twigs/needles & gravel beds interlock naturally along the verge!
float pathVsLitter = saturate((rawPathWeight - 0.5f) * 4.5f + (hPath - hLitter) * 2.35f + 0.5f);

// Subtle walked-in trail structure: slightly drier worn center + gravel/detritus accumulation along shoulders
float trailCenter = hasTrailMask * smoothstep(0.62f, 0.96f, BankMask.g);
float trailShoulder = 4.0f * pathVsLitter * (1.0f - pathVsLitter);

// Damp Alluvial Hollow (C) concentrates in flat drainage pockets & creek shoulders (`BankMask.r`)
float flatBasin = smoothstep(0.84f, 0.992f, upZ);
float rawDamp = saturate(
    flatBasin * smoothstep(0.38f, 0.82f, macroHollow * 0.68f + microPuddle * 0.32f + Moisture * 0.32f) * (1.0f - trailCenter * 0.62f)
    + BankMask.r * 0.88f
);
float dampMix = saturate((rawDamp - 0.42f) * 3.0f + (0.56f - hDamp) * 1.10f + 0.28f) * smoothstep(0.10f, 0.40f, rawDamp);

// Energy-conserving geometric dual-scale Albedo fusion (0.34 mm micro-pebbles & needles at 0.5 m, zero tiling at 8 m!)
float dAlbedoW = saturate(0.24f + 0.36f * nearLand + 0.14f * ultraNear);
float3 pathColFull = pow(max(float3(0.001f, 0.001f, 0.001f), PathTint), 1.0f - dAlbedoW)
                   * pow(max(float3(0.001f, 0.001f, 0.001f), PathTintDetail), dAlbedoW);
float3 soilColFull = pow(max(float3(0.001f, 0.001f, 0.001f), SoilTint), 1.0f - dAlbedoW)
                   * pow(max(float3(0.001f, 0.001f, 0.001f), SoilTintDetail), dAlbedoW);

// Subtle dusty worn compaction highlight down the center of the dirt footpath + rich humus contrast at shoulder
pathColFull *= lerp(float3(1.0f, 1.0f, 1.0f), float3(1.09f, 1.06f, 1.01f), trailCenter * 0.45f);
pathColFull *= lerp(1.0f, 0.90f, trailShoulder * 0.42f);

float3 colAB = lerp(soilColFull, pathColFull, pathVsLitter);
float3 groundCol = lerp(colAB, MudTint, dampMix);

// Multi-meter organic macro earth breakup (breaks up 2.4 m tiling completely at 8 m!)
float macroTint = 0.5f + 0.28f * sin(p.x * 0.24f + p.y * 0.17f) + 0.22f * cos(p.y * 0.31f - p.x * 0.21f);
float macroWarm = saturate(macroTint * 0.62f + humusPatch * 0.38f);
groundCol *= lerp(float3(0.89f, 0.93f, 0.95f), float3(1.11f, 1.04f, 0.93f), macroWarm);

// Crisp Dual-Scale DirectX Tangent Normal Fusion (matches each layer to its OWN rotated micro-normal!)
float3 normAB = normalize(lerp(SoilBump, PathBump, pathVsLitter));
float3 groundNorm = normalize(lerp(normAB, MudBump, dampMix));
float3 detailBump = normalize(lerp(SoilLitterBumpDetail, SoilBumpDetail, pathVsLitter));
float detailNormW = (0.20f + 0.52f * nearLand + 0.24f * ultraNear) * (1.0f - dampMix * 0.58f);
groundNorm = normalize(float3(
    groundNorm.xy * (1.24f * ReliefScale) + detailBump.xy * (detailNormW * ReliefScale),
    max(0.22f, groundNorm.z)
));

// Dry base roughness & fused micro-cavity AO
float groundRoughDry = lerp(lerp(rLitterDry, rPathDry, pathVsLitter), rDampBase, dampMix);
float groundAO = saturate(lerp(lerp(aoLitter, aoPath, pathVsLitter), aoDamp, dampMix));

// ============================================================================
// 3. TWO DISTINCT NONLINEAR MOISTURE CURVES (Anti-Crush Shade + Crisp Puddles!)
// ============================================================================
float puddlePool = MudRough.g;
float localWet = saturate(
    macroHollow * (0.34f + 0.52f * Moisture)
    + microPuddle * 0.30f * (0.38f + 0.62f * Moisture)
    + dampMix * (0.34f + 0.36f * puddlePool)
    + BankMask.r * 0.74f
    - pathVsLitter * 0.28f * (1.0f - Moisture * 0.65f)
);
// Curve 1 — Porous Soil Albedo Darkening (calibrated so shaded forest humus stays richly legible!)
float wetAlbedoCurve = pow(saturate(localWet * 1.12f), 0.78f);
// Curve 2 — Saturated Surface Water Film Gloss (engages sharply where pores saturate!)
float wetGlossCurve = pow(saturate((localWet - 0.36f) / 0.64f), 1.55f);
// Crisp shallow puddle pockets catching real sky/canopy specular glints!
float puddleFilm = wetGlossCurve * flatBasin
                 * smoothstep(0.24f, 0.76f, puddlePool * 0.76f + microPuddle * 0.54f)
                 * (0.32f + 0.68f * dampMix);

groundCol *= lerp(1.0f, 0.58f, wetAlbedoCurve * 0.85f);
float groundRough = lerp(groundRoughDry, 0.24f, wetGlossCurve * 0.78f);
groundRough = lerp(groundRough, 0.11f, puddleFilm * 0.90f);
// Calm water surface tension flattens micro-normals inside shallow puddles while rims stay crisp!
groundNorm = normalize(lerp(groundNorm, float3(0.0f, 0.0f, 1.0f), puddleFilm * 0.82f));

// ============================================================================
// 4. Steep Forest Cliffs & Volcanic Strata (using 2K N1_Rock maps)
// ============================================================================
float rockCrev = RockRough.r;
float rockMossSlot = RockRough.g;
float cliffMoss = smoothstep(0.32f, 0.74f, upZ * 0.65f + rockMossSlot * 0.55f + macroHollow * 0.22f);
float3 cliffCol = RockTint * lerp(float3(0.88f, 0.90f, 0.94f), float3(1.06f, 1.02f, 0.94f), macroTint);
cliffCol = lerp(cliffCol, float3(0.055f, 0.114f, 0.034f) * (0.80f + 0.40f * rockMossSlot), cliffMoss * 0.76f);
cliffCol *= lerp(1.0f, 0.56f, Moisture * (1.0f - cliffMoss * 0.8f));
float3 cliffNorm = normalize(float3(RockBump.xy * 1.05f + RockBumpDetail.xy * 0.40f * nearLand, max(0.28f, RockBump.z)));
float cliffRough = lerp(clamp(RockRough.b, 0.44f, 0.88f), 0.88f, cliffMoss * 0.84f);
cliffRough = lerp(cliffRough, 0.18f, Moisture * (1.0f - cliffMoss * 0.8f) * 0.72f);

// ============================================================================
// 5. Final Terrain Assembly (Beach -> N1+ Dual-Scale Forest Ground -> Cliff) + Creek Bed
// ============================================================================
float3 SurfaceColor = lerp(lerp(beachCol, groundCol, forest), cliffCol, cliff);
float3 Slope = normalize(lerp(lerp(beachNorm, groundNorm, forest), cliffNorm, cliff));
float Gloss = lerp(lerp(beachRough, groundRough, forest), cliffRough, cliff);
float AmbientOcc = saturate(lerp(1.0f, lerp(groundAO, 1.0f - 0.34f * rockCrev, cliff), forest));

// Clear shallow creek water bed caustics (BankMask.b)
float creekFocus = abs(sin(13.5f * p.x + 1.66f * PhaseSeconds + sin(6.84f * p.y - 0.83f * PhaseSeconds))
                     + cos(12.1f * p.y + 1.28f * PhaseSeconds + sin(9.27f * p.x + 0.97f * PhaseSeconds)));
SurfaceColor = lerp(SurfaceColor, float3(0.032f, 0.088f, 0.064f) + RockTint * 0.12f, BankMask.b * 0.58f);
SurfaceColor *= 1.0f + 0.48f * (1.0f - smoothstep(0.0f, 0.22f, creekFocus)) * BankMask.b;

// Attenuate high-freq normal gently at far horizon only (keep 8 m crisp!)
Slope = normalize(lerp(Slope, float3(0.0f, 0.0f, 1.0f), farFade * 0.38f));
Gloss = clamp(Gloss, 0.11f, 0.95f);

// Calibrated dielectric specular: matte earth 0.38, mineral pebbles 0.45, glistening wet puddles 0.60
float pebbleSpec = PathMask.g * pathVsLitter * 0.07f;
float SpecOut = lerp(0.38f + pebbleSpec, 0.60f, saturate(wetGlaze + puddleFilm * 0.92f));
