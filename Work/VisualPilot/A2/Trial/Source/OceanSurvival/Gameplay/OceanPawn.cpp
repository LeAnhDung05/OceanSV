#include "OceanPawn.h"
#if WITH_EDITOR
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ShaderCompiler.h"
#include "UnrealClient.h"
#endif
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
FString PilotSaveSlot()
{
#if !UE_BUILD_SHIPPING
    FString Mode;
    if(FParse::Param(FCommandLine::Get(),TEXT("A2Walk"))) return TEXT("Ocean_A2_Explore");
    if(FParse::Value(FCommandLine::Get(),TEXT("A0="),Mode) && Mode==TEXT("Check")) return TEXT("Ocean_A2_Readback");
#endif
    return TEXT("BeyondTheHorizon_01");
}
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
#if !UE_BUILD_SHIPPING
    if(StartPilot()) return;
#endif
#if WITH_EDITOR
    // Reproducible in-engine stills from the actual pawn. Only enabled by
    // an explicit standalone development launch. Never read or write a player save.
    if(FParse::Param(FCommandLine::Get(),TEXT("OceanStills")) && !GIsEditor)
    {
        StillFolder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("IslandStills"));
        IFileManager::Get().MakeDirectory(*StillFolder,true);
        FFileHelper::LoadFileToStringArray(StillList,*(StillFolder/TEXT("views.txt")));
        if(StillList.IsEmpty()) { FPlatformMisc::RequestExit(false); return; }
        Islands=GetWorld()->SpawnActor<AOceanWorld>();
        CaptureStill(0);
        return;
    }
#endif
    HasSave=UGameplayStatics::DoesSaveGameExist(PilotSaveSlot(),0);
    TitleView();
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("A2Walk")))
    {
        Page=EOceanScreen::Game;
        Framing=0;
        Session.pos={-54.562865,-90.475875};
        Session.z=ocean::terrain(Session.pos);
        Session.yaw=-2.9615927;
        Session.pitch=-.0125003;
        Session.time=105;
        UE_LOG(LogTemp,Display,TEXT("A2 walk separate slot=%s"),*PilotSaveSlot());
    }
