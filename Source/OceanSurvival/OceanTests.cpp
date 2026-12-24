#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Core/Survival.h"
#include "Gameplay/OceanPawn.h"
#include "UI/OceanHubAdapter.h"
#include "Kismet/GameplayStatics.h"
#include "OceanLook.h"
#include "ControlRig.h"
#include "Rigs/RigHierarchy.h"
#include "Visuals/FingerSkin.h"
#include "Visuals/Grove.h"
#include "Visuals/FabGrove.h"
#include "Visuals/FabAccents.h"
#include "Visuals/ArchipelagoGrove.h"
#include "Visuals/Coastline.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Misc/PackageName.h"
#include "Visuals/FingerPose.h"
#include "Math/Float16.h"
#include "World/Scenery.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOceanAssetTest,"OceanSurvival.Content.Required",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOceanAssetTest::RunTest(const FString& Parameters)
{
    TestNotNull(TEXT("Editable look"),LoadObject<UOceanLook>(nullptr,TEXT("/Game/OceanMaterials/DA_OceanLook.DA_OceanLook")));
    for(const TCHAR* Name:{TEXT("M_Shore"),TEXT("M_Tropics15"),TEXT("M_Leaves15"),TEXT("M_Coast15"),TEXT("M_Water15"),TEXT("M_Flow15"),TEXT("M_Cirrus15"),TEXT("M_Light")})
    {
        const FString Asset=FString::Printf(TEXT("/Game/OceanMaterials/%s.%s"),Name,Name);
        TestNotNull(*Asset, LoadObject<UMaterialInterface>(nullptr,*Asset));
    }
    auto* Surf=LoadObject<UTexture2D>(nullptr,TEXT("/Game/OceanMaterials/T_Surf15.T_Surf15"));
    TestTrue(TEXT("Linear foam and sand masks"),Surf && !Surf->SRGB && Surf->Source.GetSizeX()==1024);
    for(const char* Key:island::groveSpecies)
    {
        const FString Path=island::groveAsset(Key);
        const FString Asset=Path+TEXT(".")+FPackageName::GetShortName(Path);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Asset);
        if(!TestNotNull(*Asset,Mesh)) continue;
        TestTrue(*Path,Mesh->GetNumLODs()>0 && Mesh->GetNumTriangles(0)>0 && Mesh->GetNumTexCoords(0)>=4);
        if(!std::strncmp(Key,"Stone",5))
            TestTrue(TEXT("Each river stone reduces to less than 20% of its original geometry"),
                Mesh->GetNumLODs()==3 && Mesh->GetNumTriangles(2)*5<Mesh->GetNumTriangles(0));
        for(int32 LOD=1;LOD<Mesh->GetNumLODs();++LOD)
            TestTrue(*Asset,Mesh->GetNumTriangles(LOD)>0 && Mesh->GetNumTriangles(LOD)<=Mesh->GetNumTriangles(LOD-1)
                            && Mesh->GetNumTexCoords(LOD)>=4);
        for(const auto& Slot:Mesh->GetStaticMaterials())
            TestTrue(*Asset,Slot.MaterialInterface && (Slot.MaterialSlotName==TEXT("Leaves") || Slot.MaterialSlotName==TEXT("Solid")));
    }
    for(const TCHAR* Name:{TEXT("Interface12.png"),TEXT("HubItems.png"),TEXT("HubIcons.png"),TEXT("camp.jpg"),TEXT("storm.jpg"),TEXT("archipelago.jpg"),TEXT("chart.png"),TEXT("Fingers.osf"),TEXT("Island.osm")})
    {
        FString Filename=FPaths::ProjectContentDir()/TEXT("Art")/Name;
        TestTrue(*Filename,FPaths::FileExists(Filename));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOceanHubIntegrationTest,"OceanSurvival.Hub.Acceptance",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOceanHubIntegrationTest::RunTest(const FString& Parameters)
{
    // Create an isolated transient pawn (never touches BeyondTheHorizon_01.sav or user device INI).
    AOceanPawn* Pawn=NewObject<AOceanPawn>(GetTransientPackage());
    if(!TestNotNull(TEXT("Transient OceanPawn"),Pawn)) return false;
    Pawn->SetPersistDeviceSettings(false);

    int32 SubHits=0;
    const uint64 SubId=Pawn->HubAdapter().Subscribe([&](const FOceanHubSnapshot&){ ++SubHits; });

    // Seed controlled fixture on flat ground near spawn (same inventory as HUONG_DAN.md)
    auto ResetFixture=[&]()
    {
        auto& G=Pawn->MutableState();
        G=ocean::Game{};
        G.pos=ocean::spawnPoint()+ocean::V{0,-10};
        G.yaw=0.;
        G.z=ocean::terrain(G.pos);
        G.bag={14,8,6,2,1,3,1,1,1,0,0,0,1};
        G.ateFruit=true;
        G.health=92; G.water=73; G.food=81; G.energy=86;
        G.buildings.push_back({ocean::Fire,G.pos+ocean::V{0,3},0,G.nextStructureId++});
        Pawn->StartNewGame();
        // Re-apply fixture after StartNewGame resets session
        G=ocean::Game{};
        G.pos=ocean::spawnPoint()+ocean::V{0,-10};
        G.yaw=0.;
        G.z=ocean::terrain(G.pos);
        G.bag={14,8,6,2,1,3,1,1,1,0,0,0,1};
        G.ateFruit=true;
        G.health=92; G.water=73; G.food=81; G.energy=86;
        G.buildings.push_back({ocean::Fire,G.pos+ocean::V{0,3},0,G.nextStructureId++});
        FOceanHubAdapter::SetWaypoint(*Pawn,TEXT("landmark:thac_may"));
    };

    // Test 2: Preview cancellation preserves 14/8/6, building house once leaves 5/8/1, raft reports insufficient materials
    ResetFixture();
    uint64 ReqId=0;
    TestTrue(TEXT("Begin house preview"),FOceanHubAdapter::BeginPlacement(*Pawn,FName(TEXT("house")),ReqId).bOk && ReqId>0);
    TestEqual(TEXT("No wood deducted on preview"),Pawn->State().bag[ocean::Wood],14);
    TestEqual(TEXT("No leaf deducted on preview"),Pawn->State().bag[ocean::Leaf],6);
    TestTrue(TEXT("Rotate preview"),FOceanHubAdapter::RotatePlacement(*Pawn,30.f).bOk);
    TestTrue(TEXT("Cancel preview"),FOceanHubAdapter::CancelPlacement(*Pawn).bOk);
    TestEqual(TEXT("Cancel keeps wood 14"),Pawn->State().bag[ocean::Wood],14);
    TestEqual(TEXT("Cancel keeps stone 8"),Pawn->State().bag[ocean::Stone],8);
    TestEqual(TEXT("Cancel keeps leaf 6"),Pawn->State().bag[ocean::Leaf],6);

    // Build house once, then test double-confirm idempotency
    TestTrue(TEXT("Begin house placement"),FOceanHubAdapter::BeginPlacement(*Pawn,FName(TEXT("house")),ReqId).bOk);
    TestTrue(TEXT("Confirm house once"),FOceanHubAdapter::ConfirmPlacement(*Pawn,ReqId).bOk);
    TestEqual(TEXT("After house wood=5"),Pawn->State().bag[ocean::Wood],5);
    TestEqual(TEXT("After house stone=8"),Pawn->State().bag[ocean::Stone],8);
    TestEqual(TEXT("After house leaf=1"),Pawn->State().bag[ocean::Leaf],1);
    TestEqual(TEXT("House count is 1"),Pawn->BuiltCount(ocean::Hut),1);
    TestFalse(TEXT("Duplicate confirm rejected"),FOceanHubAdapter::ConfirmPlacement(*Pawn,ReqId).bOk);
    TestEqual(TEXT("Wood still 5 after duplicate confirm"),Pawn->State().bag[ocean::Wood],5);
    TestEqual(TEXT("House count still 1"),Pawn->BuiltCount(ocean::Hut),1);

    // Raft must report insufficient materials now (needs 10 wood, 4 leaf)
    uint64 RaftReq=0;
    const auto RaftRes=FOceanHubAdapter::BeginPlacement(*Pawn,FName(TEXT("raft")),RaftReq);
    TestFalse(TEXT("Raft blocked for low materials"),RaftRes.bOk);
    TestTrue(TEXT("Raft reports missing materials"),RaftRes.Message.Contains(TEXT("Thiếu vật liệu")));

    // Test 3: Coconut, Campfire grilling (near & far), Grilled food, Tool equip/unequip & Crafting
    ResetFixture();
    // Far from campfire -> grilling must be rejected!
    Pawn->MutableState().pos=ocean::spawnPoint()+ocean::V{0,-40};
    TestFalse(TEXT("Grill far from fire rejected"),FOceanHubAdapter::UseItem(*Pawn,FName(TEXT("seafood"))).bOk);
    TestEqual(TEXT("Seafood preserved when far"),Pawn->State().bag[ocean::RawFish],1);
    // Back next to campfire (3m)
    Pawn->MutableState().pos=ocean::spawnPoint()+ocean::V{0,-10};
    TestTrue(TEXT("Drink coconut"),FOceanHubAdapter::UseItem(*Pawn,FName(TEXT("coconut"))).bOk);
    TestEqual(TEXT("Coconut remaining 1"),Pawn->State().bag[ocean::Coconut],1);
    TestTrue(TEXT("Water restored by game balance (+34, clamped 100)"),Pawn->State().water>=99.9);
    TestTrue(TEXT("Grill seafood near campfire"),FOceanHubAdapter::UseItem(*Pawn,FName(TEXT("seafood"))).bOk);
    TestEqual(TEXT("Seafood 0"),Pawn->State().bag[ocean::RawFish],0);
    TestEqual(TEXT("Cooked 4"),Pawn->State().bag[ocean::Cooked],4);
    TestFalse(TEXT("Cannot grill with 0 seafood"),FOceanHubAdapter::UseItem(*Pawn,FName(TEXT("seafood"))).bOk);
    TestTrue(TEXT("Eat grilled food"),FOceanHubAdapter::UseItem(*Pawn,FName(TEXT("grilled_food"))).bOk);
    TestEqual(TEXT("Cooked 3"),Pawn->State().bag[ocean::Cooked],3);
    TestTrue(TEXT("Food reached 100"),Pawn->State().food>=99.9);
    // Tool equip & unequip + crafting locked when owned, works when missing
    TestTrue(TEXT("Equip spear"),FOceanHubAdapter::EquipItem(*Pawn,FName(TEXT("spear"))).bOk && Pawn->State().held==ocean::Spear);
    TestTrue(TEXT("Unequip spear"),FOceanHubAdapter::EquipItem(*Pawn,FName(TEXT("spear"))).bOk && Pawn->State().held==ocean::Count);
    TestFalse(TEXT("Craft owned axe rejected"),FOceanHubAdapter::CraftItem(*Pawn,FName(TEXT("axe"))).bOk);
    Pawn->MutableState().bag[ocean::Axe]=0;
    TestTrue(TEXT("Craft missing axe succeeds"),FOceanHubAdapter::CraftItem(*Pawn,FName(TEXT("axe"))).bOk);
    TestEqual(TEXT("Axe owned"),Pawn->State().bag[ocean::Axe],1);
    TestEqual(TEXT("Wood reduced by 2"),Pawn->State().bag[ocean::Wood],12);
    TestFalse(TEXT("Recrafting axe rejected"),FOceanHubAdapter::CraftItem(*Pawn,FName(TEXT("axe"))).bOk);

    // Test 4: Waypoint select vs pin, unpin, and auto-unpin on building removal
    ResetFixture();
    TestEqual(TEXT("Initially pinned Thac May"),Pawn->PinnedWaypointId(),FString(TEXT("landmark:thac_may")));
    TestTrue(TEXT("Select Dao San Ho without pinning"),FOceanHubAdapter::SelectWaypoint(*Pawn,TEXT("island:san_ho")).bOk);
    TestEqual(TEXT("Pin stays Thac May until E"),Pawn->PinnedWaypointId(),FString(TEXT("landmark:thac_may")));
    TestTrue(TEXT("Pin Dao San Ho"),FOceanHubAdapter::SetWaypoint(*Pawn,TEXT("island:san_ho")).bOk);
    const FOceanHubSnapshot SnapAfterPin=FOceanHubAdapter::ReadSnapshot(*Pawn);
    TestEqual(TEXT("Snapshot reflects new pin"),SnapAfterPin.PinnedWaypointId,FString(TEXT("island:san_ho")));
    TestTrue(TEXT("Clear pin"),FOceanHubAdapter::ClearWaypoint(*Pawn).bOk);
    TestTrue(TEXT("Snapshot unpinned"),FOceanHubAdapter::ReadSnapshot(*Pawn).PinnedWaypointId.IsEmpty());
    // Pin a campfire building, remove it, verify auto-unpin + notification
    const uint32 FireUid=Pawn->State().buildings[0].uid;
    const FString FireWpId=FString::Printf(TEXT("building:campfire:%u"),FireUid);
    TestTrue(TEXT("Pin campfire building"),FOceanHubAdapter::SetWaypoint(*Pawn,FireWpId).bOk);
    TestTrue(TEXT("Remove campfire building"),Pawn->MutableState().removeBuilding(FireUid));
    TestFalse(TEXT("Reconcile detects missing pin"),FOceanHubAdapter::ReconcileWaypoints(*Pawn));
    TestTrue(TEXT("Missing pin cleared"),Pawn->PinnedWaypointId().IsEmpty());

    // Test 6 edge cases: overlap, raft on dry land/mountain, materials lost during preview
    ResetFixture();
    // Place campfire on top of existing campfire (overlap)
    Pawn->MutableState().pos=Pawn->State().buildings[0].pos-ocean::V{2.4,0};
    Pawn->MutableState().yaw=0.;
    Pawn->MutableState().z=ocean::terrain(Pawn->State().pos);
    TestTrue(TEXT("Begin overlapping fire preview"),FOceanHubAdapter::BeginPlacement(*Pawn,FName(TEXT("campfire")),ReqId).bOk);
    TestFalse(TEXT("Overlapping placement rejected"),FOceanHubAdapter::ConfirmPlacement(*Pawn,ReqId).bOk);
    TestEqual(TEXT("No wood deducted on overlap"),Pawn->State().bag[ocean::Wood],14);
    FOceanHubAdapter::CancelPlacement(*Pawn);
    // Raft on mountain / dry land rejected
    Pawn->MutableState().pos={-175.,-90.};
    Pawn->MutableState().z=ocean::terrain(Pawn->State().pos);
    TestTrue(TEXT("Begin raft on mountain preview"),FOceanHubAdapter::BeginPlacement(*Pawn,FName(TEXT("raft")),ReqId).bOk);
    TestFalse(TEXT("Raft on mountain rejected"),FOceanHubAdapter::ConfirmPlacement(*Pawn,ReqId).bOk);
    TestEqual(TEXT("No wood deducted for invalid raft"),Pawn->State().bag[ocean::Wood],14);
    FOceanHubAdapter::CancelPlacement(*Pawn);
    // Materials lost during active preview -> confirm rejected!
    ResetFixture();
    TestTrue(TEXT("Begin house preview before losing wood"),FOceanHubAdapter::BeginPlacement(*Pawn,FName(TEXT("house")),ReqId).bOk);
    Pawn->MutableState().bag[ocean::Wood]=2;
    TestFalse(TEXT("Confirm rejected after materials lost"),FOceanHubAdapter::ConfirmPlacement(*Pawn,ReqId).bOk);
    TestEqual(TEXT("Wood stays 2 (not negative)"),Pawn->State().bag[ocean::Wood],2);
    FOceanHubAdapter::CancelPlacement(*Pawn);

    // Test 5: Save/Load roundtrip on isolated temp slot + missing & corrupt save handling
    ResetFixture();
    const FString MissingSlot=TEXT("OceanHubTest_MissingSlot_NeverCreated");
    const FString TempSlot=TEXT("OceanHubTest_TempSlot_AutoCleaned");
    UGameplayStatics::DeleteGameInSlot(MissingSlot,0);
    UGameplayStatics::DeleteGameInSlot(TempSlot,0);
    TestFalse(TEXT("Missing save cleanly rejected"),FOceanHubAdapter::LoadSlot(*Pawn,MissingSlot).bOk);
    FOceanHubSettings CustomOpt{1,true,false,true,1};
    FOceanHubAdapter::ApplySettings(*Pawn,CustomOpt,false);
    FOceanHubAdapter::SetWaypoint(*Pawn,TEXT("island:san_ho"));
    TestTrue(TEXT("Save to isolated temp slot"),FOceanHubAdapter::SaveSlot(*Pawn,TempSlot).bOk);
    // Mutate everything
    Pawn->MutableState().bag[ocean::Wood]=1;
    Pawn->MutableState().health=40;
    FOceanHubAdapter::ClearWaypoint(*Pawn);
    FOceanHubSettings MutatedOpt{0,false,true,false,0};
    FOceanHubAdapter::ApplySettings(*Pawn,MutatedOpt,false);
    // Load back & verify restoration
    TestTrue(TEXT("Load from isolated temp slot"),FOceanHubAdapter::LoadSlot(*Pawn,TempSlot).bOk);
    TestEqual(TEXT("Restored wood=14"),Pawn->State().bag[ocean::Wood],14);
    TestTrue(TEXT("Restored health=92"),FMath::IsNearlyEqual(Pawn->State().health,92.,.01));
    TestEqual(TEXT("Restored pinned waypoint"),Pawn->PinnedWaypointId(),FString(TEXT("island:san_ho")));
    TestEqual(TEXT("Restored quality preset=1"),Pawn->QualityLevel(),1);
    TestTrue(TEXT("Restored third person"),Pawn->IsThirdPerson());
    TestFalse(TEXT("Restored hat off"),Pawn->IsWearingHat());
    TestTrue(TEXT("Restored FPS counter on"),Pawn->ShowStats());
    TestEqual(TEXT("Restored framing=1"),int32(Pawn->FramingMode()),1);
    // Corrupt save check without mutating live session
    if(auto* BadRec=NewObject<UOceanRecord>())
    {
        BadRec->Bytes={1,2,3,4,5,6,7,8,9,10,11,12};
        UGameplayStatics::SaveGameToSlot(BadRec,TempSlot,0);
        TestFalse(TEXT("Corrupt save rejected"),FOceanHubAdapter::LoadSlot(*Pawn,TempSlot).bOk);
        TestEqual(TEXT("Live wood preserved on corrupt load"),Pawn->State().bag[ocean::Wood],14);
    }
    UGameplayStatics::DeleteGameInSlot(TempSlot,0);

    // Verify subscription fired and stops firing after Unsubscribe
    TestTrue(TEXT("Subscribers received updates"),SubHits>0);
    const int32 HitsBeforeUnsub=SubHits;
    Pawn->HubAdapter().Unsubscribe(SubId);
    Pawn->OpenScreen(EOceanScreen::Hub);
    Pawn->CloseMenu();
    TestEqual(TEXT("No updates after unsubscribe"),SubHits,HitsBeforeUnsub);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOceanFabTest,"OceanSurvival.Content.FabGrove",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOceanFabTest::RunTest(const FString& Parameters)
{
    TSet<FName> Available,Seen;
    for(const char* Key:island::groveSpecies) Available.Add(FName(UTF8_TO_TCHAR(Key)));
    for(const auto& Entry:oceanfab::Catalog)
    {
        const FName Key(UTF8_TO_TCHAR(Entry.Species));
        TestTrue(Entry.Package,Available.Contains(Key) && !Seen.Contains(Key));
        Seen.Add(Key);
        UStaticMesh* Model=Entry.Load();
        if(!TestNotNull(Entry.Package,Model)) continue;
        TestTrue(Entry.Package,Model->GetNumLODs()>0 && Model->GetNumTriangles(0)>0 &&
                 !Model->GetStaticMaterials().IsEmpty());
        for(const auto& Slot:Model->GetStaticMaterials())
            TestNotNull(Entry.Package,Slot.MaterialInterface.Get());

        const auto Box=Model->GetBoundingBox();
        FTransform Fit;
        if(!TestTrue(Entry.Package,Entry.Fit(Box,Fit))) continue;
        const FVector Root(127.,-523.,81.);
        const FTransform Pose(FQuat(FVector::UpVector,1.28),Root,FVector(1.4));
        const auto Placed=Fit*Pose;
        const auto Center=Box.GetCenter();
        const FVector Base(Entry.RootPivot?0.:Center.X,Entry.RootPivot?0.:Center.Y,Box.Min.Z);
        TestTrue(Entry.Package,Placed.TransformPosition(Base).Equals(Root+FVector(0.,0.,1.4*Entry.Bottom),.01));
        TestTrue(Entry.Package,(Box.GetSize()*Fit.GetScale3D()).Equals(
            FVector(Entry.Width,Entry.Depth,Entry.Top-Entry.Bottom),.01));
    }
    FTransform InvalidFit;
    TestFalse(TEXT("Reject an empty mesh"),oceanfab::Catalog[0].Fit(FBox(ForceInit),InvalidFit));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOceanArchipelagoTest,"OceanSurvival.Content.Archipelago",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOceanArchipelagoTest::RunTest(const FString& Parameters)
{
    TSet<FName> Keys;
    for(const char* Name:island::groveSpecies) Keys.Add(FName(UTF8_TO_TCHAR(Name)));
    for(const auto& Plant:oceanfab::Plants)
    {
        const FName Key(UTF8_TO_TCHAR(Plant.Key));
        TestTrue(Plant.Package,!Keys.Contains(Key) && FPackageName::DoesPackageExist(Plant.Package));
        Keys.Add(Key);
        const FBox TestBox(FVector(-135,-221,-10),FVector(146,237,710));
        const auto Transform=Plant.Place(TestBox);
        TestTrue(Plant.Package,FMath::IsNearlyEqual(TestBox.GetSize().Z*Transform.GetScale3D().Z,Plant.Height,.01)
                 && Transform.GetTranslation().Z==-Plant.Embed && Transform.GetScale3D().GetMin()>0.);
    }
    for(const auto& Entry:oceanfab::Accents)
    {
        const FName Key(UTF8_TO_TCHAR(Entry.Species));
        TestFalse(Entry.Package,Keys.Contains(Key));
        Keys.Add(Key);
        auto* Model=Entry.Load();
        if(!TestNotNull(Entry.Package,Model)) continue;
        FTransform Fit;
        TestTrue(Entry.Package,Entry.Fit(Model->GetBoundingBox(),Fit) && Model->GetNumLODs()>0 &&
            Model->GetNumTriangles(0)>0 && !Model->GetStaticMaterials().IsEmpty());
        for(const auto& Slot:Model->GetStaticMaterials())
            TestNotNull(Entry.Package,Slot.MaterialInterface.Get());
    }
    ocean::Game Session;
    TSet<FName> Routed;
    auto Tiles=island::vegetation(Session);
    oceanfab::DressEscarpments(Tiles);
    for(const auto& Tile:Tiles)
        for(const auto& Stem:Tile.objects)
        {
            if(Stem.source>=0) continue;
            Routed.Add(FName(UTF8_TO_TCHAR(oceanfab::Habitat(Stem,Stem.name,2))));
        }
    for(const auto& Key:Routed) TestTrue(*Key.ToString(),Keys.Contains(Key));
    for(int X=-8;X<=-3;X++)
    {
        std::vector<island::Instance> A,B;
        oceanfab::DressTide(A,X,-15);
        oceanfab::DressTide(B,X,-15);
        TestTrue(TEXT("Reproducible tideline"),A.size()==B.size());
        for(size_t I=0;I<std::min(A.size(),B.size());I++)
            TestTrue(TEXT("Anchored beach detail"),(A[I].position-B[I].position).len2()<1.e-8 &&
                A[I].scale==B[I].scale && std::abs(ocean::terrain(A[I].position)-A[I].base)<.04);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOceanRigTest,"OceanSurvival.ControlRig.Fingers",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOceanRigTest::RunTest(const FString& Parameters)
{
    using namespace oceanhand;
    FHands Hands;
    island::Library Models;
    TArray<uint8> Bytes;
    if(!TestTrue(TEXT("Binding data"), Hands.Load() &&
       FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Art/Island.osm"))) &&
       Models.read(Bytes.GetData(),Bytes.Num()))) return false;
    for(bool Spear:{false,true})
    {
        UControlRig* Rig=EvaluateGrip(GetTransientPackage(),Spear);
        if(!TestNotNull(Spear?TEXT("Spear rig"):TEXT("Axe rig"),Rig)) return false;
        auto* H=Rig->GetHierarchy();
        auto Transform=[H](int I){return H->GetGlobalTransform(FRigElementKey(Bone(I),ERigElementType::Bone));};
        const auto& Bind=Hands.Bind[Spear?1:0];
        scenery::Mesh Base;
        Base.asset(Models,Spear?"Thrust":"Grip");
        int First=Spear?int32(Models.parts.at("Grip").points.size()):0;
        if(!TestEqual(TEXT("Vertex count"),Base.P.Num()-First,Bind.Vertices.Num())) return false;
        for(int I=1;I<=Joints;++I)
        {
            FRigElementKey Key(Control(I),ERigElementType::Control);
            if(!TestTrue(*Key.Name.ToString(),H->Contains(Key))) return false;
            FTransform Before=Transform(I);
            int Other=I<=3?4:1;
            const auto Anchor=Transform(Other);
            TestTrue(TEXT("Bind pivot"),H->GetInitialGlobalTransform(FRigElementKey(Bone(I),ERigElementType::Bone))
                .GetLocation().Equals(Bind.Pivots[I],.001));
            auto Original=H->GetControlValue(Key);
            auto Change=Original.Get<FVector3f>();
            Change.Y+=12;
            H->SetControlValue(Key,FRigControlValue::Make(Change),ERigControlValueType::Current);
            Rig->Evaluate_AnyThread();
            TestFalse(*Bone(I).ToString(),Before.GetRotation().Equals(Transform(I).GetRotation(),.001));
            TestTrue(TEXT("Stationary pivot"),Before.GetLocation().Equals(Transform(I).GetLocation(),.001));
            TestTrue(TEXT("Fixed tool"),Transform(0).Equals(FTransform::Identity,.001));
            TestTrue(TEXT("Other finger isolated"),Transform(Other).Equals(Anchor,.001));
            scenery::Mesh Posed=Base;
            PoseGrip(Posed,First,Spear,Rig);
            scenery::Mesh Rest=Base;
            H->SetControlValue(Key,Original,ERigControlValueType::Current);
            Rig->Evaluate_AnyThread();
            PoseGrip(Rest,First,Spear,Rig);
            int Changed=0,Tip=0;
            const int Last=((I-1)/3+1)*3;
            for(int J=0;J<Bind.Vertices.Num();++J)
                if(!Posed.P[J+First].Equals(Rest.P[J+First],.001))
                {
                    ++Changed;
                    if(Bind.Vertices[J].Bones[0]==Last && Bind.Vertices[J].Weights[0]>.999f) ++Tip;
                }
            TestTrue(TEXT("Distal pad and nail follow the chain"),Tip>=100);
            TestTrue(TEXT("Skin follows selected joint"),Changed>25);
            TestTrue(TEXT("Restored"),Before.Equals(Transform(I),.001));
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOceanGeometryTest,"OceanSurvival.Geometry.Buffers",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOceanGeometryTest::RunTest(const FString& Parameters)
{
    const auto Valid=[](const scenery::Mesh& Part)
    {
        if(Part.P.IsEmpty() || Part.P.Num()!=Part.N.Num() || Part.P.Num()!=Part.Colors.Num()) return false;
        if(Part.Indices.IsEmpty() || Part.Indices.Num()%3!=0) return false;
        for(int32 Id:Part.Indices) if(!Part.P.IsValidIndex(Id)) return false;
        for(auto& Position:Part.P) if(Position.ContainsNaN()) return false;
        return true;
    };
    ocean::Game Session;
    for(const auto& Island:ocean::islands)
    {
        scenery::LandGrid Grid(Island);
        TArray<FVector> Border;
        Border.SetNum(Grid.North.Num());
        int32 Triangles=0;
        for(int Y=0;Y<Grid.East.Num()-1;Y+=scenery::LandGrid::Cells)
        {
            TArray<FVector> Previous;
            for(int X=0;X<Grid.North.Num()-1;X+=scenery::LandGrid::Cells)
            {
                scenery::Mesh Land;
                Land.land(Grid,X,Y);
                if(!TestTrue(TEXT("Terrain buffers"),Valid(Land) && Land.P.Num()==Land.Field.Num() &&
                    Land.P.Num()==Land.Extra.Num())) return false;
                const int Row=FMath::Min(scenery::LandGrid::Cells+1,Grid.North.Num()-X);
                Triangles+=Land.Indices.Num()/3;
                for(int I=0;I<Row;I++)
                {
                    // The previous tile already replaced its shared corner.
                    if(Y && (!X || I) && !TestTrue(TEXT("East seam"),Land.P[I]==Border[X+I])) return false;
                    Border[X+I]=Land.P[Land.P.Num()-Row+I];
                }
                const int Rows=Land.P.Num()/Row;
                if(!X) Previous.SetNum(Rows);
                for(int I=0;I<Rows;I++)
                {
                    if(X && !TestTrue(TEXT("North seam"),Land.P[I*Row]==Previous[I])) return false;
                    Previous[I]=Land.P[(I+1)*Row-1];
                }
            }
        }
        TestEqual(TEXT("Exact terrain coverage"),Triangles,2*(Grid.North.Num()-1)*(Grid.East.Num()-1));
    }
    island::Library Models;
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Art/Island.osm"))) ||
       !Models.read(Bytes.GetData(),Bytes.Num()))
    {
        AddError(TEXT("Missing or corrupt Island.osm"));
        return false;
    }
    TestTrue(TEXT("Separate wrist ranges"),Models.parts.at("Thrust").points.size()==
        Models.parts.at("Grip").points.size()+Models.parts.at("Left").points.size());
    for(const auto& Pair:Models.parts)
    {
        scenery::Mesh Detail;
        Detail.asset(Models,Pair.first.c_str(),{30,12},.5,.62,.85);
        TestTrue(TEXT("Transformed art buffers"),Valid(Detail) && Detail.P.Num()==Detail.Tangents.Num() &&
            Detail.P.Num()==Detail.UV.Num() && Detail.P.Num()==Detail.Extra.Num() && Detail.P.Num()==Detail.Aux.Num() && Detail.P.Num()==Detail.Field.Num());
    }
    scenery::SeaMesh A,B;
    scenery::Mesh Props;
    scenery::Mesh River;
    River.watercourse(Session);
    TestTrue(TEXT("Stream, falls and spray"),Valid(River) && River.P.Num()==River.Aux.Num() && River.P.Num()==River.UV.Num() &&
        River.P.Num()==River.Field.Num() && River.P.Num()==River.Extra.Num());
    A.waves(Session.pos,0);
    B.waves({128,600},7);
    TestTrue(TEXT("Constant wave topology"),Valid(A) && Valid(B) && A.Indices==B.Indices);
    if(!TestTrue(TEXT("Split water coordinates"),A.P.Num()==A.Extra.Num() && B.P.Num()==B.Extra.Num() &&
        A.P.Num()==A.UV.Num() && B.P.Num()==B.UV.Num())) return false;
    auto Quantized=[](double Value) { return double(float(FFloat16(float(Value)))); };
    for(int32 Index=0;Index<B.P.Num();Index+=47)
    {
        FVector2D Local=B.UV[Index],Tile=B.Extra[Index];
        FVector2D Projected(Quantized(Local.X)+Quantized(Tile.X),Quantized(Local.Y)+Quantized(Tile.Y));
        FVector2D Expected(B.P[Index].X*.01,B.P[Index].Y*.01);
        if(!TestTrue(TEXT("Half precision sea coordinates within 3 mm"),Projected.Equals(Expected,.003))) return false;
    }
    TestTrue(TEXT("Swell derivatives"),A.P.Num()==A.Field.Num() && B.P.Num()==B.Field.Num());
    for(int32 Index=0;Index<A.Field.Num();Index+=79)
    {
        auto Slope=A.Field[Index];
        auto Expected=FVector(-Slope.X,-Slope.Y,1.).GetSafeNormal();
        TestTrue(TEXT("Wave normal matches the displacement field"),A.N[Index].Equals(Expected,1.e-6));
    }
    // Reuse and move across a cell, including a reversal of the time of day.
    for(double Offset:{0.,.01,.27,-.39})
    {
        const ocean::V Eye=Session.pos+ocean::V{Offset,Offset*.53};
        const double Clock=233.+Offset;
        A.waves(Eye,Clock);
        scenery::SeaMesh Fresh;
        Fresh.waves(Eye,Clock);
        TestTrue(TEXT("Cached sea equals fresh grid"),A.P==Fresh.P && A.Field==Fresh.Field &&
            A.Aux==Fresh.Aux && A.UV==Fresh.UV && A.Extra==Fresh.Extra && A.Indices==Fresh.Indices);
        const int32 Mid=A.P.Num()/2;
        const auto Check=island::sampleWater({A.P[Mid].X*.01,A.P[Mid].Y*.01},Clock);
        TestTrue(TEXT("Center matches physics"),std::abs(100.*Check.height-A.P[Mid].Z)<1.e-6 &&
            std::abs(A.Aux[Mid].X-Check.depth)<1.e-6);
    }
    for(ocean::V Eye:{ocean::V{-63.,-90.},ocean::V{-22.,-75.},ocean::V{128.,600.}})
    {
        B.waves(Eye,303.);
        scenery::SeaMesh Fresh;
        Fresh.waves(Eye,303.);
        TestTrue(TEXT("Shore, dry land and deep water restore identical normals and depth"),
            B.N==Fresh.N && B.P==Fresh.P && B.Field==Fresh.Field && B.Aux==Fresh.Aux);
    }
    for(int I=0;I<13;I++) Props.resource(Session.sources[I]);
    for(auto Kind:{ocean::Fire,ocean::Raft,ocean::Hut}) Props.building({Kind,Session.pos,1.0},0);
    TestTrue(TEXT("Prop buffers"),Valid(Props));
    return true;
}
#endif
