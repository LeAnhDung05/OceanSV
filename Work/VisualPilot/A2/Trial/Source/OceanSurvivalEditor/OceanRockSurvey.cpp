#include "OceanSurveyGraph.h"
#include "OceanSurvival/World/OceanRockFit.h"
#include "OceanSurvival/World/OceanTerrainReference.h"
#include "OceanSurvival/Core/Stream.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/RuntimeVirtualTextureComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SplineComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "VT/RuntimeVirtualTexture.h"
#include "VT/RuntimeVirtualTextureVolume.h"
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "EngineUtils.h"
#include "Landscape.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#include "FileHelpers.h"
#include "PCGComponent.h"
#include "PCGDataAsset.h"
#include "PCGInputOutputSettings.h"
#include "PCGPin.h"
#include "PCGSubgraph.h"
#include "Data/PCGPointData.h"
#include "Elements/PCGAttributeNoise.h"
#include "Elements/PCGCollapseElement.h"
#include "Elements/PCGBoundsModifier.h"
#include "Elements/PCGDensityFilter.h"
#include "Elements/PCGDifferenceElement.h"
#include "Elements/PCGSelfPruning.h"
#include "Elements/PCGStaticMeshSpawner.h"
#include "Elements/PCGTransformPoints.h"
#include "Elements/IO/PCGLoadAssetElement.h"
#include "MeshSelectors/PCGMeshSelectorByAttribute.h"

namespace oceanpcg::t0
{
constexpr TCHAR GraphPath[]=TEXT("/Game/OceanPCG/PCG_RockExclusion");
constexpr TCHAR RetainedPath[]=TEXT("/Game/OceanPCG/DA_BinhMinh_RetainedRocks");
const FName Legacy(TEXT("RetainedRocks")), Rocks(TEXT("Rocks")), Mask(TEXT("RockExclusionMask"));
const FName Available(TEXT("RockFree")), Selected(TEXT("RockCandidates")), Pruned(TEXT("RockPruned"));
constexpr double Padding=90.;

UStaticMesh* Grove(FName Key)
{
    return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/OceanGrove/SM_%s.SM_%s"),
        *Key.ToString(),*Key.ToString()));
}

bool Retained(TArray<FPCGPoint>& Points)
{
    const FBox2D Tile(FVector2D(Centre-Half),FVector2D(Centre+Half));
    TMap<FName,FBox> Cache;
    bool Ok=true;
    int32 Outside=0;
    oceansurvey::VisitRocks(Tile,[&](FName Name,FName Near,FName Far,const FTransform& T)
    {
        FBox Local(ForceInit);
        for (FName Key : {Name,Near,Far})
        {
            if (Key.IsNone()) continue;
            if (!Cache.Contains(Key))
            {
                UStaticMesh* Model=Grove(Key);
                if (!Model) { Ok=false; return; }
                Cache.Add(Key,Model->GetBoundingBox());
            }
            Local+=Cache[Key];
        }
        // Intersect in world space after expansion. Account for rotated corners.
        const FBox World=Local.ExpandBy(Padding/T.GetScale3D().X).TransformBy(T);
        if (!Tile.Intersect(FBox2D(FVector2D(World.Min),FVector2D(World.Max)))) return;
        if (!Tile.IsInsideOrOn(FVector2D(T.GetLocation()))) ++Outside;
        FPCGPoint& P=Points.Emplace_GetRef(T,1.f,-Points.Num()-1);
        P.BoundsMin=Local.Min;
        P.BoundsMax=Local.Max;
        P.Steepness=1.f;
    });
    UE_LOG(LogTemp,Display,TEXT("OceanPCG: retained %d rocks incl %d across survey boundary"),Points.Num(),Outside);
    return Ok;
}

UPCGDataAsset* LegacyAsset()
{
    if (FPaths::FileExists(File(RetainedPath))) return LoadObject<UPCGDataAsset>(nullptr,RetainedPath);
    auto* Asset=NewObject<UPCGDataAsset>(CreatePackage(RetainedPath),TEXT("DA_BinhMinh_RetainedRocks"),
        RF_Public|RF_Standalone|RF_Transactional);
    auto* Layer=NewObject<UPCGPointData>(Asset);
    if (!Retained(Layer->GetMutablePoints())) return nullptr;
    auto& Entry=Asset->Data.TaggedData.AddDefaulted_GetRef();
    Entry.Data=Layer;
    Entry.Pin=Legacy;
    return Store(Asset)?Asset:nullptr;
}

bool Pin(UPCGNode* N,FName Label,EPCGDataType Type)
{
    auto* IO=CastChecked<UPCGGraphInputOutputSettings>(N->GetSettings());
    return IO->AddPin(FPCGPinProperties(Label,Type)).Label==Label;
}