#endif
    Islands=GetWorld()->SpawnActor<AOceanWorld>();
    if(Islands)
    {
        Hand->SetMaterial(0,Islands->SkinSurface());
        Hand->SetMaterial(1,Islands->Surface());
        LeftHand->SetMaterial(0,Islands->SkinSurface());
    }
    if(auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor=false;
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

bool AOceanPawn::SaveRun()
{
#if WITH_EDITOR
    if(ActiveScene!=ELookScene::Off) return false;
#endif
    if(Session.dead() || Page==EOceanScreen::Title) return false;
    auto* Record=NewObject<UOceanRecord>();
    auto Bytes=Session.save();
    Record->Bytes.Append(Bytes.data(),int32(Bytes.size()));
    bool Saved=UGameplayStatics::SaveGameToSlot(Record,PilotSaveSlot(),0);
    HasSave|=Saved;
    Session.say(Saved?"Đã lưu hành trình.":"Không ghi được tệp lưu.");
    return Saved;
}

bool AOceanPawn::LoadRun()
{
    auto* Record=Cast<UOceanRecord>(UGameplayStatics::LoadGameFromSlot(PilotSaveSlot(),0));
    if(!Record || !Session.load(Record->Bytes.GetData(),Record->Bytes.Num()))
    {
        Session.say("Chưa có tệp lưu hợp lệ.");
        return false;
    }
    if(Page==EOceanScreen::Title) Framing=0;
    Page=EOceanScreen::Game;
    Stride={};
    FirstView={};
    Orbiting=false;
    Waypoint=-1; Destination=0;
    Session.say("Đã tải hành trình.");
    return true;
}

void AOceanPawn::ReadControls(APlayerController* PC,float Dt)
{
    auto Hit=[PC](const FKey& Key){ return PC->WasInputKeyJustPressed(Key); };
    auto Down=[PC](const FKey& Key){ return PC->IsInputKeyDown(Key); };
    using ScreenId=EOceanScreen;
    bool Back=Hit(EKeys::Escape) || Hit(EKeys::P);
    if(Hit(EKeys::F3)) Stats=!Stats;
    if(Hit(EKeys::F7) && IsValid(Islands))
    {
        QualityPreset=(QualityPreset+1)%3;
        Islands->ApplyQualityPreset(QualityPreset);
        const char* Labels[]={"Hiệu năng (35+ FPS)","Cân bằng (Lumen GI)","Điện ảnh (100% + Lumen Refl)"};
        Session.say(std::string("Đồ họa: ")+Labels[QualityPreset]);
    }
    if(Hit(EKeys::F9)) { LoadRun(); return; }
    if(Page==ScreenId::Title)
    {
        Session.time+=Dt*.08;
        if(Hit(EKeys::Enter))
        {
            Session=ocean::Game{};
            FirstView={}; Stride={}; Framing=0; Waypoint=-1; Destination=0;
            Page=ScreenId::Game;
        }
        else if(Hit(EKeys::C)) LoadRun();
        else if(Hit(EKeys::Q)) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        return;
    }
    if(Page==ScreenId::Death)
    {
        if(Hit(EKeys::Enter)) { Session.respawn(); Stride={}; FirstView={}; Page=ScreenId::Game; }
        return;
    }
    if(Hit(EKeys::F5)) SaveRun();
    if(Page==ScreenId::Pause)
    {
        if(Back || Hit(EKeys::Enter)) Page=ScreenId::Game;
        else if(Hit(EKeys::Q) && SaveRun()) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        return;
    }
    // The same menu keys work from every tab. The game clock, hunger
    // and attacks remain suspended while browsing.
    auto Navigate=[&](ScreenId Next)
    {
        Page=Page==Next?ScreenId::Game:Next;
        if(Page==ScreenId::Hub && Waypoint>=0) Destination=Waypoint;
        if(Page==ScreenId::Build || Page==ScreenId::Bag)
        {
            Session.plan=ocean::Count;
            Recipe=Page==ScreenId::Build?ocean::Fire:ocean::Axe;
        }
    };
    if(Hit(EKeys::I)) { Navigate(ScreenId::Hub); return; }
    if(Hit(EKeys::Tab)) { Navigate(ScreenId::Bag); return; }
    if(Hit(EKeys::B)) { Navigate(ScreenId::Build); return; }
    if(Hit(EKeys::M)) { Navigate(ScreenId::Map); return; }
    if(Hit(EKeys::H)) { Navigate(ScreenId::Help); return; }
    if(Page==ScreenId::Hub)
    {
        if(Back || Hit(EKeys::Q)) { Page=ScreenId::Game; return; }
        if(Hit(EKeys::Up) || Hit(EKeys::W) || Hit(EKeys::MouseScrollUp)) Destination=(Destination+3)%4;
        if(Hit(EKeys::Down) || Hit(EKeys::S) || Hit(EKeys::MouseScrollDown)) Destination=(Destination+1)%4;
        const FKey Marks[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
        for(int I=0;I<4;++I) if(Hit(Marks[I])) Destination=I;
        if(Hit(EKeys::R)) Waypoint=-1;
        if(Hit(EKeys::Enter) || Hit(EKeys::E))
        {
            Waypoint=Destination;
            Page=ScreenId::Game;
        }
        return;
    }
    if(Page==ScreenId::Build || Page==ScreenId::Bag)
    {
        const bool Wheel=Page==ScreenId::Build;
        if(Back || Hit(EKeys::Q)) { Page=ScreenId::Game; return; }
        auto StepRecipe=[&](int Dir)
        {
            if(Wheel)
            {
                constexpr ocean::Item Builds[]={ocean::Fire,ocean::Hut,ocean::Raft};
                int Idx=0;
                for(int K=0;K<3;++K) if(Builds[K]==Recipe) Idx=K;
                Recipe=Builds[(Idx+Dir+3)%3];
            }
            else
            {
                constexpr int N=int(sizeof(ocean::recipes)/sizeof(ocean::recipes[0]));
                int Idx=0;
                for(int K=0;K<N;++K) if(ocean::recipes[K]==Recipe) Idx=K;
                Recipe=ocean::recipes[(Idx+Dir+N)%N];
            }
        };
        if(Hit(EKeys::Up) || Hit(EKeys::W) || Hit(EKeys::MouseScrollUp)) StepRecipe(-1);
        if(Hit(EKeys::Down) || Hit(EKeys::S) || Hit(EKeys::MouseScrollDown)) StepRecipe(+1);
        if(Wheel)
        {
            if(Hit(EKeys::A) || Hit(EKeys::Left)) StepRecipe(-1);
            if(Hit(EKeys::D) || Hit(EKeys::Right)) StepRecipe(+1);
            if(Hit(EKeys::One)) Recipe=ocean::Fire;
            if(Hit(EKeys::Two)) Recipe=ocean::Hut;
            if(Hit(EKeys::Three)) Recipe=ocean::Raft;
        }
        if(Hit(EKeys::Enter) || Hit(EKeys::E))
        {
            auto Item=ocean::Item(Recipe);
            bool Can=Session.need(Item).empty();
            Session.craft(Item);
            if(Can) Page=ScreenId::Game;
        }
        return;
    }
    if(Page==ScreenId::Map || Page==ScreenId::Help)
    {
        if(Back || Hit(EKeys::Q)) Page=ScreenId::Game;
        return;
    }
    if(Hit(EKeys::V))
    {
        ThirdPerson=!ThirdPerson;
        Orbiting=false;
        Session.say(ThirdPerson?"Góc nhìn toàn thân   ·   Giữ Alt để xoay máy quay":"Góc nhìn thứ nhất");
    }
    if(Hit(EKeys::J))
    {
        WearHat=!WearHat;
        Session.say(WearHat?"Đội nón lá":"Cất nón lá");
    }
    if(Hit(EKeys::F6)) Framing=(Framing+1)%3;
    if(Back) { Page=ScreenId::Pause; return; }
    const double OldYaw=Session.yaw,OldPitch=Session.pitch,OldZ=Session.z,OldVz=Session.vz;
    float DX=0,DY=0;
    PC->GetInputMouseDelta(DX,DY);
    const double Steering=double(Down(EKeys::D))-double(Down(EKeys::A));
    bool FreeLook=ThirdPerson && Down(EKeys::LeftAlt);
    if(ThirdPerson)
        CameraRange=std::clamp(CameraRange+.35*(double(Hit(EKeys::MouseScrollDown))-double(Hit(EKeys::MouseScrollUp))),2.35,4.95);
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
    if(Session.dead()) Page=ScreenId::Death;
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
            else
            {
                Session.bag={14,8,6,2,1,3,1,1,1,0,0,0,1};
                Session.ateFruit=true;
                Session.health=92; Session.water=73; Session.energy=86;
                Session.food=81;
                Session.buildings.push_back({ocean::Fire,Session.pos+ocean::V{0,3},0});
                if(Mode==TEXT("hub")) { Page=EOceanScreen::Hub; Destination=2; }
                if(Mode==TEXT("trail")) { Waypoint=0; AreaToast=3.f; HotbarToast=2.f; }
                if(Mode==TEXT("hud")) { Waypoint=0; AreaToast=0.f; HotbarToast=2.f; }
                if(Mode==TEXT("hud_low")) { Waypoint=0; Session.water=22; Session.food=26; AreaToast=0.f; HotbarToast=2.f; }
                if(Mode==TEXT("sail")) Waypoint=2;
                if(Mode==TEXT("map")) Page=EOceanScreen::Map;
                if(Mode==TEXT("bag")) { Page=EOceanScreen::Bag; Recipe=ocean::Cleaver; }
                if(Mode==TEXT("build")) { Page=EOceanScreen::Build; Recipe=ocean::Hut; }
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
#if !UE_BUILD_SHIPPING
    if(Pilot) { PilotTick(DeltaSeconds); return; }
#endif
#if WITH_EDITOR
    if(!StillList.IsEmpty()) { CaptureStill(DeltaSeconds); return; }
    if(PreviewLook(DeltaSeconds)) return;
#endif
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC) return;
    FPS=FMath::Lerp(FPS,1.f/FMath::Max(.001f,DeltaSeconds),.075f);
    float Dt=FMath::Min(DeltaSeconds,.15f);
    if(Page!=EOceanScreen::Game) Session.ttl=FMath::Max(0.,Session.ttl-Dt);
    ReadControls(PC,Dt);
    Present(Dt);
}
