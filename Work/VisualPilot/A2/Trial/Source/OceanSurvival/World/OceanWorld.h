#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "../Visuals/IslandArt.h"
#include "../Visuals/Soundscape.h"
#include "../Visuals/Flow.h"
#include "../Visuals/ForestFloor.h"
#include "Scenery.h"
#include "../Visuals/PilotPlot.h"
#include "OceanWorld.generated.h"

class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UPointLightComponent;
class UPostProcessComponent;
class URuntimeVirtualTexture;
class URuntimeVirtualTextureComponent;
class USkyAtmosphereComponent;
class UVolumetricCloudComponent;
class UMaterialParameterCollection;
class USoundWaveProcedural;
class UAudioComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UCLASS()
class AOceanWorld : public AActor
{
    GENERATED_BODY()
public:
    AOceanWorld();
#if WITH_EDITOR
    double SeaMilliseconds=0.;
#endif
    virtual void BeginPlay() override;
    void Present(const ocean::Game& State, float DeltaTime);
    void ApplyQualityPreset(int32 Preset);
    UMaterialInterface* Surface() const;
    UMaterialInterface* SkinSurface() const;
    const island::Library& Library() const { return Models; }

private:
    // Only this working copy defaults to the integrated plot. -A2Stage=0 replays the control.
    int32 PilotStage=4;
    bool PilotClay=false, PilotLeafClay=false;
    float PilotSky=1.55f;
    pilot::Plot Plot;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotPlant;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotLeaf;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotBlade;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotLitter;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotGround;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PilotGrey;
    UPROPERTY() TObjectPtr<UMaterialInterface> GroundMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PlantMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LeafMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HandSkinMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WaterMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> StreamMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BeachMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CloudsMaterial;
    UPROPERTY() TObjectPtr<UMaterialParameterCollection> WindCollection;
    UPROPERTY() TObjectPtr<UMaterialParameterCollection> PlayerCollection;
    UPROPERTY() TObjectPtr<URuntimeVirtualTexture> RvtColorAsset;
    UPROPERTY() TObjectPtr<URuntimeVirtualTexture> RvtHeightAsset;
    struct FGroveBatch
    {
        TWeakObjectPtr<UInstancedStaticMeshComponent> Component;
        TArray<FTransform> Active,Next;
    };
    using FGroveGroup=std::map<std::string,FGroveBatch>;
    struct FSector
    {
        std::vector<size_t> Tiles;
        FGroveGroup Group;
    };
    UPROPERTY() TMap<FName,TObjectPtr<UStaticMesh>> GroveModels;
    std::map<std::pair<int,int>,FSector> Sectors;
    FGroveGroup Understory;
    std::array<std::vector<island::Instance>,island::patchSide*island::patchSide> FloorStems;
    void SubmitGrove(FGroveGroup& Group,const std::vector<island::Instance>& Stems);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Rain;
    std::array<island::PatchId,island::patchSide*island::patchSide> FloorIds{};
    island::Library Models;
    void RefreshFloor(const ocean::Game& State,bool Rebuilt);
    void ShowRain(const ocean::Game& State,const ocean::Climate& Sky);
    creek::Tracks Footprints;
    std::vector<island::Tile> Tiles;
    ocean::V LastFocus;
    std::vector<ocean::Structure> LastBuildings;
    double LoadedTime=-1;
    void RefreshBiomes(const ocean::Game& State,bool Dirty);
    UPROPERTY() TObjectPtr<UMaterialInterface> GlowMaterial;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Water;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Wildlife;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Shelters;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Boats;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Flames;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Ghost;
    UPROPERTY() TObjectPtr<class UOceanLook> Look;
    UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Atmosphere;
    UPROPERTY() TObjectPtr<UVolumetricCloudComponent> VolumetricClouds;
    UPROPERTY() TObjectPtr<UPostProcessComponent> PostProcess;
    UPROPERTY() TObjectPtr<URuntimeVirtualTextureComponent> RvtColorVolume;
    UPROPERTY() TObjectPtr<URuntimeVirtualTextureComponent> RvtHeightVolume;
    UPROPERTY() TObjectPtr<class USkyLightComponent> AmbientLight;
    uint32 LookSerial=0;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Moon;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
    UPROPERTY() TObjectPtr<UPointLightComponent> FireLight;
    UPROPERTY() TObjectPtr<UAudioComponent> Ambient;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Surf;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Resources;
    TArray<uint32> ActiveMasks;
    uint32 LastRevision=MAX_uint32;
    scenery::SeaMesh Ocean;
    double LastTime=-1, Wetness=0;
    float UntilUpdate=0;
    bool WasDiving=false;
    bool HadGhost=false;
    island::Soundscape EnvironmentAudio;
    UProceduralMeshComponent* Layer(UMaterialInterface* Material, bool Shadows);
    void RefreshResources(const ocean::Game& State);
    void Sound(const ocean::Game& State);
};
