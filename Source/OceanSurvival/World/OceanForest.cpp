#include "OceanForest.h"
#include "PCGComponent.h"
#include "PCGContext.h"
#include "PCGElement.h"
#include "Data/PCGPointData.h"
#include "Elements/PCGProjectionParams.h"
#include "Engine/StaticMesh.h"
#include "Metadata/PCGMetadata.h"

namespace oceanforest
{
// The shared survey mask starts at 150 cm. Follow the v1.5 forest line
// from Flora.h only on this branch, keeping the sandy strand open.
constexpr double ForestLine=242.;
const FName Soil(TEXT("RockFree")), Mask(TEXT("RockExclusionMask")), Land(TEXT("Ground"));
const FName Trees(TEXT("Canopy")), Ferns(TEXT("TreeFerns")), Sites(TEXT("StandSites"));
const FName Pruned(TEXT("Pruned")), Centres(TEXT("BambooCenters")), Stems(TEXT("Bamboo"));
const FName Bed(TEXT("StreamBed")), Existing(TEXT("ExistingBlockers")), Paths(TEXT("TrailExclusion"));

struct FSample
{
    FTransform Transform;
    int32 Seed;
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
        const auto Min=D->GetConstBoundsMinValueRange();
        const auto Max=D->GetConstBoundsMaxValueRange();
        for (int32 I=0; I<D->GetNumPoints(); ++I)
            Points.Add({X[I],Seeds[I],FBox(Min[I],Max[I])});
    }
    return Points;
}

struct FLayer
{
    UPCGPointData* Data;
    FPCGMetadataAttribute<FSoftObjectPath>* Model;
    FLayer(FPCGContext* C,FName Pin,bool Meshes=false)
    {
        Data=FPCGContext::NewObject_AnyThread<UPCGPointData>(C);
        Model=Meshes?Data->MutableMetadata()->CreateAttribute<FSoftObjectPath>(TEXT("ForestMesh"),{},false,false):nullptr;
        auto& Result=C->OutputData.TaggedData.AddDefaulted_GetRef();
        Result.Data=Data;
        Result.Pin=Pin;
    }
    void Add(FTransform T,int32 Seed,UStaticMesh* Mesh=nullptr)
    {
        auto& P=Data->GetMutablePoints().Emplace_GetRef(T,1.f,Seed);
        P.BoundsMin=FVector(-10.);
        P.BoundsMax=FVector(10.);
        P.Steepness=1.f;
        if (Mesh)
        {
            P.MetadataEntry=Data->MutableMetadata()->AddEntry();
            Model->SetValue(P.MetadataEntry,FSoftObjectPath(Mesh));
            P.BoundsMin=Mesh->GetBoundingBox().Min;
            P.BoundsMax=Mesh->GetBoundingBox().Max;
        }
    }
};

bool Near(const TArray<FVector>& Occupied,FVector P,double Distance)
{
    return Occupied.ContainsByPredicate([=](const FVector& Q){
        return FVector::DistSquared2D(P,Q)<FMath::Square(Distance);
    });
}

// Wind.hlsl: the shaft has zero tip flutter. At maximum gale and Breeze=1.8
// its displacement is bounded by 100 cm per unit of flex, including vertical
// motion. Bound by height in mesh space, independent of nonuniform Z scale.
bool ClearAxis(const FTransform& T,const FBox& Local,double Radius,double Stiffness,
               const TArray<FSample>& Rocks)
{
    const FVector Root=T.GetLocation(), Axis=T.GetUnitAxis(EAxis::Z);
    const double Scale=T.GetScale3D().Z, End=Local.Max.Z*Scale;
    for (const auto& R : Rocks)
    {
        const FVector Base=R.Transform.InverseTransformPosition(Root);
        const FVector Dir=R.Transform.InverseTransformVectorNoScale(Axis);
        const double Reach=Radius+End*FVector2D(Dir).Size()+166.;
        if (FMath::Abs(Base.X-R.Bounds.GetCenter().X)>R.Bounds.GetExtent().X+Reach ||
            FMath::Abs(Base.Y-R.Bounds.GetCenter().Y)>R.Bounds.GetExtent().Y+Reach) continue;
        for (double A=Local.Min.Z*Scale; A<End; A+=70.)
        {
            const double B=FMath::Min(A+70.,End);
            const double Flex=FMath::Clamp(B/Scale*.00071*Stiffness,0.,1.66);
            const double Margin=Radius+100.*Flex;
            if (Base.Z+A*Dir.Z-Margin>R.Bounds.Max.Z) break;
            if (Base.Z+B*Dir.Z+Margin<R.Bounds.Min.Z) continue;
            const FVector P=Base+A*Dir, Q=Base+B*Dir;
            if (FMath::LineBoxIntersection(R.Bounds.ExpandBy(Margin),P,Q,Q-P)) return false;
        }
    }
    return true;
}

const FSample* Cluster(const TArray<FSample>& Choices,const FVector& P)
{
    // Spacing between trials is greater than twice the maximum jittered corner.
    return Choices.FindByPredicate([&](const FSample& S){ return FVector::DistSquared2D(P,S.Pos())<10000.; });
}

