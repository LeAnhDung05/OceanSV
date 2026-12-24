// Photorealistic Creek (Rich Pool/Riffle Depth Variation & Rock-Contact Foam), Thac May Waterfall & Soft Mist (v20)
float kind = Attrib.x;
float t = PhaseSeconds;
float2 uv = Coord;
float foam = Attrib.y;
float3 whitewater = float3(0.74, 0.83, 0.86);
float3 SurfaceColor = whitewater;
float3 Glow = float3(0.0, 0.0, 0.0);
float3 Slope = float3(0.0, 0.0, 1.0);
float Gloss = 0.24;
float Alpha = 0.68;

float travelV = kind < 0.5 ? Field.y : uv.y;
float2 track = float2(0.32 * uv.x + 0.013 * t, 0.47 * (travelV + t));
float2 trackDx = ddx(track);
float2 trackDy = ddy(track);

// Kind 4: Rainfall streaks
[branch] if (kind > 3.5)
{
    SurfaceColor = float3(0.92, 0.97, 1.0);
    Glow = float3(0.76, 0.88, 0.96) * (0.42 + 0.58 * Beam);
    Alpha = Rainfall * 0.16 * foam * saturate(4.0 * uv.y * (1.0 - uv.y)) * (1.0 - abs(2.0 * uv.x - 1.0));
    Gloss = 0.72;
}
// Kind 3: Ballistic splash droplets
else if (kind >= 2.5)
{
    float2 cloud = uv - 0.5;
    float fade = saturate(1.0 - dot(cloud, cloud) * 4.0);
    Gloss = 0.14;
    Alpha = saturate(fade * fade * 0.92 * SprayScale) * smoothstep(0.0, 5.0, BottomZ - SurfaceZ);
}
else
{
    float2 p;
    if (kind < 0.5)
    {
        float2 recirculate = 0.0;
        [branch] if (abs(uv.y - 112.6) < 9.5)
        {
            float2 pool = float2(uv.x, uv.y - 112.6);
            [unroll] for (int cell = 0; cell < 2; ++cell)
            {
                float side = cell == 0 ? -1.0 : 1.0;
                float2 r = pool - float2(side * 1.97, side * 0.61);
                float falloff = exp2(-dot(r, r) * 0.77);
                float a = falloff * side * (2.68 + 0.4 * sin(1.07 * t + side));
                recirculate += float2(r.x * (cos(a) - 1.0) - r.y * sin(a), r.y * (cos(a) - 1.0) + r.x * sin(a));
            }
        }
        p = float2(uv.x, Field.y + t) + recirculate;
        p.x += 0.084 * sin(4.6 * p.y + uv.x * 3.2) + 0.046 * cos(3.3 * uv.x - 2.13 * t + uv.y);
        p.y += 0.089 * cos(5.1 * uv.x + 3.1 * p.y) + 0.041 * sin(p.y * 5.6 - 2.2 * uv.x);
        p *= float2(2.64, 1.83);
    }
    else if (kind < 1.5)
    {
        p = float2(uv.x * 13.5, (uv.y + t) * 10.2);
        p.x += 0.43 * sin(uv.y * 6.3 + uv.x * 7.0 + t * 1.36) + 0.29 * cos(uv.y * 16.0 + uv.x * 14.0 - t * 2.0);
        p.y += 0.13 * sin(uv.x * 32.0 + uv.y * 11.0 + t * 8.3);
    }
    else
    {
        p = uv * 3.4 + float2(foam + 0.18 * t, foam * 0.7 - 0.56 * t);
    }

    float detail = 0.0;
    float a = 0.53;
    [unroll] for (int i = 0; i < 4; ++i)
    {
        float2 f = frac(p);
        f = f * f * (3.0 - 2.0 * f);
        uint2 ij = uint2(int2(floor(p)));
        uint4 noiseBits = ij.x * 1597334677u + ij.y * 3812015801u + uint4(0u, 1597334677u, 3812015801u, 1114383182u);
        noiseBits ^= noiseBits >> 16;
        noiseBits *= 2246822519u;
        noiseBits ^= noiseBits >> 13;
        noiseBits *= 3266489917u;
        noiseBits ^= noiseBits >> 16;
        float4 hh = float4(noiseBits >> 8) * (1.0 / 16777216.0);
        detail += a * lerp(lerp(hh.x, hh.y, f.x), lerp(hh.z, hh.w, f.x), f.y);
        p = p * 2.037 + float2(0.16, -0.18) * t;
        a *= 0.51;
    }

    if (kind < 1.5)
    {
        float4 bubbleMap = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, track, trackDx, trackDy);
        float2 rate = clamp(float2(ddx(detail), ddy(detail)) * 6.0, -0.44, 0.44);

        // Kind 0: Mountain creek & plunge pool surface (clear shallow riffles + deep emerald pools + frothy rock collars)
        if (kind < 0.5)
        {
            float path = max(0.0, (BottomZ - SurfaceZ) * 0.01);
            float depth = min(Field.x, path * max(0.14, abs(Gaze.z)));
            float shoal = 1.0 - smoothstep(0.035, 0.36, path);
            float rockEdge = (1.0 - smoothstep(0.02, 0.24, path)) * smoothstep(0.01, 0.08, Field.x);
            float shallow = 1.0 - smoothstep(0.03, 0.38, depth);
            float transit = Field.y + t;
            float2 ripple = 0.0;
            float rings = 0.0;
            [branch] if (FootPower > 0.0001 || LastPower > 0.0001)
            {
                [unroll] for (int j = 0; j < 2; j++)
                {
                    float2 diff = XY - (j == 0 ? float2(FootX, FootY) : float2(LastX, LastY));
                    float age = j == 0 ? FootAge : LastAge;
                    float power = j == 0 ? FootPower : LastPower;
                    diff.x -= 0.38 * age;
                    float dist = length(diff);
                    float delta = dist - age * 1.32;
                    float crest = exp2(-44.0 * delta * delta) * power * saturate(1.0 - age * 0.72);
                    ripple += float2(diff.y, -diff.x) / max(0.03, dist) * (0.46 * crest * cos(39.0 * delta));
                    rings += crest * smoothstep(0.47, 0.94, detail + 0.33 * sin(39.0 * delta));
                }
            }
            float shear = smoothstep(0.055, 0.79, foam);
            float phase = uv.x * 5.8 + transit * 6.04 + detail * 4.6;
            float2 chop = float2(sin(phase) + 0.57 * cos(13.8 * transit + uv.x * 4.9),
                                 cos(7.4 * transit - uv.x * 6.2 + detail * 5.8));
            float2 gradient = (chop * (0.032 + 0.095 * shear) + rate * (0.072 + 0.195 * shear) + ripple);
            float2 seamUV = float2(uv.x * 11.0 + 2.3 * detail, transit * 2.84 - 0.81 * detail);
            float seam = sin(seamUV.x + 1.19 * cos(seamUV.y) + 0.48 * sin(1.36 * seamUV.y));
            float drift = smoothstep(0.03, 0.17, depth) * (1.0 - smoothstep(0.25, 0.69, depth));
            gradient += float2(seam, 0.55 * chop.x) * (0.025 + 0.060 * shear) * drift;
            float fresnel = pow(1.0 - saturate(abs(dot(Gaze, normalize(float3(gradient.yx, 1.0))))), 4.2);
            float fold = 0.5 + 0.5 * sin(4.1 * uv.x + 1.72 * transit + 4.56 * detail);
            float fleck = smoothstep(0.571, 0.85, detail + 0.103 * fold + 0.034 * chop.x);
            float churn = smoothstep(0.30, 0.82, foam + 0.166 * chop.y) * smoothstep(0.32, 0.73, detail);
            float broken = smoothstep(-0.51, 0.57, sin(15.0 * transit + chop.x * 2.8 + 11.0 * uv.x) + 0.8 * chop.y);
            float2 spindrift = float2(uv.x * 26.0 + 0.97 * chop.y, transit * 9.0 - 2.3 * detail);
            float strands = abs(sin(spindrift.x + 1.37 * cos(spindrift.y) + 2.86 * detail));
            float bubbles = (1.0 - smoothstep(0.016, 0.28, strands)) * smoothstep(0.4, 0.77, detail + 0.21 * broken);
            float lace = saturate((0.27 + 0.36 * broken) * churn + (0.37 + 0.29 * broken) * fleck * shear + 0.69 * rings + 0.43 * shear * bubbles);
            gradient += float2(chop.y, -chop.x) * (0.030 + 0.042 * shear) * sin(12.0 * transit + 4.36 * detail);

            float2 offset = float2(uv.x + 0.19 * sin(uv.y + 2.4 * t), uv.y - 115.2);
            float radius = length(offset);
            float reach = exp2(-radius * radius * 0.084) * smoothstep(0.07, 0.32, depth);
            float ringPhase = radius * 13.4 - 19.7 * t + 3.72 * detail;
            gradient += offset.yx / max(0.1, radius) * reach * (0.117 * cos(ringPhase) + 0.051 * cos(1.67 * ringPhase));
            float aeration = reach * smoothstep(0.41, 0.79, detail + 0.115 * cos(ringPhase)) * (0.22 + 0.92 * shear);
            lace = saturate(lace * (0.83 + 0.19 * fold) + 0.65 * aeration);

            float laceEdge = 1.0 - smoothstep(0.021, 0.23, abs(seam - 0.45 * chop.y));
            lace = saturate(lace * (0.81 + 0.19 * reach) + shear * drift * laceEdge * (0.17 + 0.34 * fleck));
            float wakeLine = sin(17.3 * uv.x + 2.3 * chop.x + 3.41 * detail + 0.67 * sin(transit * 4.5));
            float bankEdge = 1.0 - smoothstep(0.14, 0.7, abs(wakeLine));
            float threadMask = smoothstep(0.48, 0.83, detail + 0.17 * chop.y) * shear;
            lace = saturate(lace * (0.78 + 0.19 * broken + 0.2 * reach) + 0.39 * bankEdge * threadMask);
            gradient += float2(wakeLine, cos(33.0 * transit + 4.6 * detail)) * (0.018 + 0.048 * shear) * (0.51 + 0.49 * fleck);

            // Enhanced whitewater collar wherever moving creek water strikes emergent boulders
            float crestBand = smoothstep(0.045, 0.14, depth) * (1.0 - smoothstep(0.16, 0.31, depth));
            float bubblesAtRock = smoothstep(0.34, 0.76, detail + 0.14 * chop.y + 0.16 * broken + 0.24 * bubbleMap.g) * (0.45 + 0.55 * shear);
            lace *= 0.60 + 0.34 * shear + 0.12 * reach;
            lace = saturate(lace + (0.48 * shoal + 0.68 * rockEdge + 0.20 * crestBand) * bubblesAtRock);
            float eddy = saturate(0.46 + 0.27 * chop.x + 0.26 * chop.y + 0.22 * wakeLine);
            lace *= 1.0 - 0.34 * eddy * (1.0 - reach) * (1.0 - shoal) * (1.0 - rockEdge);

            float boil = reach * smoothstep(0.50, 0.90, foam) * smoothstep(0.22, 0.64, detail + 0.14 * fold);
            float sprayMask = saturate(0.62 * bubbleMap.r + 0.42 * bubbleMap.g + 0.37 * bubbleMap.a);
            lace = lerp(lace, 1.0, boil * (0.60 + 0.40 * sprayMask));
            lace *= saturate(0.94 + 0.35 * sprayMask - 0.38 * bubbleMap.b);
            gradient += float2(bubbleMap.a - 0.5, bubbleMap.b - 0.32) * (0.026 + 0.064 * boil + 0.045 * rockEdge);
            gradient *= 0.88 + 0.18 * shear;

            // Richer mountain-creek color variation: clear olive-amber shallow riffles -> deep jade plunge pools
            float sediment = 1.0 - exp(-1.55 * depth);
            float poolVar = 0.5 + 0.5 * sin(uv.y * 0.42 + uv.x * 0.95);
            float3 shallowTone = lerp(float3(0.052, 0.125, 0.072), float3(0.028, 0.135, 0.105), poolVar);
            float3 deepPool = lerp(float3(0.004, 0.048, 0.042), float3(0.006, 0.068, 0.058), reach);
            float3 clearWater = lerp(shallowTone, deepPool, sediment);
            float3 sky = float3(0.095, 0.155, 0.185) * fresnel + float3(0.012, 0.048, 0.028) * fold * fold;
            SurfaceColor = lerp(clearWater * (0.72 + 0.42 * detail) + sky, whitewater * 0.96, lace);
            float3 sunRay = float3(SunNorth, SunEast, SunHeight);
            float glint = pow(saturate(dot(reflect(-Gaze, normalize(float3(gradient.yx, 1.0))), sunRay)), 190.0);
            SurfaceColor += Beam * glint * float3(0.64, 0.56, 0.38) * (1.0 - lace);
            SurfaceColor += float3(0.004, 0.042, 0.036) * reach * (1.0 - lace);
            Slope = normalize(float3(gradient * 1.12, 1.0));
            Gloss = lerp(0.055 + 0.035 * detail, 0.46, lace);

            float waterLens = abs(chop.x + 0.64 * chop.y + 0.63 * sin(9.5 * transit - 11.6 * uv.x));
            SurfaceColor += float3(0.052, 0.105, 0.058) * (1.0 - smoothstep(0.024, 0.23, waterLens)) * shallow * (1.0 - lace) * Beam;
            // Clearer quiet shallows so submerged wet dark stones read richly through the water, opaque whitewater on ripples/rock impacts
            Alpha = saturate((0.038 + 0.24 * sediment) / max(0.3, WaterClarity) + 0.38 * fresnel + 0.92 * lace + 0.14 * rings);
            Alpha *= smoothstep(0.0, 0.038, depth) * smoothstep(0.0, 0.065, path);

            [branch] if (Rainfall > 0.0001)
            {
                float2 grid = XY * 2.24;
                float2 rp = frac(grid) - 0.5;
                float age = frac(PhaseSeconds * 2.5 + frac(sin(dot(floor(grid), float2(13.17, 79.1))) * 4333.21));
                float crest = Rainfall * (1.0 - age) * exp2(-259.0 * pow(abs(length(rp) - 0.47 * age), 2.0));
                Slope = normalize(Slope + float3(rp.y, -rp.x, 0.0) * crest);
                Alpha = saturate(Alpha + 0.083 * crest);
            }
        }
        // Kind 1: Thac May falling waterfall ribbons & aerated spray sheets
        else
        {
            float flight = -uv.y;
            float broken = smoothstep(0.32, 2.18, flight);
            float bead = 0.5 + 0.5 * sin((uv.y + t) * 131.0 + 19.14 * detail + uv.x * 47.0);
            float burst = 0.5 + 0.5 * sin((uv.y + t) * 16.1 + Field.x + 4.2 * detail);
            float fibre = 0.5 + 0.5 * sin(74.0 * uv.x + 6.0 * detail + 1.3 * sin(11.0 * uv.x + 4.6 * (t + uv.y)));
            float billow = 0.5 + 0.5 * sin(25.0 * (uv.y + t) + 4.1 * detail + uv.x * 5.2);
            float veil = saturate(detail + 0.19 * (fibre - 0.5) + 0.11 * broken + 0.15 * (billow - 0.5));
            float froth = smoothstep(0.24, 0.76, veil + 0.14 * broken);
            float air = smoothstep(0.06 + 0.18 * broken, 0.42 + 0.15 * broken, veil + 0.071 * sin(21.0 * uv.x + 0.9 * t));

            SurfaceColor = lerp(float3(0.058, 0.225, 0.220), float3(0.84, 0.90, 0.94) * (0.58 + 0.52 * detail + 0.24 * fibre + 0.22 * billow), froth);
            Slope = normalize(float3(0.22 * sin(uv.x * 23.0 + 8.0 * detail + 0.88 * t) + rate.x, 0.41 * rate.y, 1.0));
            Gloss = 0.09 + 0.36 * froth;
            SurfaceColor *= 0.84 + 0.22 * bead + 0.13 * burst;

            float torn = lerp(1.0, smoothstep(0.31, 0.64, veil + 0.05 * fibre), broken * 0.94);
            torn *= 1.0 - 0.36 * smoothstep(1.84, 2.29, flight);
            torn *= 1.0 - broken * 0.44 * (1.0 - burst) * (1.0 - bead);
            float pulse = 0.5 + 0.5 * sin((uv.y + t) * 4.7 + 1.67 * Field.x + detail * 3.1);
            float gap = smoothstep(0.17, 0.58, detail + 0.176 * pulse + 0.086 * burst);
            SurfaceColor *= lerp(float3(0.65, 0.83, 0.85), float3(1.02, 1.00, 0.98), 0.44 * froth + 0.56 * broken);

            float cascade = uv.x * 147.0 + 2.27 * sin((uv.y + t) * 4.6 + Field.x) + 7.43 * detail;
            float sprayThread = pow(saturate(0.5 + 0.5 * sin(cascade)), 4.0);
            float strands = lerp(0.69 + 0.32 * fibre, 0.51 + 0.49 * burst + 0.34 * sprayThread, broken);
            SurfaceColor *= float3(1.10, 1.04, 0.98) * (0.94 + 0.21 * sprayThread + 0.11 * burst);
            Alpha = saturate(foam * air * (0.44 + 0.55 * froth) * torn * (0.50 + 0.51 * gap) * strands);

            float travelTime = t + uv.y;
            float vein = uv.x * 18.3 + 0.84 * sin(4.3 * travelTime + Field.x) + 0.54 * sin(uv.x * 7.0 + travelTime * 6.6);
            float thread = exp2(-8.7 * abs(sin(vein + 2.04 * detail)));
            float burstEdge = smoothstep(0.31, 0.79, detail + 0.16 * billow - 0.13 * burst);
            Alpha *= lerp(0.93, 1.0, air) * (0.7 + 0.3 * burstEdge + 0.26 * thread);
            Alpha += foam * (0.16 * broken * sprayThread * gap + 0.29 * thread * burstEdge) * (1.0 - Alpha);
            SurfaceColor *= 0.91 + 0.095 * burstEdge + 0.19 * thread;

            float bank = uv.x * 9.7 + 1.31 * sin(uv.x * 4.1 + Field.x) + 0.78 * sin(3.15 * travelTime + 0.6 * Field.x);
            float tongue = smoothstep(-0.68, 0.77, cos(bank + 1.37 * detail));
            float shred = broken * smoothstep(0.22, 0.81, detail + 0.15 * burst + 0.15 * thread);
            float density = lerp(0.46, 1.23, tongue) * (0.79 + 0.27 * shred + 0.22 * fibre);
            Alpha = saturate(Alpha * lerp(0.95, density, smoothstep(0.04, 0.98, flight)) + foam * shred * (0.068 + 0.16 * sprayThread) * (1.0 - Alpha));
            SurfaceColor *= lerp(float3(0.77, 0.89, 0.93), float3(1.12, 1.09, 1.03), tongue);

            float sprayRibbon = sin(31.0 * uv.x + 2.17 * detail + 1.84 * sin(9.2 * uv.x + 3.6 * travelTime));
            float diffuseJet = smoothstep(0.43, 0.86, detail + 0.15 * sprayRibbon - 0.12 * fibre);
            float silver = pow(saturate(0.5 + 0.5 * sprayRibbon), 5.0) * smoothstep(0.24, 0.60, veil);
            float prismatic = Beam * pow(saturate(dot(-Gaze, float3(SunNorth, SunEast, SunHeight))), 2.2);
            float loose = broken * gap * foam;
            Alpha = saturate(Alpha * (0.78 + 0.22 * diffuseJet + 0.15 * silver) + loose * (0.13 * diffuseJet + 0.09 * silver) * (1.0 - Alpha));
            SurfaceColor *= lerp(float3(0.70, 0.88, 0.92), float3(1.15, 1.12, 1.10), saturate(0.6 * diffuseJet + 0.32 * burst + 0.23 * silver));
            SurfaceColor += float3(0.34, 0.29, 0.21) * prismatic * silver;

            float above = Field.y + 0.114 * (detail - 0.48) + 0.071 * burst;
            float impact = 1.0 - smoothstep(0.0, 1.15, above);
            float jetCore = smoothstep(0.19, 0.83, 0.57 * thread + 0.59 * froth + 0.22 * burst);
            float brokenThread = smoothstep(0.35, 0.77, bubbleMap.r + 0.26 * bubbleMap.g + 0.11 * burst);
            float splitJet = broken * (0.19 + 0.71 * brokenThread + 0.12 * fibre);
            SurfaceColor = lerp(SurfaceColor, whitewater * (0.88 + 0.34 * bead), splitJet * 0.30);
            Alpha *= 0.89 + 0.21 * brokenThread;
            float gaps = broken * (1.0 - jetCore) * (1.0 - impact);
            Alpha *= 1.0 - 0.31 * gaps;

            float splashMist = saturate(0.78 * impact + 0.24 * burst) * impact * gap;
            Alpha += 0.34 * splashMist * (1.0 - Alpha) * saturate(SprayScale);
            SurfaceColor += float3(0.22, 0.24, 0.23) * splashMist;
            Alpha *= smoothstep(-0.015, 0.165, above);
            Alpha *= smoothstep(0.0, 12.0, BottomZ - SurfaceZ);
            SurfaceColor = lerp(SurfaceColor, whitewater * (0.90 + 0.42 * detail), impact * 0.58);
            Gloss = lerp(Gloss, 0.34, thread);
        }
    }
    // Kind 2: Volumetric-feel soft waterfall mist plumes
    else
    {
        float2 cloud = uv - 0.5;
        float fade = saturate(1.0 - dot(cloud, cloud) * 4.0);
        float waft = sin(7.5 * uv.y + foam + 0.64 * t) + 0.55 * sin(7.0 * uv.x + foam * 2.0 - 1.45 * t);
        float radius = length(cloud) * 1.88 + 0.24 * (0.48 - detail) + 0.07 * waft;
        fade *= 1.0 - smoothstep(0.26, 0.99, radius);
        fade *= 0.62 + 0.48 * smoothstep(0.20, 0.80, detail + 0.22 * waft);
        float incidence = saturate(dot(-Gaze, float3(SunNorth, SunEast, SunHeight)));
        float shine = pow(incidence, 3.2) * Beam;
        float rimGlow = pow(1.0 - saturate(length(cloud) * 1.6), 1.5);
        SurfaceColor = float3(0.86, 0.91, 0.96) * (0.72 + 0.58 * detail) + float3(0.78, 0.62, 0.36) * shine * (0.55 + 0.45 * rimGlow);
        float curl = sin(cloud.x * 14.0 + 3.2 * detail - 0.62 * t) + cos(cloud.y * 17.0 + waft * 1.65 - 0.9 * t);
        fade *= (1.0 + 0.58 * shine) * (0.72 + 0.38 * smoothstep(-0.92, 1.20, curl));
        Gloss = 0.88;
        float plume = smoothstep(0.14, 0.82, detail + 0.24 * fade);
        Alpha = fade * (0.065 + 0.58 * plume) * SprayScale * lerp(0.28, 1.0, smoothstep(102.0, 111.0, -XY.x));
        Alpha = saturate(Alpha) * smoothstep(0.0, 115.0, BottomZ - SurfaceZ);
    }
}
