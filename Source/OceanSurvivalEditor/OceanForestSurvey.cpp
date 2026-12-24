#include "OceanSurveyGraph.h"
#include "OceanSurvival/World/OceanForest.h"
#include "OceanSurvival/Core/Stream.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "Landscape.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "MeshDescription.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#include "FileHelpers.h"
#include "PCGComponent.h"
#include "PCGInputOutputSettings.h"
#include "PCGPin.h"
#include "PCGSubgraph.h"
#include "Elements/PCGCollapseElement.h"
#include "Elements/PCGCopyPoints.h"
#include "Elements/PCGCreatePointsGrid.h"
#include "Elements/PCGProjectionElement.h"
#include "Elements/PCGDifferenceElement.h"
#include "Elements/PCGSelfPruning.h"
#include "Elements/PCGStaticMeshSpawner.h"
#include "Elements/PCGTransformPoints.h"
#include "MeshSelectors/PCGMeshSelectorByAttribute.h"

bool PrepareOceanCulms();

namespace oceanpcg::forest
{
using t0::Wire;
using t0::Pin;
constexpr TCHAR GraphPath[]=TEXT("/Game/OceanPCG/PCG_BinhMinh_Forest");
const FName Soil(TEXT("RockFree")), Mask(TEXT("RockExclusionMask")), Column(TEXT("RockColumns"));
const FName Ground(TEXT("Ground")), Trees(TEXT("Canopy")), Ferns(TEXT("TreeFerns"));
const FName Sites(TEXT("StandSites")), Centres(TEXT("BambooCenters")), Stems(TEXT("Bamboo"));
const FName Drape(TEXT("ProjectedCulms")), Survive(TEXT("OffRock")), Pruned(TEXT("Pruned"));
const FName Outputs[]={Trees,Ferns,Sites,Drape,Survive,Pruned,Centres,Stems};

void Spawner(UPCGStaticMeshSpawnerSettings* S)
{
    S->SetMeshSelectorType(UPCGMeshSelectorByAttribute::StaticClass());
    auto* Selector=CastChecked<UPCGMeshSelectorByAttribute>(S->MeshSelectorParameters);
    Selector->AttributeName=TEXT("ForestMesh");
    auto& Desc=Selector->TemplateDescriptor;
    Desc.bCastShadow=true;
    Desc.bUseDefaultCollision=false;
    Desc.BodyInstance.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Desc.InstanceStartCullDistance=0;
    Desc.InstanceEndCullDistance=0;
    Desc.WorldPositionOffsetDisableDistance=3500;
    Desc.ComponentTags.Add(TEXT("OceanForest"));
    for (const TCHAR* Material : {TEXT("M_Tropics15"),TEXT("M_Leaves15")})
        Desc.OverrideMaterials.Add(TSoftObjectPtr<UMaterialInterface>(
            FSoftObjectPath(FString::Printf(TEXT("/Game/OceanMaterials/%s.%s"),Material,Material))));
}

UPCGGraph* Branch()
{
    if (FPaths::FileExists(File(GraphPath))) return LoadObject<UPCGGraph>(nullptr,GraphPath);
    if (!PrepareOceanCulms()) return nullptr;
    TArray<TObjectPtr<UStaticMesh>> Species,Variants;
    for (const TCHAR* Name : {TEXT("Canopy"),TEXT("Cinnamon"),TEXT("Fig"),TEXT("TreeFern"),
                              TEXT("Bamboo_Culm"),TEXT("Bamboo_Culm_B"),TEXT("Bamboo_Culm_C")})
    {
        UStaticMesh* Model=t0::Grove(Name);
        if (!Model || Model->GetStaticMaterials().Num()!=2 ||
            Model->GetStaticMaterials()[1].MaterialSlotName!=TEXT("Leaves"))
        {
            UE_LOG(LogTemp,Error,TEXT("OceanPCG: check forest material slots on %s"),Name);
            return nullptr;
        }
        (Species.Num()<4?Species:Variants).Add(Model);
    }
    auto* G=NewObject<UPCGGraph>(CreatePackage(GraphPath),TEXT("PCG_BinhMinh_Forest"),
        RF_Public|RF_Standalone|RF_Transactional);
    auto* Input=G->GetInputNode();
    auto* Output=G->GetOutputNode();
    Input->SetNodePosition(-610,420);
    Output->SetNodePosition(3970,240);
    if (!Pin(Input,Soil,EPCGDataType::Spatial) || !Pin(Input,Ground,EPCGDataType::Landscape)) return nullptr;
    for (FName Label : {Mask,Column,Trail,Existing,Channel}) if (!Pin(Input,Label)) return nullptr;
    for (FName Label : Outputs) if (!Pin(Output,Label)) return nullptr;
    Input->UpdateAfterSettingsChangeDuringCreation();
    Output->UpdateAfterSettingsChangeDuringCreation();

    auto* SoilPoints=Node<UPCGCollapseSettings>(G,-220,0,TEXT("To Point"),[](auto*){});
    auto* Select=Node<UOceanForestSettings>(G,0,0,TEXT("01 Canopy and replacement sites"),[&](auto* S)
    {
        S->Pass=EOceanForestPass::Sites;
        S->Models=Species;
    });
    auto* TreeSpawn=Node<UPCGStaticMeshSpawnerSettings>(G,650,-260,TEXT("T1 - broadleaf crowns"),Spawner);
    auto* FernSpawn=Node<UPCGStaticMeshSpawnerSettings>(G,650,0,TEXT("T2 - tree ferns"),Spawner);
    auto* Grid=Node<UPCGCreatePointsGridSettings>(G,20,360,TEXT("02 Nine cells - 45 cm"),[](auto* S)
    {
        S->GridExtents=FVector(67.5,67.5,0.);
        S->CellSize=FVector(45.,45.,45.);
        S->bCullPointsOutsideVolume=false;
        S->CoordinateSpace=EPCGCoordinateSpace::World;
    });
    auto* Copy=Node<UPCGCopyPointsSettings>(G,510,400,TEXT("03 Copy grid per trial"),[](auto*){});
    auto* Shift=Node<UPCGTransformPointsSettings>(G,900,390,TEXT("04 Jitter and stem height"),[](auto* S)
    {
        S->Seed=TileSeed+4;
        S->OffsetMin=FVector(-25,-25,0);
        S->OffsetMax=FVector(25,25,0);
        S->bAbsoluteRotation=true;
        S->RotationMin=FRotator(4,0,4);
        S->RotationMax=FRotator(7,0,7);
        S->bAbsoluteScale=true;
        S->bUniformScale=false;
        S->ScaleMin=FVector(1,1,.85);
        S->ScaleMax=FVector(1,1,1.25);
    });
    auto* Fan=Node<UOceanForestSettings>(G,1260,390,TEXT("05 Fan out +/- 4 to 7 degrees"),
        [](auto* S){ S->Pass=EOceanForestPass::Fan; });
    auto* Project=Node<UPCGProjectionSettings>(G,1640,390,TEXT("06 Project roots on landscape"),[](auto* S)
    {
        S->ProjectionParams.bProjectRotations=false;
        S->ProjectionParams.bProjectScales=false;
        S->bForceCollapseToPoint=true;
    });
    auto* Minus=Node<UPCGDifferenceSettings>(G,2030,390,TEXT("07 Binary rock test per culm"),[](auto* S)
    {
        S->Mode=EPCGDifferenceMode::Discrete;
        S->DensityFunction=EPCGDifferenceDensityFunction::Binary;
        S->bKeepZeroDensityPoints=false;
        S->bDiffMetadata=false;
    });
    auto* ToPoints=Node<UPCGCollapseSettings>(G,2390,390,TEXT("To Point"),[](auto*){});
    auto* Cull=Node<UPCGSelfPruningSettings>(G,2610,390,TEXT("08 Prune crowded roots"),[](auto* S)
    {
        S->Parameters.PruningType=EPCGSelfPruningType::AllEqual;
        S->Parameters.bRandomizedPruning=true;
    });
    auto* Gate=Node<UOceanForestSettings>(G,2990,390,TEXT("09 Wind clearance and groups of 5-9"),[&](auto* S)
    {
        S->Pass=EOceanForestPass::Validate;
        S->Models=Variants;
    });
    auto* BambooSpawn=Node<UPCGStaticMeshSpawnerSettings>(G,3500,760,TEXT("T2 - individual culms"),Spawner);
    const FName In=PCGPinConstants::DefaultInputLabel,Out=PCGPinConstants::DefaultOutputLabel;
    if (!Wire(G,Input,Soil,SoilPoints,In) || !Wire(G,SoilPoints,Out,Select,Soil) ||
        !Wire(G,Input,Mask,Select,Mask) || !Wire(G,Select,Trees,TreeSpawn,In) ||
        !Wire(G,Select,Ferns,FernSpawn,In) || !Wire(G,Grid,Out,Copy,TEXT("Source")) ||
        !Wire(G,Select,Sites,Copy,TEXT("Target")) || !Wire(G,Copy,Out,Shift,In) ||
        !Wire(G,Shift,Out,Fan,In) || !Wire(G,Select,Sites,Fan,Sites) ||
        !Wire(G,Fan,Out,Project,In) || !Wire(G,Input,Ground,Project,TEXT("Projection Target")) ||
        !Wire(G,Project,Out,Minus,TEXT("Source")) || !Wire(G,Input,Column,Minus,TEXT("Differences")) ||
        !Wire(G,Minus,Out,ToPoints,In) || !Wire(G,ToPoints,Out,Cull,In) ||
        !Wire(G,Cull,Out,Gate,Pruned) || !Wire(G,Select,Sites,Gate,Sites) ||
        !Wire(G,Gate,Stems,BambooSpawn,In)) return nullptr;
    for (FName Label : {Mask,Ground,Trail,Existing,Channel}) if (!Wire(G,Input,Label,Gate,Label)) return nullptr;
    for (FName Label : {Trees,Ferns,Sites}) if (!Wire(G,Select,Label,Output,Label)) return nullptr;
    for (FName Label : {Stems,Centres}) if (!Wire(G,Gate,Label,Output,Label)) return nullptr;
    if (!Wire(G,Project,Out,Output,Drape) || !Wire(G,ToPoints,Out,Output,Survive) ||
        !Wire(G,Cull,Out,Output,Pruned)) return nullptr;
    return Store(G)?G:nullptr;
}

bool Install(UPCGGraph* G)
{
    auto* Output=G->GetOutputNode();
    if (Output->GetInputPin(Stems)) return true;
    auto Find=[&](FName Title)->UPCGNode*
    {
        for (auto* N : G->GetNodes()) if (N->GetAuthoredTitleName()==Title) return N;
        return nullptr;
    };
    auto* Free=Find(TEXT("09 Rock-free planting sites"));
    auto* Rocks=Find(TEXT("08 T0 - rocks and footprints"));
    auto* Columns=Find(TEXT("Project footprints across slopes"));
    auto* Surface=Find(TEXT("01 Landscape - Binh Minh"));
    auto* Band=Find(TEXT("Trail - 180 cm each side"));
    auto* Fixed=Find(TEXT("Creek and existing obstacles"));
    if (!Free || !Rocks || !Surface || !Columns || !Band || !Fixed) return false;
    auto* Sub=Branch();
    if (!Sub) return false;
    auto* TreeLayer=Node<UPCGSubgraphSettings>(G,3960,560,TEXT("10 T1 + T2 Binh Minh forest"),
        [Sub](auto* S){ S->SetSubgraph(Sub); });
    Output->SetNodePosition(4640,0);
    for (FName Label : Outputs) if (!Pin(Output,Label)) return false;
    Output->UpdateAfterSettingsChangeDuringCreation();
    const FName Out=PCGPinConstants::DefaultOutputLabel;
    if (!Wire(G,Free,Out,TreeLayer,Soil) || !Wire(G,Rocks,Mask,TreeLayer,Mask) ||
        !Wire(G,Columns,Out,TreeLayer,Column) || !Wire(G,Surface,Out,TreeLayer,Ground) ||
        !Wire(G,Band,Out,TreeLayer,Trail) || !Wire(G,Fixed,Existing,TreeLayer,Existing) ||
        !Wire(G,Fixed,Channel,TreeLayer,Channel)) return false;
    for (FName Label : Outputs) if (!Wire(G,TreeLayer,Label,Output,Label)) return false;
    auto* Package=G->GetOutermost();
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    return UPackage::SavePackage(Package,G,*File(GraphName),Args);
}

// Independent test in each rock's local space. A segment that enters a box
// must come within half a sample step of it at one of the two neighbouring
// samples, even when the motion is along the diagonal of the box.
bool HitsRock(const FTransform& T,double TrunkHeight,const FPoints& Boxes)
{
    constexpr double Step=6.;
    for (const auto& B : Boxes)
    {
        const FVector P=B.Value.Rotation.UnrotateVector(T.GetLocation()-B.Key);
        const FVector D=B.Value.Rotation.UnrotateVector(T.GetUnitAxis(EAxis::Z));
        const FBox Box(B.Value.Min,B.Value.Extent);
        if (Box.ComputeSquaredDistanceToPoint(P)>FMath::Square(TrunkHeight+180.)) continue;
        const double Scale=T.GetScale3D().Z;
        for (double Z=-85.*Scale; Z<TrunkHeight+Step; Z+=Step)
        {
            const double Flex=FMath::Clamp((Z+Step)/Scale*.00071*1.33,0.,1.66);
            const double Radius=9.+100.*Flex+Step*.5;
            if ((P.Z+D.Z*Z)-Radius>Box.Max.Z) break;
            if (Box.ComputeSquaredDistanceToPoint(P+Z*D)<=Radius*Radius) return true;
        }
    }
    return false;
}

bool Audit(UWorld* World,UPCGComponent* C,const FSnapshot& Layers)
{
    for (FName Label : Outputs)
        if (!Layers.Contains(Label) || Layers[Label].IsEmpty())
        {
            UE_LOG(LogTemp,Error,TEXT("OceanPCG: missing forest output %s"),*Label.ToString());
            return false;
        }
    int32 Errors=0,Collisions=0,SettingsErrors=0;
    double Closest=DBL_MAX,Highest=0.,Shortest=DBL_MAX,MaxDelta=0.;
    TMap<FVector,int32> Counts;
    TArray<FVector2D> Lines;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("Trail"))) continue;
        const auto* Line=It->FindComponentByClass<USplineComponent>();
        if (!Line) return false;
        for (int32 I=0; I<=FMath::CeilToInt(Line->GetSplineLength()); ++I)
            Lines.Emplace(Line->GetLocationAtDistanceAlongSpline(I,ESplineCoordinateSpace::World));
    }
    if (Lines.IsEmpty()) return false;
    const auto& SoilPoints=Layers[Soil];
    for (const auto& Site : Layers[Centres])
    {
        if (!SoilPoints.Contains(Site.Key) || !Layers[Sites].Contains(Site.Key)) ++Errors;
        Counts.Add(Site.Key,0);
    }
    TMap<FVector,int32> Trials;
    for (const auto& Site : Layers[Sites]) Trials.Add(Site.Key,0);
    for (const auto& Root : Layers[Drape])
    {
        for (auto& Site : Trials)
        {
            const FVector Offset=Root.Key-Site.Key;
            if (Offset.SizeSquared2D()>=10000.) continue;
            if (FMath::Abs(Offset.X)>70.01 || FMath::Abs(Offset.Y)>70.01) ++Errors;
            ++Site.Value;
        }
    }
    for (const auto& Site : Trials) if (Site.Value!=9) ++Errors;
    if (Layers[Drape].Num()!=Trials.Num()*9) ++Errors;
    for (const auto& Root : Layers[Survive])
    {
        if (!Layers[Drape].Contains(Root.Key)) ++Errors;
        for (const auto& B : Layers[Mask])
        {
            const FVector Q=B.Value.Rotation.UnrotateVector(Root.Key-B.Key);
            if (Q.X>=B.Value.Min.X && Q.X<=B.Value.Extent.X && Q.Y>=B.Value.Min.Y && Q.Y<=B.Value.Extent.Y)
                ++Errors;
        }
    }
    for (const auto& Root : Layers[Pruned]) if (!Layers[Survive].Contains(Root.Key)) ++Errors;
    UE_LOG(LogTemp,Display,TEXT("OceanPCG: grid and difference errors %d"),Errors);

    FString CSV=TEXT("mesh,x_cm,y_cm,z_cm,pitch_deg,roll_deg,yaw_deg,scale_z,stand_x_cm,stand_y_cm,trail_cm,delta_z_cm,wind_hit,seed\n");
    FString Failed=TEXT("x_cm,y_cm,z_cm,reason\n");
    TArray<UInstancedStaticMeshComponent*> Groups;
    C->GetOwner()->GetComponents(Groups);
    TSet<FVector> Found;
    for (auto* Group : Groups)
    {
        if (!Group->GetInstanceCount() || !Group->ComponentHasTag(TEXT("OceanForest"))) continue;
        UStaticMesh* Mesh=Group->GetStaticMesh();
        if (!Mesh) return false;
        const FString Name=Mesh->GetName();
        const bool Cane=Name.StartsWith(TEXT("SM_Bamboo_Culm"));
        const FName Layer=Cane?Stems:(Name==TEXT("SM_TreeFern")?Ferns:Trees);
        int32 Start=0,End=0;
        Group->GetCullDistances(Start,End);
        const int32 WPO=Group->GetWorldPositionOffsetDisableDistance();
        UE_LOG(LogTemp,Display,TEXT("OceanPCG: forest %s x %d shadow=%d cull=%d/%d WPO=%d"),
            *Name,Group->GetInstanceCount(),int(Group->CastShadow),Start,End,WPO);
        if (!Group->CastShadow || Start || End || WPO!=3500 || Group->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) ++SettingsErrors;
        const auto* Geometry=Mesh->GetMeshDescription(0);
        if (!Geometry) return false;
        if (Cane)
        {
            // Prove the extracted shaft lies within the collision radius,
            // independently of the bounds of the attached twigs and leaves.
            for (int32 V=0; V<672; ++V)
                if (FVector(Geometry->GetVertexPosition(FVertexID(V))).Size2D()>9.) ++Errors;
        }
        for (int32 I=0; I<Group->GetInstanceCount(); ++I)
        {
            FTransform Instance;
            if (!Group->GetInstanceTransform(I,Instance,true)) return false;
            const FPoints::ElementType* Match=nullptr;
            for (const auto& Entry : Layers[Layer])
                if (Entry.Key.Equals(Instance.GetLocation(),.03)) { Match=&Entry; break; }
            if (!Match || Found.Contains(Match->Key)) return false;
            const FVector P=Match->Key;
            const auto& Info=Match->Value;
            const FTransform T(Info.Rotation,P,Info.Scale);
            const FRotator Angle=Info.Rotation.Rotator();
            Found.Add(P);
            const int32 Before=Errors;
            if (!Instance.Equals(T,.002) || !Info.Min.Equals(Mesh->GetBoundingBox().Min,.01) ||
                !Info.Extent.Equals(Mesh->GetBoundingBox().Max,.01)) ++Errors;
            FHitResult Hit;
            if (!World->LineTraceSingleByChannel(Hit,FVector(P.X,P.Y,7500),FVector(P.X,P.Y,-1500),
                    ECC_Visibility) || !Cast<ALandscape>(Hit.GetActor())) return false;
            const double Delta=FMath::Abs(P.Z-Hit.ImpactPoint.Z);
            MaxDelta=FMath::Max(MaxDelta,Delta);
            double Walk=DBL_MAX;
            for (FVector2D V : Lines) Walk=FMath::Min(Walk,FVector2D::DistSquared(FVector2D(P),V));
            Walk=FMath::Sqrt(Walk);
            Closest=FMath::Min(Closest,Walk);
            if (Delta>5. || Walk<180. || creek::bank({P.X*.01,P.Y*.01})<=0. || P.Z<242.) ++Errors;
            for (const auto& B : Layers[Existing])
                if (FVector::Dist2D(P,B.Key)<=B.Value.Extent.X) ++Errors;
            FVector Stand=FVector::ZeroVector;
            bool Conflict=false;
            if (Cane)
            {
                if (!Layers[Pruned].Contains(P) || !FMath::IsWithinInclusive(FMath::Abs(Angle.Pitch),3.999,7.001) ||
                    !FMath::IsWithinInclusive(FMath::Abs(Angle.Roll),3.999,7.001) ||
                    !FMath::IsWithinInclusive(Info.Scale.Z,.84999,1.25001)) ++Errors;
                for (auto& Pair : Counts) if (FVector::DistSquared2D(P,Pair.Key)<10000.)
                {
                    Stand=Pair.Key;
                    ++Pair.Value;
                    break;
                }
                if (Stand.IsZero()) ++Errors;
                for (const auto& Other : Layers[Stems])
                    if (P!=Other.Key && FVector::Dist2D(P,Other.Key)<26.99) ++Errors;
                Conflict=HitsRock(T,Info.Extent.Z*Info.Scale.Z,Layers[Mask]);
                Collisions+=Conflict;
            }
            else if (!SoilPoints.Contains(P)) ++Errors;
            if (Layer==Trees)
            {
                const double Tilt=FMath::RadiansToDegrees(FMath::Acos(Info.Up.Z));
                double H=0.;
                for (FVertexID V : Geometry->Vertices().GetElementIDs())
                    H=FMath::Max(H,T.TransformVector(FVector(Geometry->GetVertexPosition(V))).Z);
                Highest=FMath::Max(Highest,H);
                Shortest=FMath::Min(Shortest,H);
                if (H<1200. || H>2500. || Tilt<2.999 || Tilt>8.001) ++Errors;
            }
            if (Errors!=Before || Conflict)
                Failed+=FString::Printf(TEXT("%.2f,%.2f,%.2f,%s\n"),P.X,P.Y,P.Z,Conflict?TEXT("rock"):TEXT("placement"));
            CSV+=FString::Printf(TEXT("%s,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.5f,%.4f,%.4f,%.3f,%.4f,%d,%d\n"),
                *Name,P.X,P.Y,P.Z,Angle.Pitch,Angle.Roll,Angle.Yaw,Info.Scale.Z,Stand.X,Stand.Y,Walk,Delta,int(Conflict),Info.Seed);
        }
    }
    FString Summary=TEXT("x_cm,y_cm,z_cm,culms\n");
    int32 MinCount=10,MaxCount=0;
    for (const auto& Pair : Counts)
    {
        if (Pair.Value<5 || Pair.Value>9) ++Errors;
        MinCount=FMath::Min(MinCount,Pair.Value);
        MaxCount=FMath::Max(MaxCount,Pair.Value);
        Summary+=FString::Printf(TEXT("%.4f,%.4f,%.4f,%d\n"),Pair.Key.X,Pair.Key.Y,Pair.Key.Z,Pair.Value);
    }
    const int32 Total=Layers[Trees].Num()+Layers[Ferns].Num()+Layers[Stems].Num();
    UE_LOG(LogTemp,Display,TEXT("OceanPCG: forest %d/%d, errors=%d configuration=%d windHits=%d cluster=%d..%d crown=%.1f..%.1f cm trail=%.2f cm rootDelta=%.3f cm"),
        Found.Num(),Total,Errors,SettingsErrors,Collisions,MinCount,MaxCount,Shortest,Highest,Closest,MaxDelta);
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Task4");
    IFileManager::Get().MakeDirectory(*Folder,true);
    const auto UTF=FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
    return FFileHelper::SaveStringToFile(CSV,*(Folder/TEXT("forest.csv")),UTF) &&
        FFileHelper::SaveStringToFile(Summary,*(Folder/TEXT("stands.csv")),UTF) &&
        FFileHelper::SaveStringToFile(Failed,*(Folder/TEXT("violations.csv")),UTF) &&
        Found.Num()==Total && !Errors && !SettingsErrors && !Collisions;
}
bool Preview(UWorld* World,const FSnapshot& Layers,bool Close)
{
    const FString Package=Close?TEXT("/Game/OceanDev/L_Task4_InForest"):TEXT("/Game/OceanDev/L_Task4_Forest");
    if (FPaths::FileExists(FPackageName::LongPackageNameToFilename(Package,FPackageName::GetMapPackageExtension()))) return false;
    if (Close)
    {
        World->GetWorldSettings()->Tags.AddUnique(TEXT("OceanForestPreview"));
        return t0::GamePreview(World,Package);
    }
    return UEditorLoadingAndSavingUtils::SaveMap(World,Package);
}
}
