#include "OceanWorld.h"
#if WITH_EDITOR
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "PCGVolume.h"
#endif
#include "Scenery.h"
#include "../Visuals/Grove.h"
#include "../Visuals/FabGrove.h"
#include "../Visuals/FabAccents.h"
#include "../Visuals/ArchipelagoGrove.h"
#include "../Visuals/FabPerfOverlay.h"
#include "../Visuals/Coastline.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "RenderUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "../OceanLook.h"
#include "../Core/Stream.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/RuntimeVirtualTextureComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"
#include "VT/RuntimeVirtualTexture.h"

AOceanWorld::AOceanWorld()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Archipelago")));
    Atmosphere=CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
    Atmosphere->SetupAttachment(RootComponent);
    Atmosphere->MultiScatteringFactor=1.28f;
    Atmosphere->RayleighScatteringScale=.034f;
    Atmosphere->MieScatteringScale=.0034f;
    Atmosphere->MieAnisotropy=.80f;
    Atmosphere->AerialPespectiveViewDistanceScale=1.08f;
    Atmosphere->GroundAlbedo=FColor(52,130,158);

    VolumetricClouds=CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("VolumetricClouds"));
    VolumetricClouds->SetupAttachment(RootComponent);
    VolumetricClouds->LayerBottomAltitude=2.0f;
    VolumetricClouds->LayerHeight=5.2f;
    VolumetricClouds->TracingStartMaxDistance=320.f;
    VolumetricClouds->TracingMaxDistance=120.f;
    VolumetricClouds->bUsePerSampleAtmosphericLightTransmittance=true;
    VolumetricClouds->SkyLightCloudBottomOcclusion=.16f;
    VolumetricClouds->ViewSampleCountScale=1.45f;
    VolumetricClouds->ShadowViewSampleCountScale=.60f;
    VolumetricClouds->GroundAlbedo=FColor(56,134,162);

    AmbientLight=CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
    AmbientLight->SetupAttachment(RootComponent);
    AmbientLight->SetMobility(EComponentMobility::Movable);
    AmbientLight->SetRealTimeCaptureEnabled(true);
    AmbientLight->bLowerHemisphereIsBlack=false;
    AmbientLight->SetLowerHemisphereColor(FLinearColor(.075f,.115f,.110f));
    AmbientLight->SetIntensity(1.48f);

    Sun=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
    Sun->SetupAttachment(RootComponent);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetDynamicShadowDistanceMovableLight(28500);
    Sun->SetDynamicShadowCascades(3);
    Sun->SetCascadeDistributionExponent(4.65f);
    Sun->SetCastShadows(true);
    Sun->ShadowBias=.35f;
    Sun->ShadowSlopeBias=.38f;
    Sun->ContactShadowLength=.11f;
    Sun->ContactShadowLengthInWS=false;
    Sun->SetLightSourceAngle(1.18f);
    Sun->bCastCloudShadows=true;
    Sun->CloudShadowStrength=.65f;
    Sun->CloudShadowOnAtmosphereStrength=.72f;
    Sun->CloudShadowOnSurfaceStrength=.37f;
    Sun->CloudShadowExtent=32.f;
    Sun->SetCastVolumetricShadow(true);
    Sun->SetEnableLightShaftOcclusion(true);
    Sun->SetVolumetricScatteringIntensity(2.6f);

    Moon=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
    Moon->SetupAttachment(RootComponent);
    Moon->SetMobility(EComponentMobility::Movable);
    Moon->SetAtmosphereSunLight(false);
    Moon->SetCastShadows(false);
    Moon->SetLightColor(FLinearColor(.38f,.56f,1.f));
    Moon->SetRelativeRotation(FRotator(-55.,165.,0.));
    Moon->SetIntensity(.45f);

    Fog=CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Haze"));
    Fog->SetupAttachment(RootComponent);
    Fog->SetFogDensity(.010f);
    Fog->StartDistance=420.f;
    Fog->FogMaxOpacity=.62f;
    Fog->FogInscatteringLuminance=FLinearColor(.30f,.58f,.90f);
    Fog->DirectionalInscatteringExponent=6.0f;
    Fog->DirectionalInscatteringStartDistance=9000.f;
    Fog->DirectionalInscatteringLuminance=FLinearColor(.98f,.78f,.52f);
    // Subtle secondary distant Aerial Perspective layer: separates outer islands & ridges in blue haze without washing out sky/sunset!
    Fog->SecondFogData.FogDensity=.0018f;
    Fog->SecondFogData.FogHeightFalloff=.085f;
    Fog->SecondFogData.FogHeightOffset=0.f;
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogDistance(10500.f);
    Fog->SetVolumetricFogScatteringDistribution(.82f);
    Fog->SetVolumetricFogAlbedo(FColor(212,226,232));
    Fog->SetFogHeightFalloff(.22f);

    PostProcess=CreateDefaultSubobject<UPostProcessComponent>(TEXT("Grading"));
    PostProcess->SetupAttachment(RootComponent);
    PostProcess->bUnbound=true;
    PostProcess->bEnabled=true;
    PostProcess->Priority=10.f;
    {
        auto& S=PostProcess->Settings;
        S.bOverride_DynamicGlobalIlluminationMethod=true;
        S.DynamicGlobalIlluminationMethod=EDynamicGlobalIlluminationMethod::Lumen;
        S.bOverride_ReflectionMethod=true;
        S.ReflectionMethod=EReflectionMethod::Lumen;
        S.bOverride_LumenSceneLightingQuality=true;
        S.LumenSceneLightingQuality=.75f;
        S.bOverride_LumenFinalGatherQuality=true;
        S.LumenFinalGatherQuality=.80f;
        S.bOverride_LumenReflectionQuality=true;
        S.LumenReflectionQuality=.75f;
        S.bOverride_LumenFrontLayerTranslucencyReflections=true;
        S.LumenFrontLayerTranslucencyReflections=false;
        S.bOverride_LumenSkylightLeaking=true;
        S.LumenSkylightLeaking=.09f;
        S.bOverride_LumenDiffuseColorBoost=true;
        S.LumenDiffuseColorBoost=1.12f;
        S.bOverride_IndirectLightingIntensity=true;
        S.IndirectLightingIntensity=1.14f;
        // Tightly clamped Eye Adaptation: bright sunlit beaches never clip, while dense bamboo shade lifts naturally ~0.9 EV.
        S.bOverride_AutoExposureMethod=true;
        S.AutoExposureMethod=EAutoExposureMethod::AEM_Histogram;
        S.bOverride_AutoExposureMinBrightness=true;
        S.AutoExposureMinBrightness=.42f;
        S.bOverride_AutoExposureMaxBrightness=true;
        S.AutoExposureMaxBrightness=1.25f;
        S.bOverride_AutoExposureBias=true;
        S.AutoExposureBias=.24f;
        S.bOverride_AutoExposureSpeedUp=true;
        S.AutoExposureSpeedUp=4.f;
        S.bOverride_AutoExposureSpeedDown=true;
        S.AutoExposureSpeedDown=3.f;
        // Filmic ACES tonemapper with lifted toe so dawn palms & shadows retain lush detail.
        S.bOverride_FilmSlope=true;
        S.FilmSlope=.88f;
        S.bOverride_FilmToe=true;
        S.FilmToe=.46f;
        S.bOverride_FilmShoulder=true;
        S.FilmShoulder=.32f;
        S.bOverride_BloomIntensity=true;
        S.BloomIntensity=.32f;
        S.bOverride_BloomThreshold=true;
        S.BloomThreshold=1.15f;
        S.bOverride_VignetteIntensity=true;
        S.VignetteIntensity=.16f;
        S.bOverride_WhiteTemp=true;
        S.WhiteTemp=6500.f;
        S.bOverride_ColorSaturation=true;
        S.ColorSaturation=FVector4(1.05,1.05,1.05,1.);
        S.bOverride_ColorContrast=true;
        S.ColorContrast=FVector4(1.03,1.03,1.03,1.);
        S.bOverride_ColorGamma=true;
        S.ColorGamma=FVector4(1.,1.,1.,1.);
        S.bOverride_ColorGain=true;
        S.ColorGain=FVector4(1.,1.,1.,1.);
        S.bOverride_ColorGainShadows=true;
        S.ColorGainShadows=FVector4(1.,1.,1.,1.);
    }

    // Runtime Virtual Texture volumes covering the ENTIRE 3-island archipelago (1280x960x145 m)
    // so rocks & tree roots on Binh Minh, San Ho AND Mom Da all receive seamless RVT terrain blending.
    RvtColorVolume=CreateDefaultSubobject<URuntimeVirtualTextureComponent>(TEXT("RVTColorVolume"));
    RvtColorVolume->SetupAttachment(RootComponent);
    RvtColorVolume->SetRelativeLocation(FVector(-78000.,-60000.,-2500.));
    RvtColorVolume->SetRelativeScale3D(FVector(128000.,96000.,14500.));

    RvtHeightVolume=CreateDefaultSubobject<URuntimeVirtualTextureComponent>(TEXT("RVTHeightVolume"));
    RvtHeightVolume->SetupAttachment(RootComponent);
    RvtHeightVolume->SetRelativeLocation(FVector(-78000.,-60000.,-2500.));
    RvtHeightVolume->SetRelativeScale3D(FVector(128000.,96000.,14500.));

    FireLight=CreateDefaultSubobject<UPointLightComponent>(TEXT("Firelight"));
    FireLight->SetupAttachment(RootComponent);
    FireLight->SetMobility(EComponentMobility::Movable);
    FireLight->SetCastShadows(false);
    FireLight->SetLightColor(FLinearColor(1.f,.29f,.045f));
    FireLight->SetAttenuationRadius(850);
    FireLight->SetVisibility(false);

    Ambient=CreateDefaultSubobject<UAudioComponent>(TEXT("Breakers"));
    Ambient->SetupAttachment(RootComponent);
    Ambient->bAutoActivate=false;
    Ambient->bAllowSpatialization=false;
}

UProceduralMeshComponent* AOceanWorld::Layer(UMaterialInterface* Material,bool Shadows)
{
    auto* Part=NewObject<UProceduralMeshComponent>(this);
    Part->SetupAttachment(RootComponent);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(Shadows);
    Part->SetMaterial(0,Material);
    Part->RegisterComponent();
    return Part;
}

UMaterialInterface* AOceanWorld::Surface() const { return PlantMaterial.Get(); }
UMaterialInterface* AOceanWorld::SkinSurface() const { return HandSkinMaterial ? HandSkinMaterial.Get() : PlantMaterial.Get(); }

namespace
{
// The original cinematic settings are still available for comparisons (-OceanReference).
// Read once, after the project settings and any command-line -ini overrides load.
struct FOceanCinematic
{
    bool bReference=FParse::Param(FCommandLine::Get(),TEXT("OceanReference"));
    float SunStep=0.075f;
    int32 ProbeSpacing=24;
    int32 OctaRes=8;
    int32 TraceMeshSDFs=0;
    float LumenSceneQuality=0.90f;
    float LumenFGQuality=0.90f;
    float LumenReflQuality=0.85f;
    float LumenCardRefresh=0.08f;
    int32 LumenDirectUpdate=48;
    int32 LumenRadiosityUpdate=96;
    int32 LumenProbeBudget=100;
    int32 LumenAdaptiveProbes=4;
    int32 LumenReflDownsample=2;
    float TSRHistory=100.f;
    int32 TSRR11G11B10=1;
    int32 TSRUpdateQuality=2;
    int32 TSRRejectionAA=2;
    int32 TSRTileOverscan=2;
    int32 VsmWpoLodBias=0;
    float VsmLodBias=0.25f;
    int32 VsmSmrtRays=2;
    int32 WpoDisableDistance=2200;
    int32 CloudMaxSamples=80;
    int32 CloudShadowSamples=24;
    int32 CloudShadowRes=384;
    float CloudSampleScale=1.45f;
    float CloudShadowScale=0.65f;
    int32 CloudPerSampleTransmittance=1;
    int32 CloudEmptySpace=1;
    float CloudShadowRaySamples=48.f;
    int32 FogGridPixel=16;
    int32 FogGridZ=64;
    int32 SSSHalfRes=1;
    float NaniteMaxPixels=1.35f;
    float TonemapperSharpen=0.30f;

