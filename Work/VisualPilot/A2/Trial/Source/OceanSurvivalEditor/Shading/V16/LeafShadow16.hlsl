// Botanical 2K multi-leaf canopy silhouette & cutout fern/grass VSM shadow mask (v19)
float ShadowMask = 1.0;
if (Attrib.x > 11.5)
{
    // Crisp 24-leaf botanical silhouette cast by overhead rainforest canopy crowns
    float f = length(fwidth(Coord));
    ShadowMask = saturate(CanopyMask.r + smoothstep(0.055, 0.22, f) * 0.20);
}
else if (Attrib.x > 9.5)
{
    ShadowMask = lerp(FernMask.r, GrassMask.r, step(10.5, Attrib.x));
}
