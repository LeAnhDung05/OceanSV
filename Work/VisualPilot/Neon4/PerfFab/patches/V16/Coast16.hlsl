// Photorealistic Coastal Terrain, True World-Space Triplanar Cliffs, Ultra Micro-Detail Ground, Glossy Wet Sand & RVT Source (v20)
// Eliminates steep-slope UV stretching via 3-axis Triplanar cliff projection and breaks up flat trails with micro-debris & shaded humus.
float heightM = Attrib.x;
float2 p = Coord * 2.4;
float2 dpDx = ddx(p);
float2 dpDy = ddy(p);
float3 wPosM = WorldCM * 0.01;
float3 dWdx = ddx(wPosM);
float3 dWdy = ddy(wPosM);
float3 absN = max(abs(NormalWS), float3(0.001, 0.001, 0.001));
float3 triW = pow(absN, 4.0);
triW /= max(0.0001, triW.x + triW.y + triW.z);

float variation = sin(p.x * 0.81 + sin(p.y * 0.67)) * 0.11 + sin(p.y * 2.14 + 0.5 * p.x) * 0.08;
float shade = 0.91 + 0.040 * sin(p.y * 0.73 + p.x * 0.54) + 0.026 * cos(p.y * 1.81 - p.x * 0.75);
float forest = smoothstep(1.58, 3.38, heightM + variation + SandTint.g * 0.27);
float highland = smoothstep(274.0, 321.0, -p.x);
// Expose triplanar bedrock earlier on steep slopes (~36..52 deg) so soil never stretches vertically
float cliff = (1.0 - smoothstep(0.56 + 0.14 * highland, 0.86 + 0.06 * highland, Attrib.y)) * smoothstep(0.95, 2.55, heightM + variation);
float AmbientOcc = 1.0;

// Dynamic oscillating wet sand band around waterline (BaseColor * 0.42, Roughness 0.85 -> 0.11)
float swashPulse = 0.13 * sin(PhaseSeconds * 0.82 + p.y * 0.42 + p.x * 0.18)
                 + 0.07 * cos(PhaseSeconds * 0.51 - p.x * 0.36);
float band = 0.58 + 0.18 * Gale + swashPulse + 0.08 * sin(0.89 * p.y - 0.57 * p.x) + 0.09 * variation;
float dampMargin = heightM + variation * 0.36 + 0.055 * (SandTint.r - 0.41);
float wet = 1.0 - smoothstep(0.02, band + 0.36, dampMargin);
float wetGlaze = 1.0 - smoothstep(-0.04, band * 0.80 + 0.12, dampMargin);
float salt = smoothstep(0.26, 0.75, 0.58 * SandRough.r + 0.61 * SandTint.r + 0.22 * variation);
wet *= 0.90 + 0.10 * salt;

// Warm sunlit coral/quartz sand
float3 beach = SandTint * float3(1.34, 1.22, 1.01) + float3(0.068, 0.052, 0.032);
float reef = Region.x * (1.0 - smoothstep(-1.38, -0.21, heightM));
float3 shell = SandTint * float3(1.22, 1.27, 1.23) + float3(0.142, 0.121, 0.090);
beach = lerp(beach, shell, Region.x);
beach = lerp(beach, CoastalSand * float3(1.14, 1.09, 0.97), 0.32 + 0.16 * wet);

float2 fissure = p * float2(0.325, 0.266) + heightM * float2(0.039, -0.053);
float2 lagoon = p * 0.11 + float2(0.23 * sin(0.256 * p.y + 0.04 * p.x), 0.33 * cos(0.18 * p.x - 0.06 * p.y));
fissure = lerp(fissure, lagoon, reef);
float4 outcrop = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, fissure * 0.133, ddx(fissure) * 0.133, ddy(fissure) * 0.133);
float rockField = saturate(outcrop.r * 1.1 - 0.056 + 0.089 * (outcrop.b - 0.35));
float aggregate = smoothstep(0.31, 0.68, rockField + 0.16 * RockTint.g - 0.05);
beach = lerp(beach, RockTint * float3(0.34, 0.398, 0.42) + 0.036, Region.y * (0.62 + 0.36 * aggregate));
float3 coralBed = RockTint * float3(0.232, 0.294, 0.168) + float3(0.013, 0.015, 0.006);
beach = lerp(beach, coralBed, reef * aggregate);

