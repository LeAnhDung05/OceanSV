#include "Survival.h"
#include "Flora.h"
#include "Stream.h"
#include <algorithm>

namespace ocean
{
Game::Game()
{
    pos=spawnPoint();
    yaw=.49;
    pitch=-.32;
    z=terrain(pos);
    // Each session gets private harvest state, but the highland survey
    // only needs to run once per process, including while reading a save.
    static const auto defaults=[this]() { seedWorld(); return std::move(sources); }();
    sources=defaults;
}

void Game::say(std::string message)
{
    notice=std::move(message);
    ttl=3.2;
}

bool Game::blocked(V at, double feet) const
{
    if(terrain(at)>feet+.36) return true;
    for(const auto& rock:island::bankObstacles(*this))
    {
        double d=(rock.position-at).len2();
        if(d<rock.radius*rock.radius && d<(rock.position-pos).len2() && feet<rock.top
           && !island::coveredByBuilding(*this,rock.position)) return true;
    }
    for(V tree:island::hardwoods(*this))
    {
        double d=(tree-at).len2();
        // Old saves can place a player or a cabin at a newly introduced tree.
        if(d>=.51 || d>=(tree-pos).len2()) continue;
        if(!island::coveredByBuilding(*this,tree)) return true;
    }
    for(const auto& s:sources)
        if(s.kind==Kind::Palm && s.backAt<=time && (s.home-at).len2()<.23) return true;
    for(const auto& b:buildings)
    {
        if(b.kind!=Hut) continue;
        V d=at-b.pos;
        V axis=dir(b.yaw);
        double x=d.dot(axis), y=std::abs(d.dot(axis.right()));
        if(std::abs(x)<1.95 && y<1.95 && (x>1.31 || y>1.31 || (x< -1.31 && y>.52))) return true;
    }
    return false;
}

void Game::tick(double dt, Motion move)
{
    dt=std::clamp(dt,0.0,.25);
    while(dt>0 && !dead())
    {
        double h=std::min(dt,1.0/60);
        step(h,move);
        move.jump=false;
        dt-=h;
    }
}

void Game::step(double dt, Motion move)
{
    time+=dt;
    ttl=std::max(0.,ttl-dt);
    swing=std::max(0.,swing-dt);
    if(energy<=0) exhausted=true;
    if(energy>25) exhausted=false;
    bool running=false;
    if(riding())
    {
        velocity={};
        auto& vessel=buildings[boat];
        vessel.yaw=std::remainder(vessel.yaw+move.side*1.1*dt,tau);
        boatSpeed+=(move.forward*(move.forward<0?3.0:10.0)-boatSpeed)*dt*1.5;
        V to=pos+dir(vessel.yaw)*(boatSpeed*dt);
        bool navigable=terrain(to)<-.42 && std::abs(to.x)<limit && std::abs(to.y)<limit;
        if(navigable)
            for(const auto& reef:island::bankObstacles(*this))
            {
                double gap=(to-reef.position).len2();
                if(reef.top>-.37 && gap<(reef.radius+.57)*(reef.radius+.57) && gap<(pos-reef.position).len2())
                { navigable=false; break; }
            }
        if(navigable)
        {
            pos=to;
            vessel.pos=pos;
            if((pos-spawnPoint()).len()>75) sailed=true;
        }
        else
        {
            if(std::abs(boatSpeed)>1) say("Đã chạm bãi cạn. Nhấn E để rời bè.");
            boatSpeed=0;
        }
        z=sea(pos,time)+.29;
        vz=0;
        swimming=false;
    }
    else
    {
        V face=dir(yaw);
        V wish=face*move.forward+face.right()*move.side;
        if(wish.len2()>1) wish=wish.unit();
        running=move.sprint && wish.len2()>.01 && !exhausted;
        const bool wading=!swimming && creek::ford(pos) && z<creek::level(-pos.x);
        if(wading) running=false;
        double speed=swimming ? (running ? 4.1:2.35) : (running ? 6.7:3.75);
        if(wading)
        {
            double depth=creek::level(-pos.x)-z;
            speed*=.86-.29*creek::ease(.04,.79,depth);
        }
        if(!swimming && wish.len2()>.001)
        {
            const double climb=terrain(pos+wish*.52)-terrain(pos);
            speed*=1.-.31*creek::ease(.077,.43,climb);
        }
        // Integrate an exponential response exactly. Braking is quicker than
        // accelerating. Water resists direction changes and feet lose traction in air.
        const V targetVelocity=wish*speed;
        const bool braking=wish.len2()<.001 || wish.dot(velocity)<0.;
        const double rate=swimming?(braking?9.:6.2):std::abs(vz)>.6?5.:
                          wading?(braking?20.:11.):braking?28.:running?11.:16.;
        const double response=-std::expm1(-rate*dt);
        V to=pos+targetVelocity*dt+(velocity-targetVelocity)*(response/rate);
        velocity=velocity+(targetVelocity-velocity)*response;
        if(velocity.len2()<1.e-9) velocity={};
        if(std::abs(to.x)>limit || std::abs(to.y)>limit)
        {
            say("Đã tới rìa hải đồ.");
            to=pos;
            velocity={};
        }
        if(!blocked({to.x,pos.y},z)) pos.x=to.x;
        else velocity.x=0;
        if(!blocked({pos.x,to.y},z)) pos.y=to.y;
        else velocity.y=0;
        double floor=terrain(pos);
        for(const auto& b:buildings)
        {
            if(b.kind!=Hut) continue;
            V d=pos-b.pos, axis=dir(b.yaw);
            if(std::abs(d.dot(axis))<1.7 && std::abs(d.dot(axis.right()))<1.7)
                floor=std::max(floor,terrain(b.pos)+.28);
        }
        double surface=sea(pos,time)-1.32;
        swimming=floor<surface && z<=surface+.22;
        if(swimming)
        {
            vz=0;
            z=move.dive ? std::max(floor,z-dt*2.5) : std::min(surface,z+dt*3.5);
            z=std::max(z,floor);
        }
        else
        {
            if(move.jump && z<=floor+.035 && energy>=12 && !exhausted)
            { vz=5.2; energy-=12; }
            vz-=14*dt;
            z+=vz*dt;
            if(z<=floor) { z=floor; vz=0; }
        }
        int here=islandAt(pos);
        if(here>=0)
        {
            if(!(visited&(1<<here))) say(std::string("Đã khám phá ")+islands[here].name);
            visited|=(1<<here);
            if(here!=0 && sailed && !landed)
            {
                landed=true;
                say("Đã vượt biển! Bạn có thể tiếp tục khám phá quần đảo.");
            }
        }
    }
    energy=std::clamp(energy+(running?-14.:10.)*dt,0.,100.);
    oxygen=std::clamp(oxygen+(diving()?-4.:19.)*dt,0.,100.);
    food=std::max(0.,food-(.078+(running?.068:0))*dt);
    water=std::max(0.,water-(.122+(running?.14:0))*dt);
    if(oxygen<=0 || water<=0 || food<=0)
        health=std::max(0.,health-dt*(oxygen<=0 ? 13.:1.8));
    else if(food>55 && water>40)
        health=std::min(100.,health+.38*dt);
    // Rebuild static resource batches only when a harvested resource returns.
    for(auto& s:sources)
    {
        if(s.backAt>0 && s.backAt<=time)
        {
            s.backAt=0;
            if(s.kind==Kind::Palm && (pos-s.home).len()<.7) s.backAt=time+10;
            for(const auto& b:buildings)
                if((b.pos-s.home).len()<3) s.backAt=time+30;
            ++revision;
        }
    }
}

void Game::respawn()
{
    pos=spawnPoint();
    if(bed>=0)
    {
        const auto& hut=buildings[bed];
        pos=hut.pos;
        yaw=hut.yaw+tau/2;
    }
    z=terrain(pos)+(bed>=0?.28:0);
    pitch=-.12;
    swimming=false;
    exhausted=false;
    boat=-1;
    velocity={};
    boatSpeed=vz=0;
    plan=Count;
    health=energy=oxygen=100;
    food=65;
    water=55;
    say("Bạn đã tỉnh lại. Vật dụng vẫn ở trong túi.");
}

bool Game::has(Item item) const
{
    for(const auto& b:buildings) if(b.kind==item) return true;
    return false;
}

std::string Game::objective() const
{
    if(!ateFruit) return "Nhặt dừa bằng E, nhấn 5 rồi chuột trái để ăn.";
    if(!bag[Axe]) return "Nhặt gỗ, đá và lá cọ. Mở Tab để làm rìu.";
    if(!has(Fire))
    {
        if(plan==Fire) return "Chọn nền khô, bấm chuột trái để đặt.";
        const auto cost=price(Fire);
        if(bag[Wood]<cost.wood || bag[Stone]<cost.stone)
            return "Gom "+std::to_string(cost.wood)+" gỗ và "+std::to_string(cost.stone)+" đá.";
        if(auto reason=need(Fire); !reason.empty()) return reason;
        return "Nhấn B, chọn Lửa trại rồi nhấn Enter.";
    }
    if(!bag[Spear]) return "Chế tạo giáo trong túi đồ (Tab).";
    if(!fished) return "Cầm giáo (2), đến gần cá hoặc cua và đâm.";
    if(!cooked) return "Đến bên lửa trại và nhấn E để nướng cá.";
    if(!bag[Hammer]) return "Chế tạo búa để dựng nhà và đóng bè.";
    if(!has(Hut)) return "Nhấn B, chọn nhà gỗ và đặt trên bãi phẳng.";
    if(!has(Raft)) return "Ra mép nước và đóng bè bằng phím B.";
    if(!landed) return riding() ? "Lái bè đến đảo mới. Nhấn E để xuống, rồi lên bờ." : "Lên bè bằng E. Mở hải đồ bằng M để chọn hướng.";
    return visited==7 ? "Đã khám phá cả ba đảo. Tiếp tục sinh tồn tự do." :
        "Đã vượt biển. Tìm hòn đảo còn lại trên hải đồ.";
}
}
