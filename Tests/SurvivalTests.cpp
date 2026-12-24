#include "Survival.h"
#include <cassert>
#include <iostream>

using namespace ocean;
static void waitFor(Game& g,double seconds,Motion move={})
{
    while(seconds>0.000001)
    {
        g.tick(std::min(seconds,.1),move);
        seconds-=.1;
    }
}
static void stand(Game& g,V at,double angle=0)
{
    g.pos=at;
    g.yaw=angle;
    g.z=terrain(at);
    g.vz=0;
    g.swimming=false;
}
static void face(Game& g,V at)
{
    V d=at-g.pos;
    g.yaw=std::atan2(d.y,d.x);
}
static void starter()
{
    Game g;
    assert(g.sources.size()>700 && g.z>.5);
    assert(g.target().source==0);
    g.interact();
    assert(g.bag[Coconut]==1 && g.sources[0].backAt>0);
    g.equip(Coconut);
    g.use();
    assert(g.ateFruit && g.water==100 && !g.bag[Coconut] && g.held==Count);
    g.craft(Axe);
    assert(!g.bag[Axe]);
    // Walk to wood, stone and leaves, looking directly at each.
    for(int i:{1,2,3})
    {
        face(g,g.sources[i].home);
        for(int k=0;k<90 && (g.pos-g.sources[i].home).len()>1.5;k++) g.tick(.05,{1});
        assert(g.target().source==i);
        g.interact();
    }
    g.craft(Axe);
    assert(g.held==Axe && g.bag[Wood]==0 && g.bag[Stone]==0 && g.bag[Leaf]==1);
    face(g,g.sources[4].home);
    for(int i=0;i<90 && (g.pos-g.sources[4].home).len()>1.5;i++) g.tick(.05,{1});
    assert(g.target().source==4);
    for(int i=0;i<3;i++) { g.use(); waitFor(g,.5); }
    assert(g.bag[Wood]==6 && g.bag[Coconut]==2 && g.bag[Leaf]==4);
    waitFor(g,202);
    assert(!g.sources[0].backAt && g.sources[4].backAt>g.time);
    std::cout<<"PASS  starter pickups, crafting, axe and regrowth\n";
}
static void physiology()
{
    Game g;
    g.tick(.1,{0,0,false,true});
    assert(g.z>terrain(g.pos) && g.energy<100);
    waitFor(g,1);
    assert(g.vz==0);
    double old=g.water;
    waitFor(g,2,{1,0,true});
    assert(g.water<old && g.energy<90);
    waitFor(g,15,{1});
    assert(g.swimming && !g.diving());
    waitFor(g,5,{0,0,false,false,true});
    assert(g.diving() && g.oxygen<90);
    waitFor(g,7);
    assert(!g.diving() && g.oxygen==100);
    waitFor(g,36,{0,0,false,false,true});
    assert(g.dead());
    g.respawn();
    assert(!g.dead() && (g.pos-spawnPoint()).len()<.001);
    g.water=.01;
    waitFor(g,5);
    assert(g.health<100);
    double start=g.hour();
    waitFor(g,15);
    assert(g.hour()>start);
    std::cout<<"PASS  jump, sprint, swim, dive, oxygen, death, thirst and clock\n";
}
static void campfireHints()
{
    Game g;
    g.ateFruit=true;
    g.bag[Axe]=1;
    assert(g.objective()=="Gom 3 gỗ và 3 đá.");
    g.bag[Wood]=3;
    g.bag[Stone]=3;
    assert(!g.bag[Leaf] && g.need(Fire).empty());
    assert(g.objective().find("Nhấn B")!=std::string::npos);
    g.craft(Fire);
    assert(g.plan==Fire && g.objective().find("chuột trái")!=std::string::npos);
    g.plan=Count;
    assert(g.objective().find("Nhấn B")!=std::string::npos);
    g.buildings.push_back({Fire,spawnPoint(),0.});
    assert(g.objective().find("giáo")!=std::string::npos);
    std::cout<<"PASS  campfire hints follow inventory, placement, cancellation and completion\n";
}
static void buildsAndFishing()
{
    Game g;
    g.bag[Wood]=g.bag[Stone]=g.bag[Leaf]=60;
    g.craft(Hut);
    assert(g.plan==Count);
    g.craft(Hammer);
    g.craft(Spear);
    g.craft(Raft);
    int logs=g.bag[Wood];
    g.place();
    assert(g.bag[Wood]==logs && g.buildings.empty());
    g.plan=Count;
    stand(g,spawnPoint()+V{0,-10});
    g.craft(Hut);
    g.place();
    assert(g.has(Hut) && g.bag[Wood]==logs-9);
    g.craft(Fire);
    g.place();
    assert(!g.has(Fire));
    g.plan=Count;
    g.interact();
    assert(std::abs(g.hour()-6)<.001);
    g.respawn();
    assert((g.pos-g.buildings[0].pos).len()<.01);
    for(auto& s:g.sources) if(s.kind==Kind::Fish)
    {
        V p=s.location(g.time);
        stand(g,p-V{1.4,0});
        g.z=-1.32;
        g.use();
        break;
    }
    assert(g.fished && g.bag[RawFish]);
    waitFor(g,.5);
    stand(g,spawnPoint()+V{0,-19});
    g.craft(Fire);
    g.place();
    assert(g.has(Fire));
    g.interact();
    assert(g.cooked && !g.bag[RawFish] && g.bag[Cooked]);
    // Forge and test Vietnamese Dao Phay cleaver at campfire (2 wood, 4 stone, 2 leaf + Fire).
    assert(g.need(Cleaver).empty());
    g.craft(Cleaver);
    assert(g.bag[Cleaver]==1 && g.held==Cleaver);
    for(size_t i=0;i<g.sources.size();++i) if(g.sources[i].kind==Kind::Palm && g.sources[i].backAt<=g.time)
    {
        stand(g,g.sources[i].home-V{1.2,0});
        face(g,g.sources[i].home);
        const int woodBefore=g.bag[Wood];
        g.use(); waitFor(g,.4);
        assert(g.sources[i].backAt==0);
        g.use(); waitFor(g,.4);
        assert(g.sources[i].backAt>g.time && g.bag[Wood]==woodBefore+7);
        break;
    }
    auto cleaverSave=g.save();
    Game cleaverLoaded;
    assert(cleaverLoaded.load(cleaverSave.data(),cleaverSave.size()) && cleaverLoaded.bag[Cleaver]==1 && cleaverLoaded.held==Cleaver);
    g.equip(Cooked);
    g.use();
    assert(g.food==100);
    // Test campfire distance grilling & structure UID / removal
    g.bag[RawFish]=1;
    const int cookedBefore=g.bag[Cooked];
    const ocean::V firePos=g.buildings.back().pos;
    stand(g,firePos+V{20,0});
    assert(!g.cookReason(3.5).empty() && !g.cookAtCampfire(3.5) && g.bag[RawFish]==1 && g.bag[Cooked]==cookedBefore);
    stand(g,firePos+V{0,2.5});
    assert(g.cookReason(3.5).empty() && g.cookAtCampfire(3.5) && g.bag[RawFish]==0 && g.bag[Cooked]==cookedBefore+1);
    const uint32_t removedUid=g.buildings.back().uid;
    assert(removedUid!=0 && g.removeBuilding(removedUid) && !g.removeBuilding(removedUid));
    std::cout<<"PASS  construction, costs, overlap, rest, fishing, cooking and Dao Phay forging\n";
}

