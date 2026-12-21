// World position offset in cm. The topology stays resident on the GPU.
float t=PhaseSeconds;
float2 wind=float2(WindX,WindY);
float kind=Attrib.x;
float u=Coord.x;
float v=Coord.y;
if(kind<.5)
{
    float phase=Field.y+t;
    float z=(.52+2.63*Attrib.y)*(sin(phase*9.+u*2.)+.47*sin(phase*13.-4.1*u));
    float ripple=sin(phase*16.+2.45*sin(3.*u+v))*.92;
    float eddy=cos(u*6.71+sin(phase*7.)+2.1*v);
    float energy=Attrib.y*saturate(Field.x*5.);
    return float3(energy*.82*eddy,energy*1.42*sin(phase*4.4-1.8*v),saturate(Field.x*4.)*z+energy*(ripple+.81*eddy));
}
if(kind<1.5)
{
    float phase=1.6*(v+t);
    float x=7.9*sin(6.*phase-1.7*u)+7.1*cos(12.*phase+4.3*u);
    float y=4.1*sin(2.4*u+6.*phase)+4.8*cos(13.*phase-3.*u);
    float fall=-v;
    float2 crosswind=wind*Gale*(fall*fall)*(5.6+2.4*sin(.94*t+Field.x));
    // Near the lip the flow stays attached. In free flight, adjacent jets
    // respond at different times to the gust they passed through on release.
    float breakup=smoothstep(.14,2.1,fall);
    float release=t-fall;
    float jet=Field.x;
    float2 flutter=float2(cos(jet*7.2+release*3.6),sin(-jet*1.3+4.1*release));
    float2 impulse=flutter*breakup*(7.+12.*Gale);
    float surge=sin(3.48*release+.68*jet);
    float fringe=breakup*breakup*(1.-.51*Attrib.y);
    impulse+=fringe*float2(12.*surge,19.*sin(2.7*release+jet*2.42));
    return float3(float2(x,y)*fall*.56+crosswind+impulse,fringe*11.*surge);
}
if(kind>3.5) return float3(0.,0.,0.);
float k=Attrib.y;
if(kind<2.5)
{
    float breeze=.48+.34*sin(t*.76-.84*k);
    float2 gust=wind*Gale*(31.+55.*breeze);
    float plume=sin(3.14*v)*cos(k*2.7+t*1.27);
    gust+=float2(cos(k),sin(k))*v*v*(29.+15.*sin(.86*t+k));
    return float3(float2(26.*breeze+12.*plume,19.*sin(k+t*.77))+gust,21.*cos(1.2*k+.86*t)+11.*plume)*v;
}
float scale=Field.x;
float launch=(2.1+3.91*frac(k*.897))*sqrt(scale);
float age=frac(t*4.905/launch+k*.712)*launch/4.905;
float2 side=float2(.77+.55*cos(k),1.34*sin(k*3.76));
return 100.*float3((side+.47*Gale*wind)*age*scale,age*(launch-4.905*age)-.08);
