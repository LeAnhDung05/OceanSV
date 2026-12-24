// Photorealistic Hybrid Baked-Normal + Triplanar Volcanic Rock Material with RVT Terrain Blending & Sea/Creek Wetness (v20.3)
// Uses Tangent-Space baked UV0 normals (preserving high-poly sculpted detail on decimated SM_Perf_* meshes)
// blended with micro-detail normal, domain-warped triplanar volcanic slate color cohesion, RVT ground blending & realistic wetness.
float3 wPosM = WorldCM * 0.01;
float3 dWdx = ddx(wPosM);
float3 dWdy = ddy(wPosM);
float3 Nws = normalize(NormalWS);
float3 absN = max(abs(Nws), float3(0.001, 0.001, 0.001));
float3 triW = pow(absN, 4.0);
triW /= max(0.0001, triW.x + triW.y + triW.z);

// Smooth continuous variation (zero discontinuous cell-grid seams!)
float contRand = 0.5 + 0.5 * sin(wPosM.x * 0.23 + wPosM.y * 0.19 - wPosM.z * 0.17);
float randVal = (InstRand > 0.0001) ? InstRand : contRand;
float scale = max(0.06, RockScale);

// Domain-warped & rotated triplanar albedo for seamless large-scale volcanic color cohesion
float3 warpOff = float3(
    sin(wPosM.y * 0.27 + wPosM.z * 0.19) * 0.65,
    cos(wPosM.x * 0.29 - wPosM.z * 0.17) * 0.65,
    sin(wPosM.x * 0.23 + wPosM.y * 0.31) * 0.50);
float3 wp = wPosM + warpOff;

float2 uvX = float2(0.866 * wp.y - 0.500 * wp.z, 0.500 * wp.y + 0.866 * wp.z) * scale;
float2 uvY = float2(0.866 * wp.x - 0.500 * wp.z, 0.500 * wp.x + 0.866 * wp.z) * scale;
float2 uvZ = float2(0.866 * wp.x - 0.500 * wp.y, 0.500 * wp.x + 0.866 * wp.y) * scale;

float3 cX = Texture2DSampleGrad(RockDiffObj, RockDiffObjSampler, uvX, dWdx.yz * scale, dWdy.yz * scale).rgb;
float3 cY = Texture2DSampleGrad(RockDiffObj, RockDiffObjSampler, uvY, dWdx.xz * scale, dWdy.xz * scale).rgb;
float3 cZ = Texture2DSampleGrad(RockDiffObj, RockDiffObjSampler, uvZ, dWdx.xy * scale, dWdy.xy * scale).rgb;
float3 triAlbedo = cX * triW.x + cY * triW.y + cZ * triW.z;

// Blend mesh's original UV0 baked albedo with world-space triplanar rock for unified volcanic geology
float3 baseRock = lerp(BaseDiff, triAlbedo, saturate(TriBlend));

// Tangent-Space Normal: preserve 100% of mesh's original sculpted baked normal + crisp 2K organic boulder crag detail
float3 Slope = normalize(float3(BaseNorm.xy * 1.12 + DetailNorm.xy * 0.46, max(0.22, BaseNorm.z)));

// Match dark weathered tropical volcanic slate/granite tone directly to Coast16 bedrock with crisp mineral crevice contrast
float rockNoise = 0.5 + 0.28 * sin(wPosM.x * 1.15 + wPosM.y * 0.97 + wPosM.z * 0.55)
                + 0.22 * cos(wPosM.y * 2.41 - wPosM.x * 1.83 + wPosM.z * 0.91);
float macroShade = 0.78 + 0.36 * (0.5 + 0.5 * sin(wPosM.x * 0.24 - wPosM.y * 0.21 + wPosM.z * 0.18));
float microCrevice = saturate(1.0 - 0.42 * length(DetailNorm.xy));
float luma = dot(baseRock, float3(0.25, 0.65, 0.10));
float3 volcanicSlate = lerp(baseRock * 0.56, luma * float3(0.36, 0.41, 0.45), 0.44);
float3 toneShift = lerp(float3(0.86, 0.90, 0.94), float3(1.10, 1.03, 0.95), randVal);
float3 SurfaceColor = volcanicSlate * toneShift * lerp(0.76, 1.10, rockNoise) * macroShade * lerp(0.72, 1.08, microCrevice);
float baseRough = clamp(0.88 - 0.24 * luma + 0.12 * (rockNoise - 0.5), 0.60, 0.95);
float Gloss = baseRough;
float AmbientOcc = saturate((0.76 + 0.24 * rockNoise) * lerp(0.68, 1.0, microCrevice));

