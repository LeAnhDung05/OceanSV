#pragma once
// Neon 4 PerfFab — Toggleable Runtime Overlay for T5/T6 Fab Test Copies (FOR ASTRA INTEGRATION)
// Do NOT edit FabGrove.h or FabAccents.h directly. Include this optional helper in OceanWorld.cpp
// inside AOceanWorld::BeginPlay() -> RegisterModel(const oceanfab::FReplacement& Entry).
//
// Command-line toggles (verified clean groups ON by default unless -OceanReference or -OceanNoPerfFabCopies):
//   -OceanPerfFabGrassLODs    : Redirect 17 PN_OpenWorldFoliage grass/flower meshes (T5.1 + T6 Tier A)
//   -OceanPerfFabFoliageLODs  : Redirect heavy non-Nanite spruce/fern/litter/bamboo meshes (T5.2/5.3 + T6 Tier B)
//   -OceanPerfFabRockLODs     : Redirect heavy non-Nanite cliffs & rocks (T5.6 + T6 Tier C)
//   -OceanPerfFabRematOnly    : Redirect MWAM cover rocks (T5.5; Beech T5.4 excluded to preserve 100% leaf tint)
//   -OceanPerfFabCopies       : Explicitly enable all four groups above
//   -OceanNoPerfFabCopies     : Disable all Fab test-copy redirects (also implied by -OceanReference)
//
// Rollback: pass -OceanReference or -OceanNoPerfFabCopies (or delete /Game/OceanFabPerfTest/).

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"

namespace oceanfab_perf
{
struct FPerfFabRuntimeFlags
{
    bool bGrassLODs   = false;
    bool bFoliageLODs = false;
    bool bRockLODs    = false;
    bool bRematOnly   = false;

    static const FPerfFabRuntimeFlags& Get()
    {
        static const FPerfFabRuntimeFlags Instance = []()
        {
            FPerfFabRuntimeFlags F;
            const TCHAR* Cmd = FCommandLine::Get();
            const bool bReference = FParse::Param(Cmd, TEXT("OceanReference"));
            const bool bDisableAll = bReference || FParse::Param(Cmd, TEXT("OceanNoPerfFabCopies"));
            const bool bExplicitGroup =
                FParse::Param(Cmd, TEXT("OceanPerfFabGrassLODs")) ||
                FParse::Param(Cmd, TEXT("OceanPerfFabFoliageLODs")) ||
                FParse::Param(Cmd, TEXT("OceanPerfFabRockLODs")) ||
                FParse::Param(Cmd, TEXT("OceanPerfFabRematOnly"));
            const bool bAll = !bDisableAll && (FParse::Param(Cmd, TEXT("OceanPerfFabCopies")) || !bExplicitGroup);
            F.bGrassLODs   = !bReference && (bAll || FParse::Param(Cmd, TEXT("OceanPerfFabGrassLODs")));
            F.bFoliageLODs = !bReference && (bAll || FParse::Param(Cmd, TEXT("OceanPerfFabFoliageLODs")));
            F.bRockLODs    = !bReference && (bAll || FParse::Param(Cmd, TEXT("OceanPerfFabRockLODs")));
            F.bRematOnly   = !bReference && (bAll || FParse::Param(Cmd, TEXT("OceanPerfFabRematOnly")));
            return F;
        }();
        return Instance;
    }

    bool Any() const { return bGrassLODs || bFoliageLODs || bRockLODs || bRematOnly; }
};

inline bool IsInList(const char* Key, std::initializer_list<const char*> List)
{
    for (const char* Item : List)
        if (FCStringAnsi::Strcmp(Key, Item) == 0) return true;
    return false;
}

// Resolve either the original Fab StaticMesh package path or its non-destructive test copy
// under /Game/OceanFabPerfTest/Meshes/SM_Perf_<CanonicalKey> when the matching toggle is enabled AND the copy exists.
inline FString ResolveStaticMeshPackage(const char* SpeciesKey, const TCHAR* OriginalPackagePath)
{
    const auto& Flags = FPerfFabRuntimeFlags::Get();
    if (!Flags.Any() || !SpeciesKey) return FString(OriginalPackagePath);

    const char* CanonicalKey = SpeciesKey;
    bool bAllowed = false;

    if (Flags.bGrassLODs && IsInList(SpeciesKey, {
        "Grass", "GrassA", "BentGrass1", "Sedge", "BentGrass0", "GrassB", "FineGrass",
        "GrassC", "BentGrass3", "ShadeGrass", "BentGrass2", "SunDaisy",
        "Blossom2", "Blossom3", "Blossom4", "Blossom5", "Blossom6" }))
    {
        bAllowed = true;
    }
    else if (Flags.bFoliageLODs && IsInList(SpeciesKey, {
        "Spire", "Spruce", "SpruceYoung", "LitterBed", "YoungBamboo", "Bamboo",
        "MoorFern", "ForestFern", "FanFern", "Loam", "Fern", "WildFern", "RavineFern" }))
    {
        if (FCStringAnsi::Strcmp(SpeciesKey, "Bamboo") == 0) CanonicalKey = "YoungBamboo";
        else if (FCStringAnsi::Strcmp(SpeciesKey, "WildFern") == 0 || FCStringAnsi::Strcmp(SpeciesKey, "RavineFern") == 0)
            CanonicalKey = "Fern";
        bAllowed = true;
    }
    else if (Flags.bRockLODs && IsInList(SpeciesKey, {
        "RidgeFace", "GraniteMass", "Shoal", "Column", "Buttress", "Cavern", "Ledge",
        "Crag", "MossSlab", "Boulder", "StoneB", "StoneC", "StoneD", "Cliff",
        "ShoreRock", "Bastion", "ReefShelf", "Fin", "Karst", "Stack" }))
    {
        bAllowed = true;
    }
    else if (Flags.bRematOnly && IsInList(SpeciesKey, {
        "StonyBeach", "TideRock" }))
    {
        bAllowed = true;
    }

    if (!bAllowed) return FString(OriginalPackagePath);

    const FString Candidate = FString::Printf(TEXT("/Game/OceanFabPerfTest/Meshes/SM_Perf_%s"), UTF8_TO_TCHAR(CanonicalKey));
    const FString DiskFile = FPackageName::LongPackageNameToFilename(Candidate, FPackageName::GetAssetPackageExtension());
    return FPaths::FileExists(DiskFile) ? Candidate : FString(OriginalPackagePath);
}

// One-line helper for AOceanWorld::BeginPlay() -> RegisterModel (OceanWorld.cpp line 424):
//   Replace: UStaticMesh* Model = Entry.Load();
//   With:    UStaticMesh* Model = oceanfab_perf::LoadOrOriginal(Entry);
template<typename FReplacementType>
inline UStaticMesh* LoadOrOriginal(const FReplacementType& Entry)
{
    const FString ResolvedPkg = ResolveStaticMeshPackage(Entry.Species, Entry.Package);
    if (ResolvedPkg == Entry.Package)
        return Entry.Load();
    const FString ObjPath = ResolvedPkg + TEXT(".") + FPackageName::GetShortName(ResolvedPkg);
    UStaticMesh* PerfMesh = LoadObject<UStaticMesh>(nullptr, *ObjPath);
    return PerfMesh ? PerfMesh : Entry.Load();
}
} // namespace oceanfab_perf
