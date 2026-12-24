#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/SaveGame.h"
#include "../Visuals/FirstPerson.h"
#include "../OceanLook.h"
#include "../UI/OceanHubAdapter.h"
#include "OceanPawn.generated.h"

class AOceanWorld;
class UCameraComponent;
class UProceduralMeshComponent;

UCLASS()
class AOceanGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AOceanGameMode();
    virtual void RestartPlayer(AController* NewPlayer) override;
};

UCLASS()
class UOceanRecord : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) TArray<uint8> Bytes;
    UPROPERTY(SaveGame) int32 HubMetaVersion = 0;
    UPROPERTY(SaveGame) FString PinnedWaypointId;
    UPROPERTY(SaveGame) int32 SavedQualityPreset = 2;
    UPROPERTY(SaveGame) bool bSavedThirdPerson = false;
    UPROPERTY(SaveGame) bool bSavedWearHat = true;
    UPROPERTY(SaveGame) bool bSavedShowStats = false;
    UPROPERTY(SaveGame) uint8 SavedFraming = 0;
};

enum class EOceanScreen : uint8 { Title, Game, Bag, Map, Help, Pause, Death, Hub, Build };

UCLASS()
class AOceanPawn : public APawn
{
    GENERATED_BODY()
public:
    AOceanPawn();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    const ocean::Game& State() const { return Session; }
    ocean::Game& MutableState() { return Session; }
    FOceanHubAdapter& HubAdapter() { return Hub; }
    const FOceanHubAdapter& HubAdapter() const { return Hub; }
    EOceanScreen Screen() const { return Page; }
    int32 HighlightedMark() const { return Destination; }
    int32 PinnedMark() const { return Waypoint; }
    const FString& SelectedWaypointId() const { return SelectedWaypointIdStr; }
    const FString& PinnedWaypointId() const { return PinnedWaypointIdStr; }
    int32 SelectedRecipe() const { return Recipe; }
    ocean::Item SelectedBagItem() const { return BagItemSelection; }
    uint64 ActivePlacementRequest() const { return ActivePlacementRequestId; }
    bool CleanView() const { return Framing!=0; }
    bool CanContinue() const { return HasSave; }
    bool FreeLookActive() const { return Orbiting; }
    double CameraHeading() const { return CurrentHeading; }
    bool ShowStats() const { return Stats; }
    float FrameRate() const { return FPS; }
    int32 QualityLevel() const { return QualityPreset; }
    float AreaBannerAlpha() const { return AreaToast; }
    float HotbarLabelAlpha() const { return HotbarToast; }
    bool IsThirdPerson() const { return ThirdPerson; }
    bool IsWearingHat() const { return WearHat; }
    uint8 FramingMode() const { return Framing; }
    int32 FrontFocus() const { return FrontIndex; }
    const FString& DeathCause() const { return LastDeathCause; }

    int32 WaypointCount() const;
    ocean::V WaypointLocation(int32 Index) const;
    FString WaypointName(int32 Index) const;
    int32 BuiltCount(ocean::Item Kind) const;

    void OpenScreen(EOceanScreen Next);
    void CloseMenu();
    void SetQualityLevel(int32 Level);
    void CycleQualityLevel();
    void ToggleThirdPerson();
    void SetThirdPerson(bool bEnable);
    void ToggleHat();
    void SetWearingHat(bool bEnable);
    void ToggleStats();
    void SetShowStats(bool bEnable);
    void CycleFraming();
    void SetFraming(uint8 Mode);
    void SelectDestination(int32 Index, bool bPinAndClose = false);
    void PinDestination(int32 Index, bool bCloseMenu = false);
    void ClearPinnedMark();
    void SetSelectedWaypointInternal(const FString& Id, int32 Index);
    void SetPinnedWaypointInternal(const FString& Id, int32 Index);
    void SelectRecipe(int32 ItemIndex, bool bCraftNow = false);
    void SelectBagItem(ocean::Item Item);
    void UseBagItem(ocean::Item Item);
    void QuickUseSlot(int32 SlotIdx);
    uint64 AllocatePlacementRequest();
    bool ValidatePlacementRequest(uint64 RequestId) const;
    void MarkPlacementConfirmed(uint64 RequestId);
    void ClearPlacementRequest();
    bool SaveToSlot(const FString& SlotName);
    bool LoadFromSlot(const FString& SlotName, FString* OutError = nullptr);
    void StartNewGame();
    void RespawnRun();
    void QuitRun(bool bSaveFirst);
    void SetFrontFocus(int32 Index) { FrontIndex = Index; }
    void SetPersistDeviceSettings(bool bEnable) { bPersistDeviceSettings = bEnable; }

    UFUNCTION(BlueprintCallable, Category="Ocean")
    bool SaveRun();

    UFUNCTION(BlueprintCallable, Category="Ocean")
    bool LoadRun();

    UFUNCTION(BlueprintPure, Category="Ocean")
    float HealthPercent() const { return float(Session.health); }

    UFUNCTION(BlueprintPure, Category="Ocean")
    int32 IslandMask() const { return Session.visited; }

private:
    UPROPERTY() TObjectPtr<UCameraComponent> View;
    UPROPERTY() TObjectPtr<AOceanWorld> Islands;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Hand;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> LeftHand;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> BodyParts;
    island::Outfit PreviousPose{};
    island::Gait Stride;
    island::FirstPerson FirstView;
    bool ThirdPerson=false;
    bool WearHat=true;
    bool Orbiting=false;
    double CurrentHeading=0;
    double OrbitYaw=0, OrbitPitch=0, CameraRange=3.55;
    void PoseBody(bool Visible,ocean::Item Item);
    UPROPERTY() TObjectPtr<UOceanLook> Look;
    uint32 GripSerial=0;
    bool ReadyHands=false;
    uint8 Framing=0;
    ocean::Game Session;
    ocean::Item LastHeld=ocean::Count;
    EOceanScreen Page=EOceanScreen::Title;
    EOceanScreen InputModePage=EOceanScreen::Game;
    bool bInputModeInit=false;
    int32 FrontIndex=0;
    FString LastDeathCause;
    int32 Recipe=ocean::Fire;
    ocean::Item BagItemSelection=ocean::Spear;
    int32 Destination=0,Waypoint=-1;
    FString SelectedWaypointIdStr=TEXT("landmark:thac_may");
    FString PinnedWaypointIdStr;
    uint32 LastWaypointRevision=0;
    uint64 PlacementRequestSerial=0;
    uint64 ActivePlacementRequestId=0;
    uint64 LastConfirmedPlacementRequestId=0;
    FOceanHubAdapter Hub;
    bool bPersistDeviceSettings=true;
    bool HasSave=false;
    void TitleView();
    void SyncInputMode(APlayerController* PC);
    void CycleHotbarSlot(int32 Delta);
    bool Stats=false;
    float FPS=60;
    int32 QualityPreset=2;
    int32 LastAreaIndex=-2;
    ocean::Item LastToastHeld=ocean::Count;
    float AreaToast=3.5f;
    float HotbarToast=0.f;
#if WITH_EDITOR
    ELookScene ActiveScene=ELookScene::Off;
    bool PreviewLook(float DeltaSeconds);
    TArray<FString> StillList;
    int32 StillIndex=0, StillFrame=0;
    FString StillFolder;
    void CaptureStill(float Dt);
#endif
    void ReadControls(APlayerController* PC,float Dt);
    void Present(float Dt);
};