bool Wire(UPCGGraph* G,UPCGNode* A,FName From,UPCGNode* B,FName To)
{
    if (G->AddEdge(A,From,B,To)) return true;
    UE_LOG(LogTemp,Error,TEXT("OceanPCG: could not wire %s.%s to %s.%s"),
        *A->GetName(),*From.ToString(),*B->GetName(),*To.ToString());
    return false;
}

UPCGGraph* Subgraph()
{
    if (FPaths::FileExists(File(GraphPath))) return LoadObject<UPCGGraph>(nullptr,GraphPath);
    auto* Asset=LegacyAsset();
    if (!Asset) return nullptr;
    auto* G=NewObject<UPCGGraph>(CreatePackage(GraphPath),TEXT("PCG_RockExclusion"),
        RF_Public|RF_Standalone|RF_Transactional);
    auto* Input=G->GetInputNode();
    auto* Output=G->GetOutputNode();
    Input->SetNodePosition(-640,300);
    Output->SetNodePosition(2900,220);
    if (!Pin(Input,Ready,EPCGDataType::Spatial)) return nullptr;
    for (FName Label : {Channel,Existing,Trail}) if (!Pin(Input,Label)) return nullptr;
    for (FName Label : {Rocks,Mask,Selected,Pruned}) if (!Pin(Output,Label)) return nullptr;
    Input->UpdateAfterSettingsChangeDuringCreation();
    Output->UpdateAfterSettingsChangeDuringCreation();
    auto* Points=Node<UPCGCollapseSettings>(G,-255,0,TEXT("To Point"),[](auto*){});
    auto* Noise=Node<UPCGAttributeNoiseSettings>(G,0,0,TEXT("01 Randomise density"),[](auto* S)
    {
        S->InputSource.SetPointProperty(EPCGPointProperties::Density);
        S->OutputTarget.SetPointProperty(EPCGPointProperties::Density);
        S->Mode=EPCGAttributeNoiseMode::Set;
        S->Seed=TileSeed+1;
    });
    auto* Dense=Node<UPCGDensityFilterSettings>(G,325,0,TEXT("02 Density 0.92 - 1.00"),[](auto* S)
    {
        S->LowerBound=.92f;
        S->UpperBound=1.f;
    });
    auto* Box=Node<UPCGBoundsModifierSettings>(G,660,0,TEXT("03 Half spacing 200 cm"),[](auto* S)
    {
        S->Mode=EPCGBoundsModifierMode::Set;
        S->BoundsMin=FVector(-200.);
        S->BoundsMax=FVector(200.);
        S->bAffectSteepness=true;
        S->Steepness=1.f;
    });
    auto* Cull=Node<UPCGSelfPruningSettings>(G,990,0,TEXT("04 Prune 400 cm"),[](auto* S)
    {
        S->Parameters.PruningType=EPCGSelfPruningType::AllEqual;
        S->Parameters.bRandomizedPruning=true;
    });
    auto* Turn=Node<UPCGTransformPointsSettings>(G,1310,0,TEXT("05 Yaw and scale"),[](auto* S)
    {
        S->Seed=TileSeed+2;
        S->bAbsoluteRotation=true;
        S->RotationMax=FRotator(0,360,0);
        S->bAbsoluteScale=true;
        S->bUniformScale=true;
        S->ScaleMin=FVector(.7);
        S->ScaleMax=FVector(1.8);
    });
    auto* Kept=Node<UPCGLoadDataAssetSettings>(G,1270,495,TEXT("Retained and adjacent rocks"),[Asset](auto* S)
    {
        S->Asset=Asset;
        S->UpdateFromData();
    });
    TArray<TObjectPtr<UStaticMesh>> Models;
    for (FName Name : {FName("Boulder"),FName("Crag"),FName("MossSlab")})
    {
        auto* Mesh=Grove(Name);
        if (!Mesh) return nullptr;
        Models.Add(Mesh);
    }
    auto* Fit=Node<UOceanRockFitSettings>(G,1720,170,TEXT("06 Fit mesh - sink 20 to 50 cm"),
        [&](auto* S){ S->Meshes=Models; });
    auto* Grow=Node<UPCGBoundsModifierSettings>(G,2270,380,TEXT("07 Margin 90 world cm"),[](auto* S)
    {
        S->Mode=EPCGBoundsModifierMode::Translate;
        S->BoundsMin=FVector(-Padding);
        S->BoundsMax=FVector(Padding);
    });
    auto* Spawn=Node<UPCGStaticMeshSpawnerSettings>(G,2260,-160,TEXT("T0 - spawn new rocks only"),[](auto* S)
    {
        S->SetMeshSelectorType(UPCGMeshSelectorByAttribute::StaticClass());
        auto* Selector=CastChecked<UPCGMeshSelectorByAttribute>(S->MeshSelectorParameters);
        Selector->AttributeName=TEXT("RockMesh");
        auto& Desc=Selector->TemplateDescriptor;
        Desc.bCastShadow=true;
        Desc.bUseDefaultCollision=false;
        Desc.BodyInstance.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Desc.OverrideMaterials.Add(TSoftObjectPtr<UMaterialInterface>(
            FSoftObjectPath(TEXT("/Game/OceanMaterials/M_Tropics15.M_Tropics15"))));
        Desc.ComponentTags.Add(TEXT("OceanT0"));
    });

    const FName In=PCGPinConstants::DefaultInputLabel, Out=PCGPinConstants::DefaultOutputLabel;
    if (!Wire(G,Input,Ready,Points,In) || !Wire(G,Points,Out,Noise,In) || !Wire(G,Noise,Out,Dense,In) ||
        !Wire(G,Dense,Out,Box,In) || !Wire(G,Box,Out,Cull,In) ||
        !Wire(G,Cull,Out,Turn,In) || !Wire(G,Turn,Out,Fit,In) ||
        !Wire(G,Kept,Legacy,Fit,Legacy) || !Wire(G,Fit,Rocks,Spawn,In) ||
        !Wire(G,Fit,TEXT("RockBounds"),Grow,In) || !Wire(G,Grow,Out,Output,Mask) ||
        !Wire(G,Fit,Rocks,Output,Rocks) || !Wire(G,Dense,Out,Output,Selected) ||
        !Wire(G,Cull,Out,Output,Pruned)) return nullptr;
    for (FName Label : {Channel,Existing,Trail}) if (!Wire(G,Input,Label,Fit,Label)) return nullptr;
    return Store(G)?G:nullptr;
}

