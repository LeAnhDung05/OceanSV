#pragma once
#include "ForestFloor.h"

namespace oceanfab
{
// Follow the strike of the mountains. Test both sides so the exposed rock
// stays below the crest, away from paths and the top of the waterfall.
inline void DressEscarpments(std::vector<island::Tile>& Tiles)
{
    using ocean::V;
    for(auto& Tile:Tiles)
    {
        const auto P=Tile.center;
        if(ocean::terrain(P)<14. || island::forestTrack(P)<10. || creek::bank(P)<12. || creek::falls(P)<23.) continue;
        V Normal{ocean::terrain(P+V{1.,0.})-ocean::terrain(P-V{1.,0.}),
                 ocean::terrain(P+V{0.,1.})-ocean::terrain(P-V{0.,1.})};
        if(Normal.len2()<6.2) continue;
        const V Uphill=Normal.unit(),Along=Uphill.right();
        const double Strike=std::atan2(Along.y,Along.x);
        const bool Ridge=P.y< -270. && P.x>90.;
        const double Bend=std::sin(.287*P.x+.097*P.y);
        for(int I=-1;I<=1;I++)
        {
            const double Fold=std::cos(.186*P.x-.259*P.y+2.78*I);
            // Seat escarpment outcrops deeply inside solid mountain flanks (never overhanging narrow ridges)
            const V At=P+Along*(I*4.35+Bend)+Uphill*(2.35+.75*Fold);
            const double H=ocean::terrain(At);
            if(ocean::terrain(At+Uphill*3.2)-H<3.6 || H-ocean::terrain(At-Uphill*3.)<3.4) continue;
            if(ocean::terrain(At+Along*2.4)<H-3.0 || ocean::terrain(At-Along*2.4)<H-3.0) continue;
            const char* Stone=I==0?(Ridge?"GraniteMass":"Tufa"):Ridge?(Fold<.15?"Fin":"Stack"):(Fold<-.12?"Tufa":"Fin");
            Tile.objects.push_back({Stone,At,H-2.75-.55*std::abs(Fold),Strike+.38*Fold,1.02+.20*Bend+.22*Fold});
        }
    }
}

// Independent patch seeds preserve the save's resource sequence.
inline void DressTide(std::vector<island::Instance>& Out,int X,int Y)
{
    using ocean::V;
    uint32_t State=uint32_t(X)*336790031u+uint32_t(Y)*917257u+53027u;
    const auto Rand=[&](){State=1664525u*State+1013904223u;return (State>>8)/16777216.;};
    for(int N=0;N<9;++N)
    {
        const V At{(X+Rand())*island::patchWidth,(Y+Rand())*island::patchWidth};
        const double H=ocean::terrain(At);
        if(H<-.1 || H>2.1 || creek::bank(At)<2. || island::forestTrack(At)<1.8) continue;
        if(H>1.04)
        {
            const double Hab=island::habitat(At);
            if(N==0 && H>1.26 && Hab>.24)
                Out.push_back({At.y< -270.?"Saltbrush":"Rose1",At,H-.018,6.28*Rand(),.46+.24*Rand()});
            else if(Hab>-.25 && Rand()<.52)
            {
                const double DuneYaw=6.28*Rand();
                const double DuneSize=.54+.52*Rand();
                Out.push_back({H<1.72?"SandGrass":"CoastGrass",At,H-.016,DuneYaw,DuneSize});
                for(int K=0;K<2;++K)
                {
                    const V Off=At+ocean::dir(DuneYaw+K*2.45+Rand()*.8)*(.26+.34*Rand());
                    const double Oh=ocean::terrain(Off);
                    if(Oh<1.02 || Oh>2.25 || creek::bank(Off)<2. || island::forestTrack(Off)<1.8) continue;
                    Out.push_back({K==0?"SaltGrass":"FineGrass",Off,Oh-.015,6.28*Rand(),DuneSize*(.62+.42*Rand())});
                }
            }
            continue;
        }
        const double Watermark=.46+.13*std::sin(.78*At.x+.21*At.y);
        if(std::abs(Watermark-H)>.18 && Rand()<.84) continue;
        const V Tangent=V{ocean::terrain(At+V{0.,.3})-H,H-ocean::terrain(At+V{.3,0.})}.unit();
        const double Size=.24+.47*Rand();
        for(int J=-2;J<=2;++J)
        {
            const V Site=At+Tangent*(.25*J+.16*Rand())+Tangent.right()*(.29*Rand()-.14);
            const double Ground=ocean::terrain(Site);
            const char* Mesh=J==0?(Rand()<.5?"StonyBeach":"TideRock"):(J>0?"TidePlate":"TideCobble");
            Out.push_back({Mesh,Site,Ground-.005,6.28*Rand(),Size*(.51+.82*Rand())});
        }
    }
}
}
