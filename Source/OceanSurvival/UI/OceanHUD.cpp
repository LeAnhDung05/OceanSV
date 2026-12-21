#include "OceanHUD.h"
#include "../Core/Stream.h"
#include "../Core/Weather.h"
#include "../Gameplay/OceanPawn.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

namespace
{
const FLinearColor White(.97f,.97f,.88f);
const FLinearColor Teal(.2f,.89f,.79f);
const FLinearColor Faded(.54f,.7f,.71f);
const FLinearColor Brass(1,.65f,.21f);
const FLinearColor Red(1,.22f,.13f);
const FLinearColor Ink(.005f,.026f,.037f,.94f);
const FLinearColor Rule(.32f,.59f,.65f,.32f);


FString Utf(const std::string& Value) { return FString(UTF8_TO_TCHAR(Value.c_str())); }
// Derive the navigational chart from the same shelf, inlets and dry land
// as the player and raft. Bake relief once at startup, never on the HUD tick.
UTexture2D* TerrainChart()
{
    constexpr int32 Size=1024;
    TArray<FColor> Pixels;
    Pixels.SetNumUninitialized(Size*Size);
    for(int32 Row=0;Row<Size;++Row)
        for(int32 Col=0;Col<Size;++Col)
        {
            const ocean::V P{1000.-(Row+.5)*2000./Size,(Col+.5)*2000./Size-1000.};
            const double Z=ocean::terrain(P);
            auto Blend=[](FLinearColor A,FLinearColor B,double T)
            {
                return FMath::Lerp(A,B,float(std::clamp(T,0.,1.)));
            };
            FLinearColor C=Blend({.004,.04,.065},{.063,.39,.414},1.+Z/17.);
            C=Blend(C,{.58,.826,.681},(Z+3.3)/3.28);
            if(Z>0.)
            {
                C=Blend({.95,.801,.444},{.014,.128,.089},(Z-1.1)/3.4);
                C=Blend(C,{.46,.57,.395},(Z-8.)/74.);
                double Sunward=ocean::terrain(P+ocean::V{1.,-1.})-Z;
                C*=float(.93-.46*std::tanh(Sunward*.62));
                if(creek::bank(P)<.02) C=FLinearColor(.04,.416,.45);
            }
            // Survey contours at 8 m on land and 2 m in the shallows.
            const double Level=Z>0?Z/8.:Z/2.;
            const double Band=std::abs(Level-std::round(Level));
            if(Z>3.) C*=float(1.-.27*(1.-creek::ease(.01,.107,Band)));
            if(Z<-.8 && Z>-16.) C*=float(1.+.18*(1.-creek::ease(.01,.117,Band)));
            if(Row%51==0 || Col%51==0) C*=1.31f;
            C.A=1;
            Pixels[Row*Size+Col]=C.ToFColor(true);
        }
    UTexture2D* Result=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8,NAME_None,
        TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)));
    if(Result) Result->UpdateResource();
    return Result;
}

FString TimeLabel(const ocean::Game& G)
{
    int Minutes=int(G.hour()*60);
    return FString::Printf(TEXT("NGÀY  %02d      %02d:%02d"),G.day(),Minutes/60,Minutes%60);
}
}

void AOceanHUD::BeginPlay()
{
    Super::BeginPlay();
    const FString Art=FPaths::ProjectContentDir()/TEXT("Art");
    WorldChart=TerrainChart();
    if(!WorldChart) WorldChart=FImageUtils::ImportFileAsTexture2D(Art/TEXT("chart.png"));
    ArtSheet=FImageUtils::ImportFileAsTexture2D(Art/TEXT("Interface12.png"));
    Camp=FImageUtils::ImportFileAsTexture2D(Art/TEXT("camp.jpg"));
    Storm=FImageUtils::ImportFileAsTexture2D(Art/TEXT("storm.jpg"));
}

void AOceanHUD::Rect(float X,float Y,float W,float H,FLinearColor Tint)
{
    DrawRect(Tint,OriginX+X*ScaleUI,OriginY+Y*ScaleUI,W*ScaleUI,H*ScaleUI);
}

void AOceanHUD::Stroke(float X,float Y,float X2,float Y2,float Width,FLinearColor Tint)
{
    DrawLine(OriginX+X*ScaleUI,OriginY+Y*ScaleUI,OriginX+X2*ScaleUI,OriginY+Y2*ScaleUI,Tint,Width*ScaleUI);
}

void AOceanHUD::Label(const FString& Text,float X,float Y,float Size,FLinearColor Tint,bool Center,float MaxWidth)
{
    if(Text.IsEmpty()) return;
    // Render glyphs at native viewport resolution. Scaling the engine's
    // small cached glyphs to a title size loses the Vietnamese diacritics.
    struct FHUDLine final : FCanvasTextItem
    {
        using FCanvasTextItem::FCanvasTextItem;
        using FCanvasTextItem::GetTextSize;
    };
    const float Pixels=Size*ScaleUI;
    static const FName Bold(TEXT("Bold")), Regular(TEXT("Regular"));
    const FSlateFontInfo Face(GEngine->GetLargeFont(),FMath::Max(6.f,FMath::RoundToFloat(Pixels*.637f)),
                              Size>=25.f?Bold:Regular);
    FHUDLine Line(FVector2D(FMath::RoundToFloat(OriginX+X*ScaleUI),FMath::RoundToFloat(OriginY+Y*ScaleUI)),
                  FText::AsCultureInvariant(Text),Face,Tint);
    const FVector2D Extent=Line.GetTextSize(1.f);
    const double Fit=FMath::Min(1.,MaxWidth*ScaleUI/FMath::Max(1.,Extent.X));
    Line.Scale=FVector2D(Fit,Fit);
    Line.bCentreX=Center;
    Line.bCentreY=true;
    Line.EnableShadow(FLinearColor(0,0,0,.49f*Tint.A),FVector2D(0,Size>=60.f?2:1));
    Canvas->DrawItem(Line);
}

void AOceanHUD::Picture(UTexture2D* Image)
{
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    DrawRect(Ink,0,0,W,H);
    if(Image)
    {
        float Zoom=FMath::Max(W/Image->GetSizeX(),H/Image->GetSizeY());
        FVector2D Size(Zoom*Image->GetSizeX(),Zoom*Image->GetSizeY());
        Canvas->K2_DrawTexture(Image,(FVector2D(W,H)-Size)*.5,Size,FVector2D(0,0),FVector2D(1,1),
                               FLinearColor::White,BLEND_Opaque,0,FVector2D(.5,.5));
    }
    for(int I=0;I<120;I++)
    {
        float Alpha=.13f+.79f*FMath::Pow(1-I/120.f,2.f);
        DrawRect(FLinearColor(.001f,.012f,.023f,Alpha),I*W/120,0,W/120+.5f,H);
    }
}