void Select(FPCGContext* C,const UOceanForestSettings* S)
{
    auto Candidates=Read(C,Soil);
    Candidates.RemoveAll([](const FSample& P){ return P.Pos().Z<ForestLine; });
    const auto Rocks=Read(C,Mask);
    const auto* Component=Cast<UPCGComponent>(C->ExecutionSource.GetObject());
    if (!Component || Rocks.IsEmpty() || S->Models.Num()!=4) return;
    const FBox Tile=Component->GetGridBounds();
    FLayer Tall(C,Trees,true), Mid(C,Ferns,true), Trials(C,Sites);
    TArray<FVector> High, Low, Stands;
    Candidates.Sort([](const FSample& A,const FSample& B)
    {
        if (A.Seed!=B.Seed) return A.Seed<B.Seed;
        if (A.Pos().X!=B.Pos().X) return A.Pos().X<B.Pos().X;
        return A.Pos().Y<B.Pos().Y;
    });
    for (const auto& Site : Candidates)
    {
        const FVector P=Site.Pos();
        FRandomStream R(Site.Seed);
        if (Near(High,P,940.) || R.FRand()>.24f) continue;
        int Species=R.RandRange(0,2);
        UStaticMesh* Model=S->Models[Species];
        if (!Model) continue;
        const double Yaw=R.FRandRange(0.f,360.f);
        const FQuat Lean=FRotator(R.FRandRange(3.f,8.f),Yaw,0).Quaternion();
        const FBox Local=Model->GetBoundingBox();
        const double Desired=R.FRandRange(1280.f,Species==1?1790.f:2400.f);
        const double Scale=Desired/Local.Max.Z;
        FTransform T(Lean,P,FVector(Scale));
        if (!ClearAxis(T,Local,80.*Scale,1.,Rocks)) continue;
        Tall.Add(T,Site.Seed,Model);
        High.Add(P);
    }
    for (const auto& Site : Candidates)
    {
        const FVector P=Site.Pos();
        if (Near(High,P,300.)) continue;
        FRandomStream R(Site.Seed);
        if (R.FRand()<.085f && !Near(Low,P,510.) && S->Models[3])
        {
            const double Pitch=R.FRandRange(1.f,5.f);
            const double Yaw=R.FRandRange(0.f,360.f);
            const FTransform T(FRotator(Pitch,Yaw,0),P,FVector(R.FRandRange(.83f,1.44f)));
            if (ClearAxis(T,S->Models[3]->GetBoundingBox(),20.,1.,Rocks))
            {
                Low.Add(P);
                Mid.Add(T,Site.Seed,S->Models[3]);
            }
        }
    }
    for (const auto& Site : Candidates)
    {
        const FVector P=Site.Pos();
        if (P.X<Tile.Min.X+75 || P.X>Tile.Max.X-75 || P.Y<Tile.Min.Y+75 || P.Y>Tile.Max.Y-75 ||
            Near(High,P,230.) || Near(Low,P,180.) || Near(Stands,P,240.)) continue;
        Stands.Add(P);
        Trials.Add(FTransform(P),Site.Seed);
    }
}

void Fan(FPCGContext* C)
{
    const auto Choices=Read(C,Sites);
    FLayer Out(C,PCGPinConstants::DefaultOutputLabel);
    for (const auto& Cell : Read(C,PCGPinConstants::DefaultInputLabel))
    {
        const auto* Site=Cluster(Choices,Cell.Pos());
        if (!Site) continue;
        const FVector Radial=Cell.Pos()-Site->Pos();
        FTransform T=Cell.Transform;
        // A positive pitch sends local +Z towards -X; positive roll towards +Y.
        // Rotate the signed two-axis lean to fan the stems away from one another.
        FRotator Tilt=T.Rotator();
        Tilt.Pitch=Radial.X>0 ? -Tilt.Pitch : Tilt.Pitch;
        Tilt.Roll=Radial.Y<0 ? -Tilt.Roll : Tilt.Roll;
        const double Heading=Tilt.RotateVector(FVector::UpVector).Rotation().Yaw;
        Tilt.Yaw=Radial.Rotation().Yaw-Heading;
        T.SetRotation(Tilt.Quaternion());
        Out.Add(T,Cell.Seed);
    }
}

