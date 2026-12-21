// Photorealistic Tropical Ocean Shader (Spec Ch.6 & Ch.7 Stage 2)
// Eliminates foreground hexagonal/grid tiling via mismatched multi-scale normal layers (12m & 1.8m)
// + CameraDepthFade distance blend, lacy DepthFade (15-25 cm) surf foam & clean PBR reflections.
float2 p = TileOrigin + Coord;
float footprint = max(length(ddx(p)), length(ddy(p)));
float viewDistM = SurfaceZ * 0.01;
float distFade = smoothstep(14.0, 135.0, viewDistM);
float2 gradX = ddx(p), gradY = ddy(p);

float farWater = saturate(Offshore.r);
float optDepthCm = max(0.0, BottomZ - SurfaceZ);
float measured = clamp(optDepthCm * 0.01 * max(0.055, abs(Gaze.z)), 0.0, 18.0);
float signedDepth = Attrib.x + (measured - 15.0) * farWater;
float localBeach = (1.0 - farWater) * (1.0 - smoothstep(0.09, 0.55, abs(signedDepth))) * (1.0 - Immersed);
signedDepth = lerp(signedDepth, min(signedDepth, measured), 0.90 * localBeach);
float d = max(0.0, signedDepth);

float2 biome = float2(1.0 - smoothstep(108.0, 146.0, length(p - float2(260.0, 140.0))),
                      1.0 - smoothstep(91.0, 124.0, length(p - float2(200.0, -415.0))));
float2 breeze = float2(WindX, WindY);
float2 crossBreeze = float2(-breeze.y, breeze.x);
float2 drift = float2(0.48, 0.11) * PhaseSeconds + breeze * (0.12 + 0.25 * Gale) * sin(PhaseSeconds * 0.85);
float2 warp = float2(sin(dot(p, float2(0.73, -0.41)) + 0.72 * PhaseSeconds),
                     cos(dot(p, float2(0.29, 0.89)) - 0.84 * PhaseSeconds));

// --- Multi-Scale Non-Repeating Normal Synthesis (Scales 12.0 m and 1.8 m + Distance Blend) ---
// Zero-DC-bias spatial finite differences on SurfAtlas across non-harmonic rotated scales -> zero hex tiling & level horizon.
float2 uvMacroA = (p + 0.65 * warp - PhaseSeconds * (0.55 * breeze + 0.18 * crossBreeze)) * (1.0 / 12.0);
float2 rotP1 = float2(0.7986 * p.x - 0.6018 * p.y, 0.6018 * p.x + 0.7986 * p.y); // 37 deg rotation
float2 uvMacroB = (rotP1 - 0.50 * warp.yx + PhaseSeconds * float2(0.38, -0.29)) * (1.0 / 17.3);

float4 sMacroA  = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMacroA, gradX / 12.0, gradY / 12.0);
float4 sMacroAX = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMacroA + float2(0.032, 0.0), gradX / 12.0, gradY / 12.0);
float4 sMacroAY = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMacroA + float2(0.0, 0.032), gradX / 12.0, gradY / 12.0);
float2 nMacroA = float2(sMacroAX.r - sMacroA.r, sMacroAY.r - sMacroA.r);

float4 sMacroB  = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMacroB, gradX / 17.3, gradY / 17.3);
float4 sMacroBX = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMacroB + float2(0.032, 0.0), gradX / 17.3, gradY / 17.3);
float4 sMacroBY = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMacroB + float2(0.0, 0.032), gradX / 17.3, gradY / 17.3);
float2 nMacroB = float2(sMacroBX.r - sMacroB.r, sMacroBY.r - sMacroB.r);
nMacroB = float2(0.7986 * nMacroB.x + 0.6018 * nMacroB.y, -0.6018 * nMacroB.x + 0.7986 * nMacroB.y);
float macroFade = 1.0 - smoothstep(0.65, 3.6, footprint);
float2 slopes = (nMacroA * 0.58 + nMacroB * 0.42) * (0.42 + 0.52 * Gale) * macroFade;

