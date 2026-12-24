#include "OceanHubAdapter.h"
#include "../Core/Stream.h"
#include "../Core/Weather.h"
#include "../Gameplay/OceanPawn.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
const TCHAR* DeviceSettingsSection = TEXT("Ocean.DeviceSettings");

FString Utf(const std::string& Value)
{
    return FString(UTF8_TO_TCHAR(Value.c_str()));
}

const TCHAR* BuildingKindTag(ocean::Item Kind)
{
    switch (Kind)
    {
        case ocean::Fire: return TEXT("campfire");
        case ocean::Hut:  return TEXT("house");
        case ocean::Raft: return TEXT("raft");
        default:          return TEXT("structure");
    }
}

const TCHAR* BuildingBaseName(ocean::Item Kind)
{
    switch (Kind)
    {
        case ocean::Fire: return TEXT("Lửa trại");
        case ocean::Hut:  return TEXT("Nhà gỗ");
        case ocean::Raft: return TEXT("Bè gỗ");
        default:          return TEXT("Công trình");
    }
}

FString BuildingWaypointId(const ocean::Structure& B, int32 IndexFallback)
{
    const uint32 Uid = B.uid ? B.uid : uint32(100000 + IndexFallback);
    return FString::Printf(TEXT("building:%s:%u"), BuildingKindTag(B.kind), Uid);
}
}

const TArray<FOceanHubItemMeta>& FOceanHubAdapter::Catalog()
{
    // Exact 4x4 atlas grid mapping matching data/hub.json and originals/items.png.
    // Real game balance numbers are preserved in descriptions.
    static const TArray<FOceanHubItemMeta> Entries = {
        { FName(TEXT("wood")),         ocean::Wood,    0, 0, TEXT("Gỗ"),           TEXT("Dùng để nhóm lửa, chế tạo công cụ, dựng nhà và đóng bè.") },
        { FName(TEXT("stone")),        ocean::Stone,   1, 0, TEXT("Đá"),           TEXT("Dùng làm đầu công cụ và viền bếp lửa trại.") },
        { FName(TEXT("palm_leaf")),    ocean::Leaf,    2, 0, TEXT("Lá cọ"),        TEXT("Buộc công cụ, lợp mái nhà gỗ và kết bè.") },
        { FName(TEXT("coconut")),      ocean::Coconut, 3, 0, TEXT("Dừa"),          TEXT("Uống nước dừa để hồi 34 điểm nước và 12 điểm thức ăn.") },
        { FName(TEXT("seafood")),      ocean::RawFish, 0, 1, TEXT("Hải sản tươi"), TEXT("Nướng trên lửa trại (khi đứng gần) để tạo đồ nướng.") },
        { FName(TEXT("grilled_food")), ocean::Cooked,  1, 1, TEXT("Đồ nướng"),     TEXT("Ăn để hồi 43 điểm thức ăn và 4 điểm nước.") },
        { FName(TEXT("axe")),          ocean::Axe,     2, 1, TEXT("Rìu đá"),       TEXT("Chặt cây dừa sau ba nhát để thu gỗ, lá cọ và dừa.") },
        { FName(TEXT("spear")),        ocean::Spear,   3, 1, TEXT("Giáo"),         TEXT("Săn cá ở vùng nước nông và bắt cua trên cát.") },
        { FName(TEXT("hammer")),       ocean::Hammer,  0, 2, TEXT("Búa đá"),       TEXT("Dùng để dựng nhà gỗ và đóng bè vượt biển.") },
        { FName(TEXT("cleaver")),      ocean::Cleaver, 1, 2, TEXT("Dao phay"),     TEXT("Chặt dừa sau hai nhát, săn cá và bắt cua. Rèn tại lửa trại.") },
        { FName(TEXT("campfire")),     ocean::Fire,    2, 2, TEXT("Lửa trại"),     TEXT("Nướng hải sản tươi và rèn dao phay. Đặt trên nền đất khô.") },
        { FName(TEXT("house")),        ocean::Hut,     3, 2, TEXT("Nhà gỗ"),       TEXT("Đặt điểm hồi sinh và nghỉ đến bình minh. Cần búa đá và nền phẳng.") },
        { FName(TEXT("raft")),         ocean::Raft,    0, 3, TEXT("Bè gỗ"),        TEXT("Di chuyển giữa các đảo. Cần búa đá và đặt ở vùng nước đủ sâu.") }
    };
    return Entries;
}

const FOceanHubItemMeta* FOceanHubAdapter::FindMeta(FName ItemId)
{
    for (const auto& Entry : Catalog())
    {
        if (Entry.Id == ItemId) return &Entry;
    }
    return nullptr;
}

