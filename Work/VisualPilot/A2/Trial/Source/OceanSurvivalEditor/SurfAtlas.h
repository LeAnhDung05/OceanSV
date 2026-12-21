#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace surf
{
// Repeat the lattice indices before hashing, keeping value and slope
// continuous at tile boundaries. Generated once by OceanPrepare.
inline double lattice(int x,int y,int period,uint32_t seed)
{
    uint32_t h=uint32_t((x%period+period)%period)*1597334677u+
               uint32_t((y%period+period)%period)*3812015801u+seed;
    h=(h^(h>>16))*2246822519u;
    h=(h^(h>>13))*3266489917u;
    return double((h^(h>>16))>>8)/16777216.;
}
inline double noise(double x,double y,int period,uint32_t seed)
{
    x*=period; y*=period;
    const int i=int(std::floor(x)),j=int(std::floor(y));
    x-=i; y-=j;
    x=x*x*(3.-2.*x); y=y*y*(3.-2.*y);
    auto line=[&](int k){return (1.-x)*lattice(i,k,period,seed)+x*lattice(i+1,k,period,seed);};
    return (1.-y)*line(j)+y*line(j+1);
}
struct Sample { double density,edge,core,grain; };
inline Sample sample(double u,double v)
{
    double x=u+.059*noise(u,v,6,771)+.014*noise(u,v,24,2);
    double y=v+.054*noise(u,v,6,233)+.017*noise(u,v,25,336);
    double band=0.,weight=.465;
    for(int i=0;i<6;++i)
    {
        band+=weight*noise(x,y,7<<i,173u+uint32_t(i)*311u);
        weight*=.55;
    }
    constexpr int cells=39;
    x*=cells; y*=cells;
    const int a=int(std::floor(x)),b=int(std::floor(y));
    double first=4.,second=4.;
    for(int i=a-1;i<=a+1;++i)
        for(int j=b-1;j<=b+1;++j)
        {
            const double dx=i+.12+.76*lattice(i,j,cells,131)-x;
            const double dy=j+.12+.76*lattice(i,j,cells,391)-y;
            const double r=dx*dx+dy*dy;
            second=std::min(second,std::max(first,r));
            first=std::min(first,r);
        }
    double r=std::sqrt(first);
    return {std::clamp(band,0.,1.),std::exp(-12.*(std::sqrt(second)-r)),
            std::clamp(1.-1.63*r,0.,1.),noise(u,v,189,129)};
}
}
