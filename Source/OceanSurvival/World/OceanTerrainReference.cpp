#include "OceanTerrainReference.h"
#if WITH_EDITOR
#include "Scenery.h"
#include "../Visuals/ForestFloor.h"

double oceansurvey::Metres(double North, double East)
{
    return ocean::terrain({North, East});
}

void oceansurvey::VisitRocks(const FBox2D& BoundsCm,
    TFunctionRef<void(FName,FName,FName,const FTransform&)> Visit)
{
    auto Add=[&](const island::Instance& Item)
    {
        const FName Name(UTF8_TO_TCHAR(Item.name));
        if (Name!=TEXT("Boulder") && Name!=TEXT("Crag") && Name!=TEXT("MossSlab") &&
            Name!=TEXT("ShoreRock") && Name!=TEXT("Cliff") && Name!=TEXT("Karst")) return;
        const char* Near=island::closeStone(Item,Item.name,true);
        const char* Far=Item.variant(false,false,false);
        Visit(Name,FName(UTF8_TO_TCHAR(Near)),Far?FName(UTF8_TO_TCHAR(Far)):NAME_None,
            FTransform(FQuat(FVector::UpVector,Item.angle),scenery::point(Item.position,Item.base),FVector(Item.scale)));
    };
    // Include all grove sectors. A large cliff can be centred outside the survey.
    const ocean::Game Reference;
    for (const auto& Tile : island::vegetation(Reference))
        for (const auto& Item : Tile.objects) Add(Item);
    // Small floor stones can straddle one neighbouring 5 m patch.
    const auto First=island::patchAt({BoundsCm.Min.X*.01,BoundsCm.Min.Y*.01});
    const auto Last=island::patchAt({BoundsCm.Max.X*.01,BoundsCm.Max.Y*.01});
    for (int X=First.first-1; X<=Last.first+1; ++X)
    for (int Y=First.second-1; Y<=Last.second+1; ++Y)
        for (const auto& Item : island::floorPatch({X,Y}))
            if (!std::strcmp(Item.name,"MossSlab")) Add(Item);
}

void oceansurvey::VisitBlockers(const FBox2D& BoundsCm,TFunctionRef<void(FVector,double)> Visit)
{
    const ocean::Game Reference;
    auto Add = [&](ocean::V At, double Radius)
    {
        FVector2D XY(At.x*100.,At.y*100.);
        if (BoundsCm.ExpandBy(Radius).IsInsideOrOn(XY))
            Visit(FVector(XY,100.*ocean::terrain(At)),Radius);
    };
    for (const auto& Obstacle : island::bankObstacles(Reference))
        Add(Obstacle.position,100.*Obstacle.radius);
    for (auto Tree : island::hardwoods(Reference)) Add(Tree,100.*std::sqrt(.51));
    for (const auto& Item : Reference.sources)
        if (Item.kind == ocean::Kind::Palm) Add(Item.home,100.*std::sqrt(.23));
}

void oceansurvey::VisitPickups(const FBox2D& BoundsCm,TFunctionRef<void(FVector,double)> Visit)
{
    const ocean::Game Reference;
    for (const auto& Item : Reference.sources)
    {
        double Radius=0.;
        switch (Item.kind)
        {
            case ocean::Kind::Log: Radius=110.; break;
            case ocean::Kind::Frond: Radius=105.; break;
            case ocean::Kind::Rock: Radius=95.; break;
            case ocean::Kind::Fruit: Radius=90.; break;
            default: continue;
        }
        const FVector2D XY(Item.home.x*100.,Item.home.y*100.);
        if (BoundsCm.ExpandBy(Radius+200.).IsInsideOrOn(XY))
            Visit(FVector(XY,100.*ocean::terrain(Item.home)),Radius);
    }
}

void oceansurvey::VisitWindfalls(const FBox2D& BoundsCm,TFunctionRef<void(const FTransform&)> Visit)
{
    const ocean::Game Reference;
    for (const auto& Tile : island::vegetation(Reference))
        for (const auto& Item : Tile.objects)
        {
            if (std::strcmp(Item.name,"Windfall")) continue;
            const FVector2D XY(Item.position.x*100.,Item.position.y*100.);
            if (BoundsCm.ExpandBy(500.).IsInsideOrOn(XY))
                Visit(FTransform(FQuat(FVector::UpVector,Item.angle),scenery::point(Item.position,Item.base),FVector(Item.scale)));
        }
}

void oceansurvey::VisitLand(const FBox2D& BoundsCm, TFunctionRef<void(FVector, FVector)> Visit)
{
    const scenery::LandGrid Grid(ocean::islands[0]);
    constexpr int32 Step = scenery::LandGrid::Cells;
    for (int32 Y = 0; Y < Grid.East.Num() - 1; Y += Step)
    for (int32 X = 0; X < Grid.North.Num() - 1; X += Step)
    {
        const int32 EndX = FMath::Min(X + Step, Grid.North.Num() - 1);
        const int32 EndY = FMath::Min(Y + Step, Grid.East.Num() - 1);
        if (Grid.North[EndX]*100 < BoundsCm.Min.X || Grid.North[X]*100 > BoundsCm.Max.X ||
            Grid.East[EndY]*100 < BoundsCm.Min.Y || Grid.East[Y]*100 > BoundsCm.Max.Y) continue;
        scenery::Mesh Patch;
        Patch.land(Grid, X, Y);
        // The last row and column are duplicated by the next patch.
        for (int32 J = 0; J < EndY - Y; ++J)
        for (int32 I = 0; I < EndX - X; ++I)
        {
            const int32 Index = J * (EndX - X + 1) + I;
            if (BoundsCm.IsInsideOrOn(FVector2D(Patch.P[Index]))) Visit(Patch.P[Index], Patch.N[Index]);
        }
    }
}
#endif
