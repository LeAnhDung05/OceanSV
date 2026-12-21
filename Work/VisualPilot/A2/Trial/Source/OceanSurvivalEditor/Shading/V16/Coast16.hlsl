// Photorealistic Coastal Terrain, Ultra Micro-Detail Ground, Glossy Wet Sand, Volcanic Strata & RVT Source (v18)
float heightM = Attrib.x;
float2 p = Coord * 2.4;
float variation = sin(p.x * 0.81 + sin(p.y * 0.67)) * 0.11 + sin(p.y * 2.14 + 0.5 * p.x) * 0.08;
float shade = 0.91 + 0.040 * sin(p.y * 0.73 + p.x * 0.54) + 0.026 * cos(p.y * 1.81 - p.x * 0.75);
float forest = smoothstep(1.87, 3.42, heightM + variation + SandTint.g * 0.27);
float highland = smoothstep(274.0, 321.0, -p.x);
float cliff = (1.0 - smoothstep(0.52 + 0.17 * highland, 0.84 + 0.104 * highland, Attrib.y)) * forest;
float AmbientOcc = 1.0;

// Dynamic oscillating wet sand band around waterline (BaseColor * 0.45, Roughness 0.85 -> 0.12)
float swashPulse = 0.13 * sin(PhaseSeconds * 0.82 + p.y * 0.42 + p.x * 0.18)
                 + 0.07 * cos(PhaseSeconds * 0.51 - p.x * 0.36);
float band = 0.52 + 0.18 * Gale + swashPulse + 0.08 * sin(0.89 * p.y - 0.57 * p.x) + 0.09 * variation;
float dampMargin = heightM + variation * 0.36 + 0.055 * (SandTint.r - 0.41);
float wet = 1.0 - smoothstep(0.02, band + 0.32, dampMargin);
float wetGlaze = 1.0 - smoothstep(-0.04, band * 0.78 + 0.10, dampMargin);
float salt = smoothstep(0.26, 0.75, 0.58 * SandRough.r + 0.61 * SandTint.r + 0.22 * variation);
wet *= 0.90 + 0.10 * salt;

// Warm sunlit coral/quartz sand
float3 beach = SandTint * float3(1.36, 1.24, 1.02) + float3(0.072, 0.056, 0.034);
float reef = Region.x * (1.0 - smoothstep(-1.38, -0.21, heightM));
float3 shell = SandTint * float3(1.22, 1.27, 1.23) + float3(0.146, 0.125, 0.093);
beach = lerp(beach, shell, Region.x);

float2 fissure = p * float2(0.325, 0.266) + heightM * float2(0.039, -0.053);
float2 lagoon = p * 0.11 + float2(0.23 * sin(0.256 * p.y + 0.04 * p.x), 0.33 * cos(0.18 * p.x - 0.06 * p.y));
fissure = lerp(fissure, lagoon, reef);
float4 outcrop = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, fissure * 0.133, ddx(fissure) * 0.133, ddy(fissure) * 0.133);
float rockField = saturate(outcrop.r * 1.1 - 0.056 + 0.089 * (outcrop.b - 0.35));
float aggregate = smoothstep(0.31, 0.68, rockField + 0.16 * RockTint.g - 0.05);
beach = lerp(beach, RockTint * float3(0.34, 0.398, 0.42) + 0.036, Region.y * (0.62 + 0.36 * aggregate));
float3 coralBed = RockTint * float3(0.232, 0.294, 0.168) + float3(0.013, 0.015, 0.006);
beach = lerp(beach, coralBed, reef * aggregate);

float canopyDistance = smoothstep(0.046, 0.32, length(fwidth(p)));
shade = lerp(shade, 0.84 + 0.22 * rockField, canopyDistance);
float3 dune = lerp(float3(0.53, 0.41, 0.26), float3(0.64, 0.56, 0.45), Region.x);
beach = lerp(beach, dune * (0.78 + 0.38 * rockField), 0.76 * canopyDistance * (1.0 - Region.y) * (1.0 - reef));

float3 floorTint = SoilTint * lerp(float3(0.56, 0.52, 0.31), float3(0.14, 0.31, 0.088), canopyDistance);
float runnels = smoothstep(0.24, 0.69, rockField + 0.12 * RockTint.g);

