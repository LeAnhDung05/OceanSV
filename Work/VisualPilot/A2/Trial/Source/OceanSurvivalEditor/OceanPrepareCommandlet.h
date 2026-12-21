#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "OceanPrepareCommandlet.generated.h"

UCLASS()
class UOceanPrepareCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UOceanPrepareCommandlet();
    virtual int32 Main(const FString& Params) override;
};
