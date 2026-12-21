// UV0 + UV3 reconstruct the absolute water position in metres. UV1 holds depth and shore wash.
// Sub-pixel wavelengths are attenuated to avoid sparkles when looking toward the horizon.
float2 p = TileOrigin + Coord;
float footprint = max(length(ddx(p)),length(ddy(p)));

// Scenery fades the bed to 15 m and transfers the offshore normal here.
// At long range sample the actual opaque shelf under each pixel. This resolves
// narrow reefs even where one triangle spans several hundred metres.
float farWater=saturate(Offshore.r);
float measured=clamp((BottomZ-SurfaceZ)*.01*max(.045,abs(Gaze.z)),0.,18.);
float signedDepth=Attrib.x+(measured-15.)*farWater;
// Resolve contact per pixel against the opaque bed before shading
// a thin layer of swash. Recover the simulation depth away from shore.
float localBeach=(1.-farWater)*(1.-smoothstep(.087,.49,abs(signedDepth)))*(1.-Immersed);
signedDepth=lerp(signedDepth,min(signedDepth,measured),.88*localBeach);
float d=max(0.,signedDepth);
float2 biome=float2(1.-smoothstep(108.,146.,length(p-float2(260.,140.))),
                              1.-smoothstep(91.,124.,length(p-float2(200.,-415.))));
// Advect both bands about a fixed bearing. Using wind(t)*absoluteTime
// made foam race across the beach after a long running game.
float2 breeze=float2(WindX,WindY);
float2 drift=float2(.48,.11)*PhaseSeconds+breeze*(.12+.25*Gale)*sin(PhaseSeconds*.85);
float2 slopes = 0;
float2 warp = float2(sin(dot(p,float2(1.2,-.6))+.87*PhaseSeconds),cos(dot(p,float2(.24,1.57))-PhaseSeconds));
float2 q=p+warp*.227+.072*float2(cos(3.2*p.y+1.83*PhaseSeconds),sin(2.7*p.x-.82*PhaseSeconds));
float2 axis = float2(.945,.327);
float k = 4.9;
float amp = (.047+.094*Gale)*(1.-.24*biome.x+.12*biome.y);
[unroll] for(int i=0;i<6;i++)
{
    float fade = 1.0-smoothstep(.72,2.7,k*footprint);
    float directionality=.63+.47*abs(dot(axis,breeze));
    float phase=dot(q,axis)*k-sqrt(9.81*k)*PhaseSeconds+float(i)*4.37;
    float cr=cos(phase);
    slopes += axis*amp*directionality*fade*(cr+.26*(2.*cr*cr-1.));
    q+=axis*(.025*sin(phase)*fade);
    axis=float2(-.68*axis.x+.7332*axis.y,-.7332*axis.x-.68*axis.y);
    k*=1.81;
    amp*=.876;
}
// Reconstruct the long waves in world space with the same phases as wave().
// Fade each octave before its period drops below two screen pixels.
if(farWater>0.)
{
    // Intersect swells from several bearings. Refraction and cross seas
    // decorrelate long crests as they pass over the island shelf.
    float2 driftP=p-.32*PhaseSeconds*float2(.34,.19);
    float2 refraction=float2(2.26*sin(dot(driftP,float2(.098,-.21)))+1.42*cos(dot(driftP,float2(.265,.071))),
                              2.16*sin(dot(driftP,float2(.173,.112)))+1.81*cos(dot(driftP,float2(.058,-.33))));
    float2 offshoreUV=p+farWater*(refraction+.28*warp);
    float4 phase=offshoreUV.x*float4(.57,-.29,1.62,.216)+offshoreUV.y*float4(.31,.83,-.85,.093)
                +PhaseSeconds*float4(-2.52,2.94,-4.24,-1.52)+float4(0,1.748,3.496,5.244);
    float4 scale=float4(.105,.053,.024,.061)*(.52+1.03*Gale);
    scale*=1.-smoothstep(.65,2.83,footprint*float4(.65,.88,1.83,.235));
    float4 gradient=cos(phase)*scale*(1.+(.112+.192*Gale)*sin(phase));
    float2 swell=float2(dot(gradient,float4(.57,-.29,1.62,.216)),dot(gradient,float4(.31,.83,-.85,.093)));
    float packet=.078*p.x-.041*p.y-.214*PhaseSeconds;
    swell*=.945+.118*cos(packet)+.054*sin(packet*1.7+.42);
    swell+=float2(.341,-.092)*.24*Gale*cos(dot(p,float2(.341,-.092))-1.86*PhaseSeconds+8.74)
                *(1.-smoothstep(.65,2.83,footprint*.353));
    float2 bearing=float2(-.466,-.588);
    float run=dot(p,bearing);
    float v=run-2.714*PhaseSeconds+1.32;
    float groupPhase=.168*(run-1.357*PhaseSeconds);
    swell+=bearing*(.014+.027*Gale)*((.61+.39*cos(groupPhase))*cos(v)-.06552*sin(groupPhase)*sin(v))
           *(1.-smoothstep(.65,2.83,footprint*.75));
    float2 crossUV=p+.54*farWater*refraction.yx;
    float4 secondary=crossUV.x*float4(-.74,.52,1.24,-1.48)+crossUV.y*float4(.17,.92,.12,-1.31)
                  +PhaseSeconds*float4(2.73,-3.22,-3.49,4.41)+float4(4.,2.12,1.33,.747);
    float4 response=cos(secondary)*float4(.033,.042,.029,.017)*(.77+.89*Gale)
                   *(1.-smoothstep(.78,2.86,footprint*float4(.76,1.06,1.25,1.98)));
    float2 chop=float2(dot(response,float4(-.74,.52,1.24,-1.48)),dot(response,float4(.17,.92,.12,-1.31)));
    slopes+=(swell*.78+chop*farWater)*farWater*(1.-smoothstep(.57,3.1,footprint));
}
// Short wind ripples are broken up by long swell. Fade them before the
// detail falls below one pixel. Long-wave displacement still drives the raft.
float capillary=(1.-smoothstep(.023,.108,footprint))*(.019+.024*Gale);
float crossSea=sin(dot(p,float2(.141,.167))-.39*PhaseSeconds+.39*warp.y);
slopes+=capillary*float2(sin(39.*q.x-14.*q.y+2.4*warp.y-9.*PhaseSeconds),
                         cos(17.*q.x+43.*q.y+1.37*warp.x-12.5*PhaseSeconds));
