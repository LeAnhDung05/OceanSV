// Smooth material boundaries using continuous height and the coarse geometric normal.
float heightM=Attrib.x;
float2 p=Coord*2.4;
float variation=sin(p.x*.81+sin(p.y*.67))*.11+sin(p.y*2.14+.5*p.x)*.08;
float shade=.90+.042*sin(p.y*.73+p.x*.54)+.028*cos(p.y*1.81-p.x*.75);
float forest=smoothstep(1.87,3.42,heightM+variation+SandTint.g*.27);
float highland=smoothstep(274.,321.,-p.x);
float cliff=(1.-smoothstep(.52+.17*highland,.84+.104*highland,Attrib.y))*forest;
// Saturated sand at the waterline dries gradually past the ebb limit.
float band=.44+.15*Gale+.08*sin(.89*p.y-.57*p.x)+.092*variation;
float dampMargin=heightM+variation*.42+.064*(SandTint.r-.41);
float wet=1.-smoothstep(.08,band+.24,dampMargin);
// A porous band left by the last swash dries back from the top.
float salt=smoothstep(.26,.75,.58*SandRough.r+.61*SandTint.r+.22*variation);
wet*=.88+.12*salt;
float3 beach=SandTint*float3(1.38,1.21,.94)+float3(.078,.052,.027);
// UV3 labels the carbonate shelf and exposed limestone headlands.
float reef=Region.x*(1.-smoothstep(-1.38,-.21,heightM));
float3 shell=SandTint*float3(1.22,1.27,1.23)+float3(.146,.125,.093);
beach=lerp(beach,shell,Region.x);
// Erosion follows the vertical fall line. Offset the sampling plane with
// altitude so steep faces retain stone detail instead of horizontal bands.
float2 fissure=p*float2(.325,.266)+heightM*float2(.039,-.053);
// Broad coral colonies colonise hard substrate between channels of pale sand.
// The shallow bed uses a wider noise domain than the ridges.
float2 lagoon=p*.11+float2(.23*sin(.256*p.y+.04*p.x),.33*cos(.18*p.x-.06*p.y));
fissure=lerp(fissure,lagoon,reef);
// Filter the shared, seamless erosion mask at rock and sand scale.
float4 outcrop=Texture2DSampleGrad(SurfAtlas,SurfAtlasSampler,fissure*.133,ddx(fissure)*.133,ddy(fissure)*.133);
float rockField=saturate(outcrop.r*1.1-.056+.089*(outcrop.b-.35));
float aggregate=smoothstep(.31,.68,rockField+.16*RockTint.g-.05);
beach=lerp(beach,RockTint*float3(.34,.398,.42)+.036,Region.y*(.62+.36*aggregate));
float3 coralBed=RockTint*float3(.232,.294,.168)+float3(.013,.015,.006);
beach=lerp(beach,coralBed,reef*aggregate);
float canopyDistance=smoothstep(.046,.32,length(fwidth(p)));
// Smooth the baked variation in the repeating sand scan at long range.
shade=lerp(shade,.824+.231*rockField,canopyDistance);
float3 dune=lerp(float3(.51,.376,.229),float3(.63,.546,.436),Region.x);
beach=lerp(beach,dune*(.78+.38*rockField),.77*canopyDistance*(1.-Region.y)*(1.-reef));
float3 floorTint=SoilTint*lerp(float3(.57,.53,.319),float3(.143,.32,.087),canopyDistance);
float runnels=smoothstep(.24,.69,rockField+.12*RockTint.g);
float moss=smoothstep(.39,.72,rockField+.26*Attrib.y-.0017*heightM);
float luma=dot(RockTint,float3(.23,.68,.09));
// Offset faults split the exposed beds. Wet seams follow erosion and
// gather moss on the flatter lower ledges. Filter fine splits from afar.
float relief=rockField-.49;
float joint=p.x*.323+p.y*.147+heightM*.061+relief*.72;
float fiss=abs(frac(joint+.19*sin(.5*p.y+relief))-.5);
float cleft=1.-smoothstep(.006,.048+.021*canopyDistance,fiss);
float bedding=heightM*.221-.038*p.y+.084*p.x+.41*relief;
float ledge=1.-smoothstep(.009,.051,abs(frac(bedding+.16*sin(.41*p.y))-.5));
float fracture=max(cleft,ledge*.84)*smoothstep(.21,.62,rockField+.258*Region.y);
moss=saturate(moss*.79+fracture*.34*smoothstep(.21,.65,Attrib.y));
float karst=highland*smoothstep(.5,1.2,heightM);
float fluting=abs(frac(p.x*.19-p.y*.34+heightM*.019+outcrop.r*.54)-.5);
float longCrack=(1.-smoothstep(.007,.047,fluting))*karst;
fracture=max(fracture,longCrack*(.6+.39*runnels));
moss=saturate(moss+karst*(.42*ledge+.165*runnels));
float3 stone=lerp(RockTint*.46,luma*float3(.42,.49,.56),.61+.39*Region.y);
stone=lerp(stone,luma*float3(.084,.17,.056),moss);
stone*=.52+.71*runnels;
stone*=lerp(float3(.74,.87,.89),float3(1.27,1.1,.89),smoothstep(.29,.69,rockField+.084*sin(.25*heightM)));
stone*=1.-(.54-.21*canopyDistance)*fracture;
beach=lerp(beach,luma*float3(.23,.28,.32)*(.49+.86*runnels),Region.y*.89);
float pocket=smoothstep(.42,.76,rockField+.18*sin(.092*p.x-.27*p.y));
float strand=(1.-smoothstep(1.43,2.74,heightM))*(1.-reef);
float stones=strand*smoothstep(.36,.76,rockField+Region.y*.22+.23*RockTint.r);
float wrack=strand*(1.-smoothstep(.011,.196,abs(heightM-.64-.26*relief)))*pocket;
beach=lerp(beach,dune*.72,Region.y*(1.-pocket)*.66);
beach=lerp(beach,RockTint*float3(.467,.46,.396),stones*(.74-.45*canopyDistance));
beach=lerp(beach,float3(.068,.062,.021)*(.61+.62*rockField),wrack*(.93-.32*canopyDistance));
forest=max(forest,Region.y*smoothstep(1.08,2.46,heightM));
// Cool mineral faces and warm red soil in the pass.
stone*=lerp(float3(1.,1.,1.),float3(.74,.873,.942),karst);
floorTint*=lerp(float3(1.,1.,1.),float3(.84,.94,.76),highland);
float3 dry=lerp(lerp(beach,floorTint,forest),stone,cliff);
float flood=saturate(BankMask.r*(.89+.15*RockTint.g));
float gravel=smoothstep(.03,.91,BankMask.g+.18*(SoilTint.g-.3));
dry=lerp(dry,RockTint*float3(.34,.37,.29)+SoilTint*.055,gravel);
wet=max(wet,flood);
float canopy=.41+.25*sin(.43*p.x+.2*heightM)+.25*cos(.49*p.y+.23*p.x);
dry*=1.-.23*forest*canopy*(1.-cliff);
float3 SurfaceColor=dry*shade*lerp(1.0,.46,wet);
float caustics=abs(sin(8.7*p.x+1.82*PhaseSeconds+sin(5.1*p.y-PhaseSeconds))+
                   cos(10.3*p.y+PhaseSeconds+sin(6.27*p.x)));
