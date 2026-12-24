// Photorealistic Landscape + Triplanar Cliff Rock + Ultra Micro-Detail Trail/Ground + RVT Writer Material (v20)
float2 pM = WorldCM.xy * 0.01;
float heightM = WorldCM.z * 0.01;
float upZ = saturate(NormalWS.z);
float AmbientOcc = 1.0;

float2 p = pM * 1.0;
float2 dpDx = ddx(p);
float2 dpDy = ddy(p);
float3 wPosM = WorldCM * 0.01;
float3 dWdx = ddx(wPosM);
float3 dWdy = ddy(wPosM);
float3 absN = max(abs(NormalWS), float3(0.001, 0.001, 0.001));
float3 triW = pow(absN, 4.0);
triW /= max(0.0001, triW.x + triW.y + triW.z);

float spots = sin(0.87 * p.x + 0.62 * sin(1.7 * p.y)) + cos(0.84 * p.y + sin(1.2 * p.x));
float4 outcrop = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, p * 0.042, dpDx * 0.042, dpDy * 0.042);
float rockField = saturate(outcrop.r * 1.1 - 0.05 + 0.09 * (outcrop.b - 0.35));

// Reconstruct Binh Minh main & bypass forest trail + creek proximity analytically in metres
float s = -pM.x;
float tEase = saturate((s - 60.0) / 18.0);
tEase = tEase * tEase * (3.0 - 2.0 * tEase);
float mainY = -90.2 - 0.97 * sin(0.211 * (s - 48.0)) + 16.1 * tEase;
float bypassY = -90.0 + 0.815 * (s - 31.0);
float dMain = (s >= 30.0 && s <= 79.0) ? abs(pM.y - mainY) : 99.0;
float dBypass = (s >= 30.0 && s < 51.0) ? abs(pM.y - bypassY) : 99.0;
float trailDist = min(dMain, dBypass);
float trailMask = 1.0 - smoothstep(0.95, 2.05, trailDist + 0.22 * (rockField - 0.5));

// Creek axis inside survey tile (-125..-45 m)
float cEase = saturate((s - 46.0) / 38.0);
cEase = cEase * cEase * (3.0 - 2.0 * cEase);
float creekY = -74.0 + 4.8 * sin(0.085 * (s - 50.0)) - 2.4 * cEase;
float creekDist = abs(pM.y - creekY);
float bankWet = 1.0 - smoothstep(1.8, 5.2, creekDist);
float gravel = 1.0 - smoothstep(1.4, 3.8, creekDist + 0.35 * spots);

float cliff = 1.0 - smoothstep(0.60, 0.86, upZ);
float sandLow = 1.0 - smoothstep(1.8, 3.5, heightM + 0.2 * spots);

float3 cliffStone = RockTint * float3(0.38, 0.44, 0.42);
float3 triRockNormal = RockBump;
[branch] if (cliff > 0.0)
{
    float triScale = 0.19;
    float3 colX = Texture2DSampleGrad(RockDiffObj, RockDiffObjSampler, wPosM.yz * triScale, dWdx.yz * triScale, dWdy.yz * triScale).rgb;
    float3 colY = Texture2DSampleGrad(RockDiffObj, RockDiffObjSampler, wPosM.xz * triScale, dWdx.xz * triScale, dWdy.xz * triScale).rgb;
    float3 colZ = Texture2DSampleGrad(RockDiffObj, RockDiffObjSampler, wPosM.xy * triScale, dWdx.xy * triScale, dWdy.xy * triScale).rgb;
    cliffStone = (colX * triW.x + colY * triW.y + colZ * triW.z) * float3(0.42, 0.46, 0.44);
    float3 nX = UnpackNormalMap(Texture2DSampleGrad(RockNormObj, RockNormObjSampler, wPosM.yz * triScale, dWdx.yz * triScale, dWdy.yz * triScale)).xyz;
    float3 nY = UnpackNormalMap(Texture2DSampleGrad(RockNormObj, RockNormObjSampler, wPosM.xz * triScale, dWdx.xz * triScale, dWdy.xz * triScale)).xyz;
    float3 nZ = UnpackNormalMap(Texture2DSampleGrad(RockNormObj, RockNormObjSampler, wPosM.xy * triScale, dWdx.xy * triScale, dWdy.xy * triScale)).xyz;
    triRockNormal = normalize(nX * triW.x + nY * triW.y + nZ * triW.z);
}

// Rich layered forest floor, gritty ochre footpath, mossy creek rocks & beach margin
float3 soil = SoilTint * float3(0.48, 0.44, 0.26);
float3 mud = MudTint * float3(0.62, 0.54, 0.46);
float3 trailOchre = lerp(SandTint * float3(0.86, 0.67, 0.43), MudTint * float3(0.82, 0.68, 0.51), 0.54);
float3 moss = float3(0.056, 0.122, 0.036) * (0.75 + 0.50 * SoilTint.g);

