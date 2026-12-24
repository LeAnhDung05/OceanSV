// Photorealistic Close-Up Tropical Bark Material for Fab Hardwood Trunks (EuropeanBeech, etc.) (v20)
// Injects deep multi-scale bark fissures, detail normal relief, lichen/moss climbing & RVT root soil blending.
float2 wXY = WorldCM.xy * 0.01;
float uvFoot = length(fwidth(Coord));
float nearDetail = 1.0 - smoothstep(0.003, 0.055, uvFoot);
float ultraClose = 1.0 - smoothstep(0.001, 0.018, uvFoot);
float worldHash = frac(sin(dot(floor(wXY * 0.8), float2(127.1, 311.7))) * 43758.5453);
float randVal = (InstRand > 0.0001) ? InstRand : worldHash;

// Warm weathered deeply furrowed tropical bark tone over beech trunk albedo (eliminates smooth pale grey pipe look)
float3 warmTint = lerp(float3(0.56, 0.49, 0.41), float3(0.72, 0.64, 0.54), randVal);
float3 SurfaceColor = BaseDiff * warmTint * lerp(float3(1.0, 1.0, 1.0), 0.52 + 0.82 * DetailDiff, 0.68 + 0.24 * nearDetail);

// Deep vertical bark furrows & fissures fused with 3.6x high-frequency detail normal
float furrow = sin(Coord.x * 68.0 + 1.9 * sin(Coord.y * 9.5) + 1.1 * DetailDiff.r);
float split = exp2(-15.0 * abs(furrow));
float ridge = sin(Coord.x * 175.0 + 2.5 * sin(Coord.y * 17.0)) * nearDetail;
float3 Slope = normalize(float3(
    BaseNorm.xy * 1.65 + DetailNorm.xy * (1.35 + 0.45 * ultraClose) + float2(split * 0.42 * sign(furrow) + 0.14 * ridge, 0.10 * sin(Coord.y * 40.0)),
    max(0.22, BaseNorm.z)));

SurfaceColor *= (1.0 - 0.44 * split) * (1.0 + 0.09 * ridge);
float AmbientOcc = saturate(1.0 - 0.52 * split);
float Gloss = clamp(lerp(0.76, 0.92, BaseRough.r) - 0.08 * ultraClose * (1.0 - split), 0.56, 0.94);

// Climbing forest moss & pale tropical crustose lichen on lower trunk & humid faces
float hAboveGround = WorldCM.z - RvtHeight;
float rvtValid = step(0.002, dot(RvtColor, float3(1.0, 1.0, 1.0))) * step(-100.0, hAboveGround) * step(hAboveGround, 260.0);
float lowerClimb = (1.0 - smoothstep(10.0, 155.0, hAboveGround)) * rvtValid;
float mossNoise = 0.5 + 0.28 * sin(wXY.x * 3.4 + Coord.y * 4.2) + 0.22 * cos(wXY.y * 4.1 - Coord.x * 8.5);
float trunkMoss = smoothstep(0.32, 0.74, 0.42 * lowerClimb + 0.38 * NormalWS.z + 0.28 * mossNoise + 0.18 * Moisture);
SurfaceColor = lerp(SurfaceColor, float3(0.044, 0.096, 0.030) * (0.72 + 0.56 * DetailDiff.g), trunkMoss * 0.64);
Slope = normalize(lerp(Slope, normalize(DetailNorm * float3(1.25, 1.25, 1.0)), trunkMoss * 0.42));
Gloss = lerp(Gloss, 0.90, trunkMoss * 0.72);

// Rain wetness darkening
SurfaceColor *= 1.0 - 0.22 * Moisture;
Gloss = lerp(Gloss, 0.22, Moisture * 0.75);

// Seamless RVT Root Ground Blending (35 cm soil & litter transition at base of trunk!)
[branch] if (rvtValid > 0.5 && hAboveGround <= 105.0)
{
    float n = 0.5 * sin(WorldCM.x * 0.051 + sin(WorldCM.y * 0.043)) + 0.5 * cos(WorldCM.y * 0.079 - WorldCM.x * 0.059);
    float blendMask = pow(saturate((hAboveGround + n * 10.0) / 36.0), 1.4);
    float rvtUse = 1.0 - blendMask;
    SurfaceColor = lerp(SurfaceColor, RvtColor * lerp(0.80, 0.98, blendMask), rvtUse * 0.86);
    Gloss = lerp(Gloss, clamp(RvtRough, 0.42, 0.92), rvtUse * 0.82);
    AmbientOcc *= lerp(0.55, 1.0, saturate(hAboveGround / 28.0));
}