const FOceanHubItemMeta* FOceanHubAdapter::FindMeta(ocean::Item Item)
{
    for (const auto& Entry : Catalog())
    {
        if (Entry.Item == Item) return &Entry;
    }
    return nullptr;
}

FName FOceanHubAdapter::IdForItem(ocean::Item Item)
{
    if (const auto* Meta = FindMeta(Item)) return Meta->Id;
    return NAME_None;
}

ocean::Item FOceanHubAdapter::ItemForId(FName ItemId)
{
    if (const auto* Meta = FindMeta(ItemId)) return Meta->Item;
    return ocean::Count;
}

bool FOceanHubAdapter::AtlasCellForItem(ocean::Item Item, int32& OutCol, int32& OutRow)
{
    if (const auto* Meta = FindMeta(Item))
    {
        OutCol = Meta->AtlasCol;
        OutRow = Meta->AtlasRow;
        return true;
    }
    return false;
}

FString FOceanHubAdapter::QualityLabel(int32 Level)
{
    switch (Level)
    {
        case 0: return TEXT("Hiệu năng");
        case 2: return TEXT("Điện ảnh");
        default: return TEXT("Cân bằng");
    }
}

FString FOceanHubAdapter::QualityDetail(int32 Level)
{
    switch (Level)
    {
        case 0: return TEXT("75% độ phân giải · Ưu tiên FPS cao nhất");
        case 2: return TEXT("100% độ phân giải gốc · Lumen GI + Phản xạ · V16 + Fab tối ưu");
        default: return TEXT("75% độ phân giải · Lumen GI cân bằng hình ảnh và tốc độ");
    }
}

FString FOceanHubAdapter::CardinalShort(double Rad)
{
    static const TCHAR* Names[] = { TEXT("B"), TEXT("ĐB"), TEXT("Đ"), TEXT("ĐN"), TEXT("N"), TEXT("TN"), TEXT("T"), TEXT("TB") };
    const double Deg = std::fmod(Rad * 360. / ocean::tau + 3600., 360.);
    const int32 Idx = int32(std::floor((Deg + 22.5) / 45.)) % 8;
    return Names[Idx];
}

FString FOceanHubAdapter::CardinalFull(double Rad)
{
    static const TCHAR* Names[] = { TEXT("Bắc"), TEXT("Đông Bắc"), TEXT("Đông"), TEXT("Đông Nam"), TEXT("Nam"), TEXT("Tây Nam"), TEXT("Tây"), TEXT("Tây Bắc") };
    const double Deg = std::fmod(Rad * 360. / ocean::tau + 3600., 360.);
    const int32 Idx = int32(std::floor((Deg + 22.5) / 45.)) % 8;
    return Names[Idx];
}

int32 FOceanHubAdapter::BearingDegrees(ocean::V Delta)
{
    return (int32(std::lround(std::atan2(Delta.y, Delta.x) * 360. / ocean::tau)) + 360) % 360;
}

int32 FOceanHubAdapter::JourneyStep(const ocean::Game& G)
{
    const bool Goals[] = {
        G.ateFruit, G.bag[ocean::Axe] > 0, G.has(ocean::Fire), G.bag[ocean::Spear] > 0,
        G.fished, G.cooked, G.bag[ocean::Hammer] > 0, G.has(ocean::Hut), G.has(ocean::Raft),
        G.landed, G.visited == 7
    };
    for (int32 I = 0; I < 11; ++I)
    {
        if (!Goals[I]) return I;
    }
    return 11;
}

const TCHAR* FOceanHubAdapter::MilestoneTitle(int32 Step)
{
    static const TCHAR* Titles[11] = {
        TEXT("Tìm thức ăn đầu tiên"),
        TEXT("Chế tạo rìu đá"),
        TEXT("Dựng lửa trại"),
        TEXT("Chế tạo giáo săn"),
        TEXT("Săn cá ven bờ"),
        TEXT("Nướng hải sản"),
        TEXT("Chế tạo búa đá"),
        TEXT("Dựng nhà gỗ trú ẩn"),
        TEXT("Đóng bè vượt biển"),
        TEXT("Đặt chân lên đảo mới"),
        TEXT("Khám phá đủ 3 đảo")
    };
    return (Step >= 0 && Step < 11) ? Titles[Step] : TEXT("Sinh tồn tự do trên quần đảo");
}

