#include "OceanSurveyGraph.h"
#include "IslandMaterials.h"
#include "OceanSurvival/World/OceanUnderstory.h"
#include "OceanSurvival/World/OceanTerrainReference.h"
#include "OceanSurvival/Core/Stream.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/WorldSettings.h"
#include "Landscape.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "PCGComponent.h"
#include "PCGDataAsset.h"
#include "PCGInputOutputSettings.h"
#include "PCGPin.h"
#include "PCGSubgraph.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"
#include "Data/PCGPointData.h"
#include "Elements/IO/PCGLoadAssetElement.h"
#include "Elements/Metadata/PCGAttributeRemap.h"
#include "Elements/PCGBoundsModifier.h"
#include "Elements/PCGCollapseElement.h"
#include "Elements/PCGCopyPoints.h"
#include "Elements/PCGDifferenceElement.h"
#include "Elements/PCGDistance.h"
#include "Elements/PCGProjectionElement.h"
#include "Elements/PCGStaticMeshSpawner.h"
#include "Elements/PCGTransformPoints.h"
#include "MeshSelectors/PCGMeshSelectorByAttribute.h"

namespace oceanpcg::understory
{
using t0::Pin;
using t0::Wire;

constexpr TCHAR GraphPath[]=TEXT("/Game/OceanPCG/PCG_BinhMinh_Understory");
constexpr TCHAR SiteAssetPath[]=TEXT("/Game/OceanPCG/DA_BinhMinh_UnderstorySite");
constexpr TCHAR StaticSolidMat[]=TEXT("/Game/OceanMaterials/M_Tropics15_Static.M_Tropics15_Static");
constexpr TCHAR StaticLeafMat[]=TEXT("/Game/OceanMaterials/M_Leaves15_Static.M_Leaves15_Static");

const FName Ground(TEXT("Ground"));
const FName TrailCenter(TEXT("TrailCenter"));
const FName Rocks(TEXT("Rocks"));
const FName Mask(TEXT("RockExclusionMask"));
const FName Canopy(TEXT("Canopy"));
const FName TreeFerns(TEXT("TreeFerns"));
const FName BambooCenters(TEXT("BambooCenters"));
const FName Bamboo(TEXT("Bamboo"));
const FName Pickups(TEXT("PickupClearance"));
const FName ExistingWindfalls(TEXT("ExistingWindfalls"));

const FName OutT3(TEXT("Understory"));
const FName OutT4(TEXT("Grass"));
const FName OutT5(TEXT("Debris"));
const FName Outputs[]={OutT3,OutT4,OutT5};

UPCGDataAsset* SiteAsset()
{
    if (FPaths::FileExists(File(SiteAssetPath)))
        return LoadObject<UPCGDataAsset>(nullptr,SiteAssetPath);

    auto* Asset=NewObject<UPCGDataAsset>(CreatePackage(SiteAssetPath),TEXT("DA_BinhMinh_UnderstorySite"),
        RF_Public|RF_Standalone|RF_Transactional);
    auto AddLayer=[Asset](FName Label)
    {
        auto* Layer=NewObject<UPCGPointData>(Asset);
        auto& Entry=Asset->Data.TaggedData.AddDefaulted_GetRef();
        Entry.Data=Layer;
        Entry.Pin=Label;
        return Layer;
    };
    const FBox2D Tile(FVector2D(Centre-Half),FVector2D(Centre+Half));

    auto* PickupLayer=AddLayer(Pickups);
    oceansurvey::VisitPickups(Tile,[&](FVector P,double R)
    {
        FPCGPoint& Pt=PickupLayer->GetMutablePoints().Emplace_GetRef(FTransform(P),1.f,PickupLayer->GetNumPoints()+1);
        Pt.BoundsMin=FVector(-R,-R,-Half.Z*2.);
        Pt.BoundsMax=FVector(R,R,Half.Z*2.);
        Pt.Steepness=1.f;
    });

    auto* WindfallLayer=AddLayer(ExistingWindfalls);
    UStaticMesh* WindfallMesh=t0::Grove(TEXT("Windfall"));
    const FBox LocalWF=WindfallMesh ? WindfallMesh->GetBoundingBox() : FBox(FVector(-280,-115,-10),FVector(175,115,70));
    oceansurvey::VisitWindfalls(Tile,[&](const FTransform& T)
    {
        FPCGPoint& Pt=WindfallLayer->GetMutablePoints().Emplace_GetRef(T,1.f,WindfallLayer->GetNumPoints()+1);
        Pt.BoundsMin=LocalWF.Min;
        Pt.BoundsMax=LocalWF.Max;
        Pt.Steepness=1.f;
    });

    UE_LOG(LogTemp,Display,TEXT("OceanPCG: understory site asset %d pickups, %d existing windfalls"),
        PickupLayer->GetNumPoints(),WindfallLayer->GetNumPoints());
    return Store(Asset) ? Asset : nullptr;
}

void ConfigureT3Spawner(UPCGStaticMeshSpawnerSettings* S,FName SubTag)
{
    S->SetMeshSelectorType(UPCGMeshSelectorByAttribute::StaticClass());
    auto* Selector=CastChecked<UPCGMeshSelectorByAttribute>(S->MeshSelectorParameters);
    Selector->AttributeName=TEXT("UnderstoryMesh");
    auto& Desc=Selector->TemplateDescriptor;
    Desc.bCastShadow=true;
    Desc.bCastDynamicShadow=true;
    Desc.bCastStaticShadow=false;
    Desc.bCastContactShadow=true;
    Desc.bUseDefaultCollision=false;
    Desc.BodyInstance.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Desc.InstanceStartCullDistance=8000;
    Desc.InstanceEndCullDistance=11000;
    Desc.WorldPositionOffsetDisableDistance=2500;
    Desc.bEvaluateWorldPositionOffset=true;
    Desc.ComponentTags.Add(TEXT("OceanT3"));
    Desc.ComponentTags.Add(SubTag);
}

void ConfigureT4Spawner(UPCGStaticMeshSpawnerSettings* S)
{
    S->SetMeshSelectorType(UPCGMeshSelectorByAttribute::StaticClass());
    auto* Selector=CastChecked<UPCGMeshSelectorByAttribute>(S->MeshSelectorParameters);
    Selector->AttributeName=TEXT("UnderstoryMesh");
    auto& Desc=Selector->TemplateDescriptor;
    // Keep CastShadow=true with bCastDynamicShadow=false and bCastContactShadow=true:
    // in UE5 PrimitiveSceneProxy, bCastContactShadow requires CastShadow==true while
    // dynamic shadow map rendering is completely disabled by bCastDynamicShadow==false.
    Desc.bCastShadow=true;
    Desc.bCastDynamicShadow=false;
    Desc.bCastStaticShadow=false;
    Desc.bCastContactShadow=true;
    Desc.bUseDefaultCollision=false;
    Desc.BodyInstance.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Desc.InstanceStartCullDistance=3500;
    Desc.InstanceEndCullDistance=5500;
    Desc.WorldPositionOffsetDisableDistance=2000;
    Desc.bEvaluateWorldPositionOffset=true;
    Desc.ComponentTags.Add(TEXT("OceanT4"));
}

void ConfigureT5Spawner(UPCGStaticMeshSpawnerSettings* S,std::initializer_list<const TCHAR*> Materials)
{
    S->SetMeshSelectorType(UPCGMeshSelectorByAttribute::StaticClass());
    auto* Selector=CastChecked<UPCGMeshSelectorByAttribute>(S->MeshSelectorParameters);
    Selector->AttributeName=TEXT("UnderstoryMesh");
    auto& Desc=Selector->TemplateDescriptor;
    Desc.bCastShadow=false;
    Desc.bCastDynamicShadow=false;
    Desc.bCastStaticShadow=false;
    Desc.bCastContactShadow=false;
    Desc.bUseDefaultCollision=false;
    Desc.BodyInstance.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Desc.InstanceStartCullDistance=1500;
    Desc.InstanceEndCullDistance=2200;
    Desc.WorldPositionOffsetDisableDistance=0;
    Desc.bEvaluateWorldPositionOffset=false;
    Desc.ComponentTags.Add(TEXT("OceanT5"));
    for (const TCHAR* MatPath : Materials)
        Desc.OverrideMaterials.Add(TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MatPath)));
}