namespace
{
const FLinearColor Gold(1.f,.696f,.271f);
const FLinearColor Mint(.254f,.95f,.752f);
const FLinearColor Coal(.004f,.012f,.014f,.87f);
const FLinearColor Cloud(.67f,.77f,.732f);
const FLinearColor Salt(1.f,.973f,.866f);
const FLinearColor MistLine(.78f,.89f,.82f,.25f);

int ItemIcon(ocean::Item Item)
{
    return Item==ocean::Cleaver ? 39 : int(Item);
}

FString QualityLabel(int32 Level)
{
    switch(Level)
    {
        case 0: return TEXT("Hiệu năng");
        case 2: return TEXT("Điện ảnh");
        default: return TEXT("Cân bằng");
    }
}

FString UpperLabel(const FString& Source)
{
    return FText::AsCultureInvariant(Source).ToUpper().ToString();
}

FString Area(const ocean::Game& G)
{
    const int K=ocean::islandAt(G.pos);
    return K<0?TEXT("Biển khơi"):Utf(ocean::islands[K].name);
}
int SkyIcon(const ocean::Game& G)
{
    auto Sky=ocean::climate(G.time);
    return Sky.rain>.09?20:Sky.cloud>.41?19:(G.hour()<6 || G.hour()>18?34:18);
}
FString Conditions(const ocean::Game& G)
{
    switch(SkyIcon(G))
    {
        case 20: return TEXT("Mưa rào");
        case 19: return TEXT("Nhiều mây");
        case 34: return TEXT("Đêm trên biển");
        default: return TEXT("Trời nắng");
    }
}
ocean::V WaypointAt(int Index)
{
    if(Index==0) return creek::center(112.);
    if(Index==1) return ocean::spawnPoint();
    return ocean::islands[Index-1].center;
}
FString MarkLabel(int Index)
{
    if(Index==0) return TEXT("Thác Mây");
    if(Index==1) return TEXT("Bãi khởi hành");
    return Utf(ocean::islands[Index-1].name);
}
int Journey(const ocean::Game& G)
{
    const bool Goals[]={G.ateFruit,G.bag[ocean::Axe]>0,G.has(ocean::Fire),G.bag[ocean::Spear]>0,
        G.fished,G.cooked,G.bag[ocean::Hammer]>0,G.has(ocean::Hut),G.has(ocean::Raft),G.landed,G.visited==7};
    for(int I=0;I<11;++I) if(!Goals[I]) return I;
    return 11;
}
FString Mission(const ocean::Game& G)
{
    if(!G.ateFruit) return TEXT("Tìm thức ăn");
    if(!G.bag[ocean::Axe]) return TEXT("Làm rìu đá");
    if(!G.has(ocean::Fire)) return TEXT("Dựng lửa trại");
    if(!G.bag[ocean::Spear]) return TEXT("Chế tạo giáo");
    if(!G.fished) return TEXT("Săn cá ven bờ");
    if(!G.cooked) return TEXT("Nướng hải sản");
    if(!G.bag[ocean::Hammer]) return TEXT("Chế tạo búa");
    if(!G.has(ocean::Hut)) return TEXT("Dựng nơi trú ẩn");
    if(!G.has(ocean::Raft)) return TEXT("Đóng bè vượt biển");
    return G.visited==7?TEXT("Tự do khám phá"):TEXT("Tìm đảo mới");
}
}

void AOceanHUD::Art(int32 Icon,float X,float Y,float W,float H,FLinearColor Color)
{
    if(!ArtSheet) return;
    // Sample inside half a texel at each atlas boundary.
    const double D=.65/192.;
    Canvas->K2_DrawTexture(ArtSheet,FVector2D(OriginX+X*ScaleUI,OriginY+Y*ScaleUI),FVector2D(W*ScaleUI,H*ScaleUI),
        FVector2D(((Icon%8)+D)/8.,((Icon/8)+D)/5.),FVector2D((1.-2*D)/8.,(1.-2*D)/5.),
        Color,BLEND_Translucent,0,FVector2D(.5,.5));
}

void AOceanHUD::Dial(float X,float Y,float Radius,float Width,float Percent,FLinearColor Color,float Start,float Range)
{
    const double Arc=FMath::Clamp(Percent,0.f,100.f)*Range*.01;
    if(Arc<=0.) return;
    int Count=FMath::CeilToInt(Arc/4.);
    TArray<FCanvasUVTri> Mesh;
    Mesh.Reserve(Count*2);
    auto Point=[&](double Angle,float R)
    {
        double A=Angle*ocean::tau/360.;
        return FVector2D(OriginX+(X+R*std::cos(A))*ScaleUI,OriginY+(Y+R*std::sin(A))*ScaleUI);
    };
    auto Add=[&](FVector2D A,FVector2D B,FVector2D C)
    {
        auto& Tri=Mesh.AddDefaulted_GetRef();
        Tri.V0_Pos=A; Tri.V1_Pos=B; Tri.V2_Pos=C;
        Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Color;
    };
    auto A=Point(Start,Radius),B=Point(Start,Radius-Width);
    for(int I=1;I<=Count;++I)
    {
        const double T=Start+Arc*I/Count;
        auto C=Point(T,Radius),D=Point(T,Radius-Width);
        Add(A,C,B); Add(B,C,D);
        A=C; B=D;
    }
    Canvas->K2_DrawTriangle(nullptr,MoveTemp(Mesh));
}

void AOceanHUD::GlassPanel(float X,float Y,float W,float H,float Alpha,bool GoldTop)
{
    // Frosted-glass ocean slate card with crisp hairline frame and optional gold top bar
    Rect(X,Y,W,H,FLinearColor(.006f,.019f,.025f,Alpha));
    Rect(X,Y,W,1.2f,GoldTop?FLinearColor(1.f,.71f,.29f,.82f):FLinearColor(.74f,.88f,.85f,.24f));
    Rect(X,Y+H-1,W,1,FLinearColor(.68f,.84f,.82f,.16f));
    Rect(X,Y,1,H,FLinearColor(.68f,.84f,.82f,.16f));
    Rect(X+W-1,Y,1,H,FLinearColor(.68f,.84f,.82f,.16f));
}

void AOceanHUD::Key(const FString& Name,float X,float Y,float Width,float Alpha)
{
    Rect(X,Y-12,Width,24,FLinearColor(.032f,.068f,.076f,.86f*Alpha));
    Rect(X,Y+11,Width,1,FLinearColor(.74f,.86f,.82f,.48f*Alpha));
    FLinearColor TextTint=Salt;
    TextTint.A*=Alpha;
    Label(Name,X+Width*.5f,Y,15,TextTint,true,Width-5);
}

