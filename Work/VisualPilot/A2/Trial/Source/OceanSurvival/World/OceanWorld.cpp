#include "OceanWorld.h"
#if WITH_EDITOR
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "PCGVolume.h"
#endif
#include "Scenery.h"
#include "../Visuals/Grove.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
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
    Atmosphere->MultiScatteringFactor=1.25f;
    Atmosphere->RayleighScatteringScale=.033f;
    Atmosphere->MieScatteringScale=.0028f;
    Atmosphere->MieAnisotropy=.80f;
    Atmosphere->AerialPespectiveViewDistanceScale=.92f;
    Atmosphere->GroundAlbedo=FColor(48,128,152);

    VolumetricClouds=CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("VolumetricClouds"));
    VolumetricClouds->SetupAttachment(RootComponent);
    VolumetricClouds->LayerBottomAltitude=2.4f;
    VolumetricClouds->LayerHeight=4.6f;
    VolumetricClouds->TracingStartMaxDistance=280.f;
    VolumetricClouds->TracingMaxDistance=96.f;
    VolumetricClouds->bUsePerSampleAtmosphericLightTransmittance=false;
    VolumetricClouds->SkyLightCloudBottomOcclusion=.14f;
    VolumetricClouds->ViewSampleCountScale=1.25f;
    VolumetricClouds->ShadowViewSampleCountScale=.55f;
    VolumetricClouds->GroundAlbedo=FColor(48,128,152);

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
    Sun->ContactShadowLength=.06f;
    Sun->ContactShadowLengthInWS=false;
    Sun->SetLightSourceAngle(.65f);
    Sun->bCastCloudShadows=true;
    Sun->CloudShadowStrength=.65f;
    Sun->CloudShadowOnAtmosphereStrength=.72f;
    Sun->CloudShadowOnSurfaceStrength=.52f;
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
    Fog->SetFogDensity(.014f);
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogDistance(10500.f);
    Fog->SetVolumetricFogScatteringDistribution(.82f);
    Fog->SetVolumetricFogAlbedo(FColor(212,226,230));
    Fog->SetFogHeightFalloff(.195f);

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
        S.LumenDiffuseColorBoost=1.35f;
        S.bOverride_IndirectLightingIntensity=true;
        S.IndirectLightingIntensity=1.35f;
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
        S.FilmToe=.50f;
        S.bOverride_FilmShoulder=true;
        S.FilmShoulder=.26f;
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

    // Runtime Virtual Texture volumes covering the full expanded Dao Binh Minh mega-island (880x720x140 m).
    RvtColorVolume=CreateDefaultSubobject<URuntimeVirtualTextureComponent>(TEXT("RVTColorVolume"));
    RvtColorVolume->SetupAttachment(RootComponent);
    RvtColorVolume->SetRelativeLocation(FVector(-76000.,-46000.,-2000.));
    RvtColorVolume->SetRelativeScale3D(FVector(88000.,72000.,14000.));

    RvtHeightVolume=CreateDefaultSubobject<URuntimeVirtualTextureComponent>(TEXT("RVTHeightVolume"));
    RvtHeightVolume->SetupAttachment(RootComponent);
    RvtHeightVolume->SetRelativeLocation(FVector(-76000.,-46000.,-2000.));
    RvtHeightVolume->SetRelativeScale3D(FVector(88000.,72000.,14000.));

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
    if(Mode==0) // Hiệu năng (Performance: 30+ FPS smooth on M1 Pro while keeping VSM, Nanite, RVT & 3D Clouds)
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
    else if(Mode==1) // Cân bằng (Balanced - Default: Lumen GI + VSM + Nanite + RVT + 3D Clouds)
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
        SetInt(TEXT("r.Lumen.TraceMeshSDFs"),1);
        SetInt(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),16);
        SetInt(TEXT("r.Lumen.ScreenProbeGather.TracingOctahedronResolution"),8);
        SetFloat(TEXT("r.LumenScene.SurfaceCache.CardCaptureRefreshFraction"),.25f);
        SetInt(TEXT("r.VolumetricCloud.ShadowMap"),1);
        SetInt(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"),96);
        SetInt(TEXT("r.VolumetricCloud.Shadow.ViewRaySampleMaxCount"),48);
        SetInt(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),4);
        SetInt(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),2);
        SetFloat(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),0.f);
        SetInt(TEXT("r.VolumetricFog"),1);
        SetInt(TEXT("r.VolumetricFog.GridPixelSize"),8);
        SetInt(TEXT("r.VolumetricFog.GridSizeZ"),96);
        SetInt(TEXT("r.SSS.HalfRes"),0);
        if(VolumetricClouds)
        {
            VolumetricClouds->bUsePerSampleAtmosphericLightTransmittance=true;
            VolumetricClouds->ViewSampleCountScale=1.65f;
            VolumetricClouds->ShadowViewSampleCountScale=1.f;
        }
        if(PostProcess)
        {
            auto& S=PostProcess->Settings;
            S.LumenSceneLightingQuality=1.15f;
            S.LumenFinalGatherQuality=1.15f;
            S.LumenReflectionQuality=1.f;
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
    for(const auto* Key:island::groveSpecies)
    {
        const auto Path=island::groveAsset(Key);
        auto* Static=LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+FPackageName::GetShortName(Path)));
        if(Static) GroveModels.Add(FName(UTF8_TO_TCHAR(Key)),Static);
        else UE_LOG(LogTemp,Error,TEXT("Missing %s. Run OceanPrepare."),*Path);
    }
    FParse::Value(FCommandLine::Get(),TEXT("A2Stage="),PilotStage);
    FParse::Value(FCommandLine::Get(),TEXT("A2Salt="),Plot.Salt);
    FParse::Value(FCommandLine::Get(),TEXT("A2Sky="),PilotSky);
    PilotClay=FParse::Param(FCommandLine::Get(),TEXT("A2Clay"));
    PilotLeafClay=FParse::Param(FCommandLine::Get(),TEXT("A2LeafClay"));
    UE_LOG(LogTemp,Display,TEXT("A2 stage=%d salt=%d clay=%d leafClay=%d skylightFactor=%.3f"),PilotStage,Plot.Salt,PilotClay,PilotLeafClay,PilotStage>=4?PilotSky:1.f);
    if(PilotClay || PilotLeafClay || FParse::Param(FCommandLine::Get(),TEXT("A2FlatLeaf"))) PilotGrey=Dynamic(TEXT("M_A2Clay"));
    if(PilotStage>=1)
    {
        for(const char* Key:{"Bamboo","Taro","Sedge","ShadeGrass","FineGrass","Grass","MossSlab","DryLeaves3D"})
        {
            const auto Path=island::groveAsset(Key)+TEXT("_N1");
            auto* SM=LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+FPackageName::GetShortName(Path)));
            if(SM) GroveModels.Add(FName(*(FString(UTF8_TO_TCHAR(Key))+TEXT("_N1"))),SM);
            else UE_LOG(LogTemp,Error,TEXT("A2 missing %s"),*Path);
        }
    }
    if(PilotStage>=2)
    {
        PilotPlant=Dynamic(TEXT("M_Tropics16_N1"));
        PilotLeaf=Dynamic(TEXT("M_Leaves16_N1"));
        PilotGround=Dynamic(TEXT("M_Coast16_N1"));
        PilotBlade=Dynamic(TEXT("M_Leaves16_N1"));
        PilotLitter=Dynamic(TEXT("M_Leaves16_N1"));
        if(PilotBlade) PilotBlade->SetScalarParameterValue(TEXT("LeafClass"),1);
        if(PilotLitter) PilotLitter->SetScalarParameterValue(TEXT("LeafClass"),2);
        if(!PilotPlant || !PilotLeaf || !PilotGround || !PilotBlade || !PilotLitter)
            UE_LOG(LogTemp,Error,TEXT("A2 missing isolated parent material"));
    }
    LeafMaterial=Dynamic(TEXT("M_Leaves16"),TEXT("M_Leaves15"));
    PlantMaterial=Dynamic(TEXT("M_Tropics16"),TEXT("M_Tropics15"));
    HandSkinMaterial=Dynamic(TEXT("M_HandSkin16"),TEXT("M_Tropics16"));
    BeachMaterial=Dynamic(TEXT("M_Coast16"),TEXT("M_Coast15"));
    StreamMaterial=Dynamic(TEXT("M_Flow16"),TEXT("M_Flow15"));
    WaterMaterial=Dynamic(TEXT("M_Water16"),TEXT("M_Water15"));
    CloudsMaterial=Dynamic(TEXT("M_Cirrus15"));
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
        const bool PrimaryIsland=(&Island==&ocean::islands[0]);
        scenery::LandGrid Grid(Island);
        for(int Y=0;Y<Grid.East.Num()-1;Y+=scenery::LandGrid::Cells)
            for(int X=0;X<Grid.North.Num()-1;X+=scenery::LandGrid::Cells)
            {
                scenery::Mesh Terrain;
                Terrain.land(Grid,X,Y);
                const bool AboveWater=Terrain.P.ContainsByPredicate([](const FVector& At) { return At.Z>-100.; });
                auto* Patch=Layer(BeachMaterial,AboveWater);
                if(PrimaryIsland && RvtColorAsset && RvtHeightAsset)
                {
                    Patch->RuntimeVirtualTextures.Add(RvtColorAsset);
                    Patch->RuntimeVirtualTextures.Add(RvtHeightAsset);
                    Patch->VirtualTextureRenderPassType=ERuntimeVirtualTextureMainPassType::Always;
                    Patch->MarkRenderStateDirty();
                }
                // Keep a single ground surface. Move only triangles in the plot into section 1.
                if(PilotGround && PrimaryIsland && Terrain.P.Num() &&
                   Terrain.P[0].X<=-5400 && Terrain.P.Last().X>=-6600 &&
                   Terrain.P[0].Y<=-8500 && Terrain.P.Last().Y>=-9700)
                {
                    scenery::Mesh Inset;
                    TMap<int32,int32> Remap;
                    TArray<int32> Outside;
                    for(int32 I=0; I<Terrain.Indices.Num();I+=3)
                    {
                        auto* Tri=Terrain.Indices.GetData()+I;
                        const auto Center=(Terrain.P[Tri[0]]+Terrain.P[Tri[1]]+Terrain.P[Tri[2]])/300.;
                        if(!pilot::Inside({Center.X,Center.Y})) { Outside.Append(Tri,3); continue; }
                        for(int32 J=0;J<3;++J)
                        {
                            const int32 K=Tri[J];
                            if(!Remap.Contains(K))
                            {
                                const auto P=Terrain.P[K];
                                auto Paint=Terrain.Colors[K];
                                const double D=island::forestTrack({P.X*.01,P.Y*.01});
                                Paint.G=float(.02+.98*(1.-creek::ease(.58,1.72,D)));
                                Remap.Add(K,Inset.P.Num());
                                Inset.P.Add(P); Inset.Colors.Add(Paint); Inset.N.Add(Terrain.N[K]);
                                Inset.Tangents.Add(Terrain.Tangents[K]); Inset.UV.Add(Terrain.UV[K]);
                                Inset.Aux.Add(Terrain.Aux[K]); Inset.Field.Add(Terrain.Field[K]); Inset.Extra.Add(Terrain.Extra[K]);
                            }
                            Inset.Indices.Add(Remap.FindChecked(K));
                        }
                    }
                    Terrain.Indices=MoveTemp(Outside);
                    Patch->SetMaterial(1,PilotGround);
                    Inset.upload(Patch,false,1);
                    UE_LOG(LogTemp,Display,TEXT("A2 terrain %s section=1 vertices=%d triangles=%d outside=%d"),*Patch->GetName(),Inset.P.Num(),Inset.Indices.Num()/3,Terrain.Indices.Num()/3);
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

// A sector owns one component per species. A 56 m square gives the renderer
// separate bounds for neighbouring valleys without thousands of tiny draws.
void AOceanWorld::SubmitGrove(FGroveGroup& Group,const std::vector<island::Instance>& Stems)
{
    for(auto& Pair:Group) Pair.second.Next.Reset();
    int32 Inputs=0,Rejected=0,Debris=0;
    for(auto Stem:Stems)
    {
        std::string Key=Stem.name;
        FQuat Rotation(FVector::UpVector,Stem.angle);
        if(pilot::Inside(Stem.position))
        {
            ++Inputs;
            const bool Changed=Key=="Bamboo" || Key=="Taro" || Key=="MossSlab" || Key=="Grass" ||
                               Key=="FineGrass" || Key=="ShadeGrass" || Key=="Sedge";
            if(PilotStage>=3)
            {
                // Use eligible existing litter sites. Dry leaves conform to the local tangent.
                if(Key=="BambooMat" && island::forestTrack(Stem.position)>1.1 &&
                   island::forestTrack(Stem.position)<3.1)
                {
                    Stem.name="DryLeaves3D";
                    Key=Stem.name;
                    auto P=Stem.position;
                    const double dx=(ocean::terrain(P+ocean::V{.15,0})-ocean::terrain(P-ocean::V{.15,0}))/.3;
                    const double dy=(ocean::terrain(P+ocean::V{0,.15})-ocean::terrain(P-ocean::V{0,.15}))/.3;
                    const FVector Normal=FVector(-dx,-dy,1.).GetSafeNormal();
                    Rotation=FQuat::FindBetweenNormals(FVector::UpVector,Normal)*Rotation;
                    Stem.base=ocean::terrain(P)+.002;
                    Stem.scale=std::clamp(Stem.scale,.58,.88);
                }
                if(!Plot.Place(Stem)) { ++Rejected; continue; }
                if(Key=="DryLeaves3D") ++Debris;
                else Rotation=FQuat(FVector::UpVector,Stem.angle);
            }
            // Split the same local batches for the control, so the hue seed/order is comparable.
            if(Changed || Key=="DryLeaves3D") Key+=PilotStage>=1?"_N1":"_A0";
        }
        auto& Batch=Group[Key];
        Batch.Next.Emplace(Rotation,scenery::point(Stem.position,Stem.base),FVector(Stem.scale));
    }
    if(Inputs && FParse::Param(FCommandLine::Get(),TEXT("A2Audit")))
        UE_LOG(LogTemp,Display,TEXT("A2 placement floor=%d input=%d reject=%d output=%d dry=%d"),&Group==&Understory,Inputs,Rejected,Inputs-Rejected,Debris);
    for(auto It=Group.begin();It!=Group.end();)
    {
        auto& Batch=It->second;
        auto* Part=Batch.Component.Get();
        if(Batch.Next.IsEmpty())
        {
            if(Part) Part->DestroyComponent();
            It=Group.erase(It);
            continue;
        }
        bool Changed=!Part || Batch.Active.Num()!=Batch.Next.Num();
        for(int32 I=0;!Changed && I<Batch.Next.Num();++I)
            Changed=!Batch.Next[I].Equals(Batch.Active[I],1.e-6);
        if(Changed)
        {
            if(!Part)
            {
                FString Key(UTF8_TO_TCHAR(It->first.c_str()));
                const bool TrialKey=Key.EndsWith(TEXT("_N1")) || Key.EndsWith(TEXT("_A0"));
                FString Species=TrialKey?Key.LeftChop(3):Key;
                auto* Model=GroveModels.FindRef(FName(*(Key.EndsWith(TEXT("_A0"))?Species:Key))).Get();
                if(!Model) { ++It; continue; }
                Part=NewObject<UInstancedStaticMeshComponent>(this);
                Batch.Component=Part;
                Part->InstancingRandomSeed=int32((FCrc::StrCrc32(*Species)^913754u)&0x7fffffff) | 1;
                Part->SetupAttachment(RootComponent);
                Part->SetMobility(EComponentMobility::Movable);
                Part->SetCanEverAffectNavigation(false);
                Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Part->SetStaticMesh(Model);
                Part->SetNumCustomDataFloats(2);
                Part->SetBoundsScale(1.12f);
                Part->WorldPositionOffsetDisableDistance=3600;
                if(&Group==&Understory)
                {
                    Part->SetCullDistances(2900,4800);
                    Part->SetCastShadow(false);
                    Part->bAffectDistanceFieldLighting=false;
                }
                if(PilotStage>=3 && TrialKey && (Species==TEXT("MossSlab") || Species==TEXT("DryLeaves3D")))
                {
                    Part->SetCastShadow(true);
                    Part->bAffectDistanceFieldLighting=Species==TEXT("MossSlab");
                }
                static const bool NoCanopyShadow=FParse::Param(FCommandLine::Get(),TEXT("A2NoCanopyShadow"));
                static const bool ShortWind=FParse::Param(FCommandLine::Get(),TEXT("A2ShortWind"));
                static const bool FlatLeaf=FParse::Param(FCommandLine::Get(),TEXT("A2FlatLeaf"));
                static const bool OldFloorShadow=FParse::Param(FCommandLine::Get(),TEXT("A2OldFloorShadow"));
                if(NoCanopyShadow && Model->GetStaticMaterials().ContainsByPredicate(
                    [](const FStaticMaterial& Slot){return Slot.MaterialSlotName==TEXT("Leaves");}))
                    Part->SetCastShadow(false);
                if(ShortWind) Part->WorldPositionOffsetDisableDistance=1000;
                if(OldFloorShadow && TrialKey && (Species==TEXT("MossSlab") || Species==TEXT("DryLeaves3D")))
                {
                    Part->SetCastShadow(false);
                    Part->bAffectDistanceFieldLighting=false;
                }
                for(int32 I=0;I<Model->GetStaticMaterials().Num();++I)
                {
                    bool Leaf=Model->GetStaticMaterials()[I].MaterialSlotName==TEXT("Leaves");
                    UMaterialInterface* Active=Leaf?LeafMaterial.Get():PlantMaterial.Get();
                    if(TrialKey && PilotStage>=2)
                    {
                        if(!Leaf) Active=PilotPlant.Get();
                        else if(Species==TEXT("Bamboo")) Active=PilotBlade.Get();
                        else if(Species==TEXT("DryLeaves3D")) Active=PilotLitter.Get();
                        else Active=PilotLeaf.Get();
                    }
                    if(Leaf && FlatLeaf && PilotGrey) Active=PilotGrey.Get();
                    if(TrialKey && (PilotClay || (PilotLeafClay && Species==TEXT("Taro")))) Active=PilotGrey.Get();
                    Part->SetMaterial(I,Active);
                }
            }
            // Keep the root phase common to trunk and canopy. Scale is
            // supplied separately so wind compliance follows plant height.
            TArray<float> Growth;
            Growth.Reserve(2*Batch.Next.Num());
            for(const auto& Transform:Batch.Next)
            {
                const FVector Pos=Transform.GetTranslation();
                Growth.Add(float(.0019*Pos.X+.0043*Pos.Y));
                Growth.Add(float(Transform.GetScale3D().X));
            }
            if(Part->GetInstanceCount()==Batch.Next.Num())
                Part->BatchUpdateInstancesTransforms(0,Batch.Next,false,false,true);
            else
            {
                Part->ClearInstances();
                Part->AddInstances(Batch.Next,false,false,false);
            }
            Part->SetCustomData(0,Batch.Next.Num()-1,Growth,false);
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
        FloorStems[Slot]=Plot.Patch(Id);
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
    if(PilotStage>=3 && Rebuilt) Plot.Cache(State);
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
                Name=island::closeStone(Object,Name,Detail==2);
                if(!Name || !Object.visible) continue;
                if(Object.source<0 && island::coveredByBuilding(State,Object.position)) continue;
                if(Detail==2 && !std::strcmp(Name,"Canopy"))
                {
                    const auto Root=Object.position+ocean::dir(Object.angle)*(.09*Object.scale);
                    Local.push_back({"Drapes",Root,Object.base+8.78*Object.scale,Object.angle,Object.scale});
                }
                Local.push_back(Object);
                Local.back().name=Name;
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
    if(PilotStage>=2 && Look && (LastTime!=State.time || LastRevision!=State.revision || LookSerial!=Look->Serial))
    {
        for(auto* M:{PilotLeaf.Get(),PilotBlade.Get(),PilotLitter.Get(),PilotPlant.Get(),PilotGround.Get()})
        {
            if(!M) continue;
            M->SetScalarParameterValue(TEXT("OceanTime"),float(State.time));
            M->SetScalarParameterValue(TEXT("Gale"),float(Weather.force));
            M->SetScalarParameterValue(TEXT("WindX"),float(Weather.wind.x));
            M->SetScalarParameterValue(TEXT("WindY"),float(Weather.wind.y));
            M->SetScalarParameterValue(TEXT("Moisture"),float(Weather.wet));
            M->SetScalarParameterValue(TEXT("Rainfall"),float(Weather.rain));
            M->SetScalarParameterValue(TEXT("Cloudiness"),float(Weather.cloud));
            M->SetScalarParameterValue(TEXT("BreezeScale"),Look->Breeze);
            M->SetScalarParameterValue(TEXT("LeafLight"),Look->Foliage);
            M->SetScalarParameterValue(TEXT("ReliefScale"),Look->Relief);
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
    for(auto* SurfaceMat:{BeachMaterial.Get(),PlantMaterial.Get(),LeafMaterial.Get(),HandSkinMaterial.Get()})
        if(SurfaceMat) SurfaceMat->SetScalarParameterValue(TEXT("Moisture"),float(Weather.wet));
    for(auto* Liquid:{StreamMaterial.Get(),WaterMaterial.Get()})
        if(Liquid) Liquid->SetScalarParameterValue(TEXT("Rainfall"),float(Weather.rain));
    const auto Solar=ocean::sunlight(State.hour(),Weather);
    const double Altitude=Solar.height;
    // Retain luminous detail in palms & undergrowth at dawn/sunset and under rain clouds.
    const double Twilight=Solar.daylight*(1.-ocean::weatherRamp(.071,.38,Altitude));
    const double Fill=1.55+.68*Weather.cloud*Weather.cloud*Solar.daylight+1.35*Twilight;
    const double PlotWeight=creek::ease(0.,1.8,std::min(6.-std::abs(State.pos.x+60.),6.-std::abs(State.pos.y+91.)));
    AmbientLight->SetIntensity(float(Fill)*Look->Skylight*(PilotStage>=4?float(1.+(PilotSky-1.)*PlotWeight):1.f));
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
        S.WhiteTemp=FMath::Lerp(6450.f+220.f*Warmth,5500.f,Night);
        S.AutoExposureBias=FMath::Lerp(.24f+.16f*LowSun,.40f,Night);
        S.BloomIntensity=FMath::Lerp(.26f+.12f*LowSun,.22f,Night);
        S.ColorSaturation=FVector4(1.06+.03*LowSun-.12*Night,1.06+.02*LowSun-.08*Night,1.05-.02*LowSun+.06*Night,1.);
        S.ColorContrast=FVector4(1.03-.02*LowSun,1.03-.02*LowSun,1.03-.02*LowSun,1.);
        // Lift shadows gently at dawn & night so palms and deep bamboo foliage never crush to black.
        const double ShadowLift=1.+.055*LowSun+.035*Night;
        S.ColorGamma=FVector4(ShadowLift,ShadowLift,ShadowLift+.012*Night,1.);
        S.ColorGainShadows=FVector4(1.-.01*LowSun,1.+.02*LowSun,1.+.06*LowSun+.08*Night,1.);
    }
    // The atmosphere and the directional shadow caster use the same incident ray.
    Sun->SetWorldRotation(FVector(-Solar.horizontal.x,-Solar.horizontal.y,-Altitude).Rotation());
    Sun->SetIntensity(float(11.12*Solar.beam*Look->Sunlight));
    Moon->SetIntensity(float(.45*(1.-Solar.daylight)*(1.-.71*Weather.cloud)));
    Sun->SetLightColor(FMath::Lerp(FLinearColor(1,.41f,.16f),FLinearColor(1,.976f,.91f),
                                   float(FMath::Clamp(Altitude*1.29,0.,1.))));
    const double Highland=std::clamp((ocean::terrain(State.pos)-2.)/14.,0.,1.);
    const double Mist=std::exp(-Altitude*Altitude*8.);
    const double Valley=std::exp(-.15*std::max(0.,creek::bank(State.pos)));
    // Trap mist in the humid saddle without whitening the beach.
    const double PassFog=creek::ease(302.,339.,-State.pos.x)*(1.-creek::ease(437.,489.,-State.pos.x))*
                         (1.-creek::ease(14.,68.,std::abs(State.pos.y-ocean::passEast(State.pos.x))));
    const double Density=.010+PassFog*(.021+.029*Weather.wet)+.016*Highland+(.006+.024*Highland)*Mist+.012*Valley+.052*Spray+.044*Weather.rain;
    Sun->SetVolumetricScatteringIntensity(float(Look->Shafts*(1.66+3.19*Valley+1.62*Highland+.51*Mist+1.12*PassFog)*(1.-.7*Weather.rain)));
    Fog->SetFogDensity(State.diving()?.55f:float(Density*Look->Mist));
    if(WasDiving!=State.diving())
    {
        WasDiving=State.diving();
        if(WaterMaterial) WaterMaterial->SetScalarParameterValue(TEXT("Underwater"),WasDiving?1.f:0.f);
        Fog->SetFogInscatteringColor(WasDiving?FLinearColor(.008f,.22f,.26f):FLinearColor(.45f,.65f,.81f));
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