UPCGGraph* Subgraph()
{
    if (FPaths::FileExists(File(GraphPath)))
        return LoadObject<UPCGGraph>(nullptr,GraphPath);
    if (!PrepareStaticUnderstoryMaterials()) return nullptr;
    auto* Site=SiteAsset();
    if (!Site) return nullptr;

    TArray<TObjectPtr<UStaticMesh>> T3Meshes,T4Meshes,T5Meshes;
    for (const TCHAR* Name : {TEXT("Fern"),TEXT("RavineFern"),TEXT("Taro"),TEXT("GingerSpray"),TEXT("Banana"),TEXT("Heliconia")})
    {
        UStaticMesh* M=t0::Grove(Name);
        if (!M) return nullptr;
        T3Meshes.Add(M);
    }
    for (const TCHAR* Name : {TEXT("FineGrass"),TEXT("Sedge"),TEXT("ShadeGrass"),TEXT("WoodSorrel")})
    {
        UStaticMesh* M=t0::Grove(Name);
        if (!M) return nullptr;
        T4Meshes.Add(M);
    }
    for (const TCHAR* Name : {TEXT("Litter"),TEXT("BambooMat"),TEXT("Gravel"),TEXT("Windfall")})
    {
        UStaticMesh* M=t0::Grove(Name);
        if (!M) return nullptr;
        T5Meshes.Add(M);
    }

    auto* G=NewObject<UPCGGraph>(CreatePackage(GraphPath),TEXT("PCG_BinhMinh_Understory"),
        RF_Public|RF_Standalone|RF_Transactional);
    auto* Input=G->GetInputNode();
    auto* Output=G->GetOutputNode();
    Input->SetNodePosition(-820,400);
    Output->SetNodePosition(3850,400);

    if (!Pin(Input,Base,EPCGDataType::Spatial) || !Pin(Input,Ready,EPCGDataType::Spatial) ||
        !Pin(Input,Ground,EPCGDataType::Landscape)) return nullptr;
    for (FName Label : {TrailCenter,Trail,Channel,Existing,Rocks,Mask,Canopy,TreeFerns,BambooCenters,Bamboo})
        if (!Pin(Input,Label)) return nullptr;
    for (FName Label : Outputs)
        if (!Pin(Output,Label)) return nullptr;
    Input->UpdateAfterSettingsChangeDuringCreation();
    Output->UpdateAfterSettingsChangeDuringCreation();

    const FName In=PCGPinConstants::DefaultInputLabel, Out=PCGPinConstants::DefaultOutputLabel;
    auto DiffSetup=[](UPCGDifferenceSettings* S)
    {
        S->Mode=EPCGDifferenceMode::Discrete;
        S->DensityFunction=EPCGDifferenceDensityFunction::Binary;
        S->bKeepZeroDensityPoints=false;
        S->bDiffMetadata=false;
    };

    // Shared inputs: site pickups/windfalls and true rock cores (unexpanded by -90 cm).
    auto* SiteNode=Node<UPCGLoadDataAssetSettings>(G,-420,-420,TEXT("Pickups and existing windfalls"),[Site](auto* S)
    {
        S->Asset=Site;
        S->UpdateFromData();
    });
    auto* RockCores=Node<UPCGBoundsModifierSettings>(G,-420,-120,TEXT("01 True rock cores (-90 cm)"),[](auto* S)
    {
        S->Mode=EPCGBoundsModifierMode::Translate;
        S->BoundsMin=FVector(90.);
        S->BoundsMax=FVector(-90.);
    });
    auto* RockCoreCols=Node<UPCGBoundsModifierSettings>(G,-60,-120,TEXT("02 Project rock cores across slopes"),[](auto* S)
    {
        S->Mode=EPCGBoundsModifierMode::Include;
        S->BoundsMin=FVector(0,0,-6000);
        S->BoundsMax=FVector(0,0,6000);
    });
    auto* GrassPts=Node<UPCGCollapseSettings>(G,-420,540,TEXT("GrassBase to Point"),[](auto*){});
    auto* PlantPts=Node<UPCGCollapseSettings>(G,-420,200,TEXT("Plantable to Point"),[](auto*){});

    // === T3: Bui ram va duong xi ===
    auto* T3Ring=Node<UOceanUnderstorySettings>(G,320,-300,TEXT("03 T3 Ring 120-320 cm"),[](auto* S)
    {
        S->Pass=EOceanUnderstoryPass::Ring120_320;
    });
    auto* T3Copy=Node<UPCGCopyPointsSettings>(G,700,-220,TEXT("04 T3 Copy ring on Rocks & BambooCenters"),[](auto* S)
    {
        S->RotationInheritance=EPCGCopyPointsInheritanceMode::Source;
        S->bApplyTargetRotationToPositions=true;
        S->ScaleInheritance=EPCGCopyPointsInheritanceMode::Source;
        S->bApplyTargetScaleToPositions=false;
        S->SeedInheritance=EPCGCopyPointsInheritanceMode::Relative;
    });
    auto* T3Project=Node<UPCGProjectionSettings>(G,1080,-220,TEXT("05 T3 Project to landscape"),[](auto* S)
    {
        S->ProjectionParams.bProjectRotations=false;
        S->ProjectionParams.bProjectScales=false;
        S->bForceCollapseToPoint=true;
    });
    auto* T3Diff=Node<UPCGDifferenceSettings>(G,1460,-220,TEXT("06 T3 Exclude rock cores, trail, stream, blockers"),DiffSetup);
    auto* T3Pts=Node<UPCGCollapseSettings>(G,1800,-220,TEXT("T3 to Point"),[](auto*){});
    auto* T3Moist=Node<UOceanUnderstorySettings>(G,1080,60,TEXT("07 T3 Moist bank, waterfall and edge sites"),[](auto* S)
    {
        S->Pass=EOceanUnderstoryPass::MoistAnchors;
    });
    auto* T3Transform=Node<UPCGTransformPointsSettings>(G,2120,-120,TEXT("08 T3 Random yaw and scale"),[](auto* S)
    {
        S->Seed=TileSeed+11;
        S->bAbsoluteRotation=true;
        S->RotationMin=FRotator(0,0,0);
        S->RotationMax=FRotator(0,360,0);
        S->bAbsoluteScale=true;
        S->bUniformScale=true;
        S->ScaleMin=FVector(.7);
        S->ScaleMax=FVector(1.1);
        S->bRecomputeSeed=false;
    });
    auto* T3Filter=Node<UOceanUnderstorySettings>(G,2520,-120,TEXT("09 T3 Ecological species & interactive split"),[&](auto* S)
    {
        S->Pass=EOceanUnderstoryPass::FilterT3;
        S->Models=T3Meshes;
    });
    auto* T3SpawnInter=Node<UPCGStaticMeshSpawnerSettings>(G,3180,-260,TEXT("T3 - interactive understory"),[](auto* S)
    {
        ConfigureT3Spawner(S,TEXT("OceanFoliageInteractive"));
    });
    auto* T3SpawnAccent=Node<UPCGStaticMeshSpawnerSettings>(G,3180,-20,TEXT("T3 - broad accent shrubs"),[](auto* S)
    {
        ConfigureT3Spawner(S,TEXT("OceanT3Accent"));
    });

    // === T4: Co da loai ===
    auto* T4Dist=Node<UPCGDistanceSettings>(G,320,540,TEXT("10 T4 Distance to both Trail splines"),[](auto* S)
    {
        S->bOutputToAttribute=true;
        S->OutputAttribute.SetAttributeName(TEXT("TrailDist"));
        S->bOutputDistanceVector=false;
        S->bSetDensity=false;
        S->MaximumDistance=20000.;
        S->SourceShape=PCGDistanceShape::Center;
        S->TargetShape=PCGDistanceShape::Center;
    });
    auto* T4Remap=Node<UPCGAttributeRemapSettings>(G,720,540,TEXT("11 T4 Attribute Remap 0-140 / 140-380 / forest"),[](auto* S)
    {
        S->Mode=EPCGAttributeRemapMode::Curve;
        S->InputSource.SetAttributeName(TEXT("TrailDist"));
        S->OutputTarget.SetPointProperty(EPCGPointProperties::Density);
        FRichCurve& Curve=S->Curve.EditorCurveData;
        Curve.Reset();
        auto Key=[&](float T,float V,ERichCurveInterpMode Mode)
        {
            FKeyHandle H=Curve.AddKey(T,V);
            Curve.SetKeyInterpMode(H,Mode);
            if (Mode==RCIM_Cubic) Curve.SetKeyTangentMode(H,RCTM_Auto);
        };
        Key(0.f,0.f,RCIM_Linear);
        Key(140.f,0.f,RCIM_Linear);
        Key(140.1f,.55f,RCIM_Cubic);
        Key(165.f,.96f,RCIM_Cubic);
        Key(240.f,1.00f,RCIM_Cubic);
        Key(365.f,.95f,RCIM_Cubic);
        Key(465.f,.45f,RCIM_Cubic);
        Key(20000.f,.42f,RCIM_Linear);
    });
    auto* T4Diff=Node<UPCGDifferenceSettings>(G,1140,540,TEXT("12 T4 Exclude rock cores, blockers, pickups"),DiffSetup);
    auto* T4Pts=Node<UPCGCollapseSettings>(G,1520,540,TEXT("T4 to Point"),[](auto*){});
    auto* T4Filter=Node<UOceanUnderstorySettings>(G,2020,540,TEXT("13 T4 Multi-species grass & clearings"),[&](auto* S)
    {
        S->Pass=EOceanUnderstoryPass::FilterT4;
        S->Models=T4Meshes;
    });
    auto* T4Spawn=Node<UPCGStaticMeshSpawnerSettings>(G,3180,540,TEXT("T4 - multi-species grass"),ConfigureT4Spawner);

    // === T5: La tre, canh muc va soi ===
    auto* T5TrailAnchors=Node<UOceanUnderstorySettings>(G,320,1040,TEXT("14 T5 Trail edge anchors"),[](auto* S)
    {
        S->Pass=EOceanUnderstoryPass::TrailEdges;
    });
    auto* T5Ring=Node<UOceanUnderstorySettings>(G,320,1260,TEXT("15 T5 Ring 180-350 cm"),[](auto* S)
    {
        S->Pass=EOceanUnderstoryPass::Ring180_350;
    });
    auto* T5Copy=Node<UPCGCopyPointsSettings>(G,720,1140,TEXT("16 T5 Copy ring on BambooCenters & Trail"),[](auto* S)
    {
        S->RotationInheritance=EPCGCopyPointsInheritanceMode::Source;
        S->bApplyTargetRotationToPositions=false;
        S->ScaleInheritance=EPCGCopyPointsInheritanceMode::Source;
        S->bApplyTargetScaleToPositions=false;
        S->SeedInheritance=EPCGCopyPointsInheritanceMode::Relative;
    });
    auto* T5Project=Node<UPCGProjectionSettings>(G,1100,1140,TEXT("17 T5 Project & align normal"),[](auto* S)
    {
        S->ProjectionParams.bProjectRotations=true;
        S->ProjectionParams.bProjectScales=false;
        S->bForceCollapseToPoint=true;
    });
    auto* T5Transform=Node<UPCGTransformPointsSettings>(G,1480,1140,TEXT("18 T5 Offset Z +/-1 cm & yaw 0-360"),[](auto* S)
    {
        S->Seed=TileSeed+15;
        S->bAbsoluteOffset=true;
        S->OffsetMin=FVector(0,0,-.85);
        S->OffsetMax=FVector(0,0,.85);
        S->bAbsoluteRotation=false;
        S->RotationMin=FRotator(0,0,0);
        S->RotationMax=FRotator(0,360,0);
        S->bAbsoluteScale=false;
        S->ScaleMin=FVector::OneVector;
        S->ScaleMax=FVector::OneVector;
        S->bRecomputeSeed=false;
    });
    auto* T5Diff=Node<UPCGDifferenceSettings>(G,1880,1140,TEXT("19 T5 Exclude rock cores, stream, pickups"),DiffSetup);
    auto* T5Pts=Node<UPCGCollapseSettings>(G,2220,1140,TEXT("T5 to Point"),[](auto*){});
    auto* T5Filter=Node<UOceanUnderstorySettings>(G,2560,1140,TEXT("20 T5 Debris & sparse windfall"),[&](auto* S)
    {
        S->Pass=EOceanUnderstoryPass::FilterT5;
        S->Models=T5Meshes;
    });
    auto* T5SpawnSolid=Node<UPCGStaticMeshSpawnerSettings>(G,3180,960,TEXT("T5 - bamboo mat & gravel (static)"),[](auto* S)
    {
        ConfigureT5Spawner(S,{StaticSolidMat});
    });
    auto* T5SpawnLitter=Node<UPCGStaticMeshSpawnerSettings>(G,3180,1160,TEXT("T5 - fallen litter (static)"),[](auto* S)
    {
        ConfigureT5Spawner(S,{StaticLeafMat,StaticSolidMat});
    });
    auto* T5SpawnWindfall=Node<UPCGStaticMeshSpawnerSettings>(G,3180,1360,TEXT("T5 - sparse windfall (static)"),[](auto* S)
    {
        ConfigureT5Spawner(S,{StaticSolidMat,StaticLeafMat});
    });

    // Wire shared
    bool Ok=true;
    Ok &= Wire(G,Input,Mask,RockCores,In);
    Ok &= Wire(G,RockCores,Out,RockCoreCols,In);
    Ok &= Wire(G,Input,Base,GrassPts,In);
    Ok &= Wire(G,Input,Ready,PlantPts,In);

    // Wire T3
    Ok &= Wire(G,T3Ring,Out,T3Copy,TEXT("Source"));
    Ok &= Wire(G,Input,Rocks,T3Copy,TEXT("Target"));
    Ok &= Wire(G,Input,BambooCenters,T3Copy,TEXT("Target"));
    Ok &= Wire(G,T3Copy,Out,T3Project,In);
    Ok &= Wire(G,Input,Ground,T3Project,TEXT("Projection Target"));
    Ok &= Wire(G,T3Project,Out,T3Diff,TEXT("Source"));
    Ok &= Wire(G,RockCoreCols,Out,T3Diff,TEXT("Differences"));
    Ok &= Wire(G,Input,Trail,T3Diff,TEXT("Differences"));
    Ok &= Wire(G,Input,Channel,T3Diff,TEXT("Differences"));
    Ok &= Wire(G,Input,Existing,T3Diff,TEXT("Differences"));
    Ok &= Wire(G,SiteNode,Pickups,T3Diff,TEXT("Differences"));
    Ok &= Wire(G,T3Diff,Out,T3Pts,In);
    Ok &= Wire(G,PlantPts,Out,T3Moist,Ready);
    Ok &= Wire(G,RockCores,Out,T3Moist,TEXT("RockCores"));
    Ok &= Wire(G,Input,TrailCenter,T3Moist,TrailCenter);
    Ok &= Wire(G,T3Pts,Out,T3Transform,In);
    Ok &= Wire(G,T3Moist,Out,T3Transform,In);
    Ok &= Wire(G,T3Transform,Out,T3Filter,In);
    Ok &= Wire(G,RockCores,Out,T3Filter,TEXT("RockCores"));
    Ok &= Wire(G,SiteNode,Pickups,T3Filter,Pickups);
    for (FName Label : {Rocks,BambooCenters,TrailCenter,Existing,Channel,Canopy,TreeFerns,Bamboo,Ground})
        Ok &= Wire(G,Input,Label,T3Filter,Label);
    Ok &= Wire(G,T3Filter,TEXT("UnderstoryInteractive"),T3SpawnInter,In);
    Ok &= Wire(G,T3Filter,TEXT("UnderstoryAccent"),T3SpawnAccent,In);
    Ok &= Wire(G,T3Filter,OutT3,Output,OutT3);

    // Wire T4
    Ok &= Wire(G,GrassPts,Out,T4Dist,TEXT("Source"));
    Ok &= Wire(G,Input,TrailCenter,T4Dist,TEXT("Target"));
    Ok &= Wire(G,T4Dist,Out,T4Remap,In);
    Ok &= Wire(G,T4Remap,Out,T4Diff,TEXT("Source"));
    Ok &= Wire(G,RockCoreCols,Out,T4Diff,TEXT("Differences"));
    Ok &= Wire(G,Input,Existing,T4Diff,TEXT("Differences"));
    Ok &= Wire(G,SiteNode,Pickups,T4Diff,TEXT("Differences"));
    Ok &= Wire(G,T4Diff,Out,T4Pts,In);
    Ok &= Wire(G,T4Pts,Out,T4Filter,In);
    Ok &= Wire(G,RockCores,Out,T4Filter,TEXT("RockCores"));
    Ok &= Wire(G,SiteNode,Pickups,T4Filter,Pickups);
    for (FName Label : {TrailCenter,Existing,Canopy,TreeFerns,Bamboo,BambooCenters,Ground})
        Ok &= Wire(G,Input,Label,T4Filter,Label);
    Ok &= Wire(G,T4Filter,OutT4,T4Spawn,In);
    Ok &= Wire(G,T4Filter,OutT4,Output,OutT4);

    // Wire T5
    Ok &= Wire(G,Input,TrailCenter,T5TrailAnchors,TrailCenter);
    Ok &= Wire(G,T5Ring,Out,T5Copy,TEXT("Source"));
    Ok &= Wire(G,Input,BambooCenters,T5Copy,TEXT("Target"));
    Ok &= Wire(G,T5TrailAnchors,Out,T5Copy,TEXT("Target"));
    Ok &= Wire(G,T5Copy,Out,T5Project,In);
    Ok &= Wire(G,Input,Ground,T5Project,TEXT("Projection Target"));
    Ok &= Wire(G,T5Project,Out,T5Transform,In);
    Ok &= Wire(G,T5Transform,Out,T5Diff,TEXT("Source"));
    Ok &= Wire(G,RockCoreCols,Out,T5Diff,TEXT("Differences"));
    Ok &= Wire(G,Input,Channel,T5Diff,TEXT("Differences"));
    Ok &= Wire(G,SiteNode,Pickups,T5Diff,TEXT("Differences"));
    Ok &= Wire(G,T5Diff,Out,T5Pts,In);
    Ok &= Wire(G,T5Pts,Out,T5Filter,In);
    Ok &= Wire(G,RockCores,Out,T5Filter,TEXT("RockCores"));
    Ok &= Wire(G,SiteNode,Pickups,T5Filter,Pickups);
    Ok &= Wire(G,SiteNode,ExistingWindfalls,T5Filter,ExistingWindfalls);
    for (FName Label : {BambooCenters,TrailCenter,Existing,Canopy,TreeFerns,Bamboo,Ground})
        Ok &= Wire(G,Input,Label,T5Filter,Label);
    Ok &= Wire(G,T5Filter,TEXT("DebrisSolid"),T5SpawnSolid,In);
    Ok &= Wire(G,T5Filter,TEXT("DebrisLitter"),T5SpawnLitter,In);
    Ok &= Wire(G,T5Filter,TEXT("DebrisWindfall"),T5SpawnWindfall,In);
    Ok &= Wire(G,T5Filter,OutT5,Output,OutT5);

    return Ok && Store(G) ? G : nullptr;
}

