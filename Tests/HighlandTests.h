#pragma once
#include "Survival.h"
#include "../Source/OceanSurvivalEditor/SurfAtlas.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

inline void highlandTests()
{
    using namespace ocean;
    // This binary was written by the actual v1.4 simulation with a raft
    // near the old coast. The same coordinates are on the new land bridge.
    std::ifstream stream("Tests/Fixtures/OSV1-raft.bin",std::ios::binary);
    std::vector<uint8_t> saved((std::istreambuf_iterator<char>(stream)),std::istreambuf_iterator<char>());
    Game g;
    assert(baseTerrain({-390,-65})< -1. && terrain({-390,-65})>1.);
    assert(g.load(saved.data(),saved.size()) && g.riding() && g.bag[Stone]==9 && g.boat==0);
    assert((g.buildings[0].pos-g.pos).len()<.001 && terrain(g.pos)<-2.);
    assert(g.sources[74].cuts==2 && g.sources[720].backAt==720.);
    assert(g.sources.size()==1276 && g.sources.back().backAt==0.);
    g.sources.back().backAt=90.;
    auto v2=g.save();
    Game fresh;
    assert(fresh.sources.back().backAt==0. && fresh.load(v2.data(),v2.size()) && fresh.save()==v2);
    std::cout<<"PASS  OSV1 raft and inventory migration, independent OSV2 resource timers\n";

    // Survey one-metre cells on a common datum. Flood-fill from the
    // original camp to distinguish connected land from detached stacks.
    constexpr int Width=660,Height=810;
    std::vector<uint8_t> land(Width*Height);
    int added=0,old=0,area=0;
    for(int x=0;x<Height;++x)
        for(int y=0;y<Width;++y)
        {
            V site{x-735.5,y-439.5};
            double before=baseTerrain(site),now=terrain(site);
            assert(now>=before-1.e-9 && std::isfinite(now));
            if(site.x> -226.) assert(now==before);
            old+=before>.22;
            if(now<=.22) continue;
            assert(islandAt(site)==0 && now<95.);
            ++area;
            if(before<=.22) ++added;
            assert(x>0 && y>0 && x+1<Height && y+1<Width);
            land[x*Width+y]=1;
        }
    int origin=705*Width+350;
    std::vector<int> open{origin};
    land[origin]=0;
    for(size_t i=0;i<open.size();++i)
        for(int d:{1,-1,Width,-Width})
        {
            int n=open[i]+d;
            if(land[n]) { land[n]=0; open.push_back(n); }
        }
    assert(added>90000 && old>64000 && area>old*2.35 && open.size()>.985*area);
    std::cout<<"PASS  Binh Minh dry area "<<old<<" -> "<<area<<" m2, connected "<<open.size()<<" m2\n";

    // Exercise real movement and collision through the pass at walking
    // speed, with no jumping, sprinting or teleporting along the route.
    Game walker;
    walker.pos={-320.,passEast(-320.)};
    walker.z=terrain(walker.pos);
    for(int i=0;i<3000 && walker.pos.x> -468.;++i)
    {
        const double goal=walker.pos.x-.46;
        auto delta=V{goal,passEast(goal)}-walker.pos;
        walker.yaw=std::atan2(delta.y,delta.x);
        walker.tick(1./60.,{1.,0.});
        assert(!walker.dead() && !walker.swimming);
    }
    assert(walker.pos.x<=-468.);
    std::cout<<"PASS  walked southern pass in "<<walker.time<<" seconds\n";

    for(int j=0;j<193;j++)
    {
        const double u=j*.013569-.52,v=.005833*j;
        auto a=surf::sample(u,v),b=surf::sample(u-1.,v+1.);
        for(auto value:{a.density,a.edge,a.core,a.grain}) assert(value>=0. && value<=1.);
        for(auto delta:{a.density-b.density,a.edge-b.edge,a.core-b.core,a.grain-b.grain})
            assert(std::abs(delta)<1.e-9);
    }
    std::cout<<"PASS  four continuous, periodic surf mask channels\n";
}
