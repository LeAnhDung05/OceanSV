#include "OceanPawn.h"
#if WITH_EDITOR
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ShaderCompiler.h"
#include "UnrealClient.h"
#endif
#include "../Core/Stream.h"
#include "../UI/OceanHUD.h"
#include "../Visuals/FingerPose.h"
#include "../World/OceanWorld.h"
#include "../World/Scenery.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"

namespace
{
const FString RunSlot=TEXT("BeyondTheHorizon_01");
}

AOceanGameMode::AOceanGameMode()
{
    DefaultPawnClass=AOceanPawn::StaticClass();
    HUDClass=AOceanHUD::StaticClass();
}

void AOceanGameMode::RestartPlayer(AController* NewPlayer)
{
    // The engine Entry map intentionally has no PlayerStart.
    if(IsValid(NewPlayer))
        RestartPlayerAtTransform(NewPlayer,FTransform(scenery::point(ocean::spawnPoint(),4.)));
}

AOceanPawn::AOceanPawn()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Body")));
    View=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    View->SetupAttachment(RootComponent);
    View->FieldOfView=90;
    View->bUsePawnControlRotation=false;
    // Keep the hand projection, but reserve space between the camera and
    // nearby foliage. This does not shorten the gameplay reach of a tool.
    View->SetEnableFirstPersonScale(true);
    View->SetFirstPersonScale(.36f);
    Hand=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("HeldTool"));
    LeftHand=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("LeftHand"));
    LeftHand->SetupAttachment(View);
    LeftHand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LeftHand->SetCastShadow(false);
    LeftHand->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    LeftHand->SetCanEverAffectNavigation(false);
    Hand->SetupAttachment(View);
    Hand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Hand->SetCastShadow(false);
    Hand->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    Hand->SetCanEverAffectNavigation(false);
    for(int32 I=0;I<int32(PreviousPose.size());I++)
    {
        const FName Label(*FString::Printf(TEXT("Explorer_%02d"),I));
        auto* Part=CreateDefaultSubobject<UProceduralMeshComponent>(Label);
        Part->SetupAttachment(RootComponent);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(true);
        Part->SetVisibility(false);
        BodyParts.Add(Part);
    }
}

void AOceanPawn::BeginPlay()
{
    Super::BeginPlay();
    Look=UOceanLook::Load();
#if WITH_EDITOR
    // Reproducible in-engine stills from the actual pawn. Only enabled by
    // an explicit standalone development launch. Never read or write a player save.
    if(FParse::Param(FCommandLine::Get(),TEXT("OceanStills")) && !GIsEditor)
    {
        bPersistDeviceSettings=false;
        const bool HubViews=FParse::Param(FCommandLine::Get(),TEXT("OceanHubViews"));
        StillFolder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(HubViews?TEXT("HubViews"):TEXT("IslandStills")));
        IFileManager::Get().MakeDirectory(*StillFolder,true);
        const FString Views=HubViews?FPaths::ProjectDir()/TEXT("Tests/HubViews.txt"):StillFolder/TEXT("views.txt");
        FFileHelper::LoadFileToStringArray(StillList,*Views);
        if(StillList.IsEmpty()) { FPlatformMisc::RequestExit(false); return; }
        Islands=GetWorld()->SpawnActor<AOceanWorld>();
        CaptureStill(0);
        return;
    }
#endif
    HasSave=UGameplayStatics::DoesSaveGameExist(RunSlot,0);
    FOceanHubSettings DeviceSettings;
    if(FOceanHubAdapter::LoadDeviceSettings(DeviceSettings))
    {
        QualityPreset=DeviceSettings.QualityPreset;
        ThirdPerson=DeviceSettings.bThirdPerson;
        WearHat=DeviceSettings.bWearHat;
        Stats=DeviceSettings.bShowStats;
        Framing=DeviceSettings.FramingMode;
    }
    TitleView();
    Islands=GetWorld()->SpawnActor<AOceanWorld>();
    if(Islands)
    {
        Islands->ApplyQualityPreset(QualityPreset);
        Hand->SetMaterial(0,Islands->SkinSurface());
        Hand->SetMaterial(1,Islands->Surface());
        LeftHand->SetMaterial(0,Islands->SkinSurface());
    }
    if(auto* PC=Cast<APlayerController>(GetController()))
    {
        SyncInputMode(PC);
    }
    Present(0);
}

void AOceanPawn::TitleView()
{
    // A non-playable establishing shot. Enter always creates a fresh session.
    Session=ocean::Game{};
    Session.pos={75.67,10.58};
    Session.z=120.;
    Session.time=111.;
    Session.yaw=3.172;
    Session.pitch=-.307;
    Framing=2;
    FirstView={};
}

void AOceanPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    if(IsValid(Islands) && Reason==EEndPlayReason::Destroyed) Islands->Destroy();
    Super::EndPlay(Reason);
}

bool AOceanPawn::SaveToSlot(const FString& SlotName)
{
#if WITH_EDITOR
    if(ActiveScene!=ELookScene::Off) return false;
#endif
    if(Session.dead() || Page==EOceanScreen::Title || SlotName.IsEmpty()) return false;
    auto* Record=NewObject<UOceanRecord>();
    auto Bytes=Session.save();
    Record->Bytes.Append(Bytes.data(),int32(Bytes.size()));
    Record->HubMetaVersion=1;
    Record->PinnedWaypointId=PinnedWaypointIdStr;
    Record->SavedQualityPreset=QualityPreset;
    Record->bSavedThirdPerson=ThirdPerson;
    Record->bSavedWearHat=WearHat;
    Record->bSavedShowStats=Stats;
    Record->SavedFraming=Framing;
    const bool Saved=UGameplayStatics::SaveGameToSlot(Record,SlotName,0);
    if(SlotName==RunSlot) HasSave|=Saved;
    Session.say(Saved?"Đã lưu hành trình.":"Không ghi được tệp lưu.");
    return Saved;
}

