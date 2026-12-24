// 2K Botanical Leaf PBR, 24-Leaf Canopy Branchlet Atlas, Vascular Backlit SSS & Crisp Dew (v19 + PerfFab T4)
// Eliminates ~45 lines of wasted broad-leaf procedural math on Canopy (>11.5) and Fern/Grass (9.5..11.5) branches.
float2 Field = WorldCM.xy * 0.01;
float2 p = Coord;
float f = length(fwidth(p));
float closeLeaf = 1.0 - smoothstep(0.006, 0.072, f);
float ultraLeaf = 1.0 - smoothstep(0.0018, 0.024, f);
float axis = abs(p.x - 0.5);
float stain = 0.5 + 0.24 * sin(31.0 * p.x + 4.0 * cos(13.0 * p.y)) + 0.26 * cos(17.0 * p.y - 3.0 * p.x);
float aspect = sin(Field.x * 4.3 + Field.y * 5.9) + 0.47 * cos(Field.x * 8.7 - Field.y * 2.4);
float topFace = saturate(FaceSign);

float3 SurfaceColor;
float3 Slope;
float Gloss;
float Coverage;
float thickness;
float mapAO;
float oldEdge = 0.0;

// Overhead rainforest canopy sprays (Attrib.x > 11.5): 2K 24-Leaf Overlapping Botanical Branchlet Atlas!
if (Attrib.x > 11.5)
{
    float distBoost = smoothstep(0.055, 0.22, f) * 0.20;
    Coverage = saturate(CanopyMask.r + distBoost);
    SurfaceColor = Dye * (CanopyTint * 1.30) * (0.90 + 0.18 * stain);
    Slope = normalize(float3(CanopyBump.xy * 1.22, max(0.25, CanopyBump.z)));
    thickness = saturate(CanopyMask.g * 0.92);
    Gloss = lerp(0.80, clamp(CanopyMask.b * 0.94, 0.23, 0.58), topFace);
    mapAO = CanopyMask.a;
    [branch] if (closeLeaf > 0.0 && axis > 0.29)
    {
        float mottled = 0.5 + 0.25 * cos(78.0 * p.y + sin(68.0 * axis)) + 0.25 * cos(54.0 * axis + 3.0 * sin(p.y * 51.0));
        oldEdge = closeLeaf * smoothstep(0.29, 0.48, axis) * smoothstep(0.38, 1.35, aspect + 0.34 * mottled);
    }
}
// Cutout ferns (10) & multi-species grasses (11) fused with rotated 2K botanical micro-venation normal!
else if (Attrib.x > 9.5)
{
    float blade = step(10.5, Attrib.x);
    Coverage = lerp(FernMask.r, GrassMask.r, blade);
    float bladeStriation = sin(p.x * 240.0 + 2.0 * sin(p.y * 16.0)) * ultraLeaf;
    float bladeFold = sin(p.x * 44.0) * closeLeaf * blade;
    SurfaceColor = Dye * lerp(FernTint, GrassTint, blade) * (1.0 + 0.055 * bladeStriation + 0.045 * bladeFold);
    thickness = lerp(0.88, 0.96, blade);

    float2 beads = float2(0.0, 0.0);
    float drop = 0.0;
    [branch] if (closeLeaf > 0.0)
    {
        float2 beadUV = p * float2(16.0, 34.0);
        beads = frac(beadUV) - 0.5;
        float key = frac(sin(dot(floor(beadUV), float2(13.57, 5.83))) * 1319.7);
        drop = closeLeaf * smoothstep(0.75, 0.90, key + 0.14 * Moisture) * (1.0 - smoothstep(0.025, 0.245, length(beads)));
        if (axis > 0.29)
        {
            float mottled = 0.5 + 0.25 * cos(78.0 * p.y + sin(68.0 * axis)) + 0.25 * cos(54.0 * axis + 3.0 * sin(p.y * 51.0));
            oldEdge = closeLeaf * smoothstep(0.29, 0.48, axis) * smoothstep(0.38, 1.35, aspect + 0.34 * mottled);
        }
    }

    float3 detailN = float3(LeafDetailBump.xy * 0.36 * closeLeaf, 0.0);
    Slope = normalize(lerp(FernBump, GrassBump, blade) + detailN + float3(0.075 * bladeStriation + 0.085 * bladeFold, 0.0, 0.0) + float3(beads * drop * (0.45 + Moisture), 0.001));
    float texRough = lerp(FernRough.r, GrassRough.r, blade);
    Gloss = lerp(0.78, clamp(texRough * 0.64, 0.23, 0.44), topFace);
    Gloss = lerp(Gloss, 0.09, drop * topFace * 0.65);
    mapAO = 1.0;
}
// Broad tropical leaves (Attrib.x < 9.5): driven by real 2K TropicalLeaf19 PBR maps!
else
{
    float mid = 1.0 - smoothstep(0.004, 0.024 + 0.24 * f, axis);
    float curve = p.y - 0.38 * axis + 0.16 * axis * axis + 0.004 * sin(55.0 * p.y + 6.0 * axis);
    float fineRib = 1.0 - smoothstep(0.0015, 0.0065, fwidth(curve));
    float stria = sin(481.0 * curve + 1.71 * cos(34.0 * axis + 7.0 * p.y)) * fineRib;
    float edge = smoothstep(0.34, 0.49, axis) * closeLeaf;
    float tone = 0.92 + 0.12 * stain + 0.036 * sin(p.y * 19.0 + p.x * 7.0) + 0.018 * cos(p.y * 41.0 - p.x * 13.0);

    float2 beads = float2(0.0, 0.0);
    float drop = 0.0;
    float blot = 0.0;
    [branch] if (closeLeaf > 0.0)
    {
        float2 beadUV = p * float2(16.0, 34.0);
        beads = frac(beadUV) - 0.5;
        float key = frac(sin(dot(floor(beadUV), float2(13.57, 5.83))) * 1319.7);
        drop = closeLeaf * smoothstep(0.75, 0.90, key + 0.14 * Moisture) * (1.0 - smoothstep(0.025, 0.245, length(beads)));

        float2 spot = p * float2(10.2, 24.3);
        float seed = frac(sin(dot(floor(spot), float2(73.42, 29.64))) * 403.28);
        float radius = length((frac(spot) - 0.5) * float2(1.0, 0.72));
        blot = closeLeaf * smoothstep(0.88, 1.0, seed) * (1.0 - smoothstep(0.08, 0.26, radius));
    }

    float3 leafTexCol = lerp(float3(1.0, 1.0, 1.0), LeafTint * 1.26, 0.90);
    SurfaceColor = Dye * leafTexCol * tone;
    float mottled = 0.5 + 0.25 * cos(78.0 * p.y + sin(68.0 * axis)) + 0.25 * cos(54.0 * axis + 3.0 * sin(p.y * 51.0));
    SurfaceColor *= 0.96 + 0.045 * stria + 0.085 * mottled;
    SurfaceColor = lerp(SurfaceColor, float3(0.208, 0.103, 0.024), blot * (0.42 + 0.45 * edge));
    SurfaceColor *= lerp(float3(0.92, 0.96, 0.90), float3(1.16, 1.05, 0.88), saturate(stain * 0.76 + 0.22 * edge));

    float chlorophyll = smoothstep(0.32, 0.75, stain + 0.10 * stria);
    SurfaceColor *= lerp(float3(0.82, 0.90, 0.96), float3(1.06, 0.99, 0.76), chlorophyll);

    oldEdge = closeLeaf * smoothstep(0.29, 0.48, axis) * smoothstep(0.38, 1.35, aspect + 0.34 * mottled);
    SurfaceColor *= lerp(float3(0.89, 0.94, 0.98), float3(1.14, 1.05, 0.85), 0.5 + 0.28 * aspect);
    SurfaceColor = lerp(SurfaceColor, float3(0.24, 0.136, 0.036), oldEdge * stain * 0.58);

    Slope = normalize(float3(
        LeafBump.xy * 1.18 + float2(0.042 * stria * sign(p.x - 0.5), 0.068 * stria) + beads * drop * (0.85 + 2.15 * Moisture),
        max(0.25, LeafBump.z)));

    Gloss = lerp(0.79, clamp(LeafMask.b * 0.96, 0.19, 0.56), topFace);
    Gloss = lerp(Gloss, 0.08, drop * topFace * 0.82);

    float nick = smoothstep(0.460, 0.499, axis) * smoothstep(0.40, 0.70, mottled + 0.21 * sin(117.0 * p.y));
    float biteZone = smoothstep(0.11, 0.25, p.y) * (1.0 - smoothstep(0.78, 0.94, p.y));
    float bites = nick * closeLeaf * biteZone * smoothstep(0.46, 0.88, stain);
    Coverage = 1.0 - bites - max(0.0, blot - 0.38) * edge * biteZone;
    thickness = saturate(LeafMask.g * (1.0 - 0.12 * mid));
    mapAO = LeafMask.a;
}