bool Install(UPCGGraph* G)
{
    auto* Output=G->GetOutputNode();
    if (Output->GetInputPin(Mask)) return true;
    UPCGNode *Free=nullptr,*Band=nullptr,*Site=nullptr;
    for (auto* N : G->GetNodes())
    {
        const FName Title=N->GetAuthoredTitleName();
        if (Title==TEXT("07 Clear existing blockers")) Free=N;
        if (Title==TEXT("Trail - 180 cm each side")) Band=N;
        if (Title==TEXT("Creek and existing obstacles")) Site=N;
    }
    if (!Free || !Band || !Site) return false;
    auto* Sub=Subgraph();
    if (!Sub) return false;
    auto* Scatter=Node<UPCGSubgraphSettings>(G,2550,430,TEXT("08 T0 - rocks and footprints"),
        [Sub](auto* S){ S->SetSubgraph(Sub); });
    auto* Column=Node<UPCGBoundsModifierSettings>(G,3050,510,TEXT("Project footprints across slopes"),[](auto* S)
    {
        S->Mode=EPCGBoundsModifierMode::Include;
        S->BoundsMin=FVector(0,0,-6000);
        S->BoundsMax=FVector(0,0,6000);
    });
    auto* FreeSoil=Node<UPCGDifferenceSettings>(G,3490,330,TEXT("09 Rock-free planting sites"),[](auto* S)
    {
        S->Mode=EPCGDifferenceMode::Discrete;
        S->DensityFunction=EPCGDifferenceDensityFunction::Binary;
        S->bKeepZeroDensityPoints=false;
        S->bDiffMetadata=false;
    });
    Output->SetNodePosition(3950,0);
    if (!Pin(Output,Available,EPCGDataType::Spatial)) return false;
    for (FName Label : {Rocks,Mask,Selected,Pruned}) if (!Pin(Output,Label)) return false;
    Output->UpdateAfterSettingsChangeDuringCreation();
    const FName Out=PCGPinConstants::DefaultOutputLabel;
    if (!Wire(G,Free,Out,Scatter,Ready) || !Wire(G,Band,Out,Scatter,Trail) ||
        !Wire(G,Site,Existing,Scatter,Existing) || !Wire(G,Site,Channel,Scatter,Channel) ||
        !Wire(G,Scatter,Mask,Column,PCGPinConstants::DefaultInputLabel) ||
        !Wire(G,Column,Out,FreeSoil,TEXT("Differences")) ||
        !Wire(G,Free,Out,FreeSoil,TEXT("Source")) || !Wire(G,FreeSoil,Out,Output,Available)) return false;
    for (FName Label : {Rocks,Mask,Selected,Pruned}) if (!Wire(G,Scatter,Label,Output,Label)) return false;
    auto* Package=G->GetOutermost();
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    return UPackage::SavePackage(Package,G,*File(GraphName),Args);
}
template<class Predicate>
const FPoints::ElementType* Lookup(const FPoints& Points,Predicate Matches)
{
    for (const auto& Entry : Points) if (Matches(Entry)) return &Entry;
    return nullptr;
}