bool AOceanPawn::LoadFromSlot(const FString& SlotName, FString* OutError)
{
    if(SlotName.IsEmpty() || !UGameplayStatics::DoesSaveGameExist(SlotName,0))
    {
        const FString Msg=TEXT("Chưa có bản lưu.");
        if(OutError) *OutError=Msg;
        Session.say("Chưa có bản lưu.");
        return false;
    }
    auto* Record=Cast<UOceanRecord>(UGameplayStatics::LoadGameFromSlot(SlotName,0));
    if(!Record || !Session.load(Record->Bytes.GetData(),Record->Bytes.Num()))
    {
        const FString Msg=TEXT("Tệp lưu bị hỏng hoặc không tương thích.");
        if(OutError) *OutError=Msg;
        Session.say("Tệp lưu bị hỏng hoặc không tương thích.");
        return false;
    }
    if(Page==EOceanScreen::Title) Framing=0;
    Page=EOceanScreen::Game;
    Stride={};
    FirstView={};
    Orbiting=false;
    ActivePlacementRequestId=0;
    FrontIndex=0;
    PinnedWaypointIdStr.Empty();
    Waypoint=-1;
    SelectedWaypointIdStr=TEXT("landmark:thac_may");
    Destination=0;
    if(Record->HubMetaVersion>=1)
    {
        PinnedWaypointIdStr=Record->PinnedWaypointId;
        FOceanHubSettings Restored;
        Restored.QualityPreset=FMath::Clamp(Record->SavedQualityPreset,0,2);
        Restored.bThirdPerson=Record->bSavedThirdPerson;
        Restored.bWearHat=Record->bSavedWearHat;
        Restored.bShowStats=Record->bSavedShowStats;
        Restored.FramingMode=Record->SavedFraming%3;
        FOceanHubAdapter::ApplySettings(*this,Restored,bPersistDeviceSettings);
    }
    FOceanHubAdapter::ReconcileWaypoints(*this);
    LastWaypointRevision=Session.revision;
    Session.say("Đã tải hành trình.");
    return true;
}

bool AOceanPawn::SaveRun()
{
    return FOceanHubAdapter::SaveSlot(*this,RunSlot).bOk;
}

bool AOceanPawn::LoadRun()
{
    return FOceanHubAdapter::LoadSlot(*this,RunSlot).bOk;
}

int32 AOceanPawn::BuiltCount(ocean::Item Kind) const
{
    int32 Count=0;
    for(const auto& B:Session.buildings) if(B.kind==Kind) ++Count;
    return Count;
}

int32 AOceanPawn::WaypointCount() const
{
    return FOceanHubAdapter::BuildWaypoints(Session,PinnedWaypointIdStr).Num();
}

ocean::V AOceanPawn::WaypointLocation(int32 Index) const
{
    const auto Waypoints=FOceanHubAdapter::BuildWaypoints(Session,PinnedWaypointIdStr);
    if(Waypoints.IsValidIndex(Index)) return Waypoints[Index].WorldPos;
    return ocean::spawnPoint();
}

FString AOceanPawn::WaypointName(int32 Index) const
{
    const auto Waypoints=FOceanHubAdapter::BuildWaypoints(Session,PinnedWaypointIdStr);
    if(Waypoints.IsValidIndex(Index)) return Waypoints[Index].Name;
    return TEXT("Bãi khởi hành");
}

void AOceanPawn::SyncInputMode(APlayerController* PC)
{
    if(!PC) return;
    if(bInputModeInit && InputModePage==Page) return;
    bInputModeInit=true;
    InputModePage=Page;
    if(Page==EOceanScreen::Game)
    {
        PC->bShowMouseCursor=false;
        PC->SetInputMode(FInputModeGameOnly());
    }
    else
    {
        PC->bShowMouseCursor=true;
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Mode);
    }
}

void AOceanPawn::OpenScreen(EOceanScreen Next)
{
    if(Page==EOceanScreen::Title || Page==EOceanScreen::Death) return;
    const EOceanScreen Previous=Page;
    Page=Next;
    FrontIndex=0;
    FOceanHubAdapter::ReconcileWaypoints(*this);
    // Preserve the inspected destination when moving between Overview and Chart.
    if((Page==EOceanScreen::Hub || Page==EOceanScreen::Map) && Waypoint>=0 &&
        Previous!=EOceanScreen::Hub && Previous!=EOceanScreen::Map)
    {
        Destination=Waypoint;
        SelectedWaypointIdStr=PinnedWaypointIdStr;
    }
    if(Page==EOceanScreen::Build || Page==EOceanScreen::Bag)
    {
        Session.plan=ocean::Count;
        ActivePlacementRequestId=0;
        if(Page==EOceanScreen::Build)
        {
            if(!ocean::isBuilding(ocean::Item(Recipe))) Recipe=ocean::Hut;
        }
        else
        {
            if(!ocean::isCraftable(ocean::Item(Recipe))) Recipe=ocean::Fire;
            if(Session.held!=ocean::Count) BagItemSelection=Session.held;
        }
    }
    Hub.NotifyChanged(*this);
}

void AOceanPawn::CloseMenu()
{
    if(Page==EOceanScreen::Title || Page==EOceanScreen::Death) return;
    Page=EOceanScreen::Game;
    FrontIndex=0;
    Hub.NotifyChanged(*this);
}

void AOceanPawn::SetQualityLevel(int32 Level)
{
    const int32 Next=FMath::Clamp(Level,0,2);
    if(IsValid(Islands)) Islands->ApplyQualityPreset(Next);
    QualityPreset=Next;
    if(bPersistDeviceSettings)
    {
        FOceanHubSettings Current{QualityPreset,ThirdPerson,WearHat,Stats,Framing};
        FOceanHubAdapter::SaveDeviceSettings(Current);
    }
    const char* Labels[]={"Hiệu năng (tối đa FPS)","Cân bằng (Lumen GI)","Điện ảnh (100% + Lumen Refl)"};
    Session.say(std::string("Đồ họa: ")+Labels[QualityPreset]);
    Hub.NotifyChanged(*this);
}

void AOceanPawn::CycleQualityLevel()
{
    SetQualityLevel((QualityPreset+1)%3);
}

void AOceanPawn::ToggleThirdPerson()
{
    SetThirdPerson(!ThirdPerson);
}

void AOceanPawn::SetThirdPerson(bool bEnable)
{
    if(ThirdPerson==bEnable) return;
    ThirdPerson=bEnable;
    Orbiting=false;
    if(bPersistDeviceSettings)
    {
        FOceanHubSettings Current{QualityPreset,ThirdPerson,WearHat,Stats,Framing};
        FOceanHubAdapter::SaveDeviceSettings(Current);
    }
    Session.say(ThirdPerson?"Góc nhìn toàn thân   ·   Giữ Alt để xoay máy quay":"Góc nhìn thứ nhất");
    Hub.NotifyChanged(*this);
}