// A sheltered lee between packets alternates with rougher, sunlit wind lanes.
float lane=.5+.5*sin(.43*dot(p,float2(-breeze.y,breeze.x))+.91*crossSea+.47*warp.x);
float streak=smoothstep(.47,.94,lane);
float cap=dot(q,breeze)*87.-28.9*PhaseSeconds+3.73*warp.y;
slopes+=breeze*capillary*streak*(1.-smoothstep(.009,.033,footprint))*cos(cap);
slopes*=.78+.32*lane+.08*Gale;
slopes*=ChopScale*(.913+.174*crossSea+.094*warp.y);
// UV2 contains the analytic swell gradients used to float the raft.
// Evaluate the view term against each facet, including the capillary waves.
// Tight ripples break up the reflected sky at the foot of each wave.
// Resolve the capillary band only where the pixel footprint permits it.
float2 crossDir=float2(-breeze.y,breeze.x);
float microScale=(1.-smoothstep(.003,.027,footprint))*(.017+.031*Gale);
float longitudinal=dot(breeze,q)*113.-32.88*PhaseSeconds+1.16*warp.x;
float lateral=dot(crossDir,q)*78.-28.1*PhaseSeconds+warp.y*3.76;
slopes+=microScale*(breeze*sin(longitudinal+.83*sin(lateral))+crossDir*.71*cos(lateral+.68*sin(longitudinal)));
float3 facet=normalize(float3(-Field-slopes,1.));
float incidence=saturate(abs(dot(Gaze,facet)));
float grazing=pow(1.-incidence,4.7);
// Stretch the foam along local depth contours. Wave faces sweep toward
// the shore while the trailing foam is advected by the slower backwash.
// Shoals cast shadows into channels. Use the beach slope and wind
// direction to break scalloped surf into patches rather than a white line.
float2 bottomSlope=float2(ddx(signedDepth),ddy(signedDepth))/max(.004,footprint);
float steepBank=smoothstep(.12,.72,length(bottomSlope));
float2 bank=p+float2(1.34*sin(.32*p.y+.17*p.x),1.12*cos(.22*p.x-.14*p.y));
// Transport separate mats of foam with the advancing face and the backwash.
// Filter from unwarped world derivatives. No derivative inside the shore branch.
float2 gradX=ddx(p), gradY=ddy(p);
float comb=smoothstep(.155,.39,length(Field))*smoothstep(.09,.35,d);
float capMask=saturate(smoothstep(.32,.84,Attrib.y)*saturate(.51+.48*warp.x)*Gale*FoamScale);
float foam=capMask,foamField=.48,spume=.44,rim=0.,closeWash=0.,windows=0.;
float roughEdge=0.,filament=0.,returnFilm=0.,brokenWash=0.;
[branch] if(d<3.6)
{
    float shelter=.52+.23*sin(dot(bank,float2(.22,.45))+.46*PhaseSeconds)
                  +.18*cos(dot(bank,float2(.68,-.13))-.212*PhaseSeconds);
    float exposure=smoothstep(.11,.74,shelter+.18*steepBank+.085*Gale);
    float2 front=p+.19*warp+.11*Field.yx-.41*drift;
    float4 blanket=Texture2DSampleGrad(SurfAtlas,SurfAtlasSampler,front*.137,gradX*.137,gradY*.137);
    float2 eddy=p+.05*warp.yx+.11*drift+.067*blanket.rg;
    float4 streaks=Texture2DSampleGrad(SurfAtlas,SurfAtlasSampler,eddy.yx*.389,gradX.yx*.389,gradY.yx*.389);
    float4 pores=Texture2DSampleGrad(SurfAtlas,SurfAtlasSampler,(eddy+.027*streaks.rb)*1.37,gradX*1.37,gradY*1.37);
    // Broad windows between mats, pinholes in fresh surf, narrow bubble
    // walls at the trailing edge. Blend out pores before they alias.
    foamField=blanket.r*.61+streaks.r*.39;
    roughEdge=foamField-.49;
    filament=streaks.a-.5;
    closeWash=1.-smoothstep(.012,.082,footprint);
    windows=smoothstep(.29,.87,streaks.b+.18*blanket.b+.25*roughEdge);
    rim=saturate(.77*streaks.g+.43*pores.g+.22*blanket.g);
    spume=smoothstep(.24,.79,foamField+.13*filament+.23*rim-.13*pores.b);
    float shore=d+.19*roughEdge+.043*warp.x+.032*filament;
    float leading=1.-smoothstep(.013,.094,abs(shore-.08));
    float ebb=1.-smoothstep(.016,.14,abs(shore-.274-.114*blanket.b-.046*warp.y));
    float breaker=smoothstep(.22,.67,Attrib.y+.84*roughEdge)*smoothstep(.09,.37,d)*(1.-smoothstep(.74,1.52,d));
    float steep=comb*(.25+.75*Gale)*(1.-smoothstep(.59,1.85,d));
    float wash=1.-smoothstep(.12,.55,shore);
    float thin=wash*(.13+.81*leading+.34*spume)+.42*ebb*(.19+.81*rim);
    float arc=max(breaker,steep)*(.43+.72*spume);
    float lace=saturate(.41+spume+.36*rim-.62*windows-.34*pores.b+.18*filament);
    float reef=biome.x*smoothstep(.32,.93,d)*(1.-smoothstep(1.07,2.76,d))*comb;
    float frontFoam=(max(thin,arc)+.43*reef)*(.21+.79*exposure)*(.91-.37*biome.x);
    frontFoam*=lerp(.71+.57*roughEdge,lace,closeWash);
    frontFoam+=.29*rim*closeWash*wash*(.28+.72*spume);
    returnFilm=(1.-smoothstep(.04,.33,d))*(1.-farWater);
    brokenWash=smoothstep(.28,.66,foamField+.091*filament+.16*rim);
    foam=lerp(saturate(max(frontFoam*FoamScale,capMask)),capMask,smoothstep(2.76,3.6,d));
}
// A longer optical path through the face of each swell absorbs reds first.
float travel=d*lerp(1.72,1.02,incidence);
float sheet=smoothstep(.074,.49,d+.054*warp.y);
float3 absorb=exp(-float3(1.12,.41,.29)*travel*(1.-.36*biome.x+.37*biome.y));
float3 shallow=float3(.008,.159,.141);
float3 seaBlue=float3(.0018,.0142,.031);
float sandbar=.51+.31*sin(.12*bank.x-.22*bank.y+sin(.41*bank.y))+.18*cos(.49*bank.x+.087*bank.y);
shallow*=.79+.32*sandbar;
shallow=lerp(shallow,float3(.006,.282,.225),biome.x);
shallow=lerp(shallow,float3(.005,.093,.097),biome.y);
float shallows=1.-smoothstep(1.1,6.3,d);
float reefShadow=biome.x*shallows*(1.-smoothstep(.14,.52,sandbar));
float3 SurfaceColor=lerp(seaBlue,shallow,absorb);
SurfaceColor*=1.-.38*reefShadow;
float backlit=smoothstep(.21,.55,length(Field+.5*slopes))*exp(-d*.48);
// Forward scattering is strongest looking toward the sun through a wave.
float3 sunDirection=float3(SunNorth,SunEast,SunHeight);
float scatterAngle=saturate(dot(-Gaze,sunDirection));
float transmittance=Beam*(.19+1.16*pow(scatterAngle,3.));
float thinLip=comb*(.58+.42*warp.x)*(1.-smoothstep(1.1,4.6,d));
SurfaceColor+=float3(.009,.084,.073)*(backlit+thinLip*.76)*(1.-foam)*(.44+transmittance);
SurfaceColor*=1.-.12*windows*closeWash;
SurfaceColor*=1.+(.074*crossSea+.043*warp.x)*(1.-farWater);