    FOceanCinematic()
    {
        if(bReference)
        {
            SunStep=0.f;
            ProbeSpacing=16;
            OctaRes=8;
            TraceMeshSDFs=1;
            LumenSceneQuality=1.15f;
            LumenFGQuality=1.15f;
            LumenReflQuality=1.0f;
            LumenCardRefresh=0.25f;
            TSRHistory=200.f;
            TSRR11G11B10=0;
            TSRUpdateQuality=3;
            TSRRejectionAA=3;
            TSRTileOverscan=3;
            VsmWpoLodBias=3;
            VsmLodBias=0.f;
            VsmSmrtRays=4;
            WpoDisableDistance=3600;
            CloudMaxSamples=96;
            CloudShadowSamples=48;
            CloudShadowRes=2048;
            CloudSampleScale=1.65f;
            CloudShadowScale=1.0f;
            CloudPerSampleTransmittance=1;
            CloudEmptySpace=0;
            CloudShadowRaySamples=128.f;
            FogGridPixel=8;
            FogGridZ=96;
            SSSHalfRes=0;
            NaniteMaxPixels=1.0f;
            TonemapperSharpen=0.26f;
            return;
        }
        const TCHAR* Section=TEXT("Ocean.Cinematic");
        auto GetF=[&](const TCHAR* Key,float& V,float Lo,float Hi){ GConfig->GetFloat(Section,Key,V,GEngineIni); V=FMath::Clamp(V,Lo,Hi); };
        auto GetI=[&](const TCHAR* Key,int32& V,int32 Lo,int32 Hi){ GConfig->GetInt(Section,Key,V,GEngineIni); V=FMath::Clamp(V,Lo,Hi); };
        GetF(TEXT("SunStepDegrees"),SunStep,0.f,.20f);
        GetI(TEXT("ProbeSpacing"),ProbeSpacing,16,32);
        GetI(TEXT("OctaRes"),OctaRes,4,8);
        GetI(TEXT("TraceMeshSDFs"),TraceMeshSDFs,0,1);
        GetF(TEXT("LumenSceneQuality"),LumenSceneQuality,.5f,1.5f);
        GetF(TEXT("LumenFGQuality"),LumenFGQuality,.5f,1.5f);
        GetF(TEXT("LumenReflQuality"),LumenReflQuality,.5f,1.5f);
        GetF(TEXT("LumenCardRefresh"),LumenCardRefresh,.02f,.25f);
        GetI(TEXT("LumenDirectUpdate"),LumenDirectUpdate,8,128);
        GetI(TEXT("LumenRadiosityUpdate"),LumenRadiosityUpdate,16,192);
        GetI(TEXT("LumenProbeBudget"),LumenProbeBudget,32,256);
        GetI(TEXT("LumenAdaptiveProbes"),LumenAdaptiveProbes,0,16);
        GetI(TEXT("LumenReflDownsample"),LumenReflDownsample,1,4);
        GetF(TEXT("TSRHistory"),TSRHistory,100.f,200.f);
        GetI(TEXT("TSRR11G11B10"),TSRR11G11B10,0,1);
        GetI(TEXT("TSRUpdateQuality"),TSRUpdateQuality,0,3);
        GetI(TEXT("TSRRejectionAA"),TSRRejectionAA,0,3);
        GetI(TEXT("TSRTileOverscan"),TSRTileOverscan,1,3);
        GetI(TEXT("VsmWpoLodBias"),VsmWpoLodBias,0,3);
        GetF(TEXT("VsmLodBias"),VsmLodBias,-1.f,1.f);
        GetI(TEXT("VsmSmrtRays"),VsmSmrtRays,1,4);
        GetI(TEXT("WpoDisableDistance"),WpoDisableDistance,1200,4800);
        GetI(TEXT("CloudMaxSamples"),CloudMaxSamples,32,128);
        GetI(TEXT("CloudShadowSamples"),CloudShadowSamples,12,64);
        GetI(TEXT("CloudShadowRes"),CloudShadowRes,256,2048);
        GetF(TEXT("CloudSampleScale"),CloudSampleScale,.75f,2.f);
        GetF(TEXT("CloudShadowScale"),CloudShadowScale,.35f,1.5f);
        GetI(TEXT("CloudPerSampleTransmittance"),CloudPerSampleTransmittance,0,1);
        GetI(TEXT("CloudEmptySpace"),CloudEmptySpace,0,1);
        GetF(TEXT("CloudShadowRaySamples"),CloudShadowRaySamples,16.f,128.f);
        GetI(TEXT("FogGridPixel"),FogGridPixel,8,16);
        GetI(TEXT("FogGridZ"),FogGridZ,32,128);
        GetI(TEXT("SSSHalfRes"),SSSHalfRes,0,1);
        GetF(TEXT("NaniteMaxPixels"),NaniteMaxPixels,1.f,2.f);
        GetF(TEXT("TonemapperSharpen"),TonemapperSharpen,0.f,.6f);
    }
};

const FOceanCinematic& CinematicSettings()
{
    static const FOceanCinematic Settings;
    return Settings;
}
}

void AOceanWorld::ApplyQualityPreset(int32 Preset)
{
    const int32 Mode=FMath::Clamp(Preset,0,2);
    auto SetInt=[](const TCHAR* Name,int32 Value)
    {
        if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Name)) Var->Set(Value,ECVF_SetByCode);
    };
    auto SetFloat=[](const TCHAR* Name,float Value)
    {
        if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Name)) Var->Set(Value,ECVF_SetByCode);
    };
    const auto& Quality=CinematicSettings();
    if(!Quality.bReference)
    {
        SetFloat(TEXT("r.TSR.History.ScreenPercentage"),Quality.TSRHistory);
        SetInt(TEXT("r.TSR.History.R11G11B10"),Quality.TSRR11G11B10);
        SetInt(TEXT("r.TSR.History.UpdateQuality"),Quality.TSRUpdateQuality);
        SetInt(TEXT("r.TSR.RejectionAntiAliasingQuality"),Quality.TSRRejectionAA);
        SetInt(TEXT("r.TSR.ShadingRejection.TileOverscan"),Quality.TSRTileOverscan);
        SetInt(TEXT("r.LumenScene.DirectLighting.UpdateFactor"),Quality.LumenDirectUpdate);
        SetInt(TEXT("r.LumenScene.Radiosity.UpdateFactor"),Quality.LumenRadiosityUpdate);
        SetInt(TEXT("r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget"),Quality.LumenProbeBudget);
        SetInt(TEXT("r.Lumen.ScreenProbeGather.NumAdaptiveProbes"),Quality.LumenAdaptiveProbes);
        SetInt(TEXT("r.Lumen.Reflections.DownsampleFactor"),Quality.LumenReflDownsample);
        SetInt(TEXT("r.VolumetricCloud.ShadowMap.MaxResolution"),Quality.CloudShadowRes);
        SetInt(TEXT("r.VolumetricCloud.EmptySpaceSkipping"),Quality.CloudEmptySpace);
        SetFloat(TEXT("r.VolumetricCloud.ShadowMap.RaySampleMaxCount"),Quality.CloudShadowRaySamples);
        SetInt(TEXT("r.Shadow.Virtual.Clipmap.WPODisableDistance.LodBias"),Quality.VsmWpoLodBias);
        SetFloat(TEXT("r.Nanite.MaxPixelsPerEdge"),Quality.NaniteMaxPixels);
        SetFloat(TEXT("r.Tonemapper.Sharpen"),Quality.TonemapperSharpen);
    }
    else
    {
        SetFloat(TEXT("r.TSR.History.ScreenPercentage"),200.f);
        SetInt(TEXT("r.TSR.History.R11G11B10"),0);
        SetInt(TEXT("r.TSR.History.UpdateQuality"),3);
        SetInt(TEXT("r.TSR.RejectionAntiAliasingQuality"),3);
        SetInt(TEXT("r.TSR.ShadingRejection.TileOverscan"),3);
        SetInt(TEXT("r.VolumetricCloud.EmptySpaceSkipping"),0);
        SetFloat(TEXT("r.VolumetricCloud.ShadowMap.RaySampleMaxCount"),128.f);
        SetInt(TEXT("r.Shadow.Virtual.Clipmap.WPODisableDistance.LodBias"),3);
        SetFloat(TEXT("r.Nanite.MaxPixelsPerEdge"),1.f);
        SetFloat(TEXT("r.Tonemapper.Sharpen"),.26f);
    }
    if(Mode==0) // Hiệu năng
    {
        SetFloat(TEXT("r.ScreenPercentage"),75.f);
        SetInt(TEXT("r.Lumen.DiffuseIndirect.Allow"),0);
        SetInt(TEXT("r.Lumen.Reflections.Allow"),0);
        SetInt(TEXT("r.Lumen.TraceMeshSDFs"),0);
        SetInt(TEXT("r.VolumetricCloud.ShadowMap"),0);
        SetInt(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"),48);
        SetInt(TEXT("r.VolumetricCloud.Shadow.ViewRaySampleMaxCount"),12);
        SetInt(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),1);
        SetInt(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),2);
        SetFloat(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),.75f);
        SetInt(TEXT("r.VolumetricFog"),0);
        SetInt(TEXT("r.SSS.HalfRes"),1);
        if(VolumetricClouds)
        {
            VolumetricClouds->bUsePerSampleAtmosphericLightTransmittance=false;
            VolumetricClouds->ViewSampleCountScale=.95f;
            VolumetricClouds->ShadowViewSampleCountScale=.4f;
        }
        if(PostProcess)
        {
            auto& S=PostProcess->Settings;
            S.LumenSceneLightingQuality=.55f;
            S.LumenFinalGatherQuality=.60f;
            S.LumenFrontLayerTranslucencyReflections=false;
        }
    }
    else if(Mode==1) // Cân bằng
    {
        SetFloat(TEXT("r.ScreenPercentage"),75.f);
        SetInt(TEXT("r.Lumen.DiffuseIndirect.Allow"),1);
        SetInt(TEXT("r.Lumen.Reflections.Allow"),0);
        SetInt(TEXT("r.Lumen.TraceMeshSDFs"),0);
        SetInt(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),32);
        SetInt(TEXT("r.Lumen.ScreenProbeGather.TracingOctahedronResolution"),4);
        SetFloat(TEXT("r.LumenScene.SurfaceCache.CardCaptureRefreshFraction"),.05f);
        SetInt(TEXT("r.VolumetricCloud.ShadowMap"),1);
        SetInt(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"),64);
        SetInt(TEXT("r.VolumetricCloud.Shadow.ViewRaySampleMaxCount"),16);
        SetInt(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),2);
        SetInt(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),2);
        SetFloat(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),.5f);
        SetInt(TEXT("r.VolumetricFog"),1);
        SetInt(TEXT("r.VolumetricFog.GridPixelSize"),16);
        SetInt(TEXT("r.VolumetricFog.GridSizeZ"),32);
        SetInt(TEXT("r.SSS.HalfRes"),1);
        if(VolumetricClouds)
        {
            VolumetricClouds->bUsePerSampleAtmosphericLightTransmittance=false;
            VolumetricClouds->ViewSampleCountScale=1.25f;
            VolumetricClouds->ShadowViewSampleCountScale=.55f;
        }
        if(PostProcess)
        {
            auto& S=PostProcess->Settings;
            S.LumenSceneLightingQuality=.75f;
            S.LumenFinalGatherQuality=.80f;
            S.LumenFrontLayerTranslucencyReflections=false;
        }
    }
    else // Điện ảnh (Cinematic: Ultra PC DX12 / Screenshots)
    {
        SetFloat(TEXT("r.ScreenPercentage"),100.f);
        SetInt(TEXT("r.Lumen.DiffuseIndirect.Allow"),1);
        SetInt(TEXT("r.Lumen.Reflections.Allow"),1);
        SetInt(TEXT("r.Lumen.TraceMeshSDFs"),Quality.bReference?1:Quality.TraceMeshSDFs);
        SetInt(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),Quality.ProbeSpacing);
        SetInt(TEXT("r.Lumen.ScreenProbeGather.TracingOctahedronResolution"),Quality.bReference?8:Quality.OctaRes);
        SetFloat(TEXT("r.LumenScene.SurfaceCache.CardCaptureRefreshFraction"),Quality.LumenCardRefresh);
        SetInt(TEXT("r.VolumetricCloud.ShadowMap"),1);
        SetInt(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"),Quality.bReference?96:Quality.CloudMaxSamples);
        SetInt(TEXT("r.VolumetricCloud.Shadow.ViewRaySampleMaxCount"),Quality.bReference?48:Quality.CloudShadowSamples);
        SetInt(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),Quality.bReference?4:Quality.VsmSmrtRays);
        SetInt(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),2);
        SetFloat(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),Quality.bReference?0.f:Quality.VsmLodBias);
        SetInt(TEXT("r.VolumetricFog"),1);
        SetInt(TEXT("r.VolumetricFog.GridPixelSize"),Quality.bReference?8:Quality.FogGridPixel);
        SetInt(TEXT("r.VolumetricFog.GridSizeZ"),Quality.bReference?96:Quality.FogGridZ);
        SetInt(TEXT("r.SSS.HalfRes"),Quality.bReference?0:Quality.SSSHalfRes);
        if(VolumetricClouds)
        {
            VolumetricClouds->bUsePerSampleAtmosphericLightTransmittance=Quality.bReference?true:(Quality.CloudPerSampleTransmittance!=0);
            VolumetricClouds->ViewSampleCountScale=Quality.bReference?1.65f:Quality.CloudSampleScale;
            VolumetricClouds->ShadowViewSampleCountScale=Quality.bReference?1.f:Quality.CloudShadowScale;
            VolumetricClouds->MarkRenderStateDirty();
        }
        if(PostProcess)
        {
            auto& S=PostProcess->Settings;
            S.LumenSceneLightingQuality=Quality.bReference?1.15f:Quality.LumenSceneQuality;
            S.LumenFinalGatherQuality=Quality.bReference?1.15f:Quality.LumenFGQuality;
            S.LumenReflectionQuality=Quality.bReference?1.f:Quality.LumenReflQuality;
            S.LumenFrontLayerTranslucencyReflections=false;
        }
    }
}

