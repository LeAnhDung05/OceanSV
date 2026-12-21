#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "OceanHUD.generated.h"

class UTexture2D;
class AOceanPawn;

UCLASS()
class AOceanHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
private:
    UPROPERTY() TObjectPtr<UTexture2D> WorldChart;
    UPROPERTY() TObjectPtr<UTexture2D> Camp;
    UPROPERTY() TObjectPtr<UTexture2D> Storm;

    UPROPERTY() TObjectPtr<UTexture2D> ArtSheet;
    void Art(int32 Icon,float X,float Y,float W,float H,FLinearColor Color=FLinearColor::White);
    void Dial(float X,float Y,float Radius,float Width,float Percent,FLinearColor Color,float Start=-90,float Range=360);
    void GlassPanel(float X,float Y,float W,float H,float Alpha=.76f,bool GoldTop=true);
    void Vitals(const AOceanPawn& P,float X,float Y);
    void Header(const AOceanPawn& P);
    void Hub(const AOceanPawn& P);
    void BuildWheel(const AOceanPawn& P);
    void Key(const FString& Name,float X,float Y,float Width,float Alpha=1.f);
    float ScaleUI=1,OriginX=0,OriginY=0;
    void Rect(float X,float Y,float W,float H,FLinearColor Tint);
    void Stroke(float X,float Y,float X2,float Y2,float Width,FLinearColor Tint);
    void Label(const FString& Text,float X,float Y,float Size,FLinearColor Tint,bool Center=false,float MaxWidth=1400);
    void Picture(UTexture2D* Image);
    void Front(const AOceanPawn& P);
    void InGame(const AOceanPawn& P);
    void Backpack(const AOceanPawn& P);
    void Chart(const AOceanPawn& P);
    void Help();
};
