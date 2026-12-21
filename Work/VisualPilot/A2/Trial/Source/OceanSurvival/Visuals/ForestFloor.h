#pragma once
#include "../Core/Flora.h"
#include "../Core/Weather.h"

namespace island
{
// Fine detail is addressed by five-metre patches across a 35 x 35 m carpet (7 x 7 patches).
// The same patch is reproducible in both directions of travel and after loading an OSV1 game.
constexpr int patchWidth=5,patchSide=7;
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

inline std::vector<Instance> floorPatch(PatchId id,uint32_t pilotSalt=0)
{
    uint32_t seed=556873u^pilotSalt^(uint32_t(id.first)*2246822519u)^(uint32_t(id.second)*3266489917u);
    auto rand01=[&](){
        seed=1664525u*seed+1013904223u;
        return (seed>>8)/16777216.;
    };
    std::vector<Instance> out;
    for(int i=0;i<52;i++)
    {
        V pos{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        double z=ocean::terrain(pos);
        if(z<.49 || z>51) continue;
        double bank=creek::bank(pos);
        double slope=std::hypot(ocean::terrain(pos+V{.28,0})-z,ocean::terrain(pos+V{0,.28})-z);
        if(bank<-.16 || slope>.22) continue;
        double patch=.51+.23*std::sin(1.54*pos.x+.85*pos.y)+.22*std::cos(2.17*pos.y-.8*pos.x);
        double cover=creek::ease(.85,3.54,z)*(.55+.45*(1.-creek::ease(.077,.22,slope)));
        double yaw=rand01()*ocean::tau;
        cover*=.24+.76*creek::ease(.51,1.77,forestTrack(pos));
        if(bank<1.6 && rand01()<.32)
        {
            out.push_back({"Gravel",pos,z-.031,yaw,.14+.31*rand01()});
            continue;
        }
        if(rand01()>.032+cover*patch) continue;
        double r=rand01();
        if(r<.21)
            out.push_back({"Litter",pos,z-.012,yaw,.37+.41*rand01()});
        else if(r<.41 && z>2.)
            out.push_back({r<.25?"WildFern":r<.287?"WildFernB":r<.323?"WoodSorrel":r<.338?"SunDaisy":"WildFernC",pos,z-.008,yaw,.94+1.07*rand01()});
        else
            out.push_back({r<.51?"GrassA":r<.61?"GrassB":r<.78?"Sedge":r<.956?"ShadeGrass":"GrassC",pos,z-.012,yaw,.87+.87*rand01()});
    }
    // Scattered low colonies: fern rosettes, sedge and isolated tidal fragments.
    // Seed separately so changes never shuffle existing vegetation when loading.
    seed^=78527153u;
    for(int j=0;j<16;++j)
    {
        V at{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        const double z=ocean::terrain(at),bank=creek::bank(at);
        if(z<.07 || z>50. || bank<.42) continue;
        const double dx=ocean::terrain(at+V{.29,0})-z,dy=ocean::terrain(at+V{0,.29})-z;
        double a=ocean::tau*rand01();
        if(z<.81)
        {
            if(std::abs(z-.42-.18*std::sin(at.y*.95+at.x))<.166 && rand01()<.34)
                out.push_back({"Tideline",at,z-.007,std::atan2(dx,-dy)+.32*std::cos(a),.42+.49*rand01()});
            continue;
        }
        if(forestTrack(at)<1.14 || z<2.12 || dx*dx+dy*dy>.086) continue;
        const double fern=std::sin(.51*at.x)+.63*std::sin(.9*at.y+.21*at.x);
        if(fern<-.51 && bank>3.2) continue;
        if(j%5==0 && fern>.15 && bank>2.45)
            out.push_back({"Laurel",at,z-.06,a,.49+rand01()*.39});
        else if(fern>.5 || bank<3.24)
            out.push_back({"WildFernC",at,z-.028,a,1.48+1.62*rand01()});
        else
            out.push_back({"GrassA",at,z-.013,a,1.31+rand01()*.78});
    }
    // Litter collects in swales. Align the layered stones with the contour
    // and keep the larger outcrops off the walking line.
    seed^=427153821u;
    for(int i=0;i<17;++i)
    {
        V p{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        double z=ocean::terrain(p);
        if(z<.26 || z>34 || creek::bank(p)<.09) continue;
        const double x=ocean::terrain(p+V{.17,0})-z,y=ocean::terrain(p+V{0,.17})-z;
        double grade=std::hypot(x,y),heading=std::atan2(x,-y);
        double damp=std::cos(1.2*p.x-.56*p.y)+.64*std::sin(1.71*p.y);
        if(z>2.75 && grade<.041 && damp<.29)
            out.push_back({"BambooMat",p,z-.006,heading+.59*rand01(),.56+.58*rand01()});
        if(z>1.08 && grade<.145 && forestTrack(p)>1.26 && damp>.52 && i<10)
            out.push_back({"MossSlab",p,z-.066,heading+.37*rand01(),.55+.83*rand01()});
    }
    // Irregular colonies of sedge. Resolve each plant against the actual
    // slope so its roots stay under the soil, including on either bank.
    seed=0x73f90125u^pilotSalt^(unsigned(id.first)*9176561u)^(unsigned(id.second)*4622917u);
    for(int j=0;j<197;++j)
    {
        V p{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        const double h=ocean::terrain(p);
        if(h<1.34 || h>46.) continue;
        double bank=creek::bank(p),path=forestTrack(p);
        if(bank<.14 || path<.45) continue;
        double grade=std::hypot(ocean::terrain(p+V{.16,0})-h,ocean::terrain(p+V{0,.16})-h);
        if(grade>.098) continue;
        double meadow=.49+.21*std::sin(p.x*1.6+p.y*.63)+.16*std::cos(p.y*2.24-.37*p.x)
                         +.127*std::sin(p.x*4.89-p.y*2.56);
        double verge=creek::ease(.48,1.63,path);
        double cover=creek::ease(1.41,3.5,h)*(.21+.76*meadow)*(.24+.76*verge);
        if(rand01()>cover+(bank<2.?.21:.0)) continue;
        const double a=rand01()*ocean::tau;
        double scale=(.78+.91*rand01())*(.37+.71*verge);
        bool shore=bank<2.36;
        const char* species=shore?"Reed":(meadow<.45?"ShadeGrass":"Sedge");
        // Creeping herbs fill cool gaps. Seed heads and daisy colonies
        // stay on the lighter side of the trail, with open ground between.
        if(!shore && (j%7==0 || meadow<.255))
        {
            species="WoodSorrel";
            scale*=.82;
        }
        else if(j%3==0 || path<1.12)
        {
            species="FineGrass";
            scale*=.87;
        }
        if(path>1.1 && path<3.7 && meadow>.56 && j%19==0)
        {
            species="SunDaisy";
            scale*=.72;
        }
        if(shore && j<9 && bank>.6) species="RavineFern";
        out.push_back({species,p,h-.008,a,scale});
    }
    // Seedlings grow in uneven clumps around the margins of the worn
    // path. Keep a clear centre, even on the southern pass.
    seed^=0x5c357e3u;
    for(int i=0;i<8;++i)
    {
        V at{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        const double edge=forestTrack(at);
        if(edge<.73 || edge>3.87 || habitat(at)<-.35) continue;
        const double size=.61+.77*rand01();
        const double yaw=rand01()*ocean::tau;
        for(int j=0;j<4;++j)
        {
            const V p=at+ocean::dir(yaw+j*2.4)*(.09*j);
            double z=ocean::terrain(p);
            if(patchAt(p)!=id || z<1.84 || forestTrack(p)<.74 || creek::bank(p)<.39) continue;
            double damp=.53+.47*std::cos(.66*p.x+1.98*p.y);
            const char* kind=j<2?"FineGrass":(j==2 && damp>.75?"SunDaisy":(damp>.42?"WoodSorrel":"Sedge"));
            out.push_back({kind,p,z-.013,yaw+.84*j,size*(.47+.59*rand01())});
        }
    }
    // Dense v18 multi-species grass, wildflower, clover & coastal dune-grass carpet.
    // Independent stream keeps trail center readable while carpeting forest meadows & sandy berms.
    seed^=0x9b41d3a7u;
    for(int k=0;k<118;++k)
    {
        V p{patchWidth*(id.first+rand01()),patchWidth*(id.second+rand01())};
        const double h=ocean::terrain(p);
        if(h<.82 || h>54.) continue;
        const double bank=creek::bank(p), path=forestTrack(p);
        if(bank<.22 || path<.82) continue;
        const double grade=std::hypot(ocean::terrain(p+V{.18,0})-h,ocean::terrain(p+V{0,.18})-h);
        if(grade>.145) continue;
        const double clumping=.48+.26*std::sin(p.x*1.25-p.y*.82)+.26*std::cos(p.y*1.65+p.x*.58);
        const double yaw=rand01()*ocean::tau;
        // Sunny coastal beach berm & sand-dune tufts (h = 0.82..2.2 m)
        if(h<2.2)
        {
            const double duneProb=creek::ease(.82,1.65,h)*(.28+.55*clumping);
            if(rand01()>duneProb) continue;
            const double r=rand01();
            const char* dune=r<.44?"FineGrass":(r<.76?"Sedge":"GrassA");
            out.push_back({dune,p,h-.014,yaw,.62+.72*rand01()});
            continue;
        }
        // Rich forest meadows, bamboo edges & humid creek shoulders
        const double verge=creek::ease(.82,1.85,path);
        const double prob=(.36+.56*clumping)*(.38+.62*verge)+(bank<2.6?.22:0.);
        if(rand01()>prob) continue;
        const double r=rand01();
        const char* sp=r<.28?"FineGrass":(r<.50?"Sedge":(r<.70?"ShadeGrass":(r<.82?"WoodSorrel":
            (r<.90?"GrassB":(r<.96?"WildFernB":"SunDaisy")))));
        const double sc=(.76+.88*rand01())*(.55+.52*verge);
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