SurfaceColor*=1.+(.34+.71*reef)*(1.-smoothstep(.0,.17,caustics))*saturate(-heightM*2.)*exp(min(0.,heightM*.42));
// Refracted sunlight under the clear creek. Only the submerged part of the bed receives it.
float focus=abs(sin(13.5*p.x+1.66*PhaseSeconds+sin(6.84*p.y-.83*PhaseSeconds))+
                cos(12.1*p.y+1.28*PhaseSeconds+sin(9.27*p.x+.97*PhaseSeconds)));
SurfaceColor=lerp(SurfaceColor,float3(.029,.086,.064)*(.58+.92*rockField)+RockTint*.134,BankMask.b*.61);
SurfaceColor*=1.+.53*(1.-smoothstep(.0,.23,focus))*BankMask.b;
float3 Slope=normalize(lerp(lerp(SandBump,SoilBump,forest),RockBump,max(cliff,gravel))*float3(.74,.74,1.));
Slope=normalize(lerp(Slope,RockBump,stones*.65));
Slope=normalize(Slope+float3(cliff*fracture*sign(frac(joint)-.5)*.184,.077*cliff*ledge,0.));
Slope=normalize(lerp(Slope,float3(0.,0.,1.),.66*canopyDistance*(1.-forest)*(1.-reef)));
float Gloss=lerp(clamp(lerp(lerp(SandRough.r,SoilRough.r,forest),RockRough.r,max(cliff,gravel)),.46,.94),.245,wet);

