#pragma once

#include "CoreMinimal.h"
#include "PCGGraph.h"
#include "PCGNode.h"

class UPCGComponent;

namespace oceanpcg
{
constexpr TCHAR Map[] = TEXT("/Game/OceanDev/L_BinhMinh_PCG_Test");
constexpr TCHAR GraphName[] = TEXT("/Game/OceanPCG/PCG_BinhMinh_5Tang");
constexpr TCHAR SiteName[] = TEXT("/Game/OceanPCG/DA_BinhMinh_Existing");
constexpr int32 TileSeed = 150204;
constexpr double SeaLevel = 0., Height = SeaLevel+150., MinUp = .72, TrailHalfWidth = 180.;
const FVector Centre(-8500,-8000,2600), Half(4000,3000,3000);
const FName Channel(TEXT("StreamBed")), Existing(TEXT("ExistingBlockers"));
const FName Raw(TEXT("Samples")), High(TEXT("AboveSea")), Slope(TEXT("Upland"));
const FName Base(TEXT("GrassBase")), Trail(TEXT("TrailExclusion")), Clear(TEXT("OffTrail")), Ready(TEXT("Plantable"));

FString File(const FString& Name);
bool Store(UObject* Object);

template<typename T, typename Configure> UPCGNode* Node(UPCGGraph* G,int X,int Y,const TCHAR* Title,Configure Init)
{
    T* Settings=nullptr;
    UPCGNode* N = G->AddNodeOfType(Settings);
    Init(Settings);
    N->SetNodePosition(X,Y);
    N->SetNodeTitle(Title);
    N->UpdateAfterSettingsChangeDuringCreation();
    return N;
}

struct FSitePoint
{
    FVector Up;
    FVector Extent;
    int32 Seed;
    FVector Min=FVector::ZeroVector;
    FVector Scale=FVector::OneVector;
    FQuat Rotation=FQuat::Identity;
    float Density=1.f;
    FSoftObjectPath Mesh;
    bool operator==(const FSitePoint& Other) const
    {
        return Up==Other.Up && Extent==Other.Extent && Seed==Other.Seed &&
            Min==Other.Min && Scale==Other.Scale && Rotation==Other.Rotation &&
            Density==Other.Density && Mesh==Other.Mesh;
    }
};
using FPoints=TMap<FVector,FSitePoint>;
using FSnapshot=TMap<FName,FPoints>;

namespace forest
{
    bool Install(UPCGGraph* Graph);
    bool Audit(UWorld* World,UPCGComponent* Component,const FSnapshot& Layers);
    bool Preview(UWorld* World,const FSnapshot& Layers,bool Close);
}

namespace understory
{
    bool Install(UPCGGraph* Graph);
    bool Audit(UWorld* World,UPCGComponent* Component,const FSnapshot& Layers);
    bool Preview(UWorld* World,const FSnapshot& Layers,bool Close);
}

namespace t0
{
    UStaticMesh* Grove(FName Key);
    bool Pin(UPCGNode* N,FName Label,EPCGDataType Type=EPCGDataType::Point);
    bool Wire(UPCGGraph* G,UPCGNode* A,FName From,UPCGNode* B,FName To);
    bool GamePreview(UWorld* World,const FString& Package);
    void SurveyLights(UWorld* World);
    bool InstallV16Visuals(UWorld* World);
    bool Install(UPCGGraph* Graph);
    bool Audit(UWorld* World,UPCGComponent* Component,const FSnapshot& Layers);
    bool PreviewRocks(UWorld* World,const FSnapshot& Layers,bool Close);
}
}
