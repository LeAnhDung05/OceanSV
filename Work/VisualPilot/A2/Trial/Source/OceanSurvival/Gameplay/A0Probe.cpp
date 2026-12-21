#include "OceanPawn.h"
#if WITH_EDITOR
#include "A0Run.h"
#include "../World/OceanWorld.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "ContentStreaming.h"
#include "FXRenderingUtils.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PrimitiveSceneProxy.h"
#include "RenderUtils.h"
#include "SceneViewExtension.h"
#include "StaticMeshResources.h"
#include "UnrealClient.h"

class FA0View final : public FWorldSceneViewExtension
{
public:
    FA0View(const FAutoRegister& Auto,UWorld* W): FWorldSceneViewExtension(Auto,W) {}
    TAtomic<bool> Measure{false};
    virtual void PreRenderView_RenderThread(FRDGBuilder&,FSceneView& V) override
    {
        if(V.bIsSceneCapture || !Measure.Exchange(false)) return;
        const FIntPoint Raw=UE::FXRenderingUtils::GetRawViewRectUnsafe(V).Size();
        const float Fraction=float(Raw.X)/V.UnscaledViewRect.Width();
        auto& Post=V.FinalPostProcessSettings;
        UE_LOG(LogTemp,Display,TEXT("A0 render %s internal=%s AA=%d primary=%.4f secondary=%.4f GI=%d GIflags=%d exposure=%d min=%.3f max=%.3f bias=%.3f buffer=%s lit=%d"),
            *V.UnscaledViewRect.Size().ToString(),*Raw.ToString(),int32(V.AntiAliasingMethod),Fraction,V.Family->SecondaryViewFraction,
            int32(Post.DynamicGlobalIlluminationMethod),int32(V.Family->EngineShowFlags.LumenGlobalIllumination),
            int32(Post.AutoExposureMethod),Post.AutoExposureMinBrightness,Post.AutoExposureMaxBrightness,Post.AutoExposureBias,
            *V.CurrentBufferVisualizationMode.ToString(),int32(V.Family->EngineShowFlags.Lighting));
    }
};

