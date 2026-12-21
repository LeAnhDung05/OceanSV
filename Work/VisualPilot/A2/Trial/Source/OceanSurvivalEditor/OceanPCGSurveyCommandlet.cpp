#include "OceanPCGSurveyCommandlet.h"
#include "OceanSurveyGraph.h"
#include "OceanSurvival/World/OceanTerrainReference.h"
#include "OceanSurvival/Core/Stream.h"
#include "ActorFactories/ActorFactory.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Builders/CubeBuilder.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"
#include "WorldPartition/WorldPartitionHelpers.h"
#include "FileHelpers.h"
#include "Landscape.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#include "PCGComponent.h"
#include "PCGDataAsset.h"
#include "PCGGraph.h"
#include "PCGInputOutputSettings.h"
#include "PCGNode.h"
#include "PCGPin.h"
#include "PCGVolume.h"
#include "Subsystems/PCGSubsystem.h"
#include "Data/PCGPointData.h"
#include "Metadata/PCGMetadata.h"
#include "Elements/PCGAttributeFilter.h"
#include "Elements/PCGBoundsModifier.h"
#include "Elements/PCGDifferenceElement.h"
#include "Elements/PCGSplineSampler.h"
#include "Elements/PCGSurfaceSampler.h"
#include "Elements/PCGTypedGetter.h"
#include "Elements/IO/PCGLoadAssetElement.h"

