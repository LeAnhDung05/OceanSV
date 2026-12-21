// XY is world space in metres. Field packs bed depth and integrated current travel time.
// The two recent footfalls are stationary world events, with age measured on the game clock.
float kind=Attrib.x;
float t=PhaseSeconds;
float2 uv=Coord;
float foam=Attrib.y;
float3 whitewater=float3(.57,.706,.74);
float3 SurfaceColor=whitewater;
float3 Slope=float3(0.,0.,1.);
float Gloss=.27;
float Alpha=.68;
float2 p;
// Advect bubble texture in transit seconds, preserving the same
// acceleration as each jet and the channel at the base of a rapid.
float travelV=kind<.5?Field.y:uv.y;
float2 track=float2(.32*uv.x+.013*t,.47*(travelV+t));
float4 bubbleMap=Texture2DSampleGrad(SurfAtlas,SurfAtlasSampler,track,ddx(track),ddy(track));
if(kind<.5)
{
    // Two counter-rotating cells recycle bubbles along the two sides of the
    // plunge pool. Work in the stream frame so the eddies stay against the banks.
    float2 pool=float2(uv.x,uv.y-112.6);
    float2 recirculate=0.;
    [unroll] for(int cell=0;cell<2;++cell)
    {
        float side=cell==0?-1.:1.;
        float2 r=pool-float2(side*1.97,side*.61);
        float falloff=exp2(-dot(r,r)*.77);
        float a=falloff*side*(2.68+.4*sin(1.07*t+side));
        recirculate+=float2(r.x*(cos(a)-1.)-r.y*sin(a),r.y*(cos(a)-1.)+r.x*sin(a));
    }
    p=float2(uv.x,Field.y+t)+recirculate;
    p.x+=.084*sin(4.6*p.y+uv.x*3.2)+.046*cos(3.3*uv.x-2.13*t+uv.y);
    p.y+=.089*cos(5.1*uv.x+3.1*p.y)+.041*sin(p.y*5.6-2.2*uv.x);
    p*=float2(2.64,1.83);
}
else if(kind<1.5)
{
    // v is negative flight time. Sampling t+v locks each strand to
    // accelerating water instead of scrolling the curtain at a constant speed.
    p=float2(uv.x*13.5,(uv.y+t)*10.2);
    p.x+=.43*sin(uv.y*6.3+uv.x*7.+t*1.36)+.29*cos(uv.y*16.+uv.x*14.-t*2.);
    p.y+=.13*sin(uv.x*32.+uv.y*11.+t*8.3);
}
else p=uv*3.72+float2(foam+.21*t,foam*.7-.52*t);

