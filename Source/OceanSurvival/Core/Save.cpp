#include "Survival.h"
#include <bit>
#include <utility>

namespace ocean
{
namespace
{
constexpr uint32_t legacyMagic=0x3156534f; // OSV1
constexpr uint32_t v2Magic=0x3256534f;     // OSV2 adds the southern peninsula.
constexpr uint32_t magic=0x3356534f;       // OSV3 adds the Vietnamese forged Cleaver (Dao Phay).
uint32_t checksum(const uint8_t* data,size_t count)
{
    uint32_t value=2166136261u;
    for(size_t i=0;i<count;i++) value=(value^data[i])*16777619u;
    return value;
}

struct Writer
{
    std::vector<uint8_t> data;
    void number(uint32_t n) { for(int i=0;i<4;i++) data.push_back(uint8_t(n>>(i*8))); }
    void real(double n)
    {
        uint64_t bits=std::bit_cast<uint64_t>(n);
        number(uint32_t(bits));
        number(uint32_t(bits>>32));
    }
};

struct Reader
{
    const uint8_t* data;
    size_t left;
    bool ok=true;
    uint32_t number(uint32_t maxValue=UINT32_MAX)
    {
        if(left<4) { ok=false; return 0; }
        uint32_t n=0;
        for(int i=0;i<4;i++) n|=uint32_t(*data++)<<(i*8);
        left-=4;
        if(n>maxValue) { ok=false; return 0; }
        return n;
    }
    double real(double low,double high)
    {
        uint64_t bits=number();
        bits|=uint64_t(number())<<32;
        double value=std::bit_cast<double>(bits);
        if(!std::isfinite(value) || value<low || value>high) ok=false;
        return value;
    }
};
}

std::vector<uint8_t> Game::save() const
{
    Writer out;
    out.number(magic);
    for(double value:{pos.x,pos.y,z,yaw,pitch,vz,time,health,food,water,energy,oxygen,boatSpeed}) out.real(value);
    for(bool value:{swimming,exhausted,ateFruit,landed,sailed,fished,cooked}) out.number(value);
    out.number(visited);
    out.number(boat+1);
    out.number(bed+1);
    out.number(held);
    for(int n:bag) out.number(n);
    out.number(uint32_t(buildings.size()));
    for(const auto& b:buildings)
    {
        out.number(b.kind);
        out.real(b.pos.x);
        out.real(b.pos.y);
        out.real(b.yaw);
    }
    out.number(uint32_t(sources.size()));
    for(const auto& s:sources)
    {
        out.real(s.backAt);
        out.number(s.cuts);
    }
    out.number(checksum(out.data.data(),out.data.size()));
    return std::move(out.data);
}

bool Game::load(const uint8_t* data,size_t length)
{
    if(!data || length<12 || length>1024*1024) return false;
    Reader trailer{data+length-4,4};
    if(trailer.number()!=checksum(data,length-4)) return false;
    Reader in{data,length-4};
    const auto version=in.number();
    const bool legacy=version==legacyMagic;
    const bool oldBag=legacy || version==v2Magic;
    if(!oldBag && version!=magic) return false;

    // Decode into a fresh world. A rejected save never changes a live session.
    Game g;
    g.pos={in.real(-limit,limit),in.real(-limit,limit)};
    g.z=in.real(-24,100);
    g.yaw=in.real(-32,32);
    g.pitch=in.real(-1.6,1.6);
    g.vz=in.real(-80,10);
    g.time=in.real(0,1e9);
    g.health=in.real(0,100);
    g.food=in.real(0,100);
    g.water=in.real(0,100);
    g.energy=in.real(0,100);
    g.oxygen=in.real(0,100);
    g.boatSpeed=in.real(-4,11);
    for(bool* v:{&g.swimming,&g.exhausted,&g.ateFruit,&g.landed,&g.sailed,&g.fished,&g.cooked}) *v=in.number(1)!=0;
    g.visited=int(in.number(7));
    g.boat=int(in.number(128))-1;
    g.bed=int(in.number(128))-1;
    const uint32_t savedCount=oldBag?uint32_t(Cleaver):uint32_t(Count);
    const uint32_t rawHeld=in.number(savedCount);
    g.held=(oldBag && rawHeld==savedCount)?Count:Item(rawHeld);
    for(uint32_t i=0;i<savedCount;++i) g.bag[i]=int(in.number(1000000));
    if(g.held!=Count && (!g.bag[g.held] || isBuilding(g.held))) return false;
    int count=int(in.number(128));
    for(int i=0;i<count;i++)
    {
        Item kind=Item(in.number(Raft));
        if(!isBuilding(kind)) return false;
        g.buildings.push_back({kind,{in.real(-limit,limit),in.real(-limit,limit)},in.real(-32,32),uint32_t(i+1)});
    }
    g.nextStructureId=uint32_t(count+1);
    if(g.boat>=count || g.bed>=count) return false;
    if(g.boat>=0 && (g.buildings[g.boat].kind!=Raft || (g.buildings[g.boat].pos-g.pos).len()>.01)) return false;
    if(g.bed>=0 && g.buildings[g.bed].kind!=Hut) return false;
    const auto countSaved=in.number();
    if(countSaved!=(legacy?originalSources:g.sources.size()) || countSaved>g.sources.size()) return false;
    for(size_t i=0;i<countSaved;++i)
    {
        auto& s=g.sources[i];
        s.backAt=in.real(0,1e9+dayLength);
        s.cuts=int(in.number(2));
    }
    if(!in.ok || in.left!=0) return false;
    if(legacy)
    {
        // An offshore OSV1 raft may now sit inside a hill. Find nearby
        // navigable water, keeping the player aboard the same raft.
        for(int i=0;i<count;++i)
        {
            auto& b=g.buildings[i];
            if(b.kind!=Raft || b.pos.x>=-226. || terrain(b.pos)<-.42 || terrain(b.pos)<=baseTerrain(b.pos)) continue;
            bool moved=false;
            for(int r=2;r<=300 && !moved;r+=2) for(int k=0;k<36;++k)
            {
                V q=b.pos+dir(k*tau/36.)*r;
                if(terrain(q)>-2.1) continue;
                b.pos=q;
                moved=true;
                if(g.boat==i) { g.pos=q; g.z=sea(q,g.time)+.29; g.boatSpeed=0.; }
                break;
            }
            if(!moved) return false;
        }
        if(!g.riding() && g.swimming && terrain(g.pos)>.22 && baseTerrain(g.pos)<.22)
        {
            g.swimming=false;
            g.z=terrain(g.pos);
            g.vz=0.;
        }
    }
    // Re-seat a grounded v0.3 save when the new streambed is below the former hillside.
    if(!g.riding())
    {
        double floor=terrain(g.pos);
        bool formerGround=!g.swimming && g.vz==0. && std::abs(g.z-beforeStream(g.pos))<.00001;
        if(g.z<floor || formerGround) { g.z=floor; g.vz=0; }
    }
    g.revision=revision+1;
    *this=std::move(g);
    return true;
}
}