// Layer 2: Organic detailed wind chop (~1.8 m and ~2.73 m rotated 53 deg -> smooth liquid foreground)
float2 uvMedA = (p + 0.18 * warp - PhaseSeconds * (0.88 * breeze - 0.24 * crossBreeze)) * (1.0 / 1.8);
float2 rotP2 = float2(0.6018 * p.x + 0.7986 * p.y, -0.7986 * p.x + 0.6018 * p.y); // -53 deg rotation
float2 uvMedB = (rotP2 + 0.15 * warp.yx + PhaseSeconds * float2(-0.52, 0.41)) * (1.0 / 2.73);

float4 sMedA  = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMedA, gradX / 1.8, gradY / 1.8);
float4 sMedAX = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMedA + float2(0.045, 0.0), gradX / 1.8, gradY / 1.8);
float4 sMedAY = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMedA + float2(0.0, 0.045), gradX / 1.8, gradY / 1.8);
float2 nMedA = float2(sMedAX.r - sMedA.r, sMedAY.r - sMedA.r);

float4 sMedB  = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMedB, gradX / 2.73, gradY / 2.73);
float4 sMedBX = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMedB + float2(0.045, 0.0), gradX / 2.73, gradY / 2.73);
float4 sMedBY = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvMedB + float2(0.0, 0.045), gradX / 2.73, gradY / 2.73);
float2 nMedB = float2(sMedBX.r - sMedB.r, sMedBY.r - sMedB.r);
nMedB = float2(0.6018 * nMedB.x - 0.7986 * nMedB.y, 0.7986 * nMedB.x + 0.6018 * nMedB.y);
float medFade = (1.0 - smoothstep(0.08, 0.55, footprint)) * (1.0 - 0.74 * distFade);
slopes += (nMedA * 0.55 + nMedB * 0.45) * (0.36 + 0.48 * Gale) * medFade * (1.0 - 0.22 * biome.x + 0.12 * biome.y);

// Layer 3: Subtle organic Gerstner directional swells (3 non-harmonic irrational bearings, no grid)
float2 q = p + warp * 0.28;
float2 dir0 = normalize(float2(0.92, 0.39));
float2 dir1 = normalize(float2(-0.37, 0.93));
float2 dir2 = normalize(float2(0.58, -0.81));
float ph0 = dot(q, dir0) * 1.45 - 3.65 * PhaseSeconds;
float ph1 = dot(q, dir1) * 2.38 - 4.82 * PhaseSeconds + 1.9;
float ph2 = dot(q, dir2) * 3.71 - 6.05 * PhaseSeconds + 3.7;
float gFade = (1.0 - smoothstep(0.18, 1.35, footprint)) * (1.0 - 0.55 * distFade);
float gAmp = (0.030 + 0.052 * Gale) * gFade;
slopes += (dir0 * cos(ph0) * 0.55 + dir1 * cos(ph1) * 0.38 + dir2 * cos(ph2) * 0.26) * gAmp;

// Layer 4: Fine near-camera capillary shimmer (zero-DC-bias rotated SurfAtlas, fades before aliasing)
float capFade = (1.0 - smoothstep(0.012, 0.085, footprint)) * (1.0 - smoothstep(8.0, 42.0, viewDistM));
float2 uvCap = (rotP1 * 0.5 + p * 0.5 - PhaseSeconds * (1.35 * breeze + 0.45 * crossBreeze)) * (1.0 / 0.52);
float4 sCap  = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvCap, gradX / 0.52, gradY / 0.52);
float4 sCapX = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvCap + float2(0.06, 0.0), gradX / 0.52, gradY / 0.52);
float4 sCapY = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, uvCap + float2(0.0, 0.06), gradX / 0.52, gradY / 0.52);
slopes += float2(sCapX.a - sCap.a, sCapY.a - sCap.a) * (0.14 + 0.20 * Gale) * capFade;

// Far offshore broad ocean swell modulation (breaks up flat distant ocean)
if (farWater > 0.0)
{
    float2 driftP = p - 0.30 * PhaseSeconds * float2(0.34, 0.19);
    float2 ref = float2(2.4 * sin(dot(driftP, float2(0.091, -0.19))) + 1.5 * cos(dot(driftP, float2(0.24, 0.07))),
                        2.2 * sin(dot(driftP, float2(0.16, 0.11))) + 1.8 * cos(dot(driftP, float2(0.05, -0.31))));
    float2 offUV = p + farWater * (ref + 0.25 * warp);
    float4 ph = offUV.x * float4(0.49, -0.27, 1.18, 0.19) + offUV.y * float4(0.29, 0.74, -0.76, 0.085)
              + PhaseSeconds * float4(-2.25, 2.65, -3.75, -1.42) + float4(0.0, 1.75, 3.50, 5.24);
    float4 sc = float4(0.085, 0.048, 0.022, 0.055) * (0.55 + 0.95 * Gale);
    sc *= 1.0 - smoothstep(0.65, 3.2, footprint * float4(0.55, 0.80, 1.45, 0.22));
    float4 gr = cos(ph) * sc;
    float2 swell = float2(dot(gr, float4(0.49, -0.27, 1.18, 0.19)), dot(gr, float4(0.29, 0.74, -0.76, 0.085)));
    slopes += swell * farWater * (1.0 - smoothstep(0.75, 3.8, footprint));
}