float canopyDistance = smoothstep(0.046, 0.32, length(fwidth(p)));
shade = lerp(shade, 0.84 + 0.22 * rockField, canopyDistance);
float3 dune = lerp(float3(0.53, 0.41, 0.26), float3(0.64, 0.56, 0.45), Region.x);
beach = lerp(beach, dune * (0.78 + 0.38 * rockField), 0.76 * canopyDistance * (1.0 - Region.y) * (1.0 - reef));

// Rich dark tropical humus & leaf-mold understory (less uniform bright green in deep shade)
float3 floorTint = SoilTint * lerp(float3(0.46, 0.45, 0.26), float3(0.12, 0.26, 0.078), canopyDistance);
float edgeLight = saturate(rockField * 1.65 + 0.16 * sin(p.y * 0.48 - p.x * 0.22) - 0.36);
float3 duff = lerp(ForestHumus * float3(0.68, 0.66, 0.50), GrassBed * float3(0.52, 0.64, 0.38), edgeLight * 0.72);
floorTint = lerp(floorTint, duff, 0.56 + 0.22 * canopyDistance);
float runnels = smoothstep(0.24, 0.69, rockField + 0.12 * RockTint.g);

// Volcanic strata, Thac May wet seepage & World-Space Triplanar Cliff Mapping (zero UV stretch!)
float fallsNear = 1.0 - smoothstep(10.0, 44.0, length(p - float2(-115.0, -74.0)));
float moss = smoothstep(0.36, 0.70, rockField + 0.30 * Attrib.y - 0.0014 * heightM + 0.22 * fallsNear);
float luma = dot(RockTint, float3(0.23, 0.68, 0.09));

float relief = rockField - 0.49;
float joint = 0.0;
float ledge = 0.0;
float fineStrata = 0.0;
float fracture = 0.0;
float cliffWet = 0.0;
float3 stone = float3(0.0, 0.0, 0.0);
float3 triRockNormal = RockBump;
float triRockRough = RockRough.r;
float karst = highland * smoothstep(0.5, 1.2, heightM);

