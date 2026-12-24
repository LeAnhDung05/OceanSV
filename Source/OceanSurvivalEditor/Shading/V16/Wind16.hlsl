float2 Field = WorldCM.xy * 0.01;
// Global wind vector + elastic plant sway + interactive player grass/fern parting (PerfFab T4).
float flex = min(1.66, Growth.x * PlantScale);
float tip = saturate(Attrib.y);
if (flex == 0.0 && tip == 0.0) return float3(0.0, 0.0, 0.0);

float t = PhaseSeconds;
float2 windDir = float2(WindX, WindY);
float along = dot(Field, windDir);
float across = dot(Field, float2(-WindY, WindX));

float wave = sin(0.183 * along - 0.91 * t + 0.38 * sin(across * 0.23 - 0.52 * t));
float gust = 0.61 + 0.24 * wave + 0.15 * sin(0.31 * across + 0.136 * along - 1.82 * t);
float phase = Growth.y + AnchorPhase + 0.32 * along - 2.37 * t;
float bend = flex * (0.27 + 0.73 * gust) * (0.61 + 0.63 * sin(phase) + 0.19 * sin(0.51 * phase + 1.6));
float whip = tip * (0.23 + 0.77 * gust);
float flutter = sin(2.7 * along - 6.36 * t + 1.35 * sin(across * 1.7 + t * 2.49));
float reach = 21.0 * bend + whip * (5.47 * wave + 2.1 * flutter);
float side = 5.1 * flex * cos(0.74 * phase) + whip * 3.3 * sin(phase + across * 0.89);

float undergrowth = smoothstep(8.5, 10.0, Attrib.x) * (1.0 - smoothstep(11.0, 12.0, Attrib.x));
float run = sin(1.64 * along + 0.72 * sin(1.14 * across) - 3.76 * t);
float brush = undergrowth * tip * flex * smoothstep(0.06, 0.91, run);
reach += brush * 6.8;
side += brush * 3.4 * cos(0.89 * across - 0.57 * t);

float3 windWPO = BreezeScale * (0.27 + 1.51 * Gale) * float3(
    WindX * reach - WindY * side,
    WindY * reach + WindX * side,
    -flex * 1.16 * abs(bend) + whip * (3.61 * flutter + 1.3 * sin(2.36 * phase)));

// Interactive Foliage Parting (Spec 4.4) - branch-guarded when player is disabled or > BendRadius away (99.9% of vertices!)
float3 bendWPO = float3(0.0, 0.0, 0.0);
[branch] if (PlayerLocation.w > 0.0001 && tip > 0.0001)
{
    float3 toVert = WorldCM - PlayerLocation.xyz;
    float radius = max(1.0, BendRadius);
    float distSq = dot(toVert, toVert);
    [branch] if (distSq < radius * radius)
    {
        float dist = sqrt(distSq);
        float rawMask = (1.0 - saturate(dist / radius)) * saturate(PlayerLocation.w);
        float pushMask = rawMask * rawMask * (3.0 - 2.0 * rawMask);
        float xyLen = length(toVert.xy);
        float2 pushDir = xyLen > 0.001 ? (toVert.xy / xyLen) : float2(1.0, 0.0);

        float lowFrond = smoothstep(0.5, 1.2, Attrib.x) * (1.0 - smoothstep(1.5, 2.0, Attrib.x))
                       * (1.0 - smoothstep(110.0, 235.0, WorldCM.z - PlayerLocation.z));
        float bendWeight = tip * max(undergrowth, lowFrond * 0.72);
        bendWPO = float3(pushDir * (pushMask * BendStrength), -(pushMask * BendDown)) * bendWeight;
    }
}

// Subtle natural static organic trunk curvature on tall palms & forest trees (identical on trunk & canopy, pinned at root!)
float3 organicBend = float3(0.0, 0.0, 0.0);
float tallTree = smoothstep(0.14, 0.36, Growth.x);
[branch] if (tallTree > 0.001)
{
    float archAngle = AnchorPhase * 7.31 + 1.17;
    float2 archDir = float2(cos(archAngle), sin(archAngle));
    float hNorm = saturate((Growth.x - 0.12) * 1.25);
    float archAmp = (0.45 + 0.55 * frac(abs(AnchorPhase * 3.19))) * PlantScale;
    float bow = (hNorm * hNorm * 32.0 + sin(hNorm * 3.14159) * 12.0) * archAmp * tallTree;
    organicBend = float3(archDir * bow, -hNorm * hNorm * 4.2 * archAmp * tallTree);
}

return windWPO + bendWPO + organicBend;