bool Audit(UWorld* World,UPCGComponent* C,const FSnapshot& Layers)
{
    for (FName Label : {Rocks,Mask,Available,Selected,Pruned})
        if (!Layers.Contains(Label) || Layers[Label].IsEmpty()) return false;
    const auto& Spawned=Layers[Rocks];
    const auto& Exclusion=Layers[Mask];
    TArray<FPCGPoint> Old;
    if (!Retained(Old) || Old.Num()+Spawned.Num()!=Exclusion.Num()) return false;
    int32 Errors=0,Leaks=0;
    auto TestBox=[&](const FTransform& T,const FBox& Local)
    {
        const FSitePoint* B=Exclusion.Find(T.GetLocation());
        if (!B || !B->Rotation.Equals(T.GetRotation(),.0001) || !B->Scale.Equals(FVector(1.),.001) ||
            !B->Min.Equals(Local.Min*T.GetScale3D()-FVector(Padding),.01) ||
            !B->Extent.Equals(Local.Max*T.GetScale3D()+FVector(Padding),.01)) ++Errors;
    };
    for (const auto& P : Old) TestBox(P.Transform,FBox(P.BoundsMin,P.BoundsMax));
    for (const auto& P : Layers[Selected])
        if (!Layers[Ready].Contains(P.Key) || P.Value.Density<.92f || P.Value.Density>1.f) ++Errors;
    for (const auto& P : Layers[Pruned])
        if (!Layers[Selected].Contains(P.Key)) ++Errors;
    for (const auto& P : Layers[Available])
    {
        if (!Layers[Ready].Contains(P.Key)) ++Errors;
        for (const auto& B : Exclusion)
        {
            const FVector V=B.Value.Rotation.UnrotateVector(P.Key-B.Key);
            if (V.X>=B.Value.Min.X && V.X<=B.Value.Extent.X && V.Y>=B.Value.Min.Y && V.Y<=B.Value.Extent.Y)
            {
                ++Leaks;
                break;
            }
        }
    }

    TArray<FVector2D> TrailChecks;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("Trail"))) continue;
        const auto* Line=It->FindComponentByClass<USplineComponent>();
        if (!Line) return false;
        for (int32 I=0; I<=FMath::CeilToInt(Line->GetSplineLength()); ++I)
            TrailChecks.Emplace(Line->GetLocationAtDistanceAlongSpline(I,ESplineCoordinateSpace::World));
    }
    TArray<UInstancedStaticMeshComponent*> Groups;
    C->GetOwner()->GetComponents(Groups);
    TSet<FVector> Found;
    int32 Samples=0,Hidden=0,Floating=0;
    double Nearest=DBL_MAX,TrailGap=DBL_MAX,BankGap=DBL_MAX;
    FString CSV=TEXT("mesh,x_cm,y_cm,z_cm,yaw_deg,scale,density,sink_cm,top_cm,spacing_cm,trail_cm,bank_y_cm,seed,lowest_cm,highest_cm\n");
    for (auto* Group : Groups)
    {
        if (!Group->GetInstanceCount() || !Group->ComponentHasTag(TEXT("OceanT0"))) continue;
        UStaticMesh* Mesh=Group->GetStaticMesh();
        if (!Mesh) return false;
        UE_LOG(LogTemp,Display,TEXT("OceanPCG: %d instances of %s, collision=%d"),
            Group->GetInstanceCount(),*Mesh->GetName(),int(Group->GetCollisionEnabled()));
        if (Group->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) ++Errors;
        const FBox Local=Mesh->GetBoundingBox();
        const FMeshDescription* Geometry=Mesh->GetMeshDescription(0);
        if (!Geometry) return false;
        for (int32 I=0; I<Group->GetInstanceCount(); ++I)
        {
            FTransform Instance;
            if (!Group->GetInstanceTransform(I,Instance,true)) return false;
            const auto* Match=Lookup(Spawned,[&](const auto& E){ return E.Key.Equals(Instance.GetLocation(),.02); });
            if (!Match || Found.Contains(Match->Key)) return false;
            const FVector P=Match->Key;
            Found.Add(P);
            const auto& Info=Match->Value;
            const double Scale=Info.Scale.X;
            FTransform T(Info.Rotation,P,Info.Scale);
            if (!Instance.Equals(T,.001) || Scale<.7-1.e-5 || Scale>1.8+1.e-5 ||
                !Info.Scale.Equals(FVector(Scale),.00001) || !Info.Up.Equals(FVector::UpVector,.0001) ||
                !Info.Min.Equals(Local.Min,.01) || !Info.Extent.Equals(Local.Max,.01)) ++Errors;
            TestBox(T,Local);
            // Sample the actual mesh against collision, independently of pivot,
            // imported bounds and the PCG surface interpolation at the centre.
            double Low=DBL_MAX,HighPoint=-DBL_MAX;
            for (FVertexID Vertex : Geometry->Vertices().GetElementIDs())
            {
                const FVector V=T.TransformPosition(FVector(Geometry->GetVertexPosition(Vertex)));
                FHitResult Hit;
                if (!World->LineTraceSingleByChannel(Hit,FVector(V.X,V.Y,7500),FVector(V.X,V.Y,-1500),
                    ECC_Visibility) || !Cast<ALandscape>(Hit.GetActor())) return false;
                Low=FMath::Min(Low,V.Z-Hit.ImpactPoint.Z);
                HighPoint=FMath::Max(HighPoint,V.Z-Hit.ImpactPoint.Z);
                ++Samples;
            }
            Hidden+=HighPoint<=0.;
            Floating+=Low>=0.;

            const auto* Ground=Lookup(Layers[Pruned],[&](const auto& E){
                return E.Key.X==P.X && E.Key.Y==P.Y && E.Value.Seed==Info.Seed;
            });
            if (!Ground) return false;
            const double Sink=Ground->Key.Z-P.Z;
            const double Top=Local.Max.Z*Scale-Sink;
            if (Sink<19.999 || Sink>50.001 || Top<9.999) ++Errors;
            double Gap=DBL_MAX,Walk=DBL_MAX,Water=DBL_MAX;
            const FBox W=Local.TransformBy(T);
            const FBox2D Rect(FVector2D(W.Min),FVector2D(W.Max));
            for (const auto& Other : Spawned)
                if (Other.Key!=P) Gap=FMath::Min(Gap,FVector::Dist2D(P,Other.Key));
            for (const auto& Q : TrailChecks)
                Walk=FMath::Min(Walk,Rect.ComputeSquaredDistanceToPoint(Q));
            Walk=FMath::Sqrt(Walk);
            for (double X=W.Min.X; X<=W.Max.X; X+=1.)
            {
                const double S=-X*.01,Y=creek::axis(S)*100.;
                Water=FMath::Min(Water,FMath::Max(W.Min.Y-Y,Y-W.Max.Y)-100.*creek::width(S));
            }
            const FBox2D Unturned(FVector2D(Local.Min)*Scale,FVector2D(Local.Max)*Scale);
            for (const auto& Item : Layers[Existing])
            {
                const FVector2D Q(T.GetRotation().UnrotateVector(Item.Key-P));
                if (Unturned.ComputeSquaredDistanceToPoint(Q)<=FMath::Square(Item.Value.Extent.X)) ++Errors;
            }
            for (const auto& Item : Old)
            {
                const FBox L(Item.BoundsMin,Item.BoundsMax);
                if (!W.Intersect(L.TransformBy(Item.Transform))) continue;
                // Independently check the two boxes in each other's local frames.
                const FBox InOld=Local.TransformBy(T.GetRelativeTransform(Item.Transform));
                const FBox InNew=L.TransformBy(Item.Transform.GetRelativeTransform(T));
                if (L.Intersect(InOld) && Local.Intersect(InNew)) ++Errors;
            }
            if (Walk<=TrailHalfWidth || Gap<400. || Water<=0.) ++Errors;
            Nearest=FMath::Min(Gap,Nearest);
            TrailGap=FMath::Min(Walk,TrailGap);
            BankGap=FMath::Min(Water,BankGap);
            CSV+=FString::Printf(TEXT("%s,%.4f,%.4f,%.4f,%.3f,%.5f,%.5f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%.3f,%.3f\n"),
                *Mesh->GetName(),P.X,P.Y,P.Z,FRotator::ClampAxis(Info.Rotation.Rotator().Yaw),
                Scale,Info.Density,Sink,Top,Gap,Walk,Water,Info.Seed,Low,HighPoint);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("OceanPCG: T0 instances=%d expected=%d errors=%d leaks=%d minXY=%.3f trail=%.3f bankY=%.3f"),
        Found.Num(),Spawned.Num(),Errors,Leaks,Nearest,TrailGap,BankGap);
    UE_LOG(LogTemp,Display,TEXT("OceanPCG: vertex traces=%d buried=%d floating=%d"),Samples,Hidden,Floating);
    const FString Directory=FPaths::ProjectSavedDir()/TEXT("Task3");
    IFileManager::Get().MakeDirectory(*Directory,true);
    return FFileHelper::SaveStringToFile(CSV,*(Directory/TEXT("rocks.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        && !Hidden && !Floating && !Errors && !Leaks && Found.Num()==Spawned.Num();
}
void SurveyLights(UWorld* World)
{
    bool Found=false;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("T0Lighting"))) continue;
        Found=true;
        if (auto* Light=It->FindComponentByClass<UDirectionalLightComponent>())
        {
            if (Light->CastShadows)
            {
                Light->ContactShadowLength=.06f;
                Light->ContactShadowLengthInWS=false;
                Light->MarkRenderStateDirty();
            }
        }
    }
    if (Found) return;
    for (bool Key : {true,false})
    {
        auto* Actor=World->SpawnActor<AActor>();
        Actor->Tags.Add(TEXT("T0Lighting"));
        Actor->SetActorLabel(Key?TEXT("T0 - sun"):TEXT("T0 - diffuse fill"));
        auto* Light=NewObject<UDirectionalLightComponent>(Actor);
        Actor->SetRootComponent(Light);
        Actor->AddInstanceComponent(Light);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetRelativeRotation(Key?FRotator(-43,122,0):FRotator(-35,-41,0));
        Light->SetIntensity(Key?7.8f:2.3f);
        Light->SetLightColor(Key?FLinearColor(1,.90,.74):FLinearColor(.68,.81,1.));
        Light->SetCastShadows(Key);
        Light->SetDynamicShadowDistanceMovableLight(32000.f);
        if (Key)
        {
            Light->ContactShadowLength=.06f;
            Light->ContactShadowLengthInWS=false;
        }
        Light->RegisterComponent();
    }
}

