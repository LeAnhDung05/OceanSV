// Lightweight OpacityMask shader for M_Leaves16 / M_Leaves16_Static (Neon 4 PerfFab T1b)
// Bit-exact match to Coverage in Leaves16.hlsl using ONLY 5 inputs (Coord, Attrib, FernMask, GrassMask, CanopyMask)
// instead of binding all 15 2K PBR textures and 148 lines of color/normal/SSS math into Depth/VisBuffer/Mask passes.
float2 p = Coord;
float f = length(fwidth(p));
float Coverage = 1.0;

if (Attrib.x > 11.5)
{
    float distBoost = smoothstep(0.055, 0.22, f) * 0.20;
    Coverage = saturate(CanopyMask.r + distBoost);
}
else if (Attrib.x > 9.5)
{
    float blade = step(10.5, Attrib.x);
    Coverage = lerp(FernMask.r, GrassMask.r, blade);
}
else
{
    float closeLeaf = 1.0 - smoothstep(0.006, 0.072, f);
    [branch] if (closeLeaf > 0.0)
    {
        float axis = abs(p.x - 0.5);
        float biteZone = smoothstep(0.11, 0.25, p.y) * (1.0 - smoothstep(0.78, 0.94, p.y));
        [branch] if (biteZone > 0.0 && axis > 0.34)
        {
            float edge = smoothstep(0.34, 0.49, axis) * closeLeaf;
            float stain = 0.5 + 0.24 * sin(31.0 * p.x + 4.0 * cos(13.0 * p.y)) + 0.26 * cos(17.0 * p.y - 3.0 * p.x);
            float2 spot = p * float2(10.2, 24.3);
            float seed = frac(sin(dot(floor(spot), float2(73.42, 29.64))) * 403.28);
            float radius = length((frac(spot) - 0.5) * float2(1.0, 0.72));
            float blot = closeLeaf * smoothstep(0.88, 1.0, seed) * (1.0 - smoothstep(0.08, 0.26, radius));
            float mottled = 0.5 + 0.25 * cos(78.0 * p.y + sin(68.0 * axis)) + 0.25 * cos(54.0 * axis + 3.0 * sin(p.y * 51.0));
            float nick = smoothstep(0.460, 0.499, axis) * smoothstep(0.40, 0.70, mottled + 0.21 * sin(117.0 * p.y));
            float bites = nick * closeLeaf * biteZone * smoothstep(0.46, 0.88, stain);
            Coverage = 1.0 - bites - max(0.0, blot - 0.38) * edge * biteZone;
        }
    }
}
