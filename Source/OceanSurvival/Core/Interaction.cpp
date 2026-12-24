#include "Survival.h"
#include "Flora.h"
#include "Stream.h"
#include <algorithm>

namespace ocean
{
namespace
{
bool prey(Kind k) { return k==Kind::Fish || k==Kind::Crab; }
std::string describe(Kind k)
{
    switch(k)
    {
        case Kind::Palm: return "Chặt cây dừa";
        case Kind::Fish: return "Đâm cá";
        case Kind::Crab: return "Bắt cua";
        case Kind::Log: return "Nhặt gỗ";
        case Kind::Rock: return "Nhặt đá";
        case Kind::Fruit: return "Nhặt dừa";
        case Kind::Frond: return "Nhặt lá cọ";
    }
    return {};
}
double radius(Item kind) { return kind==Hut ? 2.35 : (kind==Raft ? 2.0 : .68); }
}

Target Game::target() const
{
    if(riding()) return {-1,boat};
    V face=dir(yaw);
    double best=100,hintScore=100;
    Target chosen,hint;
    // Allow nearby ground pickups without requiring perfect vertical alignment.
    auto consider=[&](V to,double h,double range,Target candidate,bool tool)
    {
        V d=to-pos;
        double dist=d.len();
        double dz=h-(z+1.55);
        if(dist>range || std::abs(dz)>3.6) return;
        double alignment=d.unit().dot(face);
        if(dist>.86 && alignment<.57) return;
        double angle=std::abs(std::atan2(dz,dist)-pitch);
        double score=dist*.42+(1-alignment)*3+angle*.8-(tool?.94:0);
        // A fish behind an empty hand can suggest a spear, but cannot
        // steal the interaction from the raft, fire, or pickup being aimed at.
        if(candidate.source>=0 && !tool)
        {
            auto kind=sources[candidate.source].kind;
            if(prey(kind) || kind==Kind::Palm)
            {
                if(score<hintScore) { hintScore=score; hint=candidate; }
                return;
            }
        }
        if(score<best) { best=score; chosen=candidate; }
    };
    for(int i=0;i<int(sources.size());i++)
    {
        const auto& s=sources[i];
        if(s.backAt>time || (s.home-pos).len2()>30) continue;
        bool palm=s.kind==Kind::Palm;
        consider(s.location(time),s.height(time)+(palm?1.3:.16),prey(s.kind)?3.8:3.25,
                 {i,-1},(palm&&(held==Axe || held==Cleaver))||(prey(s.kind)&&(held==Spear || held==Cleaver)));
    }
    for(int i=0;i<int(buildings.size());i++)
    {
        const auto& b=buildings[i];
        consider(b.pos,b.kind==Raft?0:terrain(b.pos)+.6,b.kind==Fire?2.9:4.25,{-1,i},false);
    }
    return best<100?chosen:hint;
}

std::string Game::prompt() const
{
    if(plan!=Count)
    {
        auto p=preview();
        if(!p.reason.empty()) return p.reason;
        return std::string("[Chuột trái] Đặt ")+names[plan]+"    [R] Xoay    [Q] Hủy";
    }
    auto focus=target();
    if(focus.source>=0)
    {
        const auto& s=sources[focus.source];
        if(s.kind==Kind::Palm && held!=Axe && held!=Cleaver) return "Cần cầm rìu đá (1) hoặc dao phay (4)";
        if(prey(s.kind) && held!=Spear && held!=Cleaver) return "Cần cầm giáo (2) hoặc dao phay (4)";
        if(s.kind==Kind::Palm && held==Cleaver)
            return "[E] Phát nhanh cây dừa   "+std::to_string(s.cuts>0?1:0)+"/2";
        return "[E] "+describe(s.kind)+(s.kind==Kind::Palm ? "   "+std::to_string(s.cuts)+"/3":"");
    }
    if(focus.building>=0)
    {
        switch(buildings[focus.building].kind)
        {
            case Fire: return bag[RawFish] ? "[E] Nướng cá" : "Mang cá hoặc cua về để nướng";
            case Hut: return "[E] Nghỉ đến bình minh";
            case Raft: return riding() ? "[W/S] Tăng, lùi    [A/D] Lái    [E] Rời bè" : "[E] Lên bè";
            default: break;
        }
    }
    // A brief, non-interactive field label when no usable object has priority.
    if(!swimming && held!=Coconut && held!=Cooked)
    {
        const char* label=nullptr;
        double best=4.6*4.6;
        for(const auto& tile:island::vegetation(*this))
        {
            if((tile.center-pos).len2()>625.) continue;
            for(const auto& plant:tile.objects)
            {
                V offset=plant.position-pos;
                const bool wildLabel=plant.upland() || !std::strcmp(plant.name,"SeaAlmond") ||
                    !std::strcmp(plant.name,"WildPandanus") || !std::strcmp(plant.name,"BeachHibiscus") ||
                    !std::strcmp(plant.name,"JungleBanyan");
                if(offset.len2()>=best || !wildLabel || offset.unit().dot(dir(yaw))<.93) continue;
                if(island::coveredByBuilding(*this,plant.position)) continue;
                best=offset.len2();
                label=!std::strcmp(plant.name,"Bamboo")?"Bụi tre":
                      !std::strcmp(plant.name,"Cinnamon")?"Cây quế":
                      !std::strcmp(plant.name,"SeaAlmond")?"Cây bàng biển":
                      !std::strcmp(plant.name,"WildPandanus")?"Dứa dại đảo hoang":
                      !std::strcmp(plant.name,"BeachHibiscus")?"Cây tra biển":"Cây đa rừng";
            }
        }
        if(label) return label;
    }
    if(swimming) return "[Ctrl] Giữ để lặn, thả để nổi";
    if(held==Coconut || held==Cooked) return std::string("[Chuột trái] Ăn ")+names[held];
    return {};
}

void Game::harvest(int id)
{
    auto& s=sources[id];
    if(s.kind==Kind::Palm)
    {
        const bool isCleaver=held==Cleaver;
        if(held!=Axe && !isCleaver) { say("Chế tạo và cầm rìu đá hoặc dao phay để chặt cây."); return; }
        const double cost=isCleaver?6.:8.;
        if(energy<cost) { say("Hãy nghỉ lấy sức."); return; }
        energy-=cost;
        swing=isCleaver?.34:.42;
        s.cuts+=isCleaver?2:1;
        if(s.cuts<3) return;
        s.cuts=0;
        const int woodGain=isCleaver?7:6, leafGain=isCleaver?4:3;
        bag[Wood]+=woodGain;
        bag[Leaf]+=leafGain;
        bag[Coconut]+=2;
        say(isCleaver?"Dao phay sắc bén: +7 gỗ   +4 lá cọ   +2 dừa":"+6 gỗ    +3 lá cọ    +2 dừa");
        s.backAt=time+dayLength;
    }
    else if(prey(s.kind))
    {
        const bool isCleaver=held==Cleaver;
        if(held!=Spear && !isCleaver) { say("Cầm giáo hoặc dao phay để săn."); return; }
        const double cost=isCleaver?5.:6.;
        if(energy<cost) { say("Hãy nghỉ lấy sức."); return; }
        energy-=cost;
        swing=isCleaver?.34:.38;
        ++bag[RawFish];
        fished=true;
        say("Đã bắt được hải sản. Nướng tại lửa trại.");
        s.backAt=time+85;
    }
    else
    {
        Item item=s.kind==Kind::Log ? Wood : (s.kind==Kind::Rock ? Stone : (s.kind==Kind::Fruit ? Coconut:Leaf));
        int amount=item==Coconut ? 1:2;
        bag[item]+=amount;
        say("+"+std::to_string(amount)+"  "+names[item]);
        s.backAt=time+200;
    }
    ++revision;
}

void Game::actAt(int id)
{
    const auto& b=buildings[id];
    if(b.kind==Fire)
    {
        if(!bag[RawFish]) { say("Cần có hải sản tươi."); return; }
        --bag[RawFish];
        ++bag[Cooked];
        cooked=true;
        say("Cá đã chín. Nhấn 6 và chuột trái để ăn.");
    }
    else if(b.kind==Hut)
    {
        if(water<16 || food<13) { say("Ăn và uống trước khi nghỉ."); return; }
        bed=id;
        velocity={};
        double hours=std::fmod(30-hour(),24.);
        time+=hours*dayLength/24;
        food-=12;
        water-=15;
        energy=100;
        health=std::min(100.,health+30);
        ++revision;
        say("Bình minh. Đã hồi sức và đặt điểm hồi sinh.");
    }
    else if(riding())
    {
        V step=dir(b.yaw).right()*1.95;
        V to=pos+step;
        if(std::abs(to.x)>limit || std::abs(to.y)>limit || blocked(to,z)) to=pos-step;
        if(std::abs(to.x)>limit || std::abs(to.y)>limit || blocked(to,z)) { say("Hãy di chuyển bè trước."); return; }
        velocity={};
        pos=to;
        z=std::max(terrain(pos),sea(pos,time)-1.3);
        swimming=z<-.95;
        boat=-1;
        boatSpeed=0;
    }
    else
    {
        boat=id;
        velocity={};
        pos=b.pos;
        z=sea(pos,time)+.29;
        yaw=b.yaw;
        pitch=-.1;
        swimming=false;
        plan=Count;
    }
}

void Game::interact()
{
    if(dead() || swing>0 || plan!=Count) return;
    auto focus=target();
    if(focus.source>=0) harvest(focus.source);
    else if(focus.building>=0) actAt(focus.building);
    else say("Đến gần và nhìn về phía vật cần tương tác.");
}

void Game::equip(Item item)
{
    plan=Count;
    if(item==Count) { held=Count; return; }
    if(!bag[item]) { say(std::string("Chưa có ")+names[item]); return; }
    held=item;
    say(names[item]);
}

void Game::use()
{
    if(dead() || swing>0) return;
    if(plan!=Count) { place(); return; }
    if(held==Coconut || held==Cooked)
    {
        bool fruit=held==Coconut;
        water=std::min(100.,water+(fruit?34.:4.));
        food=std::min(100.,food+(fruit?12.:43.));
        if(fruit) ateFruit=true;
        if(--bag[held]==0) held=Count;
        say(fruit?"Đã ăn và uống nước dừa.":"Đã ăn cá nướng.");
        return;
    }
    if(riding()) return;
    if(held==Hammer) { swing=.42; say("Nhấn B để chọn công trình."); return; }
    auto focus=target();
    if(focus.source>=0) harvest(focus.source);
    else if(held==Cleaver) swing=.34;
    else if(held==Axe || held==Spear) swing=.38;
    else interact();
}

std::string Game::need(Item item) const
{
    if(!isCraftable(item)) return "Công thức không hợp lệ";
    if(isTool(item) && bag[item]) return "Đã có trong túi";
    if(item==Cleaver && !has(Fire)) return "Cần dựng lửa trại để rèn dao phay";
    if((item==Hut || item==Raft) && !bag[Hammer]) return "Cần chế tạo búa";
    if(isBuilding(item) && buildings.size()>=128) return "Đã đủ 128 công trình";
    Price p=price(item);
    if(bag[Wood]<p.wood || bag[Stone]<p.stone || bag[Leaf]<p.leaf) return "Thiếu vật liệu";
    if(isBuilding(item) && riding()) return "Cần rời bè";
    return {};
}
void Game::pay(Item item)
{
    Price p=price(item);
    bag[Wood]-=p.wood;
    bag[Stone]-=p.stone;
    bag[Leaf]-=p.leaf;
}

void Game::craft(Item item)
{
    auto missing=need(item);
    if(!missing.empty()) { say(missing); return; }
    plan=Count;
    if(isBuilding(item))
    {
        plan=item;
        turn=0;
        say("R để xoay, chuột trái để đặt, Q để hủy.");
        return;
    }
    pay(item);
    ++bag[item];
    held=item;
    say(item==Cleaver?"Đã rèn Dao phay Việt Nam (phím 4)":(std::string("Đã chế tạo ")+names[item]));
}

Preview Game::preview() const
{
    V at=pos+dir(yaw)*(plan==Fire?2.4:3.95);
    Preview p={{plan,at,yaw+turn},need(plan)};
    if(!p.reason.empty()) return p;
    double h=terrain(at);
    if(std::abs(at.x)>limit-3 || std::abs(at.y)>limit-3) p.reason="Ngoài rìa hải đồ";
    else if(creek::bank(at)<radius(plan)+.3) p.reason="Cần xây ngoài lòng suối";
    else if(plan==Raft && h>-.68) p.reason="Đặt bè trên nước sâu hơn";
    else if(plan!=Raft && (h<.46 || swimming)) p.reason="Tìm nền đất khô";
    else if(plan!=Raft && std::abs(h-z)>1.25) p.reason="Địa hình quá dốc";
    for(int i=0;i<8 && p.reason.empty();i++)
    {
        double edge=terrain(at+dir(i*tau/8)*radius(plan));
        if(plan==Raft && edge>-.27) p.reason="Bè vướng bờ, hãy tiến ra biển";
        if(plan!=Raft && (edge<.26 || std::abs(edge-h)>.49)) p.reason="Cần bãi đất phẳng hơn";
    }
    for(const auto& b:buildings)
        if((at-b.pos).len()<radius(plan)+radius(b.kind)) p.reason="Quá gần công trình khác";
    for(const auto& s:sources)
        if(s.kind==Kind::Palm && s.backAt<=time && (s.home-at).len()<radius(plan)+.35)
            p.reason="Cần dọn cây trước khi đặt";
    for(const auto& rock:island::bankObstacles(*this))
        if((rock.position-at).len()<radius(plan)+rock.radius)
            p.reason="Vướng đá ven suối";
    for(V tree:island::hardwoods(*this))
        if((at-tree).len()<radius(plan)+.6)
            p.reason="Hãy chọn khoảng trống xa thân cây lớn";
    return p;
}

void Game::place()
{
    auto p=preview();
    if(!p.reason.empty()) { say(p.reason); return; }
    pay(plan);
    p.object.uid=nextStructureId++;
    buildings.push_back(p.object);
    if(plan==Hut) bed=int(buildings.size())-1;
    if(plan!=Raft)
        for(auto& s:sources)
            if((s.home-p.object.pos).len()<radius(plan)) s.backAt=time+dayLength;
    say(std::string("Đã dựng ")+names[plan]);
    plan=Count;
    ++revision;
}

double Game::nearestBuildingDistance(Item structure) const
{
    double best=1.e9;
    for(const auto& b:buildings)
        if(b.kind==structure) best=std::min(best,(b.pos-pos).len());
    return best;
}

std::string Game::cookReason(double maxRange) const
{
    if(dead()) return "Không thể thao tác lúc này";
    if(bag[RawFish]<=0) return "Chưa có hải sản tươi";
    if(!has(Fire)) return "Cần dựng lửa trại để nướng";
    const double dist=nearestBuildingDistance(Fire);
    if(dist>maxRange)
        return "Cần lại gần lửa trại hơn để nướng (cách "+std::to_string(int(std::lround(dist)))+" m)";
    return {};
}

bool Game::cookAtCampfire(double maxRange)
{
    const auto reason=cookReason(maxRange);
    if(!reason.empty()) { say(reason); return false; }
    --bag[RawFish];
    ++bag[Cooked];
    cooked=true;
    say("Đã nướng hải sản tại lửa trại.");
    return true;
}

bool Game::removeBuilding(uint32_t uid)
{
    for(size_t i=0;i<buildings.size();++i)
    {
        if(buildings[i].uid!=uid) continue;
        const int idx=int(i);
        buildings.erase(buildings.begin()+idx);
        if(bed==idx) bed=-1;
        else if(bed>idx) --bed;
        if(boat==idx) { boat=-1; boatSpeed=0; }
        else if(boat>idx) --boat;
        ++revision;
        return true;
    }
    return false;
}
}
