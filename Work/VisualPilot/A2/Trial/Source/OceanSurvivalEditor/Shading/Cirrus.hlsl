// Fractal density with advected detail and a soft fade near the sky plane's edge.
float2 p=Coord*1.41+float2(.153*cos(Coord.y*3.),.16*sin(Coord.x*2.6))+PhaseSeconds*float2(-.009,.004);
// Track the projected sunlight in each noise octave. Differentiate the
// cubic interpolation in that direction without another set of samples.
float2 incident=float2(SunNorth,SunEast);
float density=0., sunSlope=0.;
float weight=.51;
[unroll] for(int i=0;i<6;i++)
{
    float2 cell=floor(p);
    float2 t=frac(p);
    float2 deriv=6.*t*(1.-t);
    t=t*t*(3.-2.*t);
    // Hash the four *integer* lattice corners. Neighbours must share
    // exactly the same bits even after Metal fuses floating point operations.
    uint2 ij=uint2(int2(cell));
    uint4 noiseBits=ij.x*1597334677u+ij.y*3812015801u+uint4(0u,1597334677u,3812015801u,1114383182u);
    noiseBits^=noiseBits>>16;
    noiseBits*=2246822519u;
    noiseBits^=noiseBits>>13;
    noiseBits*=3266489917u;
    noiseBits^=noiseBits>>16;
    float4 corners=float4(noiseBits>>8)*(1./16777216.);
    float2 slope=deriv*float2(lerp(corners.y-corners.x,corners.w-corners.z,t.y),
                              lerp(corners.z-corners.x,corners.w-corners.y,t.x));
    sunSlope+=weight*dot(incident,slope);
    incident=float2(incident.x*.805-incident.y*.59,incident.y*.805+incident.x*.59);
    density+=weight*lerp(lerp(corners.x,corners.y,t.x),lerp(corners.z,corners.w,t.x),t.y);
    p=float2(p.x*1.65-p.y*1.21,p.y*1.65+p.x*1.21);
    weight*=.519;
}
float3 sight=normalize(float3(Coord,.91));
float solarAngle=saturate(dot(sight,float3(SunNorth,SunEast,SunHeight)));
float forward=solarAngle*solarAngle;
forward*=forward;
float lowSun=1.-smoothstep(.05,.49,SunHeight);
float sunset=lowSun*smoothstep(-.15,.038,SunHeight);
float optical=density+.333*Cloudiness;
float shade=smoothstep(.53,.873,optical+.113*sunSlope);
float rimLight=(1.-smoothstep(.004,.107,abs(optical-.634)))*saturate(.54-.81*sunSlope+.63*forward);
float3 cool=lerp(float3(.67,.79,.94),float3(.24,.317,.461),Cloudiness);
float3 warm=lerp(float3(2.61,2.58,2.48),float3(3.44,1.43,.65),sunset);
float3 body=lerp(warm,cool,shade)*lerp(1.,.38,Cloudiness);
body+=warm*rimLight*(.33+1.19*forward)*Beam;
float3 SurfaceColor=lerp(float3(.021,.038,.07),body,SolarFactor);
SurfaceColor+=sunset*float3(.51,.172,.041)*forward*(1.-Cloudiness);
// Distant haze picks up the sun along the lower cloud deck.
float mist=(1.-smoothstep(.11,.43,sight.z))*SolarFactor;
SurfaceColor=lerp(SurfaceColor,lerp(float3(.84,1.03,1.23),float3(1.87,.91,.36),sunset),.37*mist);
float distanceFade=smoothstep(.072,.194,sight.z);
float Alpha=smoothstep(.535,.743,optical)*distanceFade*.956;
