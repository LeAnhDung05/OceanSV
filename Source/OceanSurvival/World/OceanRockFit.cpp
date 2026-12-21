#include "OceanRockFit.h"
#include "Data/PCGPointData.h"
#include "Engine/StaticMesh.h"
#include "Metadata/PCGMetadata.h"
#include "Math/OrientedBox.h"
#include "PCGContext.h"
#include "PCGElement.h"

namespace oceanrock
{
const FName Legacy(TEXT("RetainedRocks")), Existing(TEXT("ExistingBlockers"));
const FName Bed(TEXT("StreamBed")), Path(TEXT("TrailExclusion"));
const FName Spawn(TEXT("Rocks")), Bounds(TEXT("RockBounds"));

// Planar separating axes for yaw-only footprints. Keep a cheap world-box
// reject for the 800+ stream slices and the many small legacy stones.
struct FFootprint
{
    FBox2D Box;
    FOrientedBox Shape;
    FFootprint(const FBox& Local,const FTransform& T)
    {
        const FBox World=Local.TransformBy(T);
        Box=FBox2D(FVector2D(World.Min),FVector2D(World.Max));
        Shape.Center=T.TransformPosition(Local.GetCenter());
        Shape.AxisX=T.GetUnitAxis(EAxis::X);
        Shape.AxisY=T.GetUnitAxis(EAxis::Y);
        Shape.ExtentX=Local.GetExtent().X*T.GetScale3D().X;
        Shape.ExtentY=Local.GetExtent().Y*T.GetScale3D().Y;
    }
    bool Intersects(const FFootprint& Other) const
    {
        if (!Box.Intersect(Other.Box)) return false;
        for (const FVector& Axis : {Shape.AxisX,Shape.AxisY,Other.Shape.AxisX,Other.Shape.AxisY})
        {
            const auto A=Shape.Project(Axis), B=Other.Shape.Project(Axis);
            if (A.Max<B.Min || B.Max<A.Min) return false;
        }
        return true;
    }
};

class FFit final : public IPCGElement
{
    virtual bool CanExecuteOnlyOnMainThread(FPCGContext*) const override { return true; }
    virtual bool SupportsBasePointDataInputs(FPCGContext*) const override { return true; }
    virtual bool ExecuteInternal(FPCGContext* Context) const override
    {
        const auto* Settings=Context->GetInputSettings<UOceanRockFitSettings>();
        if (!Settings || Settings->Meshes.IsEmpty()) return true;
        auto* Rocks=FPCGContext::NewObject_AnyThread<UPCGPointData>(Context);
        auto* Boxes=FPCGContext::NewObject_AnyThread<UPCGPointData>(Context);
        auto* Metadata=Rocks->MutableMetadata();
        auto* Paths=Metadata->CreateAttribute<FSoftObjectPath>(TEXT("RockMesh"),FSoftObjectPath(),false,false);
        auto AddBox=[&](const FTransform& T,const FBox& Local,int32 Seed)
        {
            // Bake scale into the box, never into the downstream world-cm margin.
            FPCGPoint& P=Boxes->GetMutablePoints().Emplace_GetRef(FTransform(T.GetRotation(),T.GetLocation()),1.f,Seed);
            P.BoundsMin=Local.Min*T.GetScale3D();
            P.BoundsMax=Local.Max*T.GetScale3D();
            P.Steepness=1.f;
        };

        int32 Largest=0;
        double Height=0.;
        for (int32 I=0; I<Settings->Meshes.Num(); ++I)
        {
            const UStaticMesh* Model=Settings->Meshes[I];
            if (Model && Model->GetBoundingBox().Max.Z>Height)
            {
                Largest=I;
                Height=Model->GetBoundingBox().Max.Z;
            }
        }
        TArray<FFootprint> Fixed;
        TArray<FVector2D> Trail;
        for (const auto& Entry : Context->InputData.TaggedData)
        {
            if (Entry.Pin!=Legacy && Entry.Pin!=Existing && Entry.Pin!=Bed && Entry.Pin!=Path) continue;
            const auto* D=Cast<UPCGBasePointData>(Entry.Data.Get());
            if (!D) continue;
            auto X=D->GetConstTransformValueRange();
            auto Min=D->GetConstBoundsMinValueRange();
            auto Max=D->GetConstBoundsMaxValueRange();
            auto Seeds=D->GetConstSeedValueRange();
            for (int32 I=0;I<D->GetNumPoints();++I)
            {
                const FTransform T=X[I];
                if (Entry.Pin==Path)
                {
                    Trail.Emplace(T.GetLocation());
                    continue;
                }
                const FBox Local(Min[I],Max[I]);
                if (Entry.Pin==Legacy) AddBox(T,Local,Seeds[I]);
                Fixed.Emplace(Local,T);
            }
        }
        TArray<FVector2D> Placed;
        for (const auto& Entry : Context->InputData.GetInputsByPin(PCGPinConstants::DefaultInputLabel))
        {
            const auto* D=Cast<UPCGBasePointData>(Entry.Data.Get());
            if (!D) continue;
            auto X=D->GetConstTransformValueRange();
            auto Seeds=D->GetConstSeedValueRange();
            auto Density=D->GetConstDensityValueRange();
            for (int32 I=0;I<D->GetNumPoints();++I)
            {
                FTransform T=X[I];
                const FVector2D XY(T.GetLocation());
                // Native Self Pruning uses 3D intersections. Also enforce XY on steep slopes.
                if (Placed.ContainsByPredicate([&](FVector2D P){
                    return FVector2D::DistSquared(P,XY)<FMath::Square(Settings->MinimumSpacing);
                })) continue;
                FRandomStream Rng(Seeds[I]);
                const double Target=T.GetScale3D().X;
                const int32 Count=Settings->Meshes.Num();
                // Prefer the large silhouette where it fits. Vary the smaller shapes.
                // Try each at the sampled scale and a compact size before giving up.
                const int32 First=Rng.FRand()<.70f ? Largest : Rng.RandRange(0,Count-1);
                const int32 Step=Rng.FRand()<.5f ? 1 : Count-1;
                for (int32 J=0;J<Count*2;++J)
                {
                    UStaticMesh* Mesh=Settings->Meshes[(First+(J/2)*Step)%Count];
                    if (!Mesh) continue;
                    const FBox Local=Mesh->GetBoundingBox();
                    if (!Local.IsValid || Local.Max.Z<=0.) continue;
                    const double MinScale=FMath::Max(.7,(20.+Settings->MinimumExposure)/Local.Max.Z);
                    const double Scale=FMath::Max(MinScale,(J%2==0)?Target:Target*.72);
                    if (Scale>1.8) continue;
                    T.SetScale3D(FVector(Scale));
                    const double Top=Local.Max.Z*Scale;
                    const double MaxSink=FMath::Clamp(Top-FMath::Max(Settings->MinimumExposure,Top*.45),20.,50.);
                    const FFootprint Foot(Local,T);
                    if (Fixed.ContainsByPredicate([&](const FFootprint& O){ return Foot.Intersects(O); })) continue;
                    // Include a full 10 cm sampler step at the ends of each trail.
                    if (Trail.ContainsByPredicate([&](FVector2D P){
                        return Foot.Box.ComputeSquaredDistanceToPoint(P)<=FMath::Square(190.);
                    })) continue;
                    T.AddToTranslation(FVector(0,0,-Rng.FRandRange(20.,MaxSink)));
                    FPCGPoint& P=Rocks->GetMutablePoints().Emplace_GetRef(T,Density[I],Seeds[I]);
                    P.BoundsMin=Local.Min;
                    P.BoundsMax=Local.Max;
                    P.Steepness=1.f;
                    P.MetadataEntry=Metadata->AddEntry();
                    Paths->SetValue(P.MetadataEntry,FSoftObjectPath(Mesh));
                    AddBox(T,Local,P.Seed);
                    Fixed.Add(Foot);
                    Placed.Add(XY);
                    break;
                }
            }
        }
        for (auto* Data : {Rocks,Boxes})
        {
            auto& Output=Context->OutputData.TaggedData.AddDefaulted_GetRef();
            Output.Pin=Data==Rocks ? Spawn : Bounds;
            Output.Data=Data;
        }
        return true;
    }
};
}

TArray<FPCGPinProperties> UOceanRockFitSettings::InputPinProperties() const
{
    auto Pins=DefaultPointInputPinProperties();
    for (FName Pin : {oceanrock::Legacy,oceanrock::Existing,oceanrock::Bed,oceanrock::Path})
        Pins.Emplace(Pin,EPCGDataType::Point);
    return Pins;
}
TArray<FPCGPinProperties> UOceanRockFitSettings::OutputPinProperties() const
{
    return {FPCGPinProperties(oceanrock::Spawn,EPCGDataType::Point),
            FPCGPinProperties(oceanrock::Bounds,EPCGDataType::Point)};
}
FPCGElementPtr UOceanRockFitSettings::CreateElement() const
{
    return MakeShared<oceanrock::FFit>();
}