float crossSea = sin(dot(p, float2(0.131, 0.157)) - 0.36 * PhaseSeconds + 0.35 * warp.y);
float lane = 0.5 + 0.5 * sin(0.38 * dot(p, crossBreeze) + 0.82 * crossSea + 0.42 * warp.x);
slopes *= ChopScale * (0.84 + 0.24 * lane + 0.08 * Gale);

float3 facet = normalize(float3(-Field - slopes, 1.0));
float incidence = saturate(abs(dot(Gaze, facet)));
float grazing = pow(1.0 - incidence, 4.8);

// --- Soft Lacy Shoreline Surf Foam (Spec Ch.6: DepthFade 15-25 cm * Noise) ---
float2 bottomSlope = float2(ddx(signedDepth), ddy(signedDepth)) / max(0.004, footprint);
float steepBank = smoothstep(0.12, 0.72, length(bottomSlope));
float2 bank = p + float2(1.34 * sin(0.32 * p.y + 0.17 * p.x), 1.12 * cos(0.22 * p.x - 0.14 * p.y));
float comb = smoothstep(0.155, 0.39, length(Field)) * smoothstep(0.09, 0.35, d);
float capMask = saturate(smoothstep(0.34, 0.86, Attrib.y) * saturate(0.50 + 0.48 * warp.x) * Gale * FoamScale);

float foam = capMask, foamField = 0.48, spume = 0.44, rim = 0.0, closeWash = 0.0, windows = 0.0;
float roughEdge = 0.0, filament = 0.0, returnFilm = 0.0, brokenWash = 0.0;
[branch] if (d < 3.8 || optDepthCm < 65.0)
{
    float shelter = 0.52 + 0.23 * sin(dot(bank, float2(0.22, 0.45)) + 0.46 * PhaseSeconds)
                  + 0.18 * cos(dot(bank, float2(0.68, -0.13)) - 0.212 * PhaseSeconds);
    float exposure = smoothstep(0.11, 0.74, shelter + 0.18 * steepBank + 0.085 * Gale);
    float2 front = p + 0.19 * warp + 0.11 * Field.yx - 0.41 * drift;
    float4 blanket = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, front * 0.137, gradX * 0.137, gradY * 0.137);
    float2 eddy = p + 0.05 * warp.yx + 0.11 * drift + 0.067 * blanket.rg;
    float4 streaks = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, eddy.yx * 0.389, gradX.yx * 0.389, gradY.yx * 0.389);
    float4 pores = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, (eddy + 0.027 * streaks.rb) * 1.37, gradX * 1.37, gradY * 1.37);

    foamField = blanket.r * 0.61 + streaks.r * 0.39;
    roughEdge = foamField - 0.49;
    filament = streaks.a - 0.5;
    closeWash = 1.0 - smoothstep(0.012, 0.085, footprint);
    windows = smoothstep(0.28, 0.86, streaks.b + 0.18 * blanket.b + 0.24 * roughEdge);
    rim = saturate(0.78 * streaks.g + 0.44 * pores.g + 0.22 * blanket.g);
    spume = smoothstep(0.24, 0.79, foamField + 0.13 * filament + 0.24 * rim - 0.14 * pores.b);

    // DepthFade 15-25 cm optical contact band multiplied by lacy bubble texture
    float depthFadeBand = (1.0 - smoothstep(14.0, 26.0, optDepthCm + 6.0 * roughEdge)) * (1.0 - farWater);
    float lacyContact = depthFadeBand * smoothstep(0.24, 0.76, spume + 0.32 * rim - 0.35 * windows);

    float shore = d + 0.19 * roughEdge + 0.043 * warp.x + 0.032 * filament;
    float leading = 1.0 - smoothstep(0.014, 0.10, abs(shore - 0.08));
    float ebb = 1.0 - smoothstep(0.016, 0.15, abs(shore - 0.28 - 0.11 * blanket.b - 0.045 * warp.y));
    float breaker = smoothstep(0.22, 0.67, Attrib.y + 0.84 * roughEdge) * smoothstep(0.09, 0.37, d) * (1.0 - smoothstep(0.74, 1.55, d));
    float steep = comb * (0.25 + 0.75 * Gale) * (1.0 - smoothstep(0.59, 1.85, d));
    float wash = 1.0 - smoothstep(0.12, 0.58, shore);
    float thin = wash * (0.12 + 0.76 * leading + 0.32 * spume) + 0.40 * ebb * (0.19 + 0.81 * rim);
    float arc = max(breaker, steep) * (0.43 + 0.72 * spume);
    float lace = saturate(0.42 + spume + 0.38 * rim - 0.64 * windows - 0.34 * pores.b + 0.18 * filament);
    float reefFoam = biome.x * smoothstep(0.32, 0.93, d) * (1.0 - smoothstep(1.07, 2.76, d)) * comb;
    float frontFoam = (max(max(thin, arc), lacyContact * 0.92) + 0.42 * reefFoam) * (0.24 + 0.76 * exposure) * (0.91 - 0.35 * biome.x);
    frontFoam *= lerp(0.72 + 0.56 * roughEdge, lace, closeWash);
    frontFoam += 0.28 * rim * closeWash * wash * (0.28 + 0.72 * spume);

    returnFilm = (1.0 - smoothstep(0.04, 0.36, d)) * (1.0 - farWater);
    brokenWash = smoothstep(0.26, 0.66, foamField + 0.09 * filament + 0.16 * rim);
    foam = lerp(saturate(max(frontFoam * FoamScale, capMask)), capMask, smoothstep(2.8, 3.8, d));
}

