#pragma once
#if WITH_EDITOR
#include "CoreMinimal.h"

// Read-only bridge to the same terrain and triangle vertices used by the game.
// Only editor builds use this bridge. It never creates a pawn or loads a save.
namespace oceansurvey
{
    OCEANSURVIVAL_API double Metres(double North, double East);
    OCEANSURVIVAL_API void VisitLand(const FBox2D& BoundsCm, TFunctionRef<void(FVector, FVector)> Visit);
    // Mesh keys at close, medium and distant LOD, and the SubmitGrove world transform.
    OCEANSURVIVAL_API void VisitRocks(const FBox2D& BoundsCm,
        TFunctionRef<void(FName,FName,FName,const FTransform&)> Visit);
    // World cm, occupied radius in cm. Includes palms even when temporarily harvested.
    OCEANSURVIVAL_API void VisitBlockers(const FBox2D& BoundsCm, TFunctionRef<void(FVector, double)> Visit);
    // World cm, visibility clearance radius in cm for ground pickups (Log, Rock, Frond, Fruit).
    OCEANSURVIVAL_API void VisitPickups(const FBox2D& BoundsCm, TFunctionRef<void(FVector, double)> Visit);
    // Existing v1.5 Windfall fallen logs (world transform in cm).
    OCEANSURVIVAL_API void VisitWindfalls(const FBox2D& BoundsCm, TFunctionRef<void(const FTransform&)> Visit);
}
#endif