TArray<FOceanHubWaypoint> FOceanHubAdapter::BuildWaypoints(const ocean::Game& G, const FString& PinnedId)
{
    TArray<FOceanHubWaypoint> Result;
    auto Push = [&](FString Id, FString Name, FString Subtitle, ocean::V Pos, bool bBuilding, ocean::Item Kind, bool bDiscovered)
    {
        FOceanHubWaypoint W;
        W.Id = MoveTemp(Id);
        W.Name = MoveTemp(Name);
        W.Subtitle = MoveTemp(Subtitle);
        W.WorldPos = Pos;
        const ocean::V Delta = Pos - G.pos;
        W.DistanceMeters = Delta.len();
        W.BearingDegrees = BearingDegrees(Delta);
        W.CardinalDir = CardinalShort(std::atan2(Delta.y, Delta.x));
        W.bIsBuilding = bBuilding;
        W.BuildingKind = Kind;
        W.bDiscovered = bDiscovered;
        W.bPinned = (!PinnedId.IsEmpty() && W.Id == PinnedId);
        Result.Add(MoveTemp(W));
    };

    Push(TEXT("landmark:thac_may"), TEXT("Thác Mây"), TEXT("Đảo Bình Minh"), creek::center(112.), false, ocean::Count, true);
    Push(TEXT("landmark:spawn"), TEXT("Bãi khởi hành"), TEXT("Đảo Bình Minh"), ocean::spawnPoint(), false, ocean::Count, true);
    const bool SeenCoral = (G.visited & 2) != 0;
    const bool SeenRock = (G.visited & 4) != 0;
    Push(TEXT("island:san_ho"), Utf(ocean::islands[1].name), SeenCoral ? TEXT("Đã khám phá") : TEXT("Chưa khám phá"),
        ocean::islands[1].center, false, ocean::Count, SeenCoral);
    Push(TEXT("island:mom_da"), Utf(ocean::islands[2].name), SeenRock ? TEXT("Đã khám phá") : TEXT("Chưa khám phá"),
        ocean::islands[2].center, false, ocean::Count, SeenRock);

    int32 KindTotals[ocean::Count] = {};
    for (const auto& B : G.buildings)
    {
        if (B.kind < ocean::Count) ++KindTotals[B.kind];
    }
    int32 KindSeen[ocean::Count] = {};
    for (int32 I = 0; I < int32(G.buildings.size()); ++I)
    {
        const auto& B = G.buildings[I];
        const int32 Ordinal = ++KindSeen[B.kind];
        FString Label = BuildingBaseName(B.kind);
        if (KindTotals[B.kind] > 1)
        {
            Label += FString::Printf(TEXT(" #%d"), Ordinal);
        }
        Push(BuildingWaypointId(B, I), MoveTemp(Label), TEXT("Công trình của bạn"), B.pos, true, B.kind, true);
    }
    return Result;
}