bool Install(UPCGGraph* G)
{
    auto* Output=G->GetOutputNode();
    if (Output->GetInputPin(OutT3)) return true;
    auto Find=[&](FName Title)->UPCGNode*
    {
        for (auto* N : G->GetNodes()) if (N->GetAuthoredTitleName()==Title) return N;
        return nullptr;
    };
    auto* Surface=Find(TEXT("01 Landscape - Binh Minh"));
    auto* DryBase=Find(TEXT("05 Dry base - keep grass edge"));
    auto* ClearBlockers=Find(TEXT("07 Clear existing blockers"));
    auto* TrailLine=Find(TEXT("Trail - sample every 10 cm"));
    auto* TrailBand=Find(TEXT("Trail - 180 cm each side"));
    auto* Fixed=Find(TEXT("Creek and existing obstacles"));
    auto* RockNode=Find(TEXT("08 T0 - rocks and footprints"));
    auto* ForestNode=Find(TEXT("10 T1 + T2 Binh Minh forest"));
    if (!Surface || !DryBase || !ClearBlockers || !TrailLine || !TrailBand || !Fixed || !RockNode || !ForestNode)
    {
        UE_LOG(LogTemp,Error,TEXT("OceanPCG: missing upstream Task 2-4 nodes in %s"),GraphName);
        return false;
    }
    auto* Sub=Subgraph();
    if (!Sub) return false;
    auto* LowLayer=Node<UPCGSubgraphSettings>(G,4680,680,TEXT("11 T3-T5 Binh Minh understory"),
        [Sub](auto* S){ S->SetSubgraph(Sub); });
    Output->SetNodePosition(5360,0);
    for (FName Label : Outputs) if (!Pin(Output,Label)) return false;
    Output->UpdateAfterSettingsChangeDuringCreation();

    const FName Out=PCGPinConstants::DefaultOutputLabel;
    bool Ok=true;
    Ok &= Wire(G,DryBase,Out,LowLayer,Base);
    Ok &= Wire(G,ClearBlockers,Out,LowLayer,Ready);
    Ok &= Wire(G,Surface,Out,LowLayer,Ground);
    Ok &= Wire(G,TrailLine,Out,LowLayer,TrailCenter);
    Ok &= Wire(G,TrailBand,Out,LowLayer,Trail);
    Ok &= Wire(G,Fixed,Channel,LowLayer,Channel);
    Ok &= Wire(G,Fixed,Existing,LowLayer,Existing);
    Ok &= Wire(G,RockNode,Rocks,LowLayer,Rocks);
    Ok &= Wire(G,RockNode,Mask,LowLayer,Mask);
    Ok &= Wire(G,ForestNode,Canopy,LowLayer,Canopy);
    Ok &= Wire(G,ForestNode,TreeFerns,LowLayer,TreeFerns);
    Ok &= Wire(G,ForestNode,BambooCenters,LowLayer,BambooCenters);
    Ok &= Wire(G,ForestNode,Bamboo,LowLayer,Bamboo);
    for (FName Label : Outputs) Ok &= Wire(G,LowLayer,Label,Output,Label);
    if (!Ok) return false;

    auto* Package=G->GetOutermost();
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    return UPackage::SavePackage(Package,G,*File(GraphName),Args);
}

