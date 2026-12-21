#include "Scenery.h"
#include "Async/ParallelFor.h"
#include "../Visuals/Flow.h"

namespace scenery
{
namespace
{
const FVector Up(0,0,1);
const FLinearColor Bark=rgb(0x935c37), Timber=rgb(0xb17a4d), Rope=rgb(0xe4bb78), Iron=rgb(0x67757b);
FVector radial(double Angle) { return point(ocean::dir(Angle),0)*.01; }
FLinearColor shade(FLinearColor Paint,double Value)
{
    return FLinearColor(Paint.R*Value,Paint.G*Value,Paint.B*Value,Paint.A);
}
}

void Mesh::vertex(FVector At, FVector Normal, FLinearColor Paint)
{
    P.Add(At);
    N.Add(Normal);
    Colors.Add(Paint);
}

void Mesh::cell(int32 A,int32 B,int32 C,int32 D)
{
    Indices.Add(A); Indices.Add(C); Indices.Add(B);
    Indices.Add(A); Indices.Add(D); Indices.Add(C);
}

void Mesh::quad(FVector A,FVector B,FVector C,FVector D,FLinearColor Paint)
{
    FVector Normal=FVector::CrossProduct(B-A,D-A).GetSafeNormal();
    int32 I=P.Num();
    vertex(A,Normal,Paint);
    vertex(B,Normal,Paint);
    vertex(C,Normal,Paint);
    vertex(D,Normal,Paint);
    cell(I,I+1,I+2,I+3);
}

void Mesh::beam(FVector Start,FVector End,double Base,double Tip,FLinearColor Paint,int Sides)
{
    FVector Axis=(End-Start).GetSafeNormal();
    FVector U,W;
    Axis.FindBestAxisVectors(U,W);
    W=FVector::CrossProduct(Axis,U);
    int32 First=P.Num();
    vertex(Start,-Axis,Paint);
    vertex(End,Axis,Paint);
    for(int I=0;I<Sides;I++)
    {
        double A=I*ocean::tau/Sides;
        FVector R=U*std::cos(A)+W*std::sin(A);
        vertex(Start+R*Base,R,shade(Paint,.94+.06*std::sin(I*3.7)));
        vertex(End+R*Tip,R,Paint);
        int32 J=First+2+I*2,K=First+2+((I+1)%Sides)*2;
        cell(J,K,K+1,J+1);
        Indices.Add(First); Indices.Add(J); Indices.Add(K);
        Indices.Add(First+1); Indices.Add(K+1); Indices.Add(J+1);
    }
}

void Mesh::stone(FVector Center,FVector Extent,FLinearColor Paint)
{
    constexpr int Sides=9;
    int32 First=P.Num();
    for(int J=0;J<5;J++)
    {
        double Elev=(J-2)*.764;
        for(int I=0;I<Sides;I++)
        {
            FVector D=radial(I*ocean::tau/Sides+.12*J)*std::cos(Elev)+Up*std::sin(Elev);
            FVector Offset=D*Extent*(1.+.095*std::sin(I*22.57+J*42.69));
            vertex(Center+Offset,(D/Extent).GetSafeNormal(),shade(Paint,.86+.14*std::cos(4*I+J)));
            if(J>0)
            {
                int32 A=First+(J-1)*Sides+I,B=First+(J-1)*Sides+(I+1)%Sides;
                cell(A,B,B+Sides,A+Sides);
            }
        }
    }
}

void Mesh::upload(UProceduralMeshComponent* To,bool Update,int32 Section) const
{
    if(P.IsEmpty())
    {
        if(To->GetNumSections()>Section) To->ClearMeshSection(Section);
        return;
    }

    if(Update && To->GetNumSections()>Section)
        To->UpdateMeshSection_LinearColor(Section,P,N,UV,Aux,Field,Extra,Colors,Tangents,false);
    else
        To->CreateMeshSection_LinearColor(Section,P,Indices,N,UV,Aux,Field,Extra,Colors,Tangents,false,false);
}

void Mesh::asset(const island::Library& Library,const char* Name,V At,double Base,double Angle,double Scale,bool Sway)
{
    const auto It=Library.parts.find(Name);
    if(It==Library.parts.end()) return;
    const auto& Part=It->second;
    const int32 First=P.Num();
    const double C=std::cos(Angle),S=std::sin(Angle);
    FVector Origin=point(At,Base);
    for(const auto& A:Part.points)
    {
        FVector Pos(A.x*C-A.y*S,A.x*S+A.y*C,A.z);
        FVector Normal(A.nx*C-A.ny*S,A.nx*S+A.ny*C,A.nz);
        vertex(Origin+Pos*Scale,Normal,FLinearColor(A.r,A.g,A.b));
        Field.Add(FVector2D(P.Last().X*.01,P.Last().Y*.01));
        UV.Add(FVector2D(A.u,A.v));
        const auto Weight=Sway?island::windWeight(Name,At,A.z*Scale*.01,A.flex):island::WindWeight{};
        Aux.Add(FVector2D(A.kind,Weight.flutter));
        Extra.Add(FVector2D(Weight.bend,Weight.phase));
        Tangents.Add(FProcMeshTangent(FVector::ZeroVector,false));
    }
    for(size_t I=0;I<Part.indices.size();I+=3)
    {
        int32 A=First+int32(Part.indices[I]);
        int32 B=First+int32(Part.indices[I+1]);
        int32 D=First+int32(Part.indices[I+2]);
        Indices.Add(A); Indices.Add(D); Indices.Add(B);
        FVector2D E=UV[B]-UV[A], F=UV[D]-UV[A];
        double Det=E.X*F.Y-E.Y*F.X;
        if(std::abs(Det)<1.e-9) continue;
        FVector Axis=((P[B]-P[A])*F.Y-(P[D]-P[A])*E.Y)/Det;
        for(int32 J:{A,B,D})
        {
            Tangents[J].TangentX+=Axis;
            Tangents[J].bFlipTangentY=Det<0;
        }
    }
    for(int32 I=First;I<P.Num();I++)
    {
        auto& T=Tangents[I].TangentX;
        T-=N[I]*FVector::DotProduct(T,N[I]);
        if(!T.Normalize())
        {
            FVector Other;
            N[I].FindBestAxisVectors(T,Other);
        }
    }
}

LandGrid::LandGrid(const ocean::Island& Land):Island(Land)
{
    int Count=FMath::CeilToInt(Island.radius*1.62);
    // Carry the ravine grid through the estuary and across the landing
    // beach so the waterline never meets a metre-wide step at the mouth.
    const bool Primary=(&Island==&ocean::islands[0]);
    auto Samples=[&](double Center,double Lo,double Hi,int StartOverride,int EndOverride)
    {
        TArray<double> Values;
        for(int I=StartOverride;I<=EndOverride;I++)
        {
            double Value=Center+I;
            Values.Add(Value);
            if(Primary && Value>=Lo && Value<Hi)
            {
                Values.Add(Value+1./3.);
                Values.Add(Value+2./3.);
            }
        }
        return Values;
    };
    East=Samples(Island.center.y,-104,-51, Primary?-340:-Count, Primary?305:Count);
    North=Samples(Island.center.x,-139,-8, Primary?int(ocean::southernLimit-Island.center.x):-Count, Count);
}

void Mesh::land(const LandGrid& Grid,int32 FirstX,int32 FirstY)
{
    const auto& Island=Grid.Island;
    const int Row=FMath::Min(LandGrid::Cells+1,Grid.North.Num()-FirstX);
    const int Rows=FMath::Min(LandGrid::Cells+1,Grid.East.Num()-FirstY);
    const int Count=Rows*Row;
    P.Reserve(Count); N.Reserve(Count); Colors.Reserve(Count);
    UV.Reserve(Count); Aux.Reserve(Count); Extra.Reserve(Count); Field.Reserve(Count);
    Tangents.Reserve(Count); Indices.Reserve(6*(Row-1)*(Rows-1));
    for(int Y=0;Y<Rows;Y++)
        for(int X=0;X<Row;X++)
        {
            V At{Grid.North[FirstX+X],Grid.East[FirstY+Y]};
            double H=ocean::terrain(At);
            double DX=ocean::terrain(At+V{.5,0})-ocean::terrain(At-V{.5,0});
            double DY=ocean::terrain(At+V{0,.5})-ocean::terrain(At-V{0,.5});
            FVector Normal=FVector(-DX,-DY,1).GetSafeNormal();
            int32 I=P.Num();
            double Margin=creek::bank(At);
            float Damp=float(1.-creek::ease(-.32,1.65,Margin));
            float Gravel=float(1.-creek::ease(.5,2.25,Margin));
            float Bed=Margin<0?float(creek::ease(0.,.24,creek::level(-At.x)-H)):0.f;
            vertex(point(At,H),Normal,FLinearColor(Damp,Gravel,Bed));
            // Warp the high-resolution scans over long distances to avoid
            // visible repetition without moving the vegetation or shoreline.
            UV.Add(FVector2D(At.x/2.4,At.y/2.4));
            Aux.Add(FVector2D(H,Normal.Z));
            Extra.Add(FVector2D(Island.center.x==ocean::islands[1].center.x?1.:0.,
                                Island.center.x==ocean::islands[2].center.x?1.:0.));
            // Rotate the rock scan into the vertical plane in the south.
            // This avoids smearing a horizontal scan along a steep wall.
            const double Relief=creek::ease(265.,325.,-At.x);
            Field.Add(FVector2D(At.x/5.4+H*(.053+Relief*.078)+.15*std::sin(At.y*.34+H*.41),
                                At.y/5.4+H*(.12+Relief*.138)+.12*std::cos(At.x*.36-H*.28)));
            Tangents.Add(FProcMeshTangent(FVector(1,0,DX).GetSafeNormal(),false));
            if(X>0 && Y>0) cell(I-Row-1,I-Row,I,I-1);
        }
}

void Mesh::watercourse(const ocean::Game& Game)
{
    for(const auto& Patch:creek::buildFlow(creek::submergedRocks(Game)))
    {
        const int32 First=P.Num();
        for(const auto& Sample:Patch.points)
        {
            int32 I=P.Num(),J=I-First;
            FVector Normal(Sample.nx,Sample.ny,Sample.nz);
            vertex(point(Sample.pos,Sample.z),Normal,FLinearColor::White);
            UV.Add(FVector2D(Sample.u,Sample.v));
            Aux.Add(FVector2D(Sample.kind,Sample.weight));
            Field.Add(FVector2D(Sample.depth,Sample.travel));
            Extra.Add(FVector2D(Sample.pos.x,Sample.pos.y));
            FVector Across=FVector::RightVector-Normal*Normal.Y;
            if(!Across.Normalize()) Across=FVector::ForwardVector;
            Tangents.Add(FProcMeshTangent(Across,false));
            if(J>=Patch.cols && J%Patch.cols) cell(I-Patch.cols-1,I-Patch.cols,I,I-1);
        }
    }
}

void SeaMesh::waves(V Center,double Time)
{
    constexpr int Half=island::seaHalf, Row=2*Half+1, Total=Row*Row;
    Center.x=std::round(Center.x/island::cellMetres)*island::cellMetres;
    Center.y=std::round(Center.y/island::cellMetres)*island::cellMetres;
    const bool First=Bed.IsEmpty();
    const bool Moved=First || Center.x!=Anchor.x || Center.y!=Anchor.y;
    Anchor=Center;
    if(First)
    {
        P.SetNum(Total); N.SetNum(Total); Colors.SetNum(Total); Bed.SetNum(Total);
        UV.SetNum(Total); Extra.SetNum(Total); Tangents.SetNum(Total);
        Aux.SetNum(Total); Field.SetNum(Total);
        Indices.Reserve(6*(Row-1)*(Row-1));
        for(int Y=1;Y<Row;++Y) for(int X=1;X<Row;++X)
        {
            const int I=Y*Row+X;
            cell(I-Row-1,I-Row,I,I-1);
        }
    }
    const auto Sky=ocean::climate(Time);
    // Workers only write into disjoint preallocated rows. Upload follows the join.
    auto UpdateRow=[this,Center,Time,Sky,Moved,First](int Y)
    {
        for(int X=0;X<Row;++X)
        {
            const int I=Y*Row+X;
            if(First)
            {
                const double R=V{island::seaGrid(X-Half),island::seaGrid(Y-Half)}.len();
                Colors[I]=FLinearColor(float(creek::ease(14.,40.,R)),1,1);
                N[I]=FVector::UpVector; Field[I]=FVector2D::ZeroVector;
                Tangents[I]=FProcMeshTangent(FVector::ForwardVector,false);
                Aux[I]=FVector2D(15.,0.);
            }
            const double Fade=1.-Colors[I].R;
            if(Moved)
            {
                V At=Center+V{island::seaGrid(X-Half),island::seaGrid(Y-Half)};
                P[I]=point(At,0);
                // Exactly representable tile and local offset survive half precision UVs.
                Extra[I]=FVector2D(16.*std::round(At.x/16.),16.*std::round(At.y/16.));
                UV[I]=FVector2D(At.x,At.y)-Extra[I];
                if(Fade>0.)
                {
                    Bed[I]=ocean::terrain(At);
                    // A previously exposed sample can move beneath the island.
                    // Clear the displaced state just once on entering dry land.
                    if(Bed[I]>2.)
                    {
                        N[I]=FVector::UpVector;
                        Field[I]=FVector2D::ZeroVector;
                        Tangents[I]=FProcMeshTangent(FVector::ForwardVector,false);
                        Aux[I]=FVector2D(15.-(Bed[I]+15.)*Fade,0.);
                    }
                }
            }
            // Offshore geometry is flat and its normal is entirely shader-derived.
            if(Fade==0. || Bed[I]>2.) continue;
            const V At{P[I].X*.01,P[I].Y*.01};
            const auto W=island::waterOverBed(At,Time,Sky,Bed[I]);
            const double Dx=W.dx*Fade, Dy=W.dy*Fade;
            P[I].Z=100.*W.height*Fade;
            N[I]=FVector(-Dx,-Dy,1.).GetSafeNormal();
            Field[I]=FVector2D(Dx,Dy);
            Aux[I]=FVector2D(15.+(W.depth-15.)*Fade,W.foam*Fade);
            Tangents[I]=FProcMeshTangent(FVector(1,0,Dx).GetSafeNormal(),false);
        }
    };
    ParallelFor(TEXT("OceanSurface"),Row,8,UpdateRow);
}

void Mesh::resource(const ocean::Source& S)
{
    FVector Base=point(S.home,ocean::terrain(S.home));
    FVector F=radial(S.phase), Side=FVector::CrossProduct(Up,F);
    switch(S.kind)
    {
        case ocean::Kind::Palm: break; // Rendered by vegetation tiles.
        case ocean::Kind::Log:
            beam(Base-F*61+Up*10,Base+F*61+Up*10,10,8,Bark);
            beam(Base+Up*12,Base+F*22+Side*31+Up*24,6,3,Timber);
            break;
        case ocean::Kind::Rock:
            stone(Base+Up*7,FVector(26,19,19),Iron);
            stone(Base+F*28,FVector(14,13,11),rgb(0x97a6ad));
            break;
        case ocean::Kind::Frond:
            beam(Base-F*58+Up*6,Base+F*58+Up*6,2,1,Timber);
            for(int I=-4;I<=4;I++)
            {
                FVector A=Base+F*(I*11)+Up*7;
                FVector W=Side*(29-std::abs(I)*3);
                quad(A-F*9,A+F*12+W,A+F*9,A+F*12-W,rgb(0x69962a));
            }
            break;
        case ocean::Kind::Fruit:
            stone(Base+Up*16,FVector(17,16,19),rgb(0x92a329));
            beam(Base+Up*30,Base+Up*38,5,2,Bark);
            break;
        default: break;
    }
}

void Mesh::animal(const ocean::Source& S,double Time)
{
    V At=S.location(Time);
    FVector Base=point(At,S.height(Time));
    if(S.kind==ocean::Kind::Fish)
    {
        FVector F=radial(Time*.54+S.phase+1.57);
        FVector Side=FVector::CrossProduct(Up,F);
        beam(Base-F*17,Base,3,10,rgb(0xf4ad39));
        beam(Base,Base+F*19,10,3,rgb(0x64cdd3));
        FVector Tail=Base-F*31+Side*(7*std::sin(Time*11));
        quad(Base-F*14+Up*2,Tail+Up*11,Tail-Up*11,Base-F*14-Up*2,rgb(0xff9c20));
    }
    else
    {
        FLinearColor Red=rgb(0xd94721);
        stone(Base+Up*9,FVector(16,21,8),Red);
        for(int Sgn:{-1,1})
            for(int I=-1;I<=1;I++)
                beam(Base+Up*10,Base+FVector(I*18,Sgn*32,2),4,2,Red,4);
    }
}

void Mesh::building(const ocean::Structure& B,double Time)
{
    FVector X=radial(B.yaw),Y=FVector::CrossProduct(Up,X);
    FVector Base=point(B.pos,ocean::terrain(B.pos));
    if(B.kind==ocean::Raft)
    {
        Base=point(B.pos,ocean::sea(B.pos,Time));
        V Heading=ocean::dir(B.yaw);
        X.Z=(ocean::sea(B.pos+Heading,Time)-ocean::sea(B.pos-Heading,Time))*.5;
        Y.Z=(ocean::sea(B.pos+Heading.right(),Time)-ocean::sea(B.pos-Heading.right(),Time))*.5;
        for(int I=-4;I<=4;I++)
        {
            FVector Log=Base+Y*(I*25)+Up*11;
            beam(Log-X*195,Log+X*201,13,12,I%2?Timber:Bark,10);
        }
        for(int I:{-1,1})
        {
            FVector Cross=Base+X*(I*131)+Up*26;
            beam(Cross-Y*115,Cross+Y*115,6,6,Bark);
            for(int J=-4;J<=4;J+=2) beam(Cross+Y*(J*25)-X*6,Cross+Y*(J*25)+X*6,8,8,Rope);
        }
        // Twin forward posts and a pennant keep the bow visible while steering.
        FVector Bow=Base+X*153+Y*91;
        beam(Bow,Bow+Up*148,5,3,Timber);
        quad(Bow+Up*145,Bow+Up*108,Bow+Up*123-X*63,Bow+Up*127-X*63,rgb(0xf46223));
        beam(Base+X*153-Y*91,Base+X*153-Y*91+Up*66,5,4,Bark);
    }
    else if(B.kind==ocean::Fire)
    {
        for(int I=0;I<9;I++) stone(Base+radial(I*ocean::tau/9)*51,FVector(18,17,14),Iron);
        for(int I=0;I<6;I++) beam(Base+radial(I*1.047)*37,Base+Up*51,9,5,Bark);
    }
    else if(B.kind==ocean::Hut)
    {
        for(int I=-1;I<=1;I+=2)
            for(int J=-1;J<=1;J+=2)
            {
                FVector Foot=Base+X*(164*I)+Y*(164*J);
                beam(Foot-Up*72,Foot+Up*259,13,11,Bark);
            }
        for(int I=-8;I<=8;I++)
        {
            FVector Board=Base+Y*(I*20)+Up*18;
            beam(Board-X*173,Board+X*173,14,14,I%2?Timber:Bark,8);
        }
        for(int I=0;I<11;I++)
        {
            FVector A=Base+Up*(37+I*21);
            beam(A+X*164-Y*164,A+X*164+Y*164,11,11,Timber);
            for(int J:{-1,1})
            {
                FVector Side=A+Y*(J*164);
                if(I<5 || I>8) beam(Side-X*164,Side+X*164,11,11,Timber);
                else for(int K:{-1,1})
                    beam(Side+X*(K*73),Side+X*(K*164),11,11,Timber);
                beam(A-X*164+Y*(J*78),A-X*164+Y*(J*164),11,11,Timber);
            }
        }
        FVector Ridge=Base+Up*351;
        for(int J:{-1,1})
        {
            FVector Eave=Base+Up*237+Y*(J*206);
            quad(Ridge-X*205,Ridge+X*205,Eave+X*205,Eave-X*205,rgb(0x917032));
            for(int I=-16;I<=16;I++)
                beam(Ridge+X*(I*12),Eave+X*(I*12),9,7,I%3?rgb(0xb69049):Rope,5);
        }
        beam(Ridge-X*213,Ridge+X*213,11,11,Bark);
    }
}

}
