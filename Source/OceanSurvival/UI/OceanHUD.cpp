#include "OceanHUD.h"
#include "../Core/Stream.h"
#include "../Core/Weather.h"
#include "../Gameplay/OceanPawn.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "GameFramework/PlayerController.h"
#include "GlobalRenderResources.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

namespace
{
// Approved Ocean Survival Hub palette (exact sRGB -> Linear conversion for UE5 Canvas):
// #FFF9ED text, #FFD594 sand gold, #90E4C8 seafoam mint, #0B201F (88%) dark emerald glass.
FLinearColor Hex(uint8 R,uint8 G,uint8 B,uint8 A=255)
{
    return FLinearColor::FromSRGBColor(FColor(R,G,B,A));
}

const FLinearColor Cream       = Hex(0xFF,0xF9,0xED); // #FFF9ED primary text
const FLinearColor MutedText   = Hex(0xCE,0xDA,0xD5); // #CEDAD5 secondary text
const FLinearColor NavIdle     = Hex(0xE1,0xE6,0xE1); // #E1E6E1 nav button text
const FLinearColor Gold        = Hex(0xFF,0xD5,0x94); // #FFD594 sand-gold accent
const FLinearColor GoldHover   = Hex(0xFF,0xE6,0xC0); // #FFE6C0 primary hover
const FLinearColor GoldInk     = Hex(0x14,0x24,0x20); // #142420 text on gold button
const FLinearColor Mint        = Hex(0x90,0xE4,0xC8); // #90E4C8 ready / pinned / stable
const FLinearColor CoralRed    = Hex(0xFA,0x80,0x72); // salmon missing cost / warning
const FLinearColor DangerRed   = Hex(0xFF,0x5A,0x4E); // critical vital alert
const FLinearColor Flame       = Hex(0xFF,0x7E,0x42); // campfire map dot

const FLinearColor GlassBg     = Hex(0x0B,0x20,0x1F,0xE0); // #0B201F at 88%
const FLinearColor SlotBg      = Hex(0x09,0x1E,0x1E,0xC4); // #091E1E at 77%
const FLinearColor TileActive  = Hex(0x41,0x3C,0x2E,0xD8); // #413C2E warm sand hover/select
const FLinearColor GoldTint    = Hex(0xFF,0xDB,0x94,0x22); // #FFDB9420 subtle highlight
const FLinearColor GoldTabGlow = Hex(0xFF,0xCB,0x78,0x24); // #FFCB7821 active tab glow
const FLinearColor LineStroke  = Hex(0xFF,0xFF,0xFF,0x30); // #FFFFFF30 border & divider
const FLinearColor KeyFill     = Hex(0xFF,0xFF,0xFF,0x12); // #FFFFFF0C keycap background
const FLinearColor ToastBg     = Hex(0x0D,0x24,0x23,0xF2); // #0D2423 toast pill
const FLinearColor ScrimDark   = Hex(0x03,0x16,0x15,0xFF); // #031615 gradient backdrop
const FLinearColor QuestBg     = Hex(0x07,0x1C,0x1A,0xB8); // #071C1AB0 quest accent band

// Vital colors matching source/hub.js
const FLinearColor VitalHealth  = Hex(0xFF,0x94,0x85); // #FF9485
const FLinearColor VitalWater   = Hex(0x83,0xD9,0xFF); // #83D9FF
const FLinearColor VitalFood    = Hex(0xFF,0xD2,0x8A); // #FFD28A
const FLinearColor VitalStamina = Hex(0x81,0xE1,0xBD); // #81E1BD
const FLinearColor VitalOxygen  = Hex(0xA6,0xF0,0xFF); // #A6F0FF

// HubIcons.png (4x5 atlas from data/icons/*.svg + companion icons)
namespace HIcon
{
    constexpr int32 Logo       = 0;
    constexpr int32 Overview   = 1;
    constexpr int32 Bag        = 2;
    constexpr int32 Build      = 3;
    constexpr int32 Chart      = 4;
    constexpr int32 Guide      = 5;
    constexpr int32 Location   = 6;
    constexpr int32 Sun        = 7;
    constexpr int32 Wind       = 8;
    constexpr int32 Health     = 9;
    constexpr int32 Water      = 10;
    constexpr int32 Food       = 11;
    constexpr int32 Stamina    = 12;
    constexpr int32 Cloud      = 13;
    constexpr int32 Rain       = 14;
    constexpr int32 Moon       = 15;
    constexpr int32 Oxygen     = 16;
    constexpr int32 Diamond    = 17;
    constexpr int32 Check      = 18;
    constexpr int32 ArrowRight = 19;
}

FLinearColor Opacity(FLinearColor Color,float Alpha)
{
    Color.A=Alpha;
    return Color;
}

FLinearColor ScaleAlpha(FLinearColor Color,float Factor)
{
    Color.A=FMath::Clamp(Color.A*Factor,0.f,1.f);
    return Color;
}

FString Utf(const std::string& Value) { return FString(UTF8_TO_TCHAR(Value.c_str())); }

FString UpperLabel(const FString& Source)
{
    return FText::AsCultureInvariant(Source).ToUpper().ToString();
}

// Derive the navigational chart directly from ocean::terrain(P) with tropical reef/emerald relief
// matching originals/map.png while keeping 1:1 world coordinate accuracy for islands and buildings.
UTexture2D* TerrainChart()
{
    constexpr int32 Size=1024;
    TArray<FColor> Pixels;
    Pixels.SetNumUninitialized(Size*Size);
    const FLinearColor DeepOcean   = Hex(0x05,0x21,0x33);
    const FLinearColor MidOcean    = Hex(0x0B,0x49,0x5C);
    const FLinearColor ReefLagoon  = Hex(0x28,0xCA,0xC6);
    const FLinearColor ShallowSand = Hex(0x88,0xE8,0xD2);
    const FLinearColor BeachSand   = Hex(0xEC,0xD9,0xA8);
    const FLinearColor LowJungle   = Hex(0x22,0x64,0x29);
    const FLinearColor LushCanopy  = Hex(0x3D,0x85,0x34);
    const FLinearColor RidgeRock   = Hex(0x63,0x74,0x55);
    const FLinearColor StreamCol   = Hex(0x2A,0xB8,0xBE);

    for(int32 Row=0;Row<Size;++Row)
        for(int32 Col=0;Col<Size;++Col)
        {
            const ocean::V P{1000.-(Row+.5)*2000./Size,(Col+.5)*2000./Size-1000.};
            const double Z=ocean::terrain(P);
            auto Blend=[](FLinearColor A,FLinearColor B,double T)
            {
                return FMath::Lerp(A,B,float(std::clamp(T,0.,1.)));
            };
            FLinearColor C=Blend(DeepOcean,MidOcean,1.+Z/18.);
            C=Blend(C,ReefLagoon,(Z+5.2)/3.8);
            C=Blend(C,ShallowSand,(Z+1.6)/1.65);
            if(Z>0.)
            {
                C=Blend(BeachSand,LowJungle,(Z-.85)/2.6);
                C=Blend(C,LushCanopy,(Z-3.5)/16.);
                C=Blend(C,RidgeRock,(Z-26.)/56.);
                const double Sunward=ocean::terrain(P+ocean::V{1.2,-1.2})-Z;
                C*=float(.95-.48*std::tanh(Sunward*.58));
                if(creek::bank(P)<.03) C=StreamCol;
            }
            const double Level=Z>0?Z/9.:Z/2.2;
            const double Band=std::abs(Level-std::round(Level));
            if(Z>4.) C*=float(1.-.18*(1.-creek::ease(.01,.10,Band)));
            if(Z<-.8 && Z>-14.) C*=float(1.+.14*(1.-creek::ease(.01,.11,Band)));
            C.A=1.f;
            Pixels[Row*Size+Col]=C.ToFColor(true);
        }
    UTexture2D* Result=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8,NAME_None,
        TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)));
    if(Result) Result->UpdateResource();
    return Result;
}

FString TimeLabel(const ocean::Game& G)
{
    const int Minutes=int(G.hour()*60);
    return FString::Printf(TEXT("NGÀY %02d   ·   %02d:%02d"),G.day(),Minutes/60,Minutes%60);
}

int LegacyItemIcon(ocean::Item Item)
{
    return Item==ocean::Cleaver ? 39 : int(Item);
}

FString ShortToolHint(ocean::Item Item)
{
    switch(Item)
    {
        case ocean::Axe: return TEXT("Chuột trái / E chặt dừa");
        case ocean::Spear: return TEXT("Chuột trái / E săn cá, cua");
        case ocean::Hammer: return TEXT("Nhấn B mở Xây dựng");
        case ocean::Cleaver: return TEXT("Chặt dừa 2 nhát · Săn cá/cua");
        case ocean::Coconut: return TEXT("Chuột trái uống (+34 Nước)");
        case ocean::Cooked: return TEXT("Chuột trái ăn (+43 Thức ăn)");
        default: return TEXT("");
    }
}

int SlotNumberFor(ocean::Item Item)
{
    for(int I=0;I<6;++I) if(ocean::slots[I]==Item) return I+1;
    return 0;
}

