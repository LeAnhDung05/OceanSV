#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "OceanLook.generated.h"

UENUM()
enum class ELookScene : uint8
{
    Off UMETA(DisplayName="Chơi bình thường"),
    Bamboo UMETA(DisplayName="Rừng tre · Rìu"),
    Ford UMETA(DisplayName="Suối · Giáo"),
    Falls UMETA(DisplayName="Thác Mây"),
    Beach UMETA(DisplayName="Sóng biển"),
    Dawn UMETA(DisplayName="Bình minh"),
    Isles UMETA(DisplayName="Toàn cảnh ba đảo")
};

USTRUCT()
struct FOceanHold
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, Category="Grip", meta=(DisplayName="Vị trí (cm)", ToolTip="X trước, Y phải, Z lên",ClampMin="-8",ClampMax="8"))
    FVector Offset=FVector::ZeroVector;
    UPROPERTY(EditAnywhere, Category="Grip", meta=(DisplayName="Góc dụng cụ", ClampMin="-22",ClampMax="22"))
    FRotator Angle=FRotator::ZeroRotator;
    UPROPERTY(EditAnywhere, Category="Grip", meta=(DisplayName="Xoay cổ tay cầm rìu hoặc tay sau của giáo (độ)",ClampMin="-18",ClampMax="18"))
    float Wrist=0.f;
};

// A single non-duplicated asset shared with the playing world. The preview
// selector is transient and cannot change the startup flow of a packaged game.
UCLASS(BlueprintType)
class OCEANSURVIVAL_API UOceanLook : public UDataAsset
{
    GENERATED_BODY()
public:
#if WITH_EDITORONLY_DATA
    UPROPERTY(EditAnywhere,Transient,NonTransactional,Category="01 · Xem thử",meta=(DisplayName="Cảnh trong Play",ToolTip="Bấm Play và giữ ở màn hình chính. Chọn cảnh để chỉnh trực tiếp. Chọn Chơi bình thường để trở về."))
    ELookScene Preview=ELookScene::Off;
#endif
    UPROPERTY(EditAnywhere,Category="02 · Rìu và giáo",meta=(DisplayName="Rìu đá"))
    FOceanHold Axe;
    UPROPERTY(EditAnywhere,Category="02 · Rìu và giáo",meta=(DisplayName="Giáo"))
    FOceanHold Spear;
    UPROPERTY(EditAnywhere,Category="02 · Rìu và giáo",meta=(DisplayName="Rìu · Cầm bằng tay trái"))
    bool bLeftAxe=false;
    UPROPERTY(EditAnywhere,Category="02 · Rìu và giáo",meta=(DisplayName="Giáo · Hiện thêm tay phải"))
    bool bShowRearHand=false;
    UPROPERTY(EditAnywhere,Category="02 · Rìu và giáo",meta=(DisplayName="Giáo · Xoay cổ tay trái (độ)",ClampMin="-22",ClampMax="22"))
    float SupportRoll=0.f;
    UPROPERTY(EditAnywhere,Category="02 · Rìu và giáo",meta=(DisplayName="Giáo · Trượt tay trái (cm)",ClampMin="-6",ClampMax="1.5"))
    float SupportSlide=0.f;
    UPROPERTY(EditAnywhere,Category="02 · Rìu và giáo",meta=(DisplayName="Độ sáng da",ClampMin="0.50",ClampMax="1.6"))
    float Skin=1.f;
    UPROPERTY(EditAnywhere,Category="03 · Ánh sáng",meta=(DisplayName="Nắng",ClampMin="0",ClampMax="2"))
    float Sunlight=1.f;
    UPROPERTY(EditAnywhere,Category="03 · Ánh sáng",meta=(DisplayName="Ánh sáng trong bóng râm",ClampMin="0.25",ClampMax="2"))
    float Skylight=1.f;
    UPROPERTY(EditAnywhere,Category="03 · Ánh sáng",meta=(DisplayName="Sương",ClampMin="0",ClampMax="2"))
    float Mist=1.f;
    UPROPERTY(EditAnywhere,Category="03 · Ánh sáng",meta=(DisplayName="Tia nắng",ClampMin="0",ClampMax="3"))
    float Shafts=1.f;
    UPROPERTY(EditAnywhere,Category="04 · Rừng",meta=(DisplayName="Độ sáng lá",ClampMin="0.4",ClampMax="1.8"))
    float Foliage=1.f;
    UPROPERTY(EditAnywhere,Category="04 · Rừng",meta=(DisplayName="Sức gió trên tán cây",ClampMin="0",ClampMax="1.8"))
    float Breeze=1.f;
    UPROPERTY(EditAnywhere,Category="04 · Rừng",meta=(DisplayName="Độ nổi đất đá",ClampMin="0.1",ClampMax="2"))
    float Relief=1.f;
    UPROPERTY(EditAnywhere,Category="05 · Nước",meta=(DisplayName="Gợn sóng",ClampMin="0.2",ClampMax="2"))
    float Ripples=1.f;
    UPROPERTY(EditAnywhere,Category="05 · Nước",meta=(DisplayName="Bọt biển",ClampMin="0",ClampMax="2"))
    float Breakers=1.f;
    UPROPERTY(EditAnywhere,Category="05 · Nước",meta=(DisplayName="Độ trong suối",ClampMin="0.4",ClampMax="1.7"))
    float Clarity=1.f;
    UPROPERTY(EditAnywhere,Category="05 · Nước",meta=(DisplayName="Bụi nước thác",ClampMin="0",ClampMax="2"))
    float Spray=1.f;

    static UOceanLook* Load();
    uint32 Serial=1;
#if WITH_EDITOR
    virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif
};
