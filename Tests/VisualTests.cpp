#include "HighlandTests.h"
#include "WeatherTests.h"
#include "RavineTests.h"
#include "../Source/OceanSurvival/Visuals/IslandArt.h"
#include "../Source/OceanSurvival/Visuals/Explorer.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

void visualTests()
{
    using namespace ocean;
    highlandTests();
    std::ifstream file("Content/Art/Island.osm",std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
    island::Library models;
    assert(!bytes.empty() && models.read(bytes.data(),bytes.size()));
    assert(!models.read(bytes.data(),bytes.size()-1));
    std::fill(bytes.end()-4,bytes.end(),255);
    assert(!models.read(bytes.data(),bytes.size()));
    assert(models.parts.size()==113);
    for(auto key:{"Left","Right","Grip","Thrust","Hold","Mallet","Skewer","Cooked","Coconut","Axe","Cleaver","Spear","Hammer"})
    {
        auto& part=models.parts.at(key);
        int visible=0;
        for(auto& v:part.points)
            if(v.x>10 && std::abs(v.y)<1.03*v.x && std::abs(v.z)<.58*v.x) ++visible;
        const bool left=std::strcmp(key,"Left")==0;
        if(left || !std::strcmp(key,"Right"))
        {
            assert(visible==0); // Bare hands hang below the lens at rest.
            island::FirstPerson running;
            running.walk=running.run=1.;
            running.phase=left?tau*.75:tau*.25;
            auto view=running.sample(Game{},Count);
            for(const auto& v:part.points)
            {
                auto q=(left?view.left:view.right).point({v.x,v.y,v.z});
                if(q.x>10 && std::abs(q.y)<q.x && std::abs(q.z)<.5625*q.x) ++visible;
            }
        }
        assert(visible>200);
    }
    std::cout<<"PASS  "<<models.parts.size()<<" art meshes, index validation, first-person frustum and corrupt data\n";
    auto solids=models;
    island::Library leaves;
    island::separateLeaves(solids,leaves);
    // A near laurel blade must have an arched midrib and shoulders, even
    // in silhouette. A coarse two-edge diamond must not pass this check.
    const auto& shrub=leaves.parts.at("Laurel");
    size_t ribs=0,starts=0;
    for(const auto& vertex:shrub.points)
        if(vertex.u==.5f)
        {
            if(vertex.v==0.f) ++starts;
            if(vertex.v>0.f && vertex.v<1.f) ++ribs;
        }
    assert(starts>=60 && ribs>=5*starts);
    std::cout<<"PASS  "<<starts<<" near laurel blades with rolled margins and curved midribs\n";
    assert(leaves.parts.count("Cinnamon") && leaves.parts.count("Bamboo") && leaves.parts.count("Fig"));
    for(const auto& [key,part]:models.parts)
    {
        const auto& solid=solids.parts.at(key);
        auto i=leaves.parts.find(key);
        assert(solid.indices.size()+(i==leaves.parts.end()?0:i->second.indices.size())==part.indices.size());
        if(i==leaves.parts.end()) continue;
        for(const auto& p:i->second.points) assert(p.kind==1 || p.kind>=10);
        for(const auto& p:solid.points) assert(p.kind!=1 && p.kind<10);
        for(auto ix:i->second.indices) assert(ix<i->second.points.size());
        for(auto ix:solid.indices) assert(ix<solid.points.size());
    }
    assert(leaves.parts.count("GingerSpray") && leaves.parts.count("PepperVine"));
    assert(leaves.parts.count("HillFar") && leaves.parts.count("PandanusFar"));
    assert(!leaves.parts.count("Axe") && !leaves.parts.count("Grip") && !leaves.parts.count("Cooked"));
    for(auto name:{"Bamboo","Cinnamon","Fig","Taro","Crag","Cliff","Gravel","Litter"})
    {
        auto root=island::windWeight(name,{9,2},0,.7);
        assert(!root.bend && !root.flutter);
    }
    assert(island::windWeight("Crag",{},2,1).bend==0);
    auto bambooTip=island::windWeight("Bamboo",{9,2},10,1);
    auto bambooLod=island::windWeight("BambooFar",{9,2},10,1);
    assert(bambooTip.bend==bambooLod.bend && bambooTip.phase==bambooLod.phase);
    assert(bambooTip.bend>island::windWeight("Fig",{9,2},10,1).bend);
    std::cout<<"PASS  "<<leaves.parts.size()<<" foliage layers preserve triangles, pinned roots and wind phase across LODs\n";

    Game game;
    size_t airy=0,cay=0,coral=0,conifers=0,towers=0;
    size_t shoots=0,rattans=0,laurels=0;
    size_t palms=0,trees=0,spawnTriangles=0,bamboo=0,cinnamon=0,ledges=0;
    std::set<int> ids;
    for(const auto& item:game.sources) if(item.kind==Kind::Palm) ++palms;
    for(const auto& tile:island::vegetation(game))
    {
        double range=(tile.center-game.pos).len();
        for(auto& obj:tile.objects)
        {
            assert(models.parts.count(obj.name));
            assert(std::abs(obj.base-terrain(obj.position))<.36);
            if(obj.source>=0)
            {
                assert(ids.insert(obj.source).second);
                auto& item=game.sources[obj.source];
                assert(item.kind==Kind::Palm && (item.home-obj.position).len2()<1e-8);
            }
            double track=island::forestTrack(obj.position);
            if(!std::strcmp(obj.name,"Fig") || !std::strcmp(obj.name,"Liana")) assert(track>=4.8);
            if(!std::strcmp(obj.name,"FanPalm") || !std::strcmp(obj.name,"Taro")) assert(track>=2.45);
            if(!std::strcmp(obj.name,"YoungBamboo")) { assert(track>=2.2); ++shoots; }
            if(!std::strcmp(obj.name,"Rattan")) ++rattans;
            if(!std::strcmp(obj.name,"Laurel")) ++laurels;
            auto checkRegion=[&](int index) {
                const auto& region=islands[index];
                assert((obj.position-region.center).len()<region.radius*1.36);
            };
            if(!std::strcmp(obj.name,"CoralHead"))
            {
                checkRegion(1);
                assert(obj.base<-.95 && !obj.variant(false,false));
                assert(island::windWeight(obj.name,obj.position,1.,1.).bend==0);
                ++coral;
            }
            if(!std::strcmp(obj.name,"Pandanus")) { checkRegion(1); ++cay; }
            if(!std::strcmp(obj.name,"Karst")) { checkRegion(2); ++towers; }
            if(!std::strcmp(obj.name,"SeaPine")) { checkRegion(2); ++conifers; }
            if(!std::strcmp(obj.name,"FanPalm") && (obj.position-islands[0].center).len()<146.) ++airy;
            if(obj.trunk()) ++trees;
            if(!std::strcmp(obj.name,"Bamboo")) ++bamboo;
            if(!std::strcmp(obj.name,"Cinnamon")) ++cinnamon;
            if(!std::strcmp(obj.name,"Thicket")) ++ledges;
            if(obj.upland())
            {
                assert(obj.base>3.25 && obj.base<43);
                assert(models.parts.at(obj.variant(true,false)).points.size()*8<models.parts.at(obj.name).points.size());
                assert((obj.position-spawnPoint()).len2()>195);
                assert((obj.position-islands[1].center).len()>islands[1].radius);
            }
            int lod=island::detailLevel(range);
            auto key=obj.variant(lod==1 || lod==2,lod==2,lod==3);
            if(key) spawnTriangles+=models.parts.at(key).indices.size()/3;
        }
    }
    assert(ids.size()==palms && trees>0 && trees==island::hardwoods(game).size());
    assert(bamboo>150 && cinnamon>150 && ledges>500);
    assert(shoots>50 && rattans>20 && laurels>300);
    std::cout<<"PASS  "<<shoots<<" young bamboo clusters, "<<rattans<<" rattan palms and "<<laurels<<" laurel shrubs\n";
    assert(airy>350 && coral>300 && cay>200 && conifers>70 && towers>30);
    assert(terrain(islands[1].center)<12. && terrain(islands[2].center)>25.);
    std::cout<<"PASS  distinct regions: "<<airy<<" rainforest fans, "<<coral<<" coral heads, "
             <<cay<<" pandanus, "<<towers<<" outcrops and "<<conifers<<" coastal pines\n";
    assert(spawnTriangles<3000000);
    // Use the actual distance tiers and near-bank stone replacements.
    // This also catches an accidental return to the 28 m detail clusters.
    for(auto eye:{V{-63.42,-90.21},V{-85.3,-74.31},V{-21.92,-74.62}})
    {
        size_t total=0;
        for(auto& tile:island::vegetation(game))
        {
            int lod=island::detailLevel((tile.center-eye).len());
            for(auto& obj:tile.objects)
            {
                auto key=island::closeStone(obj,obj.variant(lod==1 || lod==2,lod==2,lod==3),lod==2);
                if(key) total+=models.parts.at(key).indices.size()/3;
                if(lod==2 && key && !std::strcmp(key,"Canopy")) total+=models.parts.at("Drapes").indices.size()/3;
            }
        }
        assert(total<6000000);
    }
    assert(island::detailLevel(20.,2)==2 && island::detailLevel(20.,1)==1);
    std::cout<<"PASS  foliage tier budgets on the bamboo trail, stream and beach\n";
    std::cout<<"PASS  "<<palms<<" harvestable palms, "<<trees<<" solid trees, "<<spawnTriangles<<" vegetation triangles at spawn before frustum culling\n";
    assert(originalSources==1096 && southSources==180 && game.sources.size()==originalSources+southSources);
    for(size_t i=originalSources;i<game.sources.size();++i)
        assert(game.sources[i].home.x< -302. && (game.sources[i].kind==Kind::Fish || islandAt(game.sources[i].home)==0));
    for(const auto& item:game.sources)
    {
        double height=terrain(item.home);
        if(item.kind==Kind::Fish) assert(height<-.52);
        else assert(height>.06);
    }
    // A low reef pass flanked by two dry arms, and two high, off-centre summits.
    for(int offset=0;offset<=106;offset+=2)
        assert(terrain(islands[1].center+V{0.,double(offset)})<-.54);
    for(double x:{-75.,74.}) assert(terrain(islands[1].center+V{x,26.})>1.2);
    for(int i=0;i<3;++i)
    {
        const auto& land=islands[i];
        double highest=0.;
        V peak{};
        for(int x=-180;x<180;x+=3)
            for(int y=-180;y<180;y+=3)
            {
                V offset{double(x),double(y)};
                if(offset.len()>land.radius*1.4) continue;
                double h=terrain(land.center+offset);
                if(h>highest) { highest=h; peak=offset; }
            }
        if(i==1) assert(highest>3 && highest<7);
        else assert(highest>70 && highest<95 && peak.len()>.28*land.radius);
    }
    std::cout<<"PASS  open forest track, lagoon access, asymmetric massifs and shoreline resource placement\n";
    V summit={-156,-99};
    assert(terrain(summit)>65);
    Game legacy;
    legacy.pos=summit;
    legacy.z=20;
    legacy.sources[74].cuts=2;
    auto bytesOld=legacy.save();
    Game restored;
    assert(restored.load(bytesOld.data(),bytesOld.size()) && restored.z==terrain(summit));
    assert(restored.sources[74].cuts==2);
    std::cout<<"PASS  "<<bamboo<<" bamboo stands, "<<cinnamon<<" cinnamon trees, "<<ledges<<" cliff shrubs, raised terrain and save recovery\n";
    using namespace island;
    Gait stride;
    for(int frame=0;frame<720;frame++)
    {
        Game& g=restored;
        g.pos=game.pos;
        g.time=frame/60.;
        g.swimming=frame>=480;
        g.vz=frame>=400 && !g.swimming?3.:0.;
        g.z=g.swimming?-1.32:terrain(g.pos)+(g.vz>0?.64:0.);
        g.swing=std::fmod(g.time,.42);
        stride.advance(g,g.pos-dir(g.yaw)*((frame<240?3.75:6.7)/60.),1./60);
        Item held=slots[frame%6];
        auto pose=animate(g,stride,true,held);
        assert(bool(pose[3].key)==!g.swimming);
        for(auto& part:pose)
        {
            if(!part.key) continue;
            assert(models.parts.count(part.key));
            Axis x=part.frame.front,y=part.frame.right,z=part.frame.up;
            assert(std::abs(x.dot(y))+std::abs(y.dot(z))+std::abs(x.dot(z))<1.e-8);
            assert(std::abs(x.dot(x)-1)+std::abs(y.dot(y)-1)+std::abs(z.dot(z)-1)<1.e-8);
            assert(part.frame.origin.dot(part.frame.origin)<200000);
        }
        auto gap=[&](int a,int b,Axis p)
        {
            Axis d=pose[a].frame.point(p)-pose[b].frame.point(p);
            assert(d.dot(d)<1.e-9);
        };
        gap(1,2,{2,0,149});
        gap(12,16,{0,25,85});
        for(int i=0;i<2;i++)
        {
            int k=4+6*i;
            double s=i?1.:-1.;
            gap(1,k,{0,20*s,139}); gap(k,k+1,{0,24*s,110}); gap(k+1,k+2,{0,25*s,85});
            gap(0,k+3,{0,10*s,92}); gap(k+3,k+4,{0,11*s,50}); gap(k+4,k+5,{0,13*s,8});
        }
    }
    auto plain=animate(game,{},false,Count);
    assert(!plain[3].key && !plain[16].key);
    std::cout<<"PASS  720 full-body poses, joint continuity, headwear and held prop alignment\n";
    Game hillside;
    hillside.pos={-86,-91};
    hillside.yaw=tau*.5;
    hillside.z=terrain(hillside.pos);
    auto standing=animate(hillside,{},true,Count);
    for(int k:{9,15})
        for(double x:{-7.4,20.6})
        {
            Axis sole=standing[k].frame.point({x,k==9?-13.:13.,0});
            double ground=terrain(hillside.pos-V{sole.x*.01,sole.y*.01});
            assert(std::abs(hillside.z+sole.z*.01-ground)<.055);
        }
    std::cout<<"PASS  boot heel and toe contact on the hillside\n";
    auto open=cameraBoom(game,game.yaw,game.pitch,3.55);
    assert(open.distance>3.5);
    game.buildings.push_back({Hut,game.pos,0.});
    assert(cameraBoom(game,0,0,3.55).distance<.2);
    game.buildings.clear();
    game.pos={800,800}; game.z=-1.32; game.swimming=true;
    assert(cameraBoom(game,0,.64,3.55).distance<1.);
    game.z=-3;
    assert(cameraBoom(game,0,.64,3.55).distance>3.);
    std::cout<<"PASS  camera clearance on land, inside a hut, on water and underwater\n";
    assert(island::seaGrid(island::seaHalf)>2800);
    for(int i=-island::seaHalf;i<island::seaHalf;i++) assert(island::seaGrid(i)<island::seaGrid(i+1));
    for(int i=0;i<8192;i++)
    {
        V p=spawnPoint()+dir(i*.317)*(.01*i);
        double t=i*.031;
        auto w=island::sampleWater(p,t);
        assert(std::abs(w.height-sea(p,t))<1.e-12 && std::abs(w.height)<1.02 && w.foam>=0 && w.foam<=1);
        assert(std::abs(w.dx-(sea(p+V{.0001,0},t)-sea(p-V{.0001,0},t))/.0002)<1.e-6);
        assert(std::abs(w.dy-(sea(p+V{0,.0001},t)-sea(p-V{0,.0001},t))/.0002)<1.e-6);
        if(w.depth>1. && w.height<.085) assert(w.foam==0);
    }
    std::cout<<"PASS  8192 wave heights, analytic gradients, shoreline masks and ocean coverage\n";
    ravineTests();
    weatherTests(models);
}