UFont* BuildRuntimeFont(UObject* Outer,const FString& RegularPath,const FString& BoldPath)
{
    if(!FPaths::FileExists(RegularPath)) return nullptr;
    UFont* FontObj=NewObject<UFont>(Outer);
    FontObj->FontCacheType=EFontCacheType::Runtime;
    FontObj->RuntimeFontSource=ERuntimeFontSource::Asset;
    FCompositeFont& Comp=FontObj->GetMutableInternalCompositeFont();
    Comp.DefaultTypeface.AppendFont(TEXT("Regular"),RegularPath,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
    const FString EffectiveBold=FPaths::FileExists(BoldPath)?BoldPath:RegularPath;
    Comp.DefaultTypeface.AppendFont(TEXT("Bold"),EffectiveBold,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
    const FString Roboto=FPaths::EngineContentDir()/TEXT("Slate/Fonts/Roboto-Regular.ttf");
    if(FPaths::FileExists(Roboto))
    {
        Comp.FallbackTypeface.Typeface.AppendFont(TEXT("Regular"),Roboto,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
    }
    return FontObj;
}
}

void AOceanHUD::BeginPlay()
{
    Super::BeginPlay();
    const FString ArtDir=FPaths::ProjectContentDir()/TEXT("Art");
    WorldChart=TerrainChart();
    if(!WorldChart) WorldChart=FImageUtils::ImportFileAsTexture2D(ArtDir/TEXT("chart.png"));
    ArtSheet=FImageUtils::ImportFileAsTexture2D(ArtDir/TEXT("Interface12.png"));
    HubItems=FImageUtils::ImportFileAsTexture2D(ArtDir/TEXT("HubItems.png"));
    HubIcons=FImageUtils::ImportFileAsTexture2D(ArtDir/TEXT("HubIcons.png"));
    Camp=FImageUtils::ImportFileAsTexture2D(ArtDir/TEXT("camp.jpg"));
    Storm=FImageUtils::ImportFileAsTexture2D(ArtDir/TEXT("storm.jpg"));

    // Load Georgia (place titles) and Arial (UI body) with Vietnamese support and Roboto fallback.
    SerifFont=BuildRuntimeFont(this,TEXT("C:/Windows/Fonts/georgia.ttf"),TEXT("C:/Windows/Fonts/georgiab.ttf"));
    SansFont=BuildRuntimeFont(this,TEXT("C:/Windows/Fonts/arial.ttf"),TEXT("C:/Windows/Fonts/arialbd.ttf"));

    if(auto* PC=GetOwningPlayerController())
    {
        if(auto* Pawn=Cast<AOceanPawn>(PC->GetPawn()))
        {
            SubscribedPawn=Pawn;
            HubSubscriptionId=Pawn->HubAdapter().Subscribe([this](const FOceanHubSnapshot&){});
        }
    }
}

void AOceanHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if(HubSubscriptionId!=0 && SubscribedPawn.IsValid())
    {
        SubscribedPawn->HubAdapter().Unsubscribe(HubSubscriptionId);
    }
    HubSubscriptionId=0;
    SubscribedPawn.Reset();
    Super::EndPlay(Reason);
}

bool AOceanHUD::IsHovered(float X,float Y,float W,float H) const
{
    return bPointerActive && CursorX>=X && CursorX<=X+W && CursorY>=Y && CursorY<=Y+H;
}

void AOceanHUD::AddHit(float X,float Y,float W,float H,EHitKind Kind,int32 Payload)
{
    HitBoxes.Add({X,Y,W,H,Kind,Payload});
}

bool AOceanHUD::HandleClick(AOceanPawn& P, APlayerController* PC)
{
    if(!PC || ScaleUI<=0.f) return false;
    float MX=0.f, MY=0.f;
    if(!PC->GetMousePosition(MX,MY)) return false;
    const float VX=(MX-OriginX)/ScaleUI;
    const float VY=(MY-OriginY)/ScaleUI;
    CursorX=VX; CursorY=VY; bPointerActive=true;

    for(int32 I=HitBoxes.Num()-1;I>=0;--I)
    {
        const auto& B=HitBoxes[I];
        if(VX>=B.X && VX<=B.X+B.W && VY>=B.Y && VY<=B.Y+B.H)
        {
            switch(B.Kind)
            {
                case EHitKind::Tab: P.OpenScreen(EOceanScreen(B.Payload)); return true;
                case EHitKind::OpenBagWithItem:
                    P.SelectBagItem(ocean::Item(B.Payload));
                    P.OpenScreen(EOceanScreen::Bag);
                    return true;
                case EHitKind::OpenChartWithWaypoint:
                    P.SelectDestination(B.Payload,false);
                    P.OpenScreen(EOceanScreen::Map);
                    return true;
                case EHitKind::CloseMenu: P.CloseMenu(); return true;
                case EHitKind::CycleQuality: P.CycleQualityLevel(); return true;
                case EHitKind::SetQuality: P.SetQualityLevel(B.Payload); return true;
                case EHitKind::ToggleThirdPerson: P.ToggleThirdPerson(); return true;
                case EHitKind::SetThirdPerson: P.SetThirdPerson(B.Payload!=0); return true;
                case EHitKind::ToggleHat: P.ToggleHat(); return true;
                case EHitKind::SetHat: P.SetWearingHat(B.Payload!=0); return true;
                case EHitKind::ToggleStats: P.ToggleStats(); return true;
                case EHitKind::SetStats: P.SetShowStats(B.Payload!=0); return true;
                case EHitKind::CycleFraming: P.CycleFraming(); return true;
                case EHitKind::SetFraming: P.SetFraming(uint8(B.Payload)); return true;
                case EHitKind::SaveRun: P.SaveRun(); return true;
                case EHitKind::LoadRun: P.LoadRun(); return true;
                case EHitKind::StartNewGame: P.StartNewGame(); return true;
                case EHitKind::RespawnRun: P.RespawnRun(); return true;
                case EHitKind::QuitNoSave: P.QuitRun(false); return true;
                case EHitKind::QuitWithSave: P.QuitRun(true); return true;
                case EHitKind::SelectWaypoint: P.SelectDestination(B.Payload,false); return true;
                case EHitKind::PinWaypoint: P.PinDestination(B.Payload,false); return true;
                case EHitKind::ClearWaypoint: P.ClearPinnedMark(); return true;
                case EHitKind::SelectRecipe: P.SelectRecipe(B.Payload,false); return true;
                case EHitKind::CraftRecipe: P.SelectRecipe(B.Payload,true); return true;
                case EHitKind::SelectBagItem: P.SelectBagItem(ocean::Item(B.Payload)); return true;
                case EHitKind::UseBagItem: P.UseBagItem(ocean::Item(B.Payload)); return true;
                case EHitKind::ScrollWaypoints: WaypointScroll=FMath::Max(0,WaypointScroll+B.Payload); return true;
                default: break;
            }
        }
    }
    return false;
}

void AOceanHUD::Rect(float X,float Y,float W,float H,FLinearColor Tint)
{
    DrawRect(Tint,OriginX+X*ScaleUI,OriginY+Y*ScaleUI,W*ScaleUI,H*ScaleUI);
}

void AOceanHUD::Stroke(float X,float Y,float X2,float Y2,float Width,FLinearColor Tint)
{
    DrawLine(OriginX+X*ScaleUI,OriginY+Y*ScaleUI,OriginX+X2*ScaleUI,OriginY+Y2*ScaleUI,Tint,Width*ScaleUI);
}

float AOceanHUD::MeasureText(const FString& Text,float Size,bool Strong,bool Serif) const
{
    if(Text.IsEmpty() || !Canvas || !GEngine) return 0.f;
    struct FMeasureLine final : FCanvasTextItem
    {
        using FCanvasTextItem::FCanvasTextItem;
        using FCanvasTextItem::GetTextSize;
    };
    const float FontPt=FMath::Max(6.f,FMath::RoundToFloat(Size*ScaleUI*.65f));
    static const FName BoldName(TEXT("Bold")), RegName(TEXT("Regular"));
    const UFont* FontObj=(Serif && SerifFont) ? SerifFont.Get() : (SansFont ? SansFont.Get() : GEngine->GetLargeFont());
    const FName Weight=(Serif && SerifFont) ? (Strong?BoldName:RegName) : ((Size>=28.f || Strong)?BoldName:RegName);
    const FSlateFontInfo Face(FontObj,FontPt,Weight);
    FMeasureLine Line(FVector2D::ZeroVector,FText::AsCultureInvariant(Text),Face,FLinearColor::White);
    return float(Line.GetTextSize(1.f).X)/FMath::Max(.001f,ScaleUI);
}

void AOceanHUD::Label(const FString& Text,float X,float Y,float Size,FLinearColor Tint,bool Center,float MaxWidth,bool Strong,bool Serif)
{
    if(Text.IsEmpty() || !Canvas || !GEngine) return;
    struct FHUDLine final : FCanvasTextItem
    {
        using FCanvasTextItem::FCanvasTextItem;
        using FCanvasTextItem::GetTextSize;
    };
    const float Pixels=Size*ScaleUI;
    const float FontPt=FMath::Max(6.f,FMath::RoundToFloat(Pixels*.65f));
    static const FName BoldName(TEXT("Bold")), RegName(TEXT("Regular"));
    const UFont* FontObj=(Serif && SerifFont) ? SerifFont.Get() : (SansFont ? SansFont.Get() : GEngine->GetLargeFont());
    const FName Weight=(Serif && SerifFont) ? (Strong?BoldName:RegName) : ((Size>=28.f || Strong)?BoldName:RegName);
    const FSlateFontInfo Face(FontObj,FontPt,Weight);

    FHUDLine Line(FVector2D(FMath::RoundToFloat(OriginX+X*ScaleUI),FMath::RoundToFloat(OriginY+Y*ScaleUI)),
                  FText::AsCultureInvariant(Text),Face,Tint);
    const FVector2D Extent=Line.GetTextSize(1.f);
    const double Fit=FMath::Min(1.,MaxWidth*ScaleUI/FMath::Max(1.,Extent.X));
    Line.Scale=FVector2D(Fit,Fit);
    Line.bCentreX=Center;
    Line.bCentreY=true;
    if(Tint.GetLuminance()>.12f)
        Line.EnableShadow(FLinearColor(0,0,0,.48f*Tint.A),FVector2D(0,Size>=54.f?2.f:1.f));
    Canvas->DrawItem(Line);
}

void AOceanHUD::LabelRight(const FString& Text,float RightX,float Y,float Size,FLinearColor Tint,float MaxWidth,bool Strong)
{
    const float W=FMath::Min(MaxWidth,MeasureText(Text,Size,Strong,false));
    Label(Text,RightX-W,Y,Size,Tint,false,MaxWidth,Strong,false);
}

void AOceanHUD::Picture(UTexture2D* Image)
{
    const float W=Canvas->SizeX, H=Canvas->SizeY;
    DrawRect(Hex(0x06,0x16,0x16),0,0,W,H);
    if(Image)
    {
        const float Zoom=FMath::Max(W/Image->GetSizeX(),H/Image->GetSizeY());
        const FVector2D Size(Zoom*Image->GetSizeX(),Zoom*Image->GetSizeY());
        Canvas->K2_DrawTexture(Image,(FVector2D(W,H)-Size)*.5,Size,FVector2D(0,0),FVector2D(1,1),
                               FLinearColor::White,BLEND_Opaque,0,FVector2D(.5,.5));
    }
    DrawRect(Opacity(ScrimDark,.32f),0,0,W,H);
    if(ArtSheet)
    {
        const double D=.65/192.;
        Canvas->K2_DrawTexture(ArtSheet,FVector2D(0,0),FVector2D(W,H),
            FVector2D(((29%8)+D)/8.,((29/8)+D)/5.),FVector2D((1.-2*D)/8.,(1.-2*D)/5.),
            Opacity(ScrimDark,.78f),BLEND_Translucent,0,FVector2D(.5,.5));
    }
}

void AOceanHUD::Art(int32 Icon,float X,float Y,float W,float H,FLinearColor Color)
{
    if(!ArtSheet) return;
    const double D=.65/192.;
    Canvas->K2_DrawTexture(ArtSheet,FVector2D(OriginX+X*ScaleUI,OriginY+Y*ScaleUI),FVector2D(W*ScaleUI,H*ScaleUI),
        FVector2D(((Icon%8)+D)/8.,((Icon/8)+D)/5.),FVector2D((1.-2*D)/8.,(1.-2*D)/5.),
        Color,BLEND_Translucent,0,FVector2D(.5,.5));
}

void AOceanHUD::HubIcon(int32 Icon,float X,float Y,float W,float H,FLinearColor Color)
{
    if(!HubIcons || Icon<0 || Icon>=20) return;
    const int32 Col=Icon%4, Row=Icon/4;
    constexpr double Pad=0.5/128.;
    Canvas->K2_DrawTexture(HubIcons,FVector2D(OriginX+X*ScaleUI,OriginY+Y*ScaleUI),FVector2D(W*ScaleUI,H*ScaleUI),
        FVector2D((Col+Pad)/4.,(Row+Pad)/5.),FVector2D((1.-2.*Pad)/4.,(1.-2.*Pad)/5.),
        Color,BLEND_Translucent,0,FVector2D(.5,.5));
}

void AOceanHUD::HubItemArt(ocean::Item Item,float X,float Y,float W,float H,FLinearColor Color)
{
    int32 Col=0, Row=0;
    if(HubItems && FOceanHubAdapter::AtlasCellForItem(Item,Col,Row))
    {
        // Exact floating-point UV division by 4 (never rounded integer pixels!) as specified in HUONG_DAN.md.
        const double Inset=1.0/double(FMath::Max(1,HubItems->GetSizeX()));
        const double U=Col*0.25+Inset;
        const double V=Row*0.25+Inset;
        const double Span=0.25-2.0*Inset;
        Canvas->K2_DrawTexture(HubItems,FVector2D(OriginX+X*ScaleUI,OriginY+Y*ScaleUI),FVector2D(W*ScaleUI,H*ScaleUI),
            FVector2D(U,V),FVector2D(Span,Span),Color,BLEND_Translucent,0,FVector2D(.5,.5));
        return;
    }
    Art(LegacyItemIcon(Item),X,Y,W,H,Color);
}

void AOceanHUD::Dial(float X,float Y,float Radius,float Width,float Percent,FLinearColor Color,float Start,float Range)
{
    const double Arc=FMath::Clamp(Percent,0.f,100.f)*Range*.01;
    if(Arc<=0.) return;
    const int Count=FMath::CeilToInt(Arc/(Radius>100?2.:5.));
    FCanvasTriangleItem Ring(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
    Ring.BlendMode=SE_BLEND_Translucent;
    Ring.TriangleList.Reset(Count*6);
    const float Edge=FMath::Min(.6f/ScaleUI,Width*.49f);
    const float Radii[]={Radius+Edge,Radius-Edge,Radius-Width+Edge,Radius-Width-Edge};
    const auto Clear=Opacity(Color,0.f);
    const FLinearColor Tones[]={Clear,Color,Color,Clear};
    const FVector2D Center(OriginX+X*ScaleUI,OriginY+Y*ScaleUI);
    auto Direction=[](double Angle)
    {
        const double A=Angle*ocean::tau/360.;
        return FVector2D(std::cos(A),std::sin(A));
    };
    auto Prev=Direction(Start);
    for(int I=1;I<=Count;++I)
    {
        const auto Next=Direction(Start+Arc*I/Count);
        auto A=Center+Prev*(Radii[0]*ScaleUI), B=Center+Next*(Radii[0]*ScaleUI);
        for(int K=1;K<4;++K)
        {
            const auto C=Center+Prev*(Radii[K]*ScaleUI), D=Center+Next*(Radii[K]*ScaleUI);
            auto& First=Ring.TriangleList.AddDefaulted_GetRef();
            First.V0_Pos=A; First.V1_Pos=B; First.V2_Pos=C;
            First.V0_Color=First.V1_Color=Tones[K-1]; First.V2_Color=Tones[K];
            auto& Second=Ring.TriangleList.AddDefaulted_GetRef();
            Second.V0_Pos=C; Second.V1_Pos=B; Second.V2_Pos=D;
            Second.V0_Color=Second.V2_Color=Tones[K]; Second.V1_Color=Tones[K-1];
            A=C; B=D;
        }
        Prev=Next;
    }
    Canvas->DrawItem(Ring);
}

void AOceanHUD::Rounded(float X,float Y,float W,float H,float Radius,FLinearColor Fill,FLinearColor Edge)
{
    if(!ArtSheet)
    {
        Pill(X,Y,W,H,Fill,Edge);
        return;
    }
    const float R=FMath::Min(Radius,FMath::Min(W,H)*.5f);
    const float Xs[]={X,X+R,X+W-R,X+W};
    const float Ys[]={Y,Y+R,Y+H-R,Y+H};
    constexpr float Cuts[]={2.5f,34.f,158.f,189.5f};
    auto Layer=[&](int Tile,FLinearColor Tint)
    {
        if(Tint.A<=0.f) return;
        for(int Row=0;Row<3;++Row)
            for(int Col=0;Col<3;++Col)
            {
                if(Tile==1 && Row==1 && Col==1) continue;
                const float DX=Xs[Col+1]-Xs[Col], DY=Ys[Row+1]-Ys[Row];
                if(DX<=0 || DY<=0) continue;
                Canvas->K2_DrawTexture(ArtSheet,
                    FVector2D(OriginX+Xs[Col]*ScaleUI,OriginY+Ys[Row]*ScaleUI),FVector2D(DX*ScaleUI,DY*ScaleUI),
                    FVector2D((Tile*192+Cuts[Col])/1536.f,(768+Cuts[Row])/960.f),
                    FVector2D((Cuts[Col+1]-Cuts[Col])/1536.f,(Cuts[Row+1]-Cuts[Row])/960.f),
                    Tint,BLEND_Translucent,0,FVector2D(.5,.5));
            }
    };
    Layer(0,Fill);
    Layer(1,Edge);
}

void AOceanHUD::GlassPanel(float X,float Y,float W,float H,float Alpha,bool GoldTop)
{
    // Approved tropical dark-emerald glass panel: #0B201F at 88%, crisp #FFFFFF30 border, soft drop shadow.
    Rounded(X,Y+8,W,H,16,Opacity(FLinearColor::Black,.24f*Alpha));
    Rounded(X,Y,W,H,16,Opacity(GlassBg,Alpha),LineStroke);
    if(GoldTop) Rect(X+28,Y,54,2.5f,Gold);
}

void AOceanHUD::Pill(float X,float Y,float W,float H,FLinearColor Fill,FLinearColor Border)
{
    Rect(X,Y,W,H,Fill);
    if(Border.A>.01f)
    {
        Rect(X,Y,W,1,Border);
        Rect(X,Y+H-1,W,1,Border);
        Rect(X,Y,1,H,Border);
        Rect(X+W-1,Y,1,H,Border);
    }
}

void AOceanHUD::Key(const FString& Name,float X,float Y,float Width,float Alpha,bool DarkOnGold)
{
    if(DarkOnGold)
    {
        Rounded(X,Y-12,Width,24,5,Opacity(GoldInk,.14f*Alpha),Opacity(GoldInk,.42f*Alpha));
        Label(Name,X+Width*.5f,Y,14,Opacity(GoldInk,Alpha),true,Width-6,true);
    }
    else
    {
        Rounded(X,Y-12,Width,24,5,ScaleAlpha(KeyFill,Alpha),ScaleAlpha(LineStroke,Alpha*1.25f));
        Label(Name,X+Width*.5f,Y,14,Opacity(Cream,Alpha),true,Width-6,false);
    }
}

bool AOceanHUD::ActionButton(float X,float Y,float W,float H,const FString& Text,const FString& KeyHint,
                             EHitKind Kind,int32 Payload,bool Primary,bool Active,bool Disabled,int32 Icon)
{
    const bool Hov=!Disabled && IsHovered(X,Y,W,H);
    if(!Disabled && Kind!=EHitKind::None) AddHit(X,Y,W,H,Kind,Payload);
    const float Op=Disabled?.48f:1.f;
    const FLinearColor Fill=Primary
        ? Opacity(Hov?GoldHover:Gold,Op)
        : (Active || Hov) ? ScaleAlpha(GoldTint,Active?1.35f*Op:Op) : ScaleAlpha(SlotBg,.48f*Op);
    const FLinearColor Border=Primary
        ? FLinearColor::Transparent
        : (Active || Hov) ? Opacity(Gold,Active?.95f*Op:.75f*Op) : ScaleAlpha(LineStroke,Op);
    Rounded(X,Y,W,H,8,Fill,Border);

    const FLinearColor TextTint=Primary ? Opacity(GoldInk,Op) : (Active || Hov ? Opacity(Gold,Op) : Opacity(Cream,Op));
    const float CY=Y+H*.5f;
    const float TextSize=H>=44.f?18.f:16.f;
    const float TextW=FMath::Min(W-30.f,MeasureText(Text,TextSize,Primary || Active));
    const float KW=KeyHint.IsEmpty()?0.f:FMath::Clamp(MeasureText(KeyHint,14.f,false)+16.f,26.f,68.f);
    const float IconW=Icon>=0?22.f:0.f;
    const float DotW=(!Primary && Active && Icon<0 && KeyHint.IsEmpty())?14.f:0.f;
    const float TotalW=DotW+IconW+TextW+(KW>0.f?KW+10.f:0.f);
    float CurX=X+(W-TotalW)*.5f;

    if(DotW>0.f)
    {
        // Non-color active state indicator dot
        Art(28,CurX,CY-4,8,8,Opacity(Gold,Op));
        CurX+=DotW;
    }
    if(Icon>=0)
    {
        HubIcon(Icon,CurX,CY-9,18,18,TextTint);
        CurX+=IconW;
    }
    if(!KeyHint.IsEmpty() && Primary)
    {
        Label(Text,CurX,CY,TextSize,TextTint,false,W-KW-28.f,true);
        Key(KeyHint,CurX+TextW+10.f,CY,KW,Op,true);
    }
    else if(!KeyHint.IsEmpty())
    {
        Key(KeyHint,CurX,CY,KW,Op,false);
        Label(Text,CurX+KW+10.f,CY,TextSize,TextTint,false,W-KW-28.f,Active);
    }
    else
    {
        Label(Text,CurX,CY,TextSize,TextTint,false,W-20.f,Primary || Active);
    }
    return Hov;
}

void AOceanHUD::DrawCostLine(const ocean::Game& G,ocean::Item RecipeItem,float X,float Y,float Size,bool Center)
{
    const auto Cost=ocean::price(RecipeItem);
    const int32 Needs[]={Cost.wood,Cost.stone,Cost.leaf};
    const TCHAR* Labels[]={TEXT("Gỗ"),TEXT("Đá"),TEXT("Lá cọ")};
    TArray<TPair<FString,FLinearColor>> Parts;
    for(int32 K=0;K<3;++K)
    {
        if(Needs[K]<=0) continue;
        if(Parts.Num()>0) Parts.Add({TEXT("  ·  "),MutedText});
        const FString Seg=FString::Printf(TEXT("%s %d/%d"),Labels[K],G.bag[K],Needs[K]);
        Parts.Add({Seg,G.bag[K]<Needs[K]?CoralRed:MutedText});
    }
    float TotalW=0.f;
    for(const auto& P:Parts) TotalW+=MeasureText(P.Key,Size,false);
    float CurX=Center?(X-TotalW*.5f):X;
    for(const auto& P:Parts)
    {
        const float W=MeasureText(P.Key,Size,false);
        Label(P.Key,CurX,Y,Size,P.Value,false,W+6.f,false);
        CurX+=W;
    }
}

void AOceanHUD::VitalsInGame(const AOceanPawn& P,float X,float Y)
{
    const auto& G=P.State();
    const double V[]={G.health,G.water,G.food,G.energy,G.oxygen};
    const FLinearColor C[]={VitalHealth,VitalWater,VitalFood,VitalStamina,VitalOxygen};
    const int32 Icons[]={HIcon::Health,HIcon::Water,HIcon::Food,HIcon::Stamina,HIcon::Oxygen};
    const bool ShowOxy=G.oxygen<99.9 || G.swimming;
    const bool AllCalm=G.health>=75 && G.water>=75 && G.food>=75 && G.energy>=75 && !ShowOxy;
    const float Pulse=.66f+.34f*FMath::Sin(float(G.time*6.4));
    for(int I=0;I<4+(ShowOxy?1:0);++I)
    {
        const float L=X+I*60.f;
        const bool Low=V[I]<30.;
        const float Alpha=Low?1.f:(AllCalm?.78f:.94f);
        FLinearColor Tint=Low?Opacity(DangerRed,Pulse):Opacity(C[I],Alpha);
        Art(28,L-25,Y-25,50,50,Opacity(GlassBg,.72f*Alpha));
        Dial(L,Y,22.f,2.6f,100,Opacity(LineStroke,Alpha),122,296);
        Dial(L,Y,22.f,3.0f,float(V[I]),Tint,122,296);
        HubIcon(Icons[I],L-10,Y-10,20,20,Low?Cream:Opacity(C[I],Alpha));
        if(Low)
        {
            Pill(L-20,Y+22,40,20,Hex(0x2A,0x0A,0x0A,0xE8),Opacity(DangerRed,.88f*Pulse));
            Label(FString::Printf(TEXT("%d%%"),int32(FMath::CeilToInt(V[I]))),L,Y+32,13,Cream,true,36,true);
        }
    }
}

void AOceanHUD::Front(const AOceanPawn& P)
{
    const bool First=P.Screen()==EOceanScreen::Title;
    const bool Lost=P.Screen()==EOceanScreen::Death;
    const auto& G=P.State();
    if(!First) Picture(Lost?Storm.Get():Camp.Get());
    const float Pad=OriginX/ScaleUI;
    Art(29,-Pad,0,1040+Pad,900,Opacity(ScrimDark,.94f));
    Art(30,-Pad,680,1600+2*Pad,220,Opacity(ScrimDark,.72f));

    HubIcon(HIcon::Logo,86,62,48,48,Gold);
    Label(First?TEXT("B E Y O N D   T H E   H O R I Z O N"):TimeLabel(G),152,86,19,Cream);

    if(First)
    {
        Label(TEXT("OCEAN"),84,238,124,Cream,false,520,true);
        Label(TEXT("SURVIVAL"),84,342,124,Cream,false,610,true);
        Rect(90,428,74,3,Gold);
        Label(TEXT("Q U Ầ N   Đ Ả O    ·    Đ Ả O   B Ì N H   M I N H"),182,428,18,Gold,false,620,true);
    }
    else
    {
        Label(Lost?TEXT("GỤC NGÃ"):TEXT("TẠM DỪNG"),86,252,84,Lost?DangerRed:Cream,false,600,true);
        const FString Sub=Lost
            ?(P.DeathCause().IsEmpty()?TEXT("Trở lại nơi trú ẩn hoặc bãi biển đầu tiên."):P.DeathCause())
            :Utf(G.objective());
        Label(Sub,92,338,22,Lost?Cream:MutedText,false,700);
        if(Lost) Label(TEXT("Vật dụng trong túi vẫn được giữ nguyên khi hồi sinh."),92,374,17,MutedText,false,640);
    }

    auto MenuButton=[&](int32 Idx,float Y,const FString& Code,const FString& Text,EHitKind Kind,bool Primary)
    {
        const float BX=90.f, BY=Y-27.f, BW=440.f, BH=54.f;
        const bool Hov=IsHovered(BX,BY,BW,BH);
        const bool Focused=Hov || (!bPointerActive && P.FrontFocus()==Idx);
        AddHit(BX,BY,BW,BH,Kind,Idx);
        if(Focused || Primary)
        {
            const FLinearColor Fill=Focused?TileActive:Opacity(GoldTint,.9f);
            Rounded(BX,BY,BW,BH,9,Fill,Focused?Gold:Opacity(Gold,.45f));
            Rect(BX,BY+8,Focused?4.f:2.f,BH-16,Gold);
        }
        else
        {
            Rounded(BX,BY,BW,BH,9,Opacity(GlassBg,.62f),LineStroke);
        }
        Label(Text,118,Y,23,Focused?Gold:Cream,false,280,Focused || Primary);
        Key(Code,418,Y,84,Focused?1.f:.82f);
    };

    if(First)
    {
        int32 Row=0;
        MenuButton(Row++,516,TEXT("ENTER"),TEXT("Hành trình mới"),EHitKind::StartNewGame,true);
        if(P.CanContinue()) MenuButton(Row++,580,TEXT("C"),TEXT("Tiếp tục hành trình"),EHitKind::LoadRun,false);
        MenuButton(Row++,P.CanContinue()?644.f:580.f,TEXT("Q"),TEXT("Thoát"),EHitKind::QuitNoSave,false);

        Label(TEXT("CHẤT LƯỢNG ĐỒ HỌA"),92,722,14,Gold,false,300,true);
        for(int32 Q=0;Q<3;++Q)
            ActionButton(92+Q*146.f,742,136,38,FOceanHubAdapter::QualityLabel(Q),TEXT(""),EHitKind::SetQuality,Q,false,P.QualityLevel()==Q);
    }
    else if(Lost)
    {
        int32 Row=0;
        MenuButton(Row++,496,TEXT("ENTER"),TEXT("Hồi sinh"),EHitKind::RespawnRun,true);
        if(P.CanContinue()) MenuButton(Row++,564,TEXT("F9"),TEXT("Tải bản lưu"),EHitKind::LoadRun,false);
        MenuButton(Row++,P.CanContinue()?632.f:564.f,TEXT("Q"),TEXT("Thoát"),EHitKind::QuitNoSave,false);
    }
    else
    {
        MenuButton(0,442,TEXT("ENTER"),TEXT("Tiếp tục"),EHitKind::CloseMenu,true);
        MenuButton(1,506,TEXT("I"),TEXT("Mở HUB Tổng quan"),EHitKind::Tab,false);
        HitBoxes.Last().Payload=int32(EOceanScreen::Hub);
        MenuButton(2,570,TEXT("F5"),TEXT("Lưu hành trình"),EHitKind::SaveRun,false);
        MenuButton(3,634,TEXT("F9"),TEXT("Tải bản lưu"),EHitKind::LoadRun,false);
        MenuButton(4,698,TEXT("Q"),TEXT("Lưu và thoát"),EHitKind::QuitWithSave,false);
    }

    if(!First)
    {
        const FOceanHubSnapshot Snap=FOceanHubAdapter::ReadSnapshot(P);
        GlassPanel(1030,214,486,500,.88f,true);
        HubIcon(HIcon::Overview,1060,246,22,22,Gold);
        Label(Lost?TEXT("TỔNG KẾT HÀNH TRÌNH"):TEXT("TRẠNG THÁI HIỆN TẠI"),1092,257,15,Gold,false,380,true);
        Label(Snap.AreaName,1060,312,42,Cream,false,424,false,true);
        Label(FString::Printf(TEXT("Ngày %02d  ·  %s  ·  %s"),Snap.Day,*Snap.WeatherLabel,*Snap.WindLabel),1060,354,16,MutedText);
        Rect(1060,382,426,1,LineStroke);

        auto StatRow=[&](float Y,const FString& K,const FString& Val,FLinearColor ValTint)
        {
            Label(K,1060,Y,16,MutedText);
            LabelRight(Val,1486,Y,18,ValTint,180,true);
        };
        StatRow(418,TEXT("Tiến độ sinh tồn"),FString::Printf(TEXT("%02d / 11 bước"),Snap.JourneyStep),Gold);
        StatRow(458,TEXT("Đảo đã khám phá"),FString::Printf(TEXT("%d / 3 hòn đảo"),Snap.IslandsFound),Mint);
        StatRow(498,TEXT("Công cụ sở hữu"),FString::Printf(TEXT("%d / 4 món"),Snap.ToolsOwned),Cream);
        StatRow(538,TEXT("Công trình đã dựng"),FString::Printf(TEXT("%d công trình"),int32(G.buildings.size())),Cream);
        Rect(1060,574,426,1,LineStroke);

        Label(TEXT("CHẤT LƯỢNG ĐỒ HỌA · F7"),1060,602,14,Gold,false,300,true);
        for(int32 Q=0;Q<3;++Q)
            ActionButton(1060+Q*144.f,624,136,38,FOceanHubAdapter::QualityLabel(Q),TEXT(""),EHitKind::SetQuality,Q,false,P.QualityLevel()==Q);
        Label(FOceanHubAdapter::QualityDetail(P.QualityLevel()),1060,682,14,MutedText,false,426);
    }

    Label(FString::Printf(TEXT("UE 5.9 PHOTOREAL   ·   FAB ARCHIPELAGO   ·   %s (F7)"),*UpperLabel(FOceanHubAdapter::QualityLabel(P.QualityLevel()))),90,838,15,MutedText);
    if(First)
    {
        HubIcon(HIcon::Location,1322,822,26,26,Gold);
        Label(TEXT("ĐẢO BÌNH MINH"),1356,836,18,Cream,false,220,true);
    }
}

void AOceanHUD::InGame(const AOceanPawn& P)
{
    const auto& G=P.State();
    const auto Sky=ocean::climate(G.time);
    const FOceanHubSnapshot Snap=FOceanHubAdapter::ReadSnapshot(P);
    const float Pad=OriginX/ScaleUI;

    if(G.diving()) DrawRect(FLinearColor(0,.16f,.28f,.36f),0,0,Canvas->SizeX,Canvas->SizeY);
    if(G.health<25. || G.oxygen<25.)
    {
        const float DangerPulse=.45f+.35f*FMath::Sin(float(G.time*5.8));
        const FLinearColor EdgeCol=G.oxygen<25.
            ?FLinearColor(0.f,.24f,.46f,.42f*DangerPulse)
            :FLinearColor(.52f,.02f,.02f,.46f*DangerPulse);
        Art(37,-Pad,0,1600+2*Pad,140,EdgeCol);
        Art(30,-Pad,760,1600+2*Pad,140,EdgeCol);
        Art(29,-Pad,0,140+Pad,900,EdgeCol);
        Art(38,1460,0,140+Pad,900,EdgeCol);
    }

    Art(37,-Pad,0,1600+2*Pad,114,Opacity(ScrimDark,.32f));
    Art(30,-Pad,746,1600+2*Pad,154,Opacity(ScrimDark,.40f));

    const float AreaAlpha=FMath::Clamp(P.AreaBannerAlpha()/.85f,0.f,1.f);
    if(AreaAlpha>.01f)
    {
        Art(29,34,26,310,64,Opacity(GlassBg,.68f*AreaAlpha));
        Rect(34,26,3,64,Opacity(Gold,AreaAlpha));
        HubIcon(HIcon::Location,48,38,22,22,Opacity(Gold,AreaAlpha));
        Label(UpperLabel(Snap.AreaName),80,49,19,Opacity(Cream,AreaAlpha),false,260,true);
        HubIcon(Snap.WeatherIcon,80,67,16,16,Opacity(MutedText,AreaAlpha));
        Label(TimeLabel(G),103,75,14,Opacity(MutedText,AreaAlpha));
    }

    // Minimalist Top-Center Compass
    const TCHAR* Bearings[]={TEXT("B"),TEXT("ĐB"),TEXT("Đ"),TEXT("ĐN"),TEXT("N"),TEXT("TN"),TEXT("T"),TEXT("TB")};
    const double Heading=std::remainder(P.CameraHeading()*360/ocean::tau,360.);
    Art(31,576,44,448,1.5f,FLinearColor(1,1,1,.44f));
    for(int I=-42;I<=42;I++)
    {
        const double D=I*5.-Heading;
        if(std::abs(D)>42.) continue;
        const float X=800.f+float(D*5.05);
        const bool Major=I%9==0;
        const auto T=Opacity(Cream,FMath::Clamp(float(1.45-.033*std::abs(D)),.08f,.92f));
        Rect(X,Major?39:42,Major?1.6f:1.f,Major?11:5,T);
        if(Major) Label(Bearings[(I/9+8)%8],X,25,15,T,true,40,true);
    }
    Art(25,794,54,12,12,Gold);
    Label(FString::Printf(TEXT("%03d°"),(int(std::round(Heading))+360)%360),800,74,14,Opacity(Cream,.88f),true);

    if(Snap.Waypoints.IsValidIndex(Snap.PinnedWaypointIndex))
    {
        const auto& Wp=Snap.Waypoints[Snap.PinnedWaypointIndex];
        const auto Delta=Wp.WorldPos-G.pos;
        const double D=std::remainder(std::atan2(Delta.y,Delta.x)*360./ocean::tau-Heading,360.);
        const float X=800.f+FMath::Clamp(float(D),-40.f,40.f)*5.05f;
        Art(28,X-11,33,22,22,Opacity(GlassBg,.88f));
        HubIcon(HIcon::Diamond,X-6,38,12,12,Gold);
        const FString Direction=D<-40.?TEXT("‹ "):D>40.?TEXT("› "):TEXT("");
        const FString Distance=Delta.len()<5.?TEXT("Đã tới"):FString::Printf(TEXT("%d m"),int32(FMath::RoundToInt(Delta.len())));
        Rounded(634,86,332,28,7,Opacity(GlassBg,.82f),Opacity(Gold,.40f));
        const FString PinLine=Direction+Wp.Name+TEXT("  ·  ")+Distance;
        const float PinW=FMath::Min(286.f,MeasureText(PinLine,14.f,true));
        HubIcon(HIcon::Diamond,800.f-PinW*.5f-16.f,94.f,11.f,11.f,Gold);
        Label(PinLine,800.f+4.f,100,14,Gold,true,286,true);
    }

    // Minimalist Objective Card (Top-Right)
    GlassPanel(1206,22,352,74,.74f,false);
    Rect(1555,22,3,74,Gold);
    Label(FString::Printf(TEXT("HÀNH TRÌNH  ·  %02d / 11"),Snap.JourneyStep),1224,37,12,Gold,false,300,true);
    Label(UpperLabel(Snap.MissionTitle),1224,56,16,Cream,false,318,true);
    Label(Snap.ObjectiveText,1224,76,13,MutedText,false,318);
    for(int I=0;I<11;++I)
        Rect(1224+I*29.f,90,25,2.5f,I<Snap.JourneyStep?Gold:Opacity(LineStroke,1.f));

    // Reticle & Real 3D Placement Preview Overlay
    const auto Focus=G.target();
    const bool HasPlan=Snap.Placement.bActive;
    const bool PlanValid=Snap.Placement.bValid;
    const bool HasTarget=!HasPlan && (Focus.source>=0 || Focus.building>=0);
    if(!P.FreeLookActive())
    {
        if(HasPlan)
        {
            const FLinearColor RetCol=PlanValid?Mint:DangerRed;
            Dial(800,450,11.f,2.f,100,RetCol);
            Art(28,798,448,4,4,RetCol);
        }
        else if(HasTarget)
        {
            Dial(800,450,8.5f,1.8f,100,Opacity(Gold,.92f));
            Art(28,798,448,4,4,Cream);
        }
        else
        {
            Art(28,797,447,6,6,FLinearColor(0,0,0,.44f));
            Art(28,798.5f,448.5f,3,3,Opacity(Cream,.88f));
        }
    }

    if(HasPlan)
    {
        const FString StructName=Utf(ocean::names[Snap.Placement.StructureItem]);
        const FLinearColor Accent=PlanValid?Mint:DangerRed;
        Rounded(470,512,660,72,12,Opacity(GlassBg,.88f),Opacity(Accent,.62f));
        Label(FString::Printf(TEXT("XEM TRƯỚC %s  ·  Góc %d°  ·  %s"),
            *UpperLabel(StructName),int32(FMath::RoundToInt(Snap.Placement.RotationDegrees)),
            PlanValid?TEXT("Vị trí hợp lệ"):*Snap.Placement.BlockReason),
            800,534,16,Accent,true,624,true);
        Label(TEXT("[Chuột trái / Enter] Xác nhận dựng    ·    [R] Xoay 30°    ·    [Q / Chuột phải] Hủy (không trừ đồ)"),
            800,562,14,Cream,true,630);
    }
    else
    {
        auto RawPrompt=P.FreeLookActive()?std::string("Thả Alt để tiếp tục tương tác"):G.prompt();
        if(!RawPrompt.empty())
        {
            FString PromptStr=Utf(RawPrompt);
            FString Badge, Body=PromptStr;
            if(PromptStr.StartsWith(TEXT("[")))
            {
                int32 CloseIdx=INDEX_NONE;
                if(PromptStr.FindChar(TEXT(']'),CloseIdx) && CloseIdx>1 && CloseIdx<16)
                {
                    Badge=PromptStr.Mid(1,CloseIdx-1);
                    Body=PromptStr.Mid(CloseIdx+1).TrimStart();
                }
            }
            Rounded(510,518,580,40,9,Opacity(GlassBg,.84f),Opacity(Gold,.35f));
            if(!Badge.IsEmpty())
            {
                const float BW=FMath::Clamp(float(Badge.Len())*8.5f+18.f,28.f,108.f);
                const float EstTextW=FMath::Min(420.f,MeasureText(Body,17.f));
                const float StartX=800.f-(BW+14.f+EstTextW)*.5f;
                Key(Badge,StartX,538.f,BW,.96f);
                Label(Body,StartX+BW+14.f,538.f,17,Cream,false,420.f);
            }
            else Label(Body,800,538,17,Cream,true,540);

            if(Focus.source>=0 && Focus.source<int(G.sources.size()))
            {
                const auto& Src=G.sources[Focus.source];
                if(Src.kind==ocean::Kind::Palm && Src.cuts>0)
                {
                    const float MaxCuts=(G.held==ocean::Cleaver)?2.f:3.f;
                    const float CurCuts=(G.held==ocean::Cleaver)?1.f:float(Src.cuts);
                    const float Pct=FMath::Clamp(CurCuts/MaxCuts,0.f,1.f);
                    Rect(700,564,200,5,Opacity(GlassBg,.85f));
                    Rect(700,564,200.f*Pct,5,Gold);
                }
            }
        }
    }

    if(G.riding())
    {
        Rounded(640,730,320,30,8,Opacity(GlassBg,.84f),Opacity(Gold,.48f));
        HubItemArt(ocean::Raft,650,734,22,22);
        Label(FString::Printf(TEXT("BÈ GỖ  ·  %.1f m/s  ·  Gió %s"),FMath::Abs(float(G.boatSpeed)),*FOceanHubAdapter::CardinalShort(std::atan2(Sky.wind.y,Sky.wind.x))),
              812,745,14,Cream,true,276);
    }
    else if(G.diving())
    {
        const float Depth=FMath::Max(0.f,float(ocean::sea(G.pos,G.time)-(G.z+1.62)));
        Rounded(690,730,220,30,8,Opacity(GlassBg,.84f),Opacity(VitalWater,.58f));
        HubIcon(HIcon::Oxygen,702,735,20,20,VitalWater);
        Label(FString::Printf(TEXT("LẶN SÂU  ·  %.1f m"),Depth),812,745,14,Cream,true,172);
    }

    VitalsInGame(P,68,824);

    // 6-Slot Hotbar using photorealistic HubItems.png artwork
    constexpr int SlotCount=6;
    const float SlotW=62.f, SlotGap=10.f;
    const float BarW=SlotCount*SlotW+(SlotCount-1)*SlotGap;
    const float BarX=800.f-BarW*.5f;
    for(int I=0;I<SlotCount;++I)
    {
        const auto Item=ocean::slots[I];
        const bool On=G.held==Item;
        const bool Has=G.bag[Item]>0;
        const float X=BarX+I*(SlotW+SlotGap);
        const float Y=796.f;
        Rounded(X,Y,SlotW,62,9,On?TileActive:SlotBg,On?Gold:LineStroke);
        HubItemArt(Item,X+7,Y+7,48,48,Has?FLinearColor::White:FLinearColor(.58f,.66f,.68f,.26f));
        Label(FString::FromInt(I+1),X+11,Y+12,12,On?Gold:MutedText,true);
        if(G.bag[Item]>1)
        {
            Art(28,X+42,Y+41,18,18,Opacity(GlassBg,.88f));
            Label(FString::FromInt(G.bag[Item]),X+51,Y+50,12,Cream,true,24,true);
        }
        if(On)
        {
            Rect(X+12,Y+59,SlotW-24,3,Gold);
            const float NameAlpha=FMath::Clamp(P.HotbarLabelAlpha()/.65f,0.f,1.f);
            if(NameAlpha>.02f && !G.riding() && !G.diving())
            {
                const float PillW=236.f;
                const float PillX=FMath::Clamp(X+SlotW*.5f-PillW*.5f,20.f,1580.f-PillW);
                Rounded(PillX,Y-50,PillW,42,8,Opacity(GlassBg,.88f*NameAlpha),Opacity(Gold,.42f*NameAlpha));
                Label(Utf(ocean::names[Item]),PillX+PillW*.5f,Y-36,15,Opacity(Cream,NameAlpha),true,PillW-18.f,true);
                Label(ShortToolHint(Item),PillX+PillW*.5f,Y-18,12,Opacity(MutedText,NameAlpha),true,PillW-16.f);
            }
        }
    }

    if(!G.bag[ocean::Axe])
    {
        Key(TEXT("I"),1248,828,26,.86f); Label(TEXT("HUB"),1280,828,14,Cream);
        Key(TEXT("TAB"),1326,828,40,.86f); Label(TEXT("Túi"),1372,828,14,Cream);
        Key(TEXT("B"),1410,828,26,.86f); Label(TEXT("Xây"),1442,828,14,Cream);
        Key(TEXT("M"),1482,828,26,.86f); Label(TEXT("Hải đồ"),1514,828,14,Cream);
    }
    else
    {
        Key(TEXT("I"),1456,828,26,.62f);
        Label(TEXT("HUB"),1488,828,14,Opacity(Cream,.66f));
    }

    if(G.health<25 || G.oxygen<20 || G.food<15 || G.water<15)
    {
        const FString Warning=G.oxygen<20?TEXT("NGOI LÊN NGAY  ·  HẾT DƯỠNG KHÍ"):
            (G.water<15?TEXT("CẦN NƯỚC UỐNG  ·  NHẤN 5 UỐNG DỪA"):
            (G.food<15?TEXT("CẦN THỨC ĂN  ·  NƯỚNG CÁ HOẶC ĂN DỪA"):TEXT("SỨC KHỎE NGUY KỊCH  ·  HÃY NGHỈ NGƠI")));
        const float AlertPulse=.78f+.22f*FMath::Sin(float(G.time*7.f));
        Rounded(540,126,520,38,9,Hex(0x28,0x0B,0x0A,uint8(224*AlertPulse)),DangerRed);
        Label(Warning,800,145,17,Cream,true,480,true);
    }
}

void AOceanHUD::Header(const AOceanPawn& P,const FOceanHubSnapshot& Snap)
{
    const auto S=P.Screen();
    const float PadX=OriginX/ScaleUI, PadY=OriginY/ScaleUI;
    const float W=1600.f+PadX*2.f, H=900.f+PadY*2.f;

    // Live 3D game camera stays visible behind the Hub!
    // Approved shade: open tropical island in the middle of Overview, slightly deeper scrim on sub-screens.
    DrawRect(Opacity(ScrimDark,S==EOceanScreen::Hub?.12f:.44f),0,0,Canvas->SizeX,Canvas->SizeY);
    if(S==EOceanScreen::Hub)
    {
        // Smooth left gradient behind unboxed Overview typography, leaving the middle crystal-clear!
        Rect(-PadX,-PadY,PadX+175.f,H,Opacity(ScrimDark,.86f));
        Art(29,175.f,-PadY,700.f,H,Opacity(ScrimDark,.86f));
    }
    Art(37,-PadX,-PadY,W,210.f+PadY,Opacity(ScrimDark,.84f));
    Art(30,-PadX,650.f,W,250.f+PadY,Opacity(ScrimDark,.88f));

    // Header bar (height = 90 virtual px -> 108px at 1080p, matching 10vh in source/index.html)
    Rect(64,90,1472,1,LineStroke);

    // Brand Logo (data/icons/logo.svg)
    HubIcon(HIcon::Logo,64,21,46,46,Gold);
    Label(TEXT("OCEAN"),122,36,24,Cream,false,160,true);
    Label(TEXT("S U R V I V A L"),123,58,12,Gold,false,130,true);

    // 5 Navigation Tabs using exact data/icons/*.svg
    struct FTab
    {
        EOceanScreen Screen;
        int32 Icon;
        const TCHAR* Name;
        const TCHAR* Shortcut;
        float Width;
    };
    static constexpr FTab Tabs[]={
        {EOceanScreen::Hub,   HIcon::Overview, TEXT("Tổng quan"), TEXT("I"),   186.f},
        {EOceanScreen::Bag,   HIcon::Bag,      TEXT("Túi đồ"),    TEXT("Tab"), 162.f},
        {EOceanScreen::Build, HIcon::Build,    TEXT("Xây dựng"),  TEXT("B"),   176.f},
        {EOceanScreen::Map,   HIcon::Chart,    TEXT("Hải đồ"),    TEXT("M"),   156.f},
        {EOceanScreen::Help,  HIcon::Guide,    TEXT("Sổ tay"),    TEXT("H"),   154.f}
    };
    float X=384.f;
    for(const auto& Tab:Tabs)
    {
        const bool On=(S==Tab.Screen);
        const bool Hov=IsHovered(X,0,Tab.Width,90);
        AddHit(X,0,Tab.Width,90,EHitKind::Tab,int32(Tab.Screen));
        const FLinearColor Tone=On?Gold:(Hov?Gold:NavIdle);
        if(On)
        {
            Art(30,X,0,Tab.Width,90,GoldTabGlow);
            Rect(X,87,Tab.Width,3,Gold);
        }
        else if(Hov)
        {
            Rect(X,0,Tab.Width,90,GoldTint);
            Rect(X,88,Tab.Width,2,Opacity(Gold,.65f));
        }
        const float KW=(Tab.Screen==EOceanScreen::Bag)?38.f:24.f;
        HubIcon(Tab.Icon,X+14,34,21,21,Tone);
        Label(Tab.Name,X+43,45,18,Tone,false,Tab.Width-66.f-KW,true);
        Key(Tab.Shortcut,X+Tab.Width-12.f-KW,45,KW,On || Hov?1.f:.76f);
        X+=Tab.Width+6.f;
    }

    // Live Day & Clock (Top-Right)
    HubIcon(Snap.WeatherIcon,1344,34,22,22,Cream);
    Label(FString::Printf(TEXT("Ngày %02d"),Snap.Day),1376,45,16,MutedText,false,80);
    LabelRight(FString::Printf(TEXT("%02d:%02d"),Snap.Hour,Snap.Minute),1536,45,20,Cream,80,true);
}

void AOceanHUD::MenuFooter(const AOceanPawn& P,const FOceanHubSnapshot& Snap,bool ShowHints)
{
    constexpr float CY=862.f;
    Rect(64,826,1472,1,LineStroke);

    auto FootBtn=[&](float X,float W,const FString& Shortcut,const FString& Text,EHitKind Kind)
    {
        const bool Hov=IsHovered(X,CY-20,W,40);
        AddHit(X,CY-20,W,40,Kind);
        if(Hov) Rounded(X,CY-20,W,40,8,GoldTint,Opacity(Gold,.65f));
        const float KW=FMath::Clamp(float(Shortcut.Len())*9.f+14.f,26.f,42.f);
        Key(Shortcut,X+8,CY,KW,Hov?1.f:.86f);
        Label(Text,X+KW+18,CY,17,Hov?Gold:MutedText,false,W-KW-24.f);
    };

    FootBtn(64,132,TEXT("Q"),TEXT("Quay lại"),EHitKind::CloseMenu);

    if(ShowHints)
    {
        const auto Page=P.Screen();
        if(Page==EOceanScreen::Hub)
        {
            Key(TEXT("1–6"),598,CY,40,.85f);
            Label(TEXT("Dùng nhanh"),648,CY,16,MutedText);
        }
        else if(Page==EOceanScreen::Bag)
        {
            Key(TEXT("W/S"),500,CY,44,.85f);
            Label(TEXT("Công thức"),554,CY,16,MutedText);
            Key(TEXT("Enter"),660,CY,54,.85f);
            Label(TEXT("Xác nhận"),724,CY,16,MutedText);
        }
        else if(Page==EOceanScreen::Build)
        {
            Key(TEXT("A/D"),500,CY,44,.85f);
            Label(TEXT("Chọn công trình"),554,CY,16,MutedText);
            Key(TEXT("Enter"),700,CY,54,.85f);
            Label(TEXT("Xem trước"),764,CY,16,MutedText);
        }
        else if(Page==EOceanScreen::Map)
        {
            Key(TEXT("W/S"),500,CY,44,.85f);
            Label(TEXT("Chọn điểm đến"),554,CY,16,MutedText);
            Key(TEXT("E"),696,CY,26,.85f);
            Label(TEXT("Ghim"),730,CY,16,MutedText);
            Key(TEXT("R"),792,CY,26,.85f);
            Label(TEXT("Bỏ ghim"),826,CY,16,MutedText);
        }
    }

    FootBtn(1168,156,TEXT("F5"),TEXT("Lưu nhanh"),EHitKind::SaveRun);
    FootBtn(1344,192,TEXT("F7"),FOceanHubAdapter::QualityLabel(Snap.Settings.QualityPreset),EHitKind::CycleQuality);
}

void AOceanHUD::Hub(const AOceanPawn& P,const FOceanHubSnapshot& Snap)
{
    // ===================== LEFT COLUMN (UNBOXED, OPEN CENTER FOR 3D ISLAND) =====================
    HubIcon(HIcon::Location,64,132,18,18,Gold);
    Label(TEXT("VỊ TRÍ HIỆN TẠI"),90,141,14,Gold,false,260,true);

    // Classic Georgia Serif place title (exact approved design!)
    Label(Snap.AreaName,64,196,68,Cream,false,590,false,true);

    // Weather & Wind row using data/icons/sun.svg + wind.svg
    HubIcon(Snap.WeatherIcon,64,244,19,19,Cream);
    Label(Snap.WeatherLabel,90,254,17,Cream);
    const float W1=MeasureText(Snap.WeatherLabel,17.f);
    Label(TEXT("·"),98+W1,254,17,MutedText);
    HubIcon(HIcon::Wind,118+W1,244,19,19,Cream);
    Label(FString::Printf(TEXT("%s · %s"),*Snap.WindLabel,*Snap.WindCardinal),144+W1,254,17,Cream,false,380);

    // Quest / Journey block (.quest: 3px gold left accent, silky horizontal fade to transparent)
    Art(29,64,296,620,162,QuestBg);
    Rect(64,296,3.5f,162,Gold);
    Label(FString::Printf(TEXT("HÀNH TRÌNH    %02d / 11"),Snap.JourneyStep),88,318,14,Gold,false,280,true);
    for(int I=0;I<11;++I)
    {
        Rect(88+I*49.f,340,44,3,I<Snap.JourneyStep?Gold:Hex(0xFF,0xFF,0xFF,0x36));
    }
    Label(Snap.MissionTitle,88,376,30,Cream,false,540,true);
    Label(Snap.ObjectiveText,88,412,17,MutedText,false,540);
    Label(Snap.NextStepNote,88,440,14,Snap.bJourneyComplete?Mint:MutedText,false,540);

    // Vitals (4 horizontal columns + 5th Oxygen when swimming/diving/low)
    Label(TEXT("Thể trạng"),64,514,22,Cream,false,200,true);
    Art(28,530,510,8,8,Snap.SurvivalStatusColor);
    Label(Snap.SurvivalStatusText,546,514,16,Snap.SurvivalStatusColor,false,160,true);

    const int32 VitalCount=Snap.bShowOxygen?5:4;
    const double VVals[]={Snap.Health,Snap.Water,Snap.Food,Snap.Energy,Snap.Oxygen};
    const TCHAR* VNames[]={TEXT("Sức khỏe"),TEXT("Nước"),TEXT("Thức ăn"),TEXT("Thể lực"),TEXT("Ôxy")};
    const FLinearColor VCols[]={VitalHealth,VitalWater,VitalFood,VitalStamina,VitalOxygen};
    const int32 VIcons[]={HIcon::Health,HIcon::Water,HIcon::Food,HIcon::Stamina,HIcon::Oxygen};
    const float ColGap=18.f;
    const float ColW=(584.f-(VitalCount-1)*ColGap)/VitalCount;
    for(int32 I=0;I<VitalCount;++I)
    {
        const float CX=64.f+I*(ColW+ColGap);
        const bool Low=VVals[I]<25.;
        const FLinearColor Col=Low?DangerRed:VCols[I];
        const float Pct=FMath::Clamp(float(VVals[I])/100.f,0.f,1.f);
        HubIcon(VIcons[I],CX,546,22,22,Col);
        Label(FString::FromInt(FMath::CeilToInt(VVals[I])),CX+28,557,26,Low?DangerRed:Cream,false,ColW-28.f,true);
        Rounded(CX,582,ColW,5,3,Hex(0xFF,0xFF,0xFF,0x30));
        if(Pct>0.f) Rounded(CX,582,FMath::Max(4.f,ColW*Pct),5,3,Col);
        Label(VNames[I],CX,604,15,Low?DangerRed:MutedText,false,ColW,Low);
    }

    // Inventory quick row + real totals from HUONG_DAN.md ("Bổ sung tổng công cụ, số lửa trại, nhà và bè")
    Label(TEXT("Hành trang"),64,668,22,Cream,false,160,true);
    Label(FString::Printf(TEXT("%d/4 công cụ · %d lửa · %d nhà · %d bè"),
        Snap.ToolsOwned,Snap.FireCount,Snap.HutCount,Snap.RaftCount),
        214,670,14,MutedText,false,292);
    const bool OpenBagHov=IsHovered(514,652,134,34);
    AddHit(514,652,134,34,EHitKind::Tab,int32(EOceanScreen::Bag));
    if(OpenBagHov) Rounded(514,652,134,34,7,GoldTint,Opacity(Gold,.65f));
    Label(TEXT("Mở túi đồ →"),581,669,15,OpenBagHov?Gold:Cream,true,124,OpenBagHov);

    const float TileGap=10.f;
    const float TileW=(584.f-5.f*TileGap)/6.f;
    for(int32 I=0;I<6;++I)
    {
        const ocean::Item Item=ocean::bagOrder[I];
        const float TX=64.f+I*(TileW+TileGap);
        const float TY=700.f;
        const bool Hov=IsHovered(TX,TY,TileW,TileW);
        AddHit(TX,TY,TileW,TileW,EHitKind::OpenBagWithItem,int32(Item));
        Rounded(TX,TY,TileW,TileW,9,Hov?TileActive:SlotBg,Hov?Gold:LineStroke);
        const int32 Qty=Snap.BagCounts[Item];
        HubItemArt(Item,TX+10,TY+10,TileW-20,TileW-20,Qty>0?FLinearColor::White:FLinearColor(.6f,.65f,.65f,.32f));
        LabelRight(FString::FromInt(Qty),TX+TileW-8,TY+TileW-15,16,Qty>0?Cream:MutedText,40,true);
    }

    // ===================== RIGHT COLUMN: MINI NAUTICAL CHART CARD =====================
    constexpr float RX=1112.f, RW=424.f, RY=118.f, RH=680.f;
    GlassPanel(RX,RY,RW,RH,.88f,false);
    HubIcon(HIcon::Chart,RX+24,RY+22,22,22,Cream);
    Label(TEXT("Hải đồ"),RX+54,RY+33,21,Cream,false,180,true);
    LabelRight(FString::Printf(TEXT("%d / 3 đảo"),Snap.IslandsFound),RX+RW-24,RY+33,15,MutedText,120);

    // Live Terrain Mini-Map
    DrawIslandMap(P,Snap,true,RX+24,RY+66,RW-48,366);

    const bool bHasPin=Snap.Waypoints.IsValidIndex(Snap.PinnedWaypointIndex);
    const int32 FocusIdx=bHasPin?Snap.PinnedWaypointIndex:Snap.SelectedWaypointIndex;
    const FString DestName=Snap.Waypoints.IsValidIndex(FocusIdx)?Snap.Waypoints[FocusIdx].Name:TEXT("Thác Mây");
    const FString DestMeta=Snap.Waypoints.IsValidIndex(FocusIdx)
        ? FString::Printf(TEXT("%d m · %s %03d°"),int32(FMath::RoundToInt(Snap.Waypoints[FocusIdx].DistanceMeters)),
            *Snap.Waypoints[FocusIdx].CardinalDir,Snap.Waypoints[FocusIdx].BearingDegrees)
        : TEXT("");

    Label(bHasPin?TEXT("ĐÃ GHIM TRÊN LA BÀN"):TEXT("CHỌN ĐIỂM ĐẾN"),RX+24,RY+460,13,Gold,false,RW-48,true);
    Label(DestName,RX+24,RY+494,28,Cream,false,RW-48,true);
    Label(DestMeta,RX+24,RY+528,17,MutedText,false,RW-48);

    ActionButton(RX+24,RY+556,RW-48,48,TEXT("Mở hải đồ"),TEXT("M"),EHitKind::Tab,int32(EOceanScreen::Map),true,false,false);
    if(bHasPin)
        ActionButton(RX+24,RY+614,RW-48,44,TEXT("Bỏ ghim"),TEXT(""),EHitKind::ClearWaypoint,0,false,false,false);
    else
        ActionButton(RX+24,RY+614,RW-48,44,TEXT("Ghim điểm đến"),TEXT(""),EHitKind::PinWaypoint,FocusIdx,false,false,false);
}

void AOceanHUD::Backpack(const AOceanPawn& P,const FOceanHubSnapshot& Snap)
{
    const auto& G=P.State();
    constexpr float LY=118.f, LH=680.f;
    // ===================== LEFT CARD: HÀNH TRANG =====================
    constexpr float LX=64.f, LW=708.f;
    GlassPanel(LX,LY,LW,LH,.88f,false);
    Label(TEXT("Hành trang"),LX+28,LY+38,26,Cream,false,320,true);
    LabelRight(FString::Printf(TEXT("%d/10 loại"),Snap.OwnedBagTypes),LX+LW-28,LY+38,16,MutedText,140);

    // 5x2 Grid of 10 items using originals/items.png (HubItems.png)
    const float GridGap=12.f;
    const float CardW=(LW-56.f-4.f*GridGap)/5.f;
    const float CardH=146.f;
    for(int32 Idx=0;Idx<10;++Idx)
    {
        const ocean::Item Item=ocean::bagOrder[Idx];
        const float CX=LX+28.f+(Idx%5)*(CardW+GridGap);
        const float CY=LY+78.f+(Idx/5)*(CardH+GridGap);
        const bool Selected=(Snap.SelectedBagItem==Item);
        const bool Held=(Snap.EquippedItem==Item);
        const bool Has=(Snap.BagCounts[Item]>0);
        const bool Hov=IsHovered(CX,CY,CardW,CardH);
        AddHit(CX,CY,CardW,CardH,EHitKind::SelectBagItem,int32(Item));

        const FLinearColor Fill=(Selected || Hov)?TileActive:SlotBg;
        const FLinearColor Edge=Selected?Gold:(Hov?Opacity(Gold,.75f):LineStroke);
        Rounded(CX,CY,CardW,CardH,10,Fill,Edge);
        if(Selected)
        {
            // Non-color selection marker (top gold bar + diamond badge)
            Rect(CX+10,CY+1,CardW-20,3,Gold);
            HubIcon(HIcon::Diamond,CX+8,CY+10,11,11,Gold);
        }
        else if(const int32 SlotNum=SlotNumberFor(Item); SlotNum>0)
        {
            Label(FString::FromInt(SlotNum),CX+12,CY+16,13,Held?Mint:MutedText,true);
        }
        LabelRight(FString::Printf(TEXT("×%d"),Snap.BagCounts[Item]),CX+CardW-8,CY+16,15,Has?Cream:MutedText,50,true);

        HubItemArt(Item,CX+18,CY+22,CardW-36,CardW-36,Has?FLinearColor::White:FLinearColor(.58f,.64f,.64f,.28f));
        Label(Utf(ocean::names[Item]),CX+CardW*.5f,CY+CardH-20,14,Selected?Gold:(Has?Cream:MutedText),true,CardW-10,Selected);
        if(Held)
        {
            Rounded(CX+CardW*.5f-28,CY+CardH-42,56,17,5,Hex(0x0D,0x34,0x2E,0xE8),Opacity(Mint,.75f));
            Label(TEXT("Đang cầm"),CX+CardW*.5f,CY+CardH-33.5f,11,Mint,true,52,true);
        }
    }

    // Selected Item Detail & Context Action
    const ocean::Item SelItem=Snap.SelectedBagItem;
    const auto* Meta=FOceanHubAdapter::FindMeta(SelItem);
    const int32 SelQty=Snap.BagCounts[SelItem];
    Rect(LX+28,LY+412,LW-56,1,LineStroke);

    Label(Meta?Meta->Name:*Utf(ocean::names[SelItem]),LX+28,LY+448,24,Cream,false,420,true);
    LabelRight(FString::Printf(TEXT("Đang có ×%d"),SelQty),LX+LW-28,LY+448,16,SelQty>0?Mint:MutedText,160,true);
    Label(Meta?Meta->Description:TEXT(""),LX+28,LY+484,16,MutedText,false,LW-56);

    bool bShowAction=false;
    bool bDisabled=false;
    FString BtnText;
    FString LockNote;
    if(SelItem==ocean::Coconut)
    {
        bShowAction=true;
        BtnText=TEXT("Uống nước dừa");
        bDisabled=(SelQty<=0);
        if(bDisabled) LockNote=TEXT("Chưa có dừa trong túi.");
    }
    else if(SelItem==ocean::RawFish)
    {
        bShowAction=true;
        BtnText=TEXT("Nướng tại lửa trại");
        const std::string CookErr=G.cookReason(3.5);
        bDisabled=!CookErr.empty();
        if(bDisabled) LockNote=Utf(CookErr);
    }
    else if(SelItem==ocean::Cooked)
    {
        bShowAction=true;
        BtnText=TEXT("Ăn đồ nướng");
        bDisabled=(SelQty<=0);
        if(bDisabled) LockNote=TEXT("Chưa có đồ nướng trong túi.");
    }
    else if(ocean::isTool(SelItem))
    {
        bShowAction=true;
        const bool bEquipped=(Snap.EquippedItem==SelItem);
        BtnText=bEquipped?TEXT("Cất công cụ"):TEXT("Trang bị");
        bDisabled=(SelQty<=0);
        if(bDisabled) LockNote=TEXT("Chưa chế tạo công cụ này.");
    }
    else
    {
        LockNote=TEXT("Nguyên liệu dùng để chế tạo công cụ và xây dựng.");
    }

    if(!LockNote.IsEmpty())
    {
        Label(LockNote,LX+28,LY+522,15,bDisabled?CoralRed:MutedText,false,LW-56);
    }
    if(bShowAction)
    {
        ActionButton(LX+28,LY+556,LW-56,50,BtnText,TEXT(""),EHitKind::UseBagItem,int32(SelItem),true,false,bDisabled);
    }
    Label(TEXT("Phím nhanh:  1 Rìu  ·  2 Giáo  ·  3 Búa  ·  4 Dao phay  ·  5 Dừa  ·  6 Đồ nướng"),
          LX+LW*.5f,LY+642,14,MutedText,true,LW-56);

    // ===================== RIGHT CARD: CHẾ TẠO VÀ RÈN =====================
    constexpr float RX=804.f, RW=732.f;
    GlassPanel(RX,LY,RW,LH,.88f,false);
    Label(TEXT("Chế tạo và rèn"),RX+28,LY+38,26,Cream,false,400,true);
    Label(TEXT("Nguyên liệu đang có / cần dùng"),RX+28,LY+70,15,MutedText,false,420);

    const float RowStartY=LY+96.f;
    const float RowH=66.f;
    for(int32 I=0;I<Snap.Recipes.Num();++I)
    {
        const auto& Rec=Snap.Recipes[I];
        const float RY=RowStartY+I*(RowH+4.f);
        const bool Chosen=(Rec.OutputItem==Snap.SelectedRecipeItem);
        const bool Hov=IsHovered(RX+28,RY,RW-56,RowH);
        AddHit(RX+28,RY,RW-56,RowH,EHitKind::SelectRecipe,int32(Rec.OutputItem));

        if(Chosen || Hov)
        {
            Rounded(RX+28,RY,RW-56,RowH,9,Chosen?GoldTint:ScaleAlpha(GoldTint,.55f),Chosen?Gold:Opacity(Gold,.55f));
            if(Chosen) Rect(RX+28,RY+10,3.5f,RowH-20,Gold);
        }
        else
        {
            Rect(RX+28,RY+RowH+1,RW-56,1,LineStroke);
        }

        HubItemArt(Rec.OutputItem,RX+40,RY+9,48,48);
        const FString Title=Utf(ocean::names[Rec.OutputItem]);
        if(Chosen)
        {
            HubIcon(HIcon::ArrowRight,RX+100,RY+15,14,14,Gold);
            Label(Title,RX+119,RY+22,18,Gold,false,300,true);
        }
        else
        {
            Label(Title,RX+102,RY+22,18,Cream,false,320,true);
        }
        DrawCostLine(G,Rec.OutputItem,RX+102,RY+46,14,false);

        const FString StatusStr=Rec.bReady?TEXT("Sẵn sàng"):(Rec.bOwnedTool?TEXT("Đã có"):Rec.LockReason);
        const FLinearColor StatusCol=Rec.bReady?Mint:(Rec.bOwnedTool?MutedText:CoralRed);
        LabelRight(StatusStr,RX+RW-42,RY+RowH*.5f,15,StatusCol,210,Rec.bReady);
    }

    // Primary Craft / Forge / Preview CTA
    const ocean::Item SelRec=Snap.SelectedRecipeItem;
    const FString Missing=Utf(G.need(SelRec));
    const FString RecNameLower=Utf(ocean::names[SelRec]).ToLower();
    const FString CtaLabel=ocean::isBuilding(SelRec)
        ? (TEXT("Xem trước ")+RecNameLower)
        : (SelRec==ocean::Cleaver ? (TEXT("Rèn ")+RecNameLower) : (TEXT("Chế tạo ")+RecNameLower));
    ActionButton(RX+28,LY+602,RW-56,50,CtaLabel,TEXT("Enter"),EHitKind::CraftRecipe,int32(SelRec),true,false,!Missing.IsEmpty());
}

void AOceanHUD::BuildScreen(const AOceanPawn& P,const FOceanHubSnapshot& Snap)
{
    const auto& G=P.State();
    const int32 BuildIdx=FMath::Clamp(int32(Snap.SelectedRecipeItem)-int32(ocean::Fire),0,2);
    const ocean::Item Selected=ocean::Item(ocean::Fire+BuildIdx);

    // Centered dark-glass panel leaving tropical island visible all around (ZERO overflow!)
    constexpr float PX=270.f, PY=132.f, PW=1060.f, PH=656.f;
    GlassPanel(PX,PY,PW,PH,.88f,false);

    Label(TEXT("XÂY DỰNG"),PX+PW*.5f,PY+38,14,Gold,true,300,true);
    Label(Utf(ocean::names[Selected]),PX+PW*.5f,PY+76,34,Cream,true,500,true);

    // 3 Equal Symmetric Structure Cards (1: Lửa trại, 2: Nhà gỗ, 3: Bè gỗ)
    constexpr float CardGap=24.f;
    const float CardW=(PW-80.f-2.f*CardGap)/3.f;
    const float CardH=300.f;
    const float CardsY=PY+118.f;
    const ocean::Item Structs[3]={ocean::Fire,ocean::Hut,ocean::Raft};
    const int32 BuiltCounts[3]={Snap.FireCount,Snap.HutCount,Snap.RaftCount};

    for(int32 K=0;K<3;++K)
    {
        const ocean::Item Kind=Structs[K];
        const float CX=PX+40.f+K*(CardW+CardGap);
        const bool On=(K==BuildIdx);
        const bool Hov=IsHovered(CX,CardsY,CardW,CardH);
        const bool Ready=G.need(Kind).empty();
        AddHit(CX,CardsY,CardW,CardH,EHitKind::SelectRecipe,int32(Kind));

        Rounded(CX,CardsY,CardW,CardH,14,On?TileActive:(Hov?GoldTint:SlotBg),On?Gold:(Hov?Opacity(Gold,.72f):LineStroke));
        if(On)
        {
            Rect(CX+18,CardsY+1,CardW-36,3.5f,Gold);
            Rounded(CX+CardW-106,CardsY+12,92,22,6,Opacity(Gold,.16f),Opacity(Gold,.65f));
            HubIcon(HIcon::Diamond,CX+CardW-98,CardsY+18,10,10,Gold);
            Label(TEXT("Đang chọn"),CX+CardW-84,CardsY+23,12,Gold,false,68,true);
        }

        HubItemArt(Kind,CX+(CardW-168.f)*.5f,CardsY+34,168,168);

        const FString NameStr=Utf(ocean::names[Kind]);
        const float NameW=MeasureText(NameStr,20.f,true);
        const float RowStart=CX+(CardW-(28.f+8.f+NameW))*.5f;
        Key(FString::FromInt(K+1),RowStart,CardsY+224,26,On?1.f:.82f);
        Label(NameStr,RowStart+34,CardsY+224,20,On?Gold:Cream,false,CardW-56,true);

        Label(FString::Printf(TEXT("Đã dựng %d"),BuiltCounts[K]),CX+CardW*.5f,CardsY+254,15,MutedText,true,CardW-24);
        Label(Ready?TEXT("Sẵn sàng"):Utf(G.need(Kind)),CX+CardW*.5f,CardsY+278,14,Ready?Mint:CoralRed,true,CardW-24,Ready);
    }

    const auto* Meta=FOceanHubAdapter::FindMeta(Selected);
    Label(Meta?Meta->Description:TEXT(""),PX+PW*.5f,PY+452,17,MutedText,true,PW-80);
    Rect(PX+40,PY+482,PW-80,1,LineStroke);

    DrawCostLine(G,Selected,PX+PW*.5f,PY+508,17,true);
    const std::string Missing=G.need(Selected);
    const FString StatusLine=Missing.empty()
        ? (Selected==ocean::Fire ? TEXT("Đủ vật liệu để xem trước và dựng") : TEXT("Đã có búa đá · Đủ vật liệu"))
        : Utf(Missing);
    Label(StatusLine,PX+PW*.5f,PY+538,16,Missing.empty()?Mint:CoralRed,true,PW-80,true);

    // Clicking or Enter opens REAL 3D translucent placement preview without deducting materials!
    ActionButton(PX+PW*.5f-220.f,PY+572,440,52,TEXT("Xem trước vị trí"),TEXT("Enter"),EHitKind::CraftRecipe,int32(Selected),true,false,!Missing.empty());
}

void AOceanHUD::Chart(const AOceanPawn& P,const FOceanHubSnapshot& Snap)
{
    // ===================== LEFT CARD: QUẦN ĐẢO & ĐIỂM ĐẾN (SCROLLABLE) =====================
    constexpr float LX=64.f, LY=118.f, LW=678.f, LH=680.f;
    GlassPanel(LX,LY,LW,LH,.88f,false);

    Label(FString::Printf(TEXT("QUẦN ĐẢO   /   %d TRONG 3 ĐẢO"),Snap.IslandsFound),LX+28,LY+32,13,Gold,false,420,true);
    Label(TEXT("Điểm đến"),LX+28,LY+66,28,Cream,false,320,true);

    const int32 Total=Snap.Waypoints.Num();
    const int32 SelectedIdx=FMath::Clamp(Snap.SelectedWaypointIndex,0,FMath::Max(0,Total-1));
    constexpr int32 VisibleRows=6;
    const int32 MaxScroll=FMath::Max(0,Total-VisibleRows);
    if(SelectedIdx<WaypointScroll) WaypointScroll=SelectedIdx;
    else if(SelectedIdx>=WaypointScroll+VisibleRows) WaypointScroll=SelectedIdx-VisibleRows+1;
    WaypointScroll=FMath::Clamp(WaypointScroll,0,MaxScroll);

    const float ListTop=LY+102.f;
    const float RowH=68.f;
    const float RowGap=4.f;
    const float RowW=LW-56.f-(MaxScroll>0?18.f:0.f);

    for(int32 Slot=0;Slot<VisibleRows && (WaypointScroll+Slot)<Total;++Slot)
    {
        const int32 I=WaypointScroll+Slot;
        const auto& Wp=Snap.Waypoints[I];
        const float RY=ListTop+Slot*(RowH+RowGap);
        const bool Selected=(I==SelectedIdx);
        const bool Hov=IsHovered(LX+28,RY,RowW,RowH);
        AddHit(LX+28,RY,RowW,RowH,EHitKind::SelectWaypoint,I);

        if(Selected || Hov)
        {
            Rounded(LX+28,RY,RowW,RowH,9,Selected?GoldTint:ScaleAlpha(GoldTint,.55f),Selected?Gold:Opacity(Gold,.55f));
            if(Selected) Rect(LX+28,RY+10,3.5f,RowH-20,Gold);
        }
        else
        {
            Rect(LX+28,RY+RowH+1,RowW,1,LineStroke);
        }

        Key(FString::FromInt(I+1),LX+40,RY+RowH*.5f,28,Selected?1.f:.82f);
        const float NameStartX=Selected?(LX+98.f):(LX+82.f);
        if(Selected) HubIcon(HIcon::ArrowRight,LX+80,RY+16,14,14,Gold);
        Label(Wp.Name,NameStartX,RY+23,18,Selected?Gold:Cream,false,244,Selected);
        if(Wp.bPinned)
        {
            const float NameW=FMath::Min(244.f,MeasureText(Wp.Name,18.f,Selected));
            HubIcon(HIcon::Diamond,NameStartX+NameW+10,RY+17,12,12,Mint);
            Label(TEXT("Đã ghim"),NameStartX+NameW+26,RY+23,14,Mint,false,100,true);
        }
        Label(Wp.Subtitle,LX+82,RY+47,14,MutedText,false,280);

        const FString DistStr=FString::Printf(TEXT("%d m · %s %03d°"),
            int32(FMath::RoundToInt(Wp.DistanceMeters)),*Wp.CardinalDir,Wp.BearingDegrees);
        LabelRight(DistStr,LX+28+RowW-14,RY+RowH*.5f,17,Selected?Gold:Cream,190,Selected);
    }

    // Scrollbar when player has built many structures (> 6 total waypoints)
    if(MaxScroll>0)
    {
        const float TrackX=LX+LW-36.f;
        const float TrackY=ListTop;
        const float TrackH=VisibleRows*(RowH+RowGap)-RowGap;
        Rounded(TrackX,TrackY,6,TrackH,3,Opacity(LineStroke,.6f));
        const float ThumbH=FMath::Max(34.f,TrackH*float(VisibleRows)/float(Total));
        const float ThumbY=TrackY+(TrackH-ThumbH)*(float(WaypointScroll)/float(MaxScroll));
        Rounded(TrackX,ThumbY,6,ThumbH,3,Gold);
        AddHit(TrackX-8,TrackY,22,TrackH*.5f,EHitKind::ScrollWaypoints,-1);
        AddHit(TrackX-8,TrackY+TrackH*.5f,22,TrackH*.5f,EHitKind::ScrollWaypoints,+1);
    }

    Label(TEXT("▲ Vị trí bạn    ·"),LX+28,LY+568,15,MutedText,false,150);
    HubIcon(HIcon::Diamond,LX+156,LY+562,12,12,Mint);
    Label(TEXT("Đã ghim    ·    Mỗi ô 100 m"),LX+174,LY+568,15,MutedText,false,320);

    const bool bAlreadyPinned=(Snap.PinnedWaypointIndex==SelectedIdx);
    const bool bHasAnyPin=(Snap.PinnedWaypointIndex>=0);
    const float BtnW=(LW-56.f-12.f)*.5f;
    ActionButton(LX+28,LY+602,BtnW,50,TEXT("Ghim la bàn"),TEXT("E"),EHitKind::PinWaypoint,SelectedIdx,true,false,bAlreadyPinned);
    ActionButton(LX+28+BtnW+12.f,LY+602,BtnW,50,TEXT("Bỏ ghim"),TEXT("R"),EHitKind::ClearWaypoint,0,false,false,!bHasAnyPin);

    // ===================== RIGHT SIDE: LIVE SQUARE NAUTICAL CHART =====================
    DrawIslandMap(P,Snap,false,780,118,680,680);
}

void AOceanHUD::DrawIslandMap(const AOceanPawn& P,const FOceanHubSnapshot& Snap,bool Mini,float X,float Y,float W,float H)
{
    const auto& G=P.State();
    const int32 Total=Snap.Waypoints.Num();
    const int32 FocusIdx=Mini
        ? (Snap.Waypoints.IsValidIndex(Snap.PinnedWaypointIndex)?Snap.PinnedWaypointIndex:Snap.SelectedWaypointIndex)
        : Snap.SelectedWaypointIndex;

    // Fit archipelago, player and all structures at true metric world scale.
    double Top=440., Bottom=-780., Left=-710., Right=530.;
    auto Include=[&](ocean::V At)
    {
        const double Margin=Mini?92.:76.;
        Top=FMath::Max(Top,At.x+Margin);
        Bottom=FMath::Min(Bottom,At.x-Margin);
        Left=FMath::Min(Left,At.y-Margin);
        Right=FMath::Max(Right,At.y+Margin);
    };
    Include(G.pos);
    for(const auto& B:G.buildings) Include(B.pos);
    const double Unit=FMath::Min(W/(Right-Left),H/(Top-Bottom));
    const double North=(Top+Bottom)*.5, East=(Left+Right)*.5;
    auto Project=[=](ocean::V At)
    {
        return FVector2D(X+W*.5+(At.y-East)*Unit,Y+H*.5+(North-At.x)*Unit);
    };
    const auto NW=Project({ocean::limit,-ocean::limit});
    const auto SE=Project({-ocean::limit,ocean::limit});
    const FVector2D A(FMath::Max(double(X),NW.X),FMath::Max(double(Y),NW.Y));
    const FVector2D B(FMath::Min(double(X+W),SE.X),FMath::Min(double(Y+H),SE.Y));

    Rect(X,Y,W,H,Hex(0x05,0x21,0x33));
    if(WorldChart)
    {
        const double Size=2.*ocean::limit*Unit;
        Canvas->K2_DrawTexture(WorldChart,FVector2D(OriginX,OriginY)+A*ScaleUI,(B-A)*ScaleUI,
            (A-NW)/Size,(B-A)/Size,FLinearColor::White,BLEND_Opaque,0,FVector2D(.5,.5));
    }

    // Crisp 100 m nautical grid
    const FLinearColor GridCol=Hex(0xFF,0xFF,0xFF,0x18);
    const double Spacing=100.*Unit;
    for(double U=NW.X+FMath::CeilToDouble((X-NW.X)/Spacing)*Spacing;U<X+W;U+=Spacing) Rect(U,Y,1,H,GridCol);
    for(double V=NW.Y+FMath::CeilToDouble((Y-NW.Y)/Spacing)*Spacing;V<Y+H;V+=Spacing) Rect(X,V,W,1,GridCol);
    Pill(X,Y,W,H,FLinearColor::Transparent,LineStroke);

    // Dashed gold route line from player to pinned (Mini) or selected (Chart) destination
    const FVector2D Here=Project(G.pos);
    if(Snap.Waypoints.IsValidIndex(FocusIdx))
    {
        const FVector2D Target=Project(Snap.Waypoints[FocusIdx].WorldPos);
        const double Len=(Target-Here).Size();
        const FVector2D Dir=(Target-Here)/FMath::Max(1.,Len);
        const FLinearColor DashCol=Hex(0xFF,0xDC,0x95);
        for(double D=14.;D<Len-14.;D+=11.)
        {
            const auto S0=Here+Dir*D, S1=S0+Dir*5.5;
            Stroke(S0.X,S0.Y,S1.X,S1.Y,3.4f,Opacity(ScrimDark,.88f));
            Stroke(S0.X,S0.Y,S1.X,S1.Y,2.0f,DashCol);
        }
    }

    // Subtle building dots on map
    for(const auto& St:G.buildings)
    {
        const auto Pt=Project(St.pos);
        const FLinearColor DotCol=St.kind==ocean::Hut?Mint:(St.kind==ocean::Raft?Gold:Flame);
        Rect(Pt.X-4,Pt.Y-4,8,8,ScrimDark);
        Rect(Pt.X-2.5f,Pt.Y-2.5f,5,5,DotCol);
    }

    // Waypoint pills with crisp SVG diamond icon on pinned target + greedy anti-overlap nudging
    TArray<FBox2D> PlacedPills;
    // Reserve space around player arrow so nearby structures don't cover ▲
    PlacedPills.Add(FBox2D(Here-FVector2D(15.,15.),Here+FVector2D(15.,15.)));
    for(int32 I=0;I<Total;++I)
    {
        const auto& Wp=Snap.Waypoints[I];
        const bool IsIsland=(I==2 || I==3);
        const bool IsFocus=(I==FocusIdx);
        if(Mini && !IsFocus && !IsIsland && !Wp.bPinned) continue;

        const bool ShowName=Mini || IsIsland;
        const FString Tag=ShowName ? Wp.Name : FString::FromInt(I+1);
        const float FontSz=Mini?14.f:15.f;
        const float IconSpace=Wp.bPinned?15.f:0.f;
        const float PillW=FMath::Clamp(MeasureText(Tag,FontSz,IsFocus)+18.f+IconSpace,28.f,184.f);
        const float PillH=26.f;

        const FVector2D BasePt=Project(Wp.WorldPos);
        static const FVector2D Offsets[]={
            {0.,0.}, {0.,26.}, {0.,-26.}, {30.,0.}, {-30.,0.},
            {30.,24.}, {-30.,24.}, {30.,-24.}, {-30.,-24.}, {0.,52.}
        };
        FVector2D ChosenPt=BasePt;
        for(const FVector2D& Off:Offsets)
        {
            FVector2D Cand=BasePt+Off;
            Cand.X=FMath::Clamp(Cand.X,double(X+PillW*.5f+6.f),double(X+W-PillW*.5f-6.f));
            Cand.Y=FMath::Clamp(Cand.Y,double(Y+PillH*.5f+6.f),double(Y+H-PillH*.5f-22.f));
            const FBox2D Box(Cand-FVector2D(PillW*.5f+2.f,PillH*.5f+2.f),Cand+FVector2D(PillW*.5f+2.f,PillH*.5f+2.f));
            bool bOverlap=false;
            for(const FBox2D& Prev:PlacedPills)
            {
                if(Box.Intersect(Prev)) { bOverlap=true; break; }
            }
            if(!bOverlap) { ChosenPt=Cand; PlacedPills.Add(Box); break; }
            ChosenPt=Cand;
        }

        const float BX=float(ChosenPt.X)-PillW*.5f;
        const float BY=float(ChosenPt.Y)-PillH*.5f;
        const bool Hov=IsHovered(BX,BY,PillW,PillH);
        AddHit(BX,BY,PillW,PillH,Mini?EHitKind::OpenChartWithWaypoint:EHitKind::SelectWaypoint,I);

        const FLinearColor Fill=Hov?TileActive:Hex(0x06,0x19,0x18,0xE0);
        const FLinearColor Edge=(IsFocus || Hov)?Gold:(Wp.bPinned?Mint:Opacity(LineStroke,.85f));
        const FLinearColor TextCol=(IsFocus || Hov)?Gold:(Wp.bPinned?Mint:Cream);
        Rounded(BX,BY,PillW,PillH,6,Fill,Edge);
        if(Wp.bPinned)
        {
            const float TextW=FMath::Min(PillW-24.f,MeasureText(Tag,FontSz,IsFocus || Wp.bPinned));
            const float StartX=float(ChosenPt.X)-(14.f+TextW)*.5f;
            HubIcon(HIcon::Diamond,StartX,float(ChosenPt.Y)-5.f,10.f,10.f,TextCol);
            Label(Tag,StartX+14.f,float(ChosenPt.Y),FontSz,TextCol,false,PillW-22.f,IsFocus || Wp.bPinned);
        }
        else
        {
            Label(Tag,float(ChosenPt.X),float(ChosenPt.Y),FontSz,TextCol,true,PillW-8.f,IsFocus);
        }
    }

    // Player heading arrow ▲ drawn last on top
    const auto Face=ocean::dir(G.yaw);
    const FVector2D Forward(Face.y,-Face.x), Lateral(Face.x,Face.y);
    Art(28,Here.X-11,Here.Y-11,22,22,Opacity(ScrimDark,.88f));
    const FVector2D PlayerPixel=FVector2D(OriginX,OriginY)+Here*ScaleUI;
    for(int Side:{-1,1})
    {
        FCanvasTriangleItem Arrow(PlayerPixel+Forward*(9.5*ScaleUI),
            PlayerPixel+(-Forward*6.5+Lateral*(6.5*Side))*ScaleUI,PlayerPixel-Forward*(2.5*ScaleUI),GWhiteTexture);
        Arrow.SetColor(Side==1?Cream:MutedText);
        Canvas->DrawItem(Arrow);
    }

    // North indicator ↑ B and 100 m metric scale bar
    LabelRight(TEXT("↑ B"),X+W-16,Y+24,14,Cream,60,true);
    const float ScaleBarW=FMath::Clamp(float(Spacing),34.f,120.f);
    Rect(X+18,Y+H-16,ScaleBarW,2,Cream);
    Label(TEXT("100 m"),X+18,Y+H-29,14,Cream,false,90);
}

void AOceanHUD::Help(const AOceanPawn& P,const FOceanHubSnapshot& Snap)
{
    constexpr float LY=118.f, LH=680.f;
    // ===================== LEFT CARD: SỔ TAY ĐIỀU KHIỂN =====================
    constexpr float LX=64.f, LW=708.f;
    GlassPanel(LX,LY,LW,LH,.88f,false);
    Label(TEXT("Sổ tay điều khiển"),LX+28,LY+38,26,Cream,false,420,true);
    Label(TEXT("Phím điều khiển trong game gốc"),LX+28,LY+68,15,MutedText,false,420);

    auto Group=[&](float Y,const FString& Title)
    {
        Rect(LX+28,Y-18,LW-56,1,LineStroke);
        Label(Title,LX+28,Y,13,Gold,false,LW-56,true);
    };
    auto BindRow=[&](float Y,const FString& KeysText,const FString& Desc)
    {
        Key(KeysText,LX+28,Y,154,.94f);
        Label(Desc,LX+198,Y,16,Cream,false,LW-226);
    };

    Group(LY+112,TEXT("DI CHUYỂN VÀ SINH TỒN"));
    BindRow(LY+146,TEXT("W A S D · Chuột"),TEXT("Di chuyển và quan sát"));
    BindRow(LY+182,TEXT("Shift · Space · Ctrl"),TEXT("Chạy, nhảy và lặn"));
    BindRow(LY+218,TEXT("E · Chuột trái"),TEXT("Nhặt, nướng, chặt cây và săn bắt"));
    BindRow(LY+254,TEXT("1–6 · Cuộn chuột"),TEXT("Chọn vật dụng nhanh"));
    BindRow(LY+290,TEXT("Q · Chuột phải"),TEXT("Cất vật dụng hoặc đóng Hub"));

    Group(LY+342,TEXT("CHẾ TẠO VÀ KHÁM PHÁ"));
    BindRow(LY+376,TEXT("I · Tab · B"),TEXT("Tổng quan, túi đồ và xây dựng"));
    BindRow(LY+412,TEXT("M · H · P / Esc"),TEXT("Hải đồ, sổ tay và tạm dừng"));
    BindRow(LY+448,TEXT("W/S · E · R"),TEXT("Chọn, ghim và bỏ ghim điểm đến"));
    BindRow(LY+484,TEXT("R · Chuột trái"),TEXT("Xoay 30° và đặt công trình"));

    Group(LY+536,TEXT("BÈ GỖ VÀ MÁY QUAY"));
    BindRow(LY+570,TEXT("W/S · A/D · E"),TEXT("Tiến lùi, lái và lên xuống bè"));
    BindRow(LY+606,TEXT("V · Alt + Chuột"),TEXT("Đổi góc nhìn và xoay máy quay"));
    BindRow(LY+642,TEXT("F · J · F6"),TEXT("Xem vật, đội nón và đổi chế độ HUD"));

    // ===================== RIGHT CARD: CÀI ĐẶT NHANH =====================
    constexpr float RX=804.f, RW=732.f;
    GlassPanel(RX,LY,RW,LH,.88f,false);
    Label(TEXT("Cài đặt nhanh"),RX+28,LY+38,26,Cream,false,420,true);
    Label(TEXT("Áp dụng trực tiếp lên engine · Lưu riêng cài đặt máy"),RX+28,LY+68,15,MutedText,false,660);
    Rect(RX+28,LY+94,RW-56,1,LineStroke);

    const float InnerW=RW-56.f;
    const float Gap=10.f;

    // 1. Graphics F7
    Label(TEXT("ĐỒ HỌA · F7"),RX+28,LY+118,13,Gold,false,300,true);
    const float W3=(InnerW-2.f*Gap)/3.f;
    for(int32 Q=0;Q<3;++Q)
        ActionButton(RX+28+Q*(W3+Gap),LY+136,W3,42,FOceanHubAdapter::QualityLabel(Q),TEXT(""),EHitKind::SetQuality,Q,false,Snap.Settings.QualityPreset==Q);
    Label(FOceanHubAdapter::QualityDetail(Snap.Settings.QualityPreset),RX+28,LY+192,13,MutedText,false,InnerW);

    // 2. Camera V
    Label(TEXT("GÓC NHÌN · V"),RX+28,LY+224,13,Gold,false,300,true);
    const float W2=(InnerW-Gap)*.5f;
    ActionButton(RX+28,LY+242,W2,42,TEXT("Ngôi thứ nhất"),TEXT(""),EHitKind::SetThirdPerson,0,false,!Snap.Settings.bThirdPerson);
    ActionButton(RX+28+W2+Gap,LY+242,W2,42,TEXT("Ngôi thứ ba"),TEXT(""),EHitKind::SetThirdPerson,1,false,Snap.Settings.bThirdPerson);

    // 3. Hat J
    Label(TEXT("TRANG PHỤC · J"),RX+28,LY+308,13,Gold,false,300,true);
    ActionButton(RX+28,LY+326,W2,42,TEXT("Cất nón"),TEXT(""),EHitKind::SetHat,0,false,!Snap.Settings.bWearHat);
    ActionButton(RX+28+W2+Gap,LY+326,W2,42,TEXT("Đội nón"),TEXT(""),EHitKind::SetHat,1,false,Snap.Settings.bWearHat);

    // 4. FPS F3
    Label(TEXT("THÔNG SỐ · F3"),RX+28,LY+392,13,Gold,false,300,true);
    ActionButton(RX+28,LY+410,W2,42,TEXT("Tắt FPS"),TEXT(""),EHitKind::SetStats,0,false,!Snap.Settings.bShowStats);
    ActionButton(RX+28+W2+Gap,LY+410,W2,42,TEXT("Hiện FPS"),TEXT(""),EHitKind::SetStats,1,false,Snap.Settings.bShowStats);

    // 5. HUD F6
    Label(TEXT("GIAO DIỆN · F6"),RX+28,LY+476,13,Gold,false,300,true);
    const TCHAR* FrameNames[]={TEXT("Đầy đủ"),TEXT("Ẩn HUD"),TEXT("Điện ảnh")};
    for(int32 F=0;F<3;++F)
        ActionButton(RX+28+F*(W3+Gap),LY+494,W3,42,FrameNames[F],TEXT(""),EHitKind::SetFraming,F,false,int32(Snap.Settings.FramingMode)==F);

    // Save & Load Run Slot
    Rect(RX+28,LY+560,InnerW,1,LineStroke);
    ActionButton(RX+28,LY+580,W2,50,TEXT("Lưu hành trình"),TEXT("F5"),EHitKind::SaveRun,0,true,false,false);
    ActionButton(RX+28+W2+Gap,LY+580,W2,50,TEXT("Tải bản lưu"),TEXT("F9"),EHitKind::LoadRun,0,false,false,false);
    Label(Snap.bHasSave?TEXT("Đã có bản lưu trên máy · F5 sẽ ghi đè ô lưu hiện tại."):TEXT("Chưa có bản lưu hành trình trên máy."),
          RX+28,LY+648,14,Snap.bHasSave?Gold:MutedText,false,InnerW);
}

void AOceanHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* PC=GetOwningPlayerController();
    auto* P=PC?Cast<AOceanPawn>(PC->GetPawn()):nullptr;
    if(!Canvas || !GEngine || !P || !Canvas->SizeY || !Canvas->SizeX) return;

    ScaleUI=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    OriginX=(Canvas->SizeX-1600.f*ScaleUI)*.5f;
    OriginY=(Canvas->SizeY-900.f*ScaleUI)*.5f;

    HitBoxes.Reset();
    bPointerActive=false;
    if(P->Screen()!=EOceanScreen::Game && PC && PC->bShowMouseCursor)
    {
        float MX=0.f, MY=0.f;
        if(PC->GetMousePosition(MX,MY))
        {
            CursorX=(MX-OriginX)/ScaleUI;
            CursorY=(MY-OriginY)/ScaleUI;
            bPointerActive=true;
        }
    }

    if(P->Screen()==EOceanScreen::Game && P->CleanView())
    {
        if(P->State().diving()) DrawRect(FLinearColor(0,.16f,.28f,.36f),0,0,Canvas->SizeX,Canvas->SizeY);
        return;
    }

    const auto& G=P->State();
    const bool HasNotice=G.ttl>0 && !G.notice.empty();
    const bool IsHubScreen=(P->Screen()==EOceanScreen::Hub || P->Screen()==EOceanScreen::Bag ||
        P->Screen()==EOceanScreen::Build || P->Screen()==EOceanScreen::Map || P->Screen()==EOceanScreen::Help);

    if(IsHubScreen)
    {
        const FOceanHubSnapshot Snap=FOceanHubAdapter::ReadSnapshot(*P);
        Header(*P,Snap);
        MenuFooter(*P,Snap,!HasNotice || P->Screen()==EOceanScreen::Hub);
        switch(P->Screen())
        {
            case EOceanScreen::Hub:   Hub(*P,Snap); break;
            case EOceanScreen::Bag:   Backpack(*P,Snap); break;
            case EOceanScreen::Build: BuildScreen(*P,Snap); break;
            case EOceanScreen::Map:   Chart(*P,Snap); break;
            case EOceanScreen::Help:  Help(*P,Snap); break;
            default: break;
        }
    }
    else if(P->Screen()==EOceanScreen::Game)
    {
        InGame(*P);
    }
    else
    {
        Front(*P);
    }

    if(P->ShowStats())
    {
        const float FpsVal=FMath::Max(1.f,P->FrameRate());
        const float MsVal=1000.f/FpsVal;
        const FLinearColor FpsCol=FpsVal>=30.f?Mint:(FpsVal>=22.f?Gold:DangerRed);
        if(P->Screen()==EOceanScreen::Game)
        {
            Rounded(1316,104,242,26,6,Opacity(GlassBg,.86f),Opacity(FpsCol,.48f));
            Label(FString::Printf(TEXT("%d FPS · %.1f ms · %s"),int32(FMath::RoundToInt(FpsVal)),MsVal,*UpperLabel(FOceanHubAdapter::QualityLabel(P->QualityLevel()))),
                  1437,117,13,FpsCol,true,230,true);
        }
        else
        {
            Label(FString::Printf(TEXT("%d FPS · %.1f ms"),int32(FMath::RoundToInt(FpsVal)),MsVal),1056,862,15,FpsCol,true,180,true);
        }
    }

    if(HasNotice)
    {
        const float Alpha=FMath::Clamp(float(G.ttl)*1.5f,0.f,1.f);
        const float Y=(P->Screen()==EOceanScreen::Game)?672.f:804.f;
        const FString NoticeStr=Utf(G.notice);
        const float TW=FMath::Clamp(MeasureText(NoticeStr,17.f,true)+44.f,240.f,600.f);
        const float TH=40.f;
        Rounded(800.f-TW*.5f,Y-TH*.5f,TW,TH,10,Opacity(ToastBg,Alpha),Opacity(Gold,.52f*Alpha));
        Label(NoticeStr,800,Y,17,Opacity(Gold,Alpha),true,TW-28.f,true);
    }
}