void AOceanWorld::BeginPlay()
{
    Super::BeginPlay();
    Look=UOceanLook::Load();
    GroundMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Shore.M_Shore"));
    GlowMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Light.M_Light"));
    WindCollection=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/OceanMaterials/MPC_GlobalWind.MPC_GlobalWind"));
    PlayerCollection=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/OceanMaterials/MPC_PlayerInteraction.MPC_PlayerInteraction"));
    FoliageWindCollection=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/MSPresets/MS_Foliage_Material/MaterialParameterCollection/MPC_GlobalFoliageActor.MPC_GlobalFoliageActor"));
    RvtColorAsset=LoadObject<URuntimeVirtualTexture>(nullptr,TEXT("/Game/OceanMaterials/RVT_Terrain_Color.RVT_Terrain_Color"));
    RvtHeightAsset=LoadObject<URuntimeVirtualTexture>(nullptr,TEXT("/Game/OceanMaterials/RVT_Terrain_Height.RVT_Terrain_Height"));
    if(RvtColorVolume && RvtColorAsset) RvtColorVolume->SetVirtualTexture(RvtColorAsset);
    if(RvtHeightVolume && RvtHeightAsset) RvtHeightVolume->SetVirtualTexture(RvtHeightAsset);

    TArray<uint8> Raw;
    if(!FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Art/Island.osm")))
       || !Models.read(Raw.GetData(),Raw.Num()))
        UE_LOG(LogTemp,Error,TEXT("Cannot read Content/Art/Island.osm"));
    Raw.Empty();
    for(const auto* Key:island::groveSpecies) Models.parts.erase(Key);
    auto Dynamic=[this](const TCHAR* Name,const TCHAR* Fallback=nullptr)
    {
        auto Load=[this](const TCHAR* MatName) -> UMaterialInstanceDynamic*
        {
            if(!MatName) return nullptr;
            FString Path=FString::Printf(TEXT("/Game/OceanMaterials/%s.%s"),MatName,MatName);
            auto* Material=LoadObject<UMaterialInterface>(nullptr,*Path);
            return Material?UMaterialInstanceDynamic::Create(Material,this):nullptr;
        };
        auto* Found=Load(Name);
        return Found?Found:Load(Fallback);
    };
    if(!FParse::Param(FCommandLine::Get(),TEXT("OceanOriginalGrove")))
    {
        bFabLandscape=true;
#if WITH_EDITOR
        bLogFabPlacements=FParse::Param(FCommandLine::Get(),TEXT("OceanStills"));
#endif
        if(UseNanite(GMaxRHIShaderPlatform) && NaniteSkinnedMeshesSupported() && NaniteAssembliesSupported() &&
           !FParse::Param(FCommandLine::Get(),TEXT("OceanStaticGrove")))
        {
            for(const auto& Entry:oceanfab::Plants)
            {
                auto* Plant=Entry.Load();
                if(!Plant || Plant->GetMaterials().IsEmpty() || Plant->GetBounds().BoxExtent.Z<=0.)
                {
                    UE_LOG(LogTemp,Warning,TEXT("OceanFab: unavailable plant %s"),Entry.Package);
                    continue;
                }
                CanopyModels.Add(FName(UTF8_TO_TCHAR(Entry.Key)),Plant);
                auto& Fits=LibraryFits[Entry.Key];
                const FTransform Fit=Entry.Place(Plant->GetBounds().GetBox());
                Fits.Add(Fit);
                if(!std::strcmp(Entry.Key,"Cane"))
                {
                    Fits.Add(Fit*FTransform(FRotator(1.,116.,4.),FVector(32.,-17.,-8.),FVector(.84)));
                    Fits.Add(Fit*FTransform(FRotator(-3.,-84.,-6.),FVector(-30.,14.,-9.),FVector(.69)));
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("OceanFab: %d/%d native plants"),CanopyModels.Num(),int32(UE_ARRAY_COUNT(oceanfab::Plants)));
        auto RegisterModel=[this](const oceanfab::FReplacement& Entry)
        {
            UStaticMesh* Model=oceanfab_perf::LoadOrOriginal(Entry);
            FTransform Fit;
            if(!Model || Model->GetStaticMaterials().IsEmpty() ||
               Model->GetStaticMaterials().ContainsByPredicate([](const FStaticMaterial& Slot){return !Slot.MaterialInterface;}) ||
               !Entry.Fit(Model->GetBoundingBox(),Fit))
            {
                UE_LOG(LogTemp,Warning,TEXT("OceanFab: using original mesh for %s"),Entry.Package);
                return;
            }
            GroveModels.Add(FName(UTF8_TO_TCHAR(Entry.Species)),Model);
            auto& Fits=LibraryFits[Entry.Species];
            Fits.Add(Fit);
            // The original clump covered a single gameplay blocker. Keep all
            // three roots close to that centre and fan the crowns out above it.
            if(!std::strncmp(Entry.Species,"Rose",4))
            {
                Fits.Add(Fit*FTransform(FRotator(19.,127.,3.),FVector(4.,8.,-3.),FVector(.82)));
                Fits.Add(Fit*FTransform(FRotator(-23.,-76.,8.),FVector(-7.,4.,-2.),FVector(.72)));
            }
            if(!std::strcmp(Entry.Species,"Bamboo"))
            {
                Fits.Add(Fit*FTransform(FRotator(0.,117.,6.),FVector(31.,-16.,-5.),FVector(.87)));
                Fits.Add(Fit*FTransform(FRotator(0.,-82.,-5.),FVector(-32.,12.,-6.),FVector(.74)));
            }
        };
        for(const auto& Entry:oceanfab::Catalog) RegisterModel(Entry);
        for(const auto& Entry:oceanfab::Accents) RegisterModel(Entry);
        UE_LOG(LogTemp,Display,TEXT("OceanFab: %d/%d static plants and rocks"),GroveModels.Num(),int32(UE_ARRAY_COUNT(oceanfab::Catalog)+UE_ARRAY_COUNT(oceanfab::Accents)));
    }
    for(const auto* Key:island::groveSpecies)
    {
        if(LibraryFits.contains(Key)) continue;
        const auto Path=island::groveAsset(Key);
        auto* Static=LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+FPackageName::GetShortName(Path)));
        if(Static) GroveModels.Add(FName(UTF8_TO_TCHAR(Key)),Static);
        else UE_LOG(LogTemp,Error,TEXT("Missing %s. Run OceanPrepare."),*Path);
    }
    ApplyQualityPreset(2);
    LeafMaterial=Dynamic(TEXT("M_Leaves16"),TEXT("M_Leaves15"));
    PlantMaterial=Dynamic(TEXT("M_Tropics16"),TEXT("M_Tropics15"));
    HandSkinMaterial=Dynamic(TEXT("M_HandSkin16"),TEXT("M_Tropics16"));
    BeachMaterial=Dynamic(TEXT("M_Coast16"),TEXT("M_Coast15"));
    StreamMaterial=Dynamic(TEXT("M_Flow16"),TEXT("M_Flow15"));
    WaterMaterial=Dynamic(TEXT("M_Water16"),TEXT("M_Water15"));
    CloudsMaterial=Dynamic(TEXT("M_Cirrus15"));
    if(!CinematicSettings().bReference)
    {
        FabRockMaster=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_FabRock16.M_FabRock16"));
        FabBarkMaterial=Dynamic(TEXT("M_FabBark16"));
        FabRoseMaterial=Dynamic(TEXT("M_FabRose16"));
    }
    auto* VolCloudMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_VolumetricCloud16.M_VolumetricCloud16"));
    if(VolumetricClouds && VolCloudMat)
    {
        VolumetricClouds->SetMaterial(VolCloudMat);
    }
    if(!LeafMaterial || !StreamMaterial || !GroundMaterial || !GlowMaterial || !WaterMaterial || !PlantMaterial || !BeachMaterial)
        UE_LOG(LogTemp,Error,TEXT("Run the OceanPrepare commandlet before cooking this project."));

#if WITH_EDITOR
    // The photographic test map has baked PCG components before BeginPlay.
    // Reuse the island's MIDs so the preview receives the same wind, rain, RVT and player interaction.
    const bool ForestPreview=GetWorld()->GetWorldSettings()->ActorHasTag(TEXT("OceanForestPreview"));
    const bool UnderstoryPreview=GetWorld()->GetWorldSettings()->ActorHasTag(TEXT("OceanUnderstoryPreview"));
    auto* StaticPlantV16=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Tropics16_Static.M_Tropics16_Static"));
    auto* StaticLeafV16=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OceanMaterials/M_Leaves16_Static.M_Leaves16_Static"));
    if((ForestPreview || UnderstoryPreview) && PlantMaterial && LeafMaterial)
    {
        int32 Bound=0, BoundLow=0, BoundDebris=0;
        for(TActorIterator<APCGVolume> It(GetWorld()); It; ++It)
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(*It);
            for(auto* Part:Parts)
            {
                const bool IsRock=Part->ComponentHasTag(TEXT("OceanT0"));
                const bool IsForest=Part->ComponentHasTag(TEXT("OceanForest"));
                const bool IsLowWindy=Part->ComponentHasTag(TEXT("OceanT3")) || Part->ComponentHasTag(TEXT("OceanT4"));
                const bool IsDebris=Part->ComponentHasTag(TEXT("OceanT5"));
                if(!IsRock && !IsForest && !(UnderstoryPreview && (IsLowWindy || IsDebris))) continue;
                UStaticMesh* Mesh=Part->GetStaticMesh();
                if(!Mesh) continue;
                for(int32 Slot=0; Slot<Mesh->GetStaticMaterials().Num(); ++Slot)
                {
                    const bool Leaf=Mesh->GetStaticMaterials()[Slot].MaterialSlotName==TEXT("Leaves");
                    if(IsDebris && StaticPlantV16 && StaticLeafV16)
                        Part->SetMaterial(Slot,Leaf?StaticLeafV16:StaticPlantV16);
                    else
                        Part->SetMaterial(Slot,Leaf?LeafMaterial.Get():PlantMaterial.Get());
                }
                if(IsForest || IsRock) Bound+=Part->GetInstanceCount();
                else if(IsDebris) BoundDebris+=Part->GetInstanceCount();
                else BoundLow+=Part->GetInstanceCount();
            }
        }
        UE_LOG(LogTemp,Display,TEXT("OceanPCG: %d rock/forest, %d T3-T4 understory, %d T5 debris instances bound to v16 materials"),Bound,BoundLow,BoundDebris);
    }