// --- Beer-Lambert Optical Water Absorption & Backlit Subsurface Glow ---
float travel = d * lerp(1.75, 1.02, incidence);
float sheet = smoothstep(0.06, 0.48, d + 0.05 * warp.y);
float3 absorb = exp(-float3(1.16, 0.40, 0.27) * travel * (1.0 - 0.36 * biome.x + 0.37 * biome.y));
float3 shallow = float3(0.008, 0.175, 0.158);
float3 seaBlue = float3(0.0014, 0.0135, 0.032);
float sandbar = 0.51 + 0.31 * sin(0.12 * bank.x - 0.22 * bank.y + sin(0.41 * bank.y)) + 0.18 * cos(0.49 * bank.x + 0.087 * bank.y);
shallow *= 0.80 + 0.30 * sandbar;
shallow = lerp(shallow, float3(0.006, 0.295, 0.238), biome.x);
shallow = lerp(shallow, float3(0.005, 0.098, 0.105), biome.y);
float shallows = 1.0 - smoothstep(1.1, 6.5, d);
float reefShadow = biome.x * shallows * (1.0 - smoothstep(0.14, 0.52, sandbar));
float3 SurfaceColor = lerp(seaBlue, shallow, absorb);
SurfaceColor *= 1.0 - 0.38 * reefShadow;

float backlit = smoothstep(0.19, 0.54, length(Field + 0.5 * slopes)) * exp(-d * 0.45);
float3 sunDirection = float3(SunNorth, SunEast, SunHeight);
float scatterAngle = saturate(dot(-Gaze, sunDirection));
float transmittance = Beam * (0.20 + 1.25 * pow(scatterAngle, 3.0));
float thinLip = comb * (0.58 + 0.42 * warp.x) * (1.0 - smoothstep(1.1, 4.6, d));
SurfaceColor += float3(0.008, 0.095, 0.082) * (backlit + thinLip * 0.78) * (1.0 - foam) * (0.45 + transmittance);
SurfaceColor *= 1.0 - 0.10 * windows * closeWash;
SurfaceColor *= 1.0 + (0.06 * crossSea + 0.035 * warp.x) * (1.0 - farWater);