[branch] if (cliff > 0.0)
{
    // True Dual-Scale Domain-Warped 3-Axis World-Space Triplanar sampling (zero UV stretch AND zero tiling grid!)
    float3 warpOff = float3(
        sin(wPosM.y * 0.17 + wPosM.z * 0.13) * 1.45,
        cos(wPosM.x * 0.19 - wPosM.z * 0.11) * 1.45,
        sin(wPosM.x * 0.15 + wPosM.y * 0.21) * 1.15);
    float3 wp = wPosM + warpOff;

    // Macro scale (~16m geological formations using natural volcanic T_Rock_04_BC)
    float mScale = 0.062;
    float3 crX = Texture2DSampleGrad(CoastalRockObj, CoastalRockObjSampler, wp.yz * mScale, dWdx.yz * mScale, dWdy.yz * mScale).rgb;
    float3 crY = Texture2DSampleGrad(CoastalRockObj, CoastalRockObjSampler, wp.xz * mScale, dWdx.xz * mScale, dWdy.xz * mScale).rgb;
    float3 crZ = Texture2DSampleGrad(CoastalRockObj, CoastalRockObjSampler, wp.xy * mScale, dWdx.xy * mScale, dWdy.xy * mScale).rgb;
    float3 triCoastal = crX * triW.x + crY * triW.y + crZ * triW.z;

    // Medium rotated scale (~7.5m rotated 37 deg so horizontal bedding never forms a repeating brick grid)
    float triScale = 0.132;
    float2 uvX = float2(0.799 * wp.y - 0.602 * wp.z, 0.602 * wp.y + 0.799 * wp.z) * triScale;
    float2 uvY = float2(0.799 * wp.x - 0.602 * wp.z, 0.602 * wp.x + 0.799 * wp.z) * triScale;
    float2 uvZ = float2(0.799 * wp.x - 0.602 * wp.y, 0.602 * wp.x + 0.799 * wp.y) * triScale;

    float3 colX = Texture2DSampleGrad(RockDiffObj, RockDiffObjSampler, uvX, dWdx.yz * triScale, dWdy.yz * triScale).rgb;
    float3 colY = Texture2DSampleGrad(RockDiffObj, RockDiffObjSampler, uvY, dWdx.xz * triScale, dWdy.xz * triScale).rgb;
    float3 colZ = Texture2DSampleGrad(RockDiffObj, RockDiffObjSampler, uvZ, dWdx.xy * triScale, dWdy.xy * triScale).rgb;
    float3 triDiff = lerp(triCoastal, colX * triW.x + colY * triW.y + colZ * triW.z, 0.36);

    float rX = Texture2DSampleGrad(RockRoughObj, RockRoughObjSampler, uvX, dWdx.yz * triScale, dWdy.yz * triScale).r;
    float rY = Texture2DSampleGrad(RockRoughObj, RockRoughObjSampler, uvY, dWdx.xz * triScale, dWdy.xz * triScale).r;
    float rZ = Texture2DSampleGrad(RockRoughObj, RockRoughObjSampler, uvZ, dWdx.xy * triScale, dWdy.xy * triScale).r;
    triRockRough = rX * triW.x + rY * triW.y + rZ * triW.z;

    float3 nX = UnpackNormalMap(Texture2DSampleGrad(RockNormObj, RockNormObjSampler, uvX, dWdx.yz * triScale, dWdy.yz * triScale)).xyz;
    float3 nY = UnpackNormalMap(Texture2DSampleGrad(RockNormObj, RockNormObjSampler, uvY, dWdx.xz * triScale, dWdy.xz * triScale)).xyz;
    float3 nZ = UnpackNormalMap(Texture2DSampleGrad(RockNormObj, RockNormObjSampler, uvZ, dWdx.xy * triScale, dWdy.xy * triScale)).xyz;
    triRockNormal = normalize(nX * triW.x + nY * triW.y + nZ * triW.z);

    // Secondary high-frequency rotated triplanar rock normal for crisp close-up crags
    float detScale = 0.48;
    float3 dnX = UnpackNormalMap(Texture2DSampleGrad(RockNormObj, RockNormObjSampler, wp.yz * detScale + float2(0.37, 0.19), dWdx.yz * detScale, dWdy.yz * detScale)).xyz;
    float3 dnY = UnpackNormalMap(Texture2DSampleGrad(RockNormObj, RockNormObjSampler, wp.xz * detScale + float2(0.19, 0.43), dWdx.xz * detScale, dWdy.xz * detScale)).xyz;
    float3 dnZ = UnpackNormalMap(Texture2DSampleGrad(RockNormObj, RockNormObjSampler, wp.xy * detScale + float2(0.41, 0.29), dWdx.xy * detScale, dWdy.xy * detScale)).xyz;
    float3 triDetailN = normalize(dnX * triW.x + dnY * triW.y + dnZ * triW.z);
    triRockNormal = normalize(float3(triRockNormal.xy * 1.10 + triDetailN.xy * 0.52 * (1.0 - 0.65 * canopyDistance), triRockNormal.z));

    float triLuma = dot(triDiff, float3(0.23, 0.68, 0.09));
    float splitNoise = (outcrop.b - 0.45) * 0.36 + (triCoastal.g - 0.32) * 0.34 + 0.15 * sin(heightM * 0.68 + 0.42 * p.y + rockField);
    joint = splitNoise + wPosM.x * 0.28 + wPosM.y * 0.14 + heightM * 0.08 + relief * 0.65;
    float fiss = abs(frac(joint + 0.18 * sin(0.45 * p.y + relief)) - 0.5);
    float cleft = 1.0 - smoothstep(0.008, 0.052 + 0.021 * canopyDistance, fiss);
    float strataBand = heightM * 0.38 - 0.028 * p.y + 0.062 * p.x + 0.34 * relief;
    float bedding = 1.10 * splitNoise + heightM * 0.21 - 0.036 * p.y + 0.078 * p.x + 0.38 * relief;
    ledge = 1.0 - smoothstep(0.010, 0.058, abs(frac(bedding + 0.15 * sin(0.39 * p.y)) - 0.5));
    fineStrata = 1.0 - smoothstep(0.02, 0.12, abs(frac(strataBand) - 0.5));
    fracture = max(cleft, ledge * 0.84) * smoothstep(0.21, 0.62, rockField + 0.258 * Region.y);

    float worldShelfMoss = smoothstep(0.44, 0.79, Attrib.y + 0.32 * ledge + 0.16 * fallsNear) * smoothstep(0.26, 0.72, rockField + 0.28 * fallsNear);
    moss = saturate(moss * 0.74 + fracture * 0.28 * smoothstep(0.22, 0.65, Attrib.y) + worldShelfMoss * 0.58);

    float fluting = abs(frac(wPosM.x * 0.18 - wPosM.y * 0.31 + heightM * 0.024 + outcrop.r * 0.52) - 0.5);
    float longCrack = (1.0 - smoothstep(0.008, 0.048, fluting)) * karst;
    fracture = max(fracture, longCrack * (0.58 + 0.38 * runnels));
    moss = saturate(moss + karst * (0.38 * ledge + 0.15 * runnels));
    float faultMask = smoothstep(0.16, 0.65, outcrop.g * 0.59 + triCoastal.r * 0.66 + splitNoise);
    fracture *= (0.24 + 0.62 * faultMask) * (1.0 - 0.45 * canopyDistance);
    fineStrata *= faultMask;
    ledge *= faultMask;
    AmbientOcc *= 1.0 - 0.34 * cliff * fracture;

    // Include shoreline wave splash wetness on lower coastal cliffs
    float seaCliffWet = (1.0 - smoothstep(0.15, 1.55 + 0.35 * rockField, heightM)) * (1.0 - moss * 0.8);
    float seepStreak = smoothstep(0.32, 0.78, outcrop.r + 0.24 * sin(p.y * 1.4 + p.x * 0.9)) * saturate(fallsNear * 1.15 + BankMask.r * 0.95 + Moisture * 0.6);
    cliffWet = cliff * saturate(seepStreak * (1.0 - moss * 0.75) + seaCliffWet * 0.92);

    stone = lerp(triDiff * 0.48, triLuma * float3(0.34, 0.39, 0.44), 0.46 + 0.34 * Region.y);
    stone = lerp(stone, triCoastal * float3(0.74, 0.76, 0.78), 0.52);
    stone *= 1.0 - 0.11 * fineStrata;
    stone = lerp(stone, triLuma * float3(0.068, 0.155, 0.046), moss);
    stone *= 0.56 + 0.66 * runnels;
    stone *= lerp(float3(0.76, 0.87, 0.90), float3(1.22, 1.08, 0.90), smoothstep(0.29, 0.69, rockField + 0.084 * sin(0.25 * heightM)));
    stone *= 1.0 - (0.48 - 0.18 * canopyDistance) * fracture;
    stone *= lerp(1.0, 0.46, cliffWet);
    stone *= lerp(float3(1.0, 1.0, 1.0), float3(0.76, 0.88, 0.94), karst);
}