#endif
    for(const auto& Island:ocean::islands)
    {
        scenery::LandGrid Grid(Island);
        for(int Y=0;Y<Grid.East.Num()-1;Y+=scenery::LandGrid::Cells)
            for(int X=0;X<Grid.North.Num()-1;X+=scenery::LandGrid::Cells)
            {
                scenery::Mesh Terrain;
                Terrain.land(Grid,X,Y);
                const bool AboveWater=Terrain.P.ContainsByPredicate([](const FVector& At) { return At.Z>-100.; });
                auto* Patch=Layer(BeachMaterial,AboveWater);
                if(RvtColorAsset && RvtHeightAsset)
                {
                    Patch->RuntimeVirtualTextures.Add(RvtColorAsset);
                    Patch->RuntimeVirtualTextures.Add(RvtHeightAsset);
                    Patch->VirtualTextureRenderPassType=ERuntimeVirtualTextureMainPassType::Always;
                    Patch->MarkRenderStateDirty();
                }
                Terrain.upload(Patch);
            }
    }
    scenery::Mesh Bed;
    Bed.quad(FVector(-140000,-140000,-1805),FVector(140000,-140000,-1805),
             FVector(140000,140000,-1805),FVector(-140000,140000,-1805),scenery::rgb(0x245560));
    Bed.upload(Layer(GroundMaterial,false));
    // Only use legacy 2D CloudPlane as fallback if 3D VolumetricCloud material is unavailable.
    if(!VolCloudMat && CloudsMaterial)
    {
        scenery::Mesh SkyLayer;
        constexpr double R=1400000;
        SkyLayer.quad(FVector(-R,-R,91000),FVector(-R,R,91000),FVector(R,R,91000),FVector(R,-R,91000),FLinearColor::White);
        SkyLayer.UV.Append({FVector2D(-14,-14),FVector2D(-14,14),FVector2D(14,14),FVector2D(14,-14)});
        auto* CloudPlane=Layer(CloudsMaterial,false);
        CloudPlane->SetTranslucentSortPriority(-1);
        SkyLayer.upload(CloudPlane);
    }
    for(auto& Id:FloorIds) Id={MAX_int32,0};
    Rain=Layer(StreamMaterial,false);
    Rain->SetTranslucentSortPriority(2);
    Rain->SetVisibility(false);
    Water=Layer(WaterMaterial,false);
    scenery::Mesh Stream;
    Stream.watercourse(ocean::Game{});
    auto* Current=Layer(StreamMaterial,false);
    Current->SetTranslucentSortPriority(1);
    Current->SetBoundsScale(1.22f);
    Stream.upload(Current);
    Wildlife=Layer(GroundMaterial,false);
    Shelters=Layer(GroundMaterial,true);
    Boats=Layer(GroundMaterial,true);
    Flames=Layer(GlowMaterial,false);
    Ghost=Layer(GlowMaterial,false);

    Surf=NewObject<USoundWaveProcedural>(this);
    Surf->SetSampleRate(22050);
    Surf->NumChannels=1;
    Surf->Duration=INDEFINITELY_LOOPING_DURATION;
    Ambient->SetSound(Surf);
    Ambient->Play();
}

UMaterialInstanceDynamic* AOceanWorld::GetOrCreateFabRockMID(const std::string& Species,const UMaterialInterface* OrigMat,bool bCliff,bool bCoast)
{
    if(!FabRockMaster) return nullptr;
    const FString OrigName=OrigMat?OrigMat->GetName():FString(TEXT("Default"));
    const FName CacheKey(*FString::Printf(TEXT("%s_%s_%d_%d"),UTF8_TO_TCHAR(Species.c_str()),*OrigName,bCliff?1:0,bCoast?1:0));
    if(auto* Existing=FabRockSpeciesMIDs.Find(CacheKey)) return Existing->Get();

    auto* Mid=UMaterialInstanceDynamic::Create(FabRockMaster,this);
    const TCHAR* DiffPath=TEXT("/Game/RockEnv_Pack/Textures/Rock/T_Rock_1_diffuseOriginal.T_Rock_1_diffuseOriginal");
    const TCHAR* NormPath=TEXT("/Game/RockEnv_Pack/Textures/Rock/T_Rock_1_normal.T_Rock_1_normal");
    float TriBlend=bCliff?.56f:(bCoast?.42f:.34f);

    if(Species=="StoneA")
    {
        DiffPath=TEXT("/Game/Fab/Megascans/3D/Rock_Granite_pkjsG/Medium/pkjsG_tier_2/Textures/T_pkjsG_2K_B.T_pkjsG_2K_B");
        NormPath=TEXT("/Game/Fab/Megascans/3D/Rock_Granite_pkjsG/Medium/pkjsG_tier_2/Textures/T_pkjsG_2K_N.T_pkjsG_2K_N");
        TriBlend=.24f;
    }
    else if(Species=="RidgeFace")
    {
        DiffPath=TEXT("/Game/KiteDemo/Environments/Cliffs/Cliff01/T_Cliff01_D_CC_R.T_Cliff01_D_CC_R");
        NormPath=TEXT("/Game/KiteDemo/Environments/Cliffs/Cliff01/T_Cliff01_N.T_Cliff01_N");
        TriBlend=.48f;
    }
    else if(Species=="GraniteMass")
    {
        DiffPath=TEXT("/Game/KiteDemo/Environments/Rocks/Mountain_RockFace_002/T_MountainRock_Closed_D2.T_MountainRock_Closed_D2");
        NormPath=TEXT("/Game/KiteDemo/Environments/Rocks/Mountain_RockFace_002/T_MountainRock_Closed_N.T_MountainRock_Closed_N");
        TriBlend=.46f;
    }
    else if(Species=="BendRock")
    {
        DiffPath=TEXT("/Game/KiteDemo/Environments/Rocks/River_Rock_01/T_River_Rock_01_D_CC_R.T_River_Rock_01_D_CC_R");
        NormPath=TEXT("/Game/KiteDemo/Environments/Rocks/River_Rock_01/T_River_Rock_01_N.T_River_Rock_01_N");
        TriBlend=.28f;
    }
    else if(Species=="Cavern")
    {
        DiffPath=TEXT("/Game/SoulCave/Environment/Textures/Rock/T_Cave_Rock_01_D.T_Cave_Rock_01_D");
        NormPath=TEXT("/Game/SoulCave/Environment/Textures/Rock/T_Cave_Rock_Large02_N.T_Cave_Rock_Large02_N");
        TriBlend=.45f;
    }
    else if(Species=="Shoal")
    {
        DiffPath=TEXT("/Game/SoulCave/Environment/Textures/Rock/T_Cave_Rock_01_D.T_Cave_Rock_01_D");
        NormPath=TEXT("/Game/SoulCave/Environment/Textures/Rock/T_Cave_Rock_01_N.T_Cave_Rock_01_N");
        TriBlend=.38f;
    }
    else if(Species=="StonyBeach" || Species=="TideRock")
    {
        DiffPath=TEXT("/Game/MWLandscapeAutoMaterial/Textures/Cover/TEX_MWAM_CoverRocks_col.TEX_MWAM_CoverRocks_col");
        NormPath=TEXT("/Game/MWLandscapeAutoMaterial/Textures/Cover/TEX_MWAM_CoverRocks_nrm.TEX_MWAM_CoverRocks_nrm");
        TriBlend=.32f;
    }
    else if(OrigName.Contains(TEXT("Rock_2")))
    {
        DiffPath=TEXT("/Game/RockEnv_Pack/Textures/Rock/T_Rock_2_diffuseOriginal.T_Rock_2_diffuseOriginal");
        NormPath=TEXT("/Game/RockEnv_Pack/Textures/Rock/T_Rock_2_normal.T_Rock_2_normal");
    }

    if(auto* Diff=LoadObject<UTexture2D>(nullptr,DiffPath)) Mid->SetTextureParameterValue(TEXT("BaseDiff"),Diff);
    if(auto* Norm=LoadObject<UTexture2D>(nullptr,NormPath)) Mid->SetTextureParameterValue(TEXT("BaseNorm"),Norm);
    Mid->SetScalarParameterValue(TEXT("TriBlend"),TriBlend);
    Mid->SetScalarParameterValue(TEXT("RockScale"),bCliff?.16f:(bCoast?.28f:.36f));
    Mid->SetScalarParameterValue(TEXT("MossAmount"),bCoast?.20f:(bCliff?.54f:.68f));
    Mid->SetScalarParameterValue(TEXT("RvtBlendHeight"),bCliff?74.f:54.f);
    FabRockSpeciesMIDs.Add(CacheKey,Mid);
    return Mid;
}