// Damp earth fills low spots between leaf litter and gravel. UV0 is in metres / 2.4.
float spots=sin(.87*p.x+.62*sin(1.7*p.y))+cos(.84*p.y+sin(1.2*p.x));
float mud=forest*(1.-.74*Region.y)*saturate((.34+.23*spots+.53*gravel+.16*Moisture)*(1.-cliff));
mud*=1.-.82*canopyDistance;
float low=smoothstep(.83,.998,Attrib.y)*(1.-smoothstep(.16,.52,MudRough.r+.091*spots));
float pool=Moisture*low*mud;
Gloss=lerp(Gloss,.77,stones*.46+cliff*fracture*.27);
mud*=1.-BankMask.b*.91;
SurfaceColor=lerp(SurfaceColor,MudTint*float3(.73,.664,.61),mud);
SurfaceColor*=lerp(1.,.68,Moisture);
Slope=normalize(lerp(Slope,MudBump,mud)*float3(1.-pool,1.-pool,1.));
Gloss=lerp(lerp(Gloss,MudRough.r,mud),.165,Moisture*.74)*(1.-pool*.61);

// The forest soil shows small pockets of exposed ochre and pebbles between
// roots. Blend the scan back to continuous hills before texels alias.
float understory=forest*(1.-cliff)*(1.-canopyDistance)*(1.-BankMask.b);
float clay=smoothstep(.27,.68,rockField+.09*spots+.11*SoilTint.b);
float loam=dot(SoilTint,float3(.28,.57,.15));
float chips=smoothstep(.32,.58,loam+.34*RockTint.g)*understory;
SurfaceColor*=lerp(float3(1.,1.,1.),float3(1.29,1.013,.87),clay*understory);
SurfaceColor=lerp(SurfaceColor,RockTint*float3(.57,.397,.231),chips*.57);
float pockets=smoothstep(.25,.54,rockField+.17*relief)*gravel;
SurfaceColor*=1.-.18*pockets+.048*understory;
Slope=normalize(lerp(Slope,RockBump,.31*chips)*float3(ReliefScale,ReliefScale,1.));

// Exposed mineral fragments in clay and stream gravel. Jittered centres
// and elliptical caps share a mask for colour, roughness and contact shade.
float micro=1.-smoothstep(.006,.034,max(length(ddx(p)),length(ddy(p))));
float2 strata=float2(.849*p.x+.528*p.y,-.528*p.x+.849*p.y)*12.6;
strata+=.17*float2(sin(6.*p.x+spots),cos(5.*p.y+relief));
float2 patch=floor(strata);
float3 h3=frac(float3(patch.xyx)*float3(.1031,.103,.0973));
h3+=dot(h3,h3.yzx+33.33);
float3 fleck=frac((h3.xxy+h3.yzz)*h3.zyx);
float2 delta=(frac(strata)-.5+.37*(fleck.xy-.5))*float2(1.,1.17+.61*fleck.z);
float radius=length(delta)/(.083+.177*fleck.z);
float field=micro*saturate(gravel+.44*understory+.61*stones)*smoothstep(.24,.73,fleck.x+.35*rockField);
float pebble=field*(1.-smoothstep(.59,1.04,radius));
float contact=field*(1.-smoothstep(.74,1.28,radius));
SurfaceColor*=1.-.36*contact;
float3 mineral=lerp(float3(.061,.048,.031),float3(.243,.194,.133),fleck.y)*(.96-.41*wet);
SurfaceColor=lerp(SurfaceColor,mineral*(1.-.34*radius),pebble);
Slope=normalize(Slope+float3(pebble*delta*2.81,0.));
Gloss=lerp(Gloss,.66-.43*wet,pebble);
float growth=understory*smoothstep(.38,.64,.29*spots+.63*SoilTint.g+.37*RockTint.g-.31*clay);
SurfaceColor*=lerp(float3(1.,1.,1.),float3(.71,1.13,.64),growth);