beach = lerp(beach, luma * float3(0.23, 0.28, 0.32) * (0.49 + 0.86 * runnels), Region.y * 0.89);
float pocket = smoothstep(0.42, 0.76, rockField + 0.18 * sin(0.092 * p.x - 0.27 * p.y));
float strand = (1.0 - smoothstep(1.43, 2.74, heightM)) * (1.0 - reef);
float stones = strand * smoothstep(0.36, 0.76, rockField + Region.y * 0.22 + 0.23 * RockTint.r);
float wrack = strand * (1.0 - smoothstep(0.011, 0.196, abs(heightM - 0.64 - 0.26 * relief))) * pocket;
beach = lerp(beach, dune * 0.72, Region.y * (1.0 - pocket) * 0.66);
beach = lerp(beach, RockTint * float3(0.467, 0.46, 0.396), stones * (0.74 - 0.45 * canopyDistance));
beach = lerp(beach, float3(0.068, 0.062, 0.021) * (0.61 + 0.62 * rockField), wrack * (0.93 - 0.32 * canopyDistance));
forest = max(forest, Region.y * smoothstep(1.08, 2.46, heightM));

float duneTurf = smoothstep(0.95, 2.20, heightM + variation) * (1.0 - forest) * (1.0 - cliff) * (1.0 - Region.y) * smoothstep(0.30, 0.74, rockField + 0.14 * sin(p.x * 0.65 - p.y * 0.52));
beach = lerp(beach, lerp(dune * 0.78, GrassBed * float3(0.56, 0.64, 0.38), 0.48), duneTurf * 0.42);
floorTint *= lerp(float3(1.0, 1.0, 1.0), float3(0.84, 0.94, 0.76), highland);
float3 dry = lerp(lerp(beach, floorTint, forest), stone, cliff);
float flood = saturate(BankMask.r * (0.94 + 0.15 * RockTint.g));
float gravel = smoothstep(0.03, 0.91, BankMask.g + 0.18 * (SoilTint.g - 0.3));
dry = lerp(dry, RockTint * float3(0.32, 0.35, 0.28) + SoilTint * 0.052, gravel);
wet = max(wet, flood);

