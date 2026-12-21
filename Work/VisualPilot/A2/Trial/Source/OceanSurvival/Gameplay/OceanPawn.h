#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/SaveGame.h"
#include "../Visuals/FirstPerson.h"
#include "../OceanLook.h"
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
    EOceanScreen Screen() const { return Page; }
    int32 HighlightedMark() const { return Destination; }
    int32 PinnedMark() const { return Waypoint; }
    int32 SelectedRecipe() const { return Recipe; }
    bool CleanView() const { return Framing!=0; }
    bool CanContinue() const { return HasSave; }
    bool FreeLookActive() const { return Orbiting; }
    double CameraHeading() const { return CurrentHeading; }
    bool ShowStats() const { return Stats; }
    float FrameRate() const { return FPS; }
    int32 QualityLevel() const { return QualityPreset; }
    float AreaBannerAlpha() const { return AreaToast; }
    float HotbarLabelAlpha() const { return HotbarToast; }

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
    int32 Recipe=ocean::Axe;
    int32 Destination=0,Waypoint=-1;
    bool HasSave=false;
    void TitleView();
    bool Stats=false;
    float FPS=60;
    int32 QualityPreset=1;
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
#if !UE_BUILD_SHIPPING
    TSharedPtr<struct FA0Run> Pilot;
    bool StartPilot();
    void PilotTick(float Dt);
    void PilotPose(double X,double Y,double Height,double Heading,double Pitch,double Clock,float Dt);
#if WITH_EDITOR
    void ProbeFrame(float Dt);
#endif
#endif
    void ReadControls(APlayerController* PC,float Dt);
    void Present(float Dt);
};
