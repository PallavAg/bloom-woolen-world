#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BloomHUD.generated.h"

class ABloomStage;

UCLASS()
class BLOOM_API ABloomHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    TWeakObjectPtr<ABloomStage> Stage;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Atlas;
    float SheetWidth=1,SheetHeight=1;
    bool OpenBook();
};