float illuminated=smoothstep(.018,.25,dot(-Field,sunDirection.xy));
float lightPath=illuminated*(1.-foam)*thinLip*(.31+.69*scatterAngle);
SurfaceColor+=float3(.008,.196,.142)*Beam*lightPath;
SurfaceColor+=float3(.003,.024,.019)*shallows*sandbar;
float facing=dot(Field+slopes,breeze);
float scattering=(1.-.76*farWater*smoothstep(.14,.95,footprint))*smoothstep(.026,.39,facing)*(.46+.54*saturate(d));
SurfaceColor+=float3(.003,.026,.023)*scattering;
SurfaceColor*=1.-.31*smoothstep(.01,.34,-facing);
SurfaceColor=lerp(SurfaceColor,SurfaceColor*float3(.68,.59,.66)+float3(.011,.019,.024),Rainfall);
// A thin, backlit veil of sand settles in the returning water.
float silt=returnFilm*(1.-biome.x)*(.39+.61*brokenWash);
SurfaceColor=lerp(SurfaceColor,float3(.182,.182,.105),.42*silt*(1.-foam));
SurfaceColor+=grazing*float3(.022,.047,.068);
float skyward=saturate(.5+.5*dot(facet,sunDirection));
float3 frothTint=lerp(float3(.308,.466,.524),float3(.76,.833,.787),skyward);
float plume=smoothstep(.09,.51,d)*exp(-.8*d)*saturate(foamField*1.7-.26);
SurfaceColor+=float3(.009,.074,.06)*plume*(.4+Beam*illuminated);
SurfaceColor=lerp(SurfaceColor,frothTint*(.36+.81*foamField+.23*spume+.16*rim*closeWash),foam);
if(Rainfall>.00001)
{
float2 rainUV=p*2.8+warp*.84;
float key=frac(sin(dot(floor(rainUV),float2(12.83,77.51)))*3244.19);
float age=frac(2.81*PhaseSeconds+key);
float2 rp=frac(rainUV)-.5+.21*float2(key-.5,frac(key*9.71)-.5);
slopes+=rp*Rainfall*(1.-age)*exp2(-218.*pow(abs(length(rp)-.46*age),2.));
}
float3 Slope = normalize(float3(-slopes*(1.0-.52*foam),1.0));
float sparkle=saturate(dot(reflect(-Gaze,facet),sunDirection));
float flash=Beam*(.76*pow(sparkle,231.)+1.54*pow(sparkle,1038.))*(1.-foam)*(1.-smoothstep(.06,.83,footprint));
SurfaceColor+=float3(.9,.79,.57)*flash*lerp(.81,.37,saturate(SunHeight));
float Gloss = lerp(.129+.075*Gale+.102*saturate(footprint*1.3),.511+.112*rim*closeWash,foam);
float transparency=biome.x*(1.-smoothstep(1.42,4.1,d));
float Alpha=saturate(.123+.183*sheet+.705*(1.-exp(-.625*travel))+.45*grazing+.82*foam-.17*transparency-.051*sheet*shallows*(1.-foam));
Alpha=max(Alpha,.047*sheet);
float scallopedEdge=signedDepth+.047*roughEdge+.008*filament*returnFilm;
Alpha*=smoothstep(-.004,.075,scallopedEdge);
Alpha*=lerp(1.,smoothstep(.0,.122,measured)*(.51+.49*brokenWash),localBeach);
// Across a crest a translucent triangle may overlap its own front surface.
// Reject the reverse side above water and retain the underside when diving.
Alpha*=step(0.,FaceSign*(1.-2.*Immersed));
