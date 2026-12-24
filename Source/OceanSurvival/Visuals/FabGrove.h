#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"

namespace oceanfab
{
// Dimensions in cm before the island generator applies age, yaw and terrain elevation.
// Stone pivots vary from the base to the centre. Match the buried portion as well as
// the visible silhouette. Keep tree roots at the artist's XY pivot.
struct FReplacement
{
    const char* Species;
    const TCHAR* Package;
    double Width, Depth, Bottom, Top;
    bool RootPivot=false;

    UStaticMesh* Load() const
    {
        if(!FPackageName::DoesPackageExist(Package)) return nullptr;
        const FString Path=FString(Package)+TEXT(".")+FPackageName::GetShortName(Package);
        return LoadObject<UStaticMesh>(nullptr,*Path);
    }

    bool Fit(const FBox& Bounds,FTransform& Out) const
    {
        const FVector Size=Bounds.GetSize();
        if(!Bounds.IsValid || Size.ContainsNaN() || Size.GetMin()<=0.) return false;
        const FVector Scale=FVector(Width,Depth,Top-Bottom)/Size;
        const FVector Center=Bounds.GetCenter();
        const FVector Origin(RootPivot?0.:Center.X,RootPivot?0.:Center.Y,Bounds.Min.Z);
        Out=FTransform(FQuat::Identity,FVector(0.,0.,Bottom)-Origin*Scale,Scale);
        return !Out.ContainsNaN();
    }
};

inline constexpr FReplacement Catalog[]={
    {"Bamboo",     TEXT("/Game/OceanFab/Meshes/SM_OSV_GiantBamboo"),365,440,-68,1124,true},
    {"YoungBamboo",TEXT("/Game/OceanFab/Meshes/SM_OSV_GiantBamboo"),188,216,-37,490,true},
    {"Fern",       TEXT("/Game/OceanFab/Meshes/SM_OSV_Bracken"),142,144,-5,76,true},
    {"WildFern",   TEXT("/Game/OceanFab/Meshes/SM_OSV_Bracken"),94,89,-3,44,true},
    {"RavineFern", TEXT("/Game/OceanFab/Meshes/SM_OSV_Bracken"),82,77,-4,51,true},
    {"Reed",       TEXT("/Game/OceanFab/Meshes/SM_OSV_Bulrush"),69,63,-5,82,true},

    {"Grass",     TEXT("/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_01_01_01"),80,89,-7,32},
    {"GrassA",    TEXT("/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_01_01_02"),17,16,-3,15},
    {"GrassB",    TEXT("/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_02_01_01"),26,25,-4,22},
    {"GrassC",    TEXT("/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_02_02_01"),35,38,-5,34},
    {"FineGrass", TEXT("/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_02_01_04"),40,45,-5,24},
    {"Sedge",     TEXT("/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_01_02_04"),49,50,-6,29},
    {"ShadeGrass",TEXT("/Game/PN_OpenWorldFoliage/Meshes/openWorld_grass_02_03_03"),53,57,-6,43},
    {"SunDaisy",  TEXT("/Game/PN_OpenWorldFoliage/Meshes/openWorld_flower_01_01"),46,44,-3,42},

    {"Cliff",    TEXT("/Game/RockEnv_Pack/Meshes/Cliff_Rocks/SM_Cliff_Rock_4"),430,335,-325,380},
    {"Karst",    TEXT("/Game/RockEnv_Pack/Meshes/Jungle_Rocks/SM_Jungle_Rock_4"),528,485,-425,950},
    {"ShoreRock",TEXT("/Game/RockEnv_Pack/Meshes/Cliff_Rocks/SM_Cliff_Rock_8"),608,565,-298,206},
    {"Boulder",  TEXT("/Game/RockEnv_Pack/Meshes/Rocks/SM_Rock_12"),122,96,-33,31},
    {"Crag",     TEXT("/Game/RockEnv_Pack/Meshes/Rocks/SM_Rock_6"),220,184,-58,66},
    {"MossSlab", TEXT("/Game/RockEnv_Pack/Meshes/Rocks/SM_Rock_31"),110,58,-17,25},
    {"StoneA",   TEXT("/Game/Fab/Megascans/3D/Rock_Granite_pkjsG/Medium/pkjsG_tier_2/StaticMeshes/pkjsG_tier_2"),192,160,-54,62},
    {"StoneB",   TEXT("/Game/RockEnv_Pack/Meshes/Rocks/SM_Rock_11"),192,160,-54,62},
    {"StoneC",   TEXT("/Game/RockEnv_Pack/Meshes/Jungle_Rocks/SM_Jungle_Rock_6"),192,160,-54,62},
    {"StoneD",   TEXT("/Game/RockEnv_Pack/Meshes/Rocks/SM_Rock_13"),192,160,-54,62},
};
}
