#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "OceanTerrainExportCommandlet.generated.h"

// Builds the isolated survey map once, or reopens it read-only to test the saved collision.
UCLASS()
class UOceanTerrainExportCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UOceanTerrainExportCommandlet();
    virtual int32 Main(const FString& Params) override;
};
