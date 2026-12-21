#include "OceanTerrainExportCommandlet.h"
#include "OceanSurvival/World/OceanTerrainReference.h"
#include "OceanSurvival/Core/Flora.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/Blueprint.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Landscape.h"
#include "LandscapeDataAccess.h"
#include "LandscapeInfo.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

namespace survey
{
constexpr TCHAR Map[] = TEXT("/Game/OceanDev/L_BinhMinh_PCG_Test");
constexpr TCHAR TrailBP[] = TEXT("/Game/OceanPCG/BP_TrailSpline");
constexpr TCHAR Reference[] = TEXT("/Game/OceanDev/T_BinhMinh_Reference");
constexpr TCHAR Preview[] = TEXT("/Game/OceanDev/M_BinhMinh_Survey");
constexpr int32 Quads = 127, Columns = 7, Rows = 5;
constexpr int32 Nx = Quads*Columns+1, Ny = Quads*Rows+1;
constexpr double Step = 10., ZScale = 16.;
const FVector Origin(-12945., -11175., 2500.);
const FBox2D Region(FVector2D(-12500,-11000), FVector2D(-4500,-5000));

FString Output() { return FPaths::ProjectSavedDir()/TEXT("Task1"); }

FVector Ground(double X, double Y)
{
    return FVector(X*100., Y*100., oceansurvey::Metres(X,Y)*100.);
}

// Same metre-wide finite difference as scenery::Mesh::land.
FVector Normal(double X, double Y)
{
    using oceansurvey::Metres;
    return FVector(Metres(X-.5,Y)-Metres(X+.5,Y), Metres(X,Y-.5)-Metres(X,Y+.5), 1).GetSafeNormal();
}

FString Filename(const FString& PackageName)
{
    return FPackageName::LongPackageNameToFilename(PackageName,
        PackageName == Map ? FPackageName::GetMapPackageExtension() : FPackageName::GetAssetPackageExtension());
}

bool SaveAsset(UObject* Asset)
{
    UPackage* Package = Asset->GetOutermost();
    FAssetRegistryModule::AssetCreated(Asset);
    Package->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    return UPackage::SavePackage(Package, Asset, *Filename(Package->GetName()), Args);
}

template<class T> T* CreateAsset(const FString& Name)
{
    return NewObject<T>(CreatePackage(*Name), *FPackageName::GetShortName(Name), RF_Public|RF_Standalone|RF_Transactional);
}

bool Sample(TArray<uint16>& Heights)
{
    Heights.SetNumUninitialized(Nx*Ny);
    double Low = DBL_MAX, High = -DBL_MAX;
    for (int32 J=0; J<Ny; ++J)
    for (int32 I=0; I<Nx; ++I)
    {
        const double Z = 100.*oceansurvey::Metres((Origin.X+I*Step)/100.,(Origin.Y+J*Step)/100.);
        if (!FMath::IsFinite(Z) || FMath::Abs(Z-Origin.Z) >= 255.99*ZScale) return false;
        Low = FMath::Min(Low,Z);
        High = FMath::Max(High,Z);
        Heights[J*Nx+I] = LandscapeDataAccess::GetTexHeight(float((Z-Origin.Z)/ZScale));
    }
    const FString Meta = FString::Printf(TEXT("{\"width\":%d,\"height\":%d,\"origin_cm\":[%.2f,%.2f,%.2f],")
        TEXT("\"scale\":[%.2f,%.2f,%.2f],\"mean_sea_cm\":0,\"min_cm\":%.5f,\"max_cm\":%.5f,")
        TEXT("\"layout\":\"R16 LE, +X north fastest, rows +Y east, Z=originZ+(sample-32768)*scaleZ/128\"}\n"),
        Nx,Ny,Origin.X,Origin.Y,Origin.Z,Step,Step,ZScale,Low,High);
    return FFileHelper::SaveStringToFile(Meta, *(Output()/TEXT("BinhMinh.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        && FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Heights.GetData()),Nx*Ny*2),
            *(Output()/TEXT("BinhMinh.r16")));
}

// A fixed reference for comparing editable spline instances against the existing game.
// Colours denote survey data, not the final foliage, water or ground material.
UMaterial* SurveyMaterial()
{
    TArray<FColor> Pixels;
    Pixels.SetNumUninitialized(Nx*Ny);
    const FVector Light = FVector(.53,.37,.76).GetSafeNormal();
    for (int32 J=0; J<Ny; ++J)
    for (int32 I=0; I<Nx; ++I)
    {
        const ocean::V P{(Origin.X+Step*I)*.01,(Origin.Y+Step*J)*.01};
        const double Z = oceansurvey::Metres(P.x,P.y);
        const FVector N = Normal(P.x,P.y);
        const double Bank = creek::bank(P), Path = island::forestTrack(P);
        auto Mix = [](FLinearColor A, FLinearColor B, double T)
        { return FMath::Lerp(A,B,float(FMath::Clamp(T,0.,1.))); };
        FLinearColor Land = Mix({.067,.20,.13},{.64,.67,.41},Z/56.);
        Land = Mix(Land,{.41,.36,.29},creek::ease(.18,.67,1.-N.Z));
        const float Contour = float(1.-creek::ease(.035,.12,std::abs(std::remainder(Z,2.))));
        Land *= (1.f-.29f*Contour);
        Land = Mix(Land,{.56,.39,.13},.70*(1.-creek::ease(1.69,1.82,Path)));
        Land = Mix(Land,{.52,.82,.72},1.-creek::ease(.05,.22,std::abs(Bank)));
        Land = Mix(Land,{.015,.34,.44},1.-creek::ease(-.20,-.02,Bank));
        Land *= float(.32+.96*FMath::Max(0.,N.Dot(Light)));
        Land = Mix(Land,{1.f,.78f,.32f},1.-creek::ease(.10,.21,Path));
        Land.A = 1.f;
        Pixels[J*Nx+I] = Land.ToFColorSRGB();
    }
    UTexture2D* Tex = CreateAsset<UTexture2D>(Reference);
    Tex->PreEditChange(nullptr);
    Tex->Source.Init(Nx,Ny,1,1,TSF_BGRA8,reinterpret_cast<const uint8*>(Pixels.GetData()));
    Tex->CompressionSettings = TC_EditorIcon;
    Tex->AddressX = TA_Clamp;
    Tex->AddressY = TA_Clamp;
    Tex->SRGB = true;
    Tex->PostEditChange();
    if (!SaveAsset(Tex)) return nullptr;
    UMaterial* Mat = CreateAsset<UMaterial>(Preview);
    Mat->PreEditChange(nullptr);
    Mat->SetShadingModel(MSM_Unlit);
    auto* Point = UMaterialEditingLibrary::CreateMaterialExpression(Mat,UMaterialExpressionWorldPosition::StaticClass(),-1080,0);
    auto* UV = CastChecked<UMaterialExpressionCustom>(UMaterialEditingLibrary::CreateMaterialExpression(Mat,UMaterialExpressionCustom::StaticClass(),-750,0));
    UV->Description = TEXT("Survey world cm to texel centres");
    UV->OutputType = CMOT_Float2;
    UV->Inputs.SetNum(1);
    UV->Inputs[0].InputName = TEXT("P");
    UV->Inputs[0].Input.Connect(0,Point);
    UV->Code = FString::Printf(TEXT("return (P.xy - float2(%.3f,%.3f)) / float2(%.3f,%.3f);"),
        Origin.X-.5*Step,Origin.Y-.5*Step,Nx*Step,Ny*Step);
    auto* SampleNode = CastChecked<UMaterialExpressionTextureSample>(UMaterialEditingLibrary::CreateMaterialExpression(Mat,UMaterialExpressionTextureSample::StaticClass(),-400,0));
    SampleNode->Texture = Tex;
    SampleNode->Coordinates.Connect(0,UV);
    Mat->GetEditorOnlyData()->EmissiveColor.Connect(0,SampleNode);
    Mat->PostEditChange();
    return SaveAsset(Mat) ? Mat : nullptr;
}

UBlueprint* Blueprint()
{
    if (FPaths::FileExists(Filename(TrailBP)))
        return LoadObject<UBlueprint>(nullptr,TrailBP);
    auto* BP = FKismetEditorUtilities::CreateBlueprint(AActor::StaticClass(),CreatePackage(TrailBP),
        TEXT("BP_TrailSpline"),BPTYPE_Normal,TEXT("OceanTerrainExport"));
    if (!BP || !BP->SimpleConstructionScript) return nullptr;
    USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
    USCS_Node* Node = SCS->CreateNode(USplineComponent::StaticClass(),TEXT("TrailPath"));
    auto* Template = CastChecked<USplineComponent>(Node->ComponentTemplate);
    Template->SetMobility(EComponentMobility::Static);
    Template->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Template->ComponentTags.AddUnique(TEXT("Trail"));
    Template->SetUnselectedSplineSegmentColor(FLinearColor(.0f, .9f, 1.f));
    SCS->AddNode(Node);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    FKismetEditorUtilities::CompileBlueprint(BP);
    if (BP->Status==BS_Error || !BP->GeneratedClass) return nullptr;
    BP->GeneratedClass->GetDefaultObject<AActor>()->Tags.AddUnique(TEXT("Trail"));
    return SaveAsset(BP) ? BP : nullptr;
}

TArray<FVector> Trail(bool Branch)
{
    TArray<FVector> Points;
    // forestTrack uses s=-X, 30..79 on the main line and s<51 on the bypass.
    // Start one interval inside the tile. The outermost collision edge is half-open.
    for (int32 I=1; I<=(Branch ? 42 : 154); ++I)
    {
        const double S = Branch && I==42 ? 50.999 : 40.5 + I*.25;
        const double Y = Branch ? -90.+.815*(S-31.) :
            -90.2-.97*std::sin(.211*(S-48.))+16.1*creek::ease(60.,78.,S);
        Points.Add(Ground(-S,Y));
    }
    return Points;
}

bool AddTrail(UWorld* World,UBlueprint* BP,bool Branch)
{
    TArray<FVector> Points = Trail(Branch);
    auto* Actor = World->SpawnActor<AActor>(BP->GeneratedClass,Points[0],FRotator::ZeroRotator);
    auto* Spline = Actor ? Actor->FindComponentByClass<USplineComponent>() : nullptr;
    if (!Spline) return false;
    Actor->SetActorLabel(Branch ? TEXT("Trail - Bypass") : TEXT("Trail - Bamboo ford"));
    Actor->Tags.AddUnique(TEXT("Trail"));
    Spline->SetSplinePoints(Points,ESplineCoordinateSpace::World,false);
    for (int32 Index=0; Index<Points.Num(); ++Index)
        Spline->SetSplinePointType(Index,ESplinePointType::Linear,false);
    Spline->bSplineHasBeenEdited = true;
    Spline->UpdateSpline();
    return true;
}

bool Create(TArray<uint16>& Heights)
{
    if (FPaths::FileExists(Filename(Map)))
    {
        UE_LOG(LogTemp,Error,TEXT("Survey map exists. Use -Verify to inspect it without overwriting edits."));
        return false;
    }
    UWorld* World = UEditorLoadingAndSavingUtils::NewBlankMap(false);
    if (!World) return false;
    World->GetWorldSettings()->DefaultGameMode = AGameModeBase::StaticClass();
    UBlueprint* BP = Blueprint();
    if (!BP || !BP->GeneratedClass || !BP->GeneratedClass->IsChildOf(AActor::StaticClass())) return false;
    UMaterial* Mat = FPaths::FileExists(Filename(Preview)) ? LoadObject<UMaterial>(nullptr,Preview) : SurveyMaterial();
    if (!Mat) return false;
    ALandscape* Land = World->SpawnActor<ALandscape>(Origin,FRotator::ZeroRotator);
    if (!Land) return false;
    Land->SetActorLabel(TEXT("Binh Minh - Terrain 10cm"));
    Land->LandscapeMaterial = Mat;
    Land->SetActorRelativeScale3D(FVector(Step,Step,ZScale));
    Land->CollisionMipLevel = 0;
    Land->SimpleCollisionMipLevel = 0;
    TMap<FGuid,TArray<uint16>> Data;
    Data.Add(FGuid(),MoveTemp(Heights));
    TMap<FGuid,TArray<FLandscapeImportLayerInfo>> Layers;
    Layers.Add(FGuid());
    Land->Import(FGuid::NewGuid(),0,0,Nx-1,Ny-1,1,Quads,Data,TEXT(""),Layers,
        ELandscapeImportAlphamapType::Additive,TArrayView<const FLandscapeLayer>());
    if (!Land->GetLandscapeInfo() || Land->LandscapeComponents.Num()!=Columns*Rows) return false;
    Land->GetLandscapeInfo()->UpdateLayerInfoMap(Land);
    Land->ForceUpdateLayersContent();
    if (!AddTrail(World,BP,false) || !AddTrail(World,BP,true)) return false;

    const FRotator View(-47.,-90.,0.);
    const FVector Eye = FVector(-8500,-8000,0) - View.Vector()*20000.
        + View.RotateVector(FVector(0,-173.,1484.));
    World->EditorViews.SetNum(4);
    World->EditorViews[3] = FLevelViewportInfo(Eye,View,10000.f);
    auto* Camera = World->SpawnActor<ACameraActor>(Eye,View);
    Camera->SetActorLabel(TEXT("Survey - Overview"));
    auto* Lens = Camera->GetCameraComponent();
    Lens->SetAspectRatio(4.f/3.f);
    Lens->SetFieldOfView(35.f);
    Lens->PostProcessSettings.bOverride_AutoExposureBias = true;
    Lens->PostProcessSettings.AutoExposureBias = -.75f;
    Lens->PostProcessSettings.bOverride_ColorOffset = true;
    Lens->PostProcessSettings.ColorOffset = FVector4(.004,.011,.015,0.);
    if (auto* Auto = FindFProperty<FByteProperty>(ACameraActor::StaticClass(),TEXT("AutoActivateForPlayer")))
        Auto->SetPropertyValue_InContainer(Camera,static_cast<uint8>(EAutoReceiveInput::Player0));
    // Do not let the default flying pawn obscure the survey surface.
    World->SpawnActor<APlayerStart>(Eye-View.Vector()*400.,View);
    return UEditorLoadingAndSavingUtils::SaveMap(World,Map);
}

struct FErrors
{
    TArray<double> Values;
    FVector Worst = FVector::ZeroVector;
    double Max = 0, P95 = 0;
    void Add(double Error, FVector P)
    {
        Values.Add(Error);
        if (Error > Max) { Max = Error; Worst = P; }
    }
    void Record(FString& CSV, const TCHAR* Label)
    {
        Values.Sort();
        if (!Values.IsEmpty()) P95 = Values[FMath::CeilToInt(.95*Values.Num())-1];
        CSV += FString::Printf(TEXT("%s,%d,%.5f,%.5f,%.2f,%.2f\n"),Label,Values.Num(),P95,Max,Worst.X,Worst.Y);
    }
};

bool Verify()
{
    UWorld* World = UEditorLoadingAndSavingUtils::LoadMap(Filename(Map));
    if (!World || World->GetWorldSettings()->DefaultGameMode != AGameModeBase::StaticClass()) return false;
    ALandscape* Land = nullptr;
    for (TActorIterator<ALandscape> It(World); It; ++It)
    {
        if (Land) return false;
        Land = *It;
    }
    if (!Land || Land->LandscapeComponents.Num()!=Columns*Rows ||
        !Land->GetActorLocation().Equals(Origin,.001) ||
        !Land->GetActorScale3D().Equals(FVector(Step,Step,ZScale),.001)) return false;

    int32 Miss = 0, Tests = 0;
    FErrors Walk, Stakes, Banks, Wall, Mesh, Angles, Smooth, XY, TrailZ, TrailSurface, Seams;
    const auto Trace = [&](FVector P, FHitResult& Hit)
    {
        ++Tests;
        if (!World->LineTraceSingleByChannel(Hit,FVector(P.X,P.Y,7500),FVector(P.X,P.Y,-1500),ECC_Visibility) ||
            Hit.GetActor()!=Land)
        {
            if (++Miss<=3) UE_LOG(LogTemp,Error,TEXT("Landscape trace missed %s"),*P.ToString());
            return false;
        }
        return true;
    };
    const auto Probe = [&](FVector P, FVector N, FErrors& Category)
    {
        FHitResult Hit;
        if (!Trace(P,Hit)) return;
        const double Dz = FMath::Abs(Hit.ImpactPoint.Z-P.Z);
        Category.Add(Dz,P);
        if (&Category == &Mesh)
        {
            const double Dot = FMath::Clamp(Hit.ImpactNormal.Dot(N),-1.,1.);
            Angles.Add(FMath::RadiansToDegrees(FMath::Acos(Dot)),P);
            // Compare with the same one-metre stencil the original land mesh uses.
            FHitResult W,E,S,T;
            if (Trace(P-FVector(50,0,0),W) && Trace(P+FVector(50,0,0),E) &&
                Trace(P-FVector(0,50,0),S) && Trace(P+FVector(0,50,0),T))
            {
                const FVector Filtered(W.ImpactPoint.Z-E.ImpactPoint.Z,S.ImpactPoint.Z-T.ImpactPoint.Z,100.);
                const double Cosine = FMath::Clamp(Filtered.GetSafeNormal().Dot(N),-1.,1.);
                Smooth.Add(FMath::RadiansToDegrees(FMath::Acos(Cosine)),P);
            }
        }
        else if (&Category==&Walk && N.Z>.85 && island::forestTrack({P.X*.01,P.Y*.01})<3.5)
            Stakes.Add(Dz,P);
    };

    // Sample between vertices on a 25 cm lattice. Keep the cliff and river out of the dry-ground percentile.
    for (double X=Region.Min.X+12.5; X<Region.Max.X; X+=25.)
    for (double Y=Region.Min.Y+12.5; Y<Region.Max.Y; Y+=25.)
    {
        const ocean::V At{X*.01,Y*.01};
        const FVector P = Ground(At.x,At.y), N = Normal(At.x,At.y);
        if (P.Z>150 && N.Z>.72 && creek::bank(At)>0.) Probe(P,N,Walk);
        else Probe(P,N,Wall);
    }
    for (double S=45.; S<=125.; S+=.125)
    for (double Side : {-1.,1.})
    {
        const double Y = creek::axis(S)+Side*creek::width(S);
        Probe(Ground(-S,Y),Normal(-S,Y),Banks);
    }
    for (int32 I=1; I<Columns; ++I)
    for (int32 J=1; J<Rows; ++J)
    for (double DX : {-1.,0.,1.})
    for (double DY : {-1.,0.,1.})
    {
        const double X=(Origin.X+I*Quads*Step+DX)*.01, Y=(Origin.Y+J*Quads*Step+DY)*.01;
        Probe(Ground(X,Y),Normal(X,Y),Seams);
    }
    oceansurvey::VisitLand(Region,[&](FVector P,FVector N) { Probe(P,N,Mesh); });

    int32 Visited = 0;
    UBlueprint* BP = LoadObject<UBlueprint>(nullptr,TrailBP);
    if (!BP || !BP->GeneratedClass || BP->Status==BS_Error) return false;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("Trail"))) continue;
        auto* Spline = It->FindComponentByClass<USplineComponent>();
        if (!It->IsA(BP->GeneratedClass) || !Spline || !Spline->ComponentHasTag(TEXT("Trail"))) return false;
        const int32 Count = Spline->GetNumberOfSplinePoints();
        const bool Branch = Count<100;
        const int32 Flag = Branch ? 2 : 1;
        const TArray<FVector> Expected = Trail(Branch);
        if ((Visited&Flag) || Expected.Num()!=Count) return false;
        Visited |= Flag;
        for (int32 I=0; I<Count; ++I)
            if (!Expected[I].Equals(Spline->GetLocationAtSplinePoint(I,ESplineCoordinateSpace::World),.01)) return false;
        for (int32 K=0; K<=(Count-1)*4; ++K)
        {
            const FVector P = Spline->GetLocationAtSplineInputKey(K*.25f,ESplineCoordinateSpace::World);
            const ocean::V At{P.X*.01,P.Y*.01};
            XY.Add(island::forestTrack(At)*100.,P);
            TrailZ.Add(FMath::Abs(P.Z-100.*oceansurvey::Metres(At.x,At.y)),P);
            Probe(P,Normal(At.x,At.y),TrailSurface);
        }
    }

