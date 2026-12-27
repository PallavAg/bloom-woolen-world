#pragma once
#include "CoreMinimal.h"

// Path positions in the hand-built miniature, in metres. X goes to the right.
// The reveal shader and rolling ball use this same trail clock.
inline float TrailStamp(float X,float Y){return 1.954f+.154f*Y+.018f*X;}
struct FTrailKnot
{
    float S,X,Y,Z,Width,DX,DY,Left,Right;
};
struct FBloomMap
{
    TArray<FTrailKnot> Trail;
    TArray<float> Height;
    int32 NX=0,NY=0;
    float OX=0, OY=0, Step=0, Start=0, End=0, NearArch=0, FarArch=0;
    void Load(const TCHAR* Name=TEXT("Trail.bin"));
    FTrailKnot Station(float S) const;
    FVector2D Spot(float S,float Q) const;
    float Elevation(float X,float Y) const;
    float Feet(FVector2D Position) const;
};
struct FStepBook
{
    TArray<FString> Names;
    TArray<FTransform> Clips[5];
    void Load();
    FTransform Pose(int32 Joint,int32 Clip,float Phase) const;
};
struct FSeed
{
    float X,Y,Z,Height,Yaw,Lean,Pattern,Bed;
    int32 Index=INDEX_NONE;
    float Opening=-1.f;
    float Phase=0.f;
    bool Moving=false;
    int32 Shade=0;
};
// The flower front, camera flight and opening petals share this clock.
constexpr float MeadowTempo=2.91f;
constexpr float CrossingTempo=2.035f;
// Match the last aerial pose and the first step through the hoop exactly.
inline const FVector MillEye(10.316,7.587,1.935);
inline const FVector MillAim(14.74,5.906,1.617);
constexpr float MillFov=46.02f,MillStop=1.313f;
struct FSmallWalk
{
    bool KeySound=false, EnterQueued=false;
    float S=0, Q=0;
    float Yaw=14.f, WalkTime=0.f, Weight=0.f, IdleTime=0.f;
    float Run=0, Rush=0, Pan=0, Lean=0, PanIntent=0, Drift=0;
    float Hop=-1.f, Buffer=0.f, Flight=0.f, SteerTime=0.f;
    FVector2D Speed=FVector2D::ZeroVector;
    FVector2D Point=FVector2D::ZeroVector;
    float Level=0, LensLevel=0, CameraS=0, CameraQ=0;
    float FirstBloom=-1.f, LastBloom=-1.f, Perch=-1.f;
    float Applause=-1.f, SailAngle=0.f, Return=0.f;
    FVector2D LastGarden=FVector2D::ZeroVector;
    int32 Landings=0, Rings=0;
    bool Reached=false, Watch=false, Answered=false;
    float ArrivalYaw=0.f;
};
struct FVisitor
{
    USceneComponent* Body=nullptr;
    USceneComponent* L=nullptr;
    USceneComponent* R=nullptr;
    FVector Start=FVector::ZeroVector,End=FVector::ZeroVector;
    float Depart=-1.f,Span=1.f,Size=1.f,Rise=1.f;
    bool Visible=false;
};
struct FGlider
{
    float T=-1.f, Beat=0.f, Flap=-1.f, Lift=0.f;
    float LiftFrom=0.f, LiftRate=0.f;
    float Side=0.f, Lean=0.f, Velocity=1.f, Roll=0.f, Pitch=0.f;
    float ApproachYaw=0.f, Arrived=-1.f, Chorus=-1.f;
    FVector Start=FVector::ZeroVector;
    FVector Saddle=FVector::ZeroVector;
    FVector Offset=FVector::ZeroVector;
    FRotator Bearing=FRotator::ZeroRotator;
    FRotator Attitude=FRotator::ZeroRotator;
    float SeedRelease=-1.f, FlewOn=-1.f;
    float Size=.069f;
};
struct FBloomLens
{
    FVector Eye;
    FRotator Look;
    float Fov,Focus,Fstop;
};
FBloomLens ComposeShot(const FBloomMap& Map,const FSmallWalk& P,bool Wood=false);
