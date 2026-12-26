#include "BloomStage.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

namespace
{
    const TCHAR* const Beds[]={TEXT("Air"),TEXT("Brook"),TEXT("Axle"),TEXT("Grove"),TEXT("Rush")};
    float FadeCurve(float A,float B,float X){return FMath::SmoothStep(A,B,X);}
}

void ABloomStage::Tune()
{
    if(Orchestra.IsEmpty()){
        TArray<FString> List={TEXT("Spindle"),TEXT("Hop"),TEXT("Land"),TEXT("Wing"),TEXT("Keyhole"),TEXT("Plip"),TEXT("Splosh")};
        for(const TCHAR* Key:Beds)List.Add(Key);
        for(int I=0;I<5;++I)List.Add(FString::Printf(TEXT("Pad%d"),I));
        for(int I=0;I<8;++I)List.Add(FString::Printf(TEXT("Bell%d"),I));
        for(const FString& Key:List) {
            FString Path=FString::Printf(TEXT("/Game/Felt/Sound/%s.%s"),*Key,*Key);
            if(auto* S=LoadObject<USoundWave>(nullptr,*Path))Orchestra.Add(Key,S);
            else UE_LOG(LogTemp,Error,TEXT("Bloom | Sound missing %s"),*Key);
        }
    }
    LastTouch=-1.f; Shoe=0;
    Variations.Reset();
    int32 Count=0;
    for(const TCHAR* Key:Beds){
        USoundWave* Wave=Orchestra.FindRef(Key);
        UAudioComponent* Part=Wave?UGameplayStatics::SpawnSound2D(this,Wave,.001f,1.f,0.f,nullptr,false,false):nullptr;
        Ambience.Add(Part);
        if(Part)++Count;
    }
    UE_LOG(LogTemp,Display,TEXT("Bloom | %d voices, %d active sound beds"),Orchestra.Num(),Count);
}
void ABloomStage::Quiet()
{
    for(UAudioComponent* Part:Ambience) if(IsValid(Part)){Part->Stop();Part->DestroyComponent();}
    Ambience.Reset();
    if(IsValid(Theme))Theme->FadeOut(.1f,0.f);
    Theme=nullptr;
}
void ABloomStage::EndPlay(const EEndPlayReason::Type Why)
{
    if(Pilot)EndRoll();
    Quiet();
    if(Night)ForestOptics(false);
    Super::EndPlay(Why);
}
void ABloomStage::Note(FString Name,float Volume,float Pitch)
{
    if(Pilot)CueLog+=FString::Printf(TEXT("%.6f,%s,%.4f,%.5f\n"),PilotTime,*Name,Volume,Pitch);
    if(USoundWave* Wave=Orchestra.FindRef(Name)){
        if(Name==TEXT("Spindle"))Theme=UGameplayStatics::SpawnSound2D(this,Wave,Volume,Pitch);
        else UGameplayStatics::PlaySound2D(this,Wave,Volume,Pitch);
    }
}
void ABloomStage::TouchDown(bool Full)
{
    if(!Photo.IsEmpty())return;
    static constexpr int32 Melody[]={0,1,2,3,4,0,7,1,2,5,3,2,1,4,0,5};
    float Dt=float(Elapsed)-LastTouch;
    int I=(Pip.Landings-1)%UE_ARRAY_COUNT(Melody);
    float Weight=(Pip.Landings>1)?FadeCurve(.72f,1.5f,Dt):1.f;
    Note(TEXT("Land"),.266f,Variations.FRandRange(.936f,1.045f));
    Note(FString::Printf(TEXT("Bell%d"),Full?5:Melody[I]),Full?.255f:.313f+.114f*Weight);
    LastTouch=Elapsed;
}
void ABloomStage::Fleece(float OldPhase)
{
    if(!Photo.IsEmpty()||(Pip.Hop>=0.f&&Pip.Hop<.887f)||Pip.Weight<.25f)return;
    const bool Step=(Pip.WalkTime<OldPhase)||(OldPhase<.5f && Pip.WalkTime>=.5f);
    if(!Step)return;
    static constexpr int32 Pattern[]={0,1,4,3,2,1,0,3,4,1,2,3};
    int Variant=Pattern[Shoe++%UE_ARRAY_COUNT(Pattern)];
    bool Oak=Pip.S>Map.NearArch&&Pip.S<Map.FarArch;
    Note(FString::Printf(TEXT("Pad%d"),Variant),Variations.FRandRange(.105f,.151f)*Pip.Weight*(1.f+Pip.Rush*.291f),
            Variations.FRandRange(.928f,1.032f)*(Oak?1.18f:1.f)*(1.f+Pip.Rush*.117f));
}
void ABloomStage::Conduct()
{
    if(Ambience.Num()!=UE_ARRAY_COUNT(Beds))return;
    float A=Pip.Applause;
    float Crescendo=FadeCurve(0.f,.72f,A)*(1.f-FadeCurve(14.f,18.5f,A));
    float Back=1.f-FadeCurve(3.f,9.f,A)*(1.f-Pip.Return);
    const float NearWater=FadeCurve(1.f,6.19f,Pip.S)*(1.f-FadeCurve(9.48f,14.f,Pip.S));
    const float Nearby=FadeCurve(12.5f,17.82f,Pip.S);
    float Nocturne=Night?1.f:FadeCurve(.003f,2.22f,Threshold)*.79f+.21f*FadeCurve(9.41f,12.08f,A)*float(Looking);
    float InFlight=FadeCurve(.0f,2.57f,Ride.T)*(1.f-FadeCurve(31.1f,34.47f,Ride.T));
    float Breeze=.671f+.349f*Ride.Velocity+.482f*Ride.Lift;
    float Levels[]={(.103f+.042f*Nearby+.017f*Crescendo)*(1.f-Nocturne),
                    (.021f+.139f*NearWater)*(1.f-Nocturne),
                    .181f*Nearby*(.24f+.76f*Back)*(1.f-Nocturne),
                    .159f*Nocturne*(1.f-.51f*InFlight),
                    .154f*Nocturne*InFlight*Breeze};
    if(PrologueActive)Levels[1]*=FadeCurve(1.084f,2.482f,Weave);
    const float Start=FadeCurve(0.f,1.34f,float(Elapsed));
    for(int I=0; I<UE_ARRAY_COUNT(Beds); ++I){
        Levels[I]=FMath::Max(.00051f,Levels[I]*Start);
        if(IsValid(Ambience[I]))Ambience[I]->SetVolumeMultiplier(Levels[I]);
    }
    if(Pilot)FaderLog+=FString::Printf(TEXT("%.6f,%.5f,%.5f,%.5f,%.5f,%.5f\n"),PilotTime,Levels[0],Levels[1],Levels[2],Levels[3],Levels[4]);
}