float dampFloor = saturate(0.38 + 0.25 * spots + 0.35 * bankWet);
float3 SurfaceColor = lerp(soil, mud, dampFloor * 0.56);
SurfaceColor = lerp(SurfaceColor, moss, smoothstep(0.42, 0.76, rockField + 0.24 * bankWet) * (1.0 - trailMask) * 0.50);
SurfaceColor = lerp(SurfaceColor, trailOchre, trailMask * 0.72);
SurfaceColor = lerp(SurfaceColor, RockTint * float3(0.32, 0.35, 0.28) + soil * 0.14, gravel * 0.68);
SurfaceColor = lerp(SurfaceColor, SandTint * float3(1.26, 1.14, 0.94), sandLow);
SurfaceColor = lerp(SurfaceColor, cliffStone, cliff);
SurfaceColor *= lerp(1.0, 0.52, bankWet * (1.0 - trailMask * 0.55));
SurfaceColor *= 0.88 + 0.20 * rockField;

float pxFoot = max(length(dpDx), length(dpDy));
float nearLand = 1.0 - smoothstep(0.015, 0.12, pxFoot);
float ultraNear = 1.0 - smoothstep(0.005, 0.045, pxFoot);

float3 rockN = lerp(RockBump, triRockNormal, saturate(cliff * 1.4));
float3 Slope = normalize(lerp(lerp(SoilBump, MudBump, dampFloor * 0.5), rockN, max(cliff, gravel * 0.7)));
Slope = normalize(lerp(Slope, SandBump, max(sandLow, trailMask * 0.55)));
float3 DetailNormal = lerp(lerp(SoilBumpDetail, SandBumpDetail, max(sandLow, trailMask * 0.5)), RockBumpDetail, max(cliff * 0.4, gravel * 0.8));
Slope = normalize(float3(Slope.xy + DetailNormal.xy * (0.56 * nearLand + 0.26 * ultraNear), Slope.z));

// Close-up micro-humus, embedded trail pebbles, dry leaves, surface rootlets & tufted moss
float closeFloor = nearLand * (1.0 - cliff) * (1.0 - sandLow);
float2 rotMicro = float2(0.809 * p.x - 0.588 * p.y, 0.588 * p.x + 0.809 * p.y);
float2 dRotDx = float2(0.809 * dpDx.x - 0.588 * dpDx.y, 0.588 * dpDx.x + 0.809 * dpDx.y);
float2 dRotDy = float2(0.809 * dpDy.x - 0.588 * dpDy.y, 0.588 * dpDy.x + 0.809 * dpDy.y);
[branch] if (closeFloor > 0.0)
{
    float4 microA = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, p * 3.6, dpDx * 3.6, dpDy * 3.6);
    float4 microB = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, rotMicro * 8.4, dRotDx * 8.4, dRotDy * 8.4);
    float humus = smoothstep(0.14, 0.58, microA.r * 0.52 + microB.g * 0.48);
    float mossFleck = smoothstep(0.48, 0.80, microA.g + 0.38 * microB.r) * (1.0 - trailMask * 0.85);
    float leafBit = smoothstep(0.56, 0.86, microB.a + 0.26 * microA.b);
    float rootWave = abs(sin(p.x * 5.8 + 1.6 * sin(p.y * 3.4) + 0.7 * microA.r) + cos(p.y * 6.4 - 1.4 * cos(p.x * 2.9)));
    float rootlet = ultraNear * closeFloor * (1.0 - trailMask * 0.55) * (1.0 - smoothstep(0.02, 0.12, rootWave)) * smoothstep(0.32, 0.72, microA.b + 0.24 * rockField);

    SurfaceColor *= lerp(1.0, 0.64 + 0.60 * humus, closeFloor * 0.86);
    SurfaceColor = lerp(SurfaceColor, float3(0.046, 0.112, 0.030), closeFloor * mossFleck * 0.56);
    SurfaceColor = lerp(SurfaceColor, float3(0.19, 0.125, 0.060), closeFloor * leafBit * 0.54);
    SurfaceColor = lerp(SurfaceColor, float3(0.148, 0.096, 0.052), rootlet * 0.74);
    Slope = normalize(Slope + float3((microB.rg - microA.rb) * closeFloor * 0.68 + float2(rootlet * 0.32, -rootlet * 0.24), 0.0));
    AmbientOcc = saturate(lerp(1.0, 0.58 + 0.42 * humus, closeFloor * 0.76) * (1.0 - 0.28 * rootlet));
}

float Gloss = lerp(clamp(SoilRough.r, 0.62, 0.92), clamp(MudRough.r, 0.45, 0.85), dampFloor * 0.5);
Gloss = lerp(Gloss, 0.78, trailMask);
Gloss = lerp(Gloss, clamp(RockRough.r, 0.42, 0.86), max(cliff, gravel * 0.6));
Gloss = lerp(Gloss, 0.15, bankWet * 0.82);
float SpecOut = lerp(0.38, 0.62, bankWet);
