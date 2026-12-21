#pragma once
#include "../Source/OceanSurvival/Visuals/ForestFloor.h"
#include "../Source/OceanSurvival/Visuals/IslandArt.h"
#include <cassert>
#include <iostream>
#include <set>

inline void weatherTests(const island::Library& models)
{
    using namespace ocean;
    using namespace island;
    const auto clear=climate(13.),storm=climate(247.),recovery=climate(360.);
    assert(clear.rain==0. && storm.rain>.9 && storm.force>clear.force*2.);
    assert(recovery.wet>.5 && recovery.rain==0. && recovery.swell>.24);
    assert(climate(148.).force>clear.force && climate(148.).rain==0.);
    for(int k=0;k<=10000;k++)
    {
        double t=k*.29;
        auto a=climate(t),b=climate(t+.0001);
        for(double v:{a.force,a.rain,a.cloud,a.swell,a.wet}) assert(v>=0. && v<=1.);
        assert(std::abs(a.wind.len()-1.)<1.e-10);
        assert(std::abs(a.force-b.force)+std::abs(a.wet-b.wet)+(a.wind-b.wind).len()<.00002);
        auto sun=sunlight(std::fmod(t,24.),a);
        assert(std::abs(sun.horizontal.len2()+sun.height*sun.height-1.)<1.e-10);
        assert(sun.beam>=0. && sun.beam<=1. && sun.daylight>=0. && sun.daylight<=1.);
    }
    for(int k=1;k<10;k++)
        assert(std::abs(climate(486.*k-.0001).force-climate(486.*k).force)<.00001);
    assert(sunlight(6,clear).horizontal.y>.999 && sunlight(18,clear).horizontal.y<-.999);
    auto noon=sunlight(12,clear);
    assert(noon.height>.93 && noon.horizontal.x<0. && std::abs(noon.horizontal.y)<1.e-8);
    assert(sunlight(0,clear).beam==0 && sunlight(12,storm).beam<.1*noon.beam);
    std::cout<<"PASS  weather continuity, wind lead, delayed drying, equinox solar direction and cloud cover\n";

    double calmPower=0,stormPower=0;
    int caps=0;
    for(int i=0;i<4096;i++)
    {
        V p{441.+(i%64)*.67,488.+(i/64)*.67};
        auto calm=sampleWater(p,13.),rough=sampleWater(p,247.);
        calmPower+=calm.height*calm.height;
        stormPower+=rough.height*rough.height;
        assert(calm.depth>10 && rough.depth>10);
        caps+=rough.foam>.45;
    }
    assert(stormPower>6.*calmPower && caps>10);
    assert(rainfall({0,0},1,13.,clear).empty());
    auto rain=rainfall({7,2},3.,247.,storm),back=rainfall({7,2},3.,247.,storm);
    assert(rain.size()==2304 && back.size()==rain.size());
    for(size_t i=0;i<rain.size();i++)
    {
        const auto& r=rain[i];
        assert((r.point-back[i].point).len2()==0 && r.z==back[i].z);
        assert(std::abs(r.point.x-7.)<=12 && std::abs(r.point.y-2.)<=12);
        assert(r.z>=-.8 && r.z<=8.7 && r.span>=.105 && r.span<=.221);
    }
    std::cout<<"PASS  storm to calm RMS wave height ratio "<<std::sqrt(stormPower/calmPower)
             <<", deep whitecaps and repeatable rain field\n";

    auto center=patchAt({-55.1,-90.5});
    assert(center.first==-12 && center.second==-19);
    std::set<int> storage;
    std::set<std::string> species;
    size_t triangles=0;
    constexpr int radius=patchSide/2;
    for(int i=-radius;i<=radius;i++) for(int j=-radius;j<=radius;j++)
    {
        PatchId id{center.first+i,center.second+j};
        int slot=patchSlot(id);
        assert(slot>=0 && slot<patchSide*patchSide && storage.insert(slot).second);
        assert(patchSlot({id.first+patchSide,id.second})==slot);
        auto patch=floorPatch(id),again=floorPatch(id);
        assert(patch.size()==again.size());
        for(size_t k=0;k<patch.size();k++)
        {
            const auto& plant=patch[k];
            assert(patchAt(plant.position)==id && creek::bank(plant.position)>=-.16);
            assert((plant.position-again[k].position).len2()==0 && plant.scale==again[k].scale);
            assert(!std::strcmp(plant.name,again[k].name));
            species.insert(plant.name);
            triangles+=models.parts.at(plant.name).indices.size()/3;
        }
    }
    assert(storage.size()==size_t(patchSide*patchSide) && triangles<3800000);
    for(auto key:{"FineGrass","WoodSorrel","SunDaisy","Sedge","ShadeGrass","BambooMat","MossSlab","WildFern","WildFernB","WildFernC","GrassA","GrassB","GrassC","Litter"})
        assert(species.count(key));
    size_t wrack=0;
    auto beach=patchAt({-24.,-90.});
    for(int i=-2;i<=2;i++) for(int j=-2;j<=2;j++)
        for(const auto& obj:floorPatch({beach.first+i,beach.second+j}))
            if(!std::strcmp(obj.name,"Tideline"))
            {
                assert(obj.base>0. && obj.base<.81);
                ++wrack;
            }
    assert(wrack>0);
    for(auto key:{"MossSlab","BambooMat","StoneA","StoneB","StoneC","StoneD","Tideline"})
        assert(windWeight(key,{},1.,1.).bend==0 && windWeight(key,{},1.,1.).flutter==0);
    std::cout<<"PASS  "<<storage.size()<<" reusable floor patches, reproducible ferns, grass and litter, "<<triangles<<" detail triangles\n";

    Game mover;
    mover.time=247.;
    mover.tick(1./60.,{1});
    assert(mover.velocity.len()>.1 && mover.velocity.len()<1.1);
    for(int i=0;i<23;++i) mover.tick(1./60.,{1});
    auto p=mover.pos;
    assert(mover.velocity.len()>3.);
    auto data=mover.save();
    Game restored;
    assert(restored.load(data.data(),data.size()) && restored.velocity.len2()==0.);
    assert(climate(restored.time).rain==climate(mover.time).rain);
    assert(sea(p,restored.time)==sea(p,mover.time));
    mover.tick(.24,{});
    assert((mover.pos-p).len()<.15 && (mover.pos-p).len()>.05 && mover.velocity.len()<.01);
    mover.respawn();
    assert(mover.velocity.len2()==0.);
    Game pier;
    pier.pos={500,500}; pier.z=-1.32; pier.yaw=0.; pier.pitch=-.1;
    pier.buildings.push_back({Raft,pier.pos+V{3.95,0},0.});
    pier.sources={{Kind::Fish,pier.pos,0}};
    pier.sources[0].home=pier.pos+V{2.,0}-(pier.sources[0].location(0)-pier.sources[0].home);
    assert(pier.target().building==0);
    pier.bag[Spear]=1; pier.equip(Spear);
    assert(pier.target().source==0);
    std::cout<<"PASS  acceleration and braking, weather on reload, raft versus fishing interaction\n";
}