FOceanHubSnapshot FOceanHubAdapter::ReadSnapshot(const AOceanPawn& Pawn)
{
    FOceanHubSnapshot S;
    const auto& G = Pawn.State();
    const auto Sky = ocean::climate(G.time);

    const int32 AreaIdx = ocean::islandAt(G.pos);
    S.AreaName = AreaIdx < 0 ? TEXT("Biển khơi") : Utf(ocean::islands[AreaIdx].name);
    S.Day = G.day();
    const int32 TotalMinutes = int32(G.hour() * 60.0);
    S.Hour = (TotalMinutes / 60) % 24;
    S.Minute = TotalMinutes % 60;

    if (Sky.rain > .09)
    {
        S.WeatherLabel = TEXT("Mưa rào");
        S.WeatherIcon = 14;
    }
    else if (Sky.cloud > .41)
    {
        S.WeatherLabel = TEXT("Nhiều mây");
        S.WeatherIcon = 13;
    }
    else if (G.hour() < 6. || G.hour() > 18.)
    {
        S.WeatherLabel = TEXT("Đêm trên biển");
        S.WeatherIcon = 15;
    }
    else
    {
        S.WeatherLabel = TEXT("Trời nắng");
        S.WeatherIcon = 7;
    }

    S.WindLabel = Sky.force > .72 ? TEXT("Gió mạnh") : (Sky.force > .42 ? TEXT("Gió vừa") : TEXT("Gió nhẹ"));
    S.WindCardinal = CardinalFull(std::atan2(Sky.wind.y, Sky.wind.x));

    S.JourneyStep = JourneyStep(G);
    S.bJourneyComplete = (S.JourneyStep >= 11);
    S.MissionTitle = S.bJourneyComplete ? TEXT("Tự do khám phá") : MilestoneTitle(S.JourneyStep);
    S.ObjectiveText = Utf(G.objective());
    if (S.JourneyStep < 10)
    {
        S.NextStepNote = FString(TEXT("Tiếp theo  →  ")) + MilestoneTitle(S.JourneyStep + 1);
    }
    else if (S.JourneyStep == 10)
    {
        S.NextStepNote = TEXT("Đã xong  ·  ") + FString(MilestoneTitle(9));
    }
    else
    {
        S.NextStepNote = TEXT("Đã hoàn thành hành trình chính");
    }

    S.Health = G.health;
    S.Water = G.water;
    S.Food = G.food;
    S.Energy = G.energy;
    S.Oxygen = G.oxygen;
    S.bShowOxygen = G.oxygen < 99.9 || G.swimming || G.diving();

    const FLinearColor MintCol = FLinearColor::FromSRGBColor(FColor(0x90, 0xE4, 0xC8));
    const FLinearColor GoldCol = FLinearColor::FromSRGBColor(FColor(0xFF, 0xD5, 0x94));
    const FLinearColor SkyCol  = FLinearColor::FromSRGBColor(FColor(0x83, 0xD9, 0xFF));
    const FLinearColor RedCol  = FLinearColor::FromSRGBColor(FColor(0xFF, 0x6B, 0x5E));

    if (G.diving())                        { S.SurvivalStatusText = TEXT("Đang lặn sâu");  S.SurvivalStatusColor = SkyCol; }
    else if (G.riding())                   { S.SurvivalStatusText = TEXT("Đang lái bè gỗ"); S.SurvivalStatusColor = GoldCol; }
    else if (G.health < 30.)               { S.SurvivalStatusText = TEXT("Nguy kịch");      S.SurvivalStatusColor = RedCol; }
    else if (G.water < 25.)                { S.SurvivalStatusText = TEXT("Đang khát nước"); S.SurvivalStatusColor = SkyCol; }
    else if (G.food < 25.)                 { S.SurvivalStatusText = TEXT("Đang đói bụng");  S.SurvivalStatusColor = GoldCol; }
    else if (G.exhausted || G.energy < 25.) { S.SurvivalStatusText = TEXT("Đang mệt mỏi");  S.SurvivalStatusColor = GoldCol; }
    else if (G.swimming)                   { S.SurvivalStatusText = TEXT("Đang bơi");       S.SurvivalStatusColor = MintCol; }
    else                                   { S.SurvivalStatusText = TEXT("Ổn định");        S.SurvivalStatusColor = MintCol; }

    for (int32 I = 0; I < int32(ocean::Count); ++I) S.BagCounts[I] = G.bag[I];
    S.OwnedBagTypes = 0;
    for (int32 I = 0; I < 10; ++I)
    {
        if (G.bag[ocean::bagOrder[I]] > 0) ++S.OwnedBagTypes;
    }
    S.ToolsOwned = int32(G.bag[ocean::Axe] > 0) + int32(G.bag[ocean::Spear] > 0)
        + int32(G.bag[ocean::Hammer] > 0) + int32(G.bag[ocean::Cleaver] > 0);
    S.FireCount = Pawn.BuiltCount(ocean::Fire);
    S.HutCount = Pawn.BuiltCount(ocean::Hut);
    S.RaftCount = Pawn.BuiltCount(ocean::Raft);
    S.EquippedItem = G.held;
    S.EquippedId = IdForItem(G.held);
    S.SelectedBagItem = Pawn.SelectedBagItem();
    S.SelectedRecipeItem = ocean::Item(Pawn.SelectedRecipe());

    constexpr int32 RecipeCount = int32(sizeof(ocean::recipes) / sizeof(ocean::recipes[0]));
    S.Recipes.Reserve(RecipeCount);
    for (int32 I = 0; I < RecipeCount; ++I)
    {
        const ocean::Item Out = ocean::recipes[I];
        const ocean::Price P = ocean::price(Out);
        FOceanHubRecipeInfo R;
        R.OutputId = IdForItem(Out);
        R.OutputItem = Out;
        R.WoodCost = P.wood;
        R.StoneCost = P.stone;
        R.LeafCost = P.leaf;
        R.bOwnedTool = ocean::isTool(Out) && G.bag[Out] > 0;
        const std::string Reason = G.need(Out);
        R.bReady = Reason.empty();
        R.LockReason = Utf(Reason);
        S.Recipes.Add(MoveTemp(R));
    }

    if (G.plan != ocean::Count)
    {
        const ocean::Preview P = G.preview();
        S.Placement.bActive = true;
        S.Placement.StructureItem = G.plan;
        S.Placement.StructureId = IdForItem(G.plan);
        S.Placement.RequestId = Pawn.ActivePlacementRequest();
        S.Placement.WorldPos = P.object.pos;
        S.Placement.RotationDegrees = FMath::Fmod(float(FMath::RadiansToDegrees(G.turn)) + 3600.f, 360.f);
        S.Placement.bValid = P.reason.empty();
        S.Placement.BlockReason = Utf(P.reason);
    }

    S.IslandsFound = (G.visited & 1) + ((G.visited >> 1) & 1) + ((G.visited >> 2) & 1);
    S.PinnedWaypointId = Pawn.PinnedWaypointId();
    S.SelectedWaypointId = Pawn.SelectedWaypointId();
    S.Waypoints = BuildWaypoints(G, S.PinnedWaypointId);
    S.SelectedWaypointIndex = 0;
    S.PinnedWaypointIndex = -1;
    for (int32 I = 0; I < S.Waypoints.Num(); ++I)
    {
        if (S.Waypoints[I].Id == S.SelectedWaypointId) S.SelectedWaypointIndex = I;
        if (!S.PinnedWaypointId.IsEmpty() && S.Waypoints[I].Id == S.PinnedWaypointId) S.PinnedWaypointIndex = I;
    }

    S.Settings.QualityPreset = Pawn.QualityLevel();
    S.Settings.bThirdPerson = Pawn.IsThirdPerson();
    S.Settings.bWearHat = Pawn.IsWearingHat();
    S.Settings.bShowStats = Pawn.ShowStats();
    S.Settings.FramingMode = Pawn.FramingMode();
    S.FrameRate = Pawn.FrameRate();
    S.bHasSave = Pawn.CanContinue();
    return S;
}