// Deep canopy shade shifts interior ground toward damp humus & leaf litter
float canopy = 0.44 + 0.26 * sin(0.43 * p.x + 0.2 * heightM) + 0.26 * cos(0.49 * p.y + 0.23 * p.x);
float deepShade = forest * smoothstep(0.48, 0.88, canopy) * (1.0 - cliff) * (1.0 - BankMask.b);
dry = lerp(dry, dry * float3(0.70, 0.64, 0.52), deepShade * 0.52);
dry *= 1.0 - 0.22 * forest * canopy * (1.0 - cliff);

float3 SurfaceColor = dry * shade * lerp(1.0, 0.42, wet);

// Underwater sand caustics (ocean & clear creek) - branch-guarded when dry
[branch] if (heightM < 0.0)
{
    float caustics = abs(sin(8.7 * p.x + 1.82 * PhaseSeconds + sin(5.1 * p.y - PhaseSeconds)) +
                         cos(10.3 * p.y + PhaseSeconds + sin(6.27 * p.x)));
    SurfaceColor *= 1.0 + (0.38 + 0.74 * reef) * (1.0 - smoothstep(0.0, 0.18, caustics)) * saturate(-heightM * 2.0) * exp(min(0.0, heightM * 0.42));
}

[branch] if (BankMask.b > 0.0)
{
    float focus = abs(sin(13.5 * p.x + 1.66 * PhaseSeconds + sin(6.84 * p.y - 0.83 * PhaseSeconds)) +
                      cos(12.1 * p.y + 1.28 * PhaseSeconds + sin(9.27 * p.x + 0.97 * PhaseSeconds)));
    SurfaceColor = lerp(SurfaceColor, float3(0.026, 0.074, 0.056) * (0.56 + 0.90 * rockField) + RockTint * 0.125, BankMask.b * 0.65);
    SurfaceColor *= 1.0 + 0.54 * (1.0 - smoothstep(0.0, 0.23, focus)) * BankMask.b;
}

// Normals with dual-scale 2K detail normal fusion, triplanar rock relief & wet smoothing
float pxFoot = max(length(dpDx), length(dpDy));
float nearLand = 1.0 - smoothstep(0.011, 0.105, pxFoot);
float ultraNear = 1.0 - smoothstep(0.004, 0.042, pxFoot);

float3 rockN = lerp(RockBump, triRockNormal, saturate(cliff * 1.4));
float3 Slope = normalize(lerp(lerp(SandBump, SoilBump, forest), rockN, max(cliff, gravel)) * float3(0.80, 0.80, 1.0));
Slope = normalize(lerp(Slope, RockBump, stones * 0.65));
// Dual-scale 2K high-frequency normal detail injection (3.4x rotated scans -> crisp sub-cm micro-relief!)
float3 DetailNormal = lerp(lerp(SandBumpDetail, SoilBumpDetail, forest), RockBumpDetail, max(cliff * 0.35, gravel * 0.85));
Slope = normalize(float3(Slope.xy + DetailNormal.xy * (0.56 * nearLand + 0.26 * ultraNear), Slope.z));
Slope = normalize(Slope + float3(cliff * (fracture * sign(frac(joint) - 0.5) * 0.22 + fineStrata * 0.11), 0.11 * cliff * ledge, 0.0));
Slope = normalize(lerp(Slope, float3(0.0, 0.0, 1.0), 0.64 * canopyDistance * (1.0 - forest) * (1.0 - reef)));
Slope = normalize(lerp(Slope, float3(0.0, 0.0, 1.0), wetGlaze * (1.0 - forest) * (1.0 - stones) * 0.44));

float rockR = lerp(RockRough.r, triRockRough, saturate(cliff * 1.4));
float dryRough = clamp(lerp(lerp(max(0.82, SandRough.r), SoilRough.r, forest), rockR, max(cliff, gravel)), 0.44, 0.94);
float Gloss = lerp(dryRough, 0.18, wet);
Gloss = lerp(Gloss, 0.11, wetGlaze * (1.0 - forest) * (1.0 - stones));
Gloss = lerp(Gloss, 0.13, cliffWet * 0.92);
Gloss = lerp(Gloss, 0.86, cliff * moss * 0.85);

