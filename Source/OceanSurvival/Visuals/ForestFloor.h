#pragma once
#include "../Core/Flora.h"
#include "../Core/Weather.h"

namespace island
{
// Fine detail is addressed by five-metre patches across a 45 x 45 m carpet (9 x 9 patches).
// The same patch is reproducible in both directions of travel and after loading an OSV1 game.
constexpr int patchWidth=5,patchSide=9;
using PatchId=std::pair<int,int>;
inline PatchId patchAt(V p)
{
    return {int(std::floor(p.x/patchWidth)),int(std::floor(p.y/patchWidth))};
}
inline int patchSlot(PatchId id)
{
    auto wrap=[](int n){ return (n%patchSide+patchSide)%patchSide; };
    return wrap(id.first)+patchSide*wrap(id.second);
}

inline std::vector<Instance> floorPatch(PatchId id)
{
    uint32_t seed=556873u^(uint32_t(id.first)*2246822519u)^(uint32_t(id.second)*3266489917u);
    auto rand01=[&](){
        seed=1664525u*seed+1013904223u;
        return (seed>>8)/16777216.;
    };
    std::vector<Instance> out;
    out.reserve(180);
    for(int i=0;i<42;i++)
    {
        V pos{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        double z=ocean::terrain(pos);
        if(z<.49 || z>52) continue;
        double bank=creek::bank(pos);
        double slope=std::hypot(ocean::terrain(pos+V{.28,0})-z,ocean::terrain(pos+V{0,.28})-z);
        if(bank<-.16 || slope>.25) continue;
        double patch=.51+.23*std::sin(1.54*pos.x+.85*pos.y)+.22*std::cos(2.17*pos.y-.8*pos.x);
        double cover=creek::ease(.85,3.4,z)*(.52+.48*(1.-creek::ease(.085,.25,slope)));
        double yaw=rand01()*ocean::tau;
        double track=forestTrack(pos);
        cover*=.28+.72*creek::ease(.48,1.72,track);
        if(bank<1.6 && rand01()<.32)
        {
            out.push_back({"Gravel",pos,z-.031,yaw,.14+.31*rand01()});
            continue;
        }
        // Fallen leaf litter, pebbles & twigs drift along forest floor and worn trail shoulders
        if(z>1.85 && track>.35 && track<3.1 && rand01()<.38*(.45+.55*patch))
        {
            const double dr=rand01();
            out.push_back({dr<.62?"Litter":(dr<.86?"Gravel":"BambooMat"),pos,z-.011,yaw,.46+.56*rand01()});
            continue;
        }
        if(rand01()>.036+cover*patch) continue;
        double r=rand01();
        if(r<.32)
            out.push_back({r<.23?"Litter":"BambooMat",pos,z-.011,yaw,.48+.56*rand01()});
        else if(r<.47 && z>1.9)
            out.push_back({r<.36?"WildFern":r<.39?"WildFernB":r<.42?"WoodSorrel":r<.44?"SunDaisy":"WildFernC",pos,z-.010,yaw,.92+1.04*rand01()});
        else
            out.push_back({r<.57?"GrassA":r<.67?"GrassB":r<.82?"Sedge":r<.94?"ShadeGrass":"GrassC",pos,z-.012,yaw,.86+.86*rand01()});
    }
    // Scattered low colonies: fern rosettes, sedge and isolated tidal fragments.
    // Seed separately so changes never shuffle existing vegetation when loading.
    seed^=78527153u;
    for(int j=0;j<16;++j)
    {
        V at{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        const double z=ocean::terrain(at),bank=creek::bank(at);
        if(z<.07 || z>51. || bank<.38) continue;
        const double dx=ocean::terrain(at+V{.29,0})-z,dy=ocean::terrain(at+V{0,.29})-z;
        double a=ocean::tau*rand01();
        if(z<.81)
        {
            if(std::abs(z-.42-.18*std::sin(at.y*.95+at.x))<.166 && rand01()<.34)
                out.push_back({"Tideline",at,z-.007,std::atan2(dx,-dy)+.32*std::cos(a),.42+.49*rand01()});
            continue;
        }
        if(forestTrack(at)<.98 || z<1.95 || dx*dx+dy*dy>.135) continue;
        const double fern=std::sin(.48*at.x+.15*at.y)+.66*std::sin(.86*at.y+.24*at.x);
        if(fern<-.46 && bank>3.6) continue;
        if(j%6==0 && fern>.18 && bank>2.45 && forestTrack(at)>1.6)
            out.push_back({"Laurel",at,z-.06,a,.46+rand01()*.38});
        else if(fern>.38 || bank<3.6)
        {
            const char* fk=(j%5==0)?"WildFernB":((j%2==0)?"WildFernC":"RavineFern");
            out.push_back({fk,at,z-.024,a,1.25+1.35*rand01()});
        }
        else
            out.push_back({"Sedge",at,z-.013,a,1.25+rand01()*.75});
    }
    // Fallen leaf carpets, pebbles and mossy stones collect under trees and along gentle slopes.
    seed^=427153821u;
    for(int i=0;i<24;++i)
    {
        V p{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        double z=ocean::terrain(p);
        if(z<.26 || z>38 || creek::bank(p)<.09) continue;
        const double x=ocean::terrain(p+V{.17,0})-z,y=ocean::terrain(p+V{0,.17})-z;
        double grade=std::hypot(x,y),heading=std::atan2(x,-y);
        double damp=std::cos(1.12*p.x-.52*p.y)+.64*std::sin(1.63*p.y);
        if(z>1.95 && grade<.135 && damp<.54)
            out.push_back({i%3==0?"Litter":"BambooMat",p,z-.008,heading+.75*rand01(),.68+.68*rand01()});
        if(z>1.08 && grade<.165 && forestTrack(p)>1.15 && damp>.48 && i<12)
            out.push_back({i%3==0?"Gravel":"MossSlab",p,z-.066,heading+.37*rand01(),.48+.78*rand01()});
    }
    // Organic multi-strata colonies of meadow grass, clover, riparian ferns & wildflower pockets.
    // Slope alignment and root embedding in SubmitGrove keep every tuft seated on creek banks and hills.
    seed=0x73f90125u^(unsigned(id.first)*9176561u)^(unsigned(id.second)*4622917u);
    for(int j=0;j<108;++j)
    {
        V p{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        const double h=ocean::terrain(p);
        if(h<1.26 || h>48.) continue;
        double bank=creek::bank(p),path=forestTrack(p);
        if(bank<.14 || path<.46) continue;
        double grade=std::hypot(ocean::terrain(p+V{.16,0})-h,ocean::terrain(p+V{0,.16})-h);
        if(grade>.165) continue;
        // Multi-octave organic clumping field (broad glade drifts + medium tuft colonies + fine pockets)
        double drift=.50+.24*std::sin(p.x*.34+p.y*.27)+.18*std::cos(p.y*.42-.31*p.x);
        double meadow=.48+.21*std::sin(p.x*1.52+p.y*.63)+.16*std::cos(p.y*2.18-.39*p.x)
                         +.13*std::sin(p.x*4.65-p.y*2.48);
        meadow=.42*drift+.58*meadow;
        double verge=creek::ease(.46,1.72,path);
        double cover=creek::ease(1.26,3.1,h)*(.24+.76*meadow)*(.26+.74*verge);
        if(rand01()>cover+(bank<2.6?.24:.0)) continue;
        const double a=rand01()*ocean::tau;
        double scale=(.76+.88*rand01())*(.34+.72*verge);
        bool shore=bank<2.45;
        const char* species=shore?"Reed":(meadow<.44?"ShadeGrass":"Sedge");
        if(!shore && (j%6==0 || meadow<.28))
        {
            species="WoodSorrel";
            scale*=.84;
        }
        else if(j%3==0 || path<1.18)
        {
            species="FineGrass";
            scale*=.85;
        }
        if(path>1.05 && path<4.4 && meadow>.53 && j%17==0)
        {
            species="SunDaisy";
            scale*=.74;
            // Coherent wildflower micro-colony: 1-2 smaller blooms nestled beside the main cluster
            for(int c=0;c<2;++c)
            {
                const V q=p+ocean::dir(a+1.8+c*2.4)*(.24+.32*rand01());
                const double qh=ocean::terrain(q);
                if(patchAt(q)!=id || qh<1.6 || creek::bank(q)<.35 || forestTrack(q)<.95) continue;
                out.push_back({"SunDaisy",q,qh-.010,a+c*1.9,scale*(.64+.32*rand01())});
            }
        }
        if(shore && j<14 && bank>.55) species="RavineFern";
        out.push_back({species,p,h-.010,a,scale});
    }
    // Feathered verge clusters softening the worn footpath margins into lush undergrowth.
    seed^=0x5c357e3u;
    for(int i=0;i<7;++i)
    {
        V at{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        const double edge=forestTrack(at);
        if(edge<.62 || edge>3.95 || habitat(at)<-.42) continue;
        const double size=.56+.72*rand01();
        const double yaw=rand01()*ocean::tau;
        for(int j=0;j<4;++j)
        {
            const V p=at+ocean::dir(yaw+j*2.25)*(.12*j);
            double z=ocean::terrain(p);
            if(patchAt(p)!=id || z<1.65 || forestTrack(p)<.60 || creek::bank(p)<.32) continue;
            double damp=.53+.47*std::cos(.66*p.x+1.98*p.y);
            const char* kind=j<2?"FineGrass":(j==2 && damp>.72?"SunDaisy":(damp>.40?"WoodSorrel":"Sedge"));
            const double edgeTap=.42+.58*creek::ease(.60,1.65,forestTrack(p));
            out.push_back({kind,p,z-.013,yaw+.84*j,size*edgeTap*(.52+.56*rand01())});
        }
    }
    // Lush coastal dune-grass belts, hillside meadow drifts & shade-loving fern/litter carpeting.
    seed^=0x9b41d3a7u;
    for(int k=0;k<62;++k)
    {
        V p{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        const double h=ocean::terrain(p);
        if(h<.78 || h>54.) continue;
        const double bank=creek::bank(p), path=forestTrack(p);
        if(bank<.20 || path<.74) continue;
        const double grade=std::hypot(ocean::terrain(p+V{.18,0})-h,ocean::terrain(p+V{0,.18})-h);
        if(grade>.175) continue;
        const double broad=.50+.28*std::sin(p.x*.38-p.y*.29)+.22*std::cos(p.y*.47+p.x*.33);
        const double clumping=.48+.26*std::sin(p.x*1.25-p.y*.82)+.26*std::cos(p.y*1.65+p.x*.58);
        const double field=.45*broad+.55*clumping;
        const double yaw=rand01()*ocean::tau;
        // Sunny coastal beach berm & wind-swept sand-dune grass crescents (h = 0.78..2.25 m)
        if(h<2.25)
        {
            const double duneProb=creek::ease(.78,1.55,h)*(.32+.58*field);
            if(rand01()>duneProb) continue;
            const double r=rand01();
            const char* dune=r<.42?"FineGrass":(r<.72?"Sedge":(r<.90?"GrassA":"GrassB"));
            const double sc=(.58+.74*rand01())*creek::ease(.76,1.85,h);
            out.push_back({dune,p,h-.014,yaw,sc});
            continue;
        }
        // Rich forest meadows, bamboo borders, humid creek slopes & highland pastures
        const double verge=creek::ease(.74,1.85,path);
        const double prob=(.38+.58*field)*(.38+.62*verge)+(bank<3.2?.24:0.);
        if(rand01()>prob) continue;
        const double r=rand01();
        const char* sp=r<.28?"FineGrass":(r<.50?"Sedge":(r<.68?"ShadeGrass":(r<.79?"WoodSorrel":
            (r<.85?"Litter":(r<.91?"WildFernC":(r<.96?"RavineFern":"SunDaisy"))))));
        const double sc=(.74+.88*rand01())*(.50+.56*verge);
        out.push_back({sp,p,h-.012,yaw,sc});
    }
    return out;
}

// Select multiple scanned variations without changing collision placement or saved resources.
inline const char* closeStone(const Instance& obj,const char* name,bool nearby)
{
    if(!name || !nearby || std::strcmp(name,"Crag")) return name;
    constexpr const char* variations[]={"StoneA","StoneB","StoneC","StoneD"};
    return variations[int(std::abs(obj.position.x*13.7+obj.position.y*3.7))%4];
}

constexpr int rainCount=2304;
struct RainDrop { V point; double z,span; };
inline std::vector<RainDrop> rainfall(V eye,double z,double t,const ocean::Climate& sky)
{
    std::vector<RainDrop> drops;
    if(sky.rain<.002) return drops;
    // Sample world-anchored periodic cells. Advect along the wind for each fall,
    // wrapping above the camera rather than changing the random seed per frame.
    drops.reserve(rainCount);
    uint32_t seed=20483;
    auto random=[&](){ seed=1664525u*seed+1013904223u; return (seed>>8)/16777216.; };
    auto wrap=[](double v){ return v-24.*std::floor(v/24.+.5); };
    for(int i=0;i<rainCount;i++)
    {
        double u=random(),v=random(),life=random(),size=random();
        double time=std::fmod(life+t*(.95+.29*size),1.);
        V base=V{24.*u,24.*v}+sky.wind*(sky.force*time*3.73);
        V offset={wrap(base.x-eye.x),wrap(base.y-eye.y)};
        drops.push_back({eye+offset,z+5.7-9.5*time,.105+.116*size});
    }
    return drops;
}
}
