#pragma once
#include "Survival.h"
#include <algorithm>

// Station s increases upstream, opposite world X. All widths are half widths, in metres.
namespace creek
{
using ocean::V;
inline double ease(double low,double high,double x)
{
    double t=std::clamp((x-low)/(high-low),0.,1.);
    return t*t*(3.-2.*t);
}
inline double bell(double v) { return std::exp(-v*v); }
inline double axis(double s)
{
    return -73.8+9.1*(1.-ease(36,54,s))+1.75*std::sin((s-57)*.19)
           +.55*std::sin(.28*s+.47)+1.04*bell((s-86.)/3.8)-.85*ease(101,116,s);
}
inline V center(double s) { return {-s,axis(s)}; }
inline double width(double s)
{
    return 2.08+.32*std::sin(.32*s)+.19*std::sin(.67*s)
        +2.58*bell((s-114.)/5.)+.86*bell((s-32.)/6.);
}
inline double level(double s)
{
    return .071*(s-31.)+.31*ease(59.,61.,s)+.51*ease(78.,79.6,s)
        +.56*ease(92.5,94.,s)+.83*ease(103.5,105.,s)+25.4*ease(118.,120.,s);
}
inline double bank(V p)
{
    double s=-p.x;
    if(s<22 || s>137 || p.y< -99 || p.y> -42) return 1000.;
    return std::abs(p.y-axis(s))-width(s);
}
inline bool ford(V p)
{
    return -p.x>36 && -p.x<134 && bank(p)<-.06 && (p.x> -118 || p.x< -120);
}
inline double falls(V p) { return std::sqrt((p-center(115.)).len2()); }

inline double carve(V p,double previous)
{
    double s=-p.x;
    if(s<21 || s>142 || p.y< -100 || p.y> -39) return previous;
    double y=p.y-axis(s), d=std::abs(y), w=width(s);
    double gorge=8.5+5.2*ease(65,111,s)+1.14*std::sin(s*.53+y*.3);
    if(d>w+gorge) return previous;
    double weight=(1.-ease(w+1.5,w+gorge,d))*ease(21,32,s)*(1.-ease(134,142,s));
    double depth=.44+.13*std::sin(.83*s+.7*y)+.08*std::sin(2.7*s-1.6*y)+.38*bell((s-114.)/4.);
    double rock=.18*std::sin(y*1.72+s*.86)+.11*std::cos(2.3*y-s*1.82);
    double channel=level(s)-depth*(1.-ease(.43*w,w,d));
    channel+=std::max(0.,d-w)*(.34+.22*ease(70,110,s)) + rock*ease(w,w+2.,d);
    // Cap the headwater with rock and open the estuary to the sea.
    channel+=2.1*ease(131,135,s);
    if(s<31) channel=std::min(channel,previous);
    return previous+(channel-previous)*weight;
}
inline double turbulence(double s)
{
    return std::min(1.,.90*bell((s-115.)/2.6)+.88*bell((s-103.8)/1.29)
        +.74*bell((s-92.9)/1.26)+.64*bell((s-78.4)/1.52)+.53*bell((s-59.4)/1.6));
}
}
