float2 Field=WorldCM.xy*.01;
// World-space gusts move along the valley. Growth.x is the elastic compliance
// at this height, AnchorPhase is constant over a plant. Roots and props stay pinned.
float flex=min(1.66,Growth.x*PlantScale);
float tip=saturate(Attrib.y);
if(flex==0. && tip==0.) return float3(0.,0.,0.);
float t=PhaseSeconds;
float along=dot(Field,float2(WindX,WindY));
float across=dot(Field,float2(-WindY,WindX));
float wave=sin(.183*along-.91*t+.38*sin(across*.23-.52*t));
float gust=.61+.24*wave+.15*sin(.31*across+.136*along-1.82*t);
float phase=Growth.y+AnchorPhase+.32*along-2.37*t;
float bend=flex*(.27+.73*gust)*(.61+.63*sin(phase)+.19*sin(.51*phase+1.6));
float whip=tip*(.23+.77*gust);
float flutter=sin(2.7*along-6.36*t+1.35*sin(across*1.7+t*2.49));
float reach=21.*bend+whip*(5.47*wave+2.1*flutter);
float side=5.1*flex*cos(.74*phase)+whip*3.3*sin(phase+across*.89);
float undergrowth=smoothstep(8.5,10.,Attrib.x)*(1.-smoothstep(11.,12.,Attrib.x));
float run=sin(1.64*along+.72*sin(1.14*across)-3.76*t);
float brush=undergrowth*tip*flex*smoothstep(.06,.91,run);
reach+=brush*6.8;
side+=brush*3.4*cos(.89*across-.57*t);
return BreezeScale*(.27+1.51*Gale)*float3(WindX*reach-WindY*side,WindY*reach+WindX*side,
              -flex*1.16*abs(bend)+whip*(3.61*flutter+1.3*sin(2.36*phase)));