uint64 FOceanHubAdapter::Subscribe(FListener Listener)
{
    const uint64 Handle = NextHandle++;
    Listeners.Add(Handle, MoveTemp(Listener));
    return Handle;
}

void FOceanHubAdapter::Unsubscribe(uint64 Handle)
{
    Listeners.Remove(Handle);
}

void FOceanHubAdapter::ClearSubscribers()
{
    Listeners.Empty();
}

void FOceanHubAdapter::NotifyChanged(const AOceanPawn& Pawn) const
{
    if (Listeners.IsEmpty()) return;
    const FOceanHubSnapshot Snapshot = ReadSnapshot(Pawn);
    for (const auto& Pair : Listeners)
    {
        if (Pair.Value) Pair.Value(Snapshot);
    }
}

FOceanHubResult FOceanHubAdapter::UseItem(AOceanPawn& Pawn, FName ItemId)
{
    const ocean::Item Item = ItemForId(ItemId);
    if (Item >= ocean::Count) return { false, TEXT("Vật phẩm không hợp lệ") };
    auto& G = Pawn.MutableState();
    if (G.dead()) return { false, TEXT("Không thể thao tác lúc này") };
    if (G.bag[Item] <= 0)
    {
        const FString Msg = FString(TEXT("Chưa có ")) + Utf(ocean::names[Item]);
        G.say(std::string(TCHAR_TO_UTF8(*Msg)));
        return { false, Msg };
    }
    if (Item == ocean::RawFish)
    {
        const std::string Reason = G.cookReason(3.5);
        if (!Reason.empty())
        {
            G.say(Reason);
            return { false, Utf(Reason) };
        }
        G.cookAtCampfire(3.5);
        Pawn.HubAdapter().NotifyChanged(Pawn);
        return { true, TEXT("Đã nướng hải sản tại lửa trại.") };
    }
    if (Item == ocean::Coconut || Item == ocean::Cooked)
    {
        const bool bFruit = (Item == ocean::Coconut);
        G.water = std::min(100., G.water + (bFruit ? 34. : 4.));
        G.food = std::min(100., G.food + (bFruit ? 12. : 43.));
        if (bFruit) G.ateFruit = true;
        --G.bag[Item];
        if (G.bag[Item] == 0 && G.held == Item) G.held = ocean::Count;
        const FString Msg = bFruit
            ? TEXT("Đã uống nước dừa (+34 Nước, +12 Thức ăn)")
            : TEXT("Đã ăn đồ nướng (+43 Thức ăn, +4 Nước)");
        G.say(std::string(TCHAR_TO_UTF8(*Msg)));
        Pawn.HubAdapter().NotifyChanged(Pawn);
        return { true, Msg };
    }
    if (ocean::isTool(Item))
    {
        return EquipItem(Pawn, ItemId);
    }
    return { false, TEXT("Nguyên liệu dùng để chế tạo hoặc xây dựng") };
}

