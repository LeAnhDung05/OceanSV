float2 Field=WorldCM.xy*.01;
// Veins attenuate the transmitted sunlight. Derivative filtering fades micro detail at distance.
float2 p=Coord;
float f=length(fwidth(p));
float closeLeaf=1.-smoothstep(.006,.072,f);
float axis=abs(p.x-.5);
float mid=1.-smoothstep(.004,.026+.3*f,axis);
// Side ribs curve up toward the tip. Successive pairs are slightly staggered.
float curve=p.y-.42*axis+.19*axis*axis+.004*sin(55.*p.y+6.*axis)+.007*sign(p.x-.5);
float vein=abs(frac(curve*18.)-.5);
// The secondary ribs are only resolved on broad, nearby blades.
float fineRib=1.-smoothstep(.0015,.0065,fwidth(curve));
float stria=sin(481.*curve+1.71*cos(34.*axis+7.*p.y))*fineRib;
float rib=(1.-smoothstep(.018,.14,vein))*(1.-smoothstep(.009,.031,fwidth(curve)));
float edge=smoothstep(.33,.49,axis)*closeLeaf;
float stain=.5+.24*sin(31.*p.x+4.*cos(13.*p.y))+.26*cos(17.*p.y-3.*p.x);
float tone=.905+.14*stain+.043*sin(p.y*19.+p.x*7.)+.022*cos(p.y*41.-p.x*13.);
float2 beadUV=p*float2(15.,33.);
float2 beads=frac(beadUV)-.5;
float key=frac(sin(dot(floor(beadUV),float2(13.57,5.83)))*1319.7);
float drop=closeLeaf*smoothstep(.78,.91,key)*(1.-smoothstep(.029,.244,length(beads)));
float3 SurfaceColor=Dye*tone*(.94+.35*mid+.106*rib+.025*closeLeaf*sin(89.*p.y+6.*axis));
SurfaceColor*=lerp(float3(1.,1.,1.),float3(1.34,.97,.64),edge*stain);
// Mottled chlorophyll and desiccated spots on the oldest leaf margins.
float2 spot=p*float2(10.2,24.3);
float seed=frac(sin(dot(floor(spot),float2(73.42,29.64)))*403.28);
float radius=length((frac(spot)-.5)*float2(1.,.72));
float blot=closeLeaf*smoothstep(.87,1.,seed)*(1.-smoothstep(.08,.27,radius));
float mottled=.5+.25*cos(78.*p.y+sin(68.*axis))+.25*cos(54.*axis+3.*sin(p.y*51.));
SurfaceColor*=.95+.061*stria+.12*mottled+.052*rib;
SurfaceColor=lerp(SurfaceColor,float3(.208,.103,.024),blot*(.46+.51*edge));
SurfaceColor*=lerp(float3(.91,.95,.89),float3(1.22,1.07,.87),saturate(stain*.81+.26*edge));
// Cooler shadows below the canopy and a warmer, translucent growing tip.
float chlorophyll=smoothstep(.32,.75,stain+.12*stria);
SurfaceColor*=lerp(float3(.75,.86,.96),float3(1.07,.99,.73),chlorophyll);
SurfaceColor*=.91+.095*closeLeaf+.019*cos(36.*axis+8.*p.y);
// The vein network shades the lamina. Use the anchored world field to
// vary age between nearby leaves even when their source geometry repeats.
float aspect=sin(Field.x*4.3+Field.y*5.9)+.47*cos(Field.x*8.7-Field.y*2.4);
float oldEdge=closeLeaf*smoothstep(.27,.48,axis)*smoothstep(.34,1.33,aspect+.36*mottled);
SurfaceColor*=lerp(float3(.87,.934,.984),float3(1.16,1.064,.829),.5+.31*aspect);
SurfaceColor=lerp(SurfaceColor,float3(.24,.136,.036),oldEdge*stain*.65);
float3 Transmission=saturate(SurfaceColor*float3(1.38,1.27,.74)*(.95-.66*mid-.38*rib));
float2 folds=float2(sign(p.x-.5)*(.15*mid+.077*sin(7.*axis)),.041*rib+.059*sin(p.y*12.));
folds+=float2(.058*stria*sign(p.x-.5),.105*stria+.034*rib*cos(112.*curve));
float3 Slope=normalize(float3(folds+beads*drop*(.53+1.93*Moisture),1.));
float Gloss=.405-.092*mid-.249*drop+.084*edge;

