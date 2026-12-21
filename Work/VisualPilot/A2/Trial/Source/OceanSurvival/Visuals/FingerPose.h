#pragma once
#include "CoreMinimal.h"
namespace scenery { struct Mesh; }
class UControlRig;
namespace oceanhand
{
    UControlRig* EvaluateGrip(UObject* Owner,bool Spear);
    void PoseGrip(scenery::Mesh& Hand,int32 First,bool Spear,UControlRig* Rig);
    void Mirror(scenery::Mesh& Hand);
}