FOceanHubResult FOceanHubAdapter::EquipItem(AOceanPawn& Pawn, FName ItemId)
{
    auto& G = Pawn.MutableState();
    if (G.dead()) return { false, TEXT("Không thể thao tác lúc này") };
    if (ItemId.IsNone())
    {
        G.equip(ocean::Count);
        G.say("Đã cất công cụ.");
        Pawn.HubAdapter().NotifyChanged(Pawn);
        return { true, TEXT("Đã cất công cụ.") };
    }
    const ocean::Item Item = ItemForId(ItemId);
    if (Item >= ocean::Count || ocean::isBuilding(Item))
    {
        return { false, TEXT("Không thể trang bị vật phẩm này") };
    }
    if (G.bag[Item] <= 0)
    {
        const FString Msg = FString(TEXT("Chưa có ")) + Utf(ocean::names[Item]);
        G.say(std::string(TCHAR_TO_UTF8(*Msg)));
        return { false, Msg };
    }
    if (G.held == Item)
    {
        G.equip(ocean::Count);
        G.say("Đã cất công cụ.");
        Pawn.HubAdapter().NotifyChanged(Pawn);
        return { true, TEXT("Đã cất công cụ.") };
    }
    G.equip(Item);
    const FString Msg = FString(TEXT("Đã trang bị ")) + Utf(ocean::names[Item]);
    G.say(std::string(TCHAR_TO_UTF8(*Msg)));
    Pawn.HubAdapter().NotifyChanged(Pawn);
    return { true, Msg };
}

FOceanHubResult FOceanHubAdapter::CraftItem(AOceanPawn& Pawn, FName RecipeId)
{
    const ocean::Item Item = ItemForId(RecipeId);
    if (!ocean::isCraftable(Item)) return { false, TEXT("Công thức không hợp lệ") };
    auto& G = Pawn.MutableState();
    const std::string Missing = G.need(Item);
    if (!Missing.empty())
    {
        G.say(Missing);
        return { false, Utf(Missing) };
    }
    if (ocean::isBuilding(Item))
    {
        uint64 RequestId = 0;
        return BeginPlacement(Pawn, RecipeId, RequestId);
    }
    G.craft(Item);
    Pawn.HubAdapter().NotifyChanged(Pawn);
    return { true, Utf(G.notice) };
}

FOceanHubResult FOceanHubAdapter::BeginPlacement(AOceanPawn& Pawn, FName StructureId, uint64& OutRequestId)
{
    OutRequestId = 0;
    const ocean::Item Item = ItemForId(StructureId);
    if (!ocean::isBuilding(Item)) return { false, TEXT("Công trình không hợp lệ") };
    auto& G = Pawn.MutableState();
    const std::string Missing = G.need(Item);
    if (!Missing.empty())
    {
        G.say(Missing);
        return { false, Utf(Missing) };
    }
    // Keep preview completely separate from material deduction.
    G.plan = Item;
    G.turn = 0.;
    OutRequestId = Pawn.AllocatePlacementRequest();
    G.say("Xem trước vị trí: R xoay 30°, chuột trái/Enter đặt, Q hủy.");
    Pawn.CloseMenu();
    Pawn.HubAdapter().NotifyChanged(Pawn);
    return { true, Utf(G.notice) };
}

FOceanHubResult FOceanHubAdapter::RotatePlacement(AOceanPawn& Pawn, float DeltaDegrees)
{
    auto& G = Pawn.MutableState();
    if (G.plan == ocean::Count) return { false, TEXT("Chưa mở xem trước công trình") };
    G.turn = std::remainder(G.turn + FMath::DegreesToRadians(double(DeltaDegrees)), ocean::tau);
    Pawn.HubAdapter().NotifyChanged(Pawn);
    return { true, TEXT("Đã xoay bản xem trước") };
}

FOceanHubResult FOceanHubAdapter::CancelPlacement(AOceanPawn& Pawn)
{
    auto& G = Pawn.MutableState();
    if (G.plan == ocean::Count && Pawn.ActivePlacementRequest() == 0)
    {
        return { false, TEXT("Không có bản xem trước đang mở") };
    }
    G.plan = ocean::Count;
    Pawn.ClearPlacementRequest();
    G.say("Đã hủy xem trước công trình.");
    Pawn.HubAdapter().NotifyChanged(Pawn);
    return { true, TEXT("Đã hủy xem trước công trình.") };
}

FOceanHubResult FOceanHubAdapter::ConfirmPlacement(AOceanPawn& Pawn, uint64 RequestId)
{
    auto& G = Pawn.MutableState();
    if (G.plan == ocean::Count)
    {
        return { false, TEXT("Không có công trình đang xem trước") };
    }
    // Idempotency guard: prevent double-click / repeated confirmation from deducting twice.
    if (!Pawn.ValidatePlacementRequest(RequestId))
    {
        return { false, TEXT("Yêu cầu đặt công trình đã được xử lý hoặc không hợp lệ") };
    }
    // Re-validate inventory, tools, terrain, water depth, stream and overlaps right now.
    const ocean::Preview Preview = G.preview();
    if (!Preview.reason.empty())
    {
        G.say(Preview.reason);
        return { false, Utf(Preview.reason) };
    }
    const size_t CountBefore = G.buildings.size();
    G.place();
    if (G.buildings.size() <= CountBefore)
    {
        return { false, Utf(G.notice) };
    }
    Pawn.MarkPlacementConfirmed(RequestId);
    ReconcileWaypoints(Pawn);
    Pawn.HubAdapter().NotifyChanged(Pawn);
    return { true, Utf(G.notice) };
}