// The ground layer uses individual cutout fronds and grass blades.
float nick=smoothstep(.457,.499,axis)*smoothstep(.39,.69,mottled+.21*sin(117.*p.y));
// Isolated insect bites and asymmetric margins rather than a rippled
// perimeter on every blade. Preserve the stalk and the last tip vertices.
float biteZone=smoothstep(.11,.25,p.y)*(1.-smoothstep(.78,.94,p.y));
float bites=nick*closeLeaf*biteZone*smoothstep(.45,.88,stain);
float Coverage=1.-bites-max(0.,blot-.36)*edge*biteZone;
// Distant sprays. On each diamond, cut the outer leaflets back toward
// the rachis. Filter the tiny gaps as they approach one screen pixel.
if(Attrib.x>11.5)
{
    float span=max(.025,min(p.y,1.-p.y));
    float normalized=axis/span;
    float edgeDetail=1.-smoothstep(.06,.24,f);
    // A bent spray contains alternating leaflets on either side. Carve
    // the gaps at the edge first so the branch stays connected in silhouette.
    float leaflet=p.y-.31*axis+.04*sign(p.x-.5)+.012*sin(22.*p.y+3.*axis);
    float teeth=sin(leaflet*48.+3.4*sin(p.y*19.))+sin(91.*leaflet+sign(p.x-.5));
    float cleft=smoothstep(.49,.91,abs(frac(leaflet*12.4)-.5)*2.);
    float margin=normalized+edgeDetail*(.124*teeth+.21*cleft*smoothstep(.09,.33,normalized));
    Coverage=1.-smoothstep(.70,.98,margin);
    float cluster=.55+.18*cos(29.*curve)+.15*sin(31.*axis-21.*p.y)+.28*stain;
    SurfaceColor=Dye*cluster;
    Transmission=SurfaceColor*float3(.55,.66,.43);
    Gloss=.58;
    Slope=normalize(float3(.39*sin(19.*curve),.36*cos(31.*axis+6.*p.y),1.));
}
else if(Attrib.x>9.5)
{
    float blade=step(10.5,Attrib.x);
    Coverage=lerp(FernMask.r,GrassMask.r,blade);
    SurfaceColor=Dye*lerp(FernTint,GrassTint,blade);
    Transmission=SurfaceColor*float3(1.06,1.27,.84);
    Slope=normalize(lerp(FernBump,GrassBump,blade)+float3(beads*drop*Moisture,.001));
    Gloss=lerp(FernRough.r,GrassRough.r,blade);
}
// Distinct copper growth, yellow-green tips and older blue-green leaf bases.
float newGrowth=smoothstep(.21,.49,Dye.r+.31*Dye.g);
float tipLight=smoothstep(.29,.94,p.y)*saturate(1.1-.67*axis);
// Patches of sun-bleached reeds over darker, still moist lower blades.
float verge=saturate(.5+.23*sin(1.97*Field.x+.72*Field.y)+.27*cos(1.31*Field.y-.48*Field.x));
float gold=tipLight*verge*(.54+stain*.46)*smoothstep(8.5,10.5,Attrib.x);
SurfaceColor*=lerp(float3(1.,1.,1.),float3(1.73,1.09,.53),gold);
Transmission*=lerp(float3(1.,1.,1.),float3(1.48,.91,.69),gold);
float3 flushTint=lerp(float3(.92,.98,1.03),float3(1.076,1.047,.846),tipLight);
SurfaceColor*=LeafLight*flushTint*(.972+.148*newGrowth);
Transmission*=LeafLight*(1.04+.30*tipLight);
Transmission*=1.-.35*oldEdge;
Gloss+=.07*oldEdge;
Gloss=lerp(Gloss,.167,Moisture*.78);
// Coherent pockets of cool shade, gold shoots and russet leaf tips.
float humid=.5+.29*sin(.302*Field.x+.471*Field.y)+.21*cos(.72*Field.x-.37*Field.y);
float sunAge=tipLight*closeLeaf*smoothstep(.48,.89,humid+.18*aspect);
float3 filterTint=lerp(float3(.862,.919,.998),float3(1.153,1.044,.868),humid);
SurfaceColor*=filterTint*(1.-.17*Moisture);
SurfaceColor*=lerp(float3(1.,1.,1.),float3(1.23,.98,.78),sunAge);
Transmission*=filterTint*(.94+.24*tipLight);
Gloss=clamp(Gloss-.036*closeLeaf*stain,.145,.91);

// Denser pigment at the bases of the grasses, cooler understory and
// less light leaking through the overlapping broad leaves of distant crowns.
float bladeBase=smoothstep(9.5,10.,Attrib.x)*(1.-smoothstep(11.,11.5,Attrib.x));
float occlusion=bladeBase*(1.-smoothstep(.04,.63,p.y));
float crown=smoothstep(11.5,12.,Attrib.x);
float3 sap=lerp(float3(.79,.956,.995),float3(1.13,1.047,.886),saturate(.22+.6*humid+.2*newGrowth));
SurfaceColor*=sap*(1.049-.32*occlusion-.132*crown);
Transmission*=float3(1.019,1.036,.919)*(1.-.42*occlusion-.25*crown);

// Warm translucent new shoots break through cool, damp lower canopies.
float cloudForest=smoothstep(296.,407.,-Field.x)*smoothstep(-156.,-51.,Field.y);
float shadePool=saturate(.49+.28*sin(.46*Field.x-.27*Field.y)+.23*cos(.74*Field.y+.12*Field.x));
float agePatch=smoothstep(.32,.78,shadePool+.087*aspect);
float crownShade=saturate(.48*cloudForest+.39*shadePool+.25*occlusion);
SurfaceColor*=lerp(float3(1.035,1.017,.952),float3(.68,.927,1.084),crownShade);
float flush=tipLight*newGrowth*closeLeaf*(1.-agePatch);
SurfaceColor*=lerp(float3(1.,1.,1.),float3(1.49,1.084,.65),flush);
Transmission*=lerp(float3(1.14,1.05,.872),float3(.768,.884,.913),crownShade);
Gloss=clamp(Gloss+.067*agePatch-.085*cloudForest,.16,.92);
