#pragma once
#include "Stream.h"
#include <cstring>
#include <map>
#include <utility>

namespace island
{
using ocean::V;
struct Instance
{
    const char* name;
    V position;
    double base,angle,scale;
    int source=-1;
    bool visible=true;
    bool upland() const { return !std::strcmp(name,"Bamboo") || !std::strcmp(name,"Cinnamon"); }
    bool trunk() const
    {
        return !std::strcmp(name,"SeaPine") || !std::strcmp(name,"Canopy") || !std::strcmp(name,"Fig")
            || !std::strcmp(name,"SeaAlmond") || !std::strcmp(name,"JungleBanyan") || upland();
    }
    const char* variant(bool detailed,bool close=true,bool skyline=false) const
    {
        // At navigation range only the crown line and large stacks
        // affect the silhouette. Never submit undergrowth at this scale.
        if(skyline)
        {
            if(!std::strcmp(name,"ShoreRock") || !std::strcmp(name,"Cliff")) return scale<1.12?nullptr:"ShoreFar";
            if(!std::strcmp(name,"HillCrown") || !std::strcmp(name,"Thicket")) return scale<.92?nullptr:"HillFar";
            if(!std::strcmp(name,"Bamboo") || !std::strcmp(name,"Cinnamon") || !std::strcmp(name,"Canopy")
               || !std::strcmp(name,"Fig") || !std::strcmp(name,"SeaAlmond") || !std::strcmp(name,"JungleBanyan"))
                return "HillFar";
        }
        if(!std::strcmp(name,"ShoreRock") || !std::strcmp(name,"Karst"))
            return close?name:"ShoreFar";
        if(!std::strcmp(name,"WildFernC") || !std::strcmp(name,"ShadeGrass") || !std::strcmp(name,"WoodSorrel"))
            return close?name:nullptr;
        if(!std::strcmp(name,"Windfall")) return detailed?name:nullptr;
        if(!std::strcmp(name,"SeaPine")) return close?name:"SeaPineFar";
        if(!std::strcmp(name,"HillCrown"))
            return close?name:"HillFar";
        if(!std::strcmp(name,"TreeFern")) return close?name:(detailed?"BrushFar":nullptr);
        if(!std::strcmp(name,"ValleyVine")) return close?name:nullptr;
        if(!std::strcmp(name,"PepperVine") || !std::strcmp(name,"GingerSpray")) return close?name:nullptr;
        if(!std::strcmp(name,"Thicket") && !close) return "HillFar";
        if(!std::strcmp(name,"Pandanus")) return close ? name : "PandanusFar";
        if(!std::strcmp(name,"WildPandanus")) return skyline ? nullptr : (close ? name : "WildPandanusFar");
        if(!std::strcmp(name,"BeachHibiscus")) return close ? name : (detailed ? "BrushFar" : nullptr);
        if(!std::strcmp(name,"SeaAlmond")) return detailed && close ? name : (skyline ? "CrownFar" : "SeaAlmondFar");
        if(!std::strcmp(name,"JungleBanyan")) return detailed && close ? name : (skyline ? "CrownFar" : "JungleBanyanFar");
        if(!std::strcmp(name,"CoralHead")) return close?name:nullptr;
        if(!std::strcmp(name,"FanPalm"))
            return close?name:(detailed?"BrushFar":nullptr);
        if(skyline && !trunk() && source<0 && std::strcmp(name,"Cliff")) return nullptr;
        if(!std::strcmp(name,"Cliff")) return name;
        if(!std::strcmp(name,"YoungBamboo")) return close?name:(detailed?"ThicketFar":nullptr);
        if(!std::strcmp(name,"Laurel") || !std::strcmp(name,"Rattan"))
            return close?name:(detailed?"BrushFar":nullptr);
        if(!std::strcmp(name,"Tideline")) return close?name:nullptr;
        if(!std::strcmp(name,"Grass") && !close) return nullptr;
        if(!std::strcmp(name,"Fig")) return detailed && close ? name : (skyline?"CrownFar":"FigFar");
        if(!std::strcmp(name,"Taro") || !std::strcmp(name,"BirdFern"))
            return detailed && close ? name : (detailed?"BrushFar":nullptr);
        if(!std::strcmp(name,"Litter") || !std::strcmp(name,"Gravel") || !std::strcmp(name,"Liana"))
            return detailed && close ? name : nullptr;
        if(!close && (!std::strcmp(name,"Fern") || !std::strcmp(name,"Heliconia") || !std::strcmp(name,"Banana")))
            return detailed?"BrushFar":nullptr;
        if(detailed && (close || !upland())) return name;
        if(!std::strcmp(name,"Thicket")) return "ThicketFar";
        if(!std::strcmp(name,"Bamboo")) return "BambooFar";
        if(!std::strcmp(name,"Cinnamon")) return skyline?"CrownFar":"CinnamonFar";
        if(source>=0) return "PalmFar";
        if(skyline && !std::strcmp(name,"Canopy")) return "CrownFar";
        return std::strcmp(name,"Canopy")==0 ? "CanopyFar" : nullptr;
    }
};
// Half-sized clusters allow the renderer to reject entire groups behind
// a ridge. Keep a hysteresis band wider than the 3 m refresh interval.
constexpr double tileSpan=14.;
inline int detailLevel(double distance,int previous=-1)
{
    if(distance<(previous==2?24.:19.5)) return 2;
    if(distance<((previous==1 || previous==2)?51.:45.)) return 1;
    return distance>(previous==3?213.:231.)?3:0;
}
struct Tile
{
    V center;
    std::vector<Instance> objects;
    int detail=-1;
};

// An understory opening joins camp to the shallows. Ground ferns and
// overhead limbs can cross the trail, woody stems and broad fans cannot.
inline double forestTrack(V p)
{
    if(p.x< -306. && p.x> -493.)
    {
        return std::abs(p.y-ocean::passEast(p.x));
    }
    double s=-p.x;
    if(s<30. || s>79.) return 100.;
    double y=-90.2-.97*std::sin(.211*(s-48.))+16.1*creek::ease(60.,78.,s);
    double bypass=std::abs(p.y-(-90.+.815*(s-31.)));
    return std::min(std::abs(p.y-y),s<51.?bypass:100.);
}
inline double habitat(V p)
{
    return .52*std::sin(.113*p.x+.065*p.y+1.12*std::cos(.131*p.y))
          +.37*std::cos(.169*p.y-.048*p.x)+.19*std::sin(.34*p.x+.27*p.y);
}
inline std::vector<Tile> scatter(const ocean::Game& game)
{
    // Independent stream. Adding decorative species cannot change save IDs.
    uint32_t seed=913754;
    auto random=[&](){ seed=1664525u*seed+1013904223u; return (seed>>8)/16777216.; };
    std::map<std::pair<int,int>,Tile> cells;
    auto insert=[&](Instance value)
    {
        // Keep the waterway open. Hand-placed bank rocks can project into the shallows.
        if(value.source<0 && creek::bank(value.position)<.47 && std::strcmp(value.name,"Crag")
           && std::strcmp(value.name,"Gravel") && std::strcmp(value.name,"Cliff")) return;
        // Leave alternating skylight gaps above the channel. Retain low bank vegetation.
        if(value.source<0)
        {
            // Suppress old sea stacks buried beneath the new saddle.
            if(value.position.x< -226. && std::abs(ocean::terrain(value.position)-value.base)>.36) return;
            V site=value.position;
            double path=forestTrack(site);
            double group=habitat(site);
            auto is=[&](const char* kind){ return !std::strcmp(value.name,kind); };
            bool broad=is("FanPalm") || is("Taro") || is("Banana") || is("Rattan");
            bool woody=value.trunk() || is("Liana") || is("Thicket") || is("HillCrown") ||
                       is("Climber") || is("YoungBamboo") || is("Laurel");
            if(path<4.8 && (is("Fig") || is("Liana") || is("JungleBanyan"))) return;
            if(path<3.9 && (is("HillCrown") || is("SeaAlmond"))) return;
            if(path<2.2 && (is("YoungBamboo") || is("WildPandanus") || is("BeachHibiscus"))) return;
            if(path<1.6 && (woody || broad || is("Boulder") || is("Heliconia"))) return;
            if(path<1.8 && (is("Fern") || is("Grass") || is("BirdFern"))) value.scale*=.42;
            if(broad)
            {
                if(group<-.43 || path<2.45) return;
                value.scale*=.47+.23*creek::ease(2.45,10.,path)+.14*group;
            }
            if((woody || is("Grass")) && group<-.55 && value.base<18. && creek::bank(site)>6.) return;
            if(woody) value.scale*=.78+.27*creek::ease(-.5,.63,group)+.22*std::sin(value.angle*2.36);
            if(is("Boulder") && value.base<2.45 && group<.02) return;
            double edge=creek::bank(value.position);
            double light=5.25+1.54*std::cos(value.position.x*.28);
            if(edge<light && (value.trunk() || !std::strcmp(value.name,"Climber")
               || !std::strcmp(value.name,"Liana") || !std::strcmp(value.name,"Thicket"))) return;
            if(edge<2.05 && (!std::strcmp(value.name,"Taro") || !std::strcmp(value.name,"BirdFern")))
                value.scale*=.69;
        }
        int x=int(std::floor(value.position.x/tileSpan)),y=int(std::floor(value.position.y/tileSpan));
        auto& tile=cells[{x,y}];
        tile.center={tileSpan*(x+.5),tileSpan*(y+.5)};
        tile.objects.push_back(value);
    };
    for(int i=0;i<int(ocean::originalSources);i++)
    {
        const auto& s=game.sources[i];
        if(s.kind!=ocean::Kind::Palm) continue;
        const char* name=i%3==0?"Palm0":(i%3==1?"Palm1":"Palm2");
        insert({name,s.home,ocean::terrain(s.home),s.phase,.86+random()*.32,i});
    }
    for(auto& land:ocean::islands)
    {
        // One jittered planting site per square. Clear the beach and steep ridgelines.
        int radius=int(land.radius);
        for(int x=-radius;x<radius;x+=3)
            for(int y=-radius;y<radius;y+=3)
            {
                V p=land.center+V{x+3*random(),y+3*random()};
                double h=ocean::baseTerrain(p);
                if(h<2.42 || h>61 || (p-ocean::spawnPoint()).len2()<195) continue;
                V grad{(ocean::baseTerrain(p+V{.5,0})-ocean::baseTerrain(p-V{.5,0})),
                       (ocean::baseTerrain(p+V{0,.5})-ocean::baseTerrain(p-V{0,.5}))};
                if(grad.len2()>1.55) continue;
                double patch=.48+.27*std::sin(p.x*.19)+.16*std::cos(p.y*.28);
                if(random()>patch+.2) continue;
                double n=random(), a=random()*ocean::tau;
                double grove=std::sin(p.x*.119+p.y*.052)+std::cos(p.y*.128);
                if(&land==ocean::islands && h>3.28 && h<17 && n<.57 && grove>.19 && grad.len2()<.62)
                    insert({"Bamboo",p,h,a,.72+.39*random()});
                else if(&land==ocean::islands && h>5 && h<43 && n<.44 && grove<.014)
                    insert({"Cinnamon",p,h,a,.75+.51*random()});
                else if(n<.19 && h>4.6)
                {
                    double scale=.65+.51*random();
                    insert({"Canopy",p,h,a,scale});
                    if(a<4.75) insert({"Climber",p,h,a,scale});
                    if(a>1.7)
                    {
                        V roots=p+ocean::dir(a)*1.25;
                        insert({"Fern",roots,ocean::baseTerrain(roots)-.07,a,1.36});
                    }
                }
                else if(n<.28)
                    insert({"Boulder",p,h-.1,a,.45+random()*.92});
                else
                {
                    const char* type=n<.33?"Heliconia":(n<.66?"Banana":"Fern");
                    insert({type,p,h-.035,a,.78+random()*.9});
                    V neighbor=p+ocean::dir(a)*.92;
                    insert({"Banana",neighbor,ocean::baseTerrain(neighbor)-.05,a+1.7,.42+.4*random()});
                }
            }
        // Irregular clumps leave bare soil between patches. The inland slope gets larger rocks.
        for(int i=0;i<radius*radius/2;i++)
        {
            V p=land.center+V{2*random()-1,2*random()-1}*radius;
            double h=ocean::baseTerrain(p);
            if(h<2.28 || h>22 || (p-ocean::spawnPoint()).len2()<161) continue;
            double a=random()*ocean::tau;
            if(h>3.5 && random()<.054)
                insert({"Boulder",p,h-.15,a,1.1+1.6*random()});
            else
                for(int j=0;j<3;j++)
                {
                    V q=p+ocean::dir(a+2.4*j)*(.17+j*.44);
                    insert({"Grass",q,ocean::baseTerrain(q)-.03,a+j,.71+random()*.91});
                }
        }
        for(int i=0;i<radius*7;i++)
        {
            double a=random()*ocean::tau;
            V p=land.center+ocean::dir(a)*(land.radius*(.83+.36*random()));
            double h=ocean::baseTerrain(p);
            if(h< -1.6 || h>2.6 || (p-ocean::spawnPoint()).len()<7) continue;
            // Shoreline pebbles stay below ankle height.
            insert({"Boulder",p,h-.025,a,.09+random()*.28});
            for(int j=0;j<4;j++)
            {
                V q=p+ocean::dir(a+1.7*j)*(.16+random()*.82);
                insert({"Boulder",q,ocean::baseTerrain(q)-.008,a+j,.035+.094*random()});
            }
        }
    }
    // The exposed capes extend beyond the central canopy grid. Use a low,
    // wind-pruned fringe in clusters, leaving room for a camp by the water.
    seed=382678u;
    const auto& home=ocean::islands[0];
    for(int i=0;i<5140;++i)
    {
        V p=home.center+ocean::dir(ocean::tau*random())*(home.radius*(.61+.72*random()));
        double h=ocean::baseTerrain(p);
        if(h<1.52 || h>5.86 || habitat(p)<-.12 || (p-ocean::spawnPoint()).len2()<1849. ||
           creek::bank(p)<8.) continue;
        double n=random(),growth=creek::ease(1.4,4.67,h);
        const char* species=n<.10*growth?"Canopy":(n<.61?"HillCrown":(n<.8?"Laurel":"FanPalm"));
        insert({species,p,h-.095,random()*ocean::tau,(.47+.43*growth)*(.63+.78*random())});
    }
    // Preserve the original ledge and ravine seeds across edits on the other
    // islands. In particular, moving an offshore reef must not move trail rocks.
    seed=2695741838u;
    // Small evergreen crowns colonise ledges. This last pass has its own distribution,
    // independent of the saved pickup sequence and the walkable tree trunks.
    for(auto& land:ocean::islands)
    {
        if(&land==&ocean::islands[1]) continue;
        int half=int(land.radius*.64);
        for(int i=-half;i<half;i+=3)
            for(int j=-half;j<half;j+=3)
            {
                V p=land.center+V{i+random()*3,j+random()*3};
                double h=ocean::baseTerrain(p);
                if(h<10.) continue;
                double dx=ocean::baseTerrain(p+V{.5,0})-ocean::baseTerrain(p-V{.5,0});
                double dy=ocean::baseTerrain(p+V{0,.5})-ocean::baseTerrain(p-V{0,.5});
                double slope=std::hypot(dx,dy);
                double band=.76+.26*std::cos(.33*p.x+.23*p.y)+.24*std::sin(h*.72+.38*p.y);
                if(slope>2.16 || random()>band-(slope<.7?.37:.0)) continue;
                insert({"Thicket",p,h-.27,random()*ocean::tau,.67+random()*.94});
            }
    }
    // Extra canopy, low plants and decaying litter share a dedicated deterministic stream.
    seed=82917;
    auto grow=[&](const char* model,V p,double scale,double bury=0.)
    {
        insert({model,p,ocean::baseTerrain(p)-bury,ocean::tau*random(),scale});
    };
    for(const auto& land:ocean::islands)
    {
        if(&land==&ocean::islands[1]) continue;
        for(int i=0;i<int(land.radius*land.radius*.37);++i)
        {
            V p=land.center+ocean::dir(random()*ocean::tau)*(std::sqrt(random())*land.radius);
            double h=ocean::baseTerrain(p);
            if(h<2.96 || h>51 || (p-ocean::spawnPoint()).len2()<300 || creek::bank(p)<.5) continue;
            double dx=ocean::baseTerrain(p+V{.5,0})-ocean::baseTerrain(p-V{.5,0});
            double dy=ocean::baseTerrain(p+V{0,.5})-ocean::baseTerrain(p-V{0,.5});
            if(dx*dx+dy*dy>1.32) continue;
            double choice=random();
            if(choice<.084 && h>4.22 && creek::bank(p)>4.4)
            {
                double scale=.66+.59*random();
                grow("Fig",p,scale);
                grow("Liana",p,scale);
            }
            else if(choice<.65)
            {
                grow(choice<.32?"Taro":"BirdFern",p,.62+.89*random(),.046);
                grow("Grass",p+ocean::dir(i*2.4)*.67,1.4,.066);
            }
            else grow("Litter",p,.7+.61*random(),.008);
        }
    }
    seed=3879436631u;
    for(int sign:{-1,1})
    {
        for(int i=0;i<222;i++)
        {
            double s=40.+i*.364;
            V p=creek::center(s)+V{0,sign*(creek::width(s)+.64+random()*2.4)};
            grow(i%3==0?"Taro":"BirdFern",p,.62+random()*.85,.045);
            if(i%6==0)
            {
                double bloom=random();
                if(bloom>.53) grow("Heliconia",p,.58+.47*bloom);
                else grow("Fern",p,1.27);
            }
            if(i%19==0)
            {
                V q=p+V{0,sign*(4.1+random()*1.6)};
                grow("Fig",q,.67+.37*random());
                grow("Liana",q,1.16);
            }
            V rim=creek::center(s)+V{0,sign*(creek::width(s)+random()*.64-.39)};
            if(i%2==0) grow("Crag",rim,.29+random()*.93,.14);
            else grow("Gravel",rim,.42+.78*random(),.015);
            if(i%4==0)
            {
                V shoal=creek::center(s)+V{0,sign*creek::width(s)*(.46+random()*.43)};
                grow("Crag",shoal,.21+random()*.53,.064);
            }
        }
        // Columnar rock outcrops flanking the plunge pool, leaving a clear sight line upstream.
        for(int j=0;j<34;j++)
        {
            double s=107+random()*17;
            V p=creek::center(s)+V{0,sign*(creek::width(s)+2.81+random()*5.7)};
            grow("Cliff",p,.95+random()*1.47,.27);
        }
        for(int j=0;j<9;j++)
        {
            V p=creek::center(118.85)+V{0,sign*(6.56+j*1.12)};
            insert({"Cliff",p,ocean::baseTerrain(p)-.31,j*2.4,2.48+random()*.84});
        }
    }
    // Secondary growth follows humid hollows instead of a uniform density increase.
    // This independent pass is decorative. It does not change saved palms or collisions.
    seed=39713541;
    for(const auto& land:ocean::islands)
    {
        if(&land==&ocean::islands[1]) continue;
        for(int i=0;i<int(land.radius*land.radius*.165);++i)
        {
            const V p=land.center+ocean::dir(random()*ocean::tau)*(std::sqrt(random())*land.radius);
            const double z=ocean::baseTerrain(p),b=creek::bank(p);
            if(z<3.12 || z>52. || b<2.6 || (p-ocean::spawnPoint()).len2()<272) continue;
            const double shade=std::sin(.19*p.x+.76*std::cos(p.y*.3))+.63*std::cos(p.y*.41);
            const double steep=std::hypot(ocean::baseTerrain(p+V{.42,0})-z,ocean::baseTerrain(p+V{0,.42})-z);
            if(steep>.54 || (b>10. && shade<.035)) continue;
            const bool cane=shade>.79 && steep<.26 && z<25 && b>4.1;
            const bool palm=!cane && b<14 && random()<.36;
            grow(cane?"YoungBamboo":(palm?"Rattan":"Laurel"),p,.72+.79*random(),.075);
            if(shade>.67)
            {
                const V base=p+ocean::dir(random()*ocean::tau)*(1.22+random());
                if(creek::bank(base)>2.34 && ocean::baseTerrain(base)>2.8)
                    grow("Laurel",base,.56+.65*random(),.11);
            }
        }
    }
    // Evergreen margins frame the channel but keep the walking corridor clear.
    for(int side:{-1,1}) for(int i=0;i<71;i++)
    {
        const double s=46.+i*.99+random()*.27;
        const double d=creek::width(s)+3.05+random()*3.48;
        V p=creek::center(s)+V{0,side*d};
        if(ocean::baseTerrain(p)<2.85) continue;
        grow((i%5==0)?"YoungBamboo":(i%3==0?"Rattan":"Laurel"),p,.74+random()*.61,.125);
    }
    // Keep the independent ecological passes last. The distribution is shared
    // across reloads and is independent of the order the player visits islands.
    for(int index=0;index<3;++index)
    {
        seed=803124u+uint32_t(index)*9117u;
        const auto& region=ocean::islands[index];
        const int attempts=index==0?5300:(index==1?3500:2500);
        for(int i=0;i<attempts;++i)
        {
            double bearing=random()*ocean::tau;
            double radius=std::sqrt(random())*region.radius*(index==1?1.35:1.);
            V p=region.center+ocean::dir(bearing)*radius;
            double h=ocean::baseTerrain(p);
            double patch=std::sin(.22*p.x+.32*std::cos(.34*p.y))+.76*std::cos(.26*p.y+.13*p.x);
            if(index==1 && h<-.95 && h>-3.32 && patch>.05)
            {
                grow("CoralHead",p,.68+1.14*random(),.07);
                continue;
            }
            if(h<.74 || (p-ocean::spawnPoint()).len2()<289.) continue;
            double grade=std::hypot(ocean::baseTerrain(p+V{.5,0})-h,ocean::baseTerrain(p+V{0,.5})-h);
            if(index==0)
            {
                if(h<3.05 || creek::bank(p)<2.1) continue;
                if(h>14. && grade<1.25 && patch>-.26)
                    grow("HillCrown",p,.69+1.11*random(),.15);
                else if(grade<.47 && patch>-.37)
                    grow(i%3==0?"Rattan":"FanPalm",p,.69+.84*random(),.06);
            }
            else if(index==1)
            {
                if(h<2.57 && patch>-.06)
                    grow("Pandanus",p,.34+.65*random(),.075);
                else if(h>2.5 && grade<.54 && patch>-.43)
                    grow(i%5==0?"FanPalm":"HillCrown",p,.87+.97*random(),.12);
            }
            else
            {
                if(grade>.61 && h>3.2 && h<22. && patch>-.01 && i%2==0)
                    grow("Karst",p,.29+.55*random(),.21);
                else if(grade<.52 && h>1.63 && h<36. && patch>-.13 && i%3)
                    grow("SeaPine",p,.69+.54*random(),.11);
                else if(grade<1.35 && h>6. && patch>.36)
                    grow("HillCrown",p,.58+random(),.12);
            }
        }
    }
    // Additional cohorts of staggered ages follow the valley floor and
    // humid saddles. Seeds do not affect the saved palms or the river rocks.
    seed=712682;
    for(int j=0;j<3700;++j)
    {
        V p=ocean::islands[0].center+V{random()*2.-1.,random()*2.-1.}*147.;
        double z=ocean::baseTerrain(p),g=habitat(p);
        if(z<3.35 || z>41. || creek::bank(p)<5. || g<-.18 || forestTrack(p)<2.5 ||
           (p-ocean::spawnPoint()).len2()<268.) continue;
        double slope=std::abs(ocean::baseTerrain(p+V{.53,0})-z)+std::abs(ocean::baseTerrain(p+V{0,.53})-z);
        if(slope<.39 && j%3==0)
            grow(z<15.5 && g>.38?"Bamboo":"Cinnamon",p,.56+random()*.82);
        else if(slope<.62 && j%2) grow("FanPalm",p,.64+.73*random(),.035);
        else if(slope<.95) grow("HillCrown",p,.92+random()*.93,.19);
    }
    // Storm-thrown wood follows the local contour. Keep the passage open.
    for(int j=0;j<2300;++j)
    {
        V p=ocean::islands[0].center+V{random()*2.-1.,random()*2.-1.}*145.;
        double h=ocean::baseTerrain(p);
        if(h<3.46 || h>27. || forestTrack(p)<2.6 || creek::bank(p)<2.1 || habitat(p)<-.31) continue;
        double dx=ocean::baseTerrain(p+V{.5,0})-h,dy=ocean::baseTerrain(p+V{0,.5})-h;
        if(std::hypot(dx,dy)>.145 || j%3) continue;
        insert({"Windfall",p,h-.065,std::atan2(dx,-dy),.65+random()*.49});
    }
    // Talus aprons under the scarps, detached sea rocks and wrack along
    // exposed reaches. Keep passages open in the landing cove and lagoon.
    for(int n=0;n<3;n++)
    {
        auto& land=ocean::islands[n];
        seed=178679u+421u*n;
        for(int j=0;j<5100;++j)
        {
            double a=random()*ocean::tau;
            V p=land.center+ocean::dir(a)*((.29+random()*1.05)*land.radius);
            if((p-ocean::spawnPoint()).len2()<1089 || creek::bank(p)<4.3) continue;
            double z=ocean::baseTerrain(p), group=habitat(p);
            if(z< -4.1 || z>(n==2?10.:2.53)) continue;
            V rel=(p-land.center)*(1./land.radius);
            if(n==1 && (rel.y>.08 || rel.x<-.32)) continue;
            if(n==2 && rel.x>.41 && rel.y<.32) continue;
            if(n==0 && rel.x>.68 && std::abs(rel.y)<.32) continue;
            if(z>.14 && z<.73 && group>.14) grow("Tideline",p,.83+random()*.7,.02);
            if(group<(n==2?-.13:(n==0?.32:.61))) continue;
            if(z< -1.4 && j%3) continue;
            double size=z< -1.4?1.2+random()*1.26:(.22+random()*.86)*(n==2?1.34:.86);
            insert({"ShoreRock",p,z-.17,a+.44*random(),size});
        }
    }
    // Climbing wild pepper follows cinnamon trunks, including their lean and
    // root phase. The leafy margins run beside, never across, the forest path.
    for(auto& entry:cells)
    {
        auto& plants=entry.second.objects;
        const auto startSize=plants.size();
        for(size_t n=0;n<startSize;++n)
        {
            auto vine=plants[n];
            if(std::strcmp(vine.name,"Cinnamon") || habitat(vine.position)<-.15 ||
               vine.base>28. || std::cos(vine.angle*5.7)<-.59) continue;
            if(std::sin(vine.angle*8.6)>.12 && forestTrack(vine.position)>2.8)
            {
                auto veil=vine;
                veil.name="ValleyVine";
                plants.push_back(veil);
            }
            vine.name="PepperVine";
            plants.push_back(vine);
        }
    }
    seed=122048;
    for(int n=0;n<6300;++n)
    {
        V p=home.center+V{random()*2.-1.,random()*2.-1.}*142.;
        double z=ocean::baseTerrain(p),edge=creek::bank(p),path=forestTrack(p);
        if(z<2.81 || z>27 || path<1.89 || edge<1.68 || (p-ocean::spawnPoint()).len2()<201) continue;
        if(std::abs(ocean::baseTerrain(p+V{.48,0})-z)>.26 || habitat(p)<-.15) continue;
        double flush=.52*std::sin(.74*p.x+.93*p.y)+.48*std::cos(.61*p.y-.42*p.x);
        if(flush<(edge<7.3 || path<5.3?.03:.39)) continue;
        grow("GingerSpray",p,.67+.51*random(),.035);
        if(flush>.58)
        {
            V other=p+ocean::dir(random()*ocean::tau)*.78;
            if(forestTrack(other)>1.54 && creek::bank(other)>1.3)
                grow("GingerSpray",other,.46+.41*random(),.04);
        }
    }
    // Tree ferns lean into gaps above the low layer, favouring sheltered
    // terraces. Their crowns stay clear of the walking track and water.
    seed=0xaba321c9;
    for(int j=0;j<1360;++j)
    {
        const double s=41.+random()*82.;
        const double side=(j&1)?1.:-1.;
        const double ridge=-90.2-.97*std::sin(.211*(s-48.))+16.1*creek::ease(60.,78.,s);
        const double y=s<78.?ridge:creek::center(s).y;
        V at{-s,y+side*((s<78.?3.1:creek::width(s)+1.6)+random()*10.9)};
        const double height=ocean::baseTerrain(at);
        if(height<3.8 || height>32. || creek::bank(at)<1.21 || forestTrack(at)<2.7) continue;
        if(std::abs(ocean::baseTerrain(at+V{.41,.27})-height)>.25) continue;
        if(random()>.093+.092*habitat(at)) continue;
        insert({"TreeFern",at,height-.04,random()*ocean::tau,.58+.68*random()});
    }
    // Independent tropical forest on the new saddle. The dry, western
    // slopes shelter bamboo and cinnamon. Figs and tree ferns colonise
    // humid, east-facing folds. The highest rocks keep an open skyline.
    seed=0x1a46b551u;
    for(size_t i=ocean::originalSources;i<game.sources.size();++i)
    {
        const auto& s=game.sources[i];
        if(s.kind==ocean::Kind::Palm)
            insert({i%2?"Palm2":"Palm0",s.home,ocean::terrain(s.home),s.phase,.77+.54*random(),int(i)});
    }
    for(int x=-547;x< -263;x+=3)
        for(int y=-249;y<86;y+=3)
        {
            V p{x+random()*3.,y+random()*3.};
            const double h=ocean::terrain(p);
            if(h<.29 || h-ocean::baseTerrain(p)<.41 || forestTrack(p)<1.9) continue;
            const double slope=std::hypot(ocean::terrain(p+V{.65,0})-h,ocean::terrain(p+V{0,.65})-h);
            double grove=habitat(p)+.26*std::sin(p.y*.47+p.x*.14);
            double age=.62+.55*random()+.18*grove;
            const double n=random(),yaw=ocean::tau*random();
            if(h<1.68)
            {
                if(n<.065 && slope<.45) insert({"ShoreRock",p,h-.14,yaw,.32+.41*age});
                continue;
            }
            if(slope>.53 || h>42.)
            {
                if(n<.34 && h<54.) insert({"Thicket",p,h-.12,yaw,age*.84});
                else if(n>.82) insert({"Cliff",p,h-.19,yaw,age*.55});
                continue;
            }
            if(grove<-.39 || n>.83)
            {
                if(n<.38) insert({"Laurel",p,h-.045,yaw,age});
                continue;
            }
            const bool low=h<3.58;
            const bool cloud=p.y> -86. || h>24.;
            const char* name=low ? (n<.5?"HillCrown":"FanPalm") :
                (cloud ? (n<.135?"Fig":n<.36?"TreeFern":n<.61?"Canopy":"HillCrown") :
                (n<.31?"Bamboo":n<.59?"Cinnamon":n<.69?"YoungBamboo":"Canopy"));
            insert({name,p,h-.088,yaw,age*(low?.73:1.)});
            if(grove>.08)
            {
                V q=p+ocean::dir(yaw+.76)*1.68;
                double z=ocean::terrain(q);
                if(z>1.2 && forestTrack(q)>1.72 && std::abs(z-h)<.63)
                    insert({cloud?(n<.31?"BirdFern":"Rattan"):(n<.39?"GingerSpray":"Laurel"),q,z-.053,yaw,age});
            }
        }

    // Ledges collect ferns and wet stone. Keep both shoulders broken
    // into pockets so the player can read the route through the pass.
    seed=0x1572c9u;
    for(int i=0;i<1400;++i)
    {
        const double s=312.+165.*random(),side=i%2?1.:-1.;
        V p{-s,ocean::passEast(-s)+side*(1.48+6.74*random())};
        const double h=ocean::terrain(p);
        if(h<1.3) continue;
        const double slope=std::abs(ocean::terrain(p+V{0,.49})-h);
        double lush=.54+.24*std::cos(.37*s+side)+.22*std::sin(.54*p.y-.12*s);
        if(random()>lush) continue;
        double n=random(),a=random()*ocean::tau;
        const double edge=forestTrack(p);
        const char* species;
        double size=.47+.56*random();
        if(slope>.38)
        {
            species=n<.49?"Crag":n<.78?"Thicket":"Laurel";
            if(n<.49) size*=1.35;
        }
        else if(edge<2.55) species=n<.37?"WildFernC":n<.73?"ShadeGrass":"WoodSorrel";
        else if(n<.14 && edge>4.) species="TreeFern";
        else if(n<.47) species="GingerSpray";
        else species=n<.68?"Rattan":"Laurel";
        insert({species,p,h-.056,a,size});
    }
    // Clumps break up the escarpment. Large tree crowns favour the
    // usable ledges and lower brush follows cracks on the steep faces.
    for(int i=0;i<7500;i++)
    {
        V p{-317.-191.*random(),-203.+246.*random()};
        const double h=ocean::terrain(p);
        if(h<9. || h>60. || forestTrack(p)<5.9 || habitat(p)<-.33) continue;
        const double dx=ocean::terrain(p+V{.36,0})-h,dy=ocean::terrain(p+V{0,.36})-h;
        double grade=dx*dx+dy*dy;
        if(grade<.062 || grade>1.67) continue;
        double n=random();
        const char* species=grade>.44?(n<.24?"Cliff":"Thicket"):(n<.11?"Canopy":"HillCrown");
        insert({species,p,h-.135,std::atan2(dy,dx),.54+.68*random()});
    }
    // Wild desert-island forest expansion & coastal tropical belt (SeaAlmond, WildPandanus,
    // BeachHibiscus, JungleBanyan + ultra-dense mega-island canopy & layered understory).
    // Uses an independent deterministic stream and stays clear of the Task 2-5 PCG survey tile
    // ([-128,-42] x [-113,-47]), spawn clearing, forest tracks, and creek channel.
    seed=0x51a7c9e3u;
    auto inSurveyTile=[](V p){ return p.x>=-128. && p.x<=-42. && p.y>=-113. && p.y<=-47.; };
    // 1. Expanded coastal & dense interior jungle across northern/central Dao Binh Minh
    for(int i=0;i<4400;++i)
    {
        V p{-706.+670.*random(), -406.+606.*random()};
        const double h=ocean::terrain(p);
        if(h<1.06 || h>62. || ocean::islandAt(p)!=0) continue;
        if((p-ocean::spawnPoint()).len2()<360.) continue;
        const double path=forestTrack(p), bank=creek::bank(p);
        if(path<2.85 || bank<3.1) continue;
        const double dx=ocean::terrain(p+V{.55,0})-h, dy=ocean::terrain(p+V{0,.55})-h;
        const double slope=std::hypot(dx,dy);
        if(slope>.98) continue;
        const double n=random(), yaw=ocean::tau*random();
        const bool inSurvey=inSurveyTile(p);
        // Coastal desert-island fringe (h = 1.06..6.5 m): Sea Almond, Wild Pandanus, Beach Hibiscus, FanPalm
        if(h<6.5)
        {
            if(slope>.56) continue;
            if(n<.25 && !inSurvey && h>1.58 && path>4.2 && bank>5.2)
                insert({"SeaAlmond",p,h-.12,yaw,.74+.50*random()});
            else if(n<.58 && h<5.6)
                insert({"WildPandanus",p,h-.08,yaw,.58+.54*random()});
            else if(n<.86)
                insert({"BeachHibiscus",p,h-.09,yaw,.66+.58*random()});
            else if(!inSurvey && h>2.1 && bank>5.2)
                insert({(i%3==0)?"FanPalm":"Canopy",p,h-.08,yaw,.68+.46*random()});
        }
        // Dense interior & mega-peninsula rainforest (multi-tier canopy + thick understory)
        else if(!inSurvey)
        {
            if(slope>.68)
            {
                if(n<.48) insert({"Thicket",p,h-.14,yaw,.72+.72*random()});
                continue;
            }
            if(n<.14 && h<42. && path>4.8 && bank>6.0)
                insert({"JungleBanyan",p,h-.16,yaw,.78+.48*random()});
            else if(n<.25 && h<24. && path>4.0 && bank>5.2)
                insert({"SeaAlmond",p,h-.12,yaw,.72+.46*random()});
            else if(n<.43 && h<44. && bank>5.2)
                insert({"Canopy",p,h-.10,yaw,.74+.54*random()});
            else if(n<.56 && h<19. && bank>5.2)
                insert({"Bamboo",p,h-.06,yaw,.78+.40*random()});
            else if(n<.70 && h<42.5 && bank>5.2)
                insert({"Cinnamon",p,h-.08,yaw,.76+.50*random()});
            else if(n<.82 && h<34. && path>4.8 && bank>5.5)
            {
                const double figScale=.68+.52*random();
                insert({"Fig",p,h-.10,yaw,figScale});
                if(i%2==0) insert({"Liana",p,h-.10,yaw,figScale});
            }
            else if(n<.91)
                insert({(i%2==0)?"TreeFern":"FanPalm",p,h-.06,yaw,.72+.66*random()});
            else
                insert({(i%4==0)?"Banana":(i%4==1?"Heliconia":(i%4==2?"GingerSpray":"BirdFern")),p,h-.04,yaw,.78+.68*random()});
        }
    }
    // 1b. Ultra-dense rainforest & coastal flora across the newly expanded Mega-Island (south/SW/SE, x < -265)
    for(int i=0;i<5200;++i)
    {
        V p{-708.+442.*random(), -408.+608.*random()};
        const double h=ocean::terrain(p);
        if(h<1.06 || h>62. || ocean::islandAt(p)!=0) continue;
        const double path=forestTrack(p);
        if(path<2.75) continue;
        const double dx=ocean::terrain(p+V{.55,0})-h, dy=ocean::terrain(p+V{0,.55})-h;
        const double slope=std::hypot(dx,dy);
        if(slope>.96) continue;
        const double n=random(), yaw=ocean::tau*random();
        if(h<6.2)
        {
            if(slope>.56) continue;
            if(n<.28 && h>1.55 && path>4.0)
                insert({"SeaAlmond",p,h-.12,yaw,.76+.52*random()});
            else if(n<.60 && h<5.5)
                insert({"WildPandanus",p,h-.08,yaw,.60+.54*random()});
            else if(n<.88)
                insert({"BeachHibiscus",p,h-.09,yaw,.68+.58*random()});
            else if(h>2.0)
                insert({(i%2==0)?"FanPalm":"Canopy",p,h-.08,yaw,.72+.48*random()});
        }
        else
        {
            if(slope>.68)
            {
                if(n<.50) insert({"Thicket",p,h-.14,yaw,.74+.72*random()});
                continue;
            }
            if(n<.16 && h<44. && path>4.8)
                insert({"JungleBanyan",p,h-.16,yaw,.80+.50*random()});
            else if(n<.28 && h<24. && path>4.0)
                insert({"SeaAlmond",p,h-.12,yaw,.74+.48*random()});
            else if(n<.46 && h<48.)
                insert({"Canopy",p,h-.10,yaw,.76+.56*random()});
            else if(n<.60 && h<19.)
                insert({"Bamboo",p,h-.06,yaw,.78+.42*random()});
            else if(n<.73 && h<42.5)
                insert({"Cinnamon",p,h-.08,yaw,.76+.52*random()});
            else if(n<.84 && h<36. && path>4.8)
            {
                const double figScale=.70+.54*random();
                insert({"Fig",p,h-.10,yaw,figScale});
                if(i%2==0) insert({"Liana",p,h-.10,yaw,figScale});
            }
            else if(n<.93)
                insert({(i%2==0)?"TreeFern":"FanPalm",p,h-.06,yaw,.74+.68*random()});
            else
                insert({(i%4==0)?"Banana":(i%4==1?"Heliconia":(i%4==2?"GingerSpray":"BirdFern")),p,h-.04,yaw,.78+.70*random()});
            // Layered undergrowth companion under mega-island canopy
            if(i%2==0 && slope<.48)
            {
                V q=p+ocean::dir(yaw+1.9)*(1.3+1.6*random());
                const double qh=ocean::terrain(q);
                if(qh>2.2 && forestTrack(q)>2.5 && std::abs(qh-h)<.9)
                    insert({(i%8==0)?"Taro":((i%6==0)?"Laurel":((i%4==0)?"Rattan":"BirdFern")),q,qh-.05,yaw+1.3,.76+.70*random()});
            }
        }
    }
    // 1c. Cover high SW/SE/Far-South mountain crests (>26 m) so aerial vistas have ZERO bald summits
    seed=0x77b21e4au;
    for(int i=0;i<1500;++i)
    {
        V p{-706.+366.*random(), -402.+580.*random()};
        const double h=ocean::terrain(p);
        if(h<26. || h>82. || ocean::islandAt(p)!=0) continue;
        const double dx=ocean::terrain(p+V{.55,0})-h, dy=ocean::terrain(p+V{0,.55})-h;
        const double slope=std::hypot(dx,dy);
        if(slope>1.12) continue;
        const double sink=std::min(.28, .12+.22*slope);
        const double n=random(), yaw=ocean::tau*random();
        if(n<.42 && h<68.) insert({"Canopy",p,h-sink,yaw,.94+.46*random()});
        else if(n<.58 && h<54. && slope<.32) insert({"JungleBanyan",p,h-sink-.04,yaw,.86+.42*random()});
        else insert({"HillCrown",p,h-sink,yaw,.98+.48*random()});
    }
    // 1d. Ultra-dense rainforest canopy boost across expanded Mega-Island (x <= -340, strictly >250 m from north stream)
    // Packs thousands of additional trees & understory layers across valleys, ridges & beaches with minimal north LOD cost.
    seed=0x92c4e17bu;
    for(int i=0;i<9400;++i)
    {
        V p{-708.+368.*random(), -408.+608.*random()};
        const double h=ocean::terrain(p);
        if(h<1.08 || h>78. || ocean::islandAt(p)!=0) continue;
        const double path=forestTrack(p);
        if(path<2.75) continue;
        const double dx=ocean::terrain(p+V{.55,0})-h, dy=ocean::terrain(p+V{0,.55})-h;
        const double slope=std::hypot(dx,dy);
        if(slope>1.02) continue;
        const double n=random(), yaw=ocean::tau*random();
        if(h<6.0)
        {
            if(slope>.58) continue;
            if(n<.32 && h>1.48 && path>3.8)
                insert({"SeaAlmond",p,h-.12,yaw,.74+.52*random()});
            else if(n<.64 && h<5.4)
                insert({"WildPandanus",p,h-.08,yaw,.58+.56*random()});
            else if(n<.88)
                insert({"BeachHibiscus",p,h-.09,yaw,.66+.58*random()});
            else if(h>1.9)
                insert({"Canopy",p,h-.10,yaw,.76+.48*random()});
        }
        else
        {
            if(slope>.72)
            {
                if(n<.60) insert({"Thicket",p,h-std::min(.28, .14+.18*slope),yaw,.94+.52*random()});
                continue;
            }
            const double sink=std::min(.28, .12+.22*slope);
            if(n<.18 && h<48. && path>4.5 && slope<.32)
                insert({"JungleBanyan",p,h-sink-.04,yaw,.78+.50*random()});
            else if(n<.32 && h<26. && path>3.8 && slope<.42)
                insert({"SeaAlmond",p,h-sink-.02,yaw,.74+.48*random()});
            else if(n<.54 && h<74.)
                insert({"Canopy",p,h-sink,yaw,.78+.54*random()});
            else if(n<.68 && h<20. && slope<.45)
                insert({"Bamboo",p,h-std::min(.24, .08+.20*slope),yaw,.78+.42*random()});
            else if(n<.80 && h<42.2)
                insert({"Cinnamon",p,h-sink,yaw,.76+.50*random()});
            else if(n<.90 && h<44. && path>4.6 && slope<.42)
                insert({"Fig",p,h-sink-.02,yaw,.72+.52*random()});
            else
                insert({"HillCrown",p,h-sink,yaw,.96+.46*random()});
        }
    }
    // 1e. Extra north & mid-island jungle canopy thickening (outside PCG survey tile & spawn clearing)
    seed=0xa731d52fu;
    for(int i=0;i<1150;++i)
    {
        V p{-340.+302.*random(), -255.+340.*random()};
        const double h=ocean::terrain(p);
        if(h<1.25 || h>54. || ocean::islandAt(p)!=0 || inSurveyTile(p)) continue;
        if((p-ocean::spawnPoint()).len2()<420. || (p-V{-85.3,-74.31}).len2()<4200.) continue;
        const double path=forestTrack(p), bank=creek::bank(p);
        if(path<3.4 || bank<4.6) continue;
        const double dx=ocean::terrain(p+V{.55,0})-h, dy=ocean::terrain(p+V{0,.55})-h;
        const double slope=std::hypot(dx,dy);
        if(slope>.82) continue;
        const double sink=std::min(.28, .12+.20*slope);
        const double n=random(), yaw=ocean::tau*random();
        if(h<5.8)
        {
            if(n<.28 && h>1.6 && slope<.42) insert({"SeaAlmond",p,h-sink,yaw,.74+.48*random()});
            else if(n<.66) insert({"WildPandanus",p,h-std::min(.22, .10+.16*slope),yaw,.58+.50*random()});
            else insert({"BeachHibiscus",p,h-std::min(.22, .10+.16*slope),yaw,.68+.54*random()});
        }
        else
        {
            if(n<.36 && h<36. && path>5.0 && slope<.32) insert({"JungleBanyan",p,h-sink-.04,yaw,.76+.46*random()});
            else if(n<.58 && h<18. && slope<.45) insert({"Bamboo",p,h-std::min(.24, .08+.20*slope),yaw,.78+.38*random()});
            else insert({"HillCrown",p,h-sink,yaw,.94+.44*random()});
        }
    }
    // 2. Wild coastal Sea Almond, Wild Pandanus, Beach Hibiscus & Jungle Banyan on Coral Cay & Crag Island
    for(int idx : {1,2})
    {
        const auto& region=ocean::islands[idx];
        for(int i=0;i<1850;++i)
        {
            const double a=random()*ocean::tau;
            const double r=region.radius*(.24+.88*std::sqrt(random()));
            V p=region.center+ocean::dir(a)*r;
            const double h=ocean::terrain(p);
            if(h<1.12 || h>(idx==1?5.6:22.)) continue;
            const double slope=std::hypot(ocean::terrain(p+V{.5,0})-h,ocean::terrain(p+V{0,.5})-h);
            if(slope>.52) continue;
            const double n=random(), yaw=ocean::tau*random();
            if(idx==1)
            {
                if(n<.28 && h>1.75) insert({"SeaAlmond",p,h-.10,yaw,.66+.42*random()});
                else if(n<.66) insert({"BeachHibiscus",p,h-.08,yaw,.64+.48*random()});
                else insert({"WildPandanus",p,h-.07,yaw,.54+.46*random()});
            }
            else
            {
                if(n<.25 && h<12.) insert({"SeaAlmond",p,h-.12,yaw,.70+.44*random()});
                else if(n<.58 && h<9.) insert({"WildPandanus",p,h-.09,yaw,.56+.46*random()});
                else if(n<.82 && h<12.) insert({"BeachHibiscus",p,h-.08,yaw,.62+.48*random()});
                else if(h>5.5) insert({"JungleBanyan",p,h-.15,yaw,.68+.42*random()});
            }
        }
    }
    std::vector<Tile> tiles;
    for(auto& entry:cells) tiles.emplace_back(std::move(entry.second));
    return tiles;
}


// All sessions share the same seed and source order. Visibility and LOD are copied per scene.
inline const std::vector<Tile>& vegetation(const ocean::Game& game)
{
    static const auto map=scatter(game);
    return map;
}
struct BankObstacle { V position; double radius,top; };
inline const std::vector<BankObstacle>& bankObstacles(const ocean::Game& game)
{
    static const auto obstacles=[&game]()
    {
        std::vector<BankObstacle> result;
        for(auto& tile:vegetation(game))
            for(auto& obj:tile.objects)
            {
                if(!std::strcmp(obj.name,"ShoreRock"))
                {
                    if(obj.scale>.31) result.push_back({obj.position,1.12*obj.scale+.18,obj.base+1.78*obj.scale});
                    continue;
                }
                if(!std::strcmp(obj.name,"Windfall"))
                {
                    for(int k=-2;k<=2;++k)
                        result.push_back({obj.position+ocean::dir(obj.angle)*(.65*k*obj.scale),
                                          .31*obj.scale+.19,obj.base+(.55-.085*k)*obj.scale});
                    continue;
                }
                bool tall=!std::strcmp(obj.name,"Cliff") || !std::strcmp(obj.name,"Karst");
                if(!tall && (std::strcmp(obj.name,"Crag") || obj.scale<.88)) continue;
                result.push_back({obj.position,(tall?1.33:.68)*obj.scale+.19,
                                  obj.base+(tall?3.46:.61)*obj.scale});
            }
        return result;
    }();
    return obstacles;
}
inline bool coveredByBuilding(const ocean::Game& game,V p)
{
    for(const auto& b:game.buildings)
        if(b.kind!=ocean::Raft && (b.pos-p).len2()<(b.kind==ocean::Hut?9.:1.)) return true;
    return false;
}
inline const std::vector<V>& hardwoods(const ocean::Game& game)
{
    static const auto trunks=[&game]()
    {
        std::vector<V> locations;
        for(auto& tile:vegetation(game))
            for(auto& plant:tile.objects)
                if(plant.trunk()) locations.push_back(plant.position);
        return locations;
    }();
    return trunks;
}
}