void AOceanHUD::Vitals(const AOceanPawn& P,float X,float Y)
{
    // Spec Ch.2 Minimalist "HUD Tho": thin colored arcs, hide numeric % by default,
    // reveal numbers & gentle pulse only when below 30%, breathe softly when all vitals are healthy.
    const auto& G=P.State();
    const double V[]={G.health,G.water,G.food,G.energy,G.oxygen};
    const FLinearColor C[]={{1,.26f,.20f},{.18f,.74f,1},{1,.69f,.22f},{.26f,.92f,.64f},White};
    const bool ShowOxy=G.oxygen<99.9 || G.swimming;
    const bool AllCalm=G.health>=75 && G.water>=75 && G.food>=75 && G.energy>=75 && !ShowOxy;
    const float Pulse=.68f+.32f*FMath::Sin(float(G.time*6.2));
    for(int I=0;I<4+ShowOxy;++I)
    {
        const float L=X+I*58;
        const bool Low=V[I]<30.;
        const float Alpha=Low?1.f:(AllCalm?.72f:.90f);
        FLinearColor Tint=Low?FLinearColor(1.f,.22f,.16f,Pulse):C[I];
        if(!Low) Tint.A=Alpha;
        Art(28,L-24,Y-24,48,48,FLinearColor(.004f,.015f,.020f,.52f*Alpha));
        Dial(L,Y,21.5f,2.5f,100,FLinearColor(.65f,.80f,.78f,.18f*Alpha),122,296);
        Dial(L,Y,21.5f,2.7f,V[I],Tint,122,296);
        FLinearColor IconTint=Low?FLinearColor(1.f,.85f,.75f,1.f):FLinearColor(1.f,.97f,.88f,Alpha);
        Art(I+12,L-10,Y-11,20,20,IconTint);
        if(Low)
        {
            Label(FString::FromInt(FMath::CeilToInt(V[I])),L,Y+29,15,Tint,true);
        }
    }
}

void AOceanHUD::Front(const AOceanPawn& P)
{
    const bool First=P.Screen()==EOceanScreen::Title;
    const bool Lost=P.Screen()==EOceanScreen::Death;
    if(!First) Picture(Lost?Storm.Get():Camp.Get());
    const float Pad=OriginX/ScaleUI;
    Art(29,-Pad,0,1020+Pad,900,FLinearColor(.001,.009,.012,.94));
    Art(30,-Pad,690,1600+2*Pad,210,FLinearColor(.001,.007,.011,.66));
    Art(25,88,67,45,45,Gold);
    Label(First?TEXT("B E Y O N D   T H E   H O R I Z O N"):TimeLabel(P.State()),154,91,21,Salt);
    if(First)
    {
        Label(TEXT("OCEAN"),85,262,133,Salt,false,518);
        Label(TEXT("SURVIVAL"),85,370,133,Salt,false,602);
        Rect(92,459,67,3,Gold);
        Label(TEXT("Q U Ầ N   Đ Ả O    /    B Ì N H   M I N H"),180,459,20,Gold);
    }
    else
    {
        Label(Lost?TEXT("GỤC NGÃ"):TEXT("TẠM DỪNG"),88,296,90,Salt);
        Label(Lost?TEXT("Trở lại nơi trú ẩn hoặc bãi biển đầu tiên."):Utf(P.State().objective()),94,394,27,Faded,false,780);
    }
    auto Action=[&](float Y,const FString& Code,const FString& Text,bool Primary)
    {
        if(Primary) { Art(29,90,Y-30,489,60,FLinearColor(.22,.139,.041,.82)); Rect(90,Y-30,4,60,Gold); }
        Label(Text,119,Y,29,Primary?Gold:White);
        Key(Code,403,Y,76);
    };
    Action(561,TEXT("ENTER"),First?TEXT("Hành trình mới"):(Lost?TEXT("Hồi sinh"):TEXT("Tiếp tục")),true);
    if(First)
    {
        if(P.CanContinue()) Action(625,TEXT("C"),TEXT("Tiếp tục"),false);
        Action(P.CanContinue()?689:625,TEXT("Q"),TEXT("Thoát"),false);
    }
    else if(Lost)
    {
        if(P.CanContinue()) Action(625,TEXT("F9"),TEXT("Tải bản lưu"),false);
    }
    else
    {
        Action(625,TEXT("F5 / F9"),TEXT("Lưu / Tải"),false);
        Action(689,TEXT("Q"),TEXT("Lưu và thoát"),false);
    }
    Label(FString::Printf(TEXT("V 1.6.0     /     UE 5.9 PHOTOREAL     /     %s (F7)"),*UpperLabel(QualityLabel(P.QualityLevel()))),90,838,18,Cloud);
    if(First)
    {
        Art(17,1311,820,32,32,Gold);
        Label(TEXT("ĐẢO BÌNH MINH"),1353,837,21,Salt);
    }
}