float illuminated = smoothstep(0.018, 0.25, dot(-Field, sunDirection.xy));
float lightPath = illuminated * (1.0 - foam) * thinLip * (0.31 + 0.69 * scatterAngle);
SurfaceColor += float3(0.008, 0.20, 0.15) * Beam * lightPath;
SurfaceColor += float3(0.003, 0.024, 0.019) * shallows * sandbar;

float facing = dot(Field + slopes, breeze);
float scattering = (1.0 - 0.76 * farWater * smoothstep(0.14, 0.95, footprint)) * smoothstep(0.026, 0.39, facing) * (0.46 + 0.54 * saturate(d));
SurfaceColor += float3(0.003, 0.028, 0.024) * scattering;
SurfaceColor *= 1.0 - 0.28 * smoothstep(0.01, 0.34, -facing);
SurfaceColor = lerp(SurfaceColor, SurfaceColor * float3(0.68, 0.59, 0.66) + float3(0.011, 0.019, 0.024), Rainfall);

float silt = returnFilm * (1.0 - biome.x) * (0.39 + 0.61 * brokenWash);
SurfaceColor = lerp(SurfaceColor, float3(0.18, 0.18, 0.11), 0.36 * silt * (1.0 - foam));
SurfaceColor += grazing * float3(0.022, 0.052, 0.078);

float skyward = saturate(0.5 + 0.5 * dot(facet, sunDirection));
float3 frothTint = lerp(float3(0.36, 0.50, 0.56), float3(0.84, 0.88, 0.85), skyward);
float plume = smoothstep(0.09, 0.51, d) * exp(-0.8 * d) * saturate(foamField * 1.7 - 0.26);
SurfaceColor += float3(0.009, 0.078, 0.064) * plume * (0.4 + Beam * illuminated);
SurfaceColor = lerp(SurfaceColor, frothTint * (0.42 + 0.76 * foamField + 0.22 * spume + 0.15 * rim * closeWash), foam);

// Raindrop impact rings
if (Rainfall > 0.00001)
{
    float2 rainUV = p * 2.8 + warp * 0.84;
    float key = frac(sin(dot(floor(rainUV), float2(12.83, 77.51))) * 3244.19);
    float age = frac(2.81 * PhaseSeconds + key);
    float2 rp = frac(rainUV) - 0.5 + 0.21 * float2(key - 0.5, frac(key * 9.71) - 0.5);
    slopes += rp * Rainfall * (1.0 - age) * exp2(-218.0 * pow(abs(length(rp) - 0.46 * age), 2.0));
}

float3 Slope = normalize(float3(-slopes * (1.0 - 0.55 * foam), 1.0));

// Smooth, natural sun-glitter sheen (no harsh pixelated white speckles)
float sparkle = saturate(dot(reflect(-Gaze, facet), sunDirection));
float sunGlint = Beam * (0.20 * pow(sparkle, 88.0) + 0.42 * pow(sparkle, 360.0)) * (1.0 - foam) * (1.0 - smoothstep(0.15, 1.4, footprint));
float3 glintColor = lerp(float3(1.0, 0.68, 0.36), float3(1.0, 0.94, 0.80), saturate(SunHeight * 2.2));
SurfaceColor += glintColor * sunGlint;

// Glossy liquid water surface for crisp Lumen/Sky reflections, matte aerated foam
float Gloss = lerp(0.055 + 0.055 * Gale + 0.065 * saturate(footprint * 0.9 + distFade * 0.4), 0.48 + 0.12 * rim * closeWash, foam);

// Seamless feather-soft shoreline opacity fade (eliminates straight water-edge seam)
float transparency = biome.x * (1.0 - smoothstep(1.42, 4.1, d));
float Alpha = saturate(0.11 + 0.18 * sheet + 0.72 * (1.0 - exp(-0.62 * travel)) + 0.46 * grazing + 0.84 * foam - 0.17 * transparency - 0.05 * sheet * shallows * (1.0 - foam));
Alpha = max(Alpha, 0.04 * sheet);
float scallopedEdge = signedDepth + 0.052 * roughEdge + 0.010 * filament * returnFilm;
Alpha *= smoothstep(-0.008, 0.095, scallopedEdge);
// Smooth optical DepthFade feather right at the wet sand boundary
Alpha *= lerp(1.0, smoothstep(0.0, 14.0, optDepthCm) * (0.58 + 0.42 * brokenWash), localBeach);
Alpha *= step(0.0, FaceSign * (1.0 - 2.0 * Immersed));