// Damp forest earth, puddles & micro-pebbles
float spots = sin(0.87 * p.x + 0.62 * sin(1.7 * p.y)) + cos(0.84 * p.y + sin(1.2 * p.x));
float mud = forest * (1.0 - 0.74 * Region.y) * saturate((0.36 + 0.24 * spots + 0.54 * gravel + 0.18 * Moisture + 0.16 * deepShade) * (1.0 - cliff));
mud *= 1.0 - 0.82 * canopyDistance;
float low = smoothstep(0.83, 0.998, Attrib.y) * (1.0 - smoothstep(0.16, 0.52, MudRough.r + 0.091 * spots));
float pool = Moisture * low * mud;
Gloss = lerp(Gloss, 0.77, stones * 0.46 + cliff * fracture * 0.22 * (1.0 - cliffWet));
mud *= 1.0 - BankMask.b * 0.91;
SurfaceColor = lerp(SurfaceColor, MudTint * float3(0.68, 0.61, 0.55), mud);
SurfaceColor *= lerp(1.0, 0.68, Moisture);
Slope = normalize(lerp(Slope, MudBump, mud) * float3(1.0 - pool, 1.0 - pool, 1.0));
Gloss = lerp(lerp(Gloss, MudRough.r, mud), 0.15, Moisture * 0.74) * (1.0 - pool * 0.61);

float understory = forest * (1.0 - cliff) * (1.0 - canopyDistance) * (1.0 - BankMask.b);
float clay = smoothstep(0.27, 0.68, rockField + 0.09 * spots + 0.11 * SoilTint.b);
float loam = dot(SoilTint, float3(0.28, 0.57, 0.15));
float chips = smoothstep(0.30, 0.56, loam + 0.36 * RockTint.g) * understory;
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(1.22, 0.98, 0.84), clay * understory);
SurfaceColor = lerp(SurfaceColor, RockTint * float3(0.54, 0.38, 0.22), chips * 0.60);
float pockets = smoothstep(0.25, 0.54, rockField + 0.17 * relief) * gravel;
SurfaceColor *= 1.0 - 0.20 * pockets + 0.044 * understory;
Slope = normalize(lerp(Slope, RockBump, 0.35 * chips) * float3(ReliefScale, ReliefScale, 1.0));

// Multi-size tactile pebbles, gravel & contact AO pockets - breaks up flat dirt trails & forest paths!
float micro = 1.0 - smoothstep(0.007, 0.048, pxFoot);
[branch] if (micro > 0.0)
{
    float2 strata = float2(0.849 * p.x + 0.528 * p.y, -0.528 * p.x + 0.849 * p.y) * 11.4;
    strata += 0.19 * float2(sin(6.0 * p.x + spots), cos(5.0 * p.y + relief));
    float2 patch = floor(strata);
    float3 h3 = frac(float3(patch.xyx) * float3(0.1031, 0.103, 0.0973));
    h3 += dot(h3, h3.yzx + 33.33);
    float3 fleck = frac((h3.xxy + h3.yzz) * h3.zyx);
    float2 delta = (frac(strata) - 0.5 + 0.37 * (fleck.xy - 0.5)) * float2(1.0, 1.17 + 0.61 * fleck.z);
    float radius = length(delta) / (0.095 + 0.195 * fleck.z);
    float field = micro * saturate(gravel + 0.72 * understory + 0.74 * stones) * smoothstep(0.18, 0.68, fleck.x + 0.36 * rockField);
    float pebble = field * (1.0 - smoothstep(0.56, 1.04, radius));
    float contact = field * (1.0 - smoothstep(0.72, 1.36, radius));
    SurfaceColor *= 1.0 - 0.42 * contact;
    AmbientOcc *= 1.0 - 0.38 * contact;
    float3 mineral = lerp(float3(0.055, 0.044, 0.030), float3(0.255, 0.205, 0.142), fleck.y) * (0.94 - 0.42 * wet);
    SurfaceColor = lerp(SurfaceColor, mineral * (1.0 - 0.32 * radius), pebble);
    Slope = normalize(Slope + float3(pebble * delta * 3.45, 0.0));
    Gloss = lerp(Gloss, 0.60 - 0.42 * wet, pebble);
}

float growth = understory * smoothstep(0.32, 0.64, 0.29 * spots + 0.65 * SoilTint.g + 0.39 * RockTint.g - 0.28 * clay) * (1.0 - 0.55 * deepShade);
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(0.68, 1.12, 0.58), growth);