void AOceanHUD::InGame(const AOceanPawn& P)
{
    const auto& G=P.State();
    if(G.diving()) DrawRect(FLinearColor(0,.17f,.28f,.39f),0,0,Canvas->SizeX,Canvas->SizeY);
    const float Pad=OriginX/ScaleUI;
    // Ultra-light top/bottom breath vignette — frees >80% of the viewport for the tropical scenery
    Art(37,-Pad,0,1600+2*Pad,118,FLinearColor(.001f,.008f,.011f,.34f));
    Art(30,-Pad,748,1600+2*Pad,152,FLinearColor(.001f,.006f,.010f,.38f));

    // Contextual Top-Left Area Banner: fades in for 3.5s when entering an island/zone, then fades clean
    const float AreaAlpha=FMath::Clamp(P.AreaBannerAlpha()/.85f,0.f,1.f);
    if(AreaAlpha>.01f)
    {
        FLinearColor GCol=Gold; GCol.A*=AreaAlpha;
        FLinearColor SCol=Salt; SCol.A*=AreaAlpha;
        FLinearColor CCol=Cloud; CCol.A*=AreaAlpha;
        Art(17,44,34,26,26,GCol);
        Label(UpperLabel(Area(G)),78,46,21,SCol);
        Art(SkyIcon(G),78,66,17,17,CCol);
        Label(TimeLabel(G),102,75,15,CCol);
    }

    // Slim Minimalist Compass (Top-Center)
    const TCHAR* Bearings[]={TEXT("B"),TEXT("ĐB"),TEXT("Đ"),TEXT("ĐN"),TEXT("N"),TEXT("TN"),TEXT("T"),TEXT("TB")};
    double Heading=std::remainder(P.CameraHeading()*360/ocean::tau,360.);
    Art(31,580,44,440,1,FLinearColor(1,1,1,.42f));
    for(int I=-42;I<=42;I++)
    {
        double D=I*5.-Heading;
        if(std::abs(D)>42.) continue;
        float X=800+float(D*5.05);
        bool Major=I%9==0;
        const auto T=FLinearColor(1,.98,.90,FMath::Clamp(float(1.45-.033*std::abs(D)),.08f,.88f));
        Rect(X,Major?39:42,Major?1.5f:1.f,Major?11:5,T);
        if(Major) Label(Bearings[(I/9+8)%8],X,26,16,T,true);
    }
    Art(25,794,54,12,12,Gold);
    Label(FString::Printf(TEXT("%03d°"),(int(std::round(Heading))+360)%360),800,74,14,FLinearColor(1,.97f,.88f,.78f),true);

    const int Pin=P.PinnedMark();
    if(Pin>=0)
    {
        const auto Delta=WaypointAt(Pin)-G.pos;
        const double D=std::remainder(std::atan2(Delta.y,Delta.x)*360./ocean::tau-Heading,360.);
        const float X=800+FMath::Clamp(float(D),-40.f,40.f)*5.05f;
        Art(28,X-10,34,20,20,FLinearColor(.004f,.015f,.020f,.72f));
        Art(17,X-7,36,14,15,Gold);
        const FString Direction=D<-40.?TEXT("‹ "):D>40.?TEXT("› "):TEXT("");
        const FString Distance=Delta.len()<5.?TEXT("Đã tới"):FString::Printf(TEXT("%d m"),int32(FMath::RoundToInt(Delta.len())));
        Art(31,648,88,304,30,FLinearColor(.004f,.018f,.024f,.64f));
        Label(Direction+MarkLabel(Pin)+TEXT("  ·  ")+Distance,800,103,16,Gold,true,270);
    }

    // Compact Minimalist Objective Pill (Top-Right — slim & translucent)
    const int Completed=Journey(G);
    GlassPanel(1214,24,344,68,.50f,false);
    Rect(1555,34,3,48,Gold);
    for(int I=0;I<11;++I)
        Rect(1234+I*27,82,22,2,I<Completed?Gold:FLinearColor(.78f,.89f,.84f,.18f));
    Label(UpperLabel(Mission(G)),1386,44,17,Gold,true,310);
    Label(Utf(G.objective()),1386,66,14,FLinearColor(1,.98f,.90f,.86f),true,316);

    if(!P.FreeLookActive())
    {
        Art(28,797,447,6,6,FLinearColor(0,0,0,.42f));
        Art(28,798.5f,448.5f,3,3,FLinearColor(1,.98f,.92f,.88f));
    }
    auto Target=P.FreeLookActive()?std::string("Thả Alt để tiếp tục tương tác"):G.prompt();
    if(!Target.empty())
    {
        Art(31,514,522,572,38,FLinearColor(.005f,.018f,.024f,.72f));
        Label(Utf(Target),800,541,19,Salt,true,496);
    }

    // Slim breathing vitals (Bottom-Left)
    Vitals(P,68,826);

    // 6-Slot Frosted-Glass Minimalist Hotbar (Bottom-Center, zero thick boxes, luminous golden active underline)
    constexpr int SlotCount=6;
    const float SlotW=62.f, SlotGap=10.f;
    const float BarW=SlotCount*SlotW+(SlotCount-1)*SlotGap;
    const float BarX=800.f-BarW*.5f;
    for(int I=0;I<SlotCount;++I)
    {
        auto Item=ocean::slots[I];
        const bool On=G.held==Item;
        const bool Has=G.bag[Item]>0;
        const float X=BarX+I*(SlotW+SlotGap);
        const float Y=796.f;
        // Frameless frosted glass pill with subtle warm glow when active
        Art(32,X,Y,SlotW,62,On?FLinearColor(.16f,.10f,.038f,.74f):FLinearColor(.006f,.019f,.025f,.52f));
        Art(33,X,Y,SlotW,62,On?FLinearColor(1.f,.74f,.30f,.72f):FLinearColor(.75f,.88f,.85f,.16f));
        Art(ItemIcon(Item),X+8,Y+6,46,48,Has?FLinearColor::White:FLinearColor(.58f,.66f,.68f,.24f));
        Label(FString::FromInt(I+1),X+10,Y+12,12,On?Gold:FLinearColor(.72f,.82f,.80f,.65f),true);
        if(G.bag[Item]>1) Label(FString::FromInt(G.bag[Item]),X+51,Y+51,13,Salt,true);
        if(On)
        {
            // Luminous thin gold accent bar below active slot
            Rect(X+12,Y+59,SlotW-24,3,Gold);
            const float NameAlpha=FMath::Clamp(P.HotbarLabelAlpha()/.65f,0.f,1.f);
            if(NameAlpha>.02f)
            {
                FLinearColor PillCol(.005f,.016f,.022f,.72f*NameAlpha);
                FLinearColor NameCol=Salt; NameCol.A*=NameAlpha;
                Art(31,X-46,Y-36,SlotW+92,30,PillCol);
                Label(Utf(ocean::names[Item]),X+SlotW*.5f,Y-21,17,NameCol,true,132);
            }
        }
    }

    // Spec Ch.2: Hide bottom-right keycap strip once the player finishes starter crafting (Axe crafted)
    if(!G.bag[ocean::Axe])
    {
        Key(TEXT("I"),1322,828,24,.78f); Label(TEXT("HUB"),1353,828,15,FLinearColor(.78f,.86f,.84f,.78f));
        Key(TEXT("TAB"),1410,828,40,.78f); Label(TEXT("Túi đồ"),1458,828,15,FLinearColor(.78f,.86f,.84f,.78f));
    }

    if(G.health<25 || G.oxygen<20 || G.food<15 || G.water<15)
    {
        FString Warning=G.oxygen<20?TEXT("NGOI LÊN NGAY"):(G.water<15?TEXT("CẦN NƯỚC UỐNG"):
            (G.food<15?TEXT("CẦN THỨC ĂN"):TEXT("CẦN NGHỈ NGƠI")));
        Art(31,592,130,416,38,FLinearColor(.08f,.01f,.01f,.78f));
        Label(Warning,800,149,20,Red,true);
    }
}

