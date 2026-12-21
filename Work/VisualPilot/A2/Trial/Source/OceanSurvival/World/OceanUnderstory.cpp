#include "OceanUnderstory.h"
#include "OceanSurvival/Core/Flora.h"
#include "OceanSurvival/Core/Stream.h"
#include "PCGComponent.h"
#include "PCGContext.h"
#include "PCGElement.h"
#include "Data/PCGPointData.h"
#include "Data/PCGSpatialData.h"
#include "Elements/PCGProjectionParams.h"
#include "Engine/StaticMesh.h"
#include "Metadata/PCGMetadata.h"

namespace oceanunderstory
{
constexpr double ForestLine=242.;
constexpr double GrassTrailClear=140.35;
constexpr double ShrubTrailClear=180.;
constexpr double DebrisTrailClear=135.;
constexpr double WindfallTrailClear=205.;

const FName Plantable(TEXT("Plantable"));
const FName RocksPin(TEXT("Rocks"));
const FName BambooCentersPin(TEXT("BambooCenters"));
const FName RockCoresPin(TEXT("RockCores"));
const FName TrailCenterPin(TEXT("TrailCenter"));
const FName ExistingPin(TEXT("ExistingBlockers"));
const FName StreamBedPin(TEXT("StreamBed"));
const FName PickupsPin(TEXT("PickupClearance"));
const FName WindfallsPin(TEXT("ExistingWindfalls"));
const FName CanopyPin(TEXT("Canopy"));
const FName TreeFernsPin(TEXT("TreeFerns"));
const FName BambooPin(TEXT("Bamboo"));
const FName GroundPin(TEXT("Ground"));

const FName OutT3(TEXT("Understory"));
const FName OutT3Interactive(TEXT("UnderstoryInteractive"));
const FName OutT3Accent(TEXT("UnderstoryAccent"));
const FName OutT4(TEXT("Grass"));
const FName OutT5(TEXT("Debris"));
const FName OutT5Solid(TEXT("DebrisSolid"));
const FName OutT5Litter(TEXT("DebrisLitter"));
const FName OutT5Windfall(TEXT("DebrisWindfall"));

struct FSample
{
    FTransform Transform;
    int32 Seed=0;
    float Density=1.f;
    FBox Bounds;
    FVector Pos() const { return Transform.GetLocation(); }
};

TArray<FSample> Read(FPCGContext* C,FName Pin)
{
    TArray<FSample> Points;
    for (const auto& Item : C->InputData.GetInputsByPin(Pin))
    {
        const auto* D=Cast<UPCGBasePointData>(Item.Data.Get());
        if (!D) continue;
        const auto X=D->GetConstTransformValueRange();
        const auto Seeds=D->GetConstSeedValueRange();
        const auto Dens=D->GetConstDensityValueRange();
        const auto Min=D->GetConstBoundsMinValueRange();
        const auto Max=D->GetConstBoundsMaxValueRange();
        Points.Reserve(Points.Num()+D->GetNumPoints());
        for (int32 I=0; I<D->GetNumPoints(); ++I)
            Points.Add({X[I],Seeds[I],Dens[I],FBox(Min[I],Max[I])});
    }
    return Points;
}

struct FLayer
{
    UPCGPointData* Data=nullptr;
    FPCGMetadataAttribute<FSoftObjectPath>* MeshAttr=nullptr;
    FPCGMetadataAttribute<bool>* InteractiveAttr=nullptr;
    FLayer(FPCGContext* C,FName Pin,bool WithMesh=false,bool WithInteractive=false)
    {
        Data=FPCGContext::NewObject_AnyThread<UPCGPointData>(C);
        if (WithMesh)
            MeshAttr=Data->MutableMetadata()->CreateAttribute<FSoftObjectPath>(TEXT("UnderstoryMesh"),{},false,false);
        if (WithInteractive)
            InteractiveAttr=Data->MutableMetadata()->CreateAttribute<bool>(TEXT("Interactive"),false,false,false);
        auto& Result=C->OutputData.TaggedData.AddDefaulted_GetRef();
        Result.Data=Data;
        Result.Pin=Pin;
    }
    void Add(const FTransform& T,int32 Seed,UStaticMesh* Mesh=nullptr,float Density=1.f,bool Interactive=false)
    {
        auto& P=Data->GetMutablePoints().Emplace_GetRef(T,Density,Seed);
        P.BoundsMin=FVector(-10.);
        P.BoundsMax=FVector(10.);
        P.Steepness=1.f;
        if (Mesh || InteractiveAttr)
        {
            P.MetadataEntry=Data->MutableMetadata()->AddEntry();
            if (Mesh && MeshAttr)
            {
                MeshAttr->SetValue(P.MetadataEntry,FSoftObjectPath(Mesh));
                P.BoundsMin=Mesh->GetBoundingBox().Min;
                P.BoundsMax=Mesh->GetBoundingBox().Max;
            }
            if (InteractiveAttr)
                InteractiveAttr->SetValue(P.MetadataEntry,Interactive);
        }
    }
};

double MinDist2D(const TArray<FSample>& List,const FVector& P)
{
    double Best2=DBL_MAX;
    for (const auto& Item : List)
        Best2=FMath::Min(Best2,FVector::DistSquared2D(P,Item.Pos()));
    return Best2<DBL_MAX ? FMath::Sqrt(Best2) : 1.e6;
}

bool NearAny2D(const TArray<FVector>& List,const FVector& P,double Radius)
{
    const double R2=Radius*Radius;
    for (const FVector& Q : List)
        if (FVector::DistSquared2D(P,Q)<R2) return true;
    return false;
}

bool NearAnySample2D(const TArray<FSample>& List,const FVector& P,double ExtraRadius)
{
    for (const auto& Item : List)
    {
        const double R=FMath::Max(Item.Bounds.Max.X,0.)+ExtraRadius;
        if (FVector::DistSquared2D(P,Item.Pos())<=R*R) return true;
    }
    return false;
}

bool NearPointList2D(const TArray<FSample>& List,const FVector& P,double Radius)
{
    const double R2=Radius*Radius;
    for (const auto& Item : List)
        if (FVector::DistSquared2D(P,Item.Pos())<R2) return true;
    return false;
}

// Compute signed/unsigned 2D distance from P to the nearest oriented true rock core.
// Returns <= 0 if P lies inside the rock core (expanded by Margin).
double RockCoreDistance2D(const FVector& P,const TArray<FSample>& RockCores,double Margin=0.)
{
    double Best=DBL_MAX;
    for (const auto& R : RockCores)
    {
        const FVector Q=R.Transform.GetRotation().UnrotateVector(P-R.Pos());
        const double MinX=R.Bounds.Min.X-Margin, MaxX=R.Bounds.Max.X+Margin;
        const double MinY=R.Bounds.Min.Y-Margin, MaxY=R.Bounds.Max.Y+Margin;
        const double Dx=FMath::Max3(MinX-Q.X,0.,Q.X-MaxX);
        const double Dy=FMath::Max3(MinY-Q.Y,0.,Q.Y-MaxY);
        if (Dx==0. && Dy==0.) return 0.;
        Best=FMath::Min(Best,FMath::Sqrt(Dx*Dx+Dy*Dy));
    }
    return Best;
}

bool InPickupClearance(const FVector& P,const TArray<FSample>& Pickups,double ExtraRadius,double& OutMargin)
{
    OutMargin=1.e6;
    for (const auto& Item : Pickups)
    {
        const double D=FVector::Dist2D(P,Item.Pos());
        const double R=FMath::Max(Item.Bounds.Max.X,90.)+ExtraRadius;
        OutMargin=FMath::Min(OutMargin,D-R);
        if (D<R) return true;
    }
    return false;
}

bool ProjectGround(const UPCGSpatialData* Surface,const FVector& XY,FVector& OutPos,FVector& OutNormal)
{
    FPCGPoint Hit;
    if (!Surface->ProjectPoint(FTransform(FVector(XY.X,XY.Y,0.)),FBox(FVector(-1.),FVector(1.)),
            FPCGProjectionParams(),Hit,nullptr))
        return false;
    OutPos=Hit.Transform.GetLocation();
    OutNormal=Hit.Transform.GetUnitAxis(EAxis::Z).GetSafeNormal();
    return true;
}

double MoistureScore(const FVector& P)
{
    const double X=P.X*.01, Y=P.Y*.01;
    const double Bank=creek::bank({X,Y});
    const double Falls=creek::falls({X,Y});
    const double Damp=.5+.28*FMath::Sin(.29*X+.44*Y)+.22*FMath::Cos(.67*X-.35*Y);
    const double BankTerm=1.-creek::ease(0.2,6.0,Bank);
    const double FallsTerm=1.-creek::ease(6.0,26.0,Falls);
    return FMath::Clamp(.35*Damp+.50*BankTerm+.45*FallsTerm,0.,1.);
}

double ClumpField(const FVector& P)
{
    const double X=P.X*.01, Y=P.Y*.01;
    const double A=.5+.24*FMath::Sin(X*1.35+Y*.68)+.18*FMath::Cos(Y*1.92-.43*X)
        +.12*FMath::Sin(X*3.4-Y*2.1);
    const double B=.5+.5*FMath::Clamp(island::habitat({X,Y}),-1.,1.);
    return FMath::Clamp(.65*A+.35*B,0.,1.);
}

// Build a quaternion whose local +Z aligns with Normal and local +X aligns with Heading.
FQuat AlignToNormal(const FVector& Normal,double YawRadians)
{
    const FVector Up=Normal.GetSafeNormal();
    FVector Forward(FMath::Cos(YawRadians),FMath::Sin(YawRadians),0.);
    Forward=(Forward-Up*FVector::DotProduct(Forward,Up)).GetSafeNormal();
    if (Forward.IsNearlyZero())
    {
        FVector Right;
        Up.FindBestAxisVectors(Forward,Right);
    }
    const FVector Right=FVector::CrossProduct(Up,Forward).GetSafeNormal();
    Forward=FVector::CrossProduct(Right,Up).GetSafeNormal();
    return FRotationMatrix::MakeFromXZ(Forward,Up).ToQuat();
}

void EmitRing(FPCGContext* C,const double* Radii,int32 Count,int32 BaseSeed)
{
    FLayer Out(C,PCGPinConstants::DefaultOutputLabel);
    const double Golden=2.399963229728653;
    for (int32 I=0; I<Count; ++I)
    {
        const double Angle=I*Golden+(I%2)*.19;
        const double R=Radii[I];
        const FVector Offset(R*FMath::Cos(Angle),R*FMath::Sin(Angle),0.);
        Out.Add(FTransform(Offset),BaseSeed+I*97);
    }
}

void EmitMoistAnchors(FPCGContext* C)
{
    const auto Sites=Read(C,Plantable);
    const auto RockCores=Read(C,RockCoresPin);
    const auto Trail=Read(C,TrailCenterPin);
    FLayer Out(C,PCGPinConstants::DefaultOutputLabel);
    for (const auto& S : Sites)
    {
        const FVector P=S.Pos();
        if (P.Z<ForestLine) continue;
        const double BankCm=100.*creek::bank({P.X*.01,P.Y*.01});
        if (BankCm<=25.) continue;
        const double FallsCm=100.*creek::falls({P.X*.01,P.Y*.01});
        const double TrailCm=MinDist2D(Trail,P);
        if (TrailCm<ShrubTrailClear+6.) continue;
        const double RockDist=RockCoreDistance2D(P,RockCores,8.);
        if (RockDist<=0.) continue;
        const bool Priority=(BankCm<520.) || (FallsCm<2400.) || (TrailCm<460.) || (RockDist<80.);
        if (!Priority) continue;
        Out.Add(S.Transform,S.Seed);
    }
}

void EmitTrailEdges(FPCGContext* C)
{
    const auto Trail=Read(C,TrailCenterPin);
    FLayer Out(C,PCGPinConstants::DefaultOutputLabel);
    TArray<FVector> Emitted;
    for (const auto& S : Trail)
    {
        const FVector P=S.Pos();
        if (NearAny2D(Emitted,P,200.)) continue;
        Emitted.Add(P);
        Out.Add(FTransform(P),S.Seed);
    }
}

void RunFilterT3(FPCGContext* C,const UOceanUnderstorySettings* S)
{
    auto Candidates=Read(C,PCGPinConstants::DefaultInputLabel);
    const auto Rocks=Read(C,RocksPin);
    const auto BambooCenters=Read(C,BambooCentersPin);
    const auto RockCores=Read(C,RockCoresPin);
    const auto Trail=Read(C,TrailCenterPin);
    const auto Blockers=Read(C,ExistingPin);
    const auto Pickups=Read(C,PickupsPin);
    const auto Canopy=Read(C,CanopyPin);
    const auto TreeFerns=Read(C,TreeFernsPin);
    const auto Bamboo=Read(C,BambooPin);
    const auto Surfaces=C->InputData.GetInputsByPin(GroundPin);
    const auto* Component=Cast<UPCGComponent>(C->ExecutionSource.GetObject());
    if (!Component || S->Models.Num()!=6 || Surfaces.Num()!=1 || RockCores.IsEmpty() || Trail.IsEmpty()) return;
    const auto* Surface=Cast<UPCGSpatialData>(Surfaces[0].Data.Get());
    if (!Surface) return;
    const FBox Tile=Component->GetGridBounds();

    // Models: 0=Fern, 1=RavineFern, 2=Taro, 3=GingerSpray, 4=Banana, 5=Heliconia
    for (const auto& M : S->Models) if (!M) return;

    struct FScored
    {
        FSample Sample;
        int32 Tier=3;
        double RockDist=1.e6;
        double BambooDist=1.e6;
        double TrailDist=1.e6;
        double BankCm=1.e6;
        double FallsCm=1.e6;
        FVector GroundPos=FVector::ZeroVector;
        FVector GroundNormal=FVector::UpVector;
    };
    TArray<FScored> Pool;
    Pool.Reserve(Candidates.Num());
    for (const auto& Cand : Candidates)
    {
        const FVector P=Cand.Pos();
        if (P.X<Tile.Min.X+15. || P.X>Tile.Max.X-15. || P.Y<Tile.Min.Y+15. || P.Y>Tile.Max.Y-15.) continue;
        FVector GroundPos,GroundNormal;
        if (!ProjectGround(Surface,P,GroundPos,GroundNormal)) continue;
        if (GroundPos.Z<ForestLine || GroundNormal.Z<=.72) continue;
        const double BankCm=100.*creek::bank({P.X*.01,P.Y*.01});
        if (BankCm<=25.) continue;
        const double TrailDist=MinDist2D(Trail,P);
        if (TrailDist<ShrubTrailClear+6.) continue;
        const double RockDist=RockCoreDistance2D(P,RockCores,8.);
        if (RockDist<=0.) continue;
        if (NearAnySample2D(Blockers,P,12.)) continue;
        if (NearPointList2D(Canopy,P,100.) || NearPointList2D(TreeFerns,P,62.) || NearPointList2D(Bamboo,P,38.)) continue;
        double PickupMargin=0.;
        if (InPickupClearance(P,Pickups,25.,PickupMargin)) continue;
        const double FallsCm=100.*creek::falls({P.X*.01,P.Y*.01});
        const double BambooDist=MinDist2D(BambooCenters,P);
        const double NewRockDist=MinDist2D(Rocks,P);
        int32 Tier=3;
        if (RockDist<=90. || NewRockDist<=325.) Tier=0;
        else if (BankCm<420. || FallsCm<2400.) Tier=1;
        else if (BambooDist<=325. || TrailDist<460.) Tier=2;
        Pool.Add({Cand,Tier,RockDist,BambooDist,TrailDist,BankCm,FallsCm,GroundPos,GroundNormal});
    }

    Pool.Sort([](const FScored& A,const FScored& B)
    {
        if (A.Tier!=B.Tier) return A.Tier<B.Tier;
        if (A.Sample.Seed!=B.Sample.Seed) return A.Sample.Seed<B.Sample.Seed;
        if (A.Sample.Pos().X!=B.Sample.Pos().X) return A.Sample.Pos().X<B.Sample.Pos().X;
        return A.Sample.Pos().Y<B.Sample.Pos().Y;
    });

    FLayer OutAll(C,OutT3,true,true);
    FLayer OutInter(C,OutT3Interactive,true,true);
    FLayer OutAcc(C,OutT3Accent,true,true);

    TArray<FVector> PlacedAll, PlacedLarge, PlacedAccent;
    int32 AccentCount=0, BananaCount=0, HeliconiaCount=0;

    for (const auto& Entry : Pool)
    {
        const FVector P=Entry.GroundPos;
        const bool HuggingRock=Entry.RockDist<=90.;
        const bool WetBank=Entry.BankCm<420. || Entry.FallsCm<2400.;
        const bool NearBamboo=Entry.BambooDist<=330.;
        const bool NearTrail=Entry.TrailDist<460.;

        const double MinGap=HuggingRock ? 132. : (WetBank ? 130. : (NearBamboo ? 148. : 178.));
        if (NearAny2D(PlacedAll,P,MinGap)) continue;

        // Verify local ground support on slopes so stem roots never float.
        double MinCollarZ=P.Z;
        bool ValidCollar=true;
        for (const FVector2D Off : {FVector2D(14,0),FVector2D(-14,0),FVector2D(0,14),FVector2D(0,-14)})
        {
            FVector GP,GN;
            if (!ProjectGround(Surface,P+FVector(Off.X,Off.Y,0.),GP,GN)) { ValidCollar=false; break; }
            MinCollarZ=FMath::Min(MinCollarZ,GP.Z);
        }
        if (!ValidCollar || P.Z-MinCollarZ>10.5) continue;

        FRandomStream Rng(Entry.Sample.Seed^0x31a7c5);
        const double Moist=MoistureScore(P);
        const double Habitat=island::habitat({P.X*.01,P.Y*.01});

        // Ecological density gating: prioritize wet banks, waterfall foot, rock collars, bamboo skirts, forest edge.
        double KeepProb=.30+.28*Moist;
        if (Entry.Tier==0 && Entry.RockDist<=90.) KeepProb=.72;
        else if (WetBank) KeepProb=.78;
        else if (NearBamboo) KeepProb=.68;
        else if (NearTrail) KeepProb=.52;
        if (Rng.FRand()>KeepProb) continue;

        double PickupMargin=0.;
        InPickupClearance(P,Pickups,0.,PickupMargin);

        // Select species: interactive low foliage vs sparse wide-clearance accents.
        int32 Species=0;
        bool IsAccent=false;
        const bool WideForAccent=AccentCount<14 && Entry.TrailDist>=340. && Entry.RockDist>=105.
            && Entry.BankCm>=65. && Entry.GroundNormal.Z>=.80 && PickupMargin>=90.
            && !NearAny2D(PlacedAccent,P,460.) && !NearAny2D(PlacedLarge,P,200.);

        const double R=Rng.FRand();
        if (WideForAccent && (WetBank || Moist>.45 || Habitat>.02) && R<.22)
        {
            IsAccent=true;
            if (WetBank || Entry.FallsCm<2500.)
                Species=(HeliconiaCount<=BananaCount+2 || Rng.FRand()<.70) ? 5 : 4;
            else
                Species=(BananaCount<5 || Rng.FRand()<.65) ? 4 : 5;
        }
        else if (HuggingRock)
        {
            if (WetBank && R<.28 && Entry.TrailDist>=245. && PickupMargin>=65. && !NearAny2D(PlacedLarge,P,165.)) Species=2; // Taro by wet rocks
            else if (R<.56) Species=1; // RavineFern hugging rock base
            else if (R<.88) Species=0; // Fern hugging rock base
            else if (Entry.TrailDist>=235. && PickupMargin>=60.) Species=3; // GingerSpray
            else Species=0;
        }
        else if (WetBank)
        {
            if (R<.30) Species=1; // RavineFern
            else if (R<.60 && Entry.TrailDist>=240. && PickupMargin>=60. && !NearAny2D(PlacedLarge,P,155.)) Species=2; // Taro
            else if (R<.82 && Entry.TrailDist>=230. && PickupMargin>=55.) Species=3; // GingerSpray
            else Species=0; // Fern
        }
        else if (NearBamboo || NearTrail)
        {
            if (R<.36) Species=0; // Fern
            else if (R<.56) Species=1; // RavineFern
            else if (R<.82 && Entry.TrailDist>=230. && PickupMargin>=55.) Species=3; // GingerSpray
            else if (Entry.TrailDist>=250. && PickupMargin>=65. && !NearAny2D(PlacedLarge,P,165.)) Species=2; // Taro
            else Species=0;
        }
        else
        {
            if (R<.38) Species=0;
            else if (R<.62) Species=1;
            else if (R<.85 && Entry.TrailDist>=240. && PickupMargin>=60.) Species=3;
            else if (Entry.TrailDist>=260. && PickupMargin>=70. && !NearAny2D(PlacedLarge,P,175.)) Species=2;
            else Species=0;
        }

        UStaticMesh* Mesh=S->Models[Species];
        double Scale=1.;
        switch (Species)
        {
            case 0: Scale=Rng.FRandRange(HuggingRock?.58f:.68f,HuggingRock?.92f:1.06f); break; // Fern
            case 1: Scale=Rng.FRandRange(.74f,1.14f); break; // RavineFern
            case 2: Scale=Rng.FRandRange(NearTrail?.56f:.66f,NearTrail?.82f:.98f); break; // Taro
            case 3: Scale=Rng.FRandRange(.68f,1.02f); break; // GingerSpray
            case 4: Scale=Rng.FRandRange(.68f,.92f); break; // Banana
            case 5: Scale=Rng.FRandRange(.70f,.98f); break; // Heliconia
        }

        // Slight bury ensures base vertices stay seated below ground even on slopes.
        const double Sink=FMath::Clamp(FMath::Max(2.2,P.Z-MinCollarZ+1.2),2.2,7.0);
        const FVector FinalPos(P.X,P.Y,P.Z-Sink);
        const double Yaw=Entry.Sample.Transform.Rotator().Yaw;
        const double Pitch=Rng.FRandRange(-4.f,4.f);
        const double Roll=Rng.FRandRange(-4.f,4.f);
        const FTransform FinalT(FRotator(Pitch,Yaw,Roll).Quaternion(),FinalPos,FVector(Scale));

        PlacedAll.Add(FinalPos);
        if (Species>=2) PlacedLarge.Add(FinalPos);
        if (IsAccent)
        {
            PlacedAccent.Add(FinalPos);
            ++AccentCount;
            if (Species==4) ++BananaCount; else ++HeliconiaCount;
        }

        const bool Interactive=!IsAccent;
        OutAll.Add(FinalT,Entry.Sample.Seed,Mesh,1.f,Interactive);
        if (Interactive) OutInter.Add(FinalT,Entry.Sample.Seed,Mesh,1.f,true);
        else OutAcc.Add(FinalT,Entry.Sample.Seed,Mesh,1.f,false);
    }
}

void RunFilterT4(FPCGContext* C,const UOceanUnderstorySettings* S)
{
    auto Candidates=Read(C,PCGPinConstants::DefaultInputLabel);
    const auto RockCores=Read(C,RockCoresPin);
    const auto Trail=Read(C,TrailCenterPin);
    const auto Blockers=Read(C,ExistingPin);
    const auto Pickups=Read(C,PickupsPin);
    const auto Canopy=Read(C,CanopyPin);
    const auto TreeFerns=Read(C,TreeFernsPin);
    const auto Bamboo=Read(C,BambooPin);
    const auto BambooCenters=Read(C,BambooCentersPin);
    const auto Surfaces=C->InputData.GetInputsByPin(GroundPin);
    const auto* Component=Cast<UPCGComponent>(C->ExecutionSource.GetObject());
    if (!Component || S->Models.Num()!=4 || Surfaces.Num()!=1 || RockCores.IsEmpty() || Trail.IsEmpty()) return;
    const auto* Surface=Cast<UPCGSpatialData>(Surfaces[0].Data.Get());
    if (!Surface) return;
    for (const auto& M : S->Models) if (!M) return;

    // Models: 0=FineGrass, 1=Sedge, 2=ShadeGrass, 3=WoodSorrel
    Candidates.Sort([](const FSample& A,const FSample& B)
    {
        if (A.Seed!=B.Seed) return A.Seed<B.Seed;
        if (A.Pos().X!=B.Pos().X) return A.Pos().X<B.Pos().X;
        return A.Pos().Y<B.Pos().Y;
    });

    FLayer OutGrass(C,OutT4,true);
    TArray<FVector> Placed;
    Placed.Reserve(Candidates.Num()/2);

    for (const auto& Cand : Candidates)
    {
        if (Cand.Density<=0.f) continue;
        const FVector P=Cand.Pos();
        if (P.Z<ForestLine) continue;
        // Enforce strict 2D horizontal distance > 140 cm from both Trail splines.
        const double Trail2D=MinDist2D(Trail,P);
        if (Trail2D<=GrassTrailClear) continue;
        const double BankCm=100.*creek::bank({P.X*.01,P.Y*.01});
        if (BankCm<=12.) continue;
        if (RockCoreDistance2D(P,RockCores,6.)<=0.) continue;
        if (NearAnySample2D(Blockers,P,8.)) continue;
        if (NearPointList2D(Canopy,P,95.) || NearPointList2D(TreeFerns,P,55.) || NearPointList2D(Bamboo,P,24.)) continue;
        double PickupMargin=0.;
        if (InPickupClearance(P,Pickups,15.,PickupMargin)) continue;

        FVector GroundPos,GroundNormal;
        if (!ProjectGround(Surface,P,GroundPos,GroundNormal)) continue;
        if (GroundPos.Z<ForestLine || GroundNormal.Z<=.72) continue;

        double MinCollarZ=GroundPos.Z;
        bool ValidCollar=true;
        for (const FVector2D Off : {FVector2D(10,0),FVector2D(-10,0),FVector2D(0,10),FVector2D(0,-10)})
        {
            FVector GP,GN;
            if (!ProjectGround(Surface,GroundPos+FVector(Off.X,Off.Y,0.),GP,GN)) { ValidCollar=false; break; }
            MinCollarZ=FMath::Min(MinCollarZ,GP.Z);
        }
        if (!ValidCollar || GroundPos.Z-MinCollarZ>8.5) continue;

        const double Clump=ClumpField(GroundPos);
        const double Moist=MoistureScore(GroundPos);
        const bool VergeBand=Trail2D<=380.;
        const bool InnerShoulder=Trail2D<=180.;

        // Density comes from Attribute Remap (0..140=0, 140..380=high, >380=moderate),
        // modulated by coherent clumping so the forest interior has natural open clearings.
        double AcceptProb=double(Cand.Density);
        if (InnerShoulder)
            AcceptProb=FMath::Clamp(AcceptProb*(.92+.12*Clump),0.,1.);
        else if (VergeBand)
            AcceptProb=FMath::Clamp(AcceptProb*(.88+.22*Clump),0.,1.);
        else
        {
            // Deep forest interior: leave natural bare-litter clearings where Clump is low.
            if (Clump<.28 && Moist<.62) continue;
            AcceptProb=FMath::Clamp(AcceptProb*(.42+1.02*Clump+.20*Moist),0.,.90);
        }

        FRandomStream Rng(Cand.Seed^0x44f1a9);
        if (Rng.FRand()>AcceptProb) continue;

        // Avoid stacked duplicates right on top of each other (denser along trail verge).
        if (NearAny2D(Placed,GroundPos,VergeBand ? 18. : 28.)) continue;

        const double CanopyDist=MinDist2D(Canopy,GroundPos);
        const double BambooDist=MinDist2D(BambooCenters,GroundPos);
        const double FernDist=MinDist2D(TreeFerns,GroundPos);
        const double Shade=FMath::Max3(
            1.-creek::ease(150.,650.,CanopyDist),
            1.-creek::ease(100.,480.,BambooDist),
            1.-creek::ease(80.,340.,FernDist));

        // Ecological species mix: FineGrass (sun/verge), Sedge (moist/verge),
        // ShadeGrass (shaded interior, >=195 cm from trail), WoodSorrel (cool low groundcover).
        int32 Species=0;
        const double Pick=Rng.FRand();
        if (Trail2D<195.)
        {
            if (Pick<.54) Species=0; // FineGrass
            else if (Pick<.78) Species=3; // WoodSorrel low edging
            else Species=1; // Sedge
        }
        else if (BankCm<520. || Moist>.68)
        {
            if (Pick<.48) Species=1; // Sedge
            else if (Pick<.74) Species=2; // ShadeGrass
            else if (Pick<.89) Species=3; // WoodSorrel
            else Species=0; // FineGrass
        }
        else if (Shade>.45)
        {
            if (Pick<.42) Species=2; // ShadeGrass
            else if (Pick<.70) Species=3; // WoodSorrel
            else if (Pick<.88) Species=1; // Sedge
            else Species=0; // FineGrass
        }
        else
        {
            if (Pick<.40) Species=0; // FineGrass
            else if (Pick<.70) Species=1; // Sedge
            else if (Pick<.85) Species=2; // ShadeGrass
            else Species=3; // WoodSorrel
        }

        UStaticMesh* Mesh=S->Models[Species];
        const double EdgeRamp=FMath::Lerp(.68,1.06,FMath::Clamp((Trail2D-GrassTrailClear)/60.,0.,1.));
        const double BaseXY=Rng.FRandRange(.86f,1.28f)*FMath::Lerp(.85,1.12,Clump);
        double ScaleZ=BaseXY*Rng.FRandRange(.86f,1.34f)*EdgeRamp;
        double ScaleXY=BaseXY*FMath::Lerp(.86,1.04,EdgeRamp);
        if (Species==3) // WoodSorrel stays low and compact
        {
            ScaleXY=Rng.FRandRange(.82f,1.24f);
            ScaleZ=Rng.FRandRange(.80f,1.20f);
        }
        else if (Species==2 && Trail2D<260.) // Keep ShadeGrass moderate near trail
        {
            ScaleZ*=0.84;
        }

        const double Sink=FMath::Clamp(FMath::Max(1.2,GroundPos.Z-MinCollarZ+.4),1.2,3.5);
        const FVector FinalPos(GroundPos.X,GroundPos.Y,GroundPos.Z-Sink);
        // Partial alignment with terrain normal keeps tufts rooted on slopes while growing upward.
        const FVector BlendedUp=FMath::Lerp(FVector::UpVector,GroundNormal,.35).GetSafeNormal();
        const FQuat Rot=AlignToNormal(BlendedUp,Rng.FRandRange(0.f,UE_TWO_PI));
        const FTransform FinalT(Rot,FinalPos,FVector(ScaleXY,ScaleXY,ScaleZ));

        Placed.Add(FinalPos);
        OutGrass.Add(FinalT,Cand.Seed,Mesh,Cand.Density);
    }
}

void RunFilterT5(FPCGContext* C,const UOceanUnderstorySettings* S)
{
    auto Candidates=Read(C,PCGPinConstants::DefaultInputLabel);
    const auto BambooCenters=Read(C,BambooCentersPin);
    const auto RockCores=Read(C,RockCoresPin);
    const auto Trail=Read(C,TrailCenterPin);
    const auto Blockers=Read(C,ExistingPin);
    const auto Pickups=Read(C,PickupsPin);
    const auto OldWindfalls=Read(C,WindfallsPin);
    const auto Canopy=Read(C,CanopyPin);
    const auto TreeFerns=Read(C,TreeFernsPin);
    const auto Bamboo=Read(C,BambooPin);
    const auto Surfaces=C->InputData.GetInputsByPin(GroundPin);
    const auto* Component=Cast<UPCGComponent>(C->ExecutionSource.GetObject());
    if (!Component || S->Models.Num()!=4 || Surfaces.Num()!=1 || RockCores.IsEmpty() || Trail.IsEmpty()) return;
    const auto* Surface=Cast<UPCGSpatialData>(Surfaces[0].Data.Get());
    if (!Surface) return;
    for (const auto& M : S->Models) if (!M) return;
    const FBox Tile=Component->GetGridBounds();

    // Models: 0=Litter, 1=BambooMat, 2=Gravel, 3=Windfall
    const FBox WindfallBox=S->Models[3]->GetBoundingBox();
    // Local bounds of existing v1.5 Windfalls use the same SM_Windfall geometry.
    auto FootprintsOverlap=[&](const FTransform& A,const FTransform& B,double Pad)
    {
        const FBox BoxA=WindfallBox.ExpandBy(Pad);
        const FBox BoxB=WindfallBox.ExpandBy(Pad);
        const FBox WorldA=BoxA.TransformBy(A), WorldB=BoxB.TransformBy(B);
        if (!WorldA.IntersectXY(WorldB)) return false;
        const FBox InB=BoxA.TransformBy(A.GetRelativeTransform(B));
        const FBox InA=BoxB.TransformBy(B.GetRelativeTransform(A));
        return BoxB.IntersectXY(InB) && BoxA.IntersectXY(InA);
    };

    Candidates.Sort([](const FSample& A,const FSample& B)
    {
        if (A.Seed!=B.Seed) return A.Seed<B.Seed;
        if (A.Pos().X!=B.Pos().X) return A.Pos().X<B.Pos().X;
        return A.Pos().Y<B.Pos().Y;
    });

    FLayer OutAll(C,OutT5,true);
    FLayer OutSolid(C,OutT5Solid,true);
    FLayer OutLitter(C,OutT5Litter,true);
    FLayer OutWindfall(C,OutT5Windfall,true);

    struct FPlacedFlat { FVector Pos; double Radius; };
    TArray<FPlacedFlat> Flats;
    TArray<FVector> PlacedAll;
    TArray<FTransform> PlacedWindfalls;

    auto TestWindfall=[&](const FVector& GroundPos,const FVector& GroundNormal,double BaseYaw,double Scale,
                          double DeltaZ,FTransform& OutT)->bool
    {
        if (GroundNormal.Z<.91) return false;
        // Prefer contour-aligned angles so both ends sit on even elevation.
        const double ContourYaw=FMath::Atan2(-GroundNormal.X,GroundNormal.Y);
        const double TrialYaws[]={ContourYaw,ContourYaw+UE_PI,ContourYaw+.28,ContourYaw-.28,BaseYaw,BaseYaw+1.1};
        for (double Yaw : TrialYaws)
        {
            const FTransform T(AlignToNormal(GroundNormal,Yaw),
                FVector(GroundPos.X,GroundPos.Y,GroundPos.Z+DeltaZ),FVector(Scale));
            bool Ok=true;
            // Check against existing v1.5 windfalls and previously placed PCG windfalls.
            for (const auto& Old : OldWindfalls)
                if (FootprintsOverlap(T,Old.Transform,150.)) { Ok=false; break; }
            if (!Ok) continue;
            for (const auto& Prev : PlacedWindfalls)
                if (FVector::Dist2D(T.GetLocation(),Prev.GetLocation())<1350. || FootprintsOverlap(T,Prev,180.))
                    { Ok=false; break; }
            if (!Ok) continue;

            // Sample full 445 x 224 cm (scaled) footprint every 25 cm along X and 55 cm along Y.
            const double MinX=WindfallBox.Min.X, MaxX=WindfallBox.Max.X;
            const double MinY=WindfallBox.Min.Y, MaxY=WindfallBox.Max.Y;
            for (double LX=MinX; LX<=MaxX+1. && Ok; LX+=25.)
            {
                const double CX=FMath::Min(LX,MaxX);
                for (double LY : {MinY,0.,MaxY})
                {
                    const FVector W=T.TransformPosition(FVector(CX,LY,0.));
                    if (W.X<Tile.Min.X+20. || W.X>Tile.Max.X-20. || W.Y<Tile.Min.Y+20. || W.Y>Tile.Max.Y-20.)
                        { Ok=false; break; }
                    if (100.*creek::bank({W.X*.01,W.Y*.01})<=60.) { Ok=false; break; }
                    if (MinDist2D(Trail,W)<WindfallTrailClear) { Ok=false; break; }
                    if (RockCoreDistance2D(W,RockCores,16.)<=0.) { Ok=false; break; }
                    double PM=0.;
                    if (InPickupClearance(W,Pickups,35.,PM)) { Ok=false; break; }
                    if (NearAnySample2D(Blockers,W,18.)) { Ok=false; break; }
                    if (NearPointList2D(Canopy,W,105.) || NearPointList2D(TreeFerns,W,65.) || NearPointList2D(Bamboo,W,42.))
                        { Ok=false; break; }
                    if (LY==0.)
                    {
                        FVector GP,GN;
                        if (!ProjectGround(Surface,W,GP,GN) || GP.Z<ForestLine || GN.Z<.84)
                            { Ok=false; break; }
                        const double Hover=W.Z-GP.Z;
                        if (Hover>8.0 || Hover<-7.5) { Ok=false; break; }
                    }
                }
            }
            if (Ok) { OutT=T; return true; }
        }
        return false;
    };

    for (const auto& Cand : Candidates)
    {
        const FVector RawPos=Cand.Pos();
        if (RawPos.X<Tile.Min.X+15. || RawPos.X>Tile.Max.X-15. || RawPos.Y<Tile.Min.Y+15. || RawPos.Y>Tile.Max.Y-15.) continue;
        FVector GroundPos,GroundNormal;
        if (!ProjectGround(Surface,RawPos,GroundPos,GroundNormal)) continue;
        if (GroundPos.Z<ForestLine || GroundNormal.Z<.82) continue;

        const double BankCm=100.*creek::bank({GroundPos.X*.01,GroundPos.Y*.01});
        if (BankCm<=20.) continue;
        const double Trail2D=MinDist2D(Trail,GroundPos);
        if (Trail2D<DebrisTrailClear) continue;
        if (NearAny2D(PlacedAll,GroundPos,28.)) continue;

        // Preserve TransformPoints Z jitter clamped strictly to [-0.95, +0.95] cm.
        const double DeltaZ=FMath::Clamp(RawPos.Z-GroundPos.Z,-.95,.95);
        const double BambooDist=MinDist2D(BambooCenters,GroundPos);
        const double NearTrail=Trail2D<=380.;
        FRandomStream Rng(Cand.Seed^0x5a91d3);

        // Try sparse Windfall first when well inland and on gentle ground.
        if (PlacedWindfalls.Num()<8 && Trail2D>=240. && BankCm>=80. && GroundNormal.Z>=.91 && Rng.FRand()<.18)
        {
            const double Scale=Rng.FRandRange(.48f,.66f);
            FTransform WindfallT;
            if (TestWindfall(GroundPos,GroundNormal,FMath::DegreesToRadians(Cand.Transform.Rotator().Yaw),
                    Scale,FMath::Clamp(DeltaZ,-.9,.0),WindfallT))
            {
                PlacedWindfalls.Add(WindfallT);
                PlacedAll.Add(WindfallT.GetLocation());
                OutAll.Add(WindfallT,Cand.Seed,S->Models[3],1.f);
                OutWindfall.Add(WindfallT,Cand.Seed,S->Models[3],1.f);
                continue;
            }
        }

        // Select Litter / BambooMat / Gravel by context (bamboo clumps vs trail verge vs creek approach).
        int32 Species=0;
        const double Pick=Rng.FRand();
        if (BambooDist<=355.)
        {
            Species=(Pick<.58) ? 1 : ((Pick<.92) ? 0 : 2); // BambooMat, Litter, sparse Gravel
        }
        else if (BankCm<420. || Trail2D<230.)
        {
            Species=(Pick<.42) ? 2 : ((Pick<.80) ? 0 : 1); // Gravel, Litter, occasional BambooMat
        }
        else
        {
            Species=(Pick<.50) ? 0 : ((Pick<.82) ? 1 : 2); // Litter, BambooMat, Gravel
        }

        double Scale=1.;
        double Radius=0.;
        double MaxPerimeterDelta=4.5;
        if (Species==0) // SM_Litter: max XY radius ~73 cm
        {
            Scale=Rng.FRandRange(.48f,.82f);
            Radius=73.*Scale;
            MaxPerimeterDelta=4.4;
        }
        else if (Species==1) // SM_BambooMat: max XY radius ~26 cm
        {
            Scale=Rng.FRandRange(.85f,1.32f);
            Radius=26.*Scale;
            MaxPerimeterDelta=4.0;
        }
        else // SM_Gravel: max XY radius ~80 cm, depth -12.8 cm
        {
            Scale=Rng.FRandRange(.28f,.54f);
            Radius=80.*Scale;
            MaxPerimeterDelta=6.5;
        }

        // Ensure entire footprint clears rocks, water, pickups, and flat-sheet z-fighting overlaps.
        if (RockCoreDistance2D(GroundPos,RockCores,Radius+6.)<=0.) continue;
        double PickupMargin=0.;
        if (InPickupClearance(GroundPos,Pickups,Radius+8.,PickupMargin)) continue;
        if (BankCm<=Radius+14.) continue;
        if (NearPointList2D(Canopy,GroundPos,85.) || NearPointList2D(TreeFerns,GroundPos,45.)) continue;
        if (Species==2 && NearAnySample2D(Blockers,GroundPos,Radius*.5)) continue;

        // Prevent coplanar overlap / z-fighting between flat Litter & BambooMat pieces.
        bool OverlapFlat=false;
        for (const auto& F : Flats)
        {
            if (FVector::DistSquared2D(GroundPos,F.Pos)<FMath::Square(Radius+F.Radius+3.))
            {
                OverlapFlat=true;
                break;
            }
        }
        if (OverlapFlat) continue;

        // Keep exact normal alignment from Projection + random 0-360 yaw from TransformPoints.
        const FVector LocalX=Cand.Transform.GetUnitAxis(EAxis::X);
        const double YawRad=FMath::Atan2(LocalX.Y,LocalX.X);
        const double ClampedDZ=(Species==2) ? FMath::Clamp(DeltaZ,-.95,.45) : FMath::Clamp(DeltaZ,-.65,.90);
        const FTransform FinalT(AlignToNormal(GroundNormal,YawRad),
            FVector(GroundPos.X,GroundPos.Y,GroundPos.Z+ClampedDZ),FVector(Scale));

        // Verify 4 perimeter points on the tangent plane stay tightly grounded (no floating edges!).
        const double ProbeR=Radius*.72;
        bool Grounded=true;
        for (int32 K=0; K<4; ++K)
        {
            const double A=K*UE_HALF_PI;
            const FVector Probe=FinalT.TransformPosition(FVector(ProbeR*FMath::Cos(A)/Scale,ProbeR*FMath::Sin(A)/Scale,0.));
            FVector GP,GN;
            if (!ProjectGround(Surface,Probe,GP,GN) || GP.Z<ForestLine ||
                FMath::Abs(Probe.Z-GP.Z)>MaxPerimeterDelta ||
                100.*creek::bank({Probe.X*.01,Probe.Y*.01})<=5.)
            {
                Grounded=false;
                break;
            }
        }
        if (!Grounded) continue;

        // Mild probabilistic thinning on outer trail fringe so coverage feels organic, not gridded.
        if (!NearTrail && BambooDist>355. && Rng.FRand()>.65) continue;

        PlacedAll.Add(FinalT.GetLocation());
        if (Species==0 || Species==1) Flats.Add({FinalT.GetLocation(),Radius});
        UStaticMesh* Mesh=S->Models[Species];
        OutAll.Add(FinalT,Cand.Seed,Mesh,1.f);
        if (Species==0) OutLitter.Add(FinalT,Cand.Seed,Mesh,1.f);
        else OutSolid.Add(FinalT,Cand.Seed,Mesh,1.f);
    }
}

class FUnderstory final : public IPCGElement
{
    virtual bool CanExecuteOnlyOnMainThread(FPCGContext*) const override { return true; }
    virtual bool SupportsBasePointDataInputs(FPCGContext*) const override { return true; }
    virtual bool ExecuteInternal(FPCGContext* C) const override
    {
        const auto* S=C->GetInputSettings<UOceanUnderstorySettings>();
        if (!S) return true;
        switch (S->Pass)
        {
            case EOceanUnderstoryPass::Ring120_320:
            {
                static constexpr double R[16]={128,220,155,265,138,240,175,295,132,232,168,282,145,252,188,314};
                EmitRing(C,R,16,315001);
                break;
            }
            case EOceanUnderstoryPass::MoistAnchors: EmitMoistAnchors(C); break;
            case EOceanUnderstoryPass::FilterT3: RunFilterT3(C,S); break;
            case EOceanUnderstoryPass::FilterT4: RunFilterT4(C,S); break;
            case EOceanUnderstoryPass::TrailEdges: EmitTrailEdges(C); break;
            case EOceanUnderstoryPass::Ring180_350:
            {
                static constexpr double R[36]={
                    182,240,296,196,258,314,210,276,332,
                    186,246,302,202,264,320,218,282,338,
                    190,252,308,206,270,326,224,288,344,
                    194,256,312,214,274,330,230,292,348};
                EmitRing(C,R,36,515001);
                break;
            }
            case EOceanUnderstoryPass::FilterT5: RunFilterT5(C,S); break;
        }
        return true;
    }
};
}

