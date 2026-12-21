#pragma once
#include "../Core/Flora.h"
#include "../Core/Weather.h"
#include <algorithm>
#include <cstring>
#include <map>
#include <utility>

namespace island
{
using ocean::V;

// OSM2 uses little-endian floats and indices. Mesh positions are in centimetres.
struct Vertex { float x,y,z,nx,ny,nz,u,v,kind,flex,r,g,b; };
static_assert(sizeof(Vertex)==52);
struct Part { std::vector<Vertex> points; std::vector<uint32_t> indices; };
struct Library
{
    std::map<std::string,Part> parts;
    bool read(const uint8_t* src,size_t size)
    {
        if(!src || size<8 || size>64000000 || std::memcmp(src,"OSM2",4)) return false;
        size_t offset=4;
        auto copy=[&](void* dest,size_t n)
        {
            if(n>size-offset) return false;
            std::memcpy(dest,src+offset,n);
            offset+=n;
            return true;
        };
        uint32_t count=0;
        if(!copy(&count,4) || !count || count>128) return false;
        std::map<std::string,Part> parsed;
        for(uint32_t i=0;i<count;i++)
        {
            char key[25]{};
            uint32_t nv=0,ni=0;
            if(!copy(key,24) || !key[0] || parsed.count(key) || !copy(&nv,4) || !copy(&ni,4)
               || !nv || nv>100000 || !ni || ni>600000 || ni%3) return false;
            auto& part=parsed[key];
            part.points.resize(nv);
            part.indices.resize(ni);
            if(!copy(part.points.data(),nv*sizeof(Vertex)) || !copy(part.indices.data(),ni*sizeof(uint32_t))) return false;
            for(auto index:part.indices) if(index>=nv) return false;
            for(auto& pt:part.points)
            {
                float n=pt.nx*pt.nx+pt.ny*pt.ny+pt.nz*pt.nz;
                if(!(n>.98f && n<1.02f && pt.kind>=0 && pt.kind<=12)) return false;
                for(float value:{pt.x,pt.y,pt.z,pt.u,pt.v,pt.flex,pt.r,pt.g,pt.b})
                    if(!std::isfinite(value) || std::abs(value)>5000) return false;
            }
        }
        if(offset!=size) return false;
        for(const char* key:{"TreeFern","SunDaisy","WoodSorrel","FineGrass","Sedge","ShadeGrass","Reed","ValleyVine","RavineFern","GingerSpray","MossSlab","PepperVine","BambooMat","ShoreRock","ShoreFar","CrownFar","Windfall","FanPalm","Drapes","HillCrown","HillFar","Pandanus","PandanusFar","CoralHead","Karst","SeaPine","SeaPineFar",
                             "YoungBamboo","Rattan","Laurel","Tideline","StoneA","StoneB","StoneC","StoneD","WildFern","WildFernB","WildFernC",
                             "GrassA","GrassB","GrassC","Crag","Cliff","Taro","BirdFern","Liana","Fig","FigFar","Litter","Gravel",
                             "Head","NonLa","Torso","Hips","Closed","Cupped","SleeveL","SleeveR","WristL","WristR",
                             "ThighL","ThighR","ShinL","ShinR","BootL","BootR","FingersL","FingersR",
                             "BodyAxe","BodyCleaver","BodyHammer","BodySpear","BodyCooked","BodyCoconut",
                             "SeaAlmond","SeaAlmondFar","WildPandanus","WildPandanusFar","BeachHibiscus","JungleBanyan","JungleBanyanFar",
                             "Thicket","ThicketFar","BrushFar","Bamboo","Cinnamon","BambooFar","CinnamonFar","Climber","Grass","Palm0","Palm1","Palm2","PalmFar","Fern","Banana","Heliconia","Canopy",
                             "CanopyFar","Thrust","Hold","Mallet","Skewer","Boulder","Left","Right","Grip","Coconut","Cooked","Spear","Axe","Cleaver","Hammer"})
            if(!parsed.count(key)) return false;
        parts.swap(parsed);
        return true;
    }
};

// Partition once per species, before instancing. Only leaf triangles get the
// two-sided transmission shading model. The trunk and floor keep ordinary opaque lighting.
inline void separateLeaves(Library& opaque,Library& foliage)
{
    foliage.parts.clear();
    for(auto& pair:opaque.parts)
    {
        auto& part=pair.second;
        if(pair.first=="Cooked" || pair.first=="BodyCooked") continue;
        if(std::none_of(part.points.begin(),part.points.end(),[](const Vertex& p){ return p.kind==1 || p.kind>=10; }))
            continue;
        Part sections[2];
        std::vector<uint32_t> lookup[2];
        for(auto& list:lookup) list.resize(part.points.size(),UINT32_MAX);
        for(size_t i=0;i<part.indices.size();i+=3)
        {
            const int layer=part.points[part.indices[i]].kind==1 || part.points[part.indices[i]].kind>=10?1:0;
            auto& target=sections[layer];
            for(int j=0;j<3;++j)
            {
                auto old=part.indices[i+j];
                auto& mapped=lookup[layer][old];
                if(mapped==UINT32_MAX)
                {
                    mapped=uint32_t(target.points.size());
                    target.points.push_back(part.points[old]);
                }
                target.indices.push_back(mapped);
            }
        }
        part=std::move(sections[0]);
        foliage.parts.emplace(pair.first,std::move(sections[1]));
    }
}

struct WindWeight { double bend,phase,flutter; };
inline WindWeight windWeight(const char* name,V root,double height,double flex)
{
    if(height<=0 || !std::strcmp(name,"MossSlab") || !std::strcmp(name,"BambooMat") || !std::strncmp(name,"Shore",5) || !std::strcmp(name,"Windfall") || !std::strcmp(name,"CoralHead") || !std::strcmp(name,"Karst") || !std::strcmp(name,"Tideline") || !std::strncmp(name,"Stone",5) || !std::strcmp(name,"Crag") || !std::strcmp(name,"Cliff") ||
       !std::strcmp(name,"Gravel") || !std::strcmp(name,"Litter") || !std::strcmp(name,"Boulder"))
        return {};
    const double stiffness=!std::strncmp(name,"Bamboo",6)?1.33:(!std::strncmp(name,"Fig",3) || !std::strncmp(name,"JungleBanyan",12)?.7:(!std::strncmp(name,"SeaAlmond",9)?.82:1.));
    return {std::min(1.28,height*.071)*stiffness,.19*root.x+.43*root.y,std::clamp(flex,0.,1.)};
}

// Stretch more slowly through the inshore band so a distant swell no longer
// becomes a single long triangular facet. Only the horizon needs large steps.
// 16 cm cells at the shore. Transfer outer swells to the shader progressively.
constexpr int seaHalf=64;
constexpr double cellMetres=.16;
inline double seaGrid(int i)
{
    double n=std::abs(i),q=std::max(0.,n-29.),outer=std::max(0.,n-55.);
    // Reserve the outermost four rings for the geometric horizon.
    double horizon=std::max(0.,n-60.);
    double magnitude=n*cellMetres+.046*q*q+.11*outer*outer*outer*outer+46.*horizon*horizon*horizon*horizon;
    return i<0?-magnitude:magnitude;
}

struct WaterPoint
{
    double height,dx,dy,depth,foam;
};

inline WaterPoint waterOverBed(V p,double t,const ocean::Climate& sky,double bed)
{
    auto w=ocean::wave(p,t,sky);
    double depth=w.height-bed;
    double edge=.44+.12*std::sin(p.x*1.9+p.y*1.7+t*1.6);
    double foam=std::clamp(1.-std::abs(depth-.115)/edge,0.,1.);
    const double steep=std::hypot(w.dx,w.dy);
    const double cap=sky.force*ocean::weatherRamp(.114,.37,steep)*ocean::weatherRamp(.085,.53,w.height);
    // Breaking waves gather on the positive face as they reach the shelf.
    const double shallow=1.-ocean::weatherRamp(.25,.99,depth);
    const double breaker=shallow*ocean::weatherRamp(.01,.17,w.height+steep*.51)
                         *(.67+.31*std::sin(8.*depth+.83*t+p.y*.33));
    // A reef crest and a sloping sand bar entrain air before the swash line.
    const double roller=ocean::weatherRamp(.115,.37,steep+std::max(0.,w.height)*.52)
        *(1.-ocean::weatherRamp(.38,1.64,depth))*ocean::weatherRamp(-.08,.22,depth)
        *ocean::weatherRamp(.085,.23,w.height);
    return {w.height,w.dx,w.dy,depth,std::max({cap,foam,breaker,roller})};
}
inline WaterPoint sampleWater(V p,double t,const ocean::Climate& sky)
{
    return waterOverBed(p,t,sky,ocean::terrain(p));
}
inline WaterPoint sampleWater(V p,double t)
{
    return sampleWater(p,t,ocean::climate(t));
}
}