// PerInstanceRandom HueShift (-0.03..+0.03) and Brightness (0.78..1.15)
float worldHash = frac(sin(dot(floor(Field * 0.9), float2(127.1, 311.7))) * 43758.5453);
float randVal = (InstRand > 0.0001) ? InstRand : worldHash;
float hueAngle = lerp(-0.03, 0.03, randVal) * 6.2831853;
float cosH = cos(hueAngle);
float sinH = sin(hueAngle);
float3 kAxis = float3(0.57735, 0.57735, 0.57735);
SurfaceColor = max(0.002, SurfaceColor * cosH + cross(kAxis, SurfaceColor) * sinH + kAxis * dot(kAxis, SurfaceColor) * (1.0 - cosH));
float brightMult = lerp(0.78, 1.15, frac(randVal * 3.173 + 0.21));
SurfaceColor *= brightMult;

// Desaturate overly bright neon red/orange/pink floral bracts (GingerSpray, Heliconia, Hibiscus) into natural tropical blooms
float leafLuma = dot(SurfaceColor, float3(0.2126, 0.7152, 0.0722));
float garishBloom = smoothstep(0.05, 0.22, SurfaceColor.r - max(SurfaceColor.g, SurfaceColor.b) * 0.88)
                  * smoothstep(0.06, 0.26, SurfaceColor.r);
