#include "BloomStage.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace {
    float Ramp(float a,float b,float v){return FMath::SmoothStep(a,b,v);}
    float SettleInput(float current,float target,float rate,float dt){
        return FMath::Lerp(current,target,1.f-FMath::Exp(-rate*dt));
    }
}
void ABloomStage::PlayKeys(float Dt,float Along,float Side,bool Kick)
{
    if(Player->WasInputKeyJustPressed(EKeys::H))Hints=!Hints;
    // A single tap keeps the faster gait available on keyboards that
    // cannot send a modifier and several movement keys together.
    if(Player->WasInputKeyJustPressed(EKeys::F))RunLock=!RunLock;
    FastKey=RunLock||Player->IsInputKeyDown(EKeys::LeftShift)||Player->IsInputKeyDown(EKeys::RightShift);
    const bool ToLeft=Player->IsInputKeyDown(EKeys::Q);
    const bool ToRight=Player->IsInputKeyDown(EKeys::E);
    bool Presses[]={Along>0,Side<0,Along<0,Side>0,FastKey,Player->IsInputKeyDown(EKeys::SpaceBar),ToLeft,ToRight};
    for(int i=0;i<UE_ARRAY_COUNT(Presses);i++)
        Keys[i]=SettleInput(Keys[i],Presses[i]?1.f:0.f,Presses[i]?62.f:(i==5?7.83f:12.6f),Dt);
    if(Kick) Keys[5]=1.f;
    const float Pan=float(ToRight)-float(ToLeft);
    Pip.PanIntent=SettleInput(Pip.PanIntent,Pan,4.f,Dt);
    Pip.Pan=SettleInput(Pip.Pan,Pip.PanIntent,4.4f,Dt);
    Pip.Lean=SettleInput(Pip.Lean,Side,2.5f,Dt);
    Pip.Drift=SettleInput(Pip.Drift,Pip.Run,2.53f,Dt);
}

void ABloomStage::PanForPlay(FBloomLens& Frame)
{
    if(Threshold>=0.f)return;
    float walk=1.f-Ramp(0.f,.97f,Pip.Applause);
    if(!Night)walk+=Ramp(11.5f,13.6f,Pip.Applause)*(1.f-Ramp(Map.End-4.1f,Map.End-2.1f,Pip.S));
    if(Ride.T>=0.f)walk*=1.f-Ramp(0.f,.75f,Ride.T);
    if(walk<=.0001f)return;
    const float x=Pip.CameraS;
    const float pan=walk*Pip.Pan*(Night?.74f:1.f);
    const float yaw=12.35f*pan+1.26f*walk*Pip.Lean;
    // Clear the lavender pear at the right bank. Orbit the camera's
    // point of focus, never a shoulder or foot that oscillates each stride.
    const float crane=Night?0.f:4.95f*Ramp(10.1f,11.95f,x)*(1.f-Ramp(12.65f,14.6f,x));
    const FRotator Tilt(Frame.Look.Pitch-walk*crane,Frame.Look.Yaw+yaw,Frame.Look.Roll+.37f*pan);
    const FVector Target=Frame.Eye+Frame.Look.Vector()*(Frame.Focus*100.f);
    Frame.Focus*=1.f-.024f*walk*Pip.Drift;
    Frame.Eye=Target-Tilt.Vector()*(Frame.Focus*100.f);
    Frame.Look=Tilt;
    Frame.Fov+=walk*.85f*Pip.Drift;
}

// Low-pass both ends of the optical axis together, in Cartesian space.
// This keeps the subject centred as the dolly turns through +/-180 degrees.
void ABloomStage::FloatLens(FBloomLens& Frame,float Dt)
{
    if(HasCalm && CalmWood==Night && Dt>0 && FVector::Dist(Frame.Eye,Calm.Eye)<260.){
        const float k=1.f-FMath::Exp(-(Ride.T>=0.f?14.5f:10.75f)*Dt);
        const FVector A=Calm.Eye+Calm.Look.Vector()*(Calm.Focus*100.f);
        const FVector B=Frame.Eye+Frame.Look.Vector()*(Frame.Focus*100.f);
        const double roll=FMath::Lerp(Calm.Look.Roll,Frame.Look.Roll,double(k));
        Frame.Eye=FMath::Lerp(Calm.Eye,Frame.Eye,double(k));
        const FVector Axis=FMath::Lerp(A,B,double(k))-Frame.Eye;
        Frame.Focus=float(Axis.Length()*.01);
        Frame.Look=Axis.Rotation();
        Frame.Look.Roll=roll;
        Frame.Fov=FMath::Lerp(Calm.Fov,Frame.Fov,k);
        Frame.Fstop=FMath::Lerp(Calm.Fstop,Frame.Fstop,k);
    }
    Calm=Frame;
    HasCalm=Dt>0;
    CalmWood=Night;
}
