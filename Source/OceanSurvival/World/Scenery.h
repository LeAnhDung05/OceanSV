#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "../Visuals/IslandArt.h"

namespace scenery
{
using ocean::V;
inline FVector point(V p, double h) { return FVector(p.x*100,p.y*100,h*100); }
inline FLinearColor rgb(int hex)
{
    return FLinearColor::FromSRGBColor(FColor(uint8(hex>>16),uint8(hex>>8),uint8(hex),255));
}
// Adjacent patches share the exact same sample coordinates. Give UE
// independent bounds for frustum and shadow culling around a large island.
struct LandGrid
{
    static constexpr int32 Cells=96;
    const ocean::Island& Island;
    TArray<double> North,East;
    explicit LandGrid(const ocean::Island& Land);
};
struct Mesh
{
    TArray<FVector> P,N;
    TArray<int32> Indices;
    TArray<FLinearColor> Colors;
    TArray<FVector2D> UV,Aux,Field,Extra;
    TArray<FProcMeshTangent> Tangents;
    void vertex(FVector At, FVector Normal, FLinearColor Paint);
    void cell(int32 A,int32 B,int32 C,int32 D);
    void quad(FVector A,FVector B,FVector C,FVector D,FLinearColor Paint);
    void beam(FVector Start,FVector End,double Base,double Tip,FLinearColor Paint,int Sides=7);
    void stone(FVector Center,FVector Extent,FLinearColor Paint);
    void upload(UProceduralMeshComponent* To, bool Update=false,int32 Section=0) const;

    void land(const LandGrid& Grid,int32 FirstX,int32 FirstY);
    void watercourse(const ocean::Game& Game);
    void asset(const island::Library& Library,const char* Name,V At={},double Base=0,double Angle=0,double Scale=1,bool Sway=false);
    void resource(const ocean::Source& S);
    void animal(const ocean::Source& S,double Time);
    void building(const ocean::Structure& B,double Time);

};

// The seabed is static. Keep one world-anchored sampling grid per playing world.
struct SeaMesh final : Mesh
{
    void waves(V Center,double Time);
private:
    V Anchor{};
    TArray<double> Bed;
};
}