static void expedition()
{
    Game g;
    g.bag[Wood]=g.bag[Stone]=g.bag[Leaf]=20;
    g.craft(Hammer);
    face(g,islands[1].center);
    for(int i=0;i<160 && terrain(g.pos)>-.54;i++) g.tick(.05,{1});
    g.craft(Raft);
    g.place();
    assert(g.has(Raft));
    g.interact();
    assert(g.riding());
    waitFor(g,10,{1});
    assert(g.sailed);
    auto bytes=g.save();
    Game next;
    assert(next.load(bytes.data(),bytes.size()));
    assert(next.save()==bytes && next.riding() && next.boatSpeed>9);
    for(size_t i=0;i<bytes.size();i+=379)
    {
        auto bad=bytes;
        bad[i]^=97;
        assert(!next.load(bad.data(),bad.size()));
        assert(!next.load(bytes.data(),i));
        assert(next.save()==bytes);
    }
    waitFor(next,35,{1});
    assert((next.pos-islands[1].center).len()<110);
    next.interact();
    assert(!next.riding());
    face(next,islands[1].center);
    waitFor(next,6,{1});
    assert(next.landed && (next.visited&2));
    std::cout<<"PASS  launch, sail, save at sea, reject corrupt saves, land on island 2\n";
}
// An end-to-end route using only movement and public gameplay actions.
// No teleportation, inventory grants, time edits or direct state changes.
static void journey()
{
    Game g;
    auto walk=[&](V goal,double stop=.24)
    {
        for(int i=0;i<1800 && (goal-g.pos).len()>stop;i++)
        {
            face(g,goal);
            g.tick(.04,{1});
        }
        if((goal-g.pos).len()>stop)
            std::cerr<<"Blocked walking to "<<goal.x<<","<<goal.y<<" at "<<g.pos.x<<","<<g.pos.y<<"\n";
        assert((goal-g.pos).len()<=stop);
    };
    auto take=[&](int index)
    {
        auto& resource=g.sources[index];
        walk(resource.home,1.35);
        face(g,resource.location(g.time));
        if(g.target().source!=index)
            std::cerr<<"Expected "<<index<<" but targeted "<<g.target().source<<"\n";
        assert(g.target().source==index);
        if(resource.kind==Kind::Palm)
        {
            g.equip(Axe);
            for(int n=0;n<3;n++) { g.use(); waitFor(g,.48); }
        }
        else g.interact();
        assert(resource.backAt>g.time);
    };
    auto build=[&](Item item)
    {
        g.craft(item);
        assert(g.plan==item);
        if(!g.preview().reason.empty()) std::cerr<<names[item]<<" "<<g.preview().reason<<"\n";
        g.use();
        assert(g.has(item));
    };
    V start=spawnPoint();
    take(0);
    g.equip(Coconut);
    g.use();
    take(1); take(2); take(3);
    g.craft(Axe);
    take(4); take(9); take(14);
    take(7); take(6); take(5); take(15); take(13);
    assert(g.bag[Wood]==26 && g.bag[Leaf]>=11 && g.bag[Stone]==6);
    walk(start+V{-7,-3});
    walk(start+V{0,-2});
    face(g,start+V{0,-9});
    build(Fire);
    g.craft(Spear);
    assert(g.held==Spear);
    walk(start+V{5.5,1});
    face(g,g.sources[12].location(g.time));
    g.use();
    assert(g.fished);
    waitFor(g,.5);
    walk(start+V{0,-2});
    face(g,g.buildings.front().pos);
    g.interact();
    assert(g.cooked);
    g.equip(Cooked);
    g.use();
    g.craft(Hammer);
    walk(start+V{0,2.2});
    face(g,start+V{-8,2.2});
    build(Hut);
    face(g,islands[1].center);
    for(int i=0;i<160 && terrain(g.pos)>-.54;i++) g.tick(.05,{1});
    build(Raft);
    g.interact();
    assert(g.riding());
    waitFor(g,15,{1});
    auto saved=g.save();
    assert(g.load(saved.data(),saved.size()));
    waitFor(g,28,{1});
    g.interact();
    face(g,islands[1].center);
    waitFor(g,6,{1});
    assert(g.landed && g.visited==3 && g.time<200 && g.ateFruit && g.cooked && !g.dead());
    std::cout<<"PASS  complete journey with no grants or teleportation in "<<int(g.time)<<" simulated seconds\n";
}

