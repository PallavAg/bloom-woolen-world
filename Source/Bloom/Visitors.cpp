// Twelve tiny pairs of wings, cut from the same felt as the flowers. Their
// curved routes are anchored to real stems in the garden, including the first hop.
#include "BloomStage.h"
#include "Components/SceneComponent.h"

namespace
{
    FVector HeadNear(const TArray<FSeed>& Seeds,FVector2D At)
    {
        double Dist=1.e6;
        FVector Result(At.X,At.Y,.12);
        for(const auto& S:Seeds){
            double Test=FVector2D::DistSquared(At,FVector2D(S.X,S.Y))-.17*S.Height*S.Height;
            if(Test<Dist){Dist=Test;Result=FVector(S.X,S.Y,S.Z+.809*S.Height);}
        }
        return Result;
    }
}
void ABloomStage::CutWings()
{
    for(int I=0;I<12;I++){
        auto Piece=[this,I](const TCHAR* S){return Parts.FindRef(FString::Printf(TEXT("Wing%s%d"),S,I));};
        auto& W=Guests.Emplace_GetRef();
        W.Body=Piece(TEXT("Body"));
        W.L=Piece(TEXT("L")); W.R=Piece(TEXT("R"));
        if(!W.Body||!W.L||!W.R){Guests.Pop();break;}
        for(USceneComponent* Part:{W.Body,W.L,W.R})Part->SetVisibility(false,true);
    }
}
void ABloomStage::WakeWings(bool All)
{
    if(Guests.Num()!=12 || Seeds.IsEmpty())return;
    if(!All){
        // The first butterfly returns after the valley wakes. It lands on a
        // loop of yarn and follows the actual head joint while the player moves.
        if(Pip.Reached&&Pip.Return>.8f&&Pip.Perch<0.f){
            FVisitor& W=Guests[0];
            W.Start=HeadNear(Seeds,Pip.Point+FVector2D(-.654,-.183));
            W.Size=.966f;
            W.Rise=.568f;
            W.Depart=Elapsed+.169f;
            Pip.Perch=W.Depart;
            W.Span=2.227f;
            UE_LOG(LogTemp,Display,TEXT("Bloom | The first butterfly returns"));
            return;
        }
        if(Pip.Landings>1 && !Pip.Reached){
            FTrailKnot K=Map.Station(Pip.S);
            for(int j=0;j<2;j++){
                float side=((Pip.Landings+j)%2) ? -1.f : 1.f;
                if(Pip.Landings%2==0&&j==1)break;
                int i=1+(Pip.Landings*2+j)%11;
                FVisitor& V=Guests[i];
                V.Start=HeadNear(Seeds,Pip.Point+FVector2D(K.DY,-K.DX)*(.642*side)+FVector2D(K.DX,K.DY)*.345);
                V.End=HeadNear(Seeds,Map.Spot(FMath::Min(Map.End,Pip.S+3.16f+j*.45f),-.767f*side));
                V.Size=.681f+.061f*((i*5)%4); V.Rise=.921f+.163f*(i%3);
                V.Depart=Elapsed+.497f+.224f*j; V.Span=4.731f+.293f*(i%3);
            }
            return;
        }
        if(Pip.Landings!=1 || Pip.S>4.f)return;
        FVisitor& W=Guests[0];
        W.Start=HeadNear(Seeds,Pip.Point+FVector2D(.516,.078));
        W.End=HeadNear(Seeds,Pip.Point+FVector2D(.779,.435));
        W.Size=.827f;
        W.Rise=.861f;
        W.Depart=Elapsed+1.114f;
        W.Span=7.21f;
        return;
    }
    // Loose pairs leave the hill as the wave passes. Some cross the stream.
    struct FRoute{double X,Y,Z,W;};
    const FRoute Paths[]={
        {5.43,14.37,3.44,12.625},{6.91,14.71,7.81,13.136},
        {4.57,12.94,2.15,10.27},{6.41,12.01,4.11,8.55},
        {3.43,12.45,1.05,11.81},{3.32,9.56,1.476,6.34},
        {6.59,8.07,4.315,5.21},{3.15,8.27,.19,6.126},
        {1.24,6.46,2.43,4.11},{.659,5.18,-1.04,3.48},
        {4.96,5.39,4.92,2.23}
    };
    for(int I=1;I<Guests.Num();++I){
        const FRoute V=Paths[I-1];
        FVisitor& W=Guests[I];
        W.Start=HeadNear(Seeds,{V.X,V.Y});
        W.End=HeadNear(Seeds,{V.Z,V.W});
        W.Size=.759f+.087f*(I%4);
        W.Rise=1.01f+.179f*((3*I)%4);
        W.Depart=Elapsed+FVector2D::Distance(Pip.Point,{W.Start.X,W.Start.Y})*(.432f/MeadowTempo)+.254f+.105f*(I%4);
        W.Span=5.14f+.486f*((5*I)%4);
    }
}
void ABloomStage::Flutter()
{
    for(int I=0;I<Guests.Num();I++){
        FVisitor& W=Guests[I];
        float T=float(Elapsed)-W.Depart;
        bool Active=W.Depart>=0.f && T>=0.f;
        if(W.Visible!=Active){
            W.Visible=Active;
            for(USceneComponent* Part:{W.Body,W.L,W.R})Part->SetVisibility(Active,true);
        }
        if(!Active)continue;
        float U=FMath::Min(1.f,T/W.Span);
        float Coast=FMath::Max(0.f,FMath::Sin(PI*U));
        float Wingbeat=(2.f*PI)*(2.72f+.317f*(I%4))*T+2.75f*I+.66f*FMath::Sin(3.3f*T+.17f*I);
        const bool Friend=(I==0&&Pip.Perch>=0.f);
        if(Friend){
            if(const USceneComponent* Head=Parts.FindRef(TEXT("Head"))){
                const FVector Knot=Head->GetComponentTransform().TransformPosition(FVector(-.38,-5.37,40.96));
                W.End=FVector(Knot.Y,Knot.X,Knot.Z)*.01;
            }
        }
        auto Course=[&](float Phase) {
            float V=FMath::SmoothStep(0.f,1.f,Phase);
            float Flight=FMath::Sin(PI*Phase);
            FVector P=FMath::Lerp(W.Start,W.End,double(V));
            if(Friend){
                P.X+=Flight*(-.234+.181*FMath::Sin(10.1*Phase+.26));
                P.Y+=Flight*(-.305+.178*FMath::Sin(5.5*Phase+1.39));
            }else if(I==0){
                P.X+=Flight*(.15+.436*FMath::Sin(11.62*Phase-.48));
                P.Y+=Flight*(.69+.837*FMath::Sin(5.51*Phase-1.43));
            }else{
                P.X+=Flight*(.63*FMath::Sin(7.814*Phase+3.59*I));
                P.Y+=Flight*(.59*FMath::Cos(8.311*Phase+3.123*I));
            }
            P.Z+=Flight*(W.Rise+.123*FMath::Sin(14.72*Phase+1.693*I)+.065*FMath::Cos(27.12*Phase));
            return P;
        };
        FVector P=Course(U);
        FVector Tangent=Course(U+.014f)-Course(U-.014f);
        float Yaw=FMath::RadiansToDegrees(FMath::Atan2(Tangent.X,Tangent.Y));
        P.Z+=.016f*Coast*FMath::Sin(Wingbeat-1.08f);
        float Air=FMath::SmoothStep(.0f,.075f,U)*(1.f-FMath::SmoothStep(.88f,1.f,U));
        float Sweep=FMath::Sin(Wingbeat);
        float Angle=FMath::Lerp(47.f+14.f*FMath::Sin(2.67f*T),27.f+47.f*Sweep,Air);
        if(Friend){
            const float Touch=FMath::SmoothStep(.744f,1.f,U);
            const float Rest=FMath::SmoothStep(.85f,1.f,U);
            const float Heading=Pip.Yaw+22.f;
            Yaw+=Touch*FMath::FindDeltaAngleDegrees(Yaw,Heading);
            Angle=FMath::Lerp(Angle,48.f+14.f*FMath::Sin(3.91f*T)+4.f*FMath::Cos(7.f*T),Rest);
        }
        float Radius=W.Size*FMath::SmoothStep(0.f,.391f,T);
        FQuat Frame=FRotator(6.+7.3*Coast*FMath::Sin(8.2*U),Yaw,Air*18.1*FMath::Sin(11.*U+I)).Quaternion();
        const FVector C(P.Y*100.,P.X*100.,P.Z*100.);
        auto Put=[&](USceneComponent* Part,float Alpha){
            const FQuat Rot=Frame*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Alpha));
            Part->SetRelativeTransform(FTransform(Rot,C,FVector(FMath::Max(.001f,Radius))));
        };
        Put(W.Body,0.f);
        Put(W.L,-Angle);
        Put(W.R,Angle+3.51f*FMath::Sin(Wingbeat+.537f));
    }
}
