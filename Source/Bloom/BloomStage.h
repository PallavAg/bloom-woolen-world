#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Walk.h"
#include "BloomStage.generated.h"

class UAudioComponent;
class USoundWave;
class UProceduralMeshComponent;
class ACameraActor;
class UInstancedStaticMeshComponent;

UCLASS()
class BLOOM_API ABloomStage : public AActor
{
    GENERATED_BODY()
public:
    ABloomStage();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
private:
    UPROPERTY(Transient) TObjectPtr<APlayerController> Player;
    UPROPERTY(Transient) TObjectPtr<ACameraActor> Camera;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Dyes;
    UPROPERTY(Transient) TMap<FString,TObjectPtr<USceneComponent>> Parts;
    TMap<FString,FVector> Homes;
    FString Photo;
    int32 Settled=0;
    int32 Click=0;
    double Elapsed=0;
    double PerfStart=0;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Samples;
    int32 WarmFrames=0;
    void WarmCloth();
    void ReadLoom(const FString& Name);
    void Lens(FVector Position, FRotator Direction, float HorizontalFov, float Focus, float Aperture);
    void Tint(const FName& Name, float A, float B, float C);
    void Photograph();
    UPROPERTY(Transient) TObjectPtr<USceneComponent> Doll;
    FBloomMap Map,OtherSide;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> DaySet;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> WoodSet;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LensDye;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> Buttonhole;
    bool Night=false;
    // The portal uses two co-located sets and the same primary camera.
    bool Looking=false;
    float Threshold=-1.f, CrossingYaw=0.f;
    float WindowRadius=0.f;
    FVector StartPoint=FVector::ZeroVector;
    void DrawSets();
    bool WholeSet=false;
    TArray<TWeakObjectPtr<UPrimitiveComponent>> FieldPrimitives,WoodPrimitives;
    void CullThroughHoop(const FBloomLens& Frame);
    void ShowDoor(bool Active);
    void Iris(float DT);
    void Depart();
    void Passage(float DT);
    void ThresholdLens(FBloomLens& Frame);
    void ClearDoor();
    void SetForest(bool On);
    void ForestOptics(bool On);
    void Nocturne(float Dt);
    void BearLight();
    FGlider Ride;
    void Rise();
    void Fly(float Dt,float Ahead,float Strafe,bool Kick);
    void Sail(float Dt);
    void Silkmoth(float Dt);
    void SoarLens(FBloomLens& Frame);
    void ReachForWind(float DT);
    float SwayAt(float Y) const;
    struct FStem {
        USceneComponent* Part=nullptr;
        FVector Home=FVector::ZeroVector;
        int32 Index=0;
        float Started=-1.f;
    };
    TArray<FStem> Sprouts,Floats,Pendants,Crowns;
    FVector2D SeedFall=FVector2D::ZeroVector;
    bool PetalWind=false;
    void WakeCrowns();
    void CrownWave();
    void PlantWood();
    void ClearWood();
    void WakeGlade(bool All);
    void FloatLights();
    struct FMothlet {
        USceneComponent* Body=nullptr;
        USceneComponent* Left=nullptr;
        USceneComponent* Right=nullptr;
        float Start=-1.f,Age=0.f,Phase=0.f,Life=1.f,Size=1.f,Side=1.f;
        bool Updraft=false,Visible=false;
        FVector Home=FVector::ZeroVector,Along=FVector::ZeroVector,Across=FVector::ZeroVector;
    };
    TArray<FMothlet> Firebirds;
    int32 Hatch=0;
    void CutLanterns();
    void Rouse(bool Air);
    void Drift();
    FBloomMap& ValleyTrail(){return Night?OtherSide:Map;}
    FStepBook Book;
    FSmallWalk Pip;
    friend class ABloomHUD;
    bool Hints=true,FastKey=false,RunLock=false;
    float Keys[8]={};
    int32 HearBell=-1;
    float ForestArrival=-1.f;
    float BrookStart=-1.f;
    uint8 BrookSounds=0;
    struct FFlake {
        USceneComponent* Mesh=nullptr;
        FVector Origin=FVector::ZeroVector,Speed=FVector::ZeroVector;
        float Start=-1.f, Span=.77f, Phase=0, Size=1.f;
        bool Air=false;
    };
    TArray<FFlake> DayPetals,NightPetals,WingDust;
    float LastFlake=-3.f,LastGlint=-3.f;
    int32 FlakeIndex=0,ThreadIndex=0;
    bool AtBrook=false;
    void PlayKeys(float DT,float Along,float Side,bool Kick);
    FBloomLens Calm{};
    bool HasCalm=false,CalmWood=false;
    void FloatLens(FBloomLens& Frame,float Dt);
    void PanForPlay(FBloomLens& Frame);
    void Ripple();
    void LeapFromBrook();
    void ClearBrook();
    void Contrails(float Dt);
    void ClearTrails();
    int32 Layout=-1;
    bool Pilot=false;
    bool Ready=false;
    bool Capture=false;
    bool SoundTest=false;
    int32 TailFrames=0;
    double PilotTime=0.;
    bool Finished=false;
    int32 TakeFPS=0, Rehearsal=0, Written=0, FrameCount=0, NumberOfShots=0;
    float Duration=70.f;
    double Previous=0;
    TArray<float> Durations;
    FString Route,WingTrace;
    TSet<FKey> Held;
    int FramePipe=-1;
    bool RunPilot(float& DT);
    void Shoot();
    void EndRoll();
    void ProcessFrame(int32 W,int32 H,const TArray<FColor>& Pixels);
    void Press(const FKey& Key,bool State);
    bool HoldHop=false;
    float TimeOfTake=0.f;
    void SetPip(float Distance);
    void Act(float Delta);
    void Animate(float DT);
    void Landing();
    void ResetGarden();
    void CheckPose();
    // Local artwork names such as "Spindle" can also occur in the valley
    // or wood. A cover piece must never take ownership of a playable pivot.
    UPROPERTY(Transient) TMap<FString,TObjectPtr<USceneComponent>> CoverParts;
    TMap<FString,FVector> CoverHomes;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> Cover;
    bool PrologueActive=false;
    float Weave=-1.f;
    float ThreadTime=-1.f;
    TArray<FQuat> RollFrames;
    void PageOne();
    void Unspool(float Dt,bool Begin);
    void PictureBook(FBloomLens& Frame);
    void Direct(float DT);
    UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> Planters;
    TArray<FSeed> Seeds;
    TArray<int32> Opening;
    TSet<int32> FirstYear;
    TArray<FVisitor> Guests;
    void CutWings();
    void WakeWings(bool All);
    void Flutter();
    void Plant();
    void Unfurl(bool Last);
    void Grow(float DT);
    void FoldBack();
    UPROPERTY(Transient) TObjectPtr<UTexture2D> FlowerPrint;
    TArray<uint8> Prints;
    FIntRect Affected=FIntRect(0,0,0,0);
    void MakePrint();
    UPROPERTY(Transient) TMap<FString,TObjectPtr<USoundWave>> Orchestra;
    UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> Ambience;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Theme;
    FRandomStream Variations=FRandomStream(1803);
    int32 Shoe=0;
    FVector MoteHeight=FVector::ZeroVector;
    float LastTouch=-1.f;
    FString CueLog, FaderLog;
    void Tune();
    void Conduct();
    void Note(FString Name,float Volume, float Pitch=1.f);
    void TouchDown(bool Full);
    void Fleece(float OldPhase);
    void Quiet();
    virtual void EndPlay(const EEndPlayReason::Type Why) override;
    void Stamp(const FSeed& Seed,float Factor);
    void Settle();
};