// Volcanic strata, Thac May wet seepage & World-Aligned Cliff Moss
float fallsNear = 1.0 - smoothstep(10.0, 44.0, length(p - float2(-115.0, -74.0)));
float moss = smoothstep(0.36, 0.70, rockField + 0.30 * Attrib.y - 0.0014 * heightM + 0.22 * fallsNear);
float luma = dot(RockTint, float3(0.23, 0.68, 0.09));

float relief = rockField - 0.49;
float joint = p.x * 0.323 + p.y * 0.147 + heightM * 0.061 + relief * 0.72;
float fiss = abs(frac(joint + 0.19 * sin(0.5 * p.y + relief)) - 0.5);
float cleft = 1.0 - smoothstep(0.006, 0.048 + 0.021 * canopyDistance, fiss);
float strataBand = heightM * 0.42 - 0.032 * p.y + 0.068 * p.x + 0.36 * relief;
float bedding = heightM * 0.221 - 0.038 * p.y + 0.084 * p.x + 0.41 * relief;
float ledge = 1.0 - smoothstep(0.009, 0.054, abs(frac(bedding + 0.16 * sin(0.41 * p.y)) - 0.5));
float fineStrata = 1.0 - smoothstep(0.02, 0.12, abs(frac(strataBand) - 0.5));
float fracture = max(cleft, ledge * 0.86) * smoothstep(0.21, 0.62, rockField + 0.258 * Region.y);

float worldShelfMoss = smoothstep(0.42, 0.78, Attrib.y + 0.34 * ledge + 0.16 * fallsNear) * smoothstep(0.25, 0.72, rockField + 0.28 * fallsNear);
moss = saturate(moss * 0.78 + fracture * 0.32 * smoothstep(0.20, 0.65, Attrib.y) + worldShelfMoss * 0.62);

float karst = highland * smoothstep(0.5, 1.2, heightM);
float fluting = abs(frac(p.x * 0.19 - p.y * 0.34 + heightM * 0.019 + outcrop.r * 0.54) - 0.5);
float longCrack = (1.0 - smoothstep(0.007, 0.047, fluting)) * karst;
fracture = max(fracture, longCrack * (0.6 + 0.39 * runnels));
moss = saturate(moss + karst * (0.42 * ledge + 0.165 * runnels));
AmbientOcc *= 1.0 - 0.42 * cliff * fracture;

float seepStreak = smoothstep(0.32, 0.78, outcrop.r + 0.24 * sin(p.y * 1.4 + p.x * 0.9)) * saturate(fallsNear * 1.15 + BankMask.r * 0.85 + Moisture * 0.6);
float cliffWet = cliff * seepStreak * (1.0 - moss * 0.75);

float3 stone = lerp(RockTint * 0.44, luma * float3(0.34, 0.40, 0.46), 0.58 + 0.38 * Region.y);
stone *= 1.0 - 0.18 * fineStrata;
stone = lerp(stone, luma * float3(0.068, 0.165, 0.046), moss);
stone *= 0.52 + 0.71 * runnels;
stone *= lerp(float3(0.74, 0.87, 0.89), float3(1.25, 1.09, 0.89), smoothstep(0.29, 0.69, rockField + 0.084 * sin(0.25 * heightM)));
stone *= 1.0 - (0.52 - 0.21 * canopyDistance) * fracture;
stone *= lerp(1.0, 0.54, cliffWet);

beach = lerp(beach, luma * float3(0.23, 0.28, 0.32) * (0.49 + 0.86 * runnels), Region.y * 0.89);
float pocket = smoothstep(0.42, 0.76, rockField + 0.18 * sin(0.092 * p.x - 0.27 * p.y));
float strand = (1.0 - smoothstep(1.43, 2.74, heightM)) * (1.0 - reef);
float stones = strand * smoothstep(0.36, 0.76, rockField + Region.y * 0.22 + 0.23 * RockTint.r);
float wrack = strand * (1.0 - smoothstep(0.011, 0.196, abs(heightM - 0.64 - 0.26 * relief))) * pocket;
beach = lerp(beach, dune * 0.72, Region.y * (1.0 - pocket) * 0.66);
beach = lerp(beach, RockTint * float3(0.467, 0.46, 0.396), stones * (0.74 - 0.45 * canopyDistance));
beach = lerp(beach, float3(0.068, 0.062, 0.021) * (0.61 + 0.62 * rockField), wrack * (0.93 - 0.32 * canopyDistance));
forest = max(forest, Region.y * smoothstep(1.08, 2.46, heightM));