// A sector owns one component per species. A 56 m square gives the renderer
// separate bounds for neighbouring valleys without thousands of tiny draws.
void AOceanWorld::SubmitGrove(FGroveGroup& Group,const std::vector<island::Instance>& Stems)
{
    const bool bFloor=(&Group==&Understory);
    for(auto& Pair:Group) Pair.second.Next.Reset();
    for(const auto& Stem:Stems)
    {
        const char* Key=Stem.name;
        if(bFabLandscape && bFloor)
        {
            const char* Choice=oceanfab::Habitat(Stem,Key,2);
            if(Choice!=Key && LibraryFits.contains(Choice)) Key=Choice;
            // Deep-canopy shade grass suppression (4-strata ecology): under dense shaded interior forest,
            // reduce bright green grass tufts and shift ground layer toward dark fallen leaf litter, pebbles & shade ferns.
            const bool IsFloorGrass=std::strstr(Key,"Grass")!=nullptr || !std::strcmp(Key,"Sedge") || !std::strcmp(Key,"WoodSorrel");
            if(IsFloorGrass && Stem.base>2.55)
            {
                const double TrackDist=island::forestTrack(Stem.position);
                const double BankDist=creek::bank(Stem.position);
                const double ShadeField=.50+.28*std::sin(.43*Stem.position.x+.20*Stem.base)+.22*std::cos(.49*Stem.position.y+.23*Stem.position.x);
                const double CanopyShade=creek::ease(2.55,5.2,Stem.base)*creek::ease(.95,2.6,TrackDist)*creek::ease(1.8,4.2,BankDist)*ShadeField;
                if(CanopyShade>.34)
                {
                    const double Hsh=std::sin(Stem.position.x*19.73+Stem.position.y*13.41+Stem.angle*5.17)*4375.54;
                    const double Pick=Hsh-std::floor(Hsh);
                    if(Pick<.42*CanopyShade) continue; // Expose dark damp humus soil
                    if(Pick<.74*CanopyShade)
                        Key=(Pick<.58*CanopyShade && LibraryFits.contains("LitterBed"))?"LitterBed":
                            (LibraryFits.contains("Loam")?"Loam":(LibraryFits.contains("Rubble")?"Rubble":Key));
                    else if(Pick<.86*CanopyShade && LibraryFits.contains("ForestFern"))
                        Key=(Pick<.80*CanopyShade)?"ForestFern":"FanFern";
                }
            }
        }
        if(!std::strcmp(Key,"Rose1"))
        {
            const double Mix=std::sin(Stem.position.x*11.52+Stem.position.y*7.25);
            Key=Mix<-.6?"Rose1":(Mix<0.?"Rose2":(Mix<.6?"Rose3":"Rose4"));
        }
        auto [Entry,Inserted]=Group.try_emplace(Key);
        auto& Batch=Entry->second;
        if(Inserted)
        {
            const auto& Species=Entry->first;
            auto Fit=LibraryFits.find(Species);
            if(Fit!=LibraryFits.end()) Batch.LocalFit=&Fit->second;
            Batch.bGrass=Species.find("Grass")!=std::string::npos || Species=="Sedge" || Species=="WoodSorrel";
            Batch.bGroundMat=Species=="LitterBed" || Species=="Loam" || Species=="Litter" || Species=="BambooMat" ||
                Species=="Tideline" || Species=="Gravel" || Species=="TideCobble" || Species=="TidePlate" ||
                Species=="Rubble" || Species=="MossSlab";
            Batch.bFern=Species=="Brake" || Species=="MoorFern" || Species=="ForestFern" || Species=="FanFern" ||
                Species.find("Fern")!=std::string::npos || Species=="Rush" || Species=="Reed";
            Batch.bFlower=Species=="Buttercups" || Species=="Yarrow" || Species=="SunDaisy" ||
                Species.starts_with("Blossom") || Species.starts_with("Rose");
            Batch.bCliffRock=Species=="Cliff" || Species=="Karst" || Species=="RidgeFace" || Species=="GraniteMass" ||
                Species=="Tufa" || Species=="Stack" || Species=="Fin" || Species=="Bastion" ||
                Species=="Cavern" || Species=="Column";
            Batch.bCoastRock=Species=="ShoreRock" || Species=="Talus" || Species=="ReefShelf" || Species=="Shoal" ||
                Species=="StonyBeach" || Species=="TideRock";
            Batch.bRock=Batch.bCliffRock || Batch.bCoastRock || Species=="Boulder" || Species=="Crag" ||
                Species=="MossSlab" || Species=="StoneA" || Species=="StoneB" || Species=="StoneC" ||
                Species=="StoneD" || Species=="Step" || Species=="Ledge" || Species=="BendRock" ||
                Species=="TideCobble" || Species=="TidePlate" || Species=="Rubble";
            Batch.bWoodyTrunk=Species=="Beech" || Species=="BeechYoung" || Species=="BeechSmall" ||
                Species=="Sapling" || Species=="Maple" || Species=="Aspen" || Species=="Ginkgo" ||
                Species=="GoatWillow" || Species=="Cinnamon" || Species=="Canopy" || Species=="Fig" ||
                Species=="SeaAlmond" || Species=="JungleBanyan" || Species=="Palm0" || Species=="Palm1" || Species=="Palm2";
            Batch.bFallenWood=Species=="Windfall" || Species=="Buttress";
        }
        FQuat Rotation(FVector::UpVector,Stem.angle);
        double Size=Stem.scale;
        if(bFabLandscape && Batch.LocalFit)
        {
            // Original ground cover includes patches up to triple size. Keep
            // replacement fronds and flowers below a crouching player's eyes.
            const auto& Species=Entry->first;
            const bool Fronds=Species=="Brake" || Species=="MoorFern" || Species=="ForestFern" ||
                Species=="FanFern" || Species=="Seedling" || Species=="AlderBrush" || Species=="BirchBrush";
            const bool Woody=Species=="Hazel" || Species=="Knotweed" || Species=="HornbeamBrush";
            if(Fronds || Woody || Species.starts_with("Rose") || Species=="Buttress")
            {
                const double Edge=creek::ease(1.05,Woody?3.85:2.95,island::forestTrack(Stem.position));
                const double Limit=Woody?.29:(Species.starts_with("Rose")?.44:.52);
                const double MaxSize=Species.starts_with("Rose")?.70:(Woody?1.18:1.28);
                Size=FMath::Min(Size,Limit+(MaxSize-Limit)*Edge);
            }
        }
        double BaseZ=Stem.base;
        FVector Scale3D(Size);
        const double PhaseA=Stem.position.x*1.63+Stem.position.y*.92;
        const double PhaseB=Stem.position.x*2.47-Stem.position.y*1.81;
        const double H1=.5+.5*std::sin(PhaseA*3.17+Stem.angle);
        const double H2=.5+.5*std::cos(PhaseB*2.83-Stem.angle*1.3);
        const double H3=.5+.5*std::sin((PhaseA-PhaseB)*1.91);

        if(bFloor && (Batch.bGrass || Batch.bGroundMat || Batch.bFern || Batch.bFlower))
        {
            // Conform vegetation carpets naturally to terrain slope, sink roots so
            // tufts never float on creek banks/hills, and break clone uniformity.
            const double Hx0=ocean::terrain(Stem.position-ocean::V{.22,0.});
            const double Hx1=ocean::terrain(Stem.position+ocean::V{.22,0.});
            const double Hy0=ocean::terrain(Stem.position-ocean::V{0.,.22});
            const double Hy1=ocean::terrain(Stem.position+ocean::V{0.,.22});
            const double Dx=(Hx1-Hx0)/.44, Dy=(Hy1-Hy0)/.44;
            const double SlopeTan=FMath::Sqrt(Dx*Dx+Dy*Dy);
            const FVector GroundN=FVector(-Dx,-Dy,1.).GetSafeNormal();

            const double NormalBlend=Batch.bGroundMat?.88:(Batch.bGrass?.42:.32);
            const FVector Up=FMath::Lerp(FVector::UpVector,GroundN,NormalBlend).GetSafeNormal();
            FVector Fwd(FMath::Cos(Stem.angle),FMath::Sin(Stem.angle),0.);
            Fwd=(Fwd-Up*FVector::DotProduct(Fwd,Up)).GetSafeNormal();
            if(Fwd.IsNearlyZero()) Fwd=FVector::ForwardVector;
            Rotation=FRotationMatrix::MakeFromXZ(Fwd,Up).ToQuat();

            if(Batch.bGroundMat)
            {
                const bool LeafMat=(Entry->first=="LitterBed" || Entry->first=="Loam");
                BaseZ-=FMath::Clamp((LeafMat?.006:.014)+.042*SlopeTan,0.,.07);
                Scale3D=LeafMat
                    ? FVector(Size*(.96+.36*H1),Size*(.96+.36*H2),Size*(.62+.22*H3))
                    : FVector(Size*(.84+.34*H1),Size*(.84+.34*H2),Size*(.64+.28*H3));
            }
            else if(Batch.bGrass)
            {
                Rotation*=FQuat(FVector::RightVector,.16*std::sin(PhaseA+Stem.angle))
                         *FQuat(FVector::ForwardVector,.12*std::cos(PhaseB-Stem.angle));
                const double EdgeLow=.62+.38*creek::ease(.52,1.55,island::forestTrack(Stem.position));
                const double Clump=.76+.28*std::cos(PhaseA*.7);
                const double XY=Size*Clump*(.86+.32*H1);
                const double Z=Size*Clump*EdgeLow*(.64+.52*H3);
                BaseZ-=FMath::Clamp(.014+.22*XY*SlopeTan,.014,.12);
                Scale3D=FVector(XY,Size*Clump*(.86+.32*H2),Z);
            }
            else
            {
                Rotation*=FQuat(FVector::RightVector,.10*std::sin(PhaseA+Stem.angle))
                         *FQuat(FVector::ForwardVector,.08*std::cos(PhaseB));
                const double XY=Size*(.88+.26*H1);
                const double Z=Size*(.80+.26*H3);
                BaseZ-=FMath::Clamp(.018+.24*XY*SlopeTan,.018,.14);
                Scale3D=FVector(XY,Size*(.88+.26*H2),Z);
            }
        }
        else if(Batch.bRock && !bFloor)
        {
            // Break boxy/repeated rock silhouettes with non-uniform XY/Z scale & deep terrain embedding,
            // while keeping pitch/roll tilt gentle (<7 deg) so open-bottomed Megascans/RockEnv scans NEVER expose flat bottom caps!
            const double StepM=Batch.bCliffRock?.85:.38;
            const double Hx0=ocean::terrain(Stem.position-ocean::V{StepM,0.});
            const double Hx1=ocean::terrain(Stem.position+ocean::V{StepM,0.});
            const double Hy0=ocean::terrain(Stem.position-ocean::V{0.,StepM});
            const double Hy1=ocean::terrain(Stem.position+ocean::V{0.,StepM});
            const double Dx=(Hx1-Hx0)/(2.*StepM), Dy=(Hy1-Hy0)/(2.*StepM);
            const double SlopeTan=FMath::Sqrt(Dx*Dx+Dy*Dy);
            const FVector GroundN=FVector(-Dx,-Dy,1.).GetSafeNormal();

            const double AlignFrac=Batch.bCliffRock?.24:(Batch.bCoastRock?.10:.14);
            const FVector Up=FMath::Lerp(FVector::UpVector,GroundN,AlignFrac).GetSafeNormal();
            FVector Fwd(FMath::Cos(Stem.angle),FMath::Sin(Stem.angle),0.);
            Fwd=(Fwd-Up*FVector::DotProduct(Fwd,Up)).GetSafeNormal();
            if(Fwd.IsNearlyZero()) Fwd=FVector::ForwardVector;
            Rotation=FRotationMatrix::MakeFromXZ(Fwd,Up).ToQuat();

            const double MaxTilt=Batch.bCliffRock?.14:(Batch.bCoastRock?.10:.10);
            Rotation*=FQuat(FVector::RightVector,(H1*2.-1.)*MaxTilt)
                     *FQuat(FVector::ForwardVector,(H2*2.-1.)*MaxTilt);

            // Moderate non-uniform 3D scaling diversifies repeated rock silhouettes while keeping baked UV0 normals crisp
            const double SX=Size*(.84+.34*H1);
            const double SY=Size*(.84+.34*H2);
            const double SZ=Size*(Batch.bCoastRock?(.76+.34*H3):(Batch.bCliffRock?(.82+.32*H3):(.82+.32*H3)));
            Scale3D=FVector(SX,SY,SZ);

            // Deep slope-aware embedding so rocks emerge FROM inside slopes & streambeds rather than floating or sitting on top
            const double Sink=Batch.bCliffRock
                ? FMath::Clamp(.65+1.25*SlopeTan*Size,.55,2.45)
                : (Batch.bCoastRock
                    ? FMath::Clamp(.32+.52*SlopeTan*Size,.26,1.35)
                    : FMath::Clamp(.14+.30*SlopeTan*Size,.12,.70));
            BaseZ-=Sink;
        }
        else if(Batch.bFallenWood)
        {
            // Seat fallen windfall roots & driftwood flush along the terrain slope instead of floating stiffly flat
            const double Hx0=ocean::terrain(Stem.position-ocean::V{.45,0.});
            const double Hx1=ocean::terrain(Stem.position+ocean::V{.45,0.});
            const double Hy0=ocean::terrain(Stem.position-ocean::V{0.,.45});
            const double Hy1=ocean::terrain(Stem.position+ocean::V{0.,.45});
            const double Dx=(Hx1-Hx0)/.90, Dy=(Hy1-Hy0)/.90;
            const double SlopeTan=FMath::Sqrt(Dx*Dx+Dy*Dy);
            const FVector GroundN=FVector(-Dx,-Dy,1.).GetSafeNormal();
            const FVector Up=FMath::Lerp(FVector::UpVector,GroundN,.85).GetSafeNormal();
            FVector Fwd(FMath::Cos(Stem.angle),FMath::Sin(Stem.angle),0.);
            Fwd=(Fwd-Up*FVector::DotProduct(Fwd,Up)).GetSafeNormal();
            if(Fwd.IsNearlyZero()) Fwd=FVector::ForwardVector;
            Rotation=FRotationMatrix::MakeFromXZ(Fwd,Up).ToQuat();
            BaseZ-=FMath::Clamp(.06+.18*SlopeTan,.06,.24);
            Scale3D=FVector(Size*(.92+.20*H1),Size*(.92+.20*H2),Size*(.80+.20*H3));
        }
        else if(Batch.bWoodyTrunk && !bFloor)
        {
            // Subtle natural organic trunk lean (3-9 deg) & slight root embedding so foreground trunks never look like straight pipes
            const double LeanAngle=.045+.095*H3;
            const double LeanAz=H1*ocean::tau;
            const FVector LeanAxis(FMath::Cos(LeanAz),FMath::Sin(LeanAz),0.);
            Rotation=FQuat(LeanAxis,LeanAngle)*Rotation;
            BaseZ-=.09+.08*H2;
            const double WidthVar=.92+.18*H1;
            const double HeightVar=.92+.18*H2;
            Scale3D=FVector(Size*WidthVar,Size*WidthVar,Size*HeightVar);
        }
        else if(Batch.bGrass && Batch.LocalFit)
        {
            const double Phase=Stem.position.x*1.63+Stem.position.y*.92;
            Rotation*=FQuat(FVector::RightVector,.22*std::sin(Phase+Stem.angle));
            const double Mul=.80+.24*std::cos(Phase);
            Scale3D=FVector(Size*Mul,Size*Mul,Size*(.76+.34*std::sin(Phase*1.7)));
        }
        const FTransform Pose(Rotation,scenery::point(Stem.position,BaseZ),Scale3D);
        if(Batch.LocalFit)
        {
            for(const FTransform& Fit:*Batch.LocalFit) Batch.Next.Add(Fit*Pose);
        }
        else Batch.Next.Add(Pose);
    }
    for(auto It=Group.begin();It!=Group.end();)
    {
        auto& Batch=It->second;
        auto* Part=Batch.Component.Get();
        auto* Plant=Batch.Assembly.Get();
        if(Batch.Next.IsEmpty())
        {
            if(Part) Part->DestroyComponent();
            if(Plant) Plant->DestroyComponent();
            It=Group.erase(It);
            continue;
        }
        bool Changed=(!Part && !Plant) || Batch.Active.Num()!=Batch.Next.Num();
        for(int32 I=0;!Changed && I<Batch.Next.Num();++I)
            Changed=!Batch.Next[I].Equals(Batch.Active[I],1.e-6);
        if(Changed)
        {
            const FName Key(UTF8_TO_TCHAR(It->first.c_str()));
#if WITH_EDITOR
            if(bLogFabPlacements && Batch.LocalFit && !LoggedFabModels.Contains(Key))
            {
                LoggedFabModels.Add(Key);
                UE_LOG(LogTemp,Display,TEXT("Archipelago placed %s (%d in first batch)"),*Key.ToString(),Batch.Next.Num());
            }
#endif
            if(auto* Asset=CanopyModels.FindRef(Key).Get())
            {
                if(!Plant)
                {
                    Plant=NewObject<UInstancedSkinnedMeshComponent>(this);
                    Batch.Assembly=Plant;
                    Plant->SetupAttachment(RootComponent);
                    Plant->SetMobility(EComponentMobility::Movable);
                    Plant->SetCanEverAffectNavigation(false);
                    Plant->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Plant->SetSkinnedAssetAndUpdate(Asset);
                    Plant->SetBoundsScale(1.14f);
                    if(&Group==&Understory) Plant->SetCullDistances(3300,4900);
                }
                else Plant->ClearInstances();
                TArray<int32> PoseIds;
                PoseIds.Init(0,Batch.Next.Num());
                Plant->AddInstances(Batch.Next,PoseIds,false,false);
                if(!Plant->IsRegistered())
                {
                    Plant->RegisterComponent();
#if WITH_EDITOR
                    if(bLogFabPlacements && !Plant->ShouldNaniteSkin())
                        UE_LOG(LogTemp,Warning,TEXT("OceanFab: %s is missing its Nanite canopy"),*Asset->GetName());
#endif
                }
                else Plant->MarkRenderStateDirty();
                Swap(Batch.Next,Batch.Active);
                ++It;
                continue;
            }
            if(!Part)
            {
                auto* Model=GroveModels.FindRef(Key).Get();
                if(!Model) { ++It; continue; }
                Part=NewObject<UInstancedStaticMeshComponent>(this);
                Batch.Component=Part;
                Part->SetupAttachment(RootComponent);
                Part->SetMobility(EComponentMobility::Movable);
                Part->SetCanEverAffectNavigation(false);
                Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Part->SetStaticMesh(Model);
                if(!Batch.LocalFit) Part->SetNumCustomDataFloats(2);
                Part->SetBoundsScale(1.12f);
                Part->WorldPositionOffsetDisableDistance=CinematicSettings().WpoDisableDistance;
                if(&Group==&Understory)
                {
                    const auto& Sp=It->first;
                    const bool FineDetail=Sp=="FineGrass" || Sp=="GrassA" || Sp=="WoodSorrel" ||
                        Sp=="TideCobble" || Sp=="TidePlate" || Sp=="Rubble" || Sp=="Gravel";
                    const bool TallUnderstory=Batch.bFern || Sp.starts_with("Rose") || Sp=="Seedling" ||
                        Sp=="AlderBrush" || Sp=="BirchBrush" || Sp=="Knotweed" || Sp=="Laurel" || Sp=="MossSlab";
                    if(FineDetail) Part->SetCullDistances(1800,2900);
                    else if(TallUnderstory) Part->SetCullDistances(3300,5000);
                    else Part->SetCullDistances(2600,4200);
                    Part->SetCastShadow(false);
                    Part->bAffectDistanceFieldLighting=false;
                }
                // Apply V16 materials on procedural meshes, plus photorealistic Triplanar/RVT/Wetness overrides on Fab rocks,
                // fissured detail bark on smooth EuropeanBeech trunks, and desaturated coral-blush petals on Rose1..4.
                for(int32 I=0;I<Model->GetStaticMaterials().Num();++I)
                {
                    if(!Batch.LocalFit)
                    {
                        bool Leaf=Model->GetStaticMaterials()[I].MaterialSlotName==TEXT("Leaves");
                        Part->SetMaterial(I,Leaf?LeafMaterial.Get():PlantMaterial.Get());
                    }
                    else if(Batch.bRock && FabRockMaster)
                    {
                        const auto* SlotMat=Model->GetStaticMaterials()[I].MaterialInterface.Get();
                        if(auto* RockMat=GetOrCreateFabRockMID(It->first,SlotMat,Batch.bCliffRock,Batch.bCoastRock))
                            Part->SetMaterial(I,RockMat);
                    }
                    else if(FabBarkMaterial && (It->first=="Beech" || It->first=="BeechYoung" || It->first=="BeechSmall" || It->first=="Sapling"))
                    {
                        const auto* SlotMat=Model->GetStaticMaterials()[I].MaterialInterface.Get();
                        const FString MatName=SlotMat?SlotMat->GetName():FString();
                        if(MatName.Contains(TEXT("Trunk")) || MatName.Contains(TEXT("Tileable")))
                            Part->SetMaterial(I,FabBarkMaterial.Get());
                    }
                    else if(FabRoseMaterial && It->first.starts_with("Rose"))
                    {
                        const auto* SlotMat=Model->GetStaticMaterials()[I].MaterialInterface.Get();
                        const FString MatName=SlotMat?SlotMat->GetName():FString();
                        if(MatName.Contains(TEXT("Foliage")))
                            Part->SetMaterial(I,FabRoseMaterial.Get());
                    }
                }
            }
            if(Part->GetInstanceCount()==Batch.Next.Num())
                Part->BatchUpdateInstancesTransforms(0,Batch.Next,false,false,true);
            else
            {
                Part->ClearInstances();
                Part->AddInstances(Batch.Next,false,false,false);
            }
            if(!Batch.LocalFit)
            {
                // Only the original shaders consume our wind phase and height.
                TArray<float> Growth;
                Growth.Reserve(2*Batch.Next.Num());
                for(const auto& Transform:Batch.Next)
                {
                    const FVector Pos=Transform.GetTranslation();
                    Growth.Add(float(.0019*Pos.X+.0043*Pos.Y));
                    Growth.Add(float(Transform.GetScale3D().X));
                }
                Part->SetCustomData(0,Batch.Next.Num()-1,Growth,false);
            }
            if(!Part->IsRegistered()) Part->RegisterComponent();
            else Part->MarkRenderStateDirty();
            Swap(Batch.Next,Batch.Active);
        }
        ++It;
    }
}

