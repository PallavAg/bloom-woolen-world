// When the player gives Luna a second wingbeat, tiny stitched moths lift
// from the actual wing tips. In the wood, footsteps on the log stir them.
#include "BloomStage.h"
#include "Components/SceneComponent.h"

void ABloomStage::CutLanterns()
{
    for(int I=0;I<24;I++){
        const FString Key=FString::Printf(TEXT("Glimmer%02d"),I);
        FMothlet M;
        M.Body=Parts.FindRef(Key);
        M.Left=Parts.FindRef(Key+TEXT("L"));
        M.Right=Parts.FindRef(Key+TEXT("R"));
        if(M.Body&&M.Left&&M.Right)Firebirds.Add(M);
    }
}
void ABloomStage::Rouse(bool Air)
{
    if(Firebirds.IsEmpty())return;
    const int Count=Air?6:3;
    const FRotator Aim=Air?Ride.Bearing:FRotator(0.,Pip.Yaw,0.);
    FVector Fwd=Aim.Vector();
    FVector Side=FRotator(0.,Aim.Yaw,0.).RotateVector(FVector::RightVector);
    for(int J=0;J<Count;++J){
        int Id=Hatch++%Firebirds.Num();
        FMothlet& M=Firebirds[Id];
        M.Side=Id%2==0?1.f:-1.f;
        M.Phase=2.f*PI*FMath::Frac(Id*.6180339f+Pip.Landings*.2711f);
        M.Updraft=Air;
        M.Start=Elapsed+(Air?.01f:.143f)+(Air?.054f:.121f)*J;
        M.Life=(Air?2.146f:2.931f)+.287f*FMath::Sin(M.Phase);
        M.Size=(Air?.699f:.371f)*(1.f+.188f*FMath::Cos(2.67f*M.Phase));
        M.Along=Fwd;
        M.Across=Side*M.Side;
        M.Home=FVector(Pip.Point.Y,Pip.Point.X,Pip.Level)+M.Across*(Air?1.06:.376);
        M.Home+=Fwd*.161+FVector::UpVector*(Air?.04:.071);
        if(Air){
            auto* Tip=Parts.FindRef(M.Side>0?TEXT("ForeR"):TEXT("ForeL")).Get();
            if(Tip){
                FVector Origin=Tip->GetComponentTransform().TransformPosition(FVector(34.,M.Side*(94.+J*5.),3.));
                M.Home=Origin*.01;
            }
        }
    }
}
void ABloomStage::Drift()
{
    for(auto& M:Firebirds){
        float A=float(Elapsed)-M.Start;
        bool Active=M.Start>=0.f && A>=0.f && A<M.Life;
        if(Active!=M.Visible){
            M.Visible=Active;
            for(auto* N:{M.Body,M.Left,M.Right})N->SetVisibility(Active,true);
        }
        if(!Active)continue;
        float Time=A/M.Life;
        float Phase=M.Phase;
        auto Course=[&](float T){
            float Fade=FMath::SmoothStep(.0f,.19f,T);
            float Wave=FMath::Sin(10.23f*T+Phase)+.29f*FMath::Sin(16.34f*T+.21f*Phase);
            float Away=(M.Updraft?.429f:.236f)*Wave*Fade;
            float Flight=M.Updraft?(2.16f+.671f*FMath::Sin(Phase)):(1.416f+.43f*FMath::Sin(Phase));
            float Hover=.125f*FMath::Sin(17.92f*T-Phase)*Fade;
            return M.Home+M.Along*(Flight*T+.224*Fade*FMath::Sin(7.86*T+Phase))+
                M.Across*(Away+(M.Updraft?1.624:.727)*T)+FVector::UpVector*(
                    M.Updraft?1.86*T+.47*FMath::Sin(T*PI)+Hover:.742*FMath::Sin(T*2.72f)+.398*T+.487*Hover);
        };
        float Size=FMath::Max(.002f,M.Size*FMath::SmoothStep(.0f,.119f,Time)*(1.f-FMath::SmoothStep(.497f,.999f,Time)));
        float Angle=22.f+49.91f*FMath::Sin(A*(19.5f+4.613f*FMath::Cos(Phase))+Phase);
        FVector P=Course(Time);
        auto Head=(Course(Time+.038f)-Course(Time-.038f)).Rotation();
        Head.Pitch=FMath::Clamp(Head.Pitch*.651,-39.,38.);
        Head.Roll=13.84*FMath::Sin(Time*10.321+Phase);
        FQuat Rot=Head.Quaternion();
        auto Arm=[&](USceneComponent* N,float Tilt){
            FQuat Spread(FVector::ForwardVector,FMath::DegreesToRadians(Tilt));
            N->SetRelativeTransform(FTransform(Rot*Spread,P*100.,FVector(Size)));
        };
        Arm(M.Body,0.f);Arm(M.Left,-Angle);Arm(M.Right,Angle);
    }
}
