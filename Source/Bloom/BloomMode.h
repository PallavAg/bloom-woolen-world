#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BloomMode.generated.h"

UCLASS()
class BLOOM_API ABloomMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ABloomMode();
    virtual void BeginPlay() override;
};
