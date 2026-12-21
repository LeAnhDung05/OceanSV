// Photorealistic 3D Volumetric Tropical Cumulus & Trade-Wind Cirrus (UE 5.9 VolumetricCloud)
// Nubis-style weather coverage + inverted-ridged billow FBM + 3-octave high-frequency cauliflower erosion.
float3 posKm = WorldCM * 0.00001; // cm -> km
float h = saturate(NormAlt);
float t = GlobalWindVector.w;
float2 wind = GlobalWindVector.xy * (0.042 + 0.052 * GlobalWindVector.z);

// Gentle horizontal wind shear with altitude so cumulus towers lean naturally with trade winds
float2 shearXY = posKm.xy - wind * t - wind * (h * 1.15);

// Smooth radial horizon fade so distant clouds blend naturally into Aerial Perspective
float radialKm = length(posKm.xy);
float horizonFade = 1.0 - smoothstep(52.0, 118.0, radialKm);

// 2D Weather Coverage Map (scenic open tropical blue-sky windows + dramatic cumulus streets)
float2 wUV0 = shearXY * 0.078 + float2(1.7, -2.3);
float2 wUV1 = float2(0.819 * shearXY.x - 0.574 * shearXY.y, 0.574 * shearXY.x + 0.819 * shearXY.y) * 0.165;
float w0 = 0.5 + 0.28 * sin(wUV0.x * 2.4 + 1.1 * cos(wUV0.y * 2.1)) + 0.22 * cos(wUV0.y * 2.7 - 0.9 * sin(wUV0.x * 1.8));
float w1 = 0.5 + 0.30 * sin(wUV1.x * 3.1 - 0.8 * sin(wUV1.y * 2.9)) + 0.20 * cos(wUV1.y * 3.5 + 1.2 * cos(wUV1.x * 2.2));
float weatherRaw = saturate(w0 * 0.62 + w1 * 0.38);
float coverBias = saturate(0.32 + 0.42 * Cloudiness);
float weather = smoothstep(0.56 - 0.34 * coverBias, 0.92 - 0.14 * coverBias, weatherRaw);

// 3-octave 3D inverted-ridged ("billow") macro shape for rounded puffy cumulus domes
float3 q = float3(shearXY * 0.27, h * 1.55);
q += float3(0.28 * sin(q.y * 1.6 + 0.5), 0.28 * cos(q.x * 1.5 - 0.7), 0.10 * sin(q.x - q.y));
float macroBillow = 0.0;
float amp = 0.56;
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
    // Inverted ridge creates puffy Worley-like rounded lobes instead of soft blobs
    float billow = 1.0 - abs(v * 2.0 - 1.0);
    macroBillow += amp * lerp(v, billow, 0.72);
    q = q * 2.07 + float3(11.3, -7.9, 4.7);
    amp *= 0.48;
}

// Vertical cumulus profile: flat humid condensation floor + taller towers where weather is dense
float cloudTop = lerp(0.36, 0.84, weather * (0.55 + 0.45 * coverBias));
float heightGrad = smoothstep(0.02, 0.13, h) * (1.0 - smoothstep(cloudTop * 0.62, cloudTop, h));
float baseDensity = saturate((macroBillow * heightGrad * (0.55 + 0.75 * weather) - (0.34 - 0.16 * weather)) * 3.4);

// 3-octave crisp high-frequency 3D cauliflower erosion (carves sunlit puffs & torn edges)
float detailErode = 0.0;
float damp = 0.58;
float3 dpos = float3(shearXY * 1.15 - wind * t * 0.25, h * 4.4);
[unroll] for (int j = 0; j < 3; ++j)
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
    dpos = dpos * 2.22 + float3(-8.3, 12.7, 5.1);
    damp *= 0.46;
}

// Sculpt crisp cauliflower turrets near tops while keeping wispy curling edges near bases
float erodeMask = lerp(detailErode, 1.0 - detailErode, smoothstep(0.08, 0.42, h));
float erosionStrength = (0.34 + 0.44 * pow(1.0 - baseDensity, 0.8)) * lerp(0.55, 0.95, h);
float cumulus = saturate((baseDensity - erodeMask * erosionStrength) / max(0.25, 1.0 - erosionStrength * 0.65));
// Sharpen cloud silhouettes cleanly (no mushy low-density cotton fog around clouds)
cumulus = smoothstep(0.06, 0.58, cumulus);

// High-altitude feathery tropical trade-wind cirrus filaments (h = 0.78..0.96)
float2 cirrusUV = float2(dot(posKm.xy, float2(0.86, 0.51)) * 0.055, dot(posKm.xy, float2(-0.51, 0.86)) * 0.26) - wind * t * 0.40;
float cirrusStreak = 0.5 + 0.30 * sin(cirrusUV.x * 4.8 + 2.2 * sin(cirrusUV.y * 2.6))
                   + 0.20 * cos(cirrusUV.y * 7.4 - cirrusUV.x * 2.5 + 1.1 * sin(cirrusUV.x * 9.0));
float cirrusBand = smoothstep(0.76, 0.86, h) * (1.0 - smoothstep(0.89, 0.97, h));
float cirrus = cirrusBand * smoothstep(0.62 - 0.12 * Cloudiness, 0.94, cirrusStreak) * 0.24;

// Crisp optical density & luminous white scattering albedo (SkyAtmosphere + Sun physically colorize dawn/noon/sunset)
float Extinction = (cumulus * (0.022 + 0.012 * Cloudiness) + cirrus * 0.0038) * horizonFade;
float3 Albedo = lerp(float3(0.90, 0.92, 0.96), float3(0.99, 0.995, 1.0), smoothstep(0.04, 0.55, h));