// Slate seams in damp hillsides and grains of sand in the shallows.
// Modulate colour, microsurface and normal together so wet patches
// and aggregate stay attached to the terrain through changing sunlight.
float nearLand=(1.-smoothstep(.011,.094,max(length(ddx(p)),length(ddy(p)))));
float crevice=cliff*nearLand*smoothstep(.29,.74,RockRough.r+.16*spots);
float oxide=understory*nearLand*smoothstep(.29,.91,.63*rockField+.48*loam+.18*spots);
float bankSand=nearLand*(1.-forest)*(1.-cliff);
float fineGrain=dot(SandBump.xy,float2(.73,-.68));
SurfaceColor*=lerp(float3(1.,1.,1.),float3(.61,.654,.59),crevice);
SurfaceColor*=lerp(float3(1.,1.,1.),float3(1.26,1.034,.862),oxide);
SurfaceColor*=1.+bankSand*(.36*fineGrain+.055-.26*wet);
float wetLine=bankSand*wet*(1.-stones)*smoothstep(-.33,.027,heightM);
SurfaceColor+=float3(.023,.016,.011)*wetLine;
float glaze=1.-smoothstep(.078,.317+.087*Gale,dampMargin);
Gloss=lerp(Gloss,.13+.14*SandRough.r,wetLine*(.47+.51*glaze));
SurfaceColor+=float3(.028,.021,.011)*bankSand*(1.-wet*.55)*(1.-stones);
SurfaceColor*=1.-.145*wetLine*glaze;
Slope=normalize(float3(Slope.xy*(1.+.24*nearLand+.26*oxide)+RockBump.xy*.32*crevice,Slope.z));

// Fine shells and streaks of heavy minerals gather around high tide.
float ribbon=heightM-.46-.51*relief-.155*spots-.19*variation;
float seam=(1.-smoothstep(.027,.238,abs(ribbon)))*bankSand;
float grit=smoothstep(.18,.54,fineGrain+.31*SandRough.r);
float shellChips=seam*grit*(1.-stones);
SurfaceColor*=lerp(float3(1.,1.,1.),float3(.65,.51,.427),seam*(1.-grit));
SurfaceColor+=shellChips*float3(.24,.19,.127);
float warmShelf=(1.-Region.y)*bankSand*(1.-gravel);
SurfaceColor+=float3(.067,.036,.014)*warmShelf*(.36+.64*salt);
Gloss=lerp(Gloss,.42,shellChips);
Slope=normalize(float3(Slope.xy*(1.+shellChips*.66),Slope.z));

// Small quartz clusters and darker mineral deposits collect in low spots.
float4 fines=Texture2DSampleGrad(SurfAtlas,SurfAtlasSampler,p*.68,ddx(p)*.68,ddy(p)*.68);
float pebbles=bankSand*smoothstep(.41,.75,fines.b+.28*fines.a)*smoothstep(.36,.68,outcrop.r+.23*fines.r);
float glazeEdge=(1.-smoothstep(.043,.141,abs(dampMargin-.202-.21*relief)))*bankSand;
SurfaceColor*=1.-pebbles*.31-glazeEdge*.15;
SurfaceColor+=float3(.16,.126,.081)*pebbles*fines.g;
Gloss=lerp(Gloss,.15,glazeEdge*.54);
float humidFloor=forest*(1.-cliff)*nearLand*smoothstep(.34,.69,outcrop.r+.17*fines.r);
float shelterMoss=smoothstep(.28,.77,fines.r+.14*fines.b+.15*Moisture);
SurfaceColor*=lerp(float3(1.,1.,1.),lerp(float3(1.18,.928,.73),float3(.67,.86,.59),shelterMoss),humidFloor);
SurfaceColor*=1.-.19*cliff*outcrop.g*(1.-canopyDistance);
Slope=normalize(Slope+float3(fines.ba-float2(.33,.5),0.)*(.19*pebbles+.127*humidFloor));