namespace oceanpcg
{
FString Folder() { return FPaths::ProjectSavedDir()/TEXT("Task2"); }
FString File(const FString& Name)
{
    return FPackageName::LongPackageNameToFilename(Name,Name==Map ?
        FPackageName::GetMapPackageExtension() : FPackageName::GetAssetPackageExtension());
}

bool Store(UObject* Object)
{
    FAssetRegistryModule::AssetCreated(Object);
    UPackage* Package = Object->GetOutermost();
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    return UPackage::SavePackage(Package,Object,*File(Package->GetName()),Args);
}

// Include edge-crossing blockers. The two masks remain independent of future T0 boulders.
UPCGDataAsset* Site()
{
    if (FPaths::FileExists(File(SiteName))) return LoadObject<UPCGDataAsset>(nullptr,SiteName);
    auto* Data = NewObject<UPCGDataAsset>(CreatePackage(SiteName),TEXT("DA_BinhMinh_Existing"),
        RF_Public|RF_Standalone|RF_Transactional);
    auto AddLayer = [Data](FName Label)
    {
        auto* Layer = NewObject<UPCGPointData>(Data);
        FPCGTaggedData& Entry = Data->Data.TaggedData.AddDefaulted_GetRef();
        Entry.Data = Layer;
        Entry.Pin = Label;
        return Layer;
    };
    auto Add = [](UPCGPointData* Layer,FVector CentreCm,FVector Extents)
    {
        FPCGPoint& P = Layer->GetMutablePoints().Emplace_GetRef(FTransform(CentreCm),1.f,Layer->GetNumPoints()+1);
        P.BoundsMin = -Extents;
        P.BoundsMax = Extents;
        P.Steepness = 1.f;
    };
    auto* Bed = AddLayer(Channel);
    // Thin north/south slices of the same creek as the gameplay simulation.
    for (int32 I=450; I<=1250; ++I)
    {
        const double S=I*.1;
        const auto At=creek::center(S);
        Add(Bed,{At.x*100.,At.y*100.,100.*creek::level(S)},{6.,100.*creek::width(S)+6.,350.});
    }
    auto* Blockers = AddLayer(Existing);
    oceansurvey::VisitBlockers(FBox2D(FVector2D(Centre-Half),FVector2D(Centre+Half)),[&](FVector P,double R)
    {
        Add(Blockers,P,FVector(R,R,Half.Z*2.));
    });
    UE_LOG(LogTemp,Display,TEXT("OceanPCG: %d creek slices and %d v1.5 blockers"),Bed->GetNumPoints(),Blockers->GetNumPoints());
    return Store(Data) ? Data : nullptr;
}

UPCGGraph* Build(UPCGDataAsset* SiteData)
{
    if (FPaths::FileExists(File(GraphName))) return LoadObject<UPCGGraph>(nullptr,GraphName);
    auto* G = NewObject<UPCGGraph>(CreatePackage(GraphName),TEXT("PCG_BinhMinh_5Tang"),
        RF_Public|RF_Standalone|RF_Transactional);
    auto* Input=G->GetInputNode();
    auto* Output=G->GetOutputNode();
    Input->SetNodePosition(-400,0);
    Output->SetNodePosition(2540,0);
    auto* Pins = CastChecked<UPCGGraphInputOutputSettings>(Output->GetSettings());
    for (FName Label : {Ready,Base,Clear,Trail,Raw,High,Slope})
        if (Pins->AddPin(FPCGPinProperties(Label,(Label==Ready || Label==Base || Label==Clear) ? EPCGDataType::Spatial : EPCGDataType::Point)).Label!=Label) return nullptr;
    Output->UpdateAfterSettingsChangeDuringCreation();

    auto* Ground=Node<UPCGGetLandscapeSettings>(G,0,0,TEXT("01 Landscape - Binh Minh"),[](auto* S)
    {
        S->ActorSelector.ActorFilter=EPCGActorFilter::AllWorldActors;
        S->ActorSelector.ActorSelection=EPCGActorSelection::ByClass;
        S->ActorSelector.ActorSelectionClass=ALandscape::StaticClass();
        S->ActorSelector.bMustOverlapSelf=true;
        S->bUnbounded=false;
        S->SamplingProperties.bGetHeightOnly=false;
        S->SamplingProperties.bGetLayerWeights=false;
        S->SamplingProperties.bSampleVirtualTextures=false;
    });
    auto* Samples=Node<UPCGSurfaceSamplerSettings>(G,330,0,TEXT("02 Sample 80 x 60 m"),[](auto* S)
    {
        S->Seed=TileSeed;
        S->PointsPerSquaredMeter=3.f;
        S->PointExtents=FVector(12.);
        S->Looseness=1.f;
        S->bApplyDensityToPoints=false;
        S->bUnbounded=false;
    });
    auto* Above=Node<UPCGAttributeFilteringSettings>(G,680,0,TEXT("03 Height above sea +150 cm"),[](auto* S)
    {
        S->TargetAttribute.SetPointProperty(EPCGPointProperties::Position);
        S->TargetAttribute.GetExtraNamesMutable()={TEXT("Z")};
        S->Operator=EPCGAttributeFilterOperator::Greater;
        S->bUseConstantThreshold=true;
        S->AttributeTypes.DoubleValue=Height;
    });
    auto* Gentle=Node<UPCGAttributeFilteringSettings>(G,1050,0,TEXT("04 Normal Z above 0.72"),[](auto* S)
    {
        S->TargetAttribute.SetPointProperty(EPCGPointProperties::Rotation);
        S->TargetAttribute.GetExtraNamesMutable()={TEXT("Up"),TEXT("Z")};
        S->Operator=EPCGAttributeFilterOperator::Greater;
        S->bUseConstantThreshold=true;
        S->AttributeTypes.DoubleValue=MinUp;
    });
    auto* Paths=Node<UPCGGetSplineSettings>(G,0,540,TEXT("Trail - both branches"),[](auto* S)
    {
        S->ActorSelector.ActorFilter=EPCGActorFilter::AllWorldActors;
        S->ActorSelector.ActorSelection=EPCGActorSelection::ByTag;
        S->ActorSelector.ActorSelectionTag=TEXT("Trail");
        S->ActorSelector.bSelectMultiple=true;
        S->ActorSelector.bMustOverlapSelf=true;
    });
    auto* Along=Node<UPCGSplineSamplerSettings>(G,360,540,TEXT("Trail - sample every 10 cm"),[](auto* S)
    {
        S->SamplerParams.Mode=EPCGSplineSamplingMode::Distance;
        S->SamplerParams.DistanceIncrement=10.f;
        S->SamplerParams.bUnbounded=true;
    });
    auto* Band=Node<UPCGBoundsModifierSettings>(G,750,540,TEXT("Trail - 180 cm each side"),[](auto* S)
    {
        S->Mode=EPCGBoundsModifierMode::Set;
        S->BoundsMax=FVector(TrailHalfWidth,TrailHalfWidth,320.);
        S->BoundsMin=-S->BoundsMax;
        S->bAffectSteepness=true;
        S->Steepness=1.f;
    });
    auto* Masks=Node<UPCGLoadDataAssetSettings>(G,1020,-420,TEXT("Creek and existing obstacles"),[SiteData](auto* S)
    {
        S->Asset=SiteData;
        S->UpdateFromData();
    });
    auto Difference=[](UPCGDifferenceSettings* S)
    {
        S->Mode=EPCGDifferenceMode::Discrete;
        S->DensityFunction=EPCGDifferenceDensityFunction::Binary;
        S->bKeepZeroDensityPoints=false;
        S->bDiffMetadata=false;
    };
    auto* Dry=Node<UPCGDifferenceSettings>(G,1450,0,TEXT("05 Dry base - keep grass edge"),Difference);
    auto* Outside=Node<UPCGDifferenceSettings>(G,1820,0,TEXT("06 Exclude Trail"),Difference);
    auto* Free=Node<UPCGDifferenceSettings>(G,2160,0,TEXT("07 Clear existing blockers"),Difference);

    const FName In=PCGPinConstants::DefaultInputLabel, Out=PCGPinConstants::DefaultOutputLabel;
    const FName Pass=PCGPinConstants::DefaultInFilterLabel;
    bool Ok=true;
    auto Link=[&](UPCGNode* A,FName From,UPCGNode* B,FName To)
    {
        if (!G->AddEdge(A,From,B,To))
        {
            UE_LOG(LogTemp,Error,TEXT("OceanPCG: cannot connect %s.%s to %s.%s"),
                *A->GetName(),*From.ToString(),*B->GetName(),*To.ToString());
            Ok=false;
        }
    };
    Link(Ground,Out,Samples,TEXT("Surface"));
    Link(Samples,Out,Above,In);
    Link(Above,Pass,Gentle,In);
    Link(Paths,Out,Along,TEXT("Spline"));
    Link(Along,Out,Band,In);
    Link(Gentle,Pass,Dry,TEXT("Source"));
    Link(Masks,Channel,Dry,TEXT("Differences"));
    Link(Dry,Out,Outside,TEXT("Source"));
    Link(Band,Out,Outside,TEXT("Differences"));
    Link(Outside,Out,Free,TEXT("Source"));
    Link(Masks,Existing,Free,TEXT("Differences"));
    Link(Free,Out,Output,Ready);
    Link(Dry,Out,Output,Base);
    Link(Outside,Out,Output,Clear);
    Link(Band,Out,Output,Trail);
    // Keep external PCG data internal: directly exporting it as component output
    // would serialize metadata parent references across private packages.
    Link(Samples,Out,Output,Raw);
    Link(Above,Pass,Output,High);
    Link(Gentle,Pass,Output,Slope);
    return Ok && Store(G) ? G : nullptr;
}

bool Read(UPCGComponent* C, FSnapshot& Result)
{
    for (const FPCGTaggedData& Item : C->GetGeneratedGraphOutput().TaggedData)
    {
        const auto* Data=Cast<UPCGBasePointData>(Item.Data.Get());
        if (!Data) return false;
        auto& Layer=Result.FindOrAdd(Item.Pin);
        auto Transforms=Data->GetConstTransformValueRange();
        auto Min=Data->GetConstBoundsMinValueRange();
        auto Extents=Data->GetConstBoundsMaxValueRange();
        auto Seeds=Data->GetConstSeedValueRange();
        auto Density=Data->GetConstDensityValueRange();
        auto Entries=Data->GetConstMetadataEntryValueRange();
        const FPCGMetadataAttribute<FSoftObjectPath>* MeshAttr=nullptr;
        if (const UPCGMetadata* Meta=Data->ConstMetadata())
        {
            for (const TCHAR* Key : {TEXT("RockMesh"),TEXT("ForestMesh"),TEXT("UnderstoryMesh")})
            {
                if (const auto* Found=Meta->GetConstTypedAttribute<FSoftObjectPath>(Key))
                {
                    MeshAttr=Found;
                    break;
                }
            }
        }
        for (int32 I=0; I<Data->GetNumPoints(); ++I)
        {
            const FTransform& T=Transforms[I];
            if (!T.IsValid() || Density[I]<=0.f) return false;
            const FSoftObjectPath MeshPath=MeshAttr ? MeshAttr->GetValueFromItemKey(Entries[I]) : FSoftObjectPath();
            Layer.Add(T.GetLocation(), FSitePoint{T.GetRotation().GetUpVector(),Extents[I],Seeds[I],Min[I],T.GetScale3D(),T.GetRotation(),Density[I],MeshPath});
        }
    }
    // Independently re-read live game footprints for the collision audit.
    auto& Current=Result.Add(Existing);
    oceansurvey::VisitBlockers(FBox2D(FVector2D(Centre-Half),FVector2D(Centre+Half)),[&](FVector P,double R)
    {
        Current.Add(P,FSitePoint{FVector::UpVector,FVector(R),0});
    });
    for (FName Pin : {Raw,High,Slope,Base,Clear,Ready,Trail,Existing})
        if (!Result.Contains(Pin) || Result[Pin].IsEmpty())
        {
            UE_LOG(LogTemp,Error,TEXT("OceanPCG: missing output %s"),*Pin.ToString());
            return false;
        }
    return true;
}

bool Inspect(UWorld* World,const FSnapshot& Layers)
{
    TArray<TArray<FVector2D>> Paths;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("Trail"))) continue;
        auto* Line=It->FindComponentByClass<USplineComponent>();
        if (!Line || Line->GetNumberOfSplinePoints()<2) return false;
        auto& Polyline=Paths.AddDefaulted_GetRef();
        for (int32 I=0; I<Line->GetNumberOfSplinePoints(); ++I)
            Polyline.Add(FVector2D(Line->GetLocationAtSplinePoint(I,ESplineCoordinateSpace::World)));
    }
    if (Paths.Num()!=2) return false;
    auto Distance=[&](const FVector& P)
    {
        double D2=DBL_MAX;
        for (const auto& Line : Paths)
        for (int32 I=1; I<Line.Num(); ++I)
        {
            const FVector2D R=FVector2D(P)-Line[I-1], V=Line[I]-Line[I-1];
            double S=FMath::Clamp((R|V)/FMath::Max(V.SizeSquared(),1.e-10),0.,1.);
            D2=FMath::Min(D2,(R-S*V).SizeSquared());
        }
        return FMath::Sqrt(D2);
    };
    int32 Wrong=0,Wet=0,Encroached=0,Occupied=0,Edge=0;
    double Nearest=DBL_MAX;
    FString CSV=TEXT("x_cm,y_cm,z_cm,normal_z,seed,trail_cm,result\n");
    for (const auto& Pair : Layers[Raw])
    {
        const FVector P=Pair.Key;
        const FVector Delta=(P-Centre).GetAbs();
        const bool Elevated=P.Z>Height, Gentle=Elevated && Pair.Value.Up.Z>MinUp;
        const bool Dry=Layers[Base].Contains(P),Away=Layers[Clear].Contains(P),Free=Layers[Ready].Contains(P);
        if (Delta.X>Half.X || Delta.Y>Half.Y || Delta.Z>Half.Z ||
            Layers[High].Contains(P)!=Elevated || Layers[Slope].Contains(P)!=Gentle ||
            (Dry&&!Gentle) || (Away&&!Dry) || (Free&&!Away)) ++Wrong;
        const double D=Distance(P);
        if (Dry && creek::bank({P.X*.01,P.Y*.01})<0.) ++Wet;
        if (Dry && D>=140. && D<TrailHalfWidth) ++Edge;
        if (Away)
        {
            Nearest=FMath::Min(Nearest,D);
            if (D<TrailHalfWidth) ++Encroached;
        }
        if (Free)
        {
            for (const auto& Obstacle : Layers[Existing])
            {
                if (FVector::DistSquared2D(P,Obstacle.Key)<FMath::Square(Obstacle.Value.Extent.X))
                {
                    ++Occupied;
                    break;
                }
            }
        }
        const TCHAR* State=!Elevated ? TEXT("low") : !Gentle ? TEXT("slope") : !Dry ? TEXT("water") :
            !Away ? TEXT("trail") : !Free ? TEXT("obstacle") : TEXT("plantable");
        CSV+=FString::Printf(TEXT("%.6f,%.6f,%.6f,%.9f,%d,%.5f,%s\n"),P.X,P.Y,P.Z,Pair.Value.Up.Z,Pair.Value.Seed,D,State);
    }
    const FString Stats=FString::Printf(TEXT("raw=%d high=%d slope=%d grass=%d offTrail=%d plantable=%d blockers=%d ")
        TEXT("invalid=%d wet=%d nearTrail=%d occupied=%d grassEdge=%d nearestTrailCm=%.4f"),
        Layers[Raw].Num(),Layers[High].Num(),Layers[Slope].Num(),Layers[Base].Num(),Layers[Clear].Num(),
        Layers[Ready].Num(),Layers[Existing].Num(),Wrong,Wet,Encroached,Occupied,Edge,Nearest);
    UE_LOG(LogTemp,Display,TEXT("OceanPCG: %s"),*Stats);
    if (!FFileHelper::SaveStringToFile(CSV,*(Folder()/TEXT("samples.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) return false;
    return Wrong==0 && Wet==0 && Encroached==0 && Occupied==0 && Edge>0;
}

// Optional verification view. Draw only points from the executed graph; do not
// serialize this overlay, or any generated data, back into the source map.
bool Preview(UWorld* World,const FSnapshot& Layers,bool Close)
{
    const FString Package = Close ? TEXT("/Game/OceanDev/L_Task2_MasksDetail") : TEXT("/Game/OceanDev/L_Task2_Masks");
    if (FPaths::FileExists(FPackageName::LongPackageNameToFilename(Package,FPackageName::GetMapPackageExtension()))) return false;
    TActorIterator<ACameraActor> View(World);
    if (!View) return false;
    if (Close)
    {
        const FRotator Angle(-66.,-84.,0.);
        View->SetActorLocationAndRotation(FVector(-6350,-8220,400)-Angle.Vector()*7400.,Angle);
        View->GetCameraComponent()->SetFieldOfView(32.f);
    }

    auto* Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Light.M_Light"));
    if (!Ink) return false;
    auto* A=World->SpawnActor<AActor>();
    A->SetActorLabel(TEXT("Survey points - read only"));
    auto* Mesh=NewObject<UProceduralMeshComponent>(A);
    A->SetRootComponent(Mesh);
    A->AddInstanceComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetMaterial(0,Ink);
    Mesh->RegisterComponent();
    FProcMeshSection Dots;
    const FVector Right=View->GetActorRightVector(),Up=View->GetActorUpVector();
    for (const auto& Pair : Layers[Raw])
    {
        const FVector P=Pair.Key;
        const bool CanPlant=Layers[Ready].Contains(P);
        const FColor Color=CanPlant ? FColor(50,255,120) :
            Layers[Clear].Contains(P) ? FColor(240,40,14) :
            Layers[Base].Contains(P) ? FColor(255,184,0) :
            Layers[Slope].Contains(P) ? FColor(15,152,255) : FColor(48,50,61);
        const double Radius=(Close?4.:8.)*(CanPlant?1.:.85);
        const uint32 Start=Dots.ProcVertexBuffer.Num();
        for (int32 I=0; I<8; ++I)
        {
            const double Angle=UE_DOUBLE_PI*I*.25;
            auto& V=Dots.ProcVertexBuffer.AddDefaulted_GetRef();
            V.Position=P+FVector(0,0,15.)+Radius*(Right*FMath::Cos(Angle)+Up*FMath::Sin(Angle));
            V.Normal=-View->GetActorForwardVector();
            V.Color=Color;
            Dots.SectionLocalBox+=V.Position;
            if (I>1) Dots.ProcIndexBuffer.Append({Start,Start+I-1,Start+I});
        }
    }
    Mesh->SetProcMeshSection(0,Dots);
    return UEditorLoadingAndSavingUtils::SaveMap(World,Package);
}

bool Generate(UWorld* World,UPCGComponent* Component)
{
    auto* System=UPCGSubsystem::GetInstance(World);
    if (!System) return false;
    FWorldPartitionHelpers::FakeEngineTick(World);
    System->FlushCache();
    const auto Task=Component->GenerateLocalGetTaskId(true);
    if (Task==InvalidPCGTaskId) return false;
    double Deadline=FPlatformTime::Seconds()+90.;
    while (Component->IsGenerating() && FPlatformTime::Seconds()<Deadline)
    {
        FWorldPartitionHelpers::FakeEngineTick(World);
        FPlatformProcess::Sleep(.001f);
    }
    if (Component->IsGenerating()) return false;
    for (auto& Output : Component->GetGeneratedGraphOutput().TaggedData)
    {
        const auto* Data=Cast<UPCGBasePointData>(Output.Data.Get());
        UE_LOG(LogTemp,Display,TEXT("OceanPCG: %s %d points"),*Output.Pin.ToString(),Data?Data->GetNumPoints():-1);
    }
    return !Component->GetGeneratedGraphOutput().TaggedData.IsEmpty();
}

bool Run(bool Check, bool Review, bool Close, bool Install, bool Rocks, bool AddForest, bool Forest, bool AddUnderstory, bool Understory, bool InstallV16)
{
    UWorld* World=UEditorLoadingAndSavingUtils::LoadMap(File(Map));
    if (!World) return false;
    APCGVolume* Volume=nullptr;
    for (TActorIterator<APCGVolume> It(World); It; ++It)
    {
        if (Volume) return false;
        Volume=*It;
    }
    if (Check)
    {
        if (!Volume || !Volume->PCGComponent->GetGraph()) return false;
        auto* C=Volume->PCGComponent.Get();
        if (C->Seed!=TileSeed || C->GetGraph()->GetOutermost()->GetName()!=GraphName) return false;
        const FBox Bounds=C->GetGridBounds();
        if (!Bounds.GetCenter().Equals(Centre,.01) || !Bounds.GetExtent().Equals(Half,.01))
        {
            UE_LOG(LogTemp,Error,TEXT("Unexpected volume %s"),*Bounds.ToString());
            return false;
        }
        if (Install && !t0::Install(C->GetGraph())) return false;
        if (AddForest && !forest::Install(C->GetGraph())) return false;
        if (AddUnderstory)
        {
            if (!understory::Install(C->GetGraph())) return false;
            t0::SurveyLights(World);
        }
        if (InstallV16 && !t0::InstallV16Visuals(World)) return false;
        FSnapshot First,Second;
        if (!Generate(World,C) || !Read(C,First) || !Generate(World,C) || !Read(C,Second)) return false;
        for (const auto& Pair : First)
        {
            if (!Second.Contains(Pair.Key) || !Pair.Value.OrderIndependentCompareEqual(Second[Pair.Key]))
            {
                UE_LOG(LogTemp,Error,TEXT("OceanPCG: changed on second run: %s"),*Pair.Key.ToString());
                return false;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("OceanPCG: same points, transforms, meshes and seeds on both runs"));
        if (!Inspect(World,First)) return false;
        if ((Install || Rocks || First.Contains(TEXT("RockExclusionMask"))) && !t0::Audit(World,C,Second)) return false;
        if ((AddForest || Forest || First.Contains(TEXT("Bamboo"))) && !forest::Audit(World,C,Second)) return false;
        if ((AddUnderstory || Understory || First.Contains(TEXT("Understory"))) && !understory::Audit(World,C,Second)) return false;
        if (Install || AddForest || AddUnderstory || InstallV16)
        {
            if (!InstallV16) t0::SurveyLights(World);
            if (!UEditorLoadingAndSavingUtils::SaveMap(World,Map)) return false;
        }
        if (Review && Understory) return understory::Preview(World,First,Close);
        if (Review && Forest) return forest::Preview(World,First,Close);
        if (Review) return Rocks ? t0::PreviewRocks(World,First,Close) : Preview(World,First,Close);
        return true;
    }
    if (Volume) return false;
    UPCGDataAsset* SiteData=Site();
    UPCGGraph* G=SiteData?Build(SiteData):nullptr;
    if (!G) return false;
    Volume=World->SpawnActor<APCGVolume>(Centre,FRotator::ZeroRotator);
    if (!Volume) return false;
    Volume->SetActorLabel(TEXT("Binh Minh - PCG Survey 80x60 m"));
    auto* Builder=NewObject<UCubeBuilder>();
    Builder->X=Half.X*2;
    Builder->Y=Half.Y*2;
    Builder->Z=Half.Z*2;
    UActorFactory::CreateBrushForVolumeActor(Volume,Builder);
    Volume->SetActorLocation(Centre);
    UPCGComponent* Component=Volume->PCGComponent;
    Component->SetIsPartitioned(false);
    Component->GenerationTrigger=EPCGComponentGenerationTrigger::GenerateOnDemand;
    Component->Seed=TileSeed;
    Component->SetGraph(G);
    Volume->MarkPackageDirty();
    return UEditorLoadingAndSavingUtils::SaveMap(World,Map);
}
}

UOceanPCGSurveyCommandlet::UOceanPCGSurveyCommandlet()
{
    IsEditor=true;
    IsClient=false;
    IsServer=false;
    LogToConsole=true;
}

int32 UOceanPCGSurveyCommandlet::Main(const FString& Params)
{
    IFileManager::Get().MakeDirectory(*oceanpcg::Folder(),true);
    if (auto* Fog=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog"))) Fog->Set(0,ECVF_SetByCode);
    const bool Review=FParse::Param(*Params,TEXT("Preview"));
    const bool Install=FParse::Param(*Params,TEXT("InstallRocks"));
    const bool Rocks=FParse::Param(*Params,TEXT("Rocks"));
    const bool AddForest=FParse::Param(*Params,TEXT("InstallForest"));
    const bool Forest=FParse::Param(*Params,TEXT("Forest"));
    const bool AddUnderstory=FParse::Param(*Params,TEXT("InstallUnderstory"));
    const bool Understory=FParse::Param(*Params,TEXT("Understory"));
    const bool InstallV16=FParse::Param(*Params,TEXT("InstallV16"));
    return oceanpcg::Run(InstallV16 || AddUnderstory || Understory || AddForest || Forest || Install || Rocks || Review || FParse::Param(*Params,TEXT("Verify")),
        Review,FParse::Param(*Params,TEXT("Close")),Install,Rocks,AddForest,Forest,AddUnderstory,Understory,InstallV16)?0:1;
}