FOceanHubResult FOceanHubAdapter::SelectWaypoint(AOceanPawn& Pawn, const FString& WaypointId)
{
    const auto Waypoints = BuildWaypoints(Pawn.State(), Pawn.PinnedWaypointId());
    for (int32 I = 0; I < Waypoints.Num(); ++I)
    {
        if (Waypoints[I].Id == WaypointId)
        {
            Pawn.SetSelectedWaypointInternal(WaypointId, I);
            Pawn.HubAdapter().NotifyChanged(Pawn);
            return { true, Waypoints[I].Name };
        }
    }
    return { false, TEXT("Không tìm thấy điểm đến") };
}

FOceanHubResult FOceanHubAdapter::SetWaypoint(AOceanPawn& Pawn, const FString& WaypointId)
{
    const auto Waypoints = BuildWaypoints(Pawn.State(), Pawn.PinnedWaypointId());
    for (int32 I = 0; I < Waypoints.Num(); ++I)
    {
        if (Waypoints[I].Id == WaypointId)
        {
            Pawn.SetSelectedWaypointInternal(WaypointId, I);
            Pawn.SetPinnedWaypointInternal(WaypointId, I);
            const FString Msg = FString(TEXT("Đã ghim la bàn: ")) + Waypoints[I].Name;
            Pawn.MutableState().say(std::string(TCHAR_TO_UTF8(*Msg)));
            Pawn.HubAdapter().NotifyChanged(Pawn);
            return { true, Msg };
        }
    }
    return { false, TEXT("Điểm đến không còn tồn tại") };
}

FOceanHubResult FOceanHubAdapter::ClearWaypoint(AOceanPawn& Pawn)
{
    if (Pawn.PinnedWaypointId().IsEmpty())
    {
        return { false, TEXT("Chưa có điểm ghim") };
    }
    Pawn.SetPinnedWaypointInternal(FString(), -1);
    Pawn.MutableState().say("Đã bỏ ghim la bàn.");
    Pawn.HubAdapter().NotifyChanged(Pawn);
    return { true, TEXT("Đã bỏ ghim la bàn.") };
}

bool FOceanHubAdapter::ReconcileWaypoints(AOceanPawn& Pawn)
{
    const auto Waypoints = BuildWaypoints(Pawn.State(), Pawn.PinnedWaypointId());
    bool bLostPin = false;
    if (!Pawn.PinnedWaypointId().IsEmpty())
    {
        int32 FoundPin = -1;
        for (int32 I = 0; I < Waypoints.Num(); ++I)
        {
            if (Waypoints[I].Id == Pawn.PinnedWaypointId()) { FoundPin = I; break; }
        }
        if (FoundPin < 0)
        {
            Pawn.SetPinnedWaypointInternal(FString(), -1);
            Pawn.MutableState().say("Điểm ghim không còn tồn tại, đã bỏ ghim.");
            bLostPin = true;
        }
        else
        {
            Pawn.SetPinnedWaypointInternal(Pawn.PinnedWaypointId(), FoundPin);
        }
    }

    int32 FoundSel = -1;
    for (int32 I = 0; I < Waypoints.Num(); ++I)
    {
        if (Waypoints[I].Id == Pawn.SelectedWaypointId()) { FoundSel = I; break; }
    }
    if (FoundSel < 0 && Waypoints.Num() > 0)
    {
        Pawn.SetSelectedWaypointInternal(Waypoints[0].Id, 0);
    }
    else if (FoundSel >= 0)
    {
        Pawn.SetSelectedWaypointInternal(Pawn.SelectedWaypointId(), FoundSel);
    }
    if (bLostPin) Pawn.HubAdapter().NotifyChanged(Pawn);
    return !bLostPin;
}