void AOceanHUD::Header(const AOceanPawn& P)
{
    const auto S=P.Screen();
    const auto& G=P.State();
    // Spec Ch.2: Light translucent backdrop on HUB so Thac May shines vividly in the center
    DrawRect(FLinearColor(.002f,.010f,.013f,S==EOceanScreen::Hub?.18f:.60f),0,0,Canvas->SizeX,Canvas->SizeY);
    Art(37,0,0,1600,124,FLinearColor(.003f,.012f,.016f,.86f));
    Art(30,0,782,1600,118,FLinearColor(.003f,.012f,.016f,.82f));
    Art(25,54,32,42,42,Gold);
    Label(TEXT("OCEAN"),108,44,21,Salt);
    Label(TEXT("SURVIVAL"),108,64,19,Cloud);

    // Spec Ch.2 Clean Top Navigation: NO cluttered grey keycap boxes between tabs
    const EOceanScreen Screens[]={EOceanScreen::Hub,EOceanScreen::Bag,EOceanScreen::Build,EOceanScreen::Map,EOceanScreen::Help};
    const int Icons[]={21,22,24,23,18};
    const TCHAR* Names[]={TEXT("Tổng quan"),TEXT("Túi đồ"),TEXT("Xây dựng"),TEXT("Hải đồ"),TEXT("Sổ tay")};
    Rect(54,96,1492,1,FLinearColor(.74f,.88f,.84f,.18f));
    for(int I=0;I<5;++I)
    {
        const bool On=S==Screens[I];
        const float X=348+I*182;
        if(On)
        {
            Art(30,X-14,14,162,82,FLinearColor(.72f,.48f,.16f,.20f));
            Rect(X-14,94,162,3,Gold);
        }
        Art(Icons[I],X,42,23,23,On?Gold:Cloud);
        Label(Names[I],X+31,54,20,On?Gold:White,false,118);
    }
    // Clean graphics preset pill + weather/clock on top-right
    GlassPanel(1262,34,132,38,.58f,false);
    Label(UpperLabel(QualityLabel(P.QualityLevel())),1328,53,14,Mint,true,120);
    Art(SkyIcon(G),1418,41,24,24,Salt);
    Label(FString::Printf(TEXT("%02d:%02d"),int(G.hour()),int(G.hour()*60)%60),1456,54,23,Salt);

    // Unified clean bottom footer bar
    Rect(54,812,1492,1,FLinearColor(.74f,.88f,.84f,.16f));
    Key(TEXT("Q"),58,850,28);
    Label(TEXT("Trở lại"),98,850,18,White);
    Label(FString::Printf(TEXT("NGÀY %02d   ·   %s"),G.day(),*UpperLabel(Conditions(G))),1424,850,17,Cloud,true,240);
}

void AOceanHUD::Hub(const AOceanPawn& P)
{
    const auto& G=P.State();
    const int Choice=P.HighlightedMark();
    const int Done=Journey(G);

    // Spec Ch.2: Symmetrical Left & Right Frosted-Glass Panels leaving the central waterfall vista completely open!
    GlassPanel(54,126,522,662,.76f,true);
    Art(17,84,152,24,24,Gold);
    Label(TEXT("N H Ậ T   K Ý   S I N H   T Ồ N"),120,164,16,Gold);
    Label(Area(G),84,218,52,Salt,false,466);

    Art(21,84,284,23,23,Gold);
    Label(TEXT("H À N H   T R Ì N H"),118,296,16,Gold);
    Label(FString::Printf(TEXT("%02d / 11"),Done),532,296,18,White,true);
    for(int I=0;I<11;++I)
        Rect(84+I*42,324,36,4,I<Done?Gold:MistLine);

    Label(Mission(G),84,376,34,White,false,462);
    Label(Utf(G.objective()),84,422,20,Cloud,false,462);
    Rect(84,474,462,1,FLinearColor(.74f,.88f,.84f,.18f));

    // Clean 4-ring vitals inside unified left glass card
    const double Amounts[]={G.health,G.water,G.food,G.energy};
    const TCHAR* Status[]={TEXT("Sức khỏe"),TEXT("Nước"),TEXT("Thức ăn"),TEXT("Thể lực")};
    const FLinearColor Tints[]={Red,FLinearColor(.16f,.72f,1.f),Brass,Mint};
    for(int I=0;I<4;I++)
    {
        const float X=138+I*118;
        const auto Tone=Amounts[I]<25?Red:Tints[I];
        Dial(X,556,38,3.5f,100,FLinearColor(.62f,.78f,.78f,.16f),122,296);
        Dial(X,556,38,3.8f,Amounts[I],Tone,122,296);
        Art(12+I,X-14,536,28,28,Salt);
        Label(FString::FromInt(FMath::CeilToInt(Amounts[I])),X,586,20,White,true);
        Label(Status[I],X,624,17,Cloud,true);
    }

    // Compact survival & graphics summary inside bottom of left panel (NO duplicate TAB / F5 buttons!)
    Rect(84,668,462,1,FLinearColor(.74f,.88f,.84f,.18f));
    const int ToolsOwned=int(G.bag[ocean::Axe]>0)+int(G.bag[ocean::Spear]>0)+int(G.bag[ocean::Hammer]>0)+int(G.bag[ocean::Cleaver]>0);
    Label(TEXT("TRANG BỊ"),84,704,15,Cloud);
    Label(FString::Printf(TEXT("%d / 4 công cụ"),ToolsOwned),212,704,18,Salt);
    Label(TEXT("ĐỒ HỌA"),84,744,15,Cloud);
    Label(QualityLabel(P.QualityLevel())+TEXT("   ·   UE 5.9"),212,744,18,Mint);

    // Symmetrical Right Frosted-Glass Card (ĐIỂM ĐẾN)
    const int Found=(G.visited&1)+((G.visited>>1)&1)+((G.visited>>2)&1);
    GlassPanel(1024,126,522,662,.76f,true);
    Art(23,1054,150,24,24,Gold);
    Label(TEXT("Đ I Ể M   Đ Ế N"),1090,162,16,Gold);
    Label(FString::Printf(TEXT("%d / 3 đảo"),Found),1486,162,18,Salt,true);

    const bool Wide=std::abs(G.pos.y+100)>680 || std::abs(G.pos.x)>680;
    const double Span=Wide?2000.:1440., East=Wide?0.:-100.;
    const double M=356./Span;
    auto Pin=[&](ocean::V At){return FVector2D(1285+(At.y-East)*M,372-At.x*M);};
    const double MapWidth=Wide?356.:462.;
    Rect(1054,194,462,356,Ink);
    if(WorldChart)
    {
        const double U=MapWidth/M;
        Canvas->K2_DrawTexture(WorldChart,FVector2D(OriginX+(1285.-MapWidth*.5)*ScaleUI,OriginY+194*ScaleUI),
            FVector2D(MapWidth*ScaleUI,356*ScaleUI),FVector2D((1000+East-U*.5)/2000,(1000.-Span*.5)/2000),
            FVector2D(U/2000,Span/2000),FLinearColor::White,BLEND_Opaque,0,FVector2D(.5,.5));
    }
    const auto Me=Pin(G.pos);
    const auto Target=Pin(WaypointAt(Choice));
    for(int I=0;I<3;++I)
    {
        auto Loc=Pin(ocean::islands[I].center);
        const bool Seen=(G.visited&(1<<I))!=0;
        const double Baseline=Loc.Y+(Wide?26.:(I==0?54.:38.));
        Art(31,Loc.X-92,Baseline-14,184,28,Coal);
        Label(Utf(ocean::islands[I].name),Loc.X,Baseline,16,Seen?Mint:Salt,true,152);
    }
    const double Distance=(Target-Me).Size();
    const auto Step=(Target-Me)/FMath::Max(1.,Distance);
    for(double J=13;J<Distance-13;J+=10)
    {
        auto A=Me+Step*J,B=A+Step*5.;
        Stroke(A.X,A.Y,B.X,B.Y,1.7f,Gold);
    }
    Art(28,Me.X-7,Me.Y-7,14,14,Coal);
    Art(28,Me.X-4,Me.Y-4,8,8,White);
    Dial(Me.X,Me.Y,10,1.5f,100,White);
    Dial(Target.X,Target.Y,15,2.2f,100,Gold);
    const bool RoomAbove=Target.Y>240.;
    Art(17,Target.X-12,Target.Y+(RoomAbove?-38:10),24,26,Gold);
    Art(25,1472,208,24,24,Salt);
    Label(TEXT("B"),1484,245,15,White,true);
    Rect(1074,526,100*M,2,Salt);
    Label(TEXT("100 m"),1074,510,15,Salt);

    // Spec Ch.2: Clean destination list — NO redundant compass degree column, subtle dotted leader to distance (m)
    for(int I=0;I<4;++I)
    {
        const float Y=586+48*I;
        const bool Selected=I==Choice;
        const auto Delta=WaypointAt(I)-G.pos;
        if(Selected)
        {
            Rect(1054,Y-21,462,42,FLinearColor(.16f,.105f,.042f,.86f));
            Rect(1054,Y-21,3,42,Gold);
        }
        Key(FString::FromInt(I+1),1066,Y,25);
        if(P.PinnedMark()==I) Art(17,1100,Y-9,18,19,Mint);
        Label(MarkLabel(I),P.PinnedMark()==I?1126:1106,Y,20,Selected?Gold:White,false,210);
        // Subtle dotted leader connecting place name to distance
        for(float DX=1312;DX<1424;DX+=9.f)
            Rect(DX,Y+3,2,2,FLinearColor(.74f,.86f,.84f,Selected?.42f:.20f));
        Label(FString::Printf(TEXT("%d m"),int32(FMath::RoundToInt(Delta.len()))),1474,Y,19,Selected?Gold:Salt,true);
    }

    // Unified single footer row for all HUB actions (no duplicate shortcuts in cards)
    Key(TEXT("W / S"),296,850,56); Label(TEXT("Chọn điểm"),364,850,18,White);
    Key(TEXT("E"),504,850,26); Label(TEXT("Ghim la bàn"),542,850,18,Gold);
    Key(TEXT("F5"),692,850,34); Label(TEXT("Lưu"),738,850,18,White);
    Key(TEXT("F7"),816,850,34); Label(TEXT("Đồ họa"),862,850,18,Mint);
    if(P.PinnedMark()>=0)
    {
        Key(TEXT("R"),980,850,26); Label(TEXT("Bỏ ghim"),1018,850,18,White);
    }
}