bool InstallV16Visuals(UWorld* World)
{
    auto* LandMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/OceanMaterials/M_Landscape_RVT.M_Landscape_RVT"));
    auto* RvtColor = LoadObject<URuntimeVirtualTexture>(nullptr, TEXT("/Game/OceanMaterials/RVT_Terrain_Color.RVT_Terrain_Color"));
    auto* RvtHeight = LoadObject<URuntimeVirtualTexture>(nullptr, TEXT("/Game/OceanMaterials/RVT_Terrain_Height.RVT_Terrain_Height"));
    auto* VolCloudMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/OceanMaterials/M_VolumetricCloud16.M_VolumetricCloud16"));
    if (!LandMat || !RvtColor || !RvtHeight)
    {
        UE_LOG(LogTemp, Error, TEXT("OceanV16: run OceanPrepare before -InstallV16"));
        return false;
    }

    TActorIterator<ALandscape> LandIt(World);
    ALandscape* Land = LandIt ? *LandIt : nullptr;
    if (!Land) return false;

    Land->LandscapeMaterial = LandMat;
    Land->RuntimeVirtualTextures.Reset();
    Land->RuntimeVirtualTextures.Add(RvtColor);
    Land->RuntimeVirtualTextures.Add(RvtHeight);
    Land->VirtualTextureRenderPassType = ERuntimeVirtualTextureMainPassType::Always;
    Land->MarkComponentsRenderStateDirty();

    // Remove any previously created RVT volumes or V16 atmosphere actor to keep idempotent.
    TArray<AActor*> ToDestroy;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (It->ActorHasTag(TEXT("T0RVTVolume")) || It->ActorHasTag(TEXT("T0AtmosphereV16")))
            ToDestroy.Add(*It);
    }
    for (AActor* A : ToDestroy) World->DestroyActor(A);

    // Spawn 2 ARuntimeVirtualTextureVolume actors covering the exact ALandscape bounds.
    const FBox LandBounds = Land->GetComponentsBoundingBox(true).ExpandBy(FVector(500., 500., 800.));
    auto SpawnRVTVol = [&](URuntimeVirtualTexture* RVT, const TCHAR* Label)
    {
        auto* Vol = World->SpawnActor<ARuntimeVirtualTextureVolume>(LandBounds.Min, FRotator::ZeroRotator);
        Vol->SetActorScale3D(LandBounds.GetSize());
        Vol->SetActorLabel(Label);
        Vol->Tags.AddUnique(TEXT("T0RVTVolume"));
        Vol->VirtualTextureComponent->SetVirtualTexture(RVT);
        Vol->VirtualTextureComponent->SetBoundsAlignActor(Land);
        Vol->VirtualTextureComponent->MarkRenderStateDirty();
    };
    SpawnRVTVol(RvtColor, TEXT("RVT Volume - Terrain Color"));
    SpawnRVTVol(RvtHeight, TEXT("RVT Volume - Terrain Height"));

    // Upgrade T0Lighting directional sun for SkyAtmosphere + Volumetric Cloud Shadows + Contact Shadows
    SurveyLights(World);
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("T0Lighting"))) continue;
        if (auto* Light = It->FindComponentByClass<UDirectionalLightComponent>())
        {
            if (Light->CastShadows)
            {
                Light->SetAtmosphereSunLight(true);
                Light->SetIntensity(9.5f);
                Light->SetLightColor(FLinearColor(1.f, .94f, .84f));
                Light->ContactShadowLength = .06f;
                Light->ContactShadowLengthInWS = false;
                Light->SetLightSourceAngle(.65f);
                Light->bCastCloudShadows = true;
                Light->CloudShadowStrength = .60f;
                Light->SetCastVolumetricShadow(true);
                Light->SetVolumetricScatteringIntensity(2.4f);
                Light->MarkRenderStateDirty();
            }
            else
            {
                // SkyLight + Lumen GI now supply natural indirect sky bounce instead of flat fill light
                Light->SetIntensity(0.25f);
                Light->MarkRenderStateDirty();
            }
        }
    }

    // Spawn UE5 SkyAtmosphere + SkyLight + VolumetricClouds + VolumetricFog + Lumen PostProcess
    auto* Env = World->SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator);
    Env->SetActorLabel(TEXT("T0 - UE5 Atmosphere & Lumen"));
    Env->Tags.AddUnique(TEXT("T0Lighting"));
    Env->Tags.AddUnique(TEXT("T0AtmosphereV16"));
    auto* Root = NewObject<USceneComponent>(Env, TEXT("EnvRoot"));
    Env->SetRootComponent(Root);
    Env->AddInstanceComponent(Root);
    Root->RegisterComponent();

    auto* Sky = NewObject<USkyAtmosphereComponent>(Env, TEXT("SkyAtmosphere"));
    Sky->SetupAttachment(Root);
    Sky->MultiScatteringFactor = 1.25f;
    Sky->RayleighScatteringScale = .033f;
    Sky->MieScatteringScale = .0028f;
    Sky->MieAnisotropy = .80f;
    Sky->AerialPespectiveViewDistanceScale = .92f;
    Sky->GroundAlbedo = FColor(48, 128, 152);
    Env->AddInstanceComponent(Sky);
    Sky->RegisterComponent();

    auto* SkyLight = NewObject<USkyLightComponent>(Env, TEXT("SkyLight"));
    SkyLight->SetupAttachment(Root);
    SkyLight->SetMobility(EComponentMobility::Movable);
    SkyLight->SetRealTimeCaptureEnabled(true);
    SkyLight->bLowerHemisphereIsBlack = false;
    SkyLight->SetLowerHemisphereColor(FLinearColor(.075f, .115f, .110f));
    SkyLight->SetIntensity(1.48f);
    Env->AddInstanceComponent(SkyLight);
    SkyLight->RegisterComponent();

    if (VolCloudMat)
    {
        auto* Clouds = NewObject<UVolumetricCloudComponent>(Env, TEXT("VolumetricClouds"));
        Clouds->SetupAttachment(Root);
        Clouds->LayerBottomAltitude = 2.4f;
        Clouds->LayerHeight = 4.6f;
        Clouds->ViewSampleCountScale = 2.0f;
        Clouds->SkyLightCloudBottomOcclusion = .14f;
        Clouds->SetMaterial(VolCloudMat);
        Env->AddInstanceComponent(Clouds);
        Clouds->RegisterComponent();
    }

    auto* Fog = NewObject<UExponentialHeightFogComponent>(Env, TEXT("VolumetricFog"));
    Fog->SetupAttachment(Root);
    Fog->SetFogDensity(.010f);
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogDistance(9500.f);
    Fog->SetVolumetricFogScatteringDistribution(.80f);
    Env->AddInstanceComponent(Fog);
    Fog->RegisterComponent();

    auto* PP = NewObject<UPostProcessComponent>(Env, TEXT("LumenPostProcess"));
    PP->SetupAttachment(Root);
    PP->bUnbound = true;
    PP->bEnabled = true;
    PP->Priority = 10.f;
    PP->Settings.bOverride_DynamicGlobalIlluminationMethod = true;
    PP->Settings.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::Lumen;
    PP->Settings.bOverride_ReflectionMethod = true;
    PP->Settings.ReflectionMethod = EReflectionMethod::Lumen;
    PP->Settings.bOverride_LumenSkylightLeaking = true;
    PP->Settings.LumenSkylightLeaking = .09f;
    PP->Settings.bOverride_LumenDiffuseColorBoost = true;
    PP->Settings.LumenDiffuseColorBoost = 1.35f;
    PP->Settings.bOverride_IndirectLightingIntensity = true;
    PP->Settings.IndirectLightingIntensity = 1.35f;
    PP->Settings.bOverride_AutoExposureMethod = true;
    PP->Settings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
    PP->Settings.bOverride_AutoExposureMinBrightness = true;
    PP->Settings.AutoExposureMinBrightness = .42f;
    PP->Settings.bOverride_AutoExposureMaxBrightness = true;
    PP->Settings.AutoExposureMaxBrightness = 1.25f;
    PP->Settings.bOverride_AutoExposureBias = true;
    PP->Settings.AutoExposureBias = .24f;
    PP->Settings.bOverride_FilmSlope = true;
    PP->Settings.FilmSlope = .88f;
    PP->Settings.bOverride_FilmToe = true;
    PP->Settings.FilmToe = .50f;
    PP->Settings.bOverride_BloomIntensity = true;
    PP->Settings.BloomIntensity = .28f;
    Env->AddInstanceComponent(PP);
    PP->RegisterComponent();

    UE_LOG(LogTemp, Display, TEXT("OceanV16: installed M_Landscape_RVT, 2 RVT volumes, VolumetricClouds & Lumen on L_BinhMinh_PCG_Test"));
    return true;
}

