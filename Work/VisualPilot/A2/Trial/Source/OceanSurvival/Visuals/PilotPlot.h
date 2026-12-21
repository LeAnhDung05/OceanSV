#pragma once
#include "ForestFloor.h"
#include <string_view>

// Local presentation rules. Resource state, RNG order and IDs in the simulation remain untouched.
namespace pilot
{
using ocean::V;
using island::Instance;
#include "PilotGeometry.inl"

inline bool Inside(V p){return p.x>=-66 && p.x<=-54 && p.y>=-97 && p.y<=-85;}
inline V Rotate(V p,double a)
{
    return {p.x*std::cos(a)-p.y*std::sin(a),p.x*std::sin(a)+p.y*std::cos(a)};
}
inline double GrassRadius(std::string_view k)
{
    if(k=="FineGrass") return 31.9;
    if(k=="Sedge") return 42.7;
    if(k=="ShadeGrass") return 39.2;
    if(k=="Grass") return 38.1;
    if(k=="GrassA") return 15;
    if(k=="GrassB") return 24;
    if(k=="GrassC") return 36;
    return 0.;
}
inline double CoverRadius(std::string_view k)
{
    if(k=="WoodSorrel") return 28.;
    if(k=="SunDaisy") return 37.;
    if(k=="BambooMat") return 28.1;
    if(k=="Litter") return 74.8;
    if(k=="DryLeaves3D") return 47.;
    if(k=="Fern") return 92.;
    if(k=="BirdFern") return 153.;
    if(k=="GingerSpray") return 70.;
    if(k=="TreeFern") return 23.;
    if(k=="Laurel") return 88.;
    if(k=="WildFern") return 68.;
    if(k=="WildFernB") return 58.;
    if(k=="WildFernC") return 41.;
    return 0.;
}
template<size_t N> inline bool Overlap(V p,double radius,const V (&poly)[N])
{
    bool interior=true;
    for(size_t i=0;i<N;++i)
    {
        const V d=poly[(i+1)%N]-poly[i], q=p-poly[i];
        if(d.x*q.y<d.y*q.x) interior=false;
        const V closest=q-d*std::clamp(q.dot(d)/d.len2(),0.,1.);
        if(closest.len2()<=radius*radius) return true;
    }
    return interior;
}
inline bool HitsStone(const Instance& plant,const Instance& rock,double radiusCM)
{
    const V diff=plant.position-rock.position;
    const double test=(.521*rock.scale+.01*radiusCM*plant.scale);
    if(diff.len2()>test*test) return false;
    if(rock.base-.221*rock.scale>plant.base+.55*plant.scale ||
       rock.base+.272*rock.scale<plant.base-.09*plant.scale) return false;
    const V q=Rotate(diff,-rock.angle)*(100./rock.scale);
    const double r=radiusCM*plant.scale/rock.scale+.01;
    return Overlap(q,r,Stone0)||Overlap(q,r,Stone1)||Overlap(q,r,Stone2);
}
struct Plot
{
    std::vector<Instance> Stones;
    struct Base { V Point; double Radius; };
    std::vector<Base> Bases;
    std::vector<Instance> Protected;
    std::vector<V> RejectedRockSites;
    int Salt=0;
    std::vector<Instance> Patch(island::PatchId id) const
    {
        auto values=island::floorPatch(id);
        if(!Salt || id.first < -14 || id.first > -11 || id.second < -20 || id.second > -17) return values;
        // Reseed only the two ground scatter streams inside the test square.
        values.erase(std::remove_if(values.begin(),values.end(),[](const Instance& v){return Inside(v.position);}),values.end());
        for(const auto& v:island::floorPatch(id,uint32_t(Salt))) if(Inside(v.position)) values.push_back(v);
        return values;
    }
    // Build the short local list before accepting candidates in either generator.
    void Cache(const ocean::Game& game)
    {
        Stones.clear();
        Bases.clear();
        Protected.clear();
        RejectedRockSites.clear();
        for(const auto& tile:island::vegetation(game))
        {
            if((tile.center-V{-60,-91}).len2()>20.*20.) continue;
            for(const auto& v:tile.objects)
            {
                if(!Inside(v.position)) continue;
                if(std::string_view(v.name)=="FanPalm") Protected.push_back(v);
                if(std::string_view(v.name)!="Bamboo") continue;
                for(const auto& foot:Roots)
                {
                    const V center=v.position+Rotate(foot.Center,v.angle)*(.01*v.scale);
                    Bases.push_back({center,.01*v.scale*foot.Radius});
                    Protected.push_back({"Bamboo",center,ocean::terrain(center),v.angle,v.scale});
                }
            }
        }
        for(int x=-14;x<=-11;++x) for(int y=-20;y<=-17;++y)
            for(const auto& v:Patch({x,y}))
                if(std::string_view(v.name)=="MossSlab" && Inside(v.position) &&
                   !island::coveredByBuilding(game,v.position))
                {
                    // Static culms and fan palms take precedence over optional ground rocks.
                    // Include the 17.5 cm exposed rootlets, not the entire projected canopy.
                    const bool conflict=std::any_of(Protected.begin(),Protected.end(),[&v](const auto& trunk)
                    {
                        return HitsStone(trunk,v,std::string_view(trunk.name)=="FanPalm"?32.:27.);
                    });
                    if(conflict) RejectedRockSites.push_back(v.position);
                    else Stones.push_back(v);
                }
    }
    bool Clear(const Instance& v,double radius) const
    {
        for(const auto& rock:Stones) if(HitsStone(v,rock,radius)) return false;
        return true;
    }
    template<class Elevation> static bool FitBamboo(Instance& stem,Elevation height)
    {
        const double ground=height(stem.position);
        double low=ground-.025, high=ground+.34*stem.scale;
        const double cm=.01*stem.scale;
        for(const auto& foot:Roots)
        {
            const V center=stem.position+Rotate(foot.Center,stem.angle)*cm;
            for(int i=-1;i<8;++i)
            {
                const V p=i<0?center:center+ocean::dir(i*ocean::tau/8.)*(foot.Radius*cm);
                const double z=height(p);
                // Keep the nominal first ridge at least 1.5 cm above soil, the buried base below it.
                low=std::max(low,z-foot.First*cm+.015);
                high=std::min(high,z+.42*stem.scale);
            }
        }
        if(low>high) return false;
        stem.base=std::clamp(ground-.018,low,high);
        return true;
    }
    bool Place(Instance& v) const
    {
        if(!Inside(v.position) || v.source>=0) return true;
        const std::string_view name=v.name;
        if(name=="MossSlab")
        {
            for(const V p:RejectedRockSites) if((p-v.position).len2()<1.e-12) return false;
            return true;
        }
        if(name=="Bamboo") return FitBamboo(v,[](V p){return ocean::terrain(p);});
        const double grass=GrassRadius(name);
        if(grass>0)
        {
            for(const auto& foot:Bases)
            {
                const double gap=foot.Radius+.01*grass*v.scale;
                if((v.position-foot.Point).len2()<gap*gap) return false;
            }
            const double h=ocean::terrain(v.position);
            if(h<=.49 || creek::bank(v.position)<.06 || island::forestTrack(v.position)<.72) return false;
            if(name!="GrassA" && name!="GrassB" && name!="GrassC")
                v.base=h-.018*v.scale;
            return Clear(v,grass);
        }
        const double cover=CoverRadius(name);
        return !cover || Clear(v,cover);
    }
};
}
