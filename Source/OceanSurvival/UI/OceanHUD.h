#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "OceanHubAdapter.h"
#include "OceanHUD.generated.h"

class UTexture2D;
class UFont;
class AOceanPawn;
class APlayerController;

UCLASS()
class AOceanHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void DrawHUD() override;

    // Dispatches a left mouse click against the exact hitboxes drawn on the last frame.
    bool HandleClick(AOceanPawn& P, APlayerController* PC);

private:
    enum class EHitKind : uint8
    {
        None,
        Tab,
        OpenBagWithItem,
        OpenChartWithWaypoint,
        CloseMenu,
        CycleQuality,
        SetQuality,
        ToggleThirdPerson,
        SetThirdPerson,
        ToggleHat,
        SetHat,
        ToggleStats,
        SetStats,
        CycleFraming,
        SetFraming,
        SaveRun,
        LoadRun,
        StartNewGame,
        RespawnRun,
        QuitNoSave,
        QuitWithSave,
        SelectWaypoint,
        PinWaypoint,
        ClearWaypoint,
        SelectRecipe,
        CraftRecipe,
        SelectBagItem,
        UseBagItem,
        ScrollWaypoints
    };

    struct FHitBox
    {
        float X=0, Y=0, W=0, H=0;
        EHitKind Kind=EHitKind::None;
        int32 Payload=0;
    };

    UPROPERTY() TObjectPtr<UTexture2D> WorldChart;
    UPROPERTY() TObjectPtr<UTexture2D> Camp;
    UPROPERTY() TObjectPtr<UTexture2D> Storm;
    UPROPERTY() TObjectPtr<UTexture2D> ArtSheet;
    UPROPERTY() TObjectPtr<UTexture2D> HubItems;
    UPROPERTY() TObjectPtr<UTexture2D> HubIcons;
    UPROPERTY() TObjectPtr<UFont> SerifFont;
    UPROPERTY() TObjectPtr<UFont> SansFont;

    TArray<FHitBox> HitBoxes;
    float ScaleUI=1.f, OriginX=0.f, OriginY=0.f;
    float CursorX=-10000.f, CursorY=-10000.f;
    bool bPointerActive=false;
    int32 WaypointScroll=0;
    uint64 HubSubscriptionId=0;
    TWeakObjectPtr<AOceanPawn> SubscribedPawn;

    bool IsHovered(float X,float Y,float W,float H) const;
    void AddHit(float X,float Y,float W,float H,EHitKind Kind,int32 Payload=0);

    void Art(int32 Icon,float X,float Y,float W,float H,FLinearColor Color=FLinearColor::White);
    void HubIcon(int32 Icon,float X,float Y,float W,float H,FLinearColor Color=FLinearColor::White);
    void HubItemArt(ocean::Item Item,float X,float Y,float W,float H,FLinearColor Color=FLinearColor::White);
    void Dial(float X,float Y,float Radius,float Width,float Percent,FLinearColor Color,float Start=-90,float Range=360);
    void GlassPanel(float X,float Y,float W,float H,float Alpha=.88f,bool GoldTop=false);
    void Rounded(float X,float Y,float W,float H,float Radius,FLinearColor Fill,FLinearColor Edge=FLinearColor::Transparent);
    void Pill(float X,float Y,float W,float H,FLinearColor Fill,FLinearColor Border);
    bool ActionButton(float X,float Y,float W,float H,const FString& Text,const FString& KeyHint,
                      EHitKind Kind,int32 Payload,bool Primary=false,bool Active=false,bool Disabled=false,int32 Icon=-1);
    void Key(const FString& Name,float X,float Y,float Width,float Alpha=1.f,bool DarkOnGold=false);
    void Rect(float X,float Y,float W,float H,FLinearColor Tint);
    void Stroke(float X,float Y,float X2,float Y2,float Width,FLinearColor Tint);
    void Label(const FString& Text,float X,float Y,float Size,FLinearColor Tint,bool Center=false,float MaxWidth=1400,bool Strong=false,bool Serif=false);
    void LabelRight(const FString& Text,float RightX,float Y,float Size,FLinearColor Tint,float MaxWidth=600,bool Strong=false);
    float MeasureText(const FString& Text,float Size,bool Strong=false,bool Serif=false) const;
    void DrawCostLine(const ocean::Game& G,ocean::Item RecipeItem,float X,float Y,float Size,bool Center=false);
    void Picture(UTexture2D* Image);

    void VitalsInGame(const AOceanPawn& P,float X,float Y);
    void Header(const AOceanPawn& P,const FOceanHubSnapshot& Snap);
    void MenuFooter(const AOceanPawn& P,const FOceanHubSnapshot& Snap,bool ShowHints);
    void DrawIslandMap(const AOceanPawn& P,const FOceanHubSnapshot& Snap,bool Mini,float X,float Y,float W,float H);

    void Front(const AOceanPawn& P);
    void InGame(const AOceanPawn& P);
    void Hub(const AOceanPawn& P,const FOceanHubSnapshot& Snap);
    void Backpack(const AOceanPawn& P,const FOceanHubSnapshot& Snap);
    void BuildScreen(const AOceanPawn& P,const FOceanHubSnapshot& Snap);
    void Chart(const AOceanPawn& P,const FOceanHubSnapshot& Snap);
    void Help(const AOceanPawn& P,const FOceanHubSnapshot& Snap);
};
