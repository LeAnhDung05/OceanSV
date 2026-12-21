#include "OceanLook.h"

UOceanLook* UOceanLook::Load()
{
    auto* Look=LoadObject<UOceanLook>(nullptr,TEXT("/Game/OceanMaterials/DA_OceanLook.DA_OceanLook"));
    return Look ? Look : GetMutableDefault<UOceanLook>();
}

#if WITH_EDITOR
void UOceanLook::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
    ++Serial;
    Super::PostEditChangeProperty(Event);
}
#endif