stone *= lerp(float3(1.0, 1.0, 1.0), float3(0.74, 0.873, 0.942), karst);
floorTint *= lerp(float3(1.0, 1.0, 1.0), float3(0.84, 0.94, 0.76), highland);
float3 dry = lerp(lerp(beach, floorTint, forest), stone, cliff);
float flood = saturate(BankMask.r * (0.89 + 0.15 * RockTint.g));
float gravel = smoothstep(0.03, 0.91, BankMask.g + 0.18 * (SoilTint.g - 0.3));
dry = lerp(dry, RockTint * float3(0.34, 0.37, 0.29) + SoilTint * 0.055, gravel);
wet = max(wet, flood);

float canopy = 0.41 + 0.25 * sin(0.43 * p.x + 0.2 * heightM) + 0.25 * cos(0.49 * p.y + 0.23 * p.x);
dry *= 1.0 - 0.22 * forest * canopy * (1.0 - cliff);

float3 SurfaceColor = dry * shade * lerp(1.0, 0.45, wet);

// Underwater sand caustics (ocean & clear creek)
float caustics = abs(sin(8.7 * p.x + 1.82 * PhaseSeconds + sin(5.1 * p.y - PhaseSeconds)) +
                     cos(10.3 * p.y + PhaseSeconds + sin(6.27 * p.x)));
SurfaceColor *= 1.0 + (0.38 + 0.74 * reef) * (1.0 - smoothstep(0.0, 0.18, caustics)) * saturate(-heightM * 2.0) * exp(min(0.0, heightM * 0.42));

float focus = abs(sin(13.5 * p.x + 1.66 * PhaseSeconds + sin(6.84 * p.y - 0.83 * PhaseSeconds)) +
                  cos(12.1 * p.y + 1.28 * PhaseSeconds + sin(9.27 * p.x + 0.97 * PhaseSeconds)));
SurfaceColor = lerp(SurfaceColor, float3(0.029, 0.086, 0.064) * (0.58 + 0.92 * rockField) + RockTint * 0.134, BankMask.b * 0.61);
SurfaceColor *= 1.0 + 0.56 * (1.0 - smoothstep(0.0, 0.23, focus)) * BankMask.b;

// Normals with dual-scale 2K detail normal fusion, volcanic strata ledges & wet smoothing
float pxFoot = max(length(ddx(p)), length(ddy(p)));
float nearLand = 1.0 - smoothstep(0.011, 0.094, pxFoot);
float ultraNear = 1.0 - smoothstep(0.004, 0.036, pxFoot);

float3 Slope = normalize(lerp(lerp(SandBump, SoilBump, forest), RockBump, max(cliff, gravel)) * float3(0.76, 0.76, 1.0));
Slope = normalize(lerp(Slope, RockBump, stones * 0.65));
// Dual-scale 2K high-frequency normal detail injection (3.4x rotated scans -> crisp sub-cm micro-relief!)
float3 DetailNormal = lerp(lerp(SandBumpDetail, SoilBumpDetail, forest), RockBumpDetail, max(cliff, gravel * 0.85));
Slope = normalize(float3(Slope.xy + DetailNormal.xy * (0.48 * nearLand + 0.22 * ultraNear), Slope.z));
Slope = normalize(Slope + float3(cliff * (fracture * sign(frac(joint) - 0.5) * 0.22 + fineStrata * 0.11), 0.11 * cliff * ledge, 0.0));
Slope = normalize(lerp(Slope, float3(0.0, 0.0, 1.0), 0.66 * canopyDistance * (1.0 - forest) * (1.0 - reef)));
Slope = normalize(lerp(Slope, float3(0.0, 0.0, 1.0), wetGlaze * (1.0 - forest) * (1.0 - stones) * 0.44));