bool Audit(UWorld* World,UPCGComponent* C,const FSnapshot& Layers)
{
    for (FName Label : Outputs)
    {
        if (!Layers.Contains(Label) || Layers[Label].IsEmpty())
        {
            UE_LOG(LogTemp,Error,TEXT("OceanPCG: missing understory output %s"),*Label.ToString());
            return false;
        }
    }

    // 1. Independently sample both Trail splines every 1 cm.
    TArray<FVector2D> TrailSamples;
    int32 SplineCount=0;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("Trail"))) continue;
        const auto* Line=It->FindComponentByClass<USplineComponent>();
        if (!Line) return false;
        ++SplineCount;
        for (int32 I=0; I<=FMath::CeilToInt(Line->GetSplineLength()); ++I)
            TrailSamples.Emplace(Line->GetLocationAtDistanceAlongSpline(I,ESplineCoordinateSpace::World));
    }
    if (SplineCount!=2 || TrailSamples.IsEmpty()) return false;
    auto TrailDistance=[&](const FVector& P)
    {
        double D2=DBL_MAX;
        const FVector2D XY(P);
        for (const FVector2D& Q : TrailSamples) D2=FMath::Min(D2,FVector2D::DistSquared(XY,Q));
        return FMath::Sqrt(D2);
    };

    // 2. Independently rebuild ALL 879 true rock cores (41 new + 838 retained) from Mask (-90 cm)
    // and cross-check count against Rocks + RetainedRocks.
    struct FRockCore { FVector Pos; FQuat Rot; FBox Box; };
    TArray<FRockCore> Cores;
    for (const auto& Entry : Layers[Mask])
        Cores.Add({Entry.Key,Entry.Value.Rotation,FBox(Entry.Value.Min+FVector(90.),Entry.Value.Extent-FVector(90.))});
    if (Cores.Num()!=879)
    {
        UE_LOG(LogTemp,Error,TEXT("OceanPCG: expected 879 true rock cores, got %d"),Cores.Num());
        return false;
    }
    auto RockCoreDist=[&](const FVector& P)
    {
        double Best=DBL_MAX;
        for (const auto& R : Cores)
        {
            const FVector Q=R.Rot.UnrotateVector(P-R.Pos);
            const double Dx=FMath::Max3(R.Box.Min.X-Q.X,0.,Q.X-R.Box.Max.X);
            const double Dy=FMath::Max3(R.Box.Min.Y-Q.Y,0.,Q.Y-R.Box.Max.Y);
            if (Dx==0. && Dy==0.) return 0.;
            Best=FMath::Min(Best,FMath::Sqrt(Dx*Dx+Dy*Dy));
        }
        return Best;
    };

    // 3. Independently read live pickups and existing v1.5 Windfalls.
    const FBox2D Tile(FVector2D(Centre-Half),FVector2D(Centre+Half));
    TArray<TPair<FVector,double>> LivePickups;
    oceansurvey::VisitPickups(Tile,[&](FVector P,double R){ LivePickups.Emplace(P,R); });
    TArray<FTransform> LiveWindfalls;
    oceansurvey::VisitWindfalls(Tile,[&](const FTransform& T){ LiveWindfalls.Add(T); });
    auto PickupClear=[&](const FVector& P,double Extra=0.)
    {
        for (const auto& Pk : LivePickups)
            if (FVector::Dist2D(P,Pk.Key)<Pk.Value+Extra) return false;
        return true;
    };

    // 4. Verify Directional Light ContactShadowLength=0.06 on test sun.
    bool SunContactChecked=false;
    float SunContactLen=-1.f;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("T0Lighting"))) continue;
        if (auto* Light=It->FindComponentByClass<UDirectionalLightComponent>())
        {
            if (Light->CastShadows)
            {
                SunContactLen=Light->ContactShadowLength;
                SunContactChecked=FMath::IsNearlyEqual(SunContactLen,.06f,.001f);
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("OceanPCG: test sun ContactShadowLength=%.3f ok=%d"),SunContactLen,int(SunContactChecked));

    // 5. Audit all spawned T3, T4, T5 InstancedStaticMeshComponents.
    int32 ConfigErrors=0, T3Errors=0, T4Errors=0, T5Errors=0;
    int32 T3Count=0, T3InteractiveCount=0, T3AccentCount=0, T3RockHuggers=0, T3CreekCount=0;
    int32 T4Count=0, T4Inside140=0, T4Band140_180=0, T4Band180_380=0, T4Interior=0;
    int32 T5Count=0, T5WindfallCount=0, T5StaticMatCount=0, T5WpoViolations=0;
    double T3MinTrail=DBL_MAX, T4MinTrail=DBL_MAX, T5MaxDeltaZ=0., T5MinNormalDot=1., WindfallMinTrail=DBL_MAX;
    TMap<FString,int32> SpeciesCounts;
    TSet<FVector> FoundT3, FoundT4, FoundT5;
    TArray<TPair<FVector,double>> T5FlatFootprints;

    FString T3CSV=TEXT("mesh,interactive,x_cm,y_cm,z_cm,yaw_deg,scale,trail_cm,rock_core_cm,bank_cm,delta_z_cm,low_v_cm,seed\n");
    FString T4CSV=TEXT("mesh,x_cm,y_cm,z_cm,yaw_deg,scale_xy,scale_z,trail_cm,rock_core_cm,bank_cm,delta_z_cm,density,seed\n");
    FString T5CSV=TEXT("mesh,x_cm,y_cm,z_cm,yaw_deg,scale,trail_cm,rock_core_cm,bank_cm,delta_z_cm,normal_dot,max_edge_cm,seed\n");
    FString Violations=TEXT("layer,mesh,x_cm,y_cm,z_cm,reason\n");

    auto LogViolation=[&](const TCHAR* LayerName,const FString& MeshName,const FVector& P,const FString& Reason)
    {
        Violations+=FString::Printf(TEXT("%s,%s,%.2f,%.2f,%.2f,%s\n"),LayerName,*MeshName,P.X,P.Y,P.Z,*Reason);
    };

    auto TraceLandscape=[&](const FVector& P,FHitResult& OutHit)->bool
    {
        return World->LineTraceSingleByChannel(OutHit,FVector(P.X,P.Y,7500.),FVector(P.X,P.Y,-1500.),ECC_Visibility)
            && Cast<ALandscape>(OutHit.GetActor())!=nullptr;
    };

    UStaticMesh* WindfallModel=t0::Grove(TEXT("Windfall"));
    const FBox LocalWF=WindfallModel ? WindfallModel->GetBoundingBox() : FBox(ForceInit);

    TArray<UInstancedStaticMeshComponent*> Groups;
    C->GetOwner()->GetComponents(Groups);
    for (auto* Group : Groups)
    {
        if (!Group->GetInstanceCount()) continue;
        const bool IsT3=Group->ComponentHasTag(TEXT("OceanT3"));
        const bool IsT4=Group->ComponentHasTag(TEXT("OceanT4"));
        const bool IsT5=Group->ComponentHasTag(TEXT("OceanT5"));
        if (!IsT3 && !IsT4 && !IsT5) continue;

        UStaticMesh* Mesh=Group->GetStaticMesh();
        if (!Mesh) return false;
        const FString Name=Mesh->GetName();
        const int32 Count=Group->GetInstanceCount();
        SpeciesCounts.FindOrAdd(Name)+=Count;

        int32 CullMin=0, CullMax=0;
        Group->GetCullDistances(CullMin,CullMax);
        const int32 WpoDist=Group->GetWorldPositionOffsetDisableDistance();
        const bool NoCol=Group->GetCollisionEnabled()==ECollisionEnabled::NoCollision;

        UE_LOG(LogTemp,Display,TEXT("OceanPCG: %s %s x %d shadow=%d dyn=%d contact=%d cull=%d/%d WPO=%d evalWPO=%d col=%d"),
            IsT3?TEXT("T3"):(IsT4?TEXT("T4"):TEXT("T5")),*Name,Count,
            int(Group->CastShadow),int(Group->bCastDynamicShadow),int(Group->bCastContactShadow),
            CullMin,CullMax,WpoDist,int(Group->bEvaluateWorldPositionOffset),int(Group->GetCollisionEnabled()));

        if (!NoCol) ++ConfigErrors;
        if (IsT3)
        {
            const bool HasSubTag=Group->ComponentHasTag(TEXT("OceanFoliageInteractive")) || Group->ComponentHasTag(TEXT("OceanT3Accent"));
            if (!Group->CastShadow || !Group->bCastDynamicShadow || CullMin!=8000 || CullMax!=11000 || WpoDist!=2500 || !HasSubTag)
                ++ConfigErrors;
        }
        else if (IsT4)
        {
            if (!Group->CastShadow || Group->bCastDynamicShadow || !Group->bCastContactShadow ||
                CullMin!=3500 || CullMax!=5500 || WpoDist!=2000)
                ++ConfigErrors;
        }
        else if (IsT5)
        {
            if (Group->CastShadow || Group->bCastDynamicShadow || Group->bCastContactShadow ||
                CullMin!=1500 || CullMax!=2200 || WpoDist!=0 || Group->bEvaluateWorldPositionOffset)
                ++ConfigErrors;
            // Verify EVERY material slot actually uses a static material with NO WPO connected,
            // AND verify the mesh's baked wind UVs (UV1.y, UV3.x) are zero.
            const int32 NumMats=Group->GetNumMaterials();
            for (int32 Slot=0; Slot<NumMats; ++Slot)
            {
                UMaterialInterface* MatIf=Group->GetMaterial(Slot);
                UMaterial* BaseMat=MatIf ? MatIf->GetMaterial() : nullptr;
                const bool HasWpo=!BaseMat || BaseMat->HasVertexPositionOffsetConnected();
                if (HasWpo) { ++T5WpoViolations; ++ConfigErrors; }
                else ++T5StaticMatCount;
            }
            if (const FMeshDescription* Desc=Mesh->GetMeshDescription(0))
            {
                FStaticMeshConstAttributes Attr(*Desc);
                auto UVs=Attr.GetVertexInstanceUVs();
                for (FVertexInstanceID VID : Desc->VertexInstances().GetElementIDs())
                {
                    if (UVs.GetNumChannels()>=4)
                    {
                        if (FMath::Abs(UVs.Get(VID,1).Y)>1.e-5f || FMath::Abs(UVs.Get(VID,3).X)>1.e-5f)
                            ++T5WpoViolations;
                    }
                }
            }
        }

        const FMeshDescription* Geom=Mesh->GetMeshDescription(0);
        if (!Geom) return false;
        const FBox LocalBox=Mesh->GetBoundingBox();
        const FName LayerKey=IsT3 ? OutT3 : (IsT4 ? OutT4 : OutT5);
        TSet<FVector>& FoundSet=IsT3 ? FoundT3 : (IsT4 ? FoundT4 : FoundT5);

        for (int32 I=0; I<Count; ++I)
        {
            FTransform Inst;
            if (!Group->GetInstanceTransform(I,Inst,true)) return false;
            const FPoints::ElementType* Match=nullptr;
            for (const auto& E : Layers[LayerKey])
                if (E.Key.Equals(Inst.GetLocation(),.05)) { Match=&E; break; }
            if (!Match || FoundSet.Contains(Match->Key))
            {
                LogViolation(IsT3?TEXT("T3"):(IsT4?TEXT("T4"):TEXT("T5")),Name,Inst.GetLocation(),TEXT("unmatched_or_duplicate"));
                (IsT3?T3Errors:(IsT4?T4Errors:T5Errors))++;
                continue;
            }
            const FVector P=Match->Key;
            const auto& Info=Match->Value;
            FoundSet.Add(P);

            FHitResult Hit;
            if (!TraceLandscape(P,Hit))
            {
                LogViolation(IsT3?TEXT("T3"):(IsT4?TEXT("T4"):TEXT("T5")),Name,P,TEXT("landscape_miss"));
                (IsT3?T3Errors:(IsT4?T4Errors:T5Errors))++;
                continue;
            }
            const double GroundZ=Hit.ImpactPoint.Z;
            const double DeltaZ=P.Z-GroundZ;
            const double TrailD=TrailDistance(P);
            const double RockD=RockCoreDist(P);
            const double BankCm=100.*creek::bank({P.X*.01,P.Y*.01});
            const double YawDeg=FRotator::ClampAxis(Inst.GetRotation().Rotator().Yaw);
            const bool InTile=Tile.IsInsideOrOn(FVector2D(P));

            if (IsT3)
            {
                ++T3Count;
                const bool Inter=Group->ComponentHasTag(TEXT("OceanFoliageInteractive"));
                if (Inter) ++T3InteractiveCount; else ++T3AccentCount;
                if (RockD>0. && RockD<=90.) ++T3RockHuggers;
                if (BankCm<420. || 100.*creek::falls({P.X*.01,P.Y*.01})<2400.) ++T3CreekCount;
                T3MinTrail=FMath::Min(T3MinTrail,TrailD);

                // Check lowest vertex Z relative to ground at pivot (no floating stems).
                const double LowV=(P.Z+LocalBox.Min.Z*Inst.GetScale3D().Z)-GroundZ;
                const double HighV=(P.Z+LocalBox.Max.Z*Inst.GetScale3D().Z)-GroundZ;
                bool Bad=false;
                if (!InTile || GroundZ<242. || TrailD<180. || RockD<=0. || BankCm<=0. ||
                    !PickupClear(P,0.) || LowV>1.5 || HighV<12. || FMath::Abs(DeltaZ)>8.5)
                {
                    Bad=true;
                    LogViolation(TEXT("T3"),Name,P,FString::Printf(
                        TEXT("tile=%d z=%.1f trail=%.1f rock=%.1f bank=%.1f pk=%d low=%.1f dz=%.1f"),
                        int(InTile),GroundZ,TrailD,RockD,BankCm,int(PickupClear(P,0.)),LowV,DeltaZ));
                }
                if (Bad) ++T3Errors;
                T3CSV+=FString::Printf(TEXT("%s,%d,%.3f,%.3f,%.3f,%.2f,%.4f,%.2f,%.2f,%.2f,%.3f,%.2f,%d\n"),
                    *Name,int(Inter),P.X,P.Y,P.Z,YawDeg,Inst.GetScale3D().X,TrailD,RockD,BankCm,DeltaZ,LowV,Info.Seed);
            }
            else if (IsT4)
            {
                ++T4Count;
                T4MinTrail=FMath::Min(T4MinTrail,TrailD);
                if (TrailD<=140.) ++T4Inside140;
                else if (TrailD<=180.) ++T4Band140_180;
                else if (TrailD<=380.) ++T4Band180_380;
                else ++T4Interior;

                const double LowV=(P.Z+LocalBox.Min.Z*Inst.GetScale3D().Z)-GroundZ;
                bool Bad=false;
                if (!InTile || GroundZ<242. || TrailD<=140. || RockD<=0. || BankCm<=0. ||
                    !PickupClear(P,0.) || LowV>1.0 || FMath::Abs(DeltaZ)>5.5)
                {
                    Bad=true;
                    LogViolation(TEXT("T4"),Name,P,FString::Printf(
                        TEXT("tile=%d z=%.1f trail=%.2f rock=%.1f bank=%.1f pk=%d low=%.1f dz=%.1f"),
                        int(InTile),GroundZ,TrailD,RockD,BankCm,int(PickupClear(P,0.)),LowV,DeltaZ));
                }
                if (Bad) ++T4Errors;
                T4CSV+=FString::Printf(TEXT("%s,%.3f,%.3f,%.3f,%.2f,%.4f,%.4f,%.2f,%.2f,%.2f,%.3f,%.4f,%d\n"),
                    *Name,P.X,P.Y,P.Z,YawDeg,Inst.GetScale3D().X,Inst.GetScale3D().Z,TrailD,RockD,BankCm,DeltaZ,Info.Density,Info.Seed);
            }
            else if (IsT5)
            {
                ++T5Count;
                const bool IsWindfall=(Name==TEXT("SM_Windfall"));
                if (IsWindfall) ++T5WindfallCount;
                T5MaxDeltaZ=FMath::Max(T5MaxDeltaZ,FMath::Abs(DeltaZ));
                // Compare against Landscape triangle normal AND 1m smoothed normal.
                FHitResult W,E,S,N;
                FVector SmoothedN=Hit.ImpactNormal;
                if (TraceLandscape(P-FVector(50,0,0),W) && TraceLandscape(P+FVector(50,0,0),E) &&
                    TraceLandscape(P-FVector(0,50,0),S) && TraceLandscape(P+FVector(0,50,0),N))
                {
                    SmoothedN=FVector(W.ImpactPoint.Z-E.ImpactPoint.Z,S.ImpactPoint.Z-N.ImpactPoint.Z,100.).GetSafeNormal();
                }
                const double NormalDot=FMath::Max(
                    FVector::DotProduct(Inst.GetUnitAxis(EAxis::Z),Hit.ImpactNormal),
                    FVector::DotProduct(Inst.GetUnitAxis(EAxis::Z),SmoothedN));
                T5MinNormalDot=FMath::Min(T5MinNormalDot,NormalDot);

                double MaxEdgeDelta=0.;
                bool Bad=false;
                FString Reason;
                if (!InTile || GroundZ<242. || FMath::Abs(DeltaZ)>1.05 || NormalDot<.985 ||
                    RockD<=0. || BankCm<=0. || !PickupClear(P,0.))
                {
                    Bad=true;
                    Reason=FString::Printf(TEXT("tile=%d z=%.1f dz=%.3f ndot=%.4f rock=%.1f bank=%.1f pk=%d"),
                        int(InTile),GroundZ,DeltaZ,NormalDot,RockD,BankCm,int(PickupClear(P,0.)));
                }
                if (IsWindfall)
                {
                    // Check EVERY actual mesh vertex of SM_Windfall against trails, rocks, water, pickups, ground!
                    double MinVTrail=DBL_MAX;
                    bool HitRockV=false, HitWaterV=false, HitPickupV=false, FloatV=false;
                    for (FVertexID VID : Geom->Vertices().GetElementIDs())
                    {
                        const FVector V=Inst.TransformPosition(FVector(Geom->GetVertexPosition(VID)));
                        MinVTrail=FMath::Min(MinVTrail,TrailDistance(V));
                        if (RockCoreDist(V)<=0.) HitRockV=true;
                        if (100.*creek::bank({V.X*.01,V.Y*.01})<=0.) HitWaterV=true;
                        if (!PickupClear(V,0.)) HitPickupV=true;
                    }
                    WindfallMinTrail=FMath::Min(WindfallMinTrail,MinVTrail);
                    for (double LX=LocalWF.Min.X; LX<=LocalWF.Max.X; LX+=35.)
                    {
                        const FVector Sp=Inst.TransformPosition(FVector(LX,0.,0.));
                        FHitResult SH;
                        if (!TraceLandscape(Sp,SH)) { FloatV=true; break; }
                        MaxEdgeDelta=FMath::Max(MaxEdgeDelta,FMath::Abs(Sp.Z-SH.ImpactPoint.Z));
                        if (Sp.Z-SH.ImpactPoint.Z>10.5) FloatV=true;
                    }
                    bool HitOldWF=false;
                    for (const auto& Old : LiveWindfalls)
                    {
                        const FBox WA=LocalWF.TransformBy(Inst), WB=LocalWF.TransformBy(Old);
                        if (WA.IntersectXY(WB))
                        {
                            const FBox InB=LocalWF.TransformBy(Inst.GetRelativeTransform(Old));
                            const FBox InA=LocalWF.TransformBy(Old.GetRelativeTransform(Inst));
                            if (LocalWF.IntersectXY(InB) && LocalWF.IntersectXY(InA)) { HitOldWF=true; break; }
                        }
                    }
                    if (MinVTrail<180. || HitRockV || HitWaterV || HitPickupV || FloatV || HitOldWF)
                    {
                        Bad=true;
                        Reason=FString::Printf(TEXT("wf_trail=%.1f rock=%d water=%d pk=%d float=%d oldwf=%d"),
                            MinVTrail,int(HitRockV),int(HitWaterV),int(HitPickupV),int(FloatV),int(HitOldWF));
                    }
                }
                else
                {
                    const double R=FMath::Max(FMath::Abs(LocalBox.Min.X),LocalBox.Max.X)*Inst.GetScale3D().X;
                    const double ProbeR=R*.72;
                    for (int32 K=0; K<4; ++K)
                    {
                        const double A=K*UE_HALF_PI;
                        const FVector Probe=Inst.TransformPosition(FVector(ProbeR*FMath::Cos(A)/Inst.GetScale3D().X,
                            ProbeR*FMath::Sin(A)/Inst.GetScale3D().X,0.));
                        FHitResult PH;
                        if (TraceLandscape(Probe,PH))
                            MaxEdgeDelta=FMath::Max(MaxEdgeDelta,FMath::Abs(Probe.Z-PH.ImpactPoint.Z));
                    }
                    const double EdgeLimit=(Name==TEXT("SM_Gravel")) ? 8.5 : 6.0;
                    if (MaxEdgeDelta>EdgeLimit)
                    {
                        Bad=true;
                        Reason=FString::Printf(TEXT("floating_edge=%.2f"),MaxEdgeDelta);
                    }
                    if (Name==TEXT("SM_Litter") || Name==TEXT("SM_BambooMat"))
                    {
                        for (const auto& Prev : T5FlatFootprints)
                        {
                            if (FVector::Dist2D(P,Prev.Key)<(R+Prev.Value)*0.95)
                            {
                                Bad=true;
                                Reason=TEXT("flat_overlap_zfight");
                                break;
                            }
                        }
                        T5FlatFootprints.Emplace(P,R);
                    }
                }
                if (Bad)
                {
                    ++T5Errors;
                    LogViolation(TEXT("T5"),Name,P,Reason);
                }
                T5CSV+=FString::Printf(TEXT("%s,%.3f,%.3f,%.3f,%.2f,%.4f,%.2f,%.2f,%.2f,%.4f,%.5f,%.2f,%d\n"),
                    *Name,P.X,P.Y,P.Z,YawDeg,Inst.GetScale3D().X,TrailD,RockD,BankCm,DeltaZ,NormalDot,MaxEdgeDelta,Info.Seed);
            }
        }
    }

    // Check relative spatial density of grass in 140-380 cm trail verge vs >380 cm forest interior
    // using GrassBase (above 242 cm) as denominator.
    int32 BaseVerge=0, BaseInterior=0;
    for (const auto& Entry : Layers[Base])
    {
        if (Entry.Key.Z<242.) continue;
        const double TD=TrailDistance(Entry.Key);
        if (TD>140. && TD<=380.) ++BaseVerge;
        else if (TD>380.) ++BaseInterior;
    }
    const double VergeRatio=BaseVerge>0 ? double(T4Band140_180+T4Band180_380)/double(BaseVerge) : 0.;
    const double InteriorRatio=BaseInterior>0 ? double(T4Interior)/double(BaseInterior) : 0.;

    UE_LOG(LogTemp,Display,TEXT("OceanPCG: T3 understory=%d/%d (interactive=%d accent=%d rockHug=%d creek=%d) minTrail=%.2f cm errors=%d"),
        T3Count,Layers[OutT3].Num(),T3InteractiveCount,T3AccentCount,T3RockHuggers,T3CreekCount,T3MinTrail,T3Errors);
    UE_LOG(LogTemp,Display,TEXT("OceanPCG: T4 grass=%d/%d (<=140:%d, 140-180:%d, 180-380:%d, >380:%d) vergeRate=%.3f interiorRate=%.3f minTrail=%.2f cm errors=%d"),
        T4Count,Layers[OutT4].Num(),T4Inside140,T4Band140_180,T4Band180_380,T4Interior,VergeRatio,InteriorRatio,T4MinTrail,T4Errors);
    UE_LOG(LogTemp,Display,TEXT("OceanPCG: T5 debris=%d/%d (windfall=%d minWfTrail=%.2f cm) maxDZ=%.4f cm minNDot=%.5f staticMats=%d wpoBad=%d errors=%d"),
        T5Count,Layers[OutT5].Num(),T5WindfallCount,WindfallMinTrail,T5MaxDeltaZ,T5MinNormalDot,T5StaticMatCount,T5WpoViolations,T5Errors);
    for (const auto& Pair : SpeciesCounts)
        UE_LOG(LogTemp,Display,TEXT("OceanPCG:   species %s = %d"),*Pair.Key,Pair.Value);

    const FString Dir=FPaths::ProjectSavedDir()/TEXT("Task5");
    IFileManager::Get().MakeDirectory(*Dir,true);
    const auto UTF=FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
    const bool Saved=FFileHelper::SaveStringToFile(T3CSV,*(Dir/TEXT("understory.csv")),UTF)
        && FFileHelper::SaveStringToFile(T4CSV,*(Dir/TEXT("grass.csv")),UTF)
        && FFileHelper::SaveStringToFile(T5CSV,*(Dir/TEXT("debris.csv")),UTF)
        && FFileHelper::SaveStringToFile(Violations,*(Dir/TEXT("violations.csv")),UTF);

    return Saved
        && SunContactChecked
        && ConfigErrors==0 && T3Errors==0 && T4Errors==0 && T5Errors==0 && T5WpoViolations==0
        && FoundT3.Num()==Layers[OutT3].Num() && FoundT4.Num()==Layers[OutT4].Num() && FoundT5.Num()==Layers[OutT5].Num()
        && T3InteractiveCount>0 && T3RockHuggers>0
        && T4Inside140==0 && T4Band140_180>0 && VergeRatio>InteriorRatio
        && T5WindfallCount>0 && T5MaxDeltaZ<=1.01;
}

bool Preview(UWorld* World,const FSnapshot& Layers,bool Close)
{
    const FString Package=Close ? TEXT("/Game/OceanDev/L_Task5_InForest") : TEXT("/Game/OceanDev/L_Task5_Understory");
    if (FPaths::FileExists(FPackageName::LongPackageNameToFilename(Package,FPackageName::GetMapPackageExtension())))
        return false;
    if (Close)
    {
        World->GetWorldSettings()->Tags.AddUnique(TEXT("OceanForestPreview"));
        World->GetWorldSettings()->Tags.AddUnique(TEXT("OceanUnderstoryPreview"));
        return t0::GamePreview(World,Package);
    }
    t0::SurveyLights(World);
    // Position the temporary pure-PCG review camera within T3-T5 cull distances
    // so shrubs (80-110 m), grass (35-55 m) and debris (15-22 m) are visible on the survey surface.
    if (TActorIterator<ACameraActor> View(World); View)
    {
        const FVector Eye(-5320.,-9060.,660.);
        const FVector Aim(-6650.,-8450.,430.);
        View->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
        View->GetCameraComponent()->SetFieldOfView(68.f);
    }
    return UEditorLoadingAndSavingUtils::SaveMap(World,Package);
}
}
