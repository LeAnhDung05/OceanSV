#pragma once
#include "Survival.h"
#include <algorithm>

namespace ocean
{
// A single clock drives wind, rainfall, sea state and drying. No unsaved RNG
// or wall clock, so loading a save or sleeping to dawn restores the same front.
struct Climate
{
    V wind;
    double force,cloud,rain,wet,swell;
};

inline double weatherRamp(double from,double to,double t)
{
    const double a=std::clamp((t-from)/(to-from),0.,1.);
    return a*a*(3.-2.*a);
}
inline Climate climate(double t)
{
    const double cycle=std::floor(t/486.);
    const double z=t-cycle*486.;
    const double strength=.82+.18*std::cos(2.41*cycle);
    auto pulse=[z](double a,double b,double c,double d)
    {
        return weatherRamp(a,b,z)*(1.-weatherRamp(c,d,z));
    };
    const double rain=strength*pulse(167.,209.,269.,324.);
    const double wet=strength*pulse(167.,203.,312.,441.);
    const double cloud=.095+.083*(1.+std::sin(.024*t+1.3))+.73*pulse(85.,192.,278.,372.);
    const double force=.215+.065*std::cos(.057*t)+.71*strength*pulse(72.,205.,263.,355.);
    // Wind-driven longer waves peak later than the gust front and take longer to subside.
    const double swell=strength*pulse(97.,234.,294.,421.);
    const double heading=.43+.32*std::sin(.013*t)-.93*pulse(113.,226.,282.,370.);
    return {dir(heading),force,cloud,rain,wet,swell};
}

struct SunPath
{
    V horizontal; // points toward the sun, +X north and +Y east
    double height,daylight,beam;
};
inline SunPath sunlight(double hour,const Climate& sky)
{
    // Equinox at a representative 16 degrees north. Azimuth is derived from
    // the same direction as the light source, including at the horizon.
    constexpr double latitude=16.*tau/360.;
    double h=(hour-12.)*tau/24.;
    double altitude=std::cos(latitude)*std::cos(h);
    double day=weatherRamp(-.092,.162,altitude);
    double direct=weatherRamp(-.014,.207,altitude)*(1.-.90*sky.cloud*sky.cloud)*(1.-.63*sky.rain);
    return {{-std::sin(latitude)*std::cos(h),-std::sin(h)},altitude,day,direct};
}
}
