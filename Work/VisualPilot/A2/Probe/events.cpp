#include "Visuals/PilotPlot.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace ocean;
int main(int argc,char** argv)
{
    assert(argc==2);
    Game g;
    auto face=[&](int i) {
        V d=g.sources[i].home-g.pos;
        g.yaw=std::atan2(d.y,d.x);
        for(int k=0;k<90 && (g.pos-g.sources[i].home).len()>1.5;k++) g.tick(.05,{1});
        assert(g.target().source==i);
    };
    assert(g.target().source==0);
    g.interact();
    assert(g.bag[Coconut]==1);
    g.equip(Coconut);
    g.use();
    for(int i:{1,2,3}) {face(i); g.interact();}
    g.craft(Axe);
    assert(g.held==Axe);
    face(4);
    for(int i=0;i<3;i++)
    {
        g.use();
        for(int n=0;n<5;n++) g.tick(.1,{});
    }
    assert(g.bag[Wood]==6 && g.sources[4].backAt>g.time);
    printf("Harvest and chop OK wood=%d palm ID 4 backAt=%.3f\n",g.bag[Wood],g.sources[4].backAt);
    auto bytes=g.save();
    std::ofstream out(argv[1],std::ios::binary);
    out.write((const char*)bytes.data(),bytes.size()); out.close();
    Game second;
    std::ifstream in(argv[1],std::ios::binary);
    std::vector<uint8_t> loaded((std::istreambuf_iterator<char>(in)),{});
    assert(second.load(loaded.data(),loaded.size()) && second.save()==bytes);
    assert(second.bag==g.bag && second.sources[4].backAt==g.sources[4].backAt);
    printf("Saved and read back %zu bytes, same inventory and palm backAt\n",bytes.size());
    pilot::Plot p;
    p.Cache(second);
    assert(p.Stones.size()==9);
    assert(p.Bases.size()==40);
    pilot::Plot alt;
    alt.Salt=417;
    alt.Cache(second);
    assert(p.RejectedRockSites.empty());
    assert(alt.Stones.size()+alt.RejectedRockSites.size()==12 && !alt.RejectedRockSites.empty());
    for(const auto& rock:alt.Stones) for(const auto& tree:alt.Protected)
        assert(!pilot::HitsStone(tree,rock,std::string_view(tree.name)=="FanPalm"?32.:27.));
    printf("Rejected rock sites near bamboo/palms on salt 417 = %zu\n",alt.RejectedRockSites.size());
    printf("Local rocks seed0=%zu salt417=%zu\n",p.Stones.size(),alt.Stones.size());
    for(int x=-14;x<=-11;++x) for(int y=-20;y<=-17;++y)
    {
        auto first=p.Patch({x,y}),other=alt.Patch({x,y});
        auto filter=[](auto& v){v.erase(std::remove_if(v.begin(),v.end(),[](const auto& t){return pilot::Inside(t.position);}),v.end());};
        filter(first); filter(other);
        assert(first.size()==other.size());
        for(size_t i=0;i<first.size();++i)
        {
            assert(!std::strcmp(first[i].name,other[i].name) && (first[i].position-other[i].position).len2()==0);
            assert(first[i].angle==other[i].angle && first[i].base==other[i].base && first[i].scale==other[i].scale);
        }
    }
    int count=0;
    for(const auto& tile:island::vegetation(second)) for(auto v:tile.objects)
    {
        if(!pilot::Inside(v.position) || std::string_view(v.name)!="Bamboo")continue;
        auto flat=v;
        assert(pilot::Plot::FitBamboo(flat,[](V){return 4.0;}));
        double original=v.base;
        assert(p.Place(v));
        ++count;
        auto a=v.position;
        double best=100;
        for(int i=0;i<8;++i)
        {
        second.pos=a+dir(i*tau/8.)*1.5;
        second.z=terrain(second.pos);
        second.yaw=tau/2+i*tau/8.;
        double closest=10.;
        for(int j=0;j<65;j++)
        {
            second.tick(.025,{1});
            closest=std::min(closest,(second.pos-a).len());
        }
        assert(closest>.70);
        best=std::min(best,closest);
        }
        double closest=best;
        printf("Bamboo at %.5f %.5f flatZ=%.4f slopeZ=%.4f oldZ=%.4f closest body to pivot %.3fm\n",a.x,a.y,flat.base,v.base,original,closest);
        assert(closest>.70 && closest<.8);
    }
    assert(count==5);
    island::Instance test{"Sedge",p.Stones[0].position,p.Stones[0].base+4.,0.,1.};
    assert(!pilot::HitsStone(test,p.Stones[0],42.7));
    test.base-=4.;
    assert(pilot::HitsStone(test,p.Stones[0],42.7));
    puts("Stone level filter and collision checks passed");
}