static void boundaryAndTime()
{
    Game slow,fast;
    for(int i=0;i<90;i++) slow.tick(1./30,{1});
    for(int i=0;i<360;i++) fast.tick(1./120,{1});
    assert((slow.pos-fast.pos).len()<.04 && std::abs(slow.water-fast.water)<.0001);
    Game g;
    g.pos={999.9,900};
    g.z=-1.32;
    g.yaw=0;
    g.swimming=true;
    waitFor(g,2,{1});
    assert(g.pos.x<=limit && g.pos.x>999);
    g.bag[Hammer]=1;
    g.bag[Wood]=10;
    g.bag[Leaf]=4;
    g.craft(Raft);
    g.place();
    assert(!g.has(Raft) && g.bag[Wood]==10);
    g.equip(Count);
    waitFor(g,dayLength);
    assert(g.dead());
    double died=g.time;
    waitFor(g,2);
    assert(g.time==died);
    g.respawn();
    g.tick(.02,{1});
    assert(g.time>died && g.health==100 && !g.riding());
    std::cout<<"PASS  frame independence, ocean edges, build limits and respawn\n";
}

void visualTests();

int main()
{
    starter();
    physiology();
    campfireHints();
    buildsAndFishing();
    expedition();
    journey();
    boundaryAndTime();
    visualTests();
}