void AOceanHUD::Backpack(const AOceanPawn& P)
{
    const auto& G=P.State();
    GlassPanel(76,128,676,658,.82f,true);
    GlassPanel(774,128,750,658,.82f,true);
    Art(22,110,156,32,32,Gold);
    Label(TEXT("Hành trang"),154,173,32,Salt);
    Label(TEXT("10 VẬT PHẨM"),640,174,15,Cloud,true);
    Rect(110,214,608,1,FLinearColor(.74f,.88f,.84f,.18f));

    // 2 rows x 5 columns clean inventory grid (includes Vietnamese Dao Phay!)
    for(int Idx=0;Idx<10;++Idx)
    {
        const auto Item=ocean::bagOrder[Idx];
        const float X=110+(Idx%5)*124, Y=236+(Idx/5)*158;
        const bool Held=G.held==Item, Has=G.bag[Item]>0;
        Rect(X,Y,114,144,Held?FLinearColor(.17f,.108f,.044f,.90f):FLinearColor(.018f,.044f,.048f,.74f));
        Rect(X,Y,114,1,Held?Gold:FLinearColor(.74f,.88f,.84f,.14f));
        if(Held) Rect(X,Y+141,114,3,Gold);
        Art(ItemIcon(Item),X+18,Y+16,78,78,Has?FLinearColor::White:FLinearColor(.61f,.66f,.65f,.30f));
        Label(FString::FromInt(G.bag[Item]),X+96,Y+18,17,Has?White:Faded,true);
        Label(Utf(ocean::names[Item]),X+57,Y+120,17,Held?Gold:(Has?White:Cloud),true,106);
    }
    Rect(110,584,608,1,FLinearColor(.74f,.88f,.84f,.16f));
    Label(TEXT("Phím 1–6  ·  Rìu (1), Giáo (2), Búa (3), Dao phay (4), Dừa (5), Đồ nướng (6)"),110,618,16,Cloud,false,608);
    Label(TEXT("Mẹo rèn Dao phay Việt Nam: Dựng Lửa trại (B) trước, sau đó dùng"),110,664,17,Gold,false,608);
    Label(TEXT("2 Gỗ + 4 Đá + 2 Lá cọ để rèn dao sắc bén chặt cây chỉ 2 nhát."),110,694,17,Salt,false,608);

    // Crafting list (7 recipes including Dao Phay Việt Nam)
    Art(8,808,154,34,34);
    Label(TEXT("Chế tạo & Rèn"),856,173,32,Salt);
    Label(TEXT("NGUYÊN LIỆU"),1256,174,15,Cloud,true);
    Rect(808,214,682,1,FLinearColor(.74f,.88f,.84f,.18f));

    constexpr int RecipeCount=int(sizeof(ocean::recipes)/sizeof(ocean::recipes[0]));
    for(int Row=0;Row<RecipeCount;++Row)
    {
        const auto Item=ocean::recipes[Row];
        const auto Cost=ocean::price(Item);
        const bool Chosen=int(Item)==P.SelectedRecipe(), Ready=G.need(Item).empty();
        const float Y=256+Row*62;
        if(Chosen)
        {
            Rect(808,Y-28,682,56,FLinearColor(.17f,.108f,.044f,.88f));
            Rect(808,Y-28,4,56,Gold);
        }
        else Rect(808,Y+28,682,1,FLinearColor(.74f,.88f,.84f,.14f));
        Art(ItemIcon(Item),822,Y-24,48,48);
        Label(Utf(ocean::names[Item]),886,Item==ocean::Cleaver?Y-8:Y,22,Chosen?Gold:Salt);
        if(Item==ocean::Cleaver)
            Label(TEXT("Rèn tại Lửa trại"),886,Y+13,13,G.has(ocean::Fire)?Mint:Brass);
        const int Count[]={Cost.wood,Cost.stone,Cost.leaf};
        for(int K=0;K<3;K++)
        {
            float X=1104+K*88;
            Art(K,X,Y-15,30,30,Count[K]?FLinearColor::White:FLinearColor(.7f,.8f,.8f,.24f));
            Label(FString::FromInt(Count[K]),X+46,Y,19,G.bag[K]<Count[K]?Red:White,true);
        }
        if(ocean::isTool(Item) && G.bag[Item]) Label(TEXT("Đã có"),1446,Y,16,Cloud,true);
        else if(Ready) Art(26,1434,Y-12,22,22,Mint);
        else Label(TEXT("Thiếu"),1446,Y,16,Brass,true);
    }

    auto Selected=ocean::Item(P.SelectedRecipe());
    auto Missing=G.need(Selected);
    FString Note;
    switch(Selected)
    {
        case ocean::Axe: Note=TEXT("Chặt cây dừa (3 nhát) để lấy gỗ, lá và quả."); break;
        case ocean::Spear: Note=TEXT("Săn cá gần bờ hoặc bắt cua trên cát."); break;
        case ocean::Hammer: Note=TEXT("Dùng để dựng nhà gỗ và đóng bè vượt biển."); break;
        case ocean::Cleaver: Note=TEXT("Dao phay rèn thủ công Việt Nam — chặt cây 2 nhát (+7 gỗ) và săn cua/cá."); break;
        case ocean::Fire: Note=TEXT("Đến gần lửa và nhấn E để nướng hải sản; dùng để rèn Dao phay."); break;
        case ocean::Hut: Note=TEXT("Nghỉ qua đêm và đặt điểm hồi sinh."); break;
        default: Note=TEXT("Đặt bè dưới nước, rồi nhấn E để lên bè."); break;
    }
    Label(Missing.empty()?Note:Utf(Missing),810,722,19,Missing.empty()?Cloud:Gold,false,678);
    Key(TEXT("W / S"),540,850,58); Label(TEXT("Chọn"),610,850,18,White);
    Key(TEXT("ENTER"),736,850,68); Label(ocean::isBuilding(Selected)?TEXT("Xem trước"):(Selected==ocean::Cleaver?TEXT("Rèn dao phay"):TEXT("Chế tạo")),818,850,18,Gold);
}