    FString Text = TEXT("metric,count,p95,max,worst_x_cm,worst_y_cm\n");
    Walk.Record(Text,TEXT("walk_cm"));
    Stakes.Record(Text,TEXT("potential_stakes_cm"));
    Wall.Record(Text,TEXT("steep_low_or_channel_cm"));
    Banks.Record(Text,TEXT("bank_cm"));
    Seams.Record(Text,TEXT("seams_cm"));
    Mesh.Record(Text,TEXT("original_land_vertices_cm"));
    Angles.Record(Text,TEXT("face_vs_smoothed_normal_deg"));
    Smooth.Record(Text,TEXT("same_stencil_normal_deg"));
    XY.Record(Text,TEXT("trail_east_cm"));
    TrailZ.Record(Text,TEXT("trail_height_cm"));
    TrailSurface.Record(Text,TEXT("trail_to_collision_cm"));
    UE_LOG(LogTemp,Display,TEXT("OceanSurvey: %d traces, %d misses, trail bits %d\n%s"),Tests,Miss,Visited,*Text);
    if (!FFileHelper::SaveStringToFile(Text,*(Output()/TEXT("verification.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) return false;
    return Miss==0 && Visited==3 && Walk.Values.Num()>0 && Walk.P95<=3 && Stakes.Values.Num()>0 &&
        Stakes.Max<=5 && Mesh.Values.Num()>0 && Smooth.P95<1 && Banks.P95<=3 && Seams.P95<=3 &&
        XY.Max<1 && TrailZ.Max<3 && TrailSurface.Max<3;
}

} // namespace survey

UOceanTerrainExportCommandlet::UOceanTerrainExportCommandlet()
{
    IsEditor = true;
    IsServer = false;
    IsClient = false;
    LogToConsole = true;
}

int32 UOceanTerrainExportCommandlet::Main(const FString& Params)
{
    IFileManager::Get().MakeDirectory(*survey::Output(),true);
    if (FParse::Param(*Params,TEXT("Verify"))) return survey::Verify() ? 0 : 2;
    TArray<uint16> Heights;
    if (!survey::Sample(Heights)) return 1;
    if (FParse::Param(*Params,TEXT("HeightOnly"))) return 0;
    if (!FApp::CanEverRender())
    {
        UE_LOG(LogTemp, Error, TEXT("Landscape import requires -AllowCommandletRendering without -NullRHI."));
        return 1;
    }
    // UE 5.9 can render a synthetic landscape merge view without a full fog scene.
    // Limit the workaround to this editor commandlet, never change the game's .ini.
    if (auto* Fog = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog")))
        Fog->Set(0,ECVF_SetByCode);
    return survey::Create(Heights) ? 0 : 1;
}