void AOceanWorld::RefreshFloor(const ocean::Game& State,bool Rebuilt)
{
    const auto Center=island::patchAt(State.pos);
    constexpr int Radius=island::patchSide/2;
    bool Changed=false;
    for(int X=-Radius;X<=Radius;++X) for(int Y=-Radius;Y<=Radius;++Y)
    {
        const island::PatchId Id{Center.first+X,Center.second+Y};
        const int Slot=island::patchSlot(Id);
        if(FloorIds[Slot]==Id) continue;
        FloorIds[Slot]=Id;
        FloorStems[Slot]=island::floorPatch(Id);
        if(bFabLandscape) oceanfab::DressTide(FloorStems[Slot],Id.first,Id.second);
        Changed=true;
    }
    if(!Changed && !Rebuilt) return;
#if WITH_EDITOR
    const bool ReplaceSurveyFloor=GetWorld() && GetWorld()->GetWorldSettings()->ActorHasTag(TEXT("OceanUnderstoryPreview"));
#endif
    std::vector<island::Instance> Local;
    for(const auto& Patch:FloorStems)
        for(const auto& Stem:Patch)
        {
            if(island::coveredByBuilding(State,Stem.position)) continue;
#if WITH_EDITOR
            // In the Task 5 preview copy only, avoid scattering the v1.5 floor layer
            // on top of the 80x60 m PCG T3-T5 tile (retain MossSlab from RetainedRocks).
            if(ReplaceSurveyFloor && std::strcmp(Stem.name,"MossSlab")!=0 &&
               Stem.position.x>=-125. && Stem.position.x<=-45. &&
               Stem.position.y>=-110. && Stem.position.y<=-50.)
                continue;
#endif
            Local.push_back(Stem);
        }
    SubmitGrove(Understory,Local);
}

void AOceanWorld::ShowRain(const ocean::Game& State,const ocean::Climate& Sky)
{
    const bool Visible=Sky.rain>=.002 && !State.diving();
    if(Rain->IsVisible()!=Visible) Rain->SetVisibility(Visible);
    if(!Visible) return;
    scenery::Mesh Shower;
    constexpr int Count=4*island::rainCount;
    Shower.P.Reserve(Count);
    Shower.N.Reserve(Count);
    Shower.UV.Reserve(Count);
    Shower.Field.Reserve(Count);
    Shower.Aux.Reserve(Count);
    Shower.Extra.Reserve(Count);
    Shower.Colors.Reserve(Count);
    Shower.Tangents.Reserve(Count);
    Shower.Indices.Reserve(Count*3/2);
    const auto Facing=ocean::dir(State.yaw);
    const auto Across=Facing.right();
    const FVector Tangent(Across.x,Across.y,0.);
    const FVector Normal(-Facing.x,-Facing.y,0.);
    const FVector Width=Tangent*.29;
    for(const auto& Drop:island::rainfall(State.pos,State.z+1.62,State.time,Sky))
    {
        double Distance=(Drop.point-State.pos).len();
        double Fade=creek::ease(.53,1.9,Distance)*(1.-creek::ease(8.,12.,Distance));
        for(const auto& Cabin:State.buildings)
        {
            if(Cabin.kind!=ocean::Hut || (Drop.point-Cabin.pos).len2()>9.) continue;
            const auto Offset=Drop.point-Cabin.pos,Axis=ocean::dir(Cabin.yaw);
            if(std::abs(Offset.dot(Axis))<2. && std::abs(Offset.dot(Axis.right()))<2.
               && Drop.z<ocean::terrain(Cabin.pos)+3.82) { Fade=0.; break; }
        }
        const FVector Top=scenery::point(Drop.point,Drop.z);
        const FVector Bottom=Top+scenery::point(Sky.wind*(.39*Drop.span*Sky.force),-Drop.span);
        const int32 First=Shower.P.Num();
        for(int K=0;K<4;++K)
        {
            const bool Right=K==1 || K==2;
            Shower.vertex((K<2?Top:Bottom)+(Right?Width:-Width),Normal,FLinearColor::White);
            Shower.UV.Add(FVector2D(Right?1.:0.,K<2?0.:1.));
            Shower.Aux.Add(FVector2D(4.,Fade));
            Shower.Field.Add(FVector2D::ZeroVector);
            Shower.Extra.Add(FVector2D(Drop.point.x,Drop.point.y));
            Shower.Tangents.Add(FProcMeshTangent(Tangent,false));
        }
        Shower.cell(First,First+1,First+2,First+3);
    }
    // Topology stays unchanged between showers, including after pausing and loading.
    Shower.upload(Rain,true);
}

