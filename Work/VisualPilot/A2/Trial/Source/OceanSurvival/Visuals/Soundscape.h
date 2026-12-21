#pragma once
#include "Footing.h"
#include "../Core/Weather.h"
#include <algorithm>
#include <cstdint>

namespace island
{
// Mono 22.05 kHz. The editor and the development preview feed this same generator.
struct Soundscape
{
    static constexpr int rate=22050;
    uint32_t seed=44917;
    double time=0,rumble=0,wash=0,bass=0,spray=0,shore=0,river=0,falls=0;
    double stepAge=2,impact=0,stepPitch=1;
    double leafLow=0,leafHigh=0,wind=0,bubbleTime=0,bubblePitch=0,bubbleGain=0;
    uint32_t airSeed=754077;

    // The same spatial phase as Wind.hlsl. Adjacent bamboo clumps rustle in one gust.
    static double gust(ocean::V p,double t)
    {
        const auto flow=ocean::climate(t).wind;
        double along=p.dot(flow),across=p.dot(flow.right());
        double wave=std::sin(.183*along-.91*t+.38*std::sin(across*.23-.52*t));
        return .61+.24*wave+.15*std::sin(.31*across+.136*along-1.82*t);
    }
    bool splash=false;
    Footing steps;
    void track(const ocean::Game& g)
    {
        if(!steps.advance(g)) return;
        stepAge=0;
        impact=steps.landing?1.28:.84;
        stepPitch=.94+.12*std::sin(g.time*5.3);
        splash=feetInCreek(g) || g.z<ocean::sea(g.pos,g.time);
    }

    void render(const ocean::Game& g,int16_t* target,int count)
    {
        double elevation=ocean::terrain(g.pos);
        double coast=std::exp(-.19*std::max(0.,elevation));
        auto sky=ocean::climate(g.time);
        const bool underwater=g.diving();
        double breeze=gust(g.pos,g.time)*(.38+1.08*sky.force);
        double canopy=creek::ease(1.4,4.7,elevation)*(1.-creek::ease(40.,59.,elevation));
        double leaves=underwater?0.:canopy*(.008+.052*breeze*breeze);
        double tide=underwater?.025:(g.swimming?.12:.074*coast);
        double nearby=std::exp(-.27*std::max(0.,creek::bank(g.pos)));
        double roar=std::exp(-.046*creek::falls(g.pos));
        for(int i=0;i<count;i++)
        {
            time+=1./rate;
            stepAge+=1./rate;
            seed=1664525u*seed+1013904223u;
            double noise=(seed>>8)/8388608.-1.;
            rumble+=.025*(noise-rumble);
            wash+=.26*(noise-wash);
            bass+=.013*(rumble-bass);
            spray+=.56*(noise-spray);
            shore+=(tide-shore)*.001;
            river+=(nearby-river)*.001;
            falls+=(roar-falls)*.001;
            double cycle=.68+.27*std::sin(time*1.04)+.05*std::cos(time*3.6);
            double wave=shore*cycle*(rumble*1.7+wash*.48)*(.76+sky.swell*1.52);
            double brook=river*(.036+.006*std::sin(5.*time))*(wash+.12*noise);
            double cascade=falls*(.25*rumble+.11*wash+.028*noise);
            airSeed=1664525u*airSeed+1013904223u;
            double air=(airSeed>>8)/8388608.-1.;
            wind+=.00056*(leaves-wind);
            leafHigh+=.77*(air-leafHigh);
            leafLow+=.14*(air-leafLow);
            double rustle=wind*(leafHigh-leafLow)*(.69+.18*std::sin(18.73*time)+.13*std::cos(23.7*time));
            // Sparse rising transients in the shallow reaches, below the waterfall roar.
            if(airSeed<730000u)
            {
                bubbleTime=0;
                bubblePitch=440.+double((airSeed>>3)%947u);
                bubbleGain=.011*river*(1.-falls);
            }
            double bubble=0;
            if(bubbleTime<.084)
            {
                bubbleTime+=1./rate;
                bubble=bubbleGain*std::sin(ocean::tau*bubblePitch*bubbleTime*(1.+.97*bubbleTime))*
                    std::min(1.,bubbleTime*621.)*std::exp(-58.*bubbleTime);
            }
            double rainfall=underwater?0.:sky.rain*(.027*air+.036*wash+.19*bass);
            double stepSound=0;
            if(stepAge<.44)
            {
                double t=stepAge*stepPitch;
                double attack=std::min(1.,t*140.);
                double contact=std::exp(-27.*t);
                double toe=std::exp(-31.*std::abs(t-.096));
                double sole=(rumble-bass)*.73+.051*std::sin(490.*t-179.*t*t);
                stepSound=impact*attack*(sole*(contact+.38*toe)+wash*.094*toe);
                if(splash)
                {
                    double drops=.62+.38*std::sin(152.*t+2.*std::sin(67.*t));
                    stepSound+=.18*attack*drops*(spray-.62*wash)*(2.1*contact+1.7*toe+std::exp(-11.*t));
                }
            }
            target[i]=int16_t(32000.*std::clamp(wave+brook+cascade+stepSound+rustle+bubble+rainfall,-1.,1.));
        }
    }
};
}