float crevice = cliff * nearLand * smoothstep(0.29, 0.74, rockR + 0.16 * spots);
float oxide = understory * nearLand * smoothstep(0.29, 0.91, 0.63 * rockField + 0.48 * loam + 0.18 * spots);
float bankSand = nearLand * (1.0 - forest) * (1.0 - cliff);
float quartzGlint = 0.0;
float fineGrain = 0.0;
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(0.61, 0.654, 0.59), crevice);
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(1.22, 1.01, 0.84), oxide);

// Crisp wind-rippled beach sand grains & sub-cm quartz pinpoints - skipped on 100% of upland forest!
[branch] if (bankSand > 0.0)
{
    fineGrain = dot(SandBump.xy, float2(0.73, -0.68));
    SurfaceColor *= 1.0 + bankSand * (0.34 * fineGrain + 0.045 - 0.16 * wet);

    float2 sandUV = p * 165.0;
    float2 sandCell = floor(sandUV);
    float2 sandFrac = frac(sandUV) - 0.5;
    float sandSpark = frac(sin(dot(sandCell, float2(127.1, 311.7))) * 43758.5453);
    float2 sandJitter = sandFrac + 0.34 * float2(frac(sandSpark * 13.7) - 0.5, frac(sandSpark * 29.3) - 0.5);
    float sparkDot = 1.0 - smoothstep(0.04, 0.22, length(sandJitter));
    quartzGlint = ultraNear * bankSand * (1.0 - wet * 0.65) * (1.0 - stones) * smoothstep(0.86, 0.99, sandSpark) * sparkDot;
    float windRipple = sin(p.x * 16.5 + p.y * 6.2 + 1.4 * sin(p.y * 2.4)) * bankSand * (1.0 - wet * 0.82) * (1.0 - stones);
    SurfaceColor += float3(0.16, 0.14, 0.10) * quartzGlint;
    Slope = normalize(Slope + float3(0.085 * windRipple, 0.032 * windRipple, 0.0));
    Gloss = lerp(Gloss, 0.18, quartzGlint * 0.60);

    float wetLine = bankSand * wet * (1.0 - stones) * smoothstep(-0.33, 0.04, heightM);
    Gloss = lerp(Gloss, 0.11 + 0.08 * SandRough.r, wetLine * (0.58 + 0.42 * wetGlaze));
    SurfaceColor += float3(0.024, 0.020, 0.012) * bankSand * (1.0 - wet * 0.55) * (1.0 - stones);
}

Slope = normalize(float3(Slope.xy * (1.0 + 0.26 * nearLand + 0.28 * oxide) + rockN.xy * 0.34 * crevice, Slope.z));

[branch] if (bankSand > 0.0)
{
    float ribbon = heightM - 0.46 - 0.51 * relief - 0.155 * spots - 0.19 * variation;
    float seam = (1.0 - smoothstep(0.027, 0.238, abs(ribbon))) * bankSand;
    float grit = smoothstep(0.18, 0.54, fineGrain + 0.31 * SandRough.r);
    float shellChips = seam * grit * (1.0 - stones);
    SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(0.68, 0.55, 0.46), seam * (1.0 - grit));
    SurfaceColor += shellChips * float3(0.24, 0.20, 0.14);
    float warmShelf = (1.0 - Region.y) * bankSand * (1.0 - gravel);
    SurfaceColor += float3(0.055, 0.034, 0.015) * warmShelf * (0.36 + 0.64 * salt);
    Gloss = lerp(Gloss, 0.40, shellChips);
    Slope = normalize(float3(Slope.xy * (1.0 + shellChips * 0.68), Slope.z));
}

SurfaceColor *= 1.0 - 0.18 * cliff * outcrop.g * (1.0 - canopyDistance);

