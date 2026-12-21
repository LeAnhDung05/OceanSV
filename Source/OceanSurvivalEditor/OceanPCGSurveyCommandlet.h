#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "OceanPCGSurveyCommandlet.generated.h"

UCLASS()
class UOceanPCGSurveyCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UOceanPCGSurveyCommandlet();
    virtual int32 Main(const FString& Params) override;
};
