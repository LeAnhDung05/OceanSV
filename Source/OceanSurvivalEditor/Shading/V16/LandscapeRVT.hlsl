// Photorealistic Landscape + Ultra Micro-Detail Ground + RVT Writer Material for L_BinhMinh_PCG_Test (v18)
float2 pM = WorldCM.xy * 0.01;
float heightM = WorldCM.z * 0.01;
float upZ = saturate(NormalWS.z);
float AmbientOcc = 1.0;

float2 p = pM * 1.0;
float spots = sin(0.87 * p.x + 0.62 * sin(1.7 * p.y)) + cos(0.84 * p.y + sin(1.2 * p.x));
float4 outcrop = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, p * 0.042, ddx(p) * 0.042, ddy(p) * 0.042);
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

float cliff = 1.0 - smoothstep(0.62, 0.86, upZ);
float sandLow = 1.0 - smoothstep(1.8, 3.5, heightM + 0.2 * spots);

// Rich layered forest floor, ochre compacted footpath, mossy creek rocks & beach margin
float3 soil = SoilTint * float3(0.54, 0.50, 0.30);
float3 mud = MudTint * float3(0.66, 0.58, 0.50);
float3 trailOchre = lerp(SandTint * float3(0.92, 0.72, 0.46), MudTint * float3(0.88, 0.74, 0.56), 0.52);
float3 cliffStone = RockTint * float3(0.38, 0.44, 0.42);
float3 moss = float3(0.062, 0.132, 0.040) * (0.75 + 0.50 * SoilTint.g);

float dampFloor = saturate(0.35 + 0.25 * spots + 0.35 * bankWet);
float3 SurfaceColor = lerp(soil, mud, dampFloor * 0.52);
SurfaceColor = lerp(SurfaceColor, moss, smoothstep(0.42, 0.76, rockField + 0.24 * bankWet) * (1.0 - trailMask) * 0.48);
SurfaceColor = lerp(SurfaceColor, trailOchre, trailMask * 0.74);
SurfaceColor = lerp(SurfaceColor, RockTint * float3(0.34, 0.37, 0.30) + soil * 0.15, gravel * 0.65);
SurfaceColor = lerp(SurfaceColor, SandTint * float3(1.28, 1.16, 0.96), sandLow);
SurfaceColor = lerp(SurfaceColor, cliffStone, cliff);
SurfaceColor *= lerp(1.0, 0.58, bankWet * (1.0 - trailMask * 0.6));
SurfaceColor *= 0.90 + 0.18 * rockField;

float pxFoot = max(length(ddx(p)), length(ddy(p)));
float nearLand = 1.0 - smoothstep(0.015, 0.12, pxFoot);
float ultraNear = 1.0 - smoothstep(0.005, 0.045, pxFoot);

float3 Slope = normalize(lerp(lerp(SoilBump, MudBump, dampFloor * 0.5), RockBump, max(cliff, gravel * 0.7)));
Slope = normalize(lerp(Slope, SandBump, max(sandLow, trailMask * 0.55)));
float3 DetailNormal = lerp(lerp(SoilBumpDetail, SandBumpDetail, max(sandLow, trailMask * 0.5)), RockBumpDetail, max(cliff, gravel * 0.8));
Slope = normalize(float3(Slope.xy + DetailNormal.xy * (0.48 * nearLand + 0.22 * ultraNear), Slope.z));

// Close-up micro-humus, embedded pebbles, surface rootlets & tufted moss
float closeFloor = nearLand * (1.0 - cliff) * (1.0 - sandLow);
float2 rotMicro = float2(0.809 * p.x - 0.588 * p.y, 0.588 * p.x + 0.809 * p.y);
float4 microA = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, p * 3.6, ddx(p) * 3.6, ddy(p) * 3.6);
float4 microB = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, rotMicro * 8.4, ddx(rotMicro) * 8.4, ddy(rotMicro) * 8.4);
float humus = smoothstep(0.16, 0.58, microA.r * 0.52 + microB.g * 0.48);
float mossFleck = smoothstep(0.52, 0.82, microA.g + 0.38 * microB.r) * (1.0 - trailMask);
float leafBit = smoothstep(0.66, 0.90, microB.a + 0.22 * microA.b);
float rootWave = abs(sin(p.x * 5.8 + 1.6 * sin(p.y * 3.4) + 0.7 * microA.r) + cos(p.y * 6.4 - 1.4 * cos(p.x * 2.9)));
float rootlet = ultraNear * closeFloor * (1.0 - trailMask * 0.65) * (1.0 - smoothstep(0.02, 0.11, rootWave)) * smoothstep(0.34, 0.74, microA.b + 0.24 * rockField);

SurfaceColor *= lerp(1.0, 0.70 + 0.54 * humus, closeFloor * 0.80);
SurfaceColor = lerp(SurfaceColor, float3(0.050, 0.120, 0.034), closeFloor * mossFleck * 0.52);
SurfaceColor = lerp(SurfaceColor, float3(0.20, 0.135, 0.068), closeFloor * leafBit * 0.44);
SurfaceColor = lerp(SurfaceColor, float3(0.155, 0.102, 0.056), rootlet * 0.68);
Slope = normalize(Slope + float3((microB.rg - microA.rb) * closeFloor * 0.56 + float2(rootlet * 0.26, -rootlet * 0.20), 0.0));
AmbientOcc = saturate(lerp(1.0, 0.62 + 0.38 * humus, closeFloor * 0.72) * (1.0 - 0.24 * rootlet));

float Gloss = lerp(clamp(SoilRough.r, 0.62, 0.92), clamp(MudRough.r, 0.45, 0.85), dampFloor * 0.5);
Gloss = lerp(Gloss, 0.76, trailMask);
Gloss = lerp(Gloss, clamp(RockRough.r, 0.42, 0.86), max(cliff, gravel * 0.6));
Gloss = lerp(Gloss, 0.18, bankWet * 0.78);
float SpecOut = lerp(0.38, 0.58, bankWet);
