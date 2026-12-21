#pragma once

#include "CoreMinimal.h"
#include "PCGSettings.h"
#include "OceanForest.generated.h"

class UStaticMesh;

UENUM()
enum class EOceanForestPass : uint8
{
    Sites, Fan, Validate
};

UCLASS(BlueprintType, ClassGroup=(Procedural))
class OCEANSURVIVAL_API UOceanForestSettings : public UPCGSettings
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Forest")
    EOceanForestPass Pass=EOceanForestPass::Sites;

    UPROPERTY(EditAnywhere,Category="Forest")
    TArray<TObjectPtr<UStaticMesh>> Models;

    UPROPERTY(EditAnywhere,Category="Forest",meta=(ClampMin="250",Units="cm"))
    double StandSpacing=530.;

#if WITH_EDITOR
    virtual FName GetDefaultNodeName() const override { return TEXT("OceanForest"); }
    virtual FText GetDefaultNodeTitle() const override { return NSLOCTEXT("OceanPCG","Forest","Binh Minh Forest"); }
    virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::PointOps; }
#endif
protected:
    virtual TArray<FPCGPinProperties> InputPinProperties() const override;
    virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
    virtual FPCGElementPtr CreateElement() const override;
};