void AOceanHUD::BuildWheel(const AOceanPawn& P)
{
    const auto& G=P.State();
    const int Index=P.SelectedRecipe()-ocean::Fire;
    const auto Choice=ocean::Item(P.SelectedRecipe());
    Label(TEXT("X Â Y   D Ự N G"),800,159,26,Gold,true);
    Art(28,517,183,566,566,FLinearColor(.004,.023,.024,.74));
    for(int I=0;I<3;I++)
    {
        const auto Item=ocean::Item(I+ocean::Fire);
        float A=-90+120*I;
        bool On=Index==I;
        auto T=On?Gold:Cloud;
        const float X=800+201*std::cos(A*ocean::tau/360.),Y=466+201*std::sin(A*ocean::tau/360.);
        Dial(800,466,276,On?5:2,100,T,A-59,118);
        Dial(800,466,266,122,100,On?FLinearColor(.138,.088,.033):FLinearColor(.016,.044,.048),A-59,118);
        Art(Item,X-41,Y-58,82,82);
        Label(FString::Printf(TEXT("%d   %s"),I+1,*Utf(ocean::names[Item])),X,Y+35,21,T,true);
    }
    Art(28,657,323,286,286,Coal);
    Label(Utf(ocean::names[Choice]),800,403,35,Salt,true);
    auto Cost=ocean::price(Choice);
    const int Need[]={Cost.wood,Cost.stone,Cost.leaf};
    for(int I=0;I<3;++I)
    {
        int X=732+I*68;
        Art(I,X-19,438,38,38,Need[I]?White:FLinearColor(.7,.83,.81,.31));
        Label(Need[I]?FString::Printf(TEXT("%d / %d"),G.bag[I],Need[I]):FString(TEXT("—")),X,495,17,G.bag[I]>=Need[I]?Cloud:Red,true);
    }
    auto Missing=G.need(Choice);
    Label(Missing.empty()?TEXT("Có thể xây"):Utf(Missing),800,539,20,Missing.empty()?Mint:Gold,true,210);
    Key(TEXT("A / D"),527,845,66); Label(TEXT("Chọn công trình"),606,845,21,Salt);
    Key(TEXT("ENTER"),829,845,75); Label(TEXT("Xem trước"),919,845,21,Gold);
}