void AOceanPawn::ToggleHat()
{
    SetWearingHat(!WearHat);
}

void AOceanPawn::SetWearingHat(bool bEnable)
{
    if(WearHat==bEnable) return;
    WearHat=bEnable;
    if(bPersistDeviceSettings)
    {
        FOceanHubSettings Current{QualityPreset,ThirdPerson,WearHat,Stats,Framing};
        FOceanHubAdapter::SaveDeviceSettings(Current);
    }
    Session.say(WearHat?"Đã đội nón lá":"Đã cất nón lá");
    Hub.NotifyChanged(*this);
}

void AOceanPawn::ToggleStats()
{
    SetShowStats(!Stats);
}

void AOceanPawn::SetShowStats(bool bEnable)
{
    if(Stats==bEnable) return;
    Stats=bEnable;
    if(bPersistDeviceSettings)
    {
        FOceanHubSettings Current{QualityPreset,ThirdPerson,WearHat,Stats,Framing};
        FOceanHubAdapter::SaveDeviceSettings(Current);
    }
    Session.say(Stats?"Đã bật bộ đếm FPS":"Đã tắt bộ đếm FPS");
    Hub.NotifyChanged(*this);
}

void AOceanPawn::CycleFraming()
{
    SetFraming((Framing+1)%3);
}

void AOceanPawn::SetFraming(uint8 Mode)
{
    Framing=Mode%3;
    if(bPersistDeviceSettings)
    {
        FOceanHubSettings Current{QualityPreset,ThirdPerson,WearHat,Stats,Framing};
        FOceanHubAdapter::SaveDeviceSettings(Current);
    }
    const char* Labels[]={"Giao diện đầy đủ","Ẩn HUD (chụp ảnh)","Ẩn HUD & tay (điện ảnh)"};
    Session.say(std::string("Hiển thị: ")+Labels[Framing]);
    Hub.NotifyChanged(*this);
}

void AOceanPawn::SetSelectedWaypointInternal(const FString& Id, int32 Index)
{
    SelectedWaypointIdStr=Id;
    Destination=FMath::Max(0,Index);
}

void AOceanPawn::SetPinnedWaypointInternal(const FString& Id, int32 Index)
{
    PinnedWaypointIdStr=Id;
    Waypoint=Index;
}

void AOceanPawn::SelectDestination(int32 Index, bool bPinAndClose)
{
    const auto Waypoints=FOceanHubAdapter::BuildWaypoints(Session,PinnedWaypointIdStr);
    if(!Waypoints.IsValidIndex(Index)) return;
    FOceanHubAdapter::SelectWaypoint(*this,Waypoints[Index].Id);
    if(bPinAndClose) PinDestination(Index,true);
}

void AOceanPawn::PinDestination(int32 Index, bool bCloseMenu)
{
    const auto Waypoints=FOceanHubAdapter::BuildWaypoints(Session,PinnedWaypointIdStr);
    if(!Waypoints.IsValidIndex(Index)) return;
    FOceanHubAdapter::SetWaypoint(*this,Waypoints[Index].Id);
    if(bCloseMenu) Page=EOceanScreen::Game;
}

void AOceanPawn::ClearPinnedMark()
{
    FOceanHubAdapter::ClearWaypoint(*this);
}

void AOceanPawn::SelectRecipe(int32 ItemIndex, bool bCraftNow)
{
    const auto Item=ocean::Item(ItemIndex);
    if(!ocean::isCraftable(Item)) return;
    Recipe=ItemIndex;
    if(bCraftNow)
    {
        FOceanHubAdapter::CraftItem(*this,FOceanHubAdapter::IdForItem(Item));
    }
    else
    {
        Hub.NotifyChanged(*this);
    }
}

void AOceanPawn::SelectBagItem(ocean::Item Item)
{
    if(Item>=ocean::Count) return;
    BagItemSelection=Item;
    Hub.NotifyChanged(*this);
}

void AOceanPawn::UseBagItem(ocean::Item Item)
{
    if(Item>=ocean::Count) return;
    BagItemSelection=Item;
    const FName ItemId=FOceanHubAdapter::IdForItem(Item);
    if(ocean::isTool(Item)) FOceanHubAdapter::EquipItem(*this,ItemId);
    else FOceanHubAdapter::UseItem(*this,ItemId);
}

void AOceanPawn::QuickUseSlot(int32 SlotIdx)
{
    if(SlotIdx<0 || SlotIdx>=6) return;
    UseBagItem(ocean::slots[SlotIdx]);
}

uint64 AOceanPawn::AllocatePlacementRequest()
{
    ActivePlacementRequestId=++PlacementRequestSerial;
    return ActivePlacementRequestId;
}

bool AOceanPawn::ValidatePlacementRequest(uint64 RequestId) const
{
    return RequestId!=0 && RequestId==ActivePlacementRequestId && RequestId!=LastConfirmedPlacementRequestId;
}

void AOceanPawn::MarkPlacementConfirmed(uint64 RequestId)
{
    LastConfirmedPlacementRequestId=RequestId;
    ActivePlacementRequestId=0;
}

void AOceanPawn::ClearPlacementRequest()
{
    ActivePlacementRequestId=0;
}

void AOceanPawn::StartNewGame()
{
    Session=ocean::Game{};
    FirstView={}; Stride={}; Framing=0;
    Waypoint=-1; PinnedWaypointIdStr.Empty();
    Destination=0; SelectedWaypointIdStr=TEXT("landmark:thac_may");
    FrontIndex=0; ActivePlacementRequestId=0;
    BagItemSelection=ocean::Coconut; Recipe=ocean::Fire;
    LastDeathCause.Empty();
    Page=EOceanScreen::Game;
    Hub.NotifyChanged(*this);
}

void AOceanPawn::RespawnRun()
{
    Session.respawn();
    Stride={}; FirstView={}; FrontIndex=0;
    Page=EOceanScreen::Game;
}

void AOceanPawn::QuitRun(bool bSaveFirst)
{
    auto* PC=Cast<APlayerController>(GetController());
    if(bSaveFirst && !SaveRun()) return;
    UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
}