// Continuous value noise with two evolving flow directions to avoid rigid sliding.
float detail=0.;
float a=.53;
[unroll] for(int i=0;i<4;++i)
{
    float2 f=frac(p);
    f=f*f*(3.-2.*f);
    // Hash the four *integer* lattice corners. Neighbours must share
    // exactly the same bits even after Metal fuses floating point operations.
    uint2 ij=uint2(int2(floor(p)));
    uint4 noiseBits=ij.x*1597334677u+ij.y*3812015801u+uint4(0u,1597334677u,3812015801u,1114383182u);
    noiseBits^=noiseBits>>16;
    noiseBits*=2246822519u;
    noiseBits^=noiseBits>>13;
    noiseBits*=3266489917u;
    noiseBits^=noiseBits>>16;
    float4 hh=float4(noiseBits>>8)*(1./16777216.);
    detail+=a*lerp(lerp(hh.x,hh.y,f.x),lerp(hh.z,hh.w,f.x),f.y);
    p=p*2.037+float2(.16,-.18)*t;
    a*=.51;
}
float2 rate=clamp(float2(ddx(detail),ddy(detail))*6.,-.44,.44);
if(kind<.5)
{
    // Screen depth resolves the visible side of scanned boulders. Keep
    // the bed depth as the stable upper bound at shallow viewing angles.
    float path=max(0.,(BottomZ-SurfaceZ)*.01);
    float depth=min(Field.x,path*max(.14,abs(Gaze.z)));
    float shoal=1.-smoothstep(.042,.297,path);
    float shallow=1.-smoothstep(.03,.35,depth);
    float transit=Field.y+t;
    float2 ripple=0.;
    float rings=0.;
    [unroll] for(int j=0;j<2;j++)
    {
        float2 diff=XY-(j==0?float2(FootX,FootY):float2(LastX,LastY));
        float age=j==0?FootAge:LastAge;
        float power=j==0?FootPower:LastPower;
        diff.x-=.38*age;
        float dist=length(diff);
        float delta=dist-age*1.32;
        float crest=exp2(-44.*delta*delta)*power*saturate(1.-age*.72);
        ripple+=float2(diff.y,-diff.x)/max(.03,dist)*(.46*crest*cos(39.*delta));
        rings+=crest*smoothstep(.47,.94,detail+.33*sin(39.*delta));
    }
    // Transparent pools between riffles. Air is entrained at ledges and
    // obstructions, leaving quiet water over the sand and submerged stones.
    float shear=smoothstep(.055,.79,foam);
    float phase=uv.x*5.8+transit*6.04+detail*4.6;
    float2 chop=float2(sin(phase)+.57*cos(13.8*transit+uv.x*4.9),
                       cos(7.4*transit-uv.x*6.2+detail*5.8));
    float2 gradient=(chop*(.023+.078*shear)+rate*(.061+.174*shear)+ripple);
    // A thin, faster seam of water travels around the gravel margins.
    float2 seamUV=float2(uv.x*11.+2.3*detail,transit*2.84-.81*detail);
    float seam=sin(seamUV.x+1.19*cos(seamUV.y)+.48*sin(1.36*seamUV.y));
    float drift=smoothstep(.03,.17,depth)*(1.-smoothstep(.25,.69,depth));
    gradient+=float2(seam,.55*chop.x)*(.021+.051*shear)*drift;
    float fresnel=pow(1.-saturate(abs(dot(Gaze,normalize(float3(gradient.yx,1.))))),4.35);
    float fold=.5+.5*sin(4.1*uv.x+1.72*transit+4.56*detail);
    float fleck=smoothstep(.571,.85,detail+.103*fold+.034*chop.x);
    float churn=smoothstep(.32,.84,foam+.166*chop.y)*smoothstep(.34,.746,detail);
    float broken=smoothstep(-.51,.57,sin(15.*transit+chop.x*2.8+11.*uv.x)+.8*chop.y);
    float2 spindrift=float2(uv.x*26.+.97*chop.y,transit*9.-2.3*detail);
    float strands=abs(sin(spindrift.x+1.37*cos(spindrift.y)+2.86*detail));
    float bubbles=(1.-smoothstep(.016,.28,strands))*smoothstep(.4,.77,detail+.21*broken);
    float lace=saturate((.27+.36*broken)*churn+(.37+.29*broken)*fleck*shear+.69*rings+.43*shear*bubbles);
    gradient+=float2(chop.y,-chop.x)*(.026+.036*shear)*sin(12.*transit+4.36*detail);
    // Expanding wavelets at impact, with a broken front between jets.
    float2 offset=float2(uv.x+.19*sin(uv.y+2.4*t),uv.y-115.2);
    float radius=length(offset);
    float reach=exp2(-radius*radius*.084)*smoothstep(.07,.32,depth);
    float ringPhase=radius*13.4-19.7*t+3.72*detail;
    gradient+=offset.yx/max(.1,radius)*reach*(.117*cos(ringPhase)+.051*cos(1.67*ringPhase));
    float aeration=reach*smoothstep(.41,.79,detail+.115*cos(ringPhase))*(.22+.92*shear);
    lace=saturate(lace*(.83+.19*fold)+.62*aeration);
    float laceEdge=1.-smoothstep(.021,.23,abs(seam-.45*chop.y));
    lace=saturate(lace*(.81+.19*reach)+shear*drift*laceEdge*(.17+.34*fleck));
    // Braids of aerated water split around obstacles. The deep central
    // tongue remains transparent between the rippling shear fronts.
    float wakeLine=sin(17.3*uv.x+2.3*chop.x+3.41*detail+.67*sin(transit*4.5));
    float bankEdge=1.-smoothstep(.14,.7,abs(wakeLine));
    float threadMask=smoothstep(.48,.83,detail+.17*chop.y)*shear;
    lace=saturate(lace*(.78+.19*broken+.2*reach)+.39*bankEdge*threadMask);
    gradient+=float2(wakeLine,cos(33.*transit+4.6*detail))*(.014+.042*shear)*(.51+.49*fleck);
    // Foam accumulates in the lee, moving with the stream. Leave clear
    // gaps on the sheltered edges of a rock and quiet pools between drops.
    float crestBand=smoothstep(.055,.14,depth)*(1.-smoothstep(.16,.29,depth));
    float bubblesAtRock=smoothstep(.48,.81,detail+.084*chop.y+.11*broken)*shear;
    lace*=.61+.32*shear+.11*reach;
    lace=saturate(lace+(.36*shoal+.18*crestBand)*bubblesAtRock);
    // At bends, eddies briefly clear the space between the foam and the bank.
    float eddy=saturate(.46+.27*chop.x+.26*chop.y+.22*wakeLine);
    lace*=1.-.37*eddy*(1.-reach)*(1.-shoal);
    float boil=reach*smoothstep(.54,.91,foam)*smoothstep(.24,.64,detail+.14*fold);
    float sprayMask=saturate(.62*bubbleMap.r+.42*bubbleMap.g+.37*bubbleMap.a);
    lace=lerp(lace,1.,boil*(.56+.41*sprayMask));
    lace*=saturate(.94+.35*sprayMask-.42*bubbleMap.b);
    gradient+=float2(bubbleMap.a-.5,bubbleMap.b-.32)*(.021+.058*boil);
    gradient*=.83+.14*shear;
    float sediment=(1.-exp(-1.28*depth));
    float3 clearWater=lerp(float3(.038,.144,.112),float3(.004,.061,.054),sediment);
    float3 sky=float3(.079,.128,.152)*fresnel+float3(.011,.047,.029)*fold*fold;
    SurfaceColor=lerp(clearWater*(.79+.33*detail)+sky,whitewater*.92,lace);
    float3 sunRay=float3(SunNorth,SunEast,SunHeight);
    float glint=pow(saturate(dot(reflect(-Gaze,normalize(float3(gradient.yx,1.))),sunRay)),254.);
    SurfaceColor+=Beam*glint*float3(.49,.43,.28)*(1.-lace);
    SurfaceColor+=float3(.003,.038,.035)*reach*(1.-lace);
    Slope=normalize(float3(gradient,1.));
    Gloss=lerp(.109+.047*detail,.417,lace);
    float waterLens=abs(chop.x+.64*chop.y+.63*sin(9.5*transit-11.6*uv.x));
    SurfaceColor+=float3(.042,.098,.057)*(1.-smoothstep(.024,.23,waterLens))*shallow*(1.-lace)*Beam;
    Alpha=saturate((.053+.194*sediment)/max(.3,WaterClarity)+.296*fresnel+.86*lace+.13*rings);
    Alpha*=smoothstep(.0,.041,depth)*smoothstep(.0,.069,path);
}
else if(kind<1.5)
{
    float flight=-uv.y;
    float broken=smoothstep(.35,2.21,flight);
    float bead=.5+.5*sin((uv.y+t)*131.+19.14*detail+uv.x*47.);
    float burst=.5+.5*sin((uv.y+t)*16.1+Field.x+4.2*detail);
    float fibre=.5+.5*sin(74.*uv.x+6.*detail+1.3*sin(11.*uv.x+4.6*(t+uv.y)));
    float billow=.5+.5*sin(25.*(uv.y+t)+4.1*detail+uv.x*5.2);
    float veil=saturate(detail+.19*(fibre-.5)+.10*broken+.14*(billow-.5));
    float froth=smoothstep(.26,.77,veil+.13*broken);
    float air=smoothstep(.065+.19*broken,.43+.15*broken,veil+.071*sin(21.*uv.x+.9*t));
    SurfaceColor=lerp(float3(.061,.207,.204),float3(.79,.864,.91)*(.57+.52*detail+.24*fibre+.22*billow),froth);
    Slope=normalize(float3(.22*sin(uv.x*23.+8.*detail+.88*t)+rate.x,.41*rate.y,1.));
    Gloss=.11+.37*froth;
    SurfaceColor*=.83+.226*bead+.134*burst;
    float torn=lerp(1.,smoothstep(.31,.64,veil+.05*fibre),broken*.94);
    torn*=1.-.38*smoothstep(1.84,2.29,flight);
    torn*=1.-broken*.46*(1.-burst)*(1.-bead);
    float pulse=.5+.5*sin((uv.y+t)*4.7+1.67*Field.x+detail*3.1);
    float gap=smoothstep(.17,.58,detail+.176*pulse+.086*burst);
    SurfaceColor*=lerp(float3(.63,.81,.82),float3(1.,.98,.96),.44*froth+.56*broken);
    // The sheet is almost glassy at the sill and breaks into bright
    // ropes lower down. Strands accelerate with their individual jet.
    float cascade=uv.x*147.+2.27*sin((uv.y+t)*4.6+Field.x)+7.43*detail;
    float sprayThread=pow(saturate(.5+.5*sin(cascade)),4.);
    float strands=lerp(.69+.32*fibre,.51+.49*burst+.34*sprayThread,broken);
    SurfaceColor*=float3(1.11,1.04,.972)*(.94+.21*sprayThread+.11*burst);
    Alpha=saturate(foam*air*(.42+.55*froth)*torn*(.5+.51*gap)*strands);
    // Torn edges survive longer in the denser fingers of the falling sheet.
    float travelTime=t+uv.y;
    float vein=uv.x*18.3+.84*sin(4.3*travelTime+Field.x)+.54*sin(uv.x*7.+travelTime*6.6);
    float thread=exp2(-8.7*abs(sin(vein+2.04*detail)));
    float burstEdge=smoothstep(.31,.79,detail+.16*billow-.13*burst);
    Alpha*=lerp(.93,1.,air)*(.7+.3*burstEdge+.26*thread);
    Alpha+=foam*(.158*broken*sprayThread*gap+.29*thread*burstEdge)*(1.-Alpha);
    SurfaceColor*=.91+.095*burstEdge+.19*thread;
    // Neighbouring ribbons fan out and break up at different heights.
    float bank=uv.x*9.7+1.31*sin(uv.x*4.1+Field.x)+.78*sin(3.15*travelTime+.6*Field.x);
    float tongue=smoothstep(-.68,.77,cos(bank+1.37*detail));
    float shred=broken*smoothstep(.22,.81,detail+.15*burst+.15*thread);
    float density=lerp(.46,1.23,tongue)*(.79+.27*shred+.22*fibre);
    Alpha=saturate(Alpha*lerp(.95,density,smoothstep(.04,.98,flight))
                   +foam*shred*(.064+.15*sprayThread)*(1.-Alpha));
    SurfaceColor*=lerp(float3(.77,.88,.92),float3(1.1,1.075,1.016),tongue);
    // Clear green inner jets separate from sunlit droplets along the rim.
    float sprayRibbon=sin(31.*uv.x+2.17*detail+1.84*sin(9.2*uv.x+3.6*travelTime));
    float diffuseJet=smoothstep(.43,.86,detail+.15*sprayRibbon-.12*fibre);
    float silver=pow(saturate(.5+.5*sprayRibbon),6.)*smoothstep(.26,.6,veil);
    float prismatic=Beam*pow(saturate(dot(-Gaze,float3(SunNorth,SunEast,SunHeight))),2.);
    float loose=broken*gap*foam;
    Alpha=saturate(Alpha*(.78+.22*diffuseJet+.15*silver)+loose*(.12*diffuseJet+.082*silver)*(1.-Alpha));
    SurfaceColor*=lerp(float3(.68,.865,.91),float3(1.14,1.11,1.09),saturate(.6*diffuseJet+.32*burst+.23*silver));
    SurfaceColor+=float3(.28,.247,.183)*prismatic*silver;
    // Field.y is signed clearance over the actual receiving pool.
    // Break up each impinging strand and kill the submerged portion.
    float above=Field.y+.114*(detail-.48)+.071*burst;
    float impact=1.-smoothstep(.0,1.06,above);
    // A sheet thins between rope-like jets and entrains air just above impact.
    float jetCore=smoothstep(.19,.83,.57*thread+.59*froth+.22*burst);
    float brokenThread=smoothstep(.35,.77,bubbleMap.r+.26*bubbleMap.g+.11*burst);
    float splitJet=broken*(.19+.71*brokenThread+.12*fibre);
    SurfaceColor=lerp(SurfaceColor,whitewater*(.88+.34*bead),splitJet*.29);
    Alpha*=.89+.21*brokenThread;
    float gaps=broken*(1.-jetCore)*(1.-impact);
    Alpha*=1.-.31*gaps;
    float splashMist=saturate(.76*impact+.24*burst)*impact*gap;
    Alpha+=.29*splashMist*(1.-Alpha)*saturate(SprayScale);
    SurfaceColor+=float3(.19,.21,.196)*splashMist;
    Alpha*=smoothstep(-.015,.165,above);
    Alpha*=smoothstep(.0,8.,BottomZ-SurfaceZ);
    SurfaceColor=lerp(SurfaceColor,whitewater*(.88+.43*detail),impact*.57);
    Gloss=lerp(Gloss,.34,thread);
}
else
{
    float2 cloud=uv-.5;
    float fade=saturate(1.-dot(cloud,cloud)*4.);
    if(kind<2.5)
    {
        float waft=sin(9.*uv.y+foam+.68*t)+.55*sin(8.*uv.x+foam*2.-1.7*t);
        float radius=length(cloud)*1.91+.22*(.46-detail)+.065*waft;
        fade*=1.-smoothstep(.32,.99,radius);
        fade*=.66+.44*smoothstep(.23,.81,detail+.2*waft);
        float incidence=saturate(dot(-Gaze,float3(SunNorth,SunEast,SunHeight)));
        float shine=pow(incidence,4.)*Beam;
        SurfaceColor=float3(.83,.884,.94)*(.69+.64*detail)+float3(.69,.53,.29)*shine;
        float curl=sin(cloud.x*16.+3.4*detail-.67*t)+cos(cloud.y*19.+waft*1.79-t);
        fade*=(1.+.51*shine)*(.71+.38*smoothstep(-.95,1.23,curl));
    }
    Gloss=kind<2.5?.84:.19;
    float plume=smoothstep(.16,.84,detail+.23*fade);
    Alpha=kind<2.5?fade*(.043+.51*plume)*SprayScale*lerp(.24,1.,smoothstep(104.,111.,-XY.x)):fade*fade*.88*SprayScale;
    Alpha=saturate(Alpha)*smoothstep(0.,kind<2.5?69.:4.,BottomZ-SurfaceZ);
}

if(kind>3.5)
{
    SurfaceColor=float3(.68,.8,.89);
    Alpha=Rainfall*.33*foam*saturate(4.*uv.y*(1.-uv.y))*(1.-abs(2.*uv.x-1.));
    Gloss=.14;
}
else if(kind<.5)
{
    float2 grid=XY*2.24;
    float2 rp=frac(grid)-.5;
    float age=frac(PhaseSeconds*2.5+frac(sin(dot(floor(grid),float2(13.17,79.1)))*4333.21));
    float crest=Rainfall*(1.-age)*exp2(-259.*pow(abs(length(rp)-.47*age),2.));
    Slope=normalize(Slope+float3(rp.y,-rp.x,0.)*crest);
    Alpha=saturate(Alpha+.083*crest);
}