namespace
{
bool Inside(FVector P){return FMath::Abs(P.X+6000)<=600 && FMath::Abs(P.Y+9100)<=600;}
void Materials(UPrimitiveComponent* C,UStaticMesh* M,TSet<UMaterialInterface*>& Seen)
{
    for(int I=0;I<C->GetNumMaterials();++I)
    {
        auto* MI=C->GetMaterial(I);
        if(!MI) continue;
        auto* Base=MI->GetMaterial();
        auto* Dyn=Cast<UMaterialInstanceDynamic>(MI);
        UE_LOG(LogTemp,Display,TEXT("A0 slot %s %d %s default=%s current=%s parent=%s base=%s two=%d blend=%d"),
            *C->GetName(),I,M?*M->GetStaticMaterials()[I].MaterialSlotName.ToString():TEXT("Section"),
            M?*GetPathNameSafe(M->GetMaterial(I)):TEXT("-"),*MI->GetPathName(),Dyn?*GetPathNameSafe(Dyn->Parent):TEXT("-"),
            *GetPathNameSafe(Base),MI->IsTwoSided(),int32(MI->GetBlendMode()));
        if(Seen.Contains(MI)) continue;
        Seen.Add(MI);
        TArray<UTexture*> Textures;
        MI->GetUsedTextures(Textures,{},GMaxRHIShaderPlatform);
        for(auto* T:Textures) if(auto* Tex=Cast<UTexture2D>(T))
            UE_LOG(LogTemp,Display,TEXT("A0 tex %s %s %dx%d sRGB=%d compression=%d resident=%d/%d"),
                *Base->GetName(),*Tex->GetPathName(),Tex->GetSizeX(),Tex->GetSizeY(),int(Tex->SRGB),
                int(Tex->CompressionSettings),Tex->GetNumResidentMips(),Tex->GetNumMips());
    }
}
void Inventory(UWorld* World,AOceanWorld* Islands,const FString& Name)
{
    int32 Total=0,Near=0,Other=0,PCG=0,Landscape=0,Worlds=0;
    TSet<UMaterialInterface*> Seen;
    for(TActorIterator<AActor> It(World);It;++It)
    {
        FString Type=It->GetClass()->GetName();
        PCG+=Type.Contains(TEXT("PCG"));
        Landscape+=Type.Contains(TEXT("Landscape"));
        Worlds+=Type==TEXT("OceanWorld");
        TInlineComponentArray<UInstancedStaticMeshComponent*> Groups(*It);
        for(auto* C:Groups)
        {
            UStaticMesh* M=C->GetStaticMesh();
            Total+=C->GetInstanceCount();
            if(*It!=Islands) Other+=C->GetInstanceCount();
            if(!M) continue;
            int32 Local=0;
            for(int32 I=0;I<C->GetInstanceCount();++I)
            {
                FTransform Tr;
                if(!C->GetInstanceTransform(I,Tr,true) || !Inside(Tr.GetLocation())) continue;
                ++Local;
                auto P=Tr.GetLocation();
                UE_LOG(LogTemp,Display,TEXT("A0 instance %s %s %s %d %.4f %.4f %.4f %.4f %.6f"),
                    *Name,*C->GetName(),*M->GetName(),I,P.X,P.Y,P.Z,Tr.Rotator().Yaw,Tr.GetScale3D().X);
            }
            Near+=Local;
            if(!Local) continue;
            auto* Proxy=C->GetSceneProxy();
            FString LOD;
            auto& Levels=M->GetRenderData()->LODResources;
            for(int I=0;I<Levels.Num();++I)
                LOD+=FString::Printf(TEXT(" %d:%dtris/%duv@%.3f"),I,Levels[I].GetNumTriangles(),Levels[I].GetNumTexCoords(),M->GetRenderData()->ScreenSize[I].GetValue());
            UE_LOG(LogTemp,Display,TEXT("A0 mesh %s %s %s local=%d total=%d seed=%d shadows=%d DF=%d naniteAsset=%d proxy=%d naniteDraw=%d forced=%d%s"),
                *C->GetPathName(),*C->GetClass()->GetName(),*M->GetPathName(),Local,C->GetInstanceCount(),C->InstancingRandomSeed,int(C->CastShadow),
                int(C->bAffectDistanceFieldLighting),M->GetNaniteSettings().bEnabled,Proxy!=nullptr,Proxy && Proxy->IsNaniteMesh(),C->ForcedLodModel,*LOD);
            Materials(C,M,Seen);
        }
    }
    TInlineComponentArray<UProceduralMeshComponent*> Surfaces(Islands);
    for(auto* C:Surfaces)
    {
        auto* Mat=C->GetMaterial(0);
        if(!Mat || !Mat->GetMaterial()->GetName().StartsWith(TEXT("M_Coast"))) continue;
        auto Box=C->Bounds.GetBox();
        if(Box.Max.X<-6600||Box.Min.X>-5400||Box.Max.Y<-9700||Box.Min.Y>-8500) continue;
        auto* Section=C->GetProcMeshSection(0);
        UE_LOG(LogTemp,Display,TEXT("A0 terrain %s %s vertices=%d triangles=%d"),*C->GetPathName(),*Box.ToString(),
            Section?Section->ProcVertexBuffer.Num():0,Section?Section->ProcIndexBuffer.Num()/3:0);
        Materials(C,nullptr,Seen);
    }
    UE_LOG(LogTemp,Display,TEXT("A0 count %s world=%s oceans=%d instances=%d local=%d other=%d PCGactors=%d Landscape=%d"),
        *Name,*World->GetPathName(),Worlds,Total,Near,Other,PCG,Landscape);
}
void Settings(UOceanLook* Look)
{
    auto P=GMaxRHIShaderPlatform;
    UE_LOG(LogTemp,Display,TEXT("A0 forward=%d lumenSupport=%d naniteSupport=%d VSMsupport=%d useVSM=%d Look=%s foliage=%.3f relief=%.3f breeze=%.3f"),
        IsForwardShadingEnabled(P),DoesPlatformSupportLumenGI(P),DoesPlatformSupportNanite(P),DoesPlatformSupportVirtualShadowMaps(P),
        UseVirtualShadowMaps(P),*Look->GetPathName(),Look->Foliage,Look->Relief,Look->Breeze);
    for(auto Key:{TEXT("r.ScreenPercentage"),TEXT("r.AntiAliasingMethod"),TEXT("r.Shadow.Virtual.Enable"),TEXT("r.ShadowQuality"),TEXT("r.DynamicGlobalIlluminationMethod"),
        TEXT("r.Lumen.DiffuseIndirect.Allow"),TEXT("r.Lumen.Reflections.Allow"),TEXT("r.Nanite"),TEXT("r.VSync"),TEXT("t.MaxFPS"),TEXT("r.ForceLOD"),
        TEXT("r.StaticMeshLODDistanceScale"),TEXT("foliage.ForceLOD"),TEXT("r.Streaming.PoolSize"),TEXT("r.Streaming.MipBias"),TEXT("r.TextureStreaming"),
        TEXT("sg.ResolutionQuality"),TEXT("sg.ViewDistanceQuality"),TEXT("sg.AntiAliasingQuality"),TEXT("sg.ShadowQuality"),TEXT("sg.GlobalIlluminationQuality"),
        TEXT("sg.ReflectionQuality"),TEXT("sg.PostProcessQuality"),TEXT("sg.TextureQuality"),TEXT("sg.EffectsQuality"),TEXT("sg.FoliageQuality"),TEXT("sg.ShadingQuality"),TEXT("sg.LandscapeQuality")})
        if(auto* V=IConsoleManager::Get().FindConsoleVariable(Key)) UE_LOG(LogTemp,Display,TEXT("A0 setting %s=%s"),Key,*V->GetString());
}
UPrimitiveComponent* FindComponent(AOceanWorld* Islands,FVector Eye,const FString& Target)
{
    TInlineComponentArray<UPrimitiveComponent*> Parts(Islands);
    double Best=DBL_MAX;
    UPrimitiveComponent* Result=nullptr;
    for(auto* C:Parts)
    {
        if(auto* Inst=Cast<UInstancedStaticMeshComponent>(C))
        {
            if(GetNameSafe(Inst->GetStaticMesh())!=Target) continue;
            for(int I=0;I<Inst->GetInstanceCount();++I)
            {
                FTransform T;
                Inst->GetInstanceTransform(I,T,true);
                const double D=FVector::DistSquared2D(T.GetLocation(),Eye);
                if(Inside(T.GetLocation()) && D<Best) { Best=D; Result=C; }
            }
        }
        else if(Target==TEXT("Ground") && C->IsA<UProceduralMeshComponent>() && C->GetMaterial(0)
            && C->GetMaterial(0)->GetMaterial()->GetName().StartsWith(TEXT("M_Coast")) && C->Bounds.GetBox().IsInsideXY(Eye))
            return C;
    }
    return Result;
}
}

