#pragma once
#include "../Core/Stream.h"

namespace island
{
inline bool feetInCreek(const ocean::Game& g)
{
    return creek::ford(g.pos) && g.z<creek::level(-g.pos.x);
}
inline double strideMetres(const ocean::Game& g,double speed)
{
    return feetInCreek(g)?1.79:2.11+.78*creek::ease(3.7,6.7,speed);
}

// Foot contacts are tied to distance travelled, never to camera rotation.
// Accumulate fractional steps so changing surfaces cannot produce an extra step.
struct Footing
{
    ocean::V prev{};
    double clock=-1,progress=0,priorVz=0;
    bool landing=false,reset=false;
    int foot=1;
    bool advance(const ocean::Game& g)
    {
        const double moved=(g.pos-prev).len(),dt=g.time-clock;
        reset=clock<0 || dt<0 || dt>.5 || moved>1.3;
        prev=g.pos;
        clock=g.time;
        if(reset) { progress=0; foot=1; priorVz=0; }
        const bool ground=!g.swimming && !g.riding() && std::abs(g.vz)<.04;
        landing=ground && priorVz< -2.;
        priorVz=g.vz;
        if(!ground || landing) progress=0;
        else if(!reset && dt>0.) progress+=2.*moved/strideMetres(g,moved/dt);
        if(!landing && progress<1.) return false;
        progress=std::fmod(progress,1.);
        foot=-foot;
        return true;
    }
};
}