void AOceanWorld::RefreshBiomes(const ocean::Game& State,bool Dirty)
{
    if(Tiles.empty())
    {
        Tiles=island::vegetation(State);
        if(bFabLandscape) oceanfab::DressEscarpments(Tiles);
        for(size_t I=0;I<Tiles.size();++I)
        {
            const auto Center=Tiles[I].center;
            constexpr double Span=island::tileSpan*4.;
            Sectors[{int(std::floor(Center.x/Span)),int(std::floor(Center.y/Span))}].Tiles.push_back(I);
        }
    }
    const bool Rebuilt=LoadedTime<0 || LoadedTime>State.time ||
        (Dirty && !std::equal(LastBuildings.begin(),LastBuildings.end(),State.buildings.begin(),State.buildings.end(),
            [](const ocean::Structure& A,const ocean::Structure& B)
            {
                return A.kind==B.kind && (A.kind==ocean::Raft || (A.pos-B.pos).len2()<1.e-10);
            }));
    RefreshFloor(State,Rebuilt);
    if(!Dirty && !Rebuilt && (LastFocus-State.pos).len2()<9.) return;
    LastFocus=State.pos;
    if(Rebuilt) LastBuildings=State.buildings;
    LoadedTime=State.time;
    std::vector<island::Instance> Local;
    for(auto& Pair:Sectors)
    {
        auto& Sector=Pair.second;
        bool Changed=Rebuilt;
        for(auto I:Sector.Tiles)
        {
            auto& Tile=Tiles[I];
            const int Detail=island::detailLevel((Tile.center-State.pos).len(),Tile.detail);
            Changed|=Detail!=Tile.detail;
            Tile.detail=Detail;
            if(!Dirty && !Rebuilt) continue;
            for(auto& Object:Tile.objects)
            {
                if(Object.source<0) continue;
                const bool Show=State.sources[Object.source].backAt<=State.time;
                Changed|=Show!=Object.visible;
                Object.visible=Show;
            }
        }
        if(!Changed) continue;
        Local.clear();
        for(auto I:Sector.Tiles)
        {
            const auto& Tile=Tiles[I];
            const int Detail=Tile.detail;
            for(const auto& Object:Tile.objects)
            {
                const char* Name=Object.variant(Detail==1 || Detail==2,Detail==2,Detail==3);
                if(!Name && bFabLandscape && (std::strcmp(Object.name,"RidgeFace")==0 || std::strcmp(Object.name,"GraniteMass")==0 ||
                    std::strcmp(Object.name,"Stack")==0 || std::strcmp(Object.name,"Fin")==0 ||
                    std::strcmp(Object.name,"Tufa")==0 || std::strcmp(Object.name,"Bastion")==0)) Name=Object.name;
                Name=island::closeStone(Object,Name,Detail==2);
                if(!Name || !Object.visible) continue;
                if(Object.source<0 && island::coveredByBuilding(State,Object.position)) continue;
                if(bFabLandscape && Object.source<0)
                {
                    const char* Choice=oceanfab::Habitat(Object,Name,Detail);
                    if(Choice!=Name && LibraryFits.contains(Choice)) Name=Choice;
                    else if(Object.trunk() && std::strcmp(Object.name,"Bamboo") && LibraryFits.contains("Beech"))
                        Name=Object.base>14.?"Beech":"BeechYoung";
                    else if((!std::strcmp(Object.name,"HillCrown") || !std::strcmp(Object.name,"Thicket"))
                            && LibraryFits.contains("BeechSmall")) Name="BeechSmall";

                    // Ecological Slope Mask (>40-45 deg -> tan(40)=0.84) + Exposed Volcanic Peak/Pinnacle Treeline:
                    // Never allow upright woody trees on steep cliff walls, narrow pinnacles, or bare volcanic summit domes;
                    // replace moderate rock ledges with low crevice shrubs/scree and leave sheer rock faces & summits clean.
                    const bool IsWoodyTree=Object.trunk() || !std::strcmp(Name,"Spruce") || !std::strcmp(Name,"Spire") ||
                        !std::strcmp(Name,"SpruceYoung") || !std::strcmp(Name,"Beech") || !std::strcmp(Name,"BeechYoung") ||
                        !std::strcmp(Name,"BeechSmall") || !std::strcmp(Name,"Maple") || !std::strcmp(Name,"Aspen") ||
                        !std::strcmp(Name,"Ginkgo") || !std::strcmp(Name,"GoatWillow") || !std::strcmp(Name,"Juniper") ||
                        !std::strcmp(Name,"Cane") || !std::strcmp(Name,"SeaPine") || !std::strcmp(Name,"SeaPineFar") ||
                        !std::strcmp(Name,"HillCrown") || !std::strcmp(Name,"HillFar") || !std::strcmp(Name,"CrownFar") ||
                        !std::strcmp(Name,"CanopyFar") || !std::strcmp(Name,"FigFar") || !std::strcmp(Name,"CinnamonFar") ||
                        !std::strcmp(Name,"SeaAlmondFar") || !std::strcmp(Name,"JungleBanyanFar") || !std::strcmp(Name,"BambooFar") ||
                        !std::strcmp(Name,"ThicketFar");
                    if(IsWoodyTree)
                    {
                        const double Hx0=ocean::terrain(Object.position-ocean::V{.65,0.});
                        const double Hx1=ocean::terrain(Object.position+ocean::V{.65,0.});
                        const double Hy0=ocean::terrain(Object.position-ocean::V{0.,.65});
                        const double Hy1=ocean::terrain(Object.position+ocean::V{0.,.65});
                        const double SlopeTan=FMath::Sqrt(((Hx1-Hx0)/1.3)*((Hx1-Hx0)/1.3)+((Hy1-Hy0)/1.3)*((Hy1-Hy0)/1.3));
                        const double RingAvg=.25*(
                            ocean::terrain(Object.position+ocean::V{4.5,0.})+ocean::terrain(Object.position-ocean::V{4.5,0.})+
                            ocean::terrain(Object.position+ocean::V{0.,4.5})+ocean::terrain(Object.position-ocean::V{0.,4.5}));
                        const double Pinnacle=Object.base-RingAvg;
                        const bool MomDaSpire=(Object.position.y< -270. && Object.position.x>90. && Object.base>34.);
                        const bool ExposedSummit=(Object.base>50.) || MomDaSpire || (Pinnacle>1.15 && Object.base>26.);
                        const double Hsh=std::sin(Object.position.x*17.13+Object.position.y*9.47)*4375.54;
                        const double Rnd=Hsh-std::floor(Hsh);
                        if(ExposedSummit)
                        {
                            // Keep volcanic summits & sharp pinnacles free of upright trees (only occasional tiny rock scrub below 53m)
                            if(Object.base>52. || MomDaSpire || Pinnacle>1.55 || Rnd>.16) continue;
                            Name=(LibraryFits.contains("Heath"))?"Heath":(LibraryFits.contains("Saltbrush")?"Saltbrush":nullptr);
                            if(!Name) continue;
                        }
                        else if(SlopeTan>.84)
                        {
                            // Above 50 deg (tan>1.19): bare rock; 40-50 deg: very sparse crevice shrub/scree
                            if(SlopeTan>1.19 || Rnd>.26) continue;
                            Name=(Rnd<.15 && LibraryFits.contains("Heath"))?"Heath":
                                 (LibraryFits.contains("Saltbrush")?"Saltbrush":
                                 (LibraryFits.contains("Rubble")?"Rubble":nullptr));
                            if(!Name) continue;
                        }
                        else if(SlopeTan>.66 && Object.base>36. && (!std::strcmp(Name,"Spruce") || !std::strcmp(Name,"Spire") || !std::strcmp(Name,"Beech") || !std::strcmp(Name,"SeaPine")))
                        {
                            // Wind-pruned upper-ridge transition (33-40 deg above 36m): low shrubs instead of tall spires
                            if(Rnd>.46) continue;
                            Name=(Rnd<.26 && LibraryFits.contains("Heath"))?"Heath":(LibraryFits.contains("Saltbrush")?"Saltbrush":"Juniper");
                        }
                        // Prevent trunkless skyline *Far proxies from hovering solo on exposed ridges
                        if(!std::strcmp(Name,"CrownFar") || !std::strcmp(Name,"HillFar") || !std::strcmp(Name,"CanopyFar") || !std::strcmp(Name,"FigFar"))
                        {
                            if(SlopeTan>.48 || Object.base>40. || Pinnacle>.85) continue;
                            if(LibraryFits.contains("BeechSmall")) Name="BeechSmall";
                        }
                    }
                }
                if(Detail==2 && !std::strcmp(Name,"Canopy"))
                {
                    const auto Root=Object.position+ocean::dir(Object.angle)*(.09*Object.scale);
                    Local.push_back({"Drapes",Root,Object.base+8.78*Object.scale,Object.angle,Object.scale});
                }
                Local.push_back(Object);
                Local.back().name=Name;
                // 4-Strata Rainforest Accentuation: boost emergent canopy crowns on fertile low-to-mid valley ground
                if(bFabLandscape && Object.source<0 && Object.base>4.5 && Object.base<38. &&
                   (!std::strcmp(Name,"Beech") || !std::strcmp(Name,"Maple") || !std::strcmp(Name,"Ginkgo") ||
                    !std::strcmp(Name,"JungleBanyan") || !std::strcmp(Name,"Fig") || !std::strcmp(Name,"Canopy")))
                {
                    const double TierSeed=.5+.5*std::sin(Object.position.x*3.71-Object.position.y*2.93);
                    if(TierSeed>.52) Local.back().scale*=1.08+.16*(TierSeed-.52)/.48;
                }
                if(bFabLandscape && !std::strcmp(Object.name,"Cliff") && creek::falls(Object.position)<19.)
                    Local.back().scale*=.91;
            }
        }
        SubmitGrove(Sector.Group,Local);
    }
}

void AOceanWorld::RefreshResources(const ocean::Game& State)
{
    // Cache batches of 32 resource nodes. Picking up a stone only invalidates one batch.
    int32 Count=int32(State.sources.size());
    for(int32 Start=0;Start<Count;Start+=32)
    {
        int32 Id=Start/32;
        uint32 Mask=0;
        int32 End=FMath::Min(Start+32,Count);
        for(int32 I=Start;I<End;I++)
        {
            const auto& S=State.sources[I];
            if(S.kind!=ocean::Kind::Palm && S.kind!=ocean::Kind::Fish && S.kind!=ocean::Kind::Crab && S.backAt<=State.time)
                Mask|=1u<<(I-Start);
        }
        if(!Resources.IsValidIndex(Id))
        {
            Resources.Add(Layer(GroundMaterial,true));
            ActiveMasks.Add(0);
        }
        if(ActiveMasks[Id]==Mask) continue;
        scenery::Mesh Batch;
        for(int32 I=Start;I<End;I++)
            if(Mask&(1u<<(I-Start))) Batch.resource(State.sources[I]);
        Batch.upload(Resources[Id]);
        ActiveMasks[Id]=Mask;
    }
    scenery::Mesh Fixed;
    for(const auto& B:State.buildings)
        if(B.kind!=ocean::Raft) Fixed.building(B,State.time);
    Fixed.upload(Shelters);
    LastRevision=State.revision;
}

void AOceanWorld::Sound(const ocean::Game& State)
{
    EnvironmentAudio.track(State);
    if(!Surf || Surf->GetAvailableAudioByteCount()>3000) return;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(1536);
    EnvironmentAudio.render(State,Samples.GetData(),Samples.Num());
    Surf->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
}