float dryRough = clamp(lerp(lerp(max(0.82, SandRough.r), SoilRough.r, forest), RockRough.r, max(cliff, gravel)), 0.46, 0.94);
float Gloss = lerp(dryRough, 0.22, wet);
Gloss = lerp(Gloss, 0.12, wetGlaze * (1.0 - forest) * (1.0 - stones));
Gloss = lerp(Gloss, 0.15, cliffWet * 0.90);
Gloss = lerp(Gloss, 0.86, cliff * moss * 0.85);

// Damp forest earth, puddles & micro-pebbles
float spots = sin(0.87 * p.x + 0.62 * sin(1.7 * p.y)) + cos(0.84 * p.y + sin(1.2 * p.x));
float mud = forest * (1.0 - 0.74 * Region.y) * saturate((0.34 + 0.23 * spots + 0.53 * gravel + 0.16 * Moisture) * (1.0 - cliff));
mud *= 1.0 - 0.82 * canopyDistance;
float low = smoothstep(0.83, 0.998, Attrib.y) * (1.0 - smoothstep(0.16, 0.52, MudRough.r + 0.091 * spots));
float pool = Moisture * low * mud;
Gloss = lerp(Gloss, 0.77, stones * 0.46 + cliff * fracture * 0.22 * (1.0 - cliffWet));
mud *= 1.0 - BankMask.b * 0.91;
SurfaceColor = lerp(SurfaceColor, MudTint * float3(0.73, 0.664, 0.61), mud);
SurfaceColor *= lerp(1.0, 0.68, Moisture);
Slope = normalize(lerp(Slope, MudBump, mud) * float3(1.0 - pool, 1.0 - pool, 1.0));
Gloss = lerp(lerp(Gloss, MudRough.r, mud), 0.15, Moisture * 0.74) * (1.0 - pool * 0.61);

float understory = forest * (1.0 - cliff) * (1.0 - canopyDistance) * (1.0 - BankMask.b);
float clay = smoothstep(0.27, 0.68, rockField + 0.09 * spots + 0.11 * SoilTint.b);
float loam = dot(SoilTint, float3(0.28, 0.57, 0.15));
float chips = smoothstep(0.32, 0.58, loam + 0.34 * RockTint.g) * understory;
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(1.27, 1.01, 0.87), clay * understory);
SurfaceColor = lerp(SurfaceColor, RockTint * float3(0.57, 0.397, 0.231), chips * 0.57);
float pockets = smoothstep(0.25, 0.54, rockField + 0.17 * relief) * gravel;
SurfaceColor *= 1.0 - 0.18 * pockets + 0.048 * understory;
Slope = normalize(lerp(Slope, RockBump, 0.31 * chips) * float3(ReliefScale, ReliefScale, 1.0));

// Multi-size tactile pebbles & contact AO pockets
float micro = 1.0 - smoothstep(0.006, 0.038, pxFoot);
float2 strata = float2(0.849 * p.x + 0.528 * p.y, -0.528 * p.x + 0.849 * p.y) * 12.6;
strata += 0.17 * float2(sin(6.0 * p.x + spots), cos(5.0 * p.y + relief));
float2 patch = floor(strata);
float3 h3 = frac(float3(patch.xyx) * float3(0.1031, 0.103, 0.0973));
h3 += dot(h3, h3.yzx + 33.33);
float3 fleck = frac((h3.xxy + h3.yzz) * h3.zyx);
float2 delta = (frac(strata) - 0.5 + 0.37 * (fleck.xy - 0.5)) * float2(1.0, 1.17 + 0.61 * fleck.z);
float radius = length(delta) / (0.088 + 0.185 * fleck.z);
float field = micro * saturate(gravel + 0.52 * understory + 0.68 * stones) * smoothstep(0.22, 0.71, fleck.x + 0.35 * rockField);
float pebble = field * (1.0 - smoothstep(0.58, 1.04, radius));
float contact = field * (1.0 - smoothstep(0.74, 1.32, radius));
SurfaceColor *= 1.0 - 0.38 * contact;
AmbientOcc *= 1.0 - 0.34 * contact;
float3 mineral = lerp(float3(0.061, 0.048, 0.031), float3(0.265, 0.214, 0.148), fleck.y) * (0.96 - 0.41 * wet);
SurfaceColor = lerp(SurfaceColor, mineral * (1.0 - 0.32 * radius), pebble);
Slope = normalize(Slope + float3(pebble * delta * 3.10, 0.0));
Gloss = lerp(Gloss, 0.62 - 0.42 * wet, pebble);

