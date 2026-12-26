#include "BloomMode.h"
#include "BloomStage.h"
#include "BloomHUD.h"
#include "Engine/World.h"

ABloomMode::ABloomMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = ABloomHUD::StaticClass();
}
void ABloomMode::BeginPlay()
{
    Super::BeginPlay();
    GetWorld()->SpawnActor<ABloomStage>();
}
