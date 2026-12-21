#pragma once
#include "../Core/Flora.h"
#include "Footing.h"
#include <array>
#include <vector>

namespace creek
{
// Row-major patches. Normals face upward in the stream and downstream on the curtain.
struct Point
{
    V pos;
    double z,u,v,kind,weight;
    double nx=0,ny=0,nz=1;
    double depth=0,travel=0; // river depth / transit time, or jet id / clearance above pool
};
struct Patch
{
    int cols;
    std::vector<Point> points;
};
template<class Sample>
inline Patch surface(int widthSteps,int rowSteps,Sample sample)
{
    Patch patch{widthSteps+1,{}};
    auto& pts=patch.points;
    pts.reserve((widthSteps+1)*(rowSteps+1));
    for(int j=0;j<=rowSteps;j++)
        for(int i=0;i<=widthSteps;i++) pts.push_back(sample(double(i)/widthSteps,double(j)/rowSteps));
    for(int j=0;j<=rowSteps;j++)
        for(int i=0;i<=widthSteps;i++)
        {
            int k=j*patch.cols+i;
            auto& p=pts[k];
            const auto& l=pts[k-(i>0)],&r=pts[k+(i<widthSteps)];
            const auto& b=pts[k-(j>0?patch.cols:0)],&a=pts[k+(j<rowSteps?patch.cols:0)];
            V x=r.pos-l.pos,y=a.pos-b.pos;
            double xz=r.z-l.z,yz=a.z-b.z;
            double nx=x.y*yz-xz*y.y,ny=xz*y.x-x.x*yz,nz=x.x*y.y-x.y*y.x;
            double mag=std::sqrt(nx*nx+ny*ny+nz*nz);
            if(mag>1.e-10) { p.nx=nx/mag; p.ny=ny/mag; p.nz=nz/mag; }
        }
    return patch;
}

// Steep reaches accelerate, while the wide plunge pool brakes the flow.
// Integrate reciprocal speed along the channel, so pattern phase stays continuous.
inline double speed(double s)
{
    const double slope=(level(s+.1)-level(s-.1))/.2;
    return std::clamp((1.11+3.4*std::max(0.,slope)) * 2.08/width(s),.56,3.96);
}

struct Boulder { V pos; double radius; };
inline std::vector<Boulder> submergedRocks(const ocean::Game& game)
{
    std::vector<Boulder> result;
    for(const auto& tile:island::vegetation(game))
        for(const auto& plant:tile.objects)
        {
            if(std::strcmp(plant.name,"Crag") || bank(plant.position)>.54) continue;
            if(plant.base+plant.scale*.71>level(-plant.position.x))
                result.push_back({plant.position,.82*plant.scale});
        }
    return result;
}

inline double disturbance(V p,const std::vector<Boulder>& rocks)
{
    double wake=0.;
    for(const auto& rock:rocks)
    {
        V d=p-rock.pos;
        if(std::abs(d.y)>2. || d.x< -1.8 || d.x>3.2) continue;
        double r=rock.radius;
        double edge=bell((d.len()-r)/(.13+.17*r));
        double trail=bell((d.x-r)/(.4+1.13*r))*bell((std::abs(d.y)-r*.82)/(.12+.23*r));
        wake=std::max(wake,.52*edge+.51*trail);
    }
    return std::min(1.,wake);
}

// Footfalls are emitted on distance crossings, never just because the camera moves.
struct Ring { V center; double born=-5,strength=0; };
struct Tracks
{
    Ring newest{},older{};
    island::Footing steps;
    void tick(const ocean::Game& game)
    {
        const bool hit=steps.advance(game);
        if(steps.reset) { newest={}; older={}; }
        if(!hit || !island::feetInCreek(game)) return;
        older=newest;
        newest={game.pos+ocean::dir(game.yaw).right()*(steps.foot*.134),game.time,steps.landing?1.:.69};
    }
};

inline std::vector<Patch> buildFlow(const std::vector<Boulder>& rocks={})
{
    std::vector<Patch> out;
    // The vertical clearance of each strand is interpolated to pixels.
    // Use the same impact points for the spray and the returning foam.
    std::array<V,47> strikes{};
    auto run=[&](double from,double to)
    {
        double seconds=0,previous=from;
        out.push_back(surface(44,int((to-from)*9),[&](double u,double v)
        {
            double s=from+v*(to-from);
            if(previous<s)
            {
                seconds+=(center(s)-center(previous)).len()/speed(.5*(s+previous));
                previous=s;
            }
            double y=(u*2.-1.)*(width(s)+.47);
            V p=center(s)+V{0,y};
            double wake=disturbance(p,rocks);
            double plunge=turbulence(s)*(.68+.32*bell(y*.52));
            // Emergent rocks disturb the current locally. Keep slow margins clear.
            double foam=std::min(1.,plunge*(.73+.27*std::sin(s*3.6+y*2.1))+.74*wake);
            double ripple=std::sin(s*4.71+y*.97+std::sin(y*4.1))+.46*std::cos(10.*s-4.*y);
            Point point{p,level(s)+(.003+.018*foam)*ripple+.038*wake,y,s,0.,foam};
            point.depth=std::clamp(level(s)-ocean::terrain(p),0.,1.3);
            point.travel=seconds;
            return point;
        }));
    };
    run(24.,118.02);
    run(119.97,134.);

    // Narrow water strands with separate speeds and air gaps. The wide rear veil is
    // intentionally broken up; adjacent jets expand and flutter as they accelerate.
    for(int i=0;i<47;i++)
    {
        double k=i*2.399963;
        bool fringe=i>=27;
        double lane=i==0?0.:(i-13.5)*.199+.103*std::sin(k);
        if(i>0) lane+=.23*std::sin(lane*3.4+.22);
        if(fringe) lane=(i-36.5)*.289+.149*std::cos(2.3*k);
        double launch=i==0?1.22:1.29+1.46*(.5+.5*std::cos(k*3.41));
        double spread=i==0?2.47:.105+.165*(.5+.5*std::sin(k*4.27));
        if(fringe)
        {
            spread=.026+.068*(.5+.5*std::sin(4.77*k));
            launch=1.41+1.46*(.5+.5*std::cos(3.7*k));
        }
        out.push_back(surface(i==0?52:(fringe?4:7),112,[=](double u,double v)
        {
            double t=(1.-v)*2.37,edge=u*2.-1.;
            // A jet initially contracts as flow accelerates, then breaks into
            // broad aerated filaments. Leave the wide rear veil continuous.
            const double ribbon=i==0?1.:1.-.32*ease(.08,1.13,t)+.81*ease(1.23,2.36,t);
            double across=lane+edge*spread*ribbon;
            if(fringe) across+=t*t*.081*std::sin(5.7*k+1.7*t);
            double speedBias=.16*std::sin(5.7*across)+.034*std::cos(11.*across);
            double s=120.14-(launch+speedBias)*t-.043*std::sin(9.*across+k);
            double y=axis(120.)+across*(1.+.066*t*t)+t*.089*std::sin(6.*across+3.*t+k);
            // Cross-flow and entrained air fan the lower sheet out into spray.
            const double drift=ease(.51,2.23,t);
            y+=.21*drift*t*std::sin(k*2.56);
            s+=.115*drift*std::cos(3.77*k+2.9*t);
            y+=drift*(.068*std::sin(21.4*t+2.11*k)+.04*std::sin(37.7*t+2.8*k+across));
            s+=drift*.052*std::sin(26.2*t+.64*k+3.*across);
            double z=level(120.14)-4.905*t*t-.21*t+.031*std::sin(k+across*5.);
            double core=(1.-ease(.34,1.,std::abs(edge)))*(i==0?.42:.96);
            // The rock sill splits the fall. Open notches survive to the plunge pool.
            core*=1.-.91*bell((lane-.67)/.39)-.68*bell((lane+1.62)/.24);
            if(i==0) core*=.49-.41*bell((across-.61)/.37);
            core*=1.-.17*ease(.8,2.21,t)*(.5+.5*std::sin(17.*across+1.16*k));
            if(fringe) core*=.81*(1.-.47*ease(1.09,2.26,t));
            Point point{{-s,y},z,across+k*3.,-t,1.,core};
            point.depth=k;
            // The elevated feeder stream is not a second pool. Extend
            // the pool plane underneath the final two metres of cliff.
            point.travel=z-level(std::min(s,118.));
            return point;
        }));
        const auto& sheet=out.back();
        // Interpolate the centre filament at the pool plane instead of
        // snapping to one of the rows (up to half a metre apart).
        V prev{};
        double below=0.;
        for(size_t j=0;j<sheet.points.size();j+=sheet.cols)
        {
            const auto& a=sheet.points[j+(sheet.cols-1)/2];
            const auto& b=sheet.points[j+sheet.cols/2];
            const V here=(a.pos+b.pos)*.5;
            const double clearance=.5*(a.travel+b.travel);
            if(clearance>0.)
            {
                strikes[i]=prev+(here-prev)*(-below/(clearance-below));
                break;
            }
            prev=here;
            below=clearance;
        }
    }
    // Transport the impact downstream with a soft footprint per jet.
    for(auto& pt:out.front().points)
    {
        if(pt.v<106. || pt.v>118.) continue;
        double air=0.;
        for(int jet=1;jet<27;++jet)
        {
            V delta=pt.pos-strikes[jet];
            double width=.38+.115*std::max(0.,delta.x);
            double dx=(delta.x-.46)/(delta.x<.46?.84:2.06);
            double dy=delta.y/width;
            air=std::max(air,std::exp(-dx*dx-dy*dy));
        }
        pt.weight=std::min(1.,pt.weight*.54+.76*air);
    }
    // Overlapping soft volumetric-feel spray plumes at the foot of Thac May and lower rapids.
    // Keep exact topology count (20 plumes, 976 drops) for RavineTests continuity while
    // expanding plume scale and vertical mist reach around the plunge pool.
    for(int i=0;i<20;++i)
    {
        double k=i*2.39996;
        double s=i<17?103.3:(i<19?92.58:78.1);
        double size=i<14?1.95+2.05*(.5+.5*std::sin(3*k)):.92;
        V origin=i<14?strikes[1+2*i]+V{.42+.45*std::cos(k),.34*std::sin(k)}:
                      center(s)+V{0,std::cos(1.73*k)*size*.81};
        s=-origin.x;
        V axisY=ocean::dir(k);
        double lift=i<14?(i%3==0?.45:.08):0.;
        out.push_back(surface(9,7,[=](double u,double v)
        {
            double x=2*u-1.,h=2*v-1.;
            V at=origin+axisY*(x*size)+axisY.right()*(.28*size*(1.-x*x)*(1.-h*h));
            return Point{at,level(s)+lift+size*(1.44*v-.30),u,v,2.,k};
        }));
    }
    // Fixed topology, different launch phases. The vertex shader describes the
    // ballistic arc and resets each droplet below the impact surface.
    for(int i=0;i<976;++i)
    {
        double k=i*2.399963;
        double s=i<386?103.36:(i<420?92.6:78.13);
        double h=i<340?1.08:(i>=448?(.62+.86*(.5+.5*std::cos(k*3.8))):.44);
        double radius=std::sqrt(h)*(.010+.030*(.5+.5*std::sin(k*3.79)));
        V origin=(i<340 || i>=448)?strikes[1+i%46]+V{.18+.72*std::cos(k),.58*std::sin(k*1.62)}:
                      center(s)+V{0,h*2.87*std::sin(k*1.62)};
        s=-origin.x;
        V tangent=ocean::dir(k);
        out.push_back(surface(1,1,[=](double u,double v)
        {
            Point drop{origin+tangent*((2*u-1)*radius),level(s)+radius*3.6*(v-.5),u,v,3.,k};
            drop.depth=h;
            return drop;
        }));
    }
    return out;
}
}
