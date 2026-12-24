// Naturalized Tropical Coastal Rose / Shrub Foliage (v20)
// Desaturates overly garish neon magenta/pink petals into realistic sunlit coral-blush tropical blooms while preserving crisp foliage.
float3 col = FoliageCA.rgb;
float Coverage = FoliageCA.a;
float luma = dot(col, float3(0.2126, 0.7152, 0.0722));
// Isolate high-saturation red/magenta flower petals (R clearly exceeds G) vs green leaves
float petalMask = smoothstep(0.05, 0.22, col.r - col.g * 0.92) * smoothstep(0.08, 0.35, col.r);
float3 mutedPetal = lerp(float3(luma, luma, luma), col, 0.44) * float3(0.88, 0.84, 0.78);
float3 SurfaceColor = lerp(col * 0.92, mutedPetal, petalMask);

// Subtle per-instance organic tonal variation
float randVal = InstRand;
SurfaceColor *= lerp(0.84, 1.12, randVal) * (1.0 - 0.14 * Moisture);
float3 Slope = normalize(float3(FoliageNT.xy * 1.15, max(0.25, FoliageNT.z)));
float Gloss = lerp(0.54, 0.24, Moisture * 0.7);
float3 Transmission = SurfaceColor * lerp(float3(0.45, 0.58, 0.22), float3(0.58, 0.44, 0.42), petalMask) * 0.55;