void AOceanWorld::Present(const ocean::Game& State,float DeltaTime)
{
    if(!Water) return;
    Sound(State);
    const auto Weather=ocean::climate(State.time);
    // Animate the material clock at display cadence. Only procedural CPU meshes
    // are rate-limited below. A pause freezes the wind, droplets and rings.
    if(LastTime!=State.time)
    {
        Footprints.tick(State);
        for(auto* Dynamic:{StreamMaterial.Get(),WaterMaterial.Get(),PlantMaterial.Get(),LeafMaterial.Get(),
                           BeachMaterial.Get(),CloudsMaterial.Get()})
            if(Dynamic) Dynamic->SetScalarParameterValue(TEXT("OceanTime"),float(State.time));
        if(StreamMaterial)
        {
            auto Ring=[&](const creek::Ring& Event,FName X,FName Y,FName Age,FName Strength)
            {
                StreamMaterial->SetScalarParameterValue(X,float(Event.center.x));
                StreamMaterial->SetScalarParameterValue(Y,float(Event.center.y));
                StreamMaterial->SetScalarParameterValue(Age,float(std::clamp(State.time-Event.born,0.,2.)));
                StreamMaterial->SetScalarParameterValue(Strength,float(Event.strength));
            };
            Ring(Footprints.newest,TEXT("FootX"),TEXT("FootY"),TEXT("FootAge"),TEXT("FootPower"));
            Ring(Footprints.older,TEXT("LastX"),TEXT("LastY"),TEXT("LastAge"),TEXT("LastPower"));
        }
    }
    UntilUpdate-=DeltaTime;
    bool Dirty=LastRevision!=State.revision;
    if(!Look) return;
    const bool LookChanged=LookSerial!=Look->Serial;
    if(LookChanged)
    {
        LookSerial=Look->Serial;
        auto Set=[](UMaterialInstanceDynamic* Mat, FName Key,float Amount)
        {
            if(Mat) Mat->SetScalarParameterValue(Key,Amount);
        };
        Set(LeafMaterial,TEXT("LeafLight"),Look->Foliage);
        Set(LeafMaterial,TEXT("BreezeScale"),Look->Breeze);
        Set(PlantMaterial,TEXT("BreezeScale"),Look->Breeze);
        Set(PlantMaterial,TEXT("SkinLight"),Look->Skin);
        Set(HandSkinMaterial,TEXT("SkinLight"),Look->Skin);
        Set(BeachMaterial,TEXT("ReliefScale"),Look->Relief);
        Set(WaterMaterial,TEXT("ChopScale"),Look->Ripples);
        Set(WaterMaterial,TEXT("FoamScale"),Look->Breakers);
        Set(StreamMaterial,TEXT("WaterClarity"),Look->Clarity);
        Set(StreamMaterial,TEXT("SprayScale"),Look->Spray);
    }
    // Drive MPC_PlayerInteraction every display frame so nearby ferns & grass part smoothly around footsteps.
    if(PlayerCollection)
    {
        if(auto* PlayerMPC=GetWorld()->GetParameterCollectionInstance(PlayerCollection))
        {
            const double GroundH=ocean::terrain(State.pos);
            const float NearGround=(State.z-GroundH<6.0 && !State.swimming)?1.f:0.f;
            const FVector FeetWorld=scenery::point(State.pos,State.z+.35);
            PlayerMPC->SetVectorParameterValue(TEXT("PlayerLocation"),
                FLinearColor(float(FeetWorld.X),float(FeetWorld.Y),float(FeetWorld.Z),NearGround));
        }
    }
    if(WindCollection)
    {
        if(auto* WindMPC=GetWorld()->GetParameterCollectionInstance(WindCollection))
        {
            WindMPC->SetVectorParameterValue(TEXT("GlobalWindVector"),
                FLinearColor(float(Weather.wind.x),float(Weather.wind.y),float(Weather.force),float(State.time)));
            WindMPC->SetScalarParameterValue(TEXT("OceanTime"),float(State.time));
            WindMPC->SetScalarParameterValue(TEXT("Gale"),float(Weather.force));
            WindMPC->SetScalarParameterValue(TEXT("Moisture"),float(Weather.wet));
            WindMPC->SetScalarParameterValue(TEXT("Cloudiness"),float(Weather.cloud));
            WindMPC->SetScalarParameterValue(TEXT("BreezeScale"),Look->Breeze);
        }
    }
    if(FoliageWindCollection)
    {
        if(auto* FoliageMPC=GetWorld()->GetParameterCollectionInstance(FoliageWindCollection))
        {
            const float WindStr=FMath::Clamp(float((.58+.78*Weather.force)*Look->Breeze),.25f,1.75f);
            const float WindDir=float(FMath::Fmod(FMath::Atan2(Weather.wind.y,Weather.wind.x)/(2.*UE_PI)+1.,1.));
            FoliageMPC->SetScalarParameterValue(TEXT("Wind Strength"),WindStr);
            FoliageMPC->SetScalarParameterValue(TEXT("Wind Direction"),WindDir);
        }
    }
    if(!Dirty && !LookChanged && (LastTime==State.time || UntilUpdate>0) && HadGhost==(State.plan!=ocean::Count)) return;
    if(State.time<LastTime) Wetness=0.;
    const double Step=FMath::Clamp(State.time-LastTime,0.,6.5);
    LastTime=State.time;
    UntilUpdate=1.f/30;
    RefreshBiomes(State,Dirty);
    if(Dirty) RefreshResources(State);
    double T=State.time;
    ShowRain(State,Weather);
    for(auto* Windy:{WaterMaterial.Get(),StreamMaterial.Get(),PlantMaterial.Get(),LeafMaterial.Get(),BeachMaterial.Get(),CloudsMaterial.Get()})
    {
        if(!Windy) continue;
        Windy->SetScalarParameterValue(TEXT("Gale"),float(Weather.force));
        Windy->SetScalarParameterValue(TEXT("WindX"),float(Weather.wind.x));
        Windy->SetScalarParameterValue(TEXT("WindY"),float(Weather.wind.y));
    }
    for(auto* SurfaceMat:{BeachMaterial.Get(),PlantMaterial.Get(),LeafMaterial.Get(),HandSkinMaterial.Get(),
                          FabBarkMaterial.Get(),FabRoseMaterial.Get()})
        if(SurfaceMat) SurfaceMat->SetScalarParameterValue(TEXT("Moisture"),float(Weather.wet));
    for(auto& RockPair:FabRockSpeciesMIDs)
        if(RockPair.Value) RockPair.Value->SetScalarParameterValue(TEXT("Moisture"),float(Weather.wet));
    for(auto* Liquid:{StreamMaterial.Get(),WaterMaterial.Get()})
        if(Liquid) Liquid->SetScalarParameterValue(TEXT("Rainfall"),float(Weather.rain));
    const auto Solar=ocean::sunlight(State.hour(),Weather);
    const double Altitude=Solar.height;
    // Retain luminous detail in palms & undergrowth at dawn/sunset and under rain clouds.
    const double Twilight=Solar.daylight*(1.-ocean::weatherRamp(.071,.38,Altitude));
    const double Fill=1.47+.56*Weather.cloud*Weather.cloud*Solar.daylight+1.17*Twilight;
    AmbientLight->SetIntensity(float(Fill)*Look->Skylight);
    if(WindCollection)
    {
        if(auto* WindMPC=GetWorld()->GetParameterCollectionInstance(WindCollection))
        {
            WindMPC->SetVectorParameterValue(TEXT("SunDirection"),
                FLinearColor(float(Solar.horizontal.x),float(Solar.horizontal.y),float(Altitude),float(Solar.beam)*Look->Sunlight));
            WindMPC->SetScalarParameterValue(TEXT("Daylight"),float(Solar.daylight));
        }
    }
    for(auto* Liquid:{StreamMaterial.Get(),WaterMaterial.Get(),CloudsMaterial.Get()})
        if(Liquid)
        {
            Liquid->SetScalarParameterValue(TEXT("SunEast"),float(Solar.horizontal.y));
            Liquid->SetScalarParameterValue(TEXT("SunNorth"),float(Solar.horizontal.x));
            Liquid->SetScalarParameterValue(TEXT("SunHeight"),float(Altitude));
            Liquid->SetScalarParameterValue(TEXT("Beam"),float(Solar.beam)*Look->Sunlight);
        }
    if(CloudsMaterial)
    {
        CloudsMaterial->SetScalarParameterValue(TEXT("Daylight"),float(Solar.daylight));
        CloudsMaterial->SetScalarParameterValue(TEXT("Cloudiness"),float(Weather.cloud));
    }
    const double Spray=std::exp(-.061*creek::falls(State.pos));
    Wetness=State.swimming?1.:std::max({Spray*.84,Wetness-Step*.16,Weather.wet*.93});
    if(PlantMaterial) PlantMaterial->SetScalarParameterValue(TEXT("WetSkin"),float(Wetness));
    if(HandSkinMaterial)
    {
        HandSkinMaterial->SetScalarParameterValue(TEXT("WetSkin"),float(Wetness));
        const float Dirt=FMath::Clamp(.18f-.10f*float(Wetness),0.04f,0.28f);
        HandSkinMaterial->SetScalarParameterValue(TEXT("DirtAmount"),Dirt);
    }
    // 4-phase atmospheric Color Grading & Exposure tuning (Dawn / Noon / Sunset / Night)
    if(PostProcess)
    {
        auto& S=PostProcess->Settings;
        const float Day=float(Solar.daylight);
        const float LowSun=float(Twilight);
        const bool Morning=State.hour()<12.;
        const float Night=1.f-Day;
        const float Warmth=LowSun*(Morning?1.f:1.35f);
        S.WhiteTemp=FMath::Lerp(6620.f+220.f*Warmth,5500.f,Night);
        S.AutoExposureBias=FMath::Lerp(.02f+.17f*LowSun,.40f,Night);
        S.BloomIntensity=FMath::Lerp(.18f+.12f*LowSun,.19f,Night);
        S.ColorSaturation=FVector4(.95+.07*LowSun-.12*Night,.86+.05*LowSun-.08*Night,.92+.06*Night,1.);
        S.ColorContrast=FVector4(.99-.015*LowSun,.99-.015*LowSun,.99-.015*LowSun,1.);
        // Lift shadows gently at dawn & night so palms and deep bamboo foliage never crush to black.
        const double ShadowLift=1.+.055*LowSun+.035*Night;
        S.ColorGamma=FVector4(ShadowLift,ShadowLift,ShadowLift+.012*Night,1.);
        S.ColorGainShadows=FVector4(1.-.01*LowSun,1.+.02*LowSun,1.+.06*LowSun+.08*Night,1.);
    }
    // Even a tiny rotation discards every cached directional shadow page.
    // Limit angular drift instead of ticking on a timer so a time jump is
    // reflected immediately. Use a smaller step near the horizon.
    const FVector Incident(-Solar.horizontal.x,-Solar.horizontal.y,-Altitude);
    const double Limit=CinematicSettings().SunStep*FMath::Clamp(Altitude*4.,.25,1.);
    if(Limit<=0. || FVector::DotProduct(Incident,Sun->GetForwardVector())<FMath::Cos(FMath::DegreesToRadians(Limit)))
        Sun->SetWorldRotation(Incident.Rotation());
    Sun->SetIntensity(float(9.85*Solar.beam*Look->Sunlight));
    Moon->SetIntensity(float(.45*(1.-Solar.daylight)*(1.-.71*Weather.cloud)));
    Sun->SetLightColor(FMath::Lerp(FLinearColor(1,.41f,.16f),FLinearColor(1,.976f,.91f),
                                   float(FMath::Clamp(Altitude*1.29,0.,1.))));
    const double Highland=std::clamp((ocean::terrain(State.pos)-2.)/14.,0.,1.);
    const double Mist=std::exp(-Altitude*Altitude*8.);
    const double Valley=std::exp(-.15*std::max(0.,creek::bank(State.pos)));
    // Trap mist in the humid saddle without whitening the beach.
    const double PassFog=creek::ease(302.,339.,-State.pos.x)*(1.-creek::ease(437.,489.,-State.pos.x))*
                         (1.-creek::ease(14.,68.,std::abs(State.pos.y-ocean::passEast(State.pos.x))));
    const double Density=.0085+PassFog*(.020+.026*Weather.wet)+.013*Highland+(.005+.018*Highland)*Mist+.011*Valley+.050*Spray+.038*Weather.rain;
    Sun->SetVolumetricScatteringIntensity(float(Look->Shafts*(1.66+3.19*Valley+1.62*Highland+.51*Mist+1.12*PassFog)*(1.-.7*Weather.rain)));
    Fog->SetFogDensity(State.diving()?.55f:float(Density*Look->Mist));
    // Delicate distant Aerial Perspective (0.0016..0.0032): keeps sunset & sky crystal clear while separating outer islands in cool blue haze
    Fog->SetSecondFogDensity(State.diving()?0.f:float((.0016+.0014*Weather.cloud+.0008*Twilight)*Look->Mist));
    const bool NowDiving=State.diving();
    if(WasDiving!=NowDiving)
    {
        WasDiving=NowDiving;
        if(WaterMaterial) WaterMaterial->SetScalarParameterValue(TEXT("Underwater"),WasDiving?1.f:0.f);
    }
    if(NowDiving)
    {
        Fog->SetFogInscatteringColor(FLinearColor(.008f,.22f,.26f));
    }
    else
    {
        const FLinearColor DayAzure(.30f,.58f,.90f);
        const FLinearColor GoldenMist(.86f,.52f,.30f);
        const FLinearColor StormSlate(.34f,.46f,.58f);
        FLinearColor AerialCol=FMath::Lerp(DayAzure,GoldenMist,float(Twilight*.82));
        AerialCol=FMath::Lerp(AerialCol,StormSlate,float(Weather.cloud*.50+.35*Weather.rain));
        Fog->SetFogInscatteringColor(AerialCol);
    }
#if WITH_EDITOR
    const double SeaStart=FPlatformTime::Seconds();
#endif
    Ocean.waves(State.pos,T);
    Ocean.upload(Water,true);
#if WITH_EDITOR
    SeaMilliseconds=(FPlatformTime::Seconds()-SeaStart)*1000.;
#endif

    scenery::Mesh Creatures;
    for(const auto& S:State.sources)
    {
        if(S.backAt>T || (S.home-State.pos).len2()>6400) continue;
        if(S.kind==ocean::Kind::Fish || S.kind==ocean::Kind::Crab) Creatures.animal(S,T);
    }
    Creatures.upload(Wildlife);

    scenery::Mesh Moving,Burn;
    double Closest=26*26;
    FVector LightAt=FVector::ZeroVector;
    for(const auto& B:State.buildings)
    {
        if(B.kind==ocean::Raft) Moving.building(B,T);
        if(B.kind!=ocean::Fire) continue;
        FVector Base=scenery::point(B.pos,ocean::terrain(B.pos));
        for(int I=0;I<6;I++)
        {
            FVector Foot=Base+scenery::point(ocean::dir(I*2.4)*.18,.17);
            Burn.beam(Foot,Base+FVector(12*std::cos(I+T*8),7*std::sin(T*11),69+19*std::sin(T*9+I)),
                      12,1,scenery::rgb(I%2?0xff6810:0xffd942),5);
        }
        double Dist=(B.pos-State.pos).len2();
        if(Dist<Closest) { Closest=Dist; LightAt=Base+FVector(0,0,87); }
    }
    Moving.upload(Boats);
    Burn.upload(Flames);
    FireLight->SetVisibility(Closest<26*26);
    FireLight->SetWorldLocation(LightAt);
    FireLight->SetIntensity(float(1300+170*std::sin(T*18)));

    if(State.plan!=ocean::Count)
    {
        auto Preview=State.preview();
        scenery::Mesh Shape;
        Shape.building(Preview.object,T);
        FLinearColor Tint=scenery::rgb(Preview.reason.empty()?0x39dfb2:0xef4a29);
        for(auto& C:Shape.Colors) C=Tint;
        Shape.upload(Ghost);
        HadGhost=true;
    }
    else if(HadGhost)
    {
        Ghost->ClearAllMeshSections();
        HadGhost=false;
    }
}
