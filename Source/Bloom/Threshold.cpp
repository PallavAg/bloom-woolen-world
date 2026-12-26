#include "BloomStage.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/MeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
    // Positions below are in Unreal's forward, right, up order, in metres.
    const FVector Entry(15.357,6.235,.92);
    const FVector FrameCentre(15.105,6.229,1.623);
    float EaseBetween(float a,float b,float t){return FMath::SmoothStep(a,b,t);}
    FBloomLens MixLens(const FBloomLens& L,const FBloomLens& R,double t){
        FVector from=FMath::Lerp(L.Eye,R.Eye,t);
        FVector aim=FMath::Lerp(L.Eye+L.Look.Vector()*(100.*L.Focus),R.Eye+R.Look.Vector()*(100.*R.Focus),t);
        return {from,(aim-from).Rotation(),FMath::Lerp(L.Fov,R.Fov,float(t)),float((aim-from).Size()*.01),FMath::Lerp(L.Fstop,R.Fstop,float(t))};
    }
}
// Keep the wool geometry resident. Rebuilding thousands of scene proxies or
// switching all their materials as the iris opens can drop entire frames.
// Culling by primitive ID also skips the unseen world in depth and stencil.
void ABloomStage::DrawSets()
{
    auto& Hidden=Player->HiddenPrimitiveComponents;
    Hidden.Reset();
    auto Hide=[&Hidden](USceneComponent* Parent){
        TArray<USceneComponent*> Children;
        Parent->GetChildrenComponents(true,Children);
        for(auto* C:Children)if(auto* M=Cast<UPrimitiveComponent>(C))Hidden.Add(M);
    };
    if(!Looking){
        Hide(Night?DaySet.Get():WoodSet.Get());
        Hide(Buttonhole);
        Tint(TEXT("Porthole"),Night?-1.f:0.f,Night?1.f:0.f,0.f);
    }
}
void ABloomStage::CullThroughHoop(const FBloomLens& Frame)
{
    if(!Looking)return;
    // As the camera rounds the near bank, hold the cottage in the
    // aperture, then surrender the angle to the player crossing the ring.
    const float opening=1.f-EaseBetween(.0f,.46f,Threshold);
    const float unfold=1.f-EaseBetween(.217f,2.147f,Threshold);
    const FRotator axis=(FrameCentre-Frame.Eye*.01).Rotation();
    const FRotator front=(FrameCentre-MillEye).Rotation();
    const double yaw=FMath::FindDeltaAngleDegrees(front.Yaw,axis.Yaw);
    const double pitch=FMath::Clamp(axis.Pitch-front.Pitch,-13.,9.);
    WoodSet->SetRelativeRotation(FRotator(pitch*opening,-31.4*unfold+yaw*opening,0.));
    if(WholeSet)return;
    // Approximate the window conservatively by eight planes tangent to its
    // outside. Reject whole mesh bounds only. The complementary pixel masks
    // still draw every thread in the aperture and do the exact circular cut.
    auto& Hidden=Player->HiddenPrimitiveComponents;
    Hidden.Reset();
    const FVector Portal=Buttonhole->GetComponentLocation();
    const FVector Eye=Frame.Eye;
    double Reach=Portal.X-Eye.X;
    if(Reach<5.)return;
    double R=WindowRadius*100.;
    if(Threshold>1.1f){
        // A circle contains the view once all four corners lie inside it.
        auto M=FRotationMatrix(Frame.Look);
        const double U=FMath::Tan(FMath::DegreesToRadians(double(Frame.Fov)*.5));
        bool Filled=true;
        for(int H:{-1,1})for(int V:{-1,1}){
            FVector Ray=M.GetUnitAxis(EAxis::X)+M.GetUnitAxis(EAxis::Y)*(H*U)+M.GetUnitAxis(EAxis::Z)*(V*U*9./16.);
            if(Ray.X<=.01 || (Eye+FVector(Ray)*(Reach/Ray.X)-Portal).Size()>R-14.)Filled=false;
        }
        if(Filled){
            Hidden.Append(FieldPrimitives);
            return;
        }
    }
    FVector Tangent[8],Magnitude[8];
    for(int i=0;i<8;i++){
        const double C=FMath::Cos(i*UE_DOUBLE_PI*.25),S=FMath::Sin(i*UE_DOUBLE_PI*.25);
        Tangent[i]=FVector(C*(Eye.Y-Portal.Y)+S*(Eye.Z-Portal.Z)-R-14.,Reach*C,Reach*S);
        Magnitude[i]=Tangent[i].GetAbs();
    }
    for(auto Primitive:WoodPrimitives){
        auto* M=Primitive.Get();
        if(!M || !M->IsVisible())continue;
        const FVector Mid=M->Bounds.Origin-Eye;
        const FVector Half=M->Bounds.BoxExtent+FVector(17.);
        for(int i=0;i<8;i++){
            if((Mid|Tangent[i])>(Half|Magnitude[i])){
                Hidden.Add(Primitive);break;
            }
        }
    }
}
void ABloomStage::ShowDoor(bool Active)
{
    if(Looking==Active)return;
    Looking=Active;
    DrawSets();
    const FVector Offset=Active?Entry:FVector::ZeroVector;
    WoodSet->SetRelativeRotation(FRotator::ZeroRotator);
    WoodSet->SetRelativeLocation(Offset*100.);
    Tint(TEXT("StageShift"),Offset.Y,Offset.X,Offset.Z);
    if(Active){
        Note(TEXT("Bell3"),.114f,.75f);
        if(!Pip.KeySound){Note(TEXT("Keyhole"),.226f); Pip.KeySound=true;}
        UE_LOG(LogTemp,Display,TEXT("Bloom | The buttonhole opens at %.2fs"),Elapsed);
    }
}
void ABloomStage::ClearDoor()
{
    ShowDoor(false);
    if(!Night){auto& Optics=Camera->GetCameraComponent()->PostProcessSettings;
        Optics.BloomIntensity=.327f;Optics.BloomThreshold=.94f;Optics.VignetteIntensity=.205f;}
    Threshold=-1.f;WindowRadius=0.f;
    Tint(TEXT("Porthole"),0,0,0);
    Tint(TEXT("StageShift"),0,0,0);
}
void ABloomStage::Iris(float DT)
{
    if(Night||Pip.Applause<0.f)return;
    float Approach=EaseBetween(Map.End-3.48f,Map.End-1.76f,Pip.S);
    float D=EaseBetween(9.76f,11.974f,Pip.Applause)*Approach;
    if(Threshold>=0.f)D=1.f;
    ShowDoor(D>.001f);
    if(!Looking)return;
    float T=Threshold;
    float Out=EaseBetween(.839f,3.21f,T);
    float Roll=EaseBetween(.13f,2.914f,T);
    float Ring=EaseBetween(0.f,.744f,D);
    float Ease=.034f*FMath::Sin(PI*D*2.67f)*(1.f-D)*Ring;
    WindowRadius=.749f*Ring+Ease+2.295f*Out;
    float Warmth=EaseBetween(.18f,.97f,D);
    float Reveal=EaseBetween(.217f,2.147f,T);
    auto& Optics=Camera->GetCameraComponent()->PostProcessSettings;
    Optics.BloomIntensity=.327f+.107f*Reveal;
    Optics.BloomThreshold=.94f-.411f*Reveal;
    Optics.VignetteIntensity=.205f+.079f*Reveal;
    FVector At=FrameCentre+FVector(-3.141*Out,-.075*Roll,-.241*(1.-D)+.044*Out);
    Tint(TEXT("Gate"),At.Y,At.X,At.Z);
    Tint(TEXT("Porthole"),WindowRadius,Out,Warmth);
    float Spin=147.f*(1.f-Ring)+Roll*126.f+FMath::Fmod(float(Elapsed)*2.93f,360.f);
    Buttonhole->SetRelativeTransform(FTransform(FRotator(0,0,Spin),At*100.,FVector(FMath::Max(.0001f,WindowRadius))));
    for(int32 I=0;I<15;++I){
        USceneComponent* Petal=Parts.FindRef(FString::Printf(TEXT("Ray%d"),I));
        if(!Petal)continue;
        float Start=.058f+.017f*((I*4)%15);
        float TPetal=EaseBetween(Start,Start+.579f,D);
        float Catch=FMath::Sin(TPetal*7.76f)*(1.f-TPetal);
        float Scale=FMath::Max(.002f,TPetal*(1.-.583f*Catch+.088f*FMath::Sin(2.39f*float(Elapsed)+I*1.257f)));
        Petal->SetRelativeScale3D(FVector(Scale));
        Petal->SetRelativeRotation(FRotator(0,0,(1.f-TPetal)*74.f+6.83f*FMath::Sin(1.87f*float(Elapsed)+I*.73f)));
    }
    if(USceneComponent* Braid=Parts.FindRef(TEXT("Spooling")))Braid->SetRelativeRotation(FRotator(0,0,-Spin*1.711f));
}
void ABloomStage::Depart()
{
    if(Threshold>=0.f||Night)return;
    StartPoint=FVector(Pip.Point.Y,Pip.Point.X,Pip.Level);
    CrossingYaw=Pip.Yaw;
    Pip.Watch=false;
    Pip.Buffer=0.f;Pip.Speed=FVector2D::ZeroVector;
    Pip.Perch=-1.f;
    Pip.Rush=Pip.Run=0.f;
    Threshold=0.f;
    Note(TEXT("Bell1"),.192f,.75f);
    UE_LOG(LogTemp,Display,TEXT("Bloom | Walking through the opening at %.2fs"),Elapsed);
}
void ABloomStage::Passage(float DT)
{
    float Old=Threshold;
    Threshold+=DT*CrossingTempo;
    float T=Threshold;
    Pip.Applause+=DT*MeadowTempo;
    Pip.Return=1.f;
    float F=EaseBetween(.085f,2.635f,T);
    FVector Path=FMath::Lerp(StartPoint,Entry,double(F));
    Path.Y+=.028*FMath::Sin(F*PI);
    const float Distance=FVector2D::Distance(Pip.Point,FVector2D(Path.Y,Path.X));
    Pip.Point=FVector2D(Path.Y,Path.X);
    Pip.Level=Path.Z;
    FVector Dir=Entry-StartPoint;
    float Target=Dir.Rotation().Yaw;
    float Yaw=CrossingYaw+FMath::FindDeltaAngleDegrees(CrossingYaw,Target)*EaseBetween(0,.436f,T);
    Pip.Yaw=FMath::UnwindDegrees(Yaw+FMath::FindDeltaAngleDegrees(Yaw,10.7f)*EaseBetween(.836f,2.54f,T));
    float OldPhase=Pip.WalkTime;
    Pip.WalkTime=FMath::Frac(Pip.WalkTime+Distance/.49f);
    Pip.IdleTime=FMath::Frac(Pip.IdleTime+.196f*DT);
    Pip.Weight=EaseBetween(.05f,.73f,T)*(1.f-EaseBetween(1.72f,2.66f,T))*EaseBetween(.021f,.526f,float(Dir.Size()));
    Pip.Hop=T>=1.112f&&T<2.112f?T-1.112f:-1.f;
    Fleece(OldPhase);
    if(Old<1.112f && T>=1.112f)Note(TEXT("Hop"),.197f);
    if(Old<1.779f && T>=1.779f){
        Note(TEXT("Land"),.213f,.934f);
        Note(TEXT("Bell6"),.158f);
    }
    if(T>=3.168f){
        const float First=Pip.FirstBloom;
        const int Count=Pip.Landings;
        const float Phase=Pip.IdleTime;
        ClearDoor();
        SetForest(true);SetPip(0.f);
        Pip.IdleTime=Phase;
        Pip.FirstBloom=First;Pip.Landings=Count;
        for(int I=0;I<3;I++)Tint(FName(*FString::Printf(TEXT("Pulse%d"),I)),0,0,-100);
        // Both camera and forest share the same shift. Retain the lens history.
        UE_LOG(LogTemp,Display,TEXT("Bloom | Crossed to the forest at %.2fs"),Elapsed);
    }
}
void ABloomStage::ThresholdLens(FBloomLens& Frame)
{
    if(Night||Pip.Applause<0.f)return;
    if(Threshold<0.f)return;
    const FVector Aim=MillAim;
    FSmallWalk Future;
    Future.LensLevel=OtherSide.Feet(OtherSide.Spot(0,0));
    FBloomLens Lantern=ComposeShot(OtherSide,Future,true);
    Lantern.Eye+=Entry*100.;
    float T=Threshold;
    double s=EaseBetween(.083f,3.105f,T);
    Frame=MixLens(Frame,Lantern,s);
    const double Surge=FMath::Sin(PI*s);
    Frame.Eye.X+=1.143*100.*Surge;
    Frame.Eye.Y-=.414*100.*Surge;
    Frame.Eye.Z-=.127*100.*Surge;
    FVector Target=FMath::Lerp(Aim,(Lantern.Eye*.01+Lantern.Look.Vector()*Lantern.Focus),s)+FVector(.24*Surge,-.034*Surge,.091*Surge);
    Frame.Look=(Target*100.-Frame.Eye).Rotation();
    Frame.Focus=(Target-Frame.Eye*.01).Size();
    Frame.Fov+=4.62f*Surge;
    Frame.Look.Roll=Surge*1.94f;
}