void AOceanPawn::ProbeFrame(float Dt)
{
    auto& R=*Pilot;
    if(FScreenshotRequest::IsScreenshotRequested()) return;
    if(auto* C=R.Hidden.Get())
    {
        if(R.Frame==0)
        {
            C->SetVisibility(true);
            UE_LOG(LogTemp,Display,TEXT("A0 restored %s visible=%d"),*C->GetPathName(),C->IsVisible());
            R.Hidden.Reset();
        }
    }
    if(R.Pass>=R.Plan.Num())
    {
        if(GetWorld()->WorldType==EWorldType::PIE) GetWorld()->GetWorldSettings()->Tags.AddUnique(TEXT("A0Stop"));
        else FPlatformMisc::RequestExit(false);
        return;
    }
    TArray<FString> A;
    if(R.Plan[R.Pass].ParseIntoArrayWS(A)!=11) { ++R.Pass; return; }
    auto* VP=GetWorld()->GetGameViewport();
    if(!VP || !VP->Viewport) return;
    auto& Mode=A[10];
    FString Name=A[0]+TEXT("_")+Mode;
    if(!R.Frame)
    {
        if(!R.Observer)
        {
            R.Observer=FSceneViewExtensions::NewExtension<FA0View>(GetWorld());
            Settings(Look);
        }
        auto Num=[&](int I){return FCString::Atod(*A[I]);};
        ++Session.revision;
        PilotPose(Num(2),Num(3),Num(6),Num(4),Num(5),Num(1),Dt);
        auto& PP=View->PostProcessSettings;
        PP.bOverride_AutoExposureMinBrightness=PP.bOverride_AutoExposureMaxBrightness=(Mode!=TEXT("Game"));
        PP.AutoExposureMinBrightness=PP.AutoExposureMaxBrightness=.80f;
        const bool Buffer=Mode==TEXT("BaseColor") || Mode==TEXT("WorldNormal") || Mode==TEXT("Roughness");
        auto* CVar=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
        if(CVar) CVar->Set(Buffer?*Mode:TEXT("None"),ECVF_SetByConsole);
        const bool Lumen=Mode==TEXT("Overview") || Mode==TEXT("LumenScene") || Mode==TEXT("SurfaceCache");
        VP->SetCurrentLumenVisualizationMode(Lumen?FName(*Mode):NAME_None);
        VP->SetViewMode(Lumen?VMI_VisualizeLumen:Buffer?VMI_VisualizeBuffer:Mode==TEXT("LightingOnly")?VMI_LightingOnly:Mode==TEXT("LOD")?VMI_LODColoration:VMI_Lit);
        if(Mode.StartsWith(TEXT("SM_")) || Mode==TEXT("Ground"))
        {
            auto* C=FindComponent(Islands,View->GetComponentLocation(),Mode);
            if(!C || !C->IsVisible()) { UE_LOG(LogTemp,Error,TEXT("A0 invalid target %s"),*Name); ++R.Pass; return; }
            R.Hidden=C;
            C->SetVisibility(false);
            UE_LOG(LogTemp,Display,TEXT("A0 hide %s %s visible=%d"),*Name,*C->GetPathName(),C->IsVisible());
        }
    }
    if(++R.Frame==32)
    {
        if(Mode==TEXT("Lit") || Mode==TEXT("Regen")) Inventory(GetWorld(),Islands,Name);
        R.Observer->Measure=true;
    }
    if(R.Frame<40) return;
    if(IStreamingManager::Get().GetRenderAssetStreamingManager().GetNumWantingResources() && R.Frame<300) return;
    auto Sky=ocean::climate(Session.time);
    UE_LOG(LogTemp,Display,TEXT("A0 shot %s mode=%d pose=%s %s FOV=%.2f hour=%.4f clock=%.3f wind=%.4f,%.4f force=%.4f cloud=%.4f rain=%.4f wet=%.4f swell=%.4f waiting=%d"),
        *Name,VP->ViewModeIndex,*View->GetComponentLocation().ToString(),*View->GetComponentRotation().ToString(),View->FieldOfView,Session.hour(),Session.time,
        Sky.wind.x,Sky.wind.y,Sky.force,Sky.cloud,Sky.rain,Sky.wet,Sky.swell,IStreamingManager::Get().GetRenderAssetStreamingManager().GetNumWantingResources());
    FScreenshotRequest::RequestScreenshot(R.Folder/(Name+TEXT(".png")),false,false,false);
    ++R.Pass;
    R.Frame=0;
}
#endif