void AOceanPawn::CycleHotbarSlot(int32 Delta)
{
    int32 Cur=-1;
    for(int32 I=0;I<6;++I) if(Session.held==ocean::slots[I]) Cur=I;
    for(int32 Step=1;Step<=6;++Step)
    {
        const int32 Next=((Cur<0?(Delta>0?0:5):Cur)+Delta*Step+60)%6;
        if(Session.bag[ocean::slots[Next]]>0)
        {
            Session.equip(ocean::slots[Next]);
            return;
        }
    }
}

void AOceanPawn::ReadControls(APlayerController* PC,float Dt)
{
    SyncInputMode(PC);
    auto Hit=[PC](const FKey& Key){ return PC->WasInputKeyJustPressed(Key); };
    auto Down=[PC](const FKey& Key){ return PC->IsInputKeyDown(Key); };
    using ScreenId=EOceanScreen;
    bool Back=Hit(EKeys::Escape) || Hit(EKeys::P);
    if(Hit(EKeys::F3)) ToggleStats();
    if(Hit(EKeys::F7) && IsValid(Islands)) CycleQualityLevel();
    if(Hit(EKeys::F9)) { LoadRun(); SyncInputMode(PC); return; }

    // Full mouse click support across every non-gameplay screen via OceanHUD's exact drawn hitboxes
    if(Page!=ScreenId::Game)
    {
        if(Hit(EKeys::LeftMouseButton))
        {
            if(auto* HUD=Cast<AOceanHUD>(PC->GetHUD()))
            {
                if(HUD->HandleClick(*this,PC))
                {
                    SyncInputMode(PC);
                    return;
                }
            }
        }
        if(Hit(EKeys::RightMouseButton) && Page!=ScreenId::Title && Page!=ScreenId::Death)
        {
            CloseMenu();
            SyncInputMode(PC);
            return;
        }
    }

    if(Page==ScreenId::Title)
    {
        Session.time+=Dt*.08;
        const int32 OptCount=HasSave?3:2;
        FrontIndex=FMath::Clamp(FrontIndex,0,OptCount-1);
        if(Hit(EKeys::Up) || Hit(EKeys::W)) FrontIndex=(FrontIndex+OptCount-1)%OptCount;
        if(Hit(EKeys::Down) || Hit(EKeys::S)) FrontIndex=(FrontIndex+1)%OptCount;
        if(Hit(EKeys::Enter))
        {
            if(FrontIndex==0) StartNewGame();
            else if(HasSave && FrontIndex==1) LoadRun();
            else QuitRun(false);
            SyncInputMode(PC);
        }
        else if(Hit(EKeys::C) && HasSave) { LoadRun(); SyncInputMode(PC); }
        else if(Hit(EKeys::Q)) QuitRun(false);
        return;
    }
    if(Page==ScreenId::Death)
    {
        const int32 OptCount=HasSave?3:2;
        FrontIndex=FMath::Clamp(FrontIndex,0,OptCount-1);
        if(Hit(EKeys::Up) || Hit(EKeys::W)) FrontIndex=(FrontIndex+OptCount-1)%OptCount;
        if(Hit(EKeys::Down) || Hit(EKeys::S)) FrontIndex=(FrontIndex+1)%OptCount;
        if(Hit(EKeys::Enter))
        {
            if(FrontIndex==0) RespawnRun();
            else if(HasSave && FrontIndex==1) LoadRun();
            else QuitRun(false);
            SyncInputMode(PC);
        }
        else if(Hit(EKeys::Q)) QuitRun(false);
        return;
    }
    if(Hit(EKeys::F5)) SaveRun();
    if(Page==ScreenId::Pause)
    {
        constexpr int32 OptCount=5;
        FrontIndex=FMath::Clamp(FrontIndex,0,OptCount-1);
        if(Back) { CloseMenu(); SyncInputMode(PC); return; }
        if(Hit(EKeys::Up) || Hit(EKeys::W)) FrontIndex=(FrontIndex+OptCount-1)%OptCount;
        if(Hit(EKeys::Down) || Hit(EKeys::S)) FrontIndex=(FrontIndex+1)%OptCount;
        if(Hit(EKeys::Enter))
        {
            if(FrontIndex==0) CloseMenu();
            else if(FrontIndex==1) OpenScreen(ScreenId::Hub);
            else if(FrontIndex==2) SaveRun();
            else if(FrontIndex==3) LoadRun();
            else QuitRun(true);
            SyncInputMode(PC);
        }
        else if(Hit(EKeys::Q)) QuitRun(true);
        return;
    }
    // The same menu keys work from every tab. The game clock, hunger
    // and attacks remain suspended while browsing.
    auto Navigate=[&](ScreenId Next)
    {
        if(Page==Next) CloseMenu();
        else OpenScreen(Next);
        SyncInputMode(PC);
    };
    if(Hit(EKeys::I)) { Navigate(ScreenId::Hub); return; }
    if(Hit(EKeys::Tab)) { Navigate(ScreenId::Bag); return; }
    if(Hit(EKeys::B)) { Navigate(ScreenId::Build); return; }
    if(Hit(EKeys::M)) { Navigate(ScreenId::Map); return; }
    if(Hit(EKeys::H)) { Navigate(ScreenId::Help); return; }

    if(Page==ScreenId::Hub || Page==ScreenId::Map)
    {
        if(Hit(EKeys::Q)) { CloseMenu(); SyncInputMode(PC); return; }
        if(Back) { Page=ScreenId::Pause; FrontIndex=0; SyncInputMode(PC); return; }
        if(Hit(EKeys::V)) ToggleThirdPerson();
        if(Hit(EKeys::J)) ToggleHat();
        if(Hit(EKeys::F6)) CycleFraming();
        if(Page==ScreenId::Hub)
        {
            const FKey QuickKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
            for(int32 I=0;I<6;++I) if(Hit(QuickKeys[I])) { QuickUseSlot(I); return; }
        }
        const int32 TotalMarks=WaypointCount();
        Destination=FMath::Clamp(Destination,0,FMath::Max(0,TotalMarks-1));
        if(Hit(EKeys::Up) || Hit(EKeys::W) || Hit(EKeys::MouseScrollUp))
            SelectDestination((Destination+TotalMarks-1)%FMath::Max(1,TotalMarks),false);
        if(Hit(EKeys::Down) || Hit(EKeys::S) || Hit(EKeys::MouseScrollDown))
            SelectDestination((Destination+1)%FMath::Max(1,TotalMarks),false);
        if(Page==ScreenId::Map)
        {
            const FKey Marks[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            for(int32 I=0;I<TotalMarks && I<9;++I) if(Hit(Marks[I])) SelectDestination(I,false);
        }
        if(Hit(EKeys::R)) ClearPinnedMark();
        if(Hit(EKeys::Enter) || Hit(EKeys::E))
        {
            PinDestination(Destination,false);
        }
        return;
    }
    if(Page==ScreenId::Build || Page==ScreenId::Bag)
    {
        const bool Wheel=Page==ScreenId::Build;
        if(Hit(EKeys::Q)) { CloseMenu(); SyncInputMode(PC); return; }
        if(Back) { Page=ScreenId::Pause; FrontIndex=0; SyncInputMode(PC); return; }
        if(Hit(EKeys::V)) ToggleThirdPerson();
        if(Hit(EKeys::J)) ToggleHat();
        if(Hit(EKeys::F6)) CycleFraming();
        auto StepRecipe=[&](int Dir)
        {
            if(Wheel)
            {
                constexpr ocean::Item Builds[]={ocean::Fire,ocean::Hut,ocean::Raft};
                int Idx=0;
                for(int K=0;K<3;++K) if(Builds[K]==Recipe) Idx=K;
                SelectRecipe(Builds[(Idx+Dir+3)%3],false);
            }
            else
            {
                constexpr int N=int(sizeof(ocean::recipes)/sizeof(ocean::recipes[0]));
                int Idx=0;
                for(int K=0;K<N;++K) if(ocean::recipes[K]==Recipe) Idx=K;
                SelectRecipe(ocean::recipes[(Idx+Dir+N)%N],false);
            }
        };
        if(Hit(EKeys::Up) || Hit(EKeys::W) || Hit(EKeys::MouseScrollUp)) StepRecipe(-1);
        if(Hit(EKeys::Down) || Hit(EKeys::S) || Hit(EKeys::MouseScrollDown)) StepRecipe(+1);
        if(Wheel)
        {
            if(Hit(EKeys::A) || Hit(EKeys::Left)) StepRecipe(-1);
            if(Hit(EKeys::D) || Hit(EKeys::Right)) StepRecipe(+1);
            if(Hit(EKeys::One)) SelectRecipe(ocean::Fire,false);
            if(Hit(EKeys::Two)) SelectRecipe(ocean::Hut,false);
            if(Hit(EKeys::Three)) SelectRecipe(ocean::Raft,false);
        }
        else
        {
            const FKey QuickKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
            for(int32 I=0;I<6;++I) if(Hit(QuickKeys[I])) { QuickUseSlot(I); return; }
        }
        if(Hit(EKeys::Enter))
        {
            SelectRecipe(Recipe,true);
            SyncInputMode(PC);
        }
        return;
    }
    if(Page==ScreenId::Help)
    {
        if(Hit(EKeys::Q)) { CloseMenu(); SyncInputMode(PC); return; }
        if(Back) { Page=ScreenId::Pause; FrontIndex=0; SyncInputMode(PC); return; }
        if(Hit(EKeys::V)) ToggleThirdPerson();
        if(Hit(EKeys::J)) ToggleHat();
        if(Hit(EKeys::F6)) CycleFraming();
        return;
    }
    if(Hit(EKeys::V)) ToggleThirdPerson();
    if(Hit(EKeys::J)) ToggleHat();
    if(Hit(EKeys::F6)) CycleFraming();
    if(Back) { Page=ScreenId::Pause; FrontIndex=0; SyncInputMode(PC); return; }
    const double OldYaw=Session.yaw,OldPitch=Session.pitch,OldZ=Session.z,OldVz=Session.vz;
    float DX=0,DY=0;
    PC->GetInputMouseDelta(DX,DY);
    const double Steering=double(Down(EKeys::D))-double(Down(EKeys::A));
    bool FreeLook=ThirdPerson && Down(EKeys::LeftAlt);
    if(ThirdPerson)
        CameraRange=std::clamp(CameraRange+.35*(double(Hit(EKeys::MouseScrollDown))-double(Hit(EKeys::MouseScrollUp))),2.35,4.95);
    else
    {
        if(Hit(EKeys::MouseScrollUp)) CycleHotbarSlot(-1);
        else if(Hit(EKeys::MouseScrollDown)) CycleHotbarSlot(+1);
    }
    if(FreeLook)
    {
        if(!Orbiting) { OrbitYaw=Session.yaw; OrbitPitch=Session.pitch; }
        OrbitYaw=std::remainder(OrbitYaw+DX*.0049,ocean::tau);
        OrbitPitch=std::clamp(OrbitPitch+DY*.0033,-1.26,.69);
        DX=DY=0;
    }
    Orbiting=FreeLook;
    // Follow the bow during turns and still allow the player to look around.
    Session.yaw=std::remainder(Session.yaw+DX*.0033+(Session.riding()?Steering*1.1*Dt:0.),ocean::tau);
    Session.pitch=FMath::Clamp(Session.pitch+DY*.0033,-1.46,1.46);
    if(Session.plan!=ocean::Count)
    {
        if(ActivePlacementRequestId==0) AllocatePlacementRequest();
        if(Hit(EKeys::Q) || Hit(EKeys::RightMouseButton)) FOceanHubAdapter::CancelPlacement(*this);
        else if(Hit(EKeys::R)) FOceanHubAdapter::RotatePlacement(*this,30.f);
        else if(!Orbiting && (Hit(EKeys::LeftMouseButton) || Hit(EKeys::Enter)))
            FOceanHubAdapter::ConfirmPlacement(*this,ActivePlacementRequestId);
    }
    else
    {
        if(Hit(EKeys::Q) || Hit(EKeys::RightMouseButton)) Session.equip(ocean::Count);
        if(Hit(EKeys::R)) Session.turn=std::remainder(Session.turn+ocean::tau/12,ocean::tau);
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
        for(int I=0;I<6;I++)
            if(Hit(Keys[I])) Session.equip(ocean::slots[I]);
        if(!Orbiting && Hit(EKeys::E)) Session.interact();
        else if(!Orbiting && Hit(EKeys::LeftMouseButton))
        {
            auto Before=Session.held;
            int Quantity=Before==ocean::Count?0:Session.bag[Before];
            Session.use();
            if(Before!=ocean::Count && Session.bag[Before]<Quantity) FirstView.eat(Before);
        }
    }
    ocean::Motion Move;
    Move.forward=double(Down(EKeys::W))-double(Down(EKeys::S));
    Move.side=Steering;
    Move.sprint=Down(EKeys::LeftShift) || Down(EKeys::RightShift);
    Move.jump=Hit(EKeys::SpaceBar);
    Move.dive=Down(EKeys::LeftControl) || Down(EKeys::RightControl);
    ocean::V Previous=Session.pos;
    Session.tick(Dt,Move);
    Stride.advance(Session,Previous,Dt);
    FirstView.advance(Session,Previous,OldZ,OldVz,OldYaw,OldPitch,Dt,!ThirdPerson && Down(EKeys::F));
    if(Session.dead())
    {
        if(Session.oxygen<=0.) LastDeathCause=TEXT("Hết dưỡng khí khi lặn sâu");
        else if(Session.water<=0.) LastDeathCause=TEXT("Kiệt nước dưới nắng đảo hoang");
        else if(Session.food<=0.) LastDeathCause=TEXT("Đói lả kéo dài");
        else LastDeathCause=TEXT("Kiệt sức giữa biển đảo");
        Page=ScreenId::Death;
        FrontIndex=0;
        SyncInputMode(PC);
    }
}

void AOceanPawn::PoseBody(bool Visible,ocean::Item Item)
{
    auto Pose=island::animate(Session,Stride,WearHat,Item);
    auto Facing=island::pivot({},0,0,Session.yaw);
    for(int32 I=0;I<BodyParts.Num();I++)
    {
        auto* Part=BodyParts[I].Get();
        const char* Key=Pose[I].key;
        const bool Show=Visible && Key && IsValid(Islands);
        Part->SetVisibility(Show);
        if(!Show) continue;
        if(!PreviousPose[I].key || std::strcmp(PreviousPose[I].key,Key)!=0)
        {
            const auto& Library=Islands->Library();
            if(Library.parts.empty()) continue;
            scenery::Mesh Section;
            Section.asset(Library,Key);
            Section.upload(Part);
            Part->SetMaterial(0,Islands->Surface());
            PreviousPose[I]=Pose[I];
        }
        auto Transform=Facing*Pose[I].frame;
        auto Vector=[](island::Axis A){ return FVector(A.x,A.y,A.z); };
        FQuat Rotation=FRotationMatrix::MakeFromXY(Vector(Transform.front),Vector(Transform.right)).ToQuat();
        Part->SetRelativeLocationAndRotation(Vector(Transform.origin),Rotation);
    }
}

void AOceanPawn::Present(float Dt)
{
    SetActorLocation(scenery::point(Session.pos,Session.z));
    const ocean::Item Item=FirstView.visible(Session);
    const auto Loadout=island::loadout(Item);
    double Yaw=Orbiting?OrbitYaw:Session.yaw;
    double Pitch=Orbiting?OrbitPitch:Session.pitch;
    bool Outside=ThirdPerson;
    const auto Motion=FirstView.sample(Session,Item);
    FVector Offset=scenery::point(ocean::dir(Session.yaw).right()*(Motion.lateral*.01),1.62+.01*Motion.vertical);
    if(Outside)
    {
        auto Boom=island::cameraBoom(Session,Yaw,Pitch,CameraRange);
        Outside=Boom.distance>.86;
        if(Outside) Offset=scenery::point(Boom.xy,Boom.z);
        else { Yaw=Session.yaw; Pitch=Session.pitch; }
    }
    CurrentHeading=Yaw;
    View->SetRelativeLocation(Offset);
    View->SetRelativeRotation(FRotator(Pitch*360/ocean::tau,Yaw*360/ocean::tau,Outside?0.:Motion.roll));
    View->SetFieldOfView(Page==EOceanScreen::Title?79.f:(Outside?79.f:float(Motion.fov)));
    PoseBody(Outside && Framing!=2,Item);
    Hand->SetVisibility(!Outside && Framing!=2);
    const bool AxeGrip=Item==ocean::Axe || Item==ocean::Cleaver;
    const bool LeftAxe=AxeGrip && Look->bLeftAxe;
    LeftHand->SetVisibility(!Outside && Framing!=2 && Item==ocean::Count);
    const FOceanHold* Tune=AxeGrip?&Look->Axe:(Item==ocean::Spear?&Look->Spear:nullptr);
    const FVector Grip=AxeGrip?FVector(46.12618,17.36182,-15.46904):FVector(42.4,18.3,-13.46);
    if(IsValid(Islands) && (!ReadyHands || LastHeld!=Item || (Tune && GripSerial!=Look->Serial)))
    {
        const auto& Models=Islands->Library();
        if(!Models.parts.empty())
        {
            Hand->SetMaterial(0,Islands->SkinSurface());
            Hand->SetMaterial(1,Islands->Surface());
            LeftHand->SetMaterial(0,Islands->SkinSurface());
            scenery::Mesh Right;
            Right.asset(Models,Loadout.hands);
            // Hold also carries the old support pose. Use only its right-hand
            // triangles, including during drinking, without changing the fruit.
            if(Item==ocean::Coconut)
            {
                const int32 End=int32(Models.parts.at("Grip").points.size());
                Right.Indices.RemoveAll([End](int32 Vertex){return Vertex>=End;});
            }
            if(Tune)
            {
                // Thrust stores the right hand first, then the mirrored support hand.
                // Rotate only the skin around the shaft, before appending the rigid prop.
                const FVector Axis=AxeGrip?FVector(-.0204529,-.12196632,.99232348).GetSafeNormal():
                    FVector(.932,-.832,.174).GetSafeNormal();
                const int32 Split=int32(Models.parts.at("Grip").points.size());
                auto Wrap=[&](int32 Start,int32 End,float Degrees,float Slide)
                {
                    if(Degrees==0 && Slide==0) return;
                    FQuat Spin(Axis,FMath::DegreesToRadians(double(Degrees)));
                    for(int32 I=Start;I<End;++I)
                    {
                        Right.P[I]=Grip+Spin.RotateVector(Right.P[I]-Grip)+Axis*Slide;
                        Right.N[I]=Spin.RotateVector(Right.N[I]);
                        auto& Tangent=Right.Tangents[I].TangentX;
                        Tangent=Spin.RotateVector(Tangent);
                    }
                };
                if(Split<=Right.P.Num())
                {
                    const bool Spear=Item==ocean::Spear;
                    if(Spear && !Look->bShowRearHand)
                        Right.Indices.RemoveAll([Split](int32 Vertex){ return Vertex<Split; });
                    oceanhand::PoseGrip(Right,Spear?Split:0,Spear,oceanhand::EvaluateGrip(this,Spear));
                    // Neutral grip offsets are added to the artist's Control Rig overrides
                    // in handle space. No rotation about the camera or elbow.
                    Wrap(0,Split,Tune->Wrist+(Spear?0.f:5.5f),0.f);
                    if(Item==ocean::Spear) Wrap(Split,Right.P.Num(),Look->SupportRoll-10.f,Look->SupportSlide);
                }
                GripSerial=Look->Serial;
            }
            if(LeftAxe) oceanhand::Mirror(Right);
            Right.upload(Hand,false,0);
            if(Loadout.prop)
            {
                scenery::Mesh Prop;
                Prop.asset(Models,Loadout.prop);
                if(LeftAxe) oceanhand::Mirror(Prop);
                Prop.upload(Hand,false,1);
                Hand->SetMaterial(1,Islands->Surface());
            }
            else if(Hand->GetNumSections()>1)
            {
                Hand->ClearMeshSection(1);
            }
            if(!ReadyHands)
            {
                scenery::Mesh Left;
                Left.asset(Models,"Left");
                Left.upload(LeftHand,false,0);
                LeftHand->SetMaterial(0,Islands->SkinSurface());
            }
            LastHeld=Item;
            ReadyHands=true;
        }
    }
    // Apply each wrist transform once so the fingers and tool stay locked together.
    if(!Outside)
    {
        auto Apply=[&Motion,Tune,Grip,LeftAxe,this](UProceduralMeshComponent* Part,const island::Frame& Frame)
        {
            auto ToVector=[](island::Axis A){ return FVector(A.x,A.y,A.z); };
            FQuat Q=FRotationMatrix::MakeFromXY(ToVector(Frame.front),ToVector(Frame.right)).ToQuat();
            Part->SetRelativeScale3D(FVector(Motion.viewScale));
            FVector Origin=ToVector(Frame.origin);
            if(Tune && Part==Hand)
            {
                FQuat Rotate=Tune->Angle.Quaternion();
                Origin+=Q.RotateVector(Tune->Offset+Grip-Rotate.RotateVector(Grip));
                Q=Q*Rotate;
                if(LeftAxe)
                {
                    Origin.Y*=-1;
                    Q.X*=-1;
                    Q.Z*=-1;
                }
            }
            Part->SetRelativeLocationAndRotation(Origin*Motion.viewScale,Q);
        };
        Apply(Hand,Motion.right);
        Apply(LeftHand,Motion.left);
    }
    if(IsValid(Islands)) Islands->Present(Session,Dt);
    // Contextual "HUD Tho" fade timers (area name shows 3.5s on change; item name shows 2.4s on switch)
    const int32 AreaNow=ocean::islandAt(Session.pos);
    if(AreaNow!=LastAreaIndex) { LastAreaIndex=AreaNow; AreaToast=3.5f; }
    else if(Page==EOceanScreen::Game) AreaToast=FMath::Max(0.f,AreaToast-Dt);
    if(Session.held!=LastToastHeld) { LastToastHeld=Session.held; HotbarToast=Session.held==ocean::Count?0.f:2.4f; }
    else if(Page==EOceanScreen::Game) HotbarToast=FMath::Max(0.f,HotbarToast-Dt);
}

#if WITH_EDITOR
// In PIE the artist can preview a scene from the title screen. Never swap
// an active journey, touch inventory or save a staged pose.
bool AOceanPawn::PreviewLook(float DeltaSeconds)
{
    if(!GetWorld()->IsPlayInEditor() || (Page!=EOceanScreen::Title && ActiveScene==ELookScene::Off)) return false;
    if(ActiveScene!=Look->Preview)
    {
        ActiveScene=Look->Preview;
        FirstView={};
        if(ActiveScene==ELookScene::Off)
        {
            TitleView();
            Page=EOceanScreen::Title;
            Present(0);
            return true;
        }
        Page=EOceanScreen::Game;
        auto Place=[&](double Time,ocean::V P,double Heading,double Tilt,double Eye,ocean::Item Tool=ocean::Count)
        {
            Session.pos=P;
            Session.time=Time;
            Session.yaw=Heading;
            Session.pitch=Tilt;
            Session.z=ocean::terrain(P)+Eye-1.62;
            Session.held=Tool;
            ++Session.revision;
            Framing=Tool==ocean::Count?2:1;
        };
        switch(ActiveScene)
        {
            case ELookScene::Bamboo: Place(108,{-56.35,-90.96},-3.124,.024,1.62,ocean::Axe); break;
            case ELookScene::Ford: Place(130,{-84.79,-74.21},-3.099,.171,1.62,ocean::Spear); break;
            case ELookScene::Falls: Place(141,{-90.41,-69.72},-2.864,.29,1.61); break;
            case ELookScene::Beach: Place(316,{-21.4,-77.16},-.76,-.169,1.26); break;
            case ELookScene::Dawn: Place(1120,{223.,170.},1.81,-.106,3.7563); break;
            case ELookScene::Isles: Place(379,{-522.57,18.12},5.98159,-.496,229.); break;
            default: break;
        }
    }
    if(ActiveScene==ELookScene::Off) return false;
    Session.time+=FMath::Min(.1f,DeltaSeconds);
    Present(DeltaSeconds);
    return true;
}

void AOceanPawn::CaptureStill(float Dt)
{
    if(FScreenshotRequest::IsScreenshotRequested()) return;
    if(StillIndex>=StillList.Num()) { FPlatformMisc::RequestExit(false); return; }
    TArray<FString> Args;
    StillList[StillIndex].ParseIntoArrayWS(Args);
    if((Args.Num()!=10 && Args.Num()!=11) || !FPaths::ValidatePath(Args[0]) || Args[0]!=FPaths::GetCleanFilename(Args[0]))
    {
        ++StillIndex;
        return;
    }
    if(StillFrame==0)
    {
        // name, time, north, east, heading, pitch, eye height, FOV, tool, inspection, optional UI mode.
        Session=ocean::Game{};
        Page=EOceanScreen::Game;
        Destination=0; Waypoint=-1;
        SelectedWaypointIdStr=TEXT("landmark:thac_may");
        PinnedWaypointIdStr.Empty();
        BagItemSelection=ocean::Spear;
        Recipe=ocean::Fire;
        Stats=false;
        Session.time=FCString::Atod(*Args[1]);
        Session.pos={FCString::Atod(*Args[2]),FCString::Atod(*Args[3])};
        Session.yaw=FCString::Atod(*Args[4]);
        Session.pitch=FCString::Atod(*Args[5]);
        Session.z=ocean::terrain(Session.pos)+FCString::Atod(*Args[6])-1.62;
        Session.held=ocean::Count;
        for(auto Item:ocean::slots)
            if(int(Item)==FCString::Atoi(*Args[8])) Session.held=Item;
        Session.revision=unsigned(StillIndex+1);
        FirstView={};
        FirstView.inspect=FMath::Clamp(FCString::Atod(*Args[9]),0.,1.);
        Framing=Session.held==ocean::Count?2:1;
        if(Args.Num()==11)
        {
            // Local test fixture for actual HUD rendering. No save slots touched.
            const FString& Mode=Args[10];
            Framing=0;
            if(Mode==TEXT("title")) { TitleView(); Page=EOceanScreen::Title; }
            else if(Mode==TEXT("hub_start")) Page=EOceanScreen::Hub;
            else
            {
                Session.bag={14,8,6,2,1,3,1,1,1,0,0,0,1};
                Session.ateFruit=true;
                Session.health=92; Session.water=73; Session.energy=86;
                Session.food=81;
                Session.buildings.push_back({ocean::Fire,Session.pos+ocean::V{0,3},0,Session.nextStructureId++});
                if(Mode==TEXT("hub"))
                {
                    Session.buildings.push_back({ocean::Raft,Session.pos+ocean::V{-28,18},0,Session.nextStructureId++});
                    Page=EOceanScreen::Hub;
                    SelectedWaypointIdStr=TEXT("island:san_ho");
                    PinnedWaypointIdStr=TEXT("landmark:thac_may");
                }
                if(Mode==TEXT("hub_low"))
                {
                    Page=EOceanScreen::Hub;
                    Session.health=19; Session.water=12; Session.oxygen=38;
                    Session.say("Đã ghim la bàn: Thác Mây");
                    SelectedWaypointIdStr=TEXT("landmark:thac_may");
                    PinnedWaypointIdStr=TEXT("landmark:thac_may");
                    Stats=true;
                }
                if(Mode==TEXT("trail")) { PinnedWaypointIdStr=TEXT("landmark:thac_may"); AreaToast=3.f; HotbarToast=2.f; }
                if(Mode==TEXT("hud")) { PinnedWaypointIdStr=TEXT("landmark:thac_may"); AreaToast=0.f; HotbarToast=2.f; Stats=true; }
                if(Mode==TEXT("hud_low")) { PinnedWaypointIdStr=TEXT("landmark:thac_may"); Session.health=22; Session.water=14; Session.food=24; AreaToast=0.f; HotbarToast=2.f; }
                if(Mode==TEXT("sail")) { PinnedWaypointIdStr=TEXT("island:san_ho"); }
                if(Mode==TEXT("map"))
                {
                    Session.buildings.push_back({ocean::Raft,Session.pos+ocean::V{-28,18},0,Session.nextStructureId++});
                    Page=EOceanScreen::Map;
                    SelectedWaypointIdStr=TEXT("island:san_ho");
                    PinnedWaypointIdStr=TEXT("landmark:thac_may");
                }
                if(Mode==TEXT("bag")) { Page=EOceanScreen::Bag; BagItemSelection=ocean::Spear; Recipe=ocean::Fire; }
                if(Mode==TEXT("build")) { Page=EOceanScreen::Build; Recipe=ocean::Hut; }
                if(Mode==TEXT("help")) { Page=EOceanScreen::Help; }
                if(Mode==TEXT("pause")) { Page=EOceanScreen::Pause; }
                if(Mode==TEXT("death")) { Page=EOceanScreen::Death; LastDeathCause=TEXT("Kiệt nước dưới nắng đảo hoang"); }
                FOceanHubAdapter::ReconcileWaypoints(*this);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("OceanStills preparing %s"),*Args[0]);
        Present(Dt);
        View->SetFieldOfView(FCString::Atof(*Args[7]));
    }
    if(StillFrame>0 && GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) return;
    // Reproducible editor-only performance pass. Drive material, simulation and
    // camera clocks equally on slower hardware. Exclude loading and PNG encoding.
    if(Args.Num()==11 && Args[10]==TEXT("profile"))
    {
        ++StillFrame;
        constexpr double Step=1./30.;
        Session.time+=Step;
        const auto Front=ocean::dir(Session.yaw);
        Session.pos=Session.pos+Front*(StillFrame>31 && StillFrame<=52?.052:0.);
        Session.z=ocean::terrain(Session.pos)+FCString::Atod(*Args[6])-1.62;
        const double Start=FPlatformTime::Seconds();
        Present(Step);
        const double End=FPlatformTime::Seconds();
        if(StillFrame>12)
        {
            UE_LOG(LogTemp,Display,TEXT("OceanProfile %s %d %.4f %.4f %.4f"),
                *Args[0],StillFrame,(End-Start)*1000.,Islands->SeaMilliseconds,1000.*Dt);
        }
        if(StillFrame==52) { ++StillIndex; StillFrame=0; }
        return;
    }
    if(++StillFrame<26) return;
    const FString File=StillFolder/(Args[0]+TEXT(".png"));
    FScreenshotRequest::RequestScreenshot(File,false,false,false);
    UE_LOG(LogTemp,Display,TEXT("OceanStills capture %s"),*File);
    ++StillIndex;
    StillFrame=0;
}
#endif

void AOceanPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
#if WITH_EDITOR
    if(!StillList.IsEmpty()) { CaptureStill(DeltaSeconds); return; }
    if(PreviewLook(DeltaSeconds)) return;
#endif
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC) return;
    FPS=FMath::Lerp(FPS,1.f/FMath::Max(.001f,DeltaSeconds),.075f);
    float Dt=FMath::Min(DeltaSeconds,.15f);
    if(Page!=EOceanScreen::Game) Session.ttl=FMath::Max(0.,Session.ttl-Dt);
    if(LastWaypointRevision!=Session.revision)
    {
        LastWaypointRevision=Session.revision;
        FOceanHubAdapter::ReconcileWaypoints(*this);
    }
    ReadControls(PC,Dt);
    Present(Dt);
}