float growth = understory * smoothstep(0.38, 0.64, 0.29 * spots + 0.63 * SoilTint.g + 0.37 * RockTint.g - 0.31 * clay);
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(0.71, 1.13, 0.64), growth);

float crevice = cliff * nearLand * smoothstep(0.29, 0.74, RockRough.r + 0.16 * spots);
float oxide = understory * nearLand * smoothstep(0.29, 0.91, 0.63 * rockField + 0.48 * loam + 0.18 * spots);
float bankSand = nearLand * (1.0 - forest) * (1.0 - cliff);
float fineGrain = dot(SandBump.xy, float2(0.73, -0.68));
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(0.61, 0.654, 0.59), crevice);
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(1.24, 1.03, 0.86), oxide);
SurfaceColor *= 1.0 + bankSand * (0.34 * fineGrain + 0.045 - 0.16 * wet);

// Crisp wind-rippled beach sand grains & fine sub-cm circular sunlit quartz pinpoints (zero grid squares!)
float2 sandUV = p * 165.0;
float2 sandCell = floor(sandUV);
float2 sandFrac = frac(sandUV) - 0.5;
float sandSpark = frac(sin(dot(sandCell, float2(127.1, 311.7))) * 43758.5453);
float2 sandJitter = sandFrac + 0.34 * float2(frac(sandSpark * 13.7) - 0.5, frac(sandSpark * 29.3) - 0.5);
float sparkDot = 1.0 - smoothstep(0.04, 0.22, length(sandJitter));
float quartzGlint = ultraNear * bankSand * (1.0 - wet * 0.65) * (1.0 - stones) * smoothstep(0.86, 0.99, sandSpark) * sparkDot;
float windRipple = sin(p.x * 16.5 + p.y * 6.2 + 1.4 * sin(p.y * 2.4)) * bankSand * (1.0 - wet * 0.82) * (1.0 - stones);
SurfaceColor += float3(0.16, 0.14, 0.10) * quartzGlint;
Slope = normalize(Slope + float3(0.085 * windRipple, 0.032 * windRipple, 0.0));
Gloss = lerp(Gloss, 0.18, quartzGlint * 0.60);

float wetLine = bankSand * wet * (1.0 - stones) * smoothstep(-0.33, 0.04, heightM);
Gloss = lerp(Gloss, 0.12 + 0.08 * SandRough.r, wetLine * (0.58 + 0.42 * wetGlaze));
SurfaceColor += float3(0.024, 0.020, 0.012) * bankSand * (1.0 - wet * 0.55) * (1.0 - stones);
Slope = normalize(float3(Slope.xy * (1.0 + 0.24 * nearLand + 0.26 * oxide) + RockBump.xy * 0.34 * crevice, Slope.z));

float ribbon = heightM - 0.46 - 0.51 * relief - 0.155 * spots - 0.19 * variation;
float seam = (1.0 - smoothstep(0.027, 0.238, abs(ribbon))) * bankSand;
float grit = smoothstep(0.18, 0.54, fineGrain + 0.31 * SandRough.r);
float shellChips = seam * grit * (1.0 - stones);
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), float3(0.68, 0.55, 0.46), seam * (1.0 - grit));
SurfaceColor += shellChips * float3(0.24, 0.20, 0.14);
float warmShelf = (1.0 - Region.y) * bankSand * (1.0 - gravel);
SurfaceColor += float3(0.055, 0.034, 0.015) * warmShelf * (0.36 + 0.64 * salt);
Gloss = lerp(Gloss, 0.40, shellChips);
Slope = normalize(float3(Slope.xy * (1.0 + shellChips * 0.68), Slope.z));

float4 fines = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, p * 0.68, ddx(p) * 0.68, ddy(p) * 0.68);
float pebbles = bankSand * smoothstep(0.41, 0.75, fines.b + 0.28 * fines.a) * smoothstep(0.36, 0.68, outcrop.r + 0.23 * fines.r);
float glazeEdge = (1.0 - smoothstep(0.043, 0.141, abs(dampMargin - 0.202 - 0.21 * relief))) * bankSand;
SurfaceColor *= 1.0 - pebbles * 0.30 - glazeEdge * 0.12;
SurfaceColor += float3(0.16, 0.126, 0.081) * pebbles * fines.g;
Gloss = lerp(Gloss, 0.12, glazeEdge * 0.65);

