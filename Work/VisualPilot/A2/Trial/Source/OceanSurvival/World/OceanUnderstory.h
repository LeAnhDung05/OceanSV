#pragma once

#include "CoreMinimal.h"
#include "PCGSettings.h"
#include "OceanUnderstory.generated.h"

class UStaticMesh;

UENUM()
enum class EOceanUnderstoryPass : uint8
{
    Ring120_320,
    MoistAnchors,
    FilterT3,
    FilterT4,
    TrailEdges,
    Ring180_350,
    FilterT5
};

UCLASS(BlueprintType, ClassGroup=(Procedural))
class OCEANSURVIVAL_API UOceanUnderstorySettings : public UPCGSettings
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Understory")
    EOceanUnderstoryPass Pass=EOceanUnderstoryPass::FilterT3;

    UPROPERTY(EditAnywhere,Category="Understory")
    TArray<TObjectPtr<UStaticMesh>> Models;

#if WITH_EDITOR
    virtual FName GetDefaultNodeName() const override { return TEXT("OceanUnderstory"); }
    virtual FText GetDefaultNodeTitle() const override { return NSLOCTEXT("OceanPCG","Understory","Binh Minh Understory"); }
    virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::PointOps; }
#endif
protected:
    virtual TArray<FPCGPinProperties> InputPinProperties() const override;
    virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
    virtual FPCGElementPtr CreateElement() const override;
};