void Validate(FPCGContext* C,const UOceanForestSettings* S)
{
    auto Choices=Read(C,Sites);
    const auto Rocks=Read(C,Mask), Points=Read(C,Pruned);
    const auto Blockers=Read(C,Existing), Channel=Read(C,Bed), Trail=Read(C,Paths);
    const auto Surfaces=C->InputData.GetInputsByPin(Land);
    if (S->Models.IsEmpty() || Surfaces.Num()!=1 || Rocks.IsEmpty() || Trail.IsEmpty() ||
        Blockers.IsEmpty() || Channel.IsEmpty()) return;
    const auto* Surface=Cast<UPCGSpatialData>(Surfaces[0].Data.Get());
    if (!Surface) return;
    FLayer Roots(C,Centres), Culms(C,Stems,true);
    TArray<FVector> Taken;
    struct FStand
    {
        FSample Center;
        TArray<TPair<FSample,UStaticMesh*>> Valid;
    };
    TArray<FStand> Stands;
    for (const auto& Site : Choices)
    {
        FStand Trial{Site,{}};
        TArray<FVector> Accepted;
        for (const auto& P : Points)
        {
            const FVector Root=P.Pos();
            if (FVector::DistSquared2D(Root,Site.Pos())>=10000. || Near(Accepted,Root,27.) || Root.Z<ForestLine) continue;
            const auto Unsafe=[&](const FSample& B)
            {
                const FVector Q=(B.Pos()-Root).GetAbs();
                return Q.X<=B.Bounds.Max.X+12. && Q.Y<=B.Bounds.Max.Y+12.;
            };
            if (Blockers.ContainsByPredicate(Unsafe) || Channel.ContainsByPredicate(Unsafe) ||
                Trail.ContainsByPredicate([&](const FSample& B){return FVector::DistSquared2D(Root,B.Pos())<=FMath::Square(200.);})) continue;
            FPCGPoint Hit;
            // Native projection preserves the authored lean. Read the original
            // ground normal again at the jittered XY to keep the slope filter.
            if (!Surface->ProjectPoint(FTransform(Root),FBox(FVector(-1.),FVector(1.)),FPCGProjectionParams(),Hit,nullptr) ||
                Hit.Transform.GetUnitAxis(EAxis::Z).Z<=.72 || FMath::Abs(Hit.Transform.GetLocation().Z-Root.Z)>1.) continue;
            FRandomStream Random(P.Seed);
            UStaticMesh* Model=S->Models[Random.RandRange(0,S->Models.Num()-1)];
            if (!Model || !ClearAxis(P.Transform,Model->GetBoundingBox(),10.,1.33,Rocks)) continue;
            Accepted.Add(Root);
            Trial.Valid.Emplace(P,Model);
        }
        if (Trial.Valid.Num()>=5) Stands.Add(MoveTemp(Trial));
    }
    // Replacement centres compete only after the complete 3x3 grid was
    // projected and tested. A failed trial cannot reserve an empty clearing.
    Stands.Sort([](const FStand& A,const FStand& B)
    {
        if (A.Valid.Num()!=B.Valid.Num()) return A.Valid.Num()>B.Valid.Num();
        return A.Center.Seed<B.Center.Seed;
    });
    for (const auto& Stand : Stands)
    {
        if (Near(Taken,Stand.Center.Pos(),S->StandSpacing)) continue;
        Taken.Add(Stand.Center.Pos());
        Roots.Add(Stand.Center.Transform,Stand.Center.Seed);
        for (const auto& Pair : Stand.Valid)
            Culms.Add(Pair.Key.Transform,Pair.Key.Seed,Pair.Value);
    }
}

class FForest final : public IPCGElement
{
    virtual bool CanExecuteOnlyOnMainThread(FPCGContext*) const override { return true; }
    virtual bool SupportsBasePointDataInputs(FPCGContext*) const override { return true; }
    virtual bool ExecuteInternal(FPCGContext* C) const override
    {
        const auto* S=C->GetInputSettings<UOceanForestSettings>();
        if (!S) return true;
        switch (S->Pass)
        {
            case EOceanForestPass::Sites: Select(C,S); break;
            case EOceanForestPass::Fan: Fan(C); break;
            case EOceanForestPass::Validate: Validate(C,S); break;
        }
        return true;
    }
};
}

TArray<FPCGPinProperties> UOceanForestSettings::InputPinProperties() const
{
    using namespace oceanforest;
    TArray<FPCGPinProperties> Pins;
    if (Pass==EOceanForestPass::Sites)
    {
        Pins.Emplace(Soil,EPCGDataType::Point);
        Pins.Emplace(Mask,EPCGDataType::Point);
    }
    else if (Pass==EOceanForestPass::Fan)
    {
        Pins=DefaultPointInputPinProperties();
        Pins.Emplace(Sites,EPCGDataType::Point);
    }
    else
    {
        for (FName Pin : {Pruned,Sites,Mask,Bed,Existing,Paths}) Pins.Emplace(Pin,EPCGDataType::Point);
        Pins.Emplace(Land,EPCGDataType::Landscape);
    }
    return Pins;
}

TArray<FPCGPinProperties> UOceanForestSettings::OutputPinProperties() const
{
    using namespace oceanforest;
    if (Pass==EOceanForestPass::Fan) return DefaultPointOutputPinProperties();
    TArray<FPCGPinProperties> Pins;
    if (Pass==EOceanForestPass::Sites)
        for (FName Pin : {Trees,Ferns,Sites}) Pins.Emplace(Pin,EPCGDataType::Point);
    else
        for (FName Pin : {Centres,Stems}) Pins.Emplace(Pin,EPCGDataType::Point);
    return Pins;
}

FPCGElementPtr UOceanForestSettings::CreateElement() const
{
    return MakeShared<oceanforest::FForest>();
}
