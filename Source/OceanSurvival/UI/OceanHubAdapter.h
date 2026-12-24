#pragma once

#include "CoreMinimal.h"
#include "../Core/Survival.h"

class AOceanPawn;

struct FOceanHubItemMeta
{
    FName Id;
    ocean::Item Item = ocean::Count;
    int32 AtlasCol = 0;
    int32 AtlasRow = 0;
    const TCHAR* Name = TEXT("");
    const TCHAR* Description = TEXT("");
};

struct FOceanHubResult
{
    bool bOk = false;
    FString Message;
};

struct FOceanHubSettings
{
    int32 QualityPreset = 2;   // 0=Hiệu năng, 1=Cân bằng, 2=Điện ảnh
    bool bThirdPerson = false; // false=Ngôi thứ nhất, true=Ngôi thứ ba
    bool bWearHat = true;      // false=Cất nón, true=Đội nón
    bool bShowStats = false;   // false=Tắt FPS, true=Hiện FPS
    uint8 FramingMode = 0;     // 0=Đầy đủ, 1=Ẩn HUD, 2=Điện ảnh

    bool operator==(const FOceanHubSettings& Other) const
    {
        return QualityPreset == Other.QualityPreset
            && bThirdPerson == Other.bThirdPerson
            && bWearHat == Other.bWearHat
            && bShowStats == Other.bShowStats
            && FramingMode == Other.FramingMode;
    }
    bool operator!=(const FOceanHubSettings& Other) const { return !(*this == Other); }
};

struct FOceanHubWaypoint
{
    FString Id;
    FString Name;
    FString Subtitle;
    ocean::V WorldPos{};
    double DistanceMeters = 0.;
    int32 BearingDegrees = 0;
    FString CardinalDir;
    bool bIsBuilding = false;
    ocean::Item BuildingKind = ocean::Count;
    bool bDiscovered = false;
    bool bPinned = false;
};

struct FOceanHubRecipeInfo
{
    FName OutputId;
    ocean::Item OutputItem = ocean::Count;
    int32 WoodCost = 0;
    int32 StoneCost = 0;
    int32 LeafCost = 0;
    bool bOwnedTool = false;
    bool bReady = false;
    FString LockReason;
};

struct FOceanHubPlacementSnapshot
{
    bool bActive = false;
    FName StructureId;
    ocean::Item StructureItem = ocean::Count;
    uint64 RequestId = 0;
    ocean::V WorldPos{};
    float RotationDegrees = 0.f;
    bool bValid = false;
    FString BlockReason;
};

struct FOceanHubSnapshot
{
    FString AreaName;
    int32 Day = 1;
    int32 Hour = 8;
    int32 Minute = 0;
    FString WeatherLabel;
    int32 WeatherIcon = 7; // HubIcons atlas index (7=sun, 13=cloud, 14=rain, 15=moon)
    FString WindLabel;
    FString WindCardinal;

    int32 JourneyStep = 0;
    FString MissionTitle;
    FString ObjectiveText;
    FString NextStepNote;
    bool bJourneyComplete = false;

    double Health = 100.;
    double Water = 100.;
    double Food = 100.;
    double Energy = 100.;
    double Oxygen = 100.;
    bool bShowOxygen = false;
    FString SurvivalStatusText;
    FLinearColor SurvivalStatusColor = FLinearColor::White;

    std::array<int32, ocean::Count> BagCounts{};
    int32 OwnedBagTypes = 0;
    int32 ToolsOwned = 0;
    int32 FireCount = 0;
    int32 HutCount = 0;
    int32 RaftCount = 0;
    FName EquippedId;
    ocean::Item EquippedItem = ocean::Count;
    ocean::Item SelectedBagItem = ocean::Spear;
    ocean::Item SelectedRecipeItem = ocean::Fire;

    TArray<FOceanHubRecipeInfo> Recipes;
    FOceanHubPlacementSnapshot Placement;

    int32 IslandsFound = 1;
    TArray<FOceanHubWaypoint> Waypoints;
    FString SelectedWaypointId;
    FString PinnedWaypointId;
    int32 SelectedWaypointIndex = 0;
    int32 PinnedWaypointIndex = -1;

    FOceanHubSettings Settings;
    float FrameRate = 60.f;
    bool bHasSave = false;
};

class FOceanHubAdapter
{
public:
    using FListener = TFunction<void(const FOceanHubSnapshot&)>;

    static const TArray<FOceanHubItemMeta>& Catalog();
    static const FOceanHubItemMeta* FindMeta(FName ItemId);
    static const FOceanHubItemMeta* FindMeta(ocean::Item Item);
    static FName IdForItem(ocean::Item Item);
    static ocean::Item ItemForId(FName ItemId);
    static bool AtlasCellForItem(ocean::Item Item, int32& OutCol, int32& OutRow);

    static TArray<FOceanHubWaypoint> BuildWaypoints(const ocean::Game& G, const FString& PinnedId);
    static FOceanHubSnapshot ReadSnapshot(const AOceanPawn& Pawn);

    uint64 Subscribe(FListener Listener);
    void Unsubscribe(uint64 Handle);
    void ClearSubscribers();
    void NotifyChanged(const AOceanPawn& Pawn) const;

    static FOceanHubResult UseItem(AOceanPawn& Pawn, FName ItemId);
    static FOceanHubResult EquipItem(AOceanPawn& Pawn, FName ItemId);
    static FOceanHubResult CraftItem(AOceanPawn& Pawn, FName RecipeId);

    static FOceanHubResult BeginPlacement(AOceanPawn& Pawn, FName StructureId, uint64& OutRequestId);
    static FOceanHubResult RotatePlacement(AOceanPawn& Pawn, float DeltaDegrees = 30.f);
    static FOceanHubResult CancelPlacement(AOceanPawn& Pawn);
    static FOceanHubResult ConfirmPlacement(AOceanPawn& Pawn, uint64 RequestId);

    static FOceanHubResult SelectWaypoint(AOceanPawn& Pawn, const FString& WaypointId);
    static FOceanHubResult SetWaypoint(AOceanPawn& Pawn, const FString& WaypointId);
    static FOceanHubResult ClearWaypoint(AOceanPawn& Pawn);
    static bool ReconcileWaypoints(AOceanPawn& Pawn);

    static FOceanHubResult ApplySettings(AOceanPawn& Pawn, const FOceanHubSettings& Next, bool bPersistDevice = true);
    static bool LoadDeviceSettings(FOceanHubSettings& OutSettings);
    static bool SaveDeviceSettings(const FOceanHubSettings& Settings);

    static FOceanHubResult SaveSlot(AOceanPawn& Pawn, const FString& SlotName = TEXT("BeyondTheHorizon_01"));
    static FOceanHubResult LoadSlot(AOceanPawn& Pawn, const FString& SlotName = TEXT("BeyondTheHorizon_01"));

    static FString QualityLabel(int32 Level);
    static FString QualityDetail(int32 Level);
    static FString CardinalFull(double Rad);
    static FString CardinalShort(double Rad);
    static int32 BearingDegrees(ocean::V Delta);
    static int32 JourneyStep(const ocean::Game& G);
    static const TCHAR* MilestoneTitle(int32 Step);

private:
    uint64 NextHandle = 1;
    TMap<uint64, FListener> Listeners;
};