float shelterMoss = 0.0;
float nearForestNoCliff = forest * (1.0 - cliff) * nearLand;
[branch] if (bankSand > 0.0 || nearForestNoCliff > 0.0)
{
    float4 fines = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, p * 0.68, dpDx * 0.68, dpDy * 0.68);
    float pebbles = bankSand * smoothstep(0.41, 0.75, fines.b + 0.28 * fines.a) * smoothstep(0.36, 0.68, outcrop.r + 0.23 * fines.r);
    float glazeEdge = (1.0 - smoothstep(0.043, 0.141, abs(dampMargin - 0.202 - 0.21 * relief))) * bankSand;
    SurfaceColor *= 1.0 - pebbles * 0.30 - glazeEdge * 0.12;
    SurfaceColor += float3(0.16, 0.126, 0.081) * pebbles * fines.g;
    Gloss = lerp(Gloss, 0.11, glazeEdge * 0.65);

    float humidFloor = nearForestNoCliff * smoothstep(0.30, 0.68, outcrop.r + 0.19 * fines.r);
    shelterMoss = smoothstep(0.26, 0.75, fines.r + 0.16 * fines.b + 0.16 * Moisture);
    SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), lerp(float3(1.12, 0.89, 0.70), float3(0.62, 0.84, 0.54), shelterMoss), humidFloor);
    Slope = normalize(Slope + float3(fines.ba - float2(0.33, 0.5), 0.0) * (0.22 * pebbles + 0.20 * humidFloor));
}

// Ultra-sharp close-up forest floor: soil clods, fallen dry leaves, moss tufts, twigs & embedded rootlets
float closeForest = nearForestNoCliff * (1.0 - BankMask.b);
float2 rotMicro = float2(0.809 * p.x - 0.588 * p.y, 0.588 * p.x + 0.809 * p.y);
float2 dRotDx = float2(0.809 * dpDx.x - 0.588 * dpDx.y, 0.588 * dpDx.x + 0.809 * dpDx.y);
float2 dRotDy = float2(0.809 * dpDy.x - 0.588 * dpDy.y, 0.588 * dpDy.x + 0.809 * dpDy.y);
[branch] if (closeForest > 0.0)
{
    float4 microSoilA = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, p * 3.6, dpDx * 3.6, dpDy * 3.6);
    float4 microSoilB = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, rotMicro * 8.4, dRotDx * 8.4, dRotDy * 8.4);
    float humusGrain = microSoilA.r * 0.52 + microSoilB.g * 0.48;
    float microCrevice = smoothstep(0.14, 0.58, humusGrain);
    float mossTuft = smoothstep(0.48, 0.80, microSoilA.g + 0.38 * microSoilB.r) * (0.48 + 0.52 * shelterMoss);
    float fallenLeaf = smoothstep(0.56, 0.86, microSoilB.a + 0.28 * microSoilA.b + 0.14 * deepShade);
    float rootWave = abs(sin(p.x * 5.8 + 1.6 * sin(p.y * 3.4) + 0.7 * microSoilA.r) + cos(p.y * 6.4 - 1.4 * cos(p.x * 2.9)));
    float rootlet = ultraNear * closeForest * (1.0 - smoothstep(0.02, 0.12, rootWave)) * smoothstep(0.30, 0.70, microSoilA.b + 0.26 * rockField);

    SurfaceColor *= lerp(1.0, 0.62 + 0.64 * microCrevice, closeForest * 0.88);
    SurfaceColor = lerp(SurfaceColor, float3(0.044, 0.108, 0.029) * (0.68 + 0.64 * microSoilB.g), closeForest * mossTuft * 0.62);
    SurfaceColor = lerp(SurfaceColor, float3(0.195, 0.122, 0.056) * (0.68 + 0.60 * microSoilA.r), closeForest * fallenLeaf * 0.64);
    SurfaceColor = lerp(SurfaceColor, float3(0.145, 0.095, 0.050) * (0.72 + 0.48 * microSoilB.r), rootlet * 0.78);
    float2 microGrad = float2(microSoilB.r - microSoilA.r, microSoilB.g - microSoilA.b) * 1.68;
    Slope = normalize(Slope + float3(microGrad * closeForest * 0.72 + float2(rootlet * 0.34, -rootlet * 0.26), 0.0));
    Gloss = lerp(Gloss, clamp(0.88 - 0.34 * microCrevice - 0.26 * Moisture, 0.28, 0.94), closeForest * 0.62);
    Gloss = lerp(Gloss, 0.90, closeForest * mossTuft * 0.58);
    AmbientOcc = saturate(AmbientOcc * lerp(1.0, 0.56 + 0.44 * microCrevice, closeForest * 0.78) * (1.0 - 0.30 * rootlet));
}

// Specular boost on glossy wet sand, wet creek banks and wet waterfall cliffs for rich sky reflections
float SpecOut = lerp(0.42, 0.66, saturate(wetGlaze * (1.0 - forest) + cliffWet + flood * 0.75 + quartzGlint * 0.5));