float humidFloor = forest * (1.0 - cliff) * nearLand * smoothstep(0.34, 0.69, outcrop.r + 0.17 * fines.r);
float shelterMoss = smoothstep(0.28, 0.77, fines.r + 0.14 * fines.b + 0.15 * Moisture);
SurfaceColor *= lerp(float3(1.0, 1.0, 1.0), lerp(float3(1.16, 0.93, 0.74), float3(0.66, 0.87, 0.58), shelterMoss), humidFloor);
SurfaceColor *= 1.0 - 0.18 * cliff * outcrop.g * (1.0 - canopyDistance);
Slope = normalize(Slope + float3(fines.ba - float2(0.33, 0.5), 0.0) * (0.20 * pebbles + 0.14 * humidFloor));

// Ultra-sharp close-up forest floor: layered fallen leaves, fibrous rootlets, damp humus cavities & tufted moss
float closeForest = forest * (1.0 - cliff) * (1.0 - BankMask.b) * nearLand;
float2 rotMicro = float2(0.809 * p.x - 0.588 * p.y, 0.588 * p.x + 0.809 * p.y);
float4 microSoilA = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, p * 3.6, ddx(p) * 3.6, ddy(p) * 3.6);
float4 microSoilB = Texture2DSampleGrad(SurfAtlas, SurfAtlasSampler, rotMicro * 8.4, ddx(rotMicro) * 8.4, ddy(rotMicro) * 8.4);
float humusGrain = microSoilA.r * 0.52 + microSoilB.g * 0.48;
float microCrevice = smoothstep(0.16, 0.58, humusGrain);
float mossTuft = smoothstep(0.52, 0.82, microSoilA.g + 0.38 * microSoilB.r) * (0.45 + 0.55 * shelterMoss);
float fallenLeaf = smoothstep(0.64, 0.90, microSoilB.a + 0.24 * microSoilA.b);
// Fine surface rootlets winding across forest dirt
float rootWave = abs(sin(p.x * 5.8 + 1.6 * sin(p.y * 3.4) + 0.7 * microSoilA.r) + cos(p.y * 6.4 - 1.4 * cos(p.x * 2.9)));
float rootlet = ultraNear * closeForest * (1.0 - smoothstep(0.02, 0.11, rootWave)) * smoothstep(0.32, 0.72, microSoilA.b + 0.25 * rockField);

SurfaceColor *= lerp(1.0, 0.68 + 0.58 * microCrevice, closeForest * 0.82);
SurfaceColor = lerp(SurfaceColor, float3(0.048, 0.118, 0.032) * (0.68 + 0.64 * microSoilB.g), closeForest * mossTuft * 0.58);
SurfaceColor = lerp(SurfaceColor, float3(0.21, 0.138, 0.068) * (0.72 + 0.56 * microSoilA.r), closeForest * fallenLeaf * 0.52);
SurfaceColor = lerp(SurfaceColor, float3(0.16, 0.105, 0.058) * (0.75 + 0.45 * microSoilB.r), rootlet * 0.72);
float2 microGrad = float2(microSoilB.r - microSoilA.r, microSoilB.g - microSoilA.b) * 1.35;
Slope = normalize(Slope + float3(microGrad * closeForest * 0.58 + float2(rootlet * 0.28, -rootlet * 0.22), 0.0));
Gloss = lerp(Gloss, clamp(0.88 - 0.34 * microCrevice - 0.26 * Moisture, 0.30, 0.94), closeForest * 0.58);
Gloss = lerp(Gloss, 0.90, closeForest * mossTuft * 0.55);
AmbientOcc = saturate(AmbientOcc * lerp(1.0, 0.62 + 0.38 * microCrevice, closeForest * 0.72) * (1.0 - 0.26 * rootlet));

// Specular boost on glossy wet sand and wet waterfall cliffs for rich sky reflections
float SpecOut = lerp(0.42, 0.64, saturate(wetGlaze * (1.0 - forest) + cliffWet + quartzGlint * 0.5));