void AOceanHUD::Chart(const AOceanPawn& P)
{
    const auto& G=P.State();
    Rect(172,120,1256,674,Ink);
    Label(TEXT("HẢI ĐỒ"),248,165,47,White);
    Label(TEXT("QUẦN ĐẢO    /    2 × 2 KM"),250,218,20,Brass);
    // Keep all three islands on the chart. Pull back to show the full ocean outside the central square.
    const bool Wide=std::abs(G.pos.x)>680 || std::abs(G.pos.y+100)>680;
    const double Span=Wide?2000.:1440.;
    const double East=Wide?0.:-100.;
    const double Unit=640./Span;
    auto ChartPoint=[East,Unit](ocean::V At) { return FVector2D(1040+(At.y-East)*Unit,450-At.x*Unit); };
    Rect(720,130,640,640,FLinearColor(.015,.105,.143));
    if(WorldChart)
    {
        FVector2D TopLeft((1000+East-Span/2)/2000,(1000-Span/2)/2000);
        Canvas->K2_DrawTexture(WorldChart,FVector2D(OriginX+720*ScaleUI,OriginY+130*ScaleUI),
            FVector2D(640*ScaleUI,640*ScaleUI),TopLeft,FVector2D(Span/2000,Span/2000),
            FLinearColor::White,BLEND_Opaque,0,FVector2D(.5,.5));
    }
    Label(TEXT("B"),1040,146,21,White,true);
    if(P.PinnedMark()>=0)
    {
        auto At=ChartPoint(WaypointAt(P.PinnedMark()));
        Dial(At.X,At.Y,22,2.5,100,Gold);
        Label(MarkLabel(P.PinnedMark()),At.X,At.Y-38,18,Gold,true);
    }
    for(int I=0;I<3;I++)
    {
        const auto& Land=ocean::islands[I];
        auto Center=ChartPoint(Land.center);
        auto Delta=Land.center-G.pos;
        float Y=301+I*92;
        FLinearColor Tint=(G.visited&(1<<I)) ? Teal:Brass;
        Label(FString::Printf(TEXT("%02d     %s"),I+1,*Utf(Land.name)),248,Y,27,Tint);
        int Bearing=int(std::round(std::atan2(Delta.y,Delta.x)*360/ocean::tau)+360)%360;
        Label(FString::Printf(TEXT("%d m      Hướng %03d°"),int(Delta.len()),Bearing),304,Y+34,21,Faded);
        Rect(Center.X-15,Center.Y-15,30,30,Ink);
        Label(FString::FromInt(I+1),Center.X,Center.Y,21,White,true);
    }
    for(const auto& B:G.buildings)
    {
        auto Mark=ChartPoint(B.pos);
        if(Mark.X>720 && Mark.X<1360 && Mark.Y>130 && Mark.Y<770)
            Rect(Mark.X-4,Mark.Y-4,8,8,B.kind==ocean::Raft?Brass:Teal);
    }
    auto Here=ChartPoint(G.pos);
    auto Facing=ocean::dir(G.yaw);
    auto Arrow=ChartPoint(G.pos+Facing*(15/Unit));
    for(int Side:{-1,1})
    {
        auto Wing=ChartPoint(G.pos-Facing*(9/Unit)+Facing.right()*(8*Side/Unit));
        Stroke(Arrow.X,Arrow.Y,Wing.X,Wing.Y,6,Ink);
        Stroke(Arrow.X,Arrow.Y,Wing.X,Wing.Y,3,White);
        Stroke(Here.X,Here.Y,Wing.X,Wing.Y,3,White);
    }
    const auto Falls=creek::center(115.);
    auto Waterfall=ChartPoint(Falls);
    Rect(Waterfall.X-6,Waterfall.Y-6,12,12,White);
    Rect(Waterfall.X-4,Waterfall.Y-4,8,8,Teal);
    const auto Offset=Falls-G.pos;
    int BearingFalls=int(std::round(std::atan2(Offset.y,Offset.x)*360/ocean::tau)+360)%360;
    Label(TEXT("THÁC MÂY    /    BÌNH MINH"),247,557,20,Teal);
    Label(FString::Printf(TEXT("%d m      Hướng %03d°"),int(Offset.len()),BearingFalls),247,586,19,Faded);
    Label(TEXT("Ô lưới 100 m     /     Bắc ở trên"),246,632,20,Faded);
    Label(TEXT("Mũi tên trắng là hướng nhìn."),246,664,20,White);
    Label(TEXT("Chấm vàng là bè, xanh là trại."),246,694,20,White);
    Label(TEXT("M    Đóng hải đồ"),246,753,23,Brass);
}

void AOceanHUD::Help()
{
    Rect(266,121,1068,678,Ink);
    Label(TEXT("SỔ TAY SINH TỒN"),325,148,40,White);
    const TCHAR* Keys[]={TEXT("W A S D    /    Chuột"),TEXT("Shift    /    Space"),TEXT("Ctrl"),TEXT("E"),
        TEXT("1 – 6    /    Chuột trái"),TEXT("Tab    /    B"),TEXT("R    /    Q"),TEXT("W S    /    A D"),
        TEXT("M    /    P"),TEXT("F5    /    F9    /    F3"),TEXT("V    /    J    /    F7"),TEXT("Alt + chuột    /    Lăn")};
    const TCHAR* Actions[]={TEXT("Di chuyển và nhìn quanh"),TEXT("Chạy nhanh và nhảy"),TEXT("Giữ để lặn, thả để ngoi lên"),
        TEXT("Nhặt, tương tác, nướng cá hoặc lên và xuống bè"),TEXT("Chọn vật dụng (4 = Dao phay Việt Nam) và sử dụng"),TEXT("Mở túi đồ / rèn Dao phay và danh sách xây dựng"),
        TEXT("Xoay công trình và hủy đặt hoặc cất vật dụng"),TEXT("Tăng tốc, lùi và lái bè sang trái hoặc phải"),TEXT("Hải đồ và tạm dừng"),
        TEXT("Lưu, tải và bật hoặc tắt bộ đếm FPS"),TEXT("Đổi góc nhìn, nón lá và chất lượng đồ họa (F7)"),
        TEXT("Xoay quanh nhân vật hoặc thay đổi khoảng cách")};
    for(int I=0;I<12;I++)
    {
        float Y=215+I*45;
        Stroke(326,Y-26,1266,Y-26,1,Rule);
        Label(Keys[I],328,Y,23,Teal);
        Label(Actions[I],643,Y,23,White,false,620);
    }
    Label(TEXT("I    Tổng quan        Giữ F    Xem vật cầm tay        F6    Đổi hiển thị        H    Đóng sổ tay"),800,773,23,Brass,true,980);
}

void AOceanHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* PC=GetOwningPlayerController();
    auto* P=PC?Cast<AOceanPawn>(PC->GetPawn()):nullptr;
    if(!Canvas || !GEngine || !P || !Canvas->SizeY || !Canvas->SizeX) return;
    ScaleUI=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    OriginX=(Canvas->SizeX-1600*ScaleUI)*.5f;
    OriginY=(Canvas->SizeY-900*ScaleUI)*.5f;
    if(P->Screen()==EOceanScreen::Game && P->CleanView())
    {
        if(P->State().diving()) DrawRect(FLinearColor(0,.17f,.28f,.39f),0,0,Canvas->SizeX,Canvas->SizeY);
        return;
    }
    if(P->Screen()==EOceanScreen::Hub || P->Screen()==EOceanScreen::Bag || P->Screen()==EOceanScreen::Build ||
       P->Screen()==EOceanScreen::Map || P->Screen()==EOceanScreen::Help) Header(*P);
    switch(P->Screen())
    {
        case EOceanScreen::Game: InGame(*P); break;
        case EOceanScreen::Hub: Hub(*P); break;
        case EOceanScreen::Build: BuildWheel(*P); break;
        case EOceanScreen::Bag: Backpack(*P); break;
        case EOceanScreen::Map: Chart(*P); break;
        case EOceanScreen::Help: Help(); break;
        default: Front(*P); break;
    }
    if(P->ShowStats()) Label(FString::Printf(TEXT("%d FPS"),int(P->FrameRate())),1498,110,20,Teal,true);
    const auto& G=P->State();
    if(G.ttl>0)
    {
        float Y=P->Screen()==EOceanScreen::Game ? 673:852;
        Rect(474,Y-22,652,44,Ink);
        Label(Utf(G.notice),800,Y,22,Brass,true,621);
    }
}
