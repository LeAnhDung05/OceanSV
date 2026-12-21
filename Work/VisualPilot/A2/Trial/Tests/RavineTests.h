#pragma once
#include "../Source/OceanSurvival/Visuals/Flow.h"
#include "../Source/OceanSurvival/Visuals/FirstPerson.h"
#include "../Source/OceanSurvival/Visuals/Soundscape.h"
#include <cassert>
#include <iostream>

inline void ravineTests()
{
    using namespace ocean;
    using namespace island;
    const auto rocks=creek::submergedRocks(Game{});
    assert(rocks.size()>20);
    const auto flow=creek::buildFlow(rocks);
    assert(flow.size()==2+47+20+976);
    size_t count=0;
    for(auto& sheet:flow)
    {
        assert(sheet.cols>=2 && sheet.points.size()%sheet.cols==0);
        for(const auto& v:sheet.points)
        {
            assert(std::isfinite(v.pos.x+v.pos.y+v.z+v.u+v.v+v.weight+v.depth+v.travel));
            assert(std::abs(v.nx*v.nx+v.ny*v.ny+v.nz*v.nz-1)<1.e-7);
            ++count;
        }
    }
    for(int i=2;i<49;i++)
    {
        const auto& jet=flow[i];
        auto base=jet.points[jet.cols/2],top=jet.points[jet.points.size()-1-jet.cols/2];
        assert(base.travel<0. && top.travel>24.);
        for(const auto& p:jet.points)
            assert(std::abs(p.travel-(p.z-creek::level(std::min(-p.pos.x,118.))))<1.e-6);
        assert(base.z<creek::level(-base.pos.x) && top.z>33.8);
        assert(top.pos.x<base.pos.x && top.z-base.z>25.);
        for(size_t j=jet.cols;j<jet.points.size();j++)
            assert(jet.points[j].z>jet.points[j-jet.cols].z);
    }
    for(int k=340;k<1178;k++)
    {
        double s=k*.1;
        assert(creek::level(s)<creek::level(s+.1));
        double depth=creek::level(s)-terrain(creek::center(s));
        assert(depth>.08 && depth<1.2);
        for(int sign:{-1,1})
        {
            V bank=creek::center(s)+V{0,sign*(creek::width(s)+.43)};
            assert(terrain(bank)>creek::level(s));
        }
    }
    std::cout<<"PASS  "<<count<<" stream vertices, 47 falling sheets, 20 plumes, 976 ballistic drops, bed and bank continuity\n";

    for(int i=0;i<=1;++i)
    {
        const auto& run=flow[i];
        for(size_t j=run.cols;j<run.points.size();j++)
        {
            const auto& p=run.points[j];
            assert(p.travel>run.points[j-run.cols].travel && p.weight>=0 && p.weight<=1);
            assert(p.depth>=0 && p.depth<=1.3 && p.kind==0);
        }
    }
    assert(creek::speed(104.1)>creek::speed(100.) && creek::speed(100.)>creek::speed(114.));
    for(auto& rock:rocks)
        assert(creek::disturbance(rock.pos+V{rock.radius,0},rocks)>.5);
    for(size_t i=49;i<69;++i)
    {
        const auto& plume=flow[i];
        assert(plume.cols>2 && plume.points.size()>size_t(plume.cols)*2);
        for(auto& v:plume.points) assert(v.kind==2 && v.u>=0. && v.u<=1. && v.v>=0. && v.v<=1.);
    }
    for(size_t i=69;i<flow.size();++i)
    {
        auto& drop=flow[i];
        assert(drop.points.size()==4);
        auto origin=(drop.points[0].pos+drop.points[1].pos)*.5;
        assert(-origin.x>75. && -origin.x<119.);
        assert(std::abs((drop.points[0].z+drop.points[3].z)*.5-creek::level(-origin.x))<1.e-6);
        for(auto& v:drop.points) assert(v.kind==3 && v.depth>0 && v.weight==drop.points[0].weight);
    }
    std::cout<<"PASS  transit continuity, speed changes, "<<rocks.size()<<" rock wakes and spray launch data\n";

    Game walker;
    walker.pos=creek::center(82.);
    walker.z=terrain(walker.pos);
    creek::Tracks tracks;
    tracks.tick(walker);
    walker.yaw+=2.;
    walker.time+=.1;
    tracks.tick(walker);
    assert(!tracks.newest.strength);
    for(int j=0;j<2;++j)
    {
        walker.pos=creek::center(83.+j); walker.time+=.23;
        walker.z=terrain(walker.pos); tracks.tick(walker);
        assert(tracks.newest.born==walker.time);
    }
    assert(tracks.newest.born>tracks.older.born && tracks.older.strength>0);
    walker.time=0; tracks.tick(walker);
    assert(!tracks.newest.strength && !tracks.older.strength);
    walker.vz=-3.; tracks.tick(walker);
    walker.vz=0.; tracks.tick(walker);
    assert(tracks.newest.strength==1);
    std::cout<<"PASS  footfall ripples, no idle events, reset on time reversal, stronger landings\n";

    Game previous;
    previous.pos=creek::center(109.);
    previous.z=beforeStream(previous.pos);
    assert(previous.z>terrain(previous.pos)+8.);
    auto old=previous.save();
    Game loaded;
    assert(loaded.load(old.data(),old.size()));
    assert(loaded.z==terrain(loaded.pos) && loaded.vz==0.);

    Game hiking;
    int wetSteps=0;
    for(int s=50;s<=115;s++)
    {
        V goal=creek::center(s);
        for(int frame=0;frame<600 && (goal-hiking.pos).len()>.18;frame++)
        {
            V d=goal-hiking.pos;
            hiking.yaw=std::atan2(d.y,d.x);
            hiking.tick(1./60.,{1.});
            if(creek::ford(hiking.pos)) ++wetSteps;
        }
        assert((goal-hiking.pos).len()<.2 && !hiking.swimming && !hiking.dead());
    }
    assert(wetSteps>1200 && creek::falls(hiking.pos)<.2);
    assert(!bankObstacles(hiking).empty());
    hiking.bag[Wood]=hiking.bag[Stone]=hiking.bag[Leaf]=10;
    hiking.plan=Fire;
    hiking.yaw=tau*.5;
    assert(!hiking.preview().reason.empty());
    std::cout<<"PASS  walked from spawn to Thac May in "<<hiking.time<<" simulated seconds, no position overrides\n";

    FirstPerson a,b;
    Game pose;
    pose.pos=creek::center(81.);
    pose.z=terrain(pose.pos);
    pose.yaw=0;
    // Identical travelled distance at different display rates.
    for(int hz:{30,120})
    {
        auto& view=hz==30?a:b;
        for(int i=0;i<hz;i++)
            view.advance(pose,pose.pos-V{3.75/hz,0},pose.z,0,pose.yaw,pose.pitch,1./hz);
    }
    assert(std::abs(a.phase-b.phase)<1.e-8);
    assert(std::abs(a.sample(pose,Count).vertical-b.sample(pose,Count).vertical)<1.e-6);
    a.advance(pose,pose.pos,pose.z+.04,-5.,-3.,1.4,1./60.);
    assert(a.impact<0 && a.turn>0 && a.look<0);
    for(int k=0;k<90;k++) a.advance(pose,pose.pos,pose.z,0,0,pose.pitch,1./60.);
    assert(a.walk<1.e-6 && std::abs(a.impact)<.01 && std::abs(a.turn)<1.e-5);
    pose.swing=.217;
    for(Item item:slots)
    {
        auto frame=a.sample(pose,item);
        // Sample the visible grip rather than an arbitrary point on the
        // removed rear arm. The spear pivots around the left support hand.
        Axis grip=item==Spear?Axis{70.219,-6.536,-8.266}:item==Coconut?Axis{40,0,-13.85}:
                  item==Axe?Axis{46.12618,17.36182,-15.46904}:Axis{35,28,-12.85};
        auto point=frame.right.point(grip);
        if(item==Spear) assert(point.x>65 && point.x<84 && point.y< -4 && point.y> -17);
        else if(item==Axe) assert(point.x>46 && point.x<60 && point.y>5 && point.y<17);
        else if(item==Coconut) assert(point.x>35 && point.x<46 && point.y>5 && point.y<18);
        else assert(point.x>26 && point.x<51 && point.y>15 && point.y<34);
        assert(point.x>std::abs(point.y) && std::abs(point.z)<.5625*point.x);
        assert(frame.left.point({34,-28,-15.8}).y< -22.);
        assert(std::abs(frame.roll)<1.5 && std::abs(frame.vertical)<8.);
    }
    std::cout<<"PASS  first-person stride at 30/120 Hz, turn lag, landing, settling and grip bounds\n";

    Game actor;
    FirstPerson camera;
    for(Item held:slots)
    {
        actor.bag[held]=1;
        actor.equip(held);
        auto keys=loadout(held);
        assert(keys.paired==(held==Coconut || held==Spear));
        for(int frame=0;frame<120;++frame)
        {
            camera.advance(actor,actor.pos,actor.z,0,actor.yaw,actor.pitch,1./120.,true);
            auto arm=camera.sample(actor,camera.visible(actor)).right;
            Axis reach=arm.point({74,2,-3})-arm.point({41,17,-18});
            assert(std::abs(reach.dot(reach)-(33.*33.+15.*15.+15.*15.))<1.e-6);
            assert(std::abs(arm.front.dot(arm.right))<1.e-8);
        }
        assert(camera.inspect>.998 && camera.visible(actor)==held);
        if(held==Coconut || held==Cooked)
        {
            actor.use(); camera.eat(held);
            assert(actor.bag[held]==0 && actor.held==Count && camera.visible(actor)==held);
            auto stored=actor.save();
            for(int n=0;n<60;++n) camera.advance(actor,actor.pos,actor.z,0,actor.yaw,actor.pitch,1./60.);
            assert(camera.visible(actor)==Count && actor.save()==stored);
        }
        else
        {
            actor.swing=.3;
            camera.advance(actor,actor.pos,actor.z,0,actor.yaw,actor.pitch,.12,true);
            assert(camera.inspect<.1);
            actor.swing=0;
        }
    }
    std::cout<<"PASS  five grip profiles, 600 inspection samples, paired support, eating and save integrity\n";

    Game close;
    close.pos=spawnPoint();
    close.z=terrain(close.pos); close.yaw=0.; close.pitch=0.;
    close.bag[Spear]=1; close.equip(Spear);
    assert(handClearance(close,Spear)==1.);
    close.buildings.push_back({Hut,close.pos+V{2.3,0},0});
    assert(handClearance(close,Spear)==1.); // Door opening.
    close.buildings[0].yaw=ocean::tau*.5;
    assert(handClearance(close,Spear)<.4);
    FirstPerson wall;
    for(int i=0;i<30;++i) wall.advance(close,close.pos,close.z,0,0,0,1./60.);
    auto near=wall.sample(close,Spear);
    assert(wall.guard>.8 && near.viewScale>=.26 && near.viewScale<.43);
    close.buildings.clear();
    for(int i=0;i<90;++i) wall.advance(close,close.pos,close.z,0,0,0,1./60.);
    assert(wall.guard<.001);
    std::cout<<"PASS  first-person obstacle response, doorway clearance and recovery\n";

    double low=1.,high=0.;
    for(int i=0;i<360;++i)
    {
        auto loc=creek::center(72.+.18*i);
        double gust=Soundscape::gust(loc,i*.1);
        assert(gust>=.22-1e-6 && gust<=1.);
        assert(std::abs(gust-Soundscape::gust(loc+V{.016,.05},i*.1))<.01);
        low=std::min(low,gust); high=std::max(high,gust);
    }
    assert(high-low>.5);
    std::cout<<"PASS  wind envelope, gust variation and spatial continuity in foliage audio\n";

    Soundscape sound;
    creek::Tracks rings;
    int contacts=0;
    double power=0;
    int16_t samples[735];
    for(int i=0;i<60;i++)
    {
        pose.time+=1./30.;
        pose.pos=creek::center(85.+i*.083);
        pose.z=terrain(pose.pos);
        rings.tick(pose);
        sound.track(pose);
        assert((sound.stepAge==0.)==(rings.newest.born==pose.time));
        if(sound.stepAge==0.) ++contacts;
        sound.render(pose,samples,735);
        for(auto v:samples)
        {
            assert(std::abs(int(v))<32000);
            power+=double(v)*v;
        }
    }
    assert(contacts>=5 && contacts<=6);
    assert(sound.splash && sound.wind>.003 && sound.bubblePitch>0 && power>1.e8);
    std::cout<<"PASS  44100 audio samples, stream ambience and wading transients without clipping\n";
}
