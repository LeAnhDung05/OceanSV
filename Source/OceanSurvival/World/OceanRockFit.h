#pragma once

#include "CoreMinimal.h"
#include "PCGSettings.h"
#include "OceanRockFit.generated.h"

class UStaticMesh;

// One decision per point, shared by the spawner and the exclusion branch.
UCLASS(BlueprintType, ClassGroup=(Procedural))
class OCEANSURVIVAL_API UOceanRockFitSettings : public UPCGSettings
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Rocks")
    TArray<TObjectPtr<UStaticMesh>> Meshes;

    UPROPERTY(EditAnywhere,Category="Rocks",meta=(ClampMin="0",Units="cm"))
    double MinimumSpacing = 400.;

    UPROPERTY(EditAnywhere,Category="Rocks",meta=(ClampMin="0",Units="cm"))
    double MinimumExposure = 10.;

#if WITH_EDITOR
    virtual FName GetDefaultNodeName() const override { return TEXT("OceanRockFit"); }
    virtual FText GetDefaultNodeTitle() const override { return NSLOCTEXT("OceanPCG","RockFit","Fit Ocean Rocks"); }
    virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::PointOps; }
#endif
protected:
    virtual TArray<FPCGPinProperties> InputPinProperties() const override;
    virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
    virtual FPCGElementPtr CreateElement() const override;
};