TArray<FPCGPinProperties> UOceanUnderstorySettings::InputPinProperties() const
{
    using namespace oceanunderstory;
    TArray<FPCGPinProperties> Pins;
    if (Pass==EOceanUnderstoryPass::Ring120_320 || Pass==EOceanUnderstoryPass::Ring180_350)
        return Pins;
    if (Pass==EOceanUnderstoryPass::MoistAnchors)
    {
        for (FName Pin : {Plantable,RockCoresPin,TrailCenterPin}) Pins.Emplace(Pin,EPCGDataType::Point);
        return Pins;
    }
    if (Pass==EOceanUnderstoryPass::TrailEdges)
    {
        Pins.Emplace(TrailCenterPin,EPCGDataType::Point);
        return Pins;
    }
    Pins=DefaultPointInputPinProperties();
    if (Pass==EOceanUnderstoryPass::FilterT3)
    {
        for (FName Pin : {RocksPin,BambooCentersPin,RockCoresPin,TrailCenterPin,ExistingPin,StreamBedPin,PickupsPin,CanopyPin,TreeFernsPin,BambooPin})
            Pins.Emplace(Pin,EPCGDataType::Point);
        Pins.Emplace(GroundPin,EPCGDataType::Landscape);
    }
    else if (Pass==EOceanUnderstoryPass::FilterT4)
    {
        for (FName Pin : {RockCoresPin,TrailCenterPin,ExistingPin,PickupsPin,CanopyPin,TreeFernsPin,BambooPin,BambooCentersPin})
            Pins.Emplace(Pin,EPCGDataType::Point);
        Pins.Emplace(GroundPin,EPCGDataType::Landscape);
    }
    else if (Pass==EOceanUnderstoryPass::FilterT5)
    {
        for (FName Pin : {BambooCentersPin,RockCoresPin,TrailCenterPin,ExistingPin,PickupsPin,WindfallsPin,CanopyPin,TreeFernsPin,BambooPin})
            Pins.Emplace(Pin,EPCGDataType::Point);
        Pins.Emplace(GroundPin,EPCGDataType::Landscape);
    }
    return Pins;
}

TArray<FPCGPinProperties> UOceanUnderstorySettings::OutputPinProperties() const
{
    using namespace oceanunderstory;
    if (Pass==EOceanUnderstoryPass::FilterT3)
    {
        TArray<FPCGPinProperties> Pins;
        for (FName Pin : {OutT3,OutT3Interactive,OutT3Accent}) Pins.Emplace(Pin,EPCGDataType::Point);
        return Pins;
    }
    if (Pass==EOceanUnderstoryPass::FilterT4)
    {
        return {FPCGPinProperties(OutT4,EPCGDataType::Point)};
    }
    if (Pass==EOceanUnderstoryPass::FilterT5)
    {
        TArray<FPCGPinProperties> Pins;
        for (FName Pin : {OutT5,OutT5Solid,OutT5Litter,OutT5Windfall}) Pins.Emplace(Pin,EPCGDataType::Point);
        return Pins;
    }
    return DefaultPointOutputPinProperties();
}

FPCGElementPtr UOceanUnderstorySettings::CreateElement() const
{
    return MakeShared<oceanunderstory::FUnderstory>();
}