// --- Analytical Sea & Mountain Creek Waterline Wetness Mask (computed BEFORE moss!) ---
float fallsNear = 1.0 - smoothstep(10.0, 44.0, length(wPosM.xy - float2(-114.0, -74.0)));
float seaWet = 1.0 - smoothstep(0.08, 1.28 + 0.28 * rockNoise, wPosM.z);
float seaAlgae = smoothstep(-0.22, 0.30, wPosM.z) * (1.0 - smoothstep(0.42, 1.05, wPosM.z)) * smoothstep(0.32, 0.76, rockNoise);

float creekWet = 0.0;
float creekDamp = 0.0;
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
    if (cBank < 4.6)
    {
        float cLevel = 0.071 * (cs - 31.0) + 0.31 * smoothstep(59.0, 61.0, cs)
                     + 0.51 * smoothstep(78.0, 79.6, cs) + 0.56 * smoothstep(92.5, 94.0, cs)
                     + 0.83 * smoothstep(103.5, 105.0, cs) + 25.4 * smoothstep(118.0, 120.0, cs);
        float hAboveStream = wPosM.z - cLevel;
        float bankProx = 1.0 - smoothstep(0.6, 3.8, cBank);
        creekWet = bankProx * (1.0 - smoothstep(0.04, 0.66 + 0.20 * rockNoise, hAboveStream));
        creekDamp = bankProx * (1.0 - smoothstep(0.48, 1.75, hAboveStream));
    }
}

float waterWet = saturate(max(max(seaWet, creekWet), max(Moisture * 0.58, fallsNear * 0.45)));
// Darken wet granite/basalt cleanly with realistic wet stone roughness (0.23 - never glossy plastic mirror!)
SurfaceColor = lerp(SurfaceColor, SurfaceColor * float3(0.46, 0.56, 0.40), saturate(seaAlgae * 0.46 + creekDamp * 0.34 * (1.0 - creekWet)));
SurfaceColor *= lerp(1.0, 0.42, waterWet);
Gloss = lerp(Gloss, 0.23, waterWet * 0.86);

// World-Space Upward-Facing Dappled Forest Moss (suppressed in active waterline splash & ALWAYS matte!)
float inland = smoothstep(1.5, 4.5, wPosM.z);
float mossMask = smoothstep(0.56, 0.86, Nws.z + 0.20 * (rockNoise - 0.5) + 0.14 * fallsNear)
               * smoothstep(0.34, 0.78, rockNoise + 0.22 * fallsNear + 0.14 * Moisture)
               * saturate(inland * MossAmount + fallsNear * 0.48)
               * (1.0 - smoothstep(0.22, 0.62, max(seaWet, creekWet)));
float3 mossCol = float3(0.036, 0.080, 0.025) * (0.72 + 0.52 * rockNoise);
SurfaceColor = lerp(SurfaceColor, mossCol, mossMask * 0.62);
Gloss = lerp(Gloss, 0.88, mossMask * 0.84);
float SpecOut = lerp(0.44, 0.60, waterWet * (1.0 - mossMask));

// --- Runtime Virtual Texture (RVT) Terrain Base Blending (eliminates "placed on top" seams!) ---
float blendH = max(35.0, RvtBlendHeight);
float hAboveGround = WorldCM.z - RvtHeight;
[branch] if (hAboveGround >= -180.0 && hAboveGround <= blendH * 3.8)
{
    float rvtValid = step(0.002, dot(RvtColor, float3(1.0, 1.0, 1.0)));
    if (rvtValid > 0.5)
    {
        float edgeNoise = 0.5 * sin(WorldCM.x * 0.047 + sin(WorldCM.y * 0.039)) + 0.5 * cos(WorldCM.y * 0.083 - WorldCM.x * 0.061);
        float noisyH = hAboveGround + edgeNoise * 16.0;
        float blendMask = pow(saturate(noisyH / blendH), 1.32);
        float rvtUse = (1.0 - blendMask) * saturate(0.55 + 0.45 * Nws.z) * (1.0 - max(seaWet, creekWet) * 0.55);
        SurfaceColor = lerp(SurfaceColor, RvtColor * lerp(0.78, 0.96, blendMask), rvtUse * 0.86);
        Gloss = lerp(Gloss, clamp(RvtRough, 0.42, 0.92), rvtUse * 0.82);
        AmbientOcc *= lerp(0.52, 1.0, saturate(hAboveGround / max(14.0, blendH * 0.85)));
    }
}
