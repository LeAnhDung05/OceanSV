// Photorealistic 3D Volumetric Tropical Cumulus, Soft Horizon Dissolve & Trade-Wind Cirrus (v20)
// Replaces blobby smooth ovals & dark horizon cutouts with domain-warped FBM coverage, 3D Worley/billow
// cumulus towers, multi-scale crisp cauliflower erosion, and smooth atmospheric horizon extinction falloff.
float3 posKm = WorldCM * 0.00001; // cm -> km
float h = saturate(NormAlt);
float3 Albedo = lerp(float3(0.87, 0.90, 0.95), float3(1.0, 0.996, 0.988), smoothstep(0.05, 0.52, h));
float Extinction = 0.0;

float radialKm = length(posKm.xy);
[branch] if (radialKm < 56.0)
{
    float t = GlobalWindVector.w;
    float2 wind = GlobalWindVector.xy * (0.040 + 0.048 * GlobalWindVector.z);
    float2 shearXY = posKm.xy - wind * t - wind * (h * 1.05);
    // Smooth exponential atmospheric dissolve toward horizon (keeps sunlit overhead clouds crisp, melts softly at horizon)
    float horizonFade = pow(1.0 - smoothstep(16.0, 56.0, radialKm), 1.45);

    // 3-octave domain-warped 2D Weather Coverage FBM (organic ragged trade-wind cloud banks, no smooth 2D ovals)
    float2 wp = shearXY * 0.145 + float2(1.73, -2.19);
    wp += 0.42 * float2(sin(wp.y * 1.45 + 0.6), cos(wp.x * 1.35 - 0.8));
    float weatherFbm = 0.0;
    float wAmp = 0.56;
    [unroll] for (int w = 0; w < 3; ++w)
    {
        float2 fl = floor(wp);
        float2 fr = frac(wp);
        fr = fr * fr * (3.0 - 2.0 * fr);
        float a00 = frac(sin(dot(fl + float2(0,0), float2(127.1, 311.7))) * 43758.5453);
        float a10 = frac(sin(dot(fl + float2(1,0), float2(127.1, 311.7))) * 43758.5453);
        float a01 = frac(sin(dot(fl + float2(0,1), float2(127.1, 311.7))) * 43758.5453);
        float a11 = frac(sin(dot(fl + float2(1,1), float2(127.1, 311.7))) * 43758.5453);
        float v = lerp(lerp(a00, a10, fr.x), lerp(a01, a11, fr.x), fr.y);
        weatherFbm += wAmp * v;
        wp = float2(0.80 * wp.x - 0.60 * wp.y, 0.60 * wp.x + 0.80 * wp.y) * 2.12 + float2(7.3, -4.1);
        wAmp *= 0.50;
    }
    float coverBias = saturate(Cloudiness);
    // Keep coverage well-broken into dramatic sunlit islands of cumulus even in stormy weather
    float weatherRaw = saturate(weatherFbm * 1.04);
    float weather = smoothstep(0.46 - 0.24 * coverBias, 0.86 - 0.14 * coverBias, weatherRaw);

    // 3-octave 3D cauliflower billow macro volume (turbulent vertical towers)
    float3 q = float3(shearXY * 0.54, h * 2.35);
    q += float3(0.32 * sin(q.y * 1.7 + 0.5), 0.32 * cos(q.x * 1.6 - 0.7), 0.14 * sin(q.x - q.y));
    float macroBillow = 0.0;
    float amp = 0.54;
    [unroll] for (int i = 0; i < 3; ++i)
    {
        float3 fl = floor(q);
        float3 fr = frac(q);
        fr = fr * fr * (3.0 - 2.0 * fr);
        float n000 = frac(sin(dot(fl + float3(0,0,0), float3(127.1, 311.7, 74.7))) * 43758.5453);
        float n100 = frac(sin(dot(fl + float3(1,0,0), float3(127.1, 311.7, 74.7))) * 43758.5453);
        float n010 = frac(sin(dot(fl + float3(0,1,0), float3(127.1, 311.7, 74.7))) * 43758.5453);
        float n110 = frac(sin(dot(fl + float3(1,1,0), float3(127.1, 311.7, 74.7))) * 43758.5453);
        float n001 = frac(sin(dot(fl + float3(0,0,1), float3(127.1, 311.7, 74.7))) * 43758.5453);
        float n101 = frac(sin(dot(fl + float3(1,0,1), float3(127.1, 311.7, 74.7))) * 43758.5453);
        float n011 = frac(sin(dot(fl + float3(0,1,1), float3(127.1, 311.7, 74.7))) * 43758.5453);
        float n111 = frac(sin(dot(fl + float3(1,1,1), float3(127.1, 311.7, 74.7))) * 43758.5453);
        float v0 = lerp(lerp(n000, n100, fr.x), lerp(n010, n110, fr.x), fr.y);
        float v1 = lerp(lerp(n001, n101, fr.x), lerp(n011, n111, fr.x), fr.y);
        float v = lerp(v0, v1, fr.z);
        // Stronger billow lobe (cauliflower puffs rather than soft sine blobs)
        float billow = 1.0 - abs(v * 2.0 - 1.0);
        macroBillow += amp * lerp(v, billow * billow * (3.0 - 2.0 * billow), 0.56);
        q = q * 2.13 + float3(11.3, -7.9, 4.7);
        amp *= 0.54;
    }

    // Tapered soft cloud bottoms (avoids flat dark shelf) and towering cumulus tops
    float cloudTop = lerp(0.24, 0.94, pow(weather, 0.82) * (0.86 + 0.14 * coverBias));
    float floorH = 0.06 + 0.16 * (1.0 - macroBillow) + 0.04 * (1.0 - weather);
    float bottomGrad = smoothstep(floorH, floorH + 0.16, h);
    float topGrad = 1.0 - smoothstep(cloudTop * 0.48, cloudTop, h);
    // Anvil / rounded dome density profile
    float heightGrad = bottomGrad * topGrad;
    float baseDensity = saturate((macroBillow * heightGrad * (0.36 + 0.88 * weather) - (0.36 - 0.15 * weather)) * 3.4);

    // 4-octave crisp high-frequency 3D turbulent detail erosion (carves sculpted sunlit turrets & wispy edges)
    float detailErode = 0.0;
    float damp = 0.52;
    float3 dpos = float3(shearXY * 3.15 - wind * t * 0.25, h * 10.6);
    [unroll] for (int j = 0; j < 4; ++j)
    {
        float3 fl = floor(dpos);
        float3 fr = frac(dpos);
        fr = fr * fr * (3.0 - 2.0 * fr);
        float n000 = frac(sin(dot(fl + float3(0,0,0), float3(269.5, 183.3, 113.5))) * 43758.5453);
        float n100 = frac(sin(dot(fl + float3(1,0,0), float3(269.5, 183.3, 113.5))) * 43758.5453);
        float n010 = frac(sin(dot(fl + float3(0,1,0), float3(269.5, 183.3, 113.5))) * 43758.5453);
        float n110 = frac(sin(dot(fl + float3(1,1,0), float3(269.5, 183.3, 113.5))) * 43758.5453);
        float n001 = frac(sin(dot(fl + float3(0,0,1), float3(269.5, 183.3, 113.5))) * 43758.5453);
        float n101 = frac(sin(dot(fl + float3(1,0,1), float3(269.5, 183.3, 113.5))) * 43758.5453);
        float n011 = frac(sin(dot(fl + float3(0,1,1), float3(269.5, 183.3, 113.5))) * 43758.5453);
        float n111 = frac(sin(dot(fl + float3(1,1,1), float3(269.5, 183.3, 113.5))) * 43758.5453);
        float v0 = lerp(lerp(n000, n100, fr.x), lerp(n010, n110, fr.x), fr.y);
        float v1 = lerp(lerp(n001, n101, fr.x), lerp(n011, n111, fr.x), fr.y);
        float v = lerp(v0, v1, fr.z);
        float puff = 1.0 - abs(v * 2.0 - 1.0);
        detailErode += damp * puff;
        dpos = dpos * 2.18 + float3(-8.3, 12.7, 5.1);
        damp *= 0.52;
    }

    // Crisp billowy edges at mid/high altitude, wisps near base
    float erodeMask = lerp(detailErode, 1.0 - detailErode, smoothstep(0.10, 0.45, h));
    float erosionStrength = (0.42 + 0.48 * pow(1.0 - baseDensity, 0.72)) * lerp(0.62, 1.05, h);
    float cumulus = saturate((baseDensity - erodeMask * erosionStrength - 0.12 * (detailErode - 0.5)) / max(0.22, 1.0 - erosionStrength * 0.68));
    cumulus = smoothstep(0.06, 0.68, cumulus);

    // High-altitude feathery tropical trade-wind cirrus filaments (h = 0.74..0.97)
    float cirrus = 0.0;
    [branch] if (h > 0.74 && h < 0.97)
    {
        float2 cirrusUV = float2(dot(posKm.xy, float2(0.86, 0.51)) * 0.062, dot(posKm.xy, float2(-0.51, 0.86)) * 0.30) - wind * t * 0.40;
        float cirrusStreak = 0.5 + 0.28 * sin(cirrusUV.x * 5.2 + 2.4 * sin(cirrusUV.y * 2.8))
                           + 0.22 * cos(cirrusUV.y * 8.1 - cirrusUV.x * 2.7 + 1.2 * sin(cirrusUV.x * 9.5));
        float cirrusBand = smoothstep(0.74, 0.85, h) * (1.0 - smoothstep(0.89, 0.97, h));
        cirrus = cirrusBand * smoothstep(0.58 - 0.14 * coverBias, 0.93, cirrusStreak) * 0.075;
    }

    // Crisp sculpted volumetric cumulus density, softly attenuated toward distant horizon haze
    float densityScale = lerp(0.0032, 0.0068, coverBias) * lerp(0.68, 1.0, smoothstep(0.06, 0.30, h));
    Extinction = (cumulus * densityScale + cirrus * 0.00056) * horizonFade;
}