FOceanHubResult FOceanHubAdapter::ApplySettings(AOceanPawn& Pawn, const FOceanHubSettings& Next, bool bPersistDevice)
{
    const int32 ClampedQuality = FMath::Clamp(Next.QualityPreset, 0, 2);
    const uint8 ClampedFraming = Next.FramingMode % 3;
    if (Pawn.QualityLevel() != ClampedQuality)
    {
        Pawn.SetQualityLevel(ClampedQuality);
    }
    if (Pawn.IsThirdPerson() != Next.bThirdPerson)
    {
        Pawn.SetThirdPerson(Next.bThirdPerson);
    }
    if (Pawn.IsWearingHat() != Next.bWearHat)
    {
        Pawn.SetWearingHat(Next.bWearHat);
    }
    if (Pawn.ShowStats() != Next.bShowStats)
    {
        Pawn.SetShowStats(Next.bShowStats);
    }
    if (Pawn.FramingMode() != ClampedFraming)
    {
        Pawn.SetFraming(ClampedFraming);
    }
    if (bPersistDevice)
    {
        FOceanHubSettings Applied;
        Applied.QualityPreset = Pawn.QualityLevel();
        Applied.bThirdPerson = Pawn.IsThirdPerson();
        Applied.bWearHat = Pawn.IsWearingHat();
        Applied.bShowStats = Pawn.ShowStats();
        Applied.FramingMode = Pawn.FramingMode();
        SaveDeviceSettings(Applied);
    }
    Pawn.HubAdapter().NotifyChanged(Pawn);
    return { true, TEXT("Đã áp dụng cài đặt.") };
}

bool FOceanHubAdapter::LoadDeviceSettings(FOceanHubSettings& OutSettings)
{
    if (!GConfig) return false;
    bool bFoundAny = false;
    int32 Q = OutSettings.QualityPreset;
    if (GConfig->GetInt(DeviceSettingsSection, TEXT("QualityPreset"), Q, GGameUserSettingsIni))
    {
        OutSettings.QualityPreset = FMath::Clamp(Q, 0, 2);
        bFoundAny = true;
    }
    bool bVal = false;
    if (GConfig->GetBool(DeviceSettingsSection, TEXT("ThirdPerson"), bVal, GGameUserSettingsIni))
    {
        OutSettings.bThirdPerson = bVal;
        bFoundAny = true;
    }
    if (GConfig->GetBool(DeviceSettingsSection, TEXT("WearHat"), bVal, GGameUserSettingsIni))
    {
        OutSettings.bWearHat = bVal;
        bFoundAny = true;
    }
    if (GConfig->GetBool(DeviceSettingsSection, TEXT("ShowStats"), bVal, GGameUserSettingsIni))
    {
        OutSettings.bShowStats = bVal;
        bFoundAny = true;
    }
    int32 Frame = OutSettings.FramingMode;
    if (GConfig->GetInt(DeviceSettingsSection, TEXT("FramingMode"), Frame, GGameUserSettingsIni))
    {
        OutSettings.FramingMode = uint8(FMath::Clamp(Frame, 0, 2));
        bFoundAny = true;
    }
    return bFoundAny;
}

bool FOceanHubAdapter::SaveDeviceSettings(const FOceanHubSettings& Settings)
{
    if (!GConfig) return false;
    GConfig->SetInt(DeviceSettingsSection, TEXT("QualityPreset"), FMath::Clamp(Settings.QualityPreset, 0, 2), GGameUserSettingsIni);
    GConfig->SetBool(DeviceSettingsSection, TEXT("ThirdPerson"), Settings.bThirdPerson, GGameUserSettingsIni);
    GConfig->SetBool(DeviceSettingsSection, TEXT("WearHat"), Settings.bWearHat, GGameUserSettingsIni);
    GConfig->SetBool(DeviceSettingsSection, TEXT("ShowStats"), Settings.bShowStats, GGameUserSettingsIni);
    GConfig->SetInt(DeviceSettingsSection, TEXT("FramingMode"), int32(Settings.FramingMode % 3), GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
    return true;
}

FOceanHubResult FOceanHubAdapter::SaveSlot(AOceanPawn& Pawn, const FString& SlotName)
{
    const bool bOk = Pawn.SaveToSlot(SlotName);
    if (bOk) Pawn.HubAdapter().NotifyChanged(Pawn);
    return { bOk, bOk ? TEXT("Đã lưu hành trình.") : TEXT("Không thể lưu hành trình lúc này.") };
}

FOceanHubResult FOceanHubAdapter::LoadSlot(AOceanPawn& Pawn, const FString& SlotName)
{
    FString ErrorReason;
    const bool bOk = Pawn.LoadFromSlot(SlotName, &ErrorReason);
    if (bOk) Pawn.HubAdapter().NotifyChanged(Pawn);
    return { bOk, bOk ? TEXT("Đã tải hành trình.") : (ErrorReason.IsEmpty() ? TEXT("Chưa có bản lưu hợp lệ.") : ErrorReason) };
}
