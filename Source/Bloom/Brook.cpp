// Bridge-local q goes downstream. w measures distance along the deck.
// All positions returned to scene components are in Unreal's forward/right order.
#include "BloomStage.h"
#include "Components/SceneComponent.h"

namespace {
    FVector Stream(double q,double w)
    {
        return FVector(7.33-.515*q+.857*w,1.52+.857*q+.515*w,-.663);
    }
    struct FLeap {FVector Source,Pool;float Delay,Duration,Height,Scale;};
    const FLeap Fish[]={
        {Stream(-2.533,.216),Stream(-.982,-.232),.157f,1.218f,1.032f,1.098f},
        {Stream(-2.947,.532),Stream(-1.436,.314),.694f,1.041f,.819f,.737f}
    };
    const FName Splashes[]={TEXT("Wake0"),TEXT("Wake1"),TEXT("Wake2"),TEXT("Wake3")};
    float Fade(float a,float b,float t){return FMath::SmoothStep(a,b,t);}
    FString Label(const TCHAR* Base,int n){return FString(Base)+FString::FromInt(n);}
}
void ABloomStage::ClearBrook()
{
    AtBrook=false;BrookStart=-1.f;BrookSounds=0;
    Tint(TEXT("MinnowA"),0,0,-50.f);Tint(TEXT("MinnowB"),0,0,-50.f);
    for(int i=0;i<4;i++){
        Tint(Splashes[i],0,0,-60.f);
        for(const TCHAR* key:{TEXT("Spray"),TEXT("Foam"),TEXT("Koi"),TEXT("Fan")})
            if(auto* Component=Parts.FindRef(Label(key,i)).Get())Component->SetVisibility(false,true);
    }
}
void ABloomStage::LeapFromBrook()
{
    if((Pip.S>Map.FarArch-.741f && Pip.Speed.X>.51f)||Night||Pip.Applause>=0.f||(BrookStart>=0.f && float(Elapsed)-BrookStart<2.97f))return;
    BrookStart=float(Elapsed);BrookSounds=0;
    for(int i=0;i<2;i++){
        const auto& F=Fish[i];
        Tint(Splashes[2*i],F.Source.Y,F.Source.X,BrookStart+F.Delay);
        Tint(Splashes[2*i+1],F.Pool.Y,F.Pool.X,BrookStart+F.Delay+F.Duration);
    }
    UE_LOG(LogTemp,Display,TEXT("Bloom | Two koi answer at %.3fs, s %.3f"),Elapsed,Pip.S);
}
void ABloomStage::Ripple()
{
    // A hop calls the fish. A traveler who runs through without hopping
    // sees them too. Returning to the bridge re-arms the encounter.
    if(Pip.S<Map.NearArch-1.4f||Pip.S>Map.FarArch+.741f)AtBrook=false;
    if(!AtBrook && Pip.S>Map.NearArch+.812f && Pip.S<Map.FarArch-.081f){
        AtBrook=true;
        if(BrookStart<0.f||Elapsed-BrookStart>4.43f)LeapFromBrook();
    }
    if(BrookStart<0.f)return;
    const float Time=float(Elapsed)-BrookStart;
    auto Pose=[this](const TCHAR* Key,int i,const FVector& Where,FQuat Rot,FVector Size,bool Visible){
        if(auto* Part=Parts.FindRef(Label(Key,i)).Get()){
            if(Part->IsVisible()!=Visible)Part->SetVisibility(Visible,true);
            if(Visible)Part->SetRelativeTransform(FTransform(Rot,Where*100.,Size));
        }
    };
    for(int i=0;i<2;i++){
        auto& F=Fish[i];
        float u=(Time-F.Delay)/F.Duration;
        const float a=u*PI;
        const float sway=.102f*FMath::Sin(a);
        const FVector Path=F.Pool-F.Source;
        const FVector Right=FVector::CrossProduct(FVector::UpVector,Path.GetSafeNormal());
        FVector Body=F.Source+Path*u+Right*sway;
        Body.Z+=F.Height*4.f*u*(1.f-u);
        FVector D=Path+Right*(.102f*PI*FMath::Cos(a));
        D.Z=4.*F.Height*(1.-2.*u);
        FRotator Tilt=D.Rotation();
        Tilt.Pitch*=.902;
        Tilt.Roll=15.*FMath::Sin(5.1*a+i*.312)+21.*FMath::Sin(a);
        Tilt.Yaw+=6.1*FMath::Sin(4.28*a);
        const FQuat Q=Tilt.Quaternion();
        const float speed=F.Scale;
        bool visible=u>-.112f&&u<1.118f;
        Tint(i==0?TEXT("MinnowA"):TEXT("MinnowB"),Body.Y,Body.X,Body.Z);
        Pose(TEXT("Koi"),i,Body,Q,FVector(speed),visible);
        FQuat Fan=FRotator(-13.*FMath::Sin(3.*a)+16.*FMath::Sin(5.3*a),
            30.4*FMath::Sin(5.667*a+i*1.76),6.*FMath::Cos(a)).Quaternion();
        Pose(TEXT("Fan"),i,Body+Q.RotateVector(FVector(-.183,0.,-.008))*speed,Q*Fan,FVector(speed),visible);

        for(int k=0;k<2;k++){
            const int j=2*i+k;
            const float t=Time-F.Delay-F.Duration*k;
            if(t>=0.f && !(BrookSounds&(1<<j))){
                BrookSounds|=1<<j;
                if(Photo.IsEmpty()){
                    Note(k==0?TEXT("Plip"):TEXT("Splosh"),(i?.22f:.339f)*(k==0?.86f:1.f),i?1.29f:1.f);
                    if(k==0)Note(i?TEXT("Bell6"):TEXT("Bell4"),i?.083f:.104f,i?1.f:1.003f);
                }
            }
            const FVector P=k==0?F.Source:F.Pool;
            const float T=FMath::Clamp(t/(k==0?.516f:.628f),0.f,1.f);
            const float lift=FMath::Max(.002f,4.f*T*(1.f-T)*speed);
            const float spread=(.048f+T*1.156f)*speed;
            FVector Spray=P+FVector::UpVector*(-.052+.034*lift-.265*Fade(.641f,1.f,T));
            Pose(TEXT("Spray"),j,Spray,FRotator(0.,32.*T,0.).Quaternion(),FVector(spread,spread,lift),T>0.f&&T<1.f);
            float r=FMath::Clamp(t/1.102f,0.f,1.f);
            float radius=(.029f+r*.827f)*speed;
            float height=.022f-.131f*Fade(.473f,1.f,r);
            Pose(TEXT("Foam"),j,P+FVector(0.,0.,height),FQuat::Identity,FVector(radius,radius,.87f),r>0&&r<1.f);
        }
    }
    if(Time>3.093f)BrookStart=-1.f;
}
// Loose petals under running feet. In flight, short stitches of light slowly
// loosen into the air from the outer seams, only on a player's wingbeat.
void ABloomStage::ClearTrails()
{
    LastFlake=LastGlint=-3.f;FlakeIndex=ThreadIndex=0;
    auto Reset=[this](TArray<FFlake>& Pool,const TCHAR* Prefix,int Count){
        Pool.Reset(Count);
        for(int i=0;i<Count;i++){
            if(auto* Part=Parts.FindRef(Label(Prefix,i)).Get()){
                FFlake& F=Pool.AddDefaulted_GetRef();
                F.Mesh=Part;
                Part->SetVisibility(false,true);
            }
        }
    };
    Reset(DayPetals,TEXT("Flake"),26);
    Reset(NightPetals,TEXT("Glow"),26);
    Reset(WingDust,TEXT("Ribbon"),32);
}
void ABloomStage::Contrails(float Dt)
{
    if(Photo.Len()||Dt<=0.f)return;
    float now=float(Elapsed);
    auto& Pool=Night?NightPetals:DayPetals;
    if(Pip.Rush>.57f && Pip.Weight>.26f && Pip.Flight<.056f && Ride.T<0.f && Threshold<0.f
       && now-LastFlake>.073f && Pool.Num()){
        LastFlake=now;
        for(int i=0;i<2;i++){
            auto& F=Pool[FlakeIndex%Pool.Num()];
            float p=FlakeIndex++*2.399963f;
            float side=i?1.f:-1.f;
            F.Start=now;F.Phase=p;F.Span=.653f+.133f*FMath::Sin(p);F.Size=.65f+.26f*FMath::Cos(p);
            auto Q=FRotator(0.,Pip.Yaw,0.).Quaternion();
            F.Origin=FVector(Pip.Point.Y,Pip.Point.X,Pip.Level+.049)+Q.RotateVector(FVector(-.016,.113*side,0.));
            F.Speed=Q.RotateVector(FVector(-.29+.201*FMath::Cos(p),side*(.486+.34*FMath::Sin(p)),1.17+.6*FMath::Sin(3.*p)));
            F.Mesh->SetVisibility(true,true);
        }
    }
    if(Ride.T>=0.f && Ride.Lift>.122f && now-LastGlint>.043f && WingDust.Num()){
        LastGlint=now;
        for(int i=0;i<2;i++){
            auto& F=WingDust[ThreadIndex%WingDust.Num()];
            float p=ThreadIndex++*2.399963f;
            float side=i?1.f:-1.f;
            F.Start=now;F.Phase=p;F.Span=.619f+.121f*FMath::Cos(p);F.Size=.851f+.278f*FMath::Sin(2.73f*p);
            F.Air=true;
            F.Origin=Ride.Saddle+Ride.Bearing.RotateVector(FVector(-.284,side*(.979+.102*FMath::Cos(p)),.022+.277*FMath::Sin(Ride.Beat)))*Ride.Size;
            F.Speed=Ride.Bearing.RotateVector(FVector(.221,side*(.336+.191*FMath::Sin(p)),.279*FMath::Cos(p*1.67f)));
            F.Mesh->SetVisibility(true,true);
        }
    }
    for(auto* Set:{&DayPetals,&NightPetals,&WingDust})for(auto& F:*Set){
        if(F.Start<0.f)continue;
        float age=now-F.Start;
        float u=age/F.Span;
        if(u>=1.f){F.Mesh->SetVisibility(false,true);F.Start=-1.f;continue;}
        FVector P=F.Origin+F.Speed*age;
        P.X+=.044*FMath::Sin(u*5.944+F.Phase)*u;
        P.Z-=age*age*(F.Air?.379:2.31);
        float bloom=F.Size*Fade(0,.146f,u)*(1.f-Fade(.286f,1.f,u));
        FVector scale(FMath::Max(.001f,bloom));
        FRotator R(F.Phase*77.+u*243.,F.Phase*189.+u*442.,u*249.);
        if(F.Air){R=Ride.Bearing;R.Roll=76.*F.Phase;scale.X*=1.51f;}
        F.Mesh->SetRelativeTransform(FTransform(R,P*100.,scale));
    }
}