bool GamePreview(UWorld* World,const FString& Package)
{
    // Separate photographic preview: keep the PCG instances, let the
    // existing OceanStills pawn supply the archipelago terrain, RVT and environment.
    for (TActorIterator<AActor> It(World); It; ++It)
        if (It->IsA<ALandscape>() || It->ActorHasTag(TEXT("T0Lighting")) || It->ActorHasTag(TEXT("T0RVTVolume")))
            It->SetActorHiddenInGame(true);
    for (TActorIterator<ACameraActor> It(World); It; ++It)
        if (auto* Auto=FindFProperty<FByteProperty>(ACameraActor::StaticClass(),TEXT("AutoActivateForPlayer")))
            Auto->SetPropertyValue_InContainer(*It,static_cast<uint8>(EAutoReceiveInput::Disabled));
    World->GetWorldSettings()->DefaultGameMode=LoadClass<AGameModeBase>(nullptr,TEXT("/Script/OceanSurvival.OceanGameMode"));
    if (!World->GetWorldSettings()->DefaultGameMode) return false;
    return UEditorLoadingAndSavingUtils::SaveMap(World,Package);
}

bool PreviewRocks(UWorld* World,const FSnapshot& Layers,bool Close)
{
    const FString Package=Close?TEXT("/Game/OceanDev/L_Task3_RocksDetail"):TEXT("/Game/OceanDev/L_Task3_Rocks");
    if (FPaths::FileExists(FPackageName::LongPackageNameToFilename(Package,FPackageName::GetMapPackageExtension()))) return false;
    if (Close)
    {
        return GamePreview(World,Package);
    }
    else
    {
        SurveyLights(World);
        auto* Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Light.M_Light"));
        TActorIterator<ACameraActor> View(World);
        if (!Ink || !View) return false;
        auto* Actor=World->SpawnActor<AActor>();
        auto* Mesh=NewObject<UProceduralMeshComponent>(Actor);
        Actor->SetRootComponent(Mesh);
        Actor->AddInstanceComponent(Mesh);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetMaterial(0,Ink);
        Mesh->RegisterComponent();
        FProcMeshSection Marks;
        const FVector Right=View->GetActorRightVector(),Up=View->GetActorUpVector();
        auto Vertex=[&](FVector V,FColor Color)
        {
            auto& Vert=Marks.ProcVertexBuffer.AddDefaulted_GetRef();
            Vert.Position=V;
            Vert.Normal=-View->GetActorForwardVector();
            Vert.Color=Color;
            Marks.SectionLocalBox+=V;
        };
        for (const auto& Pair : Layers[Available])
        {
            const uint32 Start=Marks.ProcVertexBuffer.Num();
            for (int32 I=0; I<8; ++I)
            {
                const double A=UE_DOUBLE_PI*I*.25;
                Vertex(Pair.Key+FVector(0,0,14.)+7.*(Right*FMath::Cos(A)+Up*FMath::Sin(A)),FColor(55,255,153));
                if (I>1) Marks.ProcIndexBuffer.Append({Start,Start+I-1,Start+I});
            }
        }
        // Drape the real oriented mask of each new stone over the island.
        for (const auto& Pair : Layers[Rocks])
        {
            const auto& B=Layers[Mask][Pair.Key];
            const FVector C=(B.Min+B.Extent)*.5, R=(B.Extent-B.Min)*.5;
            const FVector2D Corners[]={{1,1},{-1,1},{-1,-1},{1,-1},{1,1}};
            for (int I=0;I<4;++I)
            for (int J=0;J<=48;++J)
            {
                const uint32 Start=Marks.ProcVertexBuffer.Num();
                const FVector XY(FMath::Lerp(Corners[I],Corners[I+1],J/48.),0.);
                for (double Expand : {-6.,6.})
                {
                    FVector At=Pair.Key+B.Rotation.RotateVector(C+XY*(R+FVector(Expand)));
                    At.Z=100.*oceansurvey::Metres(At.X*.01,At.Y*.01)+15.;
                    Vertex(At,FColor(255,184,39));
                }
                if (J) Marks.ProcIndexBuffer.Append({Start-2,Start,Start-1,Start,Start+1,Start-1});
            }
        }
        Mesh->SetProcMeshSection(0,Marks);
    }
    return UEditorLoadingAndSavingUtils::SaveMap(World,Package);
}
}