float3 naturalBloom = lerp(float3(leafLuma, leafLuma, leafLuma), SurfaceColor, 0.46) * float3(0.74, 0.70, 0.64);
SurfaceColor = lerp(SurfaceColor, naturalBloom, garishBloom * 0.90);

// Natural sun-bleached tips, humidity pockets & base occlusion
float newGrowth = smoothstep(0.21, 0.49, Dye.r + 0.31 * Dye.g);
float tipLight = smoothstep(0.29, 0.94, p.y) * saturate(1.1 - 0.67 * axis);
float verge = saturate(0.5 + 0.23 * sin(1.97 * Field.x + 0.72 * Field.y) + 0.27 * cos(1.31 * Field.y - 0.48 * Field.x));
float gold = tipLight * verge * (0.54 + stain * 0.46) * smoothstep(8.5, 10.5, Attrib.x);
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(1.62, 1.09, 0.55), gold);

float3 flushTint = lerp(float3(0.92, 0.98, 1.03), float3(1.08, 1.05, 0.85), tipLight);
SurfaceColor *= LeafLight * flushTint * (0.97 + 0.14 * newGrowth);

float humid = 0.5 + 0.29 * sin(0.302 * Field.x + 0.471 * Field.y) + 0.21 * cos(0.72 * Field.x - 0.37 * Field.y);
float sunAge = tipLight * closeLeaf * smoothstep(0.48, 0.89, humid + 0.18 * aspect);
float3 filterTint = lerp(float3(0.87, 0.93, 0.99), float3(1.14, 1.04, 0.87), humid);
SurfaceColor *= filterTint * (1.0 - 0.15 * Moisture);
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(1.20, 0.98, 0.79), sunAge);

float bladeBase = smoothstep(9.5, 10.0, Attrib.x) * (1.0 - smoothstep(11.0, 11.5, Attrib.x));
float occlusion = bladeBase * (1.0 - smoothstep(0.04, 0.62, p.y));
float crown = smoothstep(11.5, 12.0, Attrib.x);
float3 sap = lerp(float3(0.81, 0.96, 0.99), float3(1.12, 1.05, 0.89), saturate(0.22 + 0.6 * humid + 0.2 * newGrowth));
SurfaceColor *= sap * (1.04 - 0.28 * occlusion - 0.08 * crown);

float cloudForest = smoothstep(296.0, 407.0, -Field.x) * smoothstep(-156.0, -51.0, Field.y);
float shadePool = saturate(0.49 + 0.28 * sin(0.46 * Field.x - 0.27 * Field.y) + 0.23 * cos(0.74 * Field.y + 0.12 * Field.x));
float agePatch = smoothstep(0.32, 0.78, shadePool + 0.087 * aspect);
float crownShade = saturate(0.45 * cloudForest + 0.35 * shadePool + 0.24 * occlusion);
SurfaceColor *= lerp(float3(1.03, 1.02, 0.95), float3(0.72, 0.94, 1.06), crownShade);
float flush = tipLight * newGrowth * closeLeaf * (1.0 - agePatch);
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(1.42, 1.08, 0.66), flush);

// Backlit Subsurface Scattering (#B8D95B modulated by 2K botanical vascular thickness)
float3 sssTint = float3(0.479, 0.701, 0.105);
float3 Transmission = saturate(SurfaceColor * lerp(float3(0.92, 1.06, 0.60), sssTint * 2.30, 0.68)
    * thickness * (1.0 - 0.28 * oldEdge) * (1.0 - 0.28 * occlusion) * (1.0 - 0.14 * crown)
    * (0.90 + 0.42 * tipLight) * LeafLight * 0.90);

// Wet rain gloss and clean roughness clamp
Gloss += 0.06 * oldEdge + 0.05 * agePatch - 0.06 * cloudForest;
Gloss = lerp(Gloss, lerp(0.40, 0.14, topFace), Moisture * 0.80);
Gloss = clamp(Gloss - 0.03 * closeLeaf * stain, 0.08, 0.88);

// Grounding Ambient Occlusion fused with 2K vascular crevice & inter-leaf overlap AO
float AmbientOcc = saturate(lerp(0.54, 1.0, smoothstep(0.02, 0.56, p.y)) * (1.0 - 0.22 * occlusion) * lerp(0.68, 1.0, mapAO));
