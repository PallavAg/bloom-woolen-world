#include "BloomStage.h"
#include "Camera/CameraActor.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "InputCoreTypes.h"

namespace
{
    float Approach(float Current,float Target,float Rate,float Dt)
    {
        return FMath::Lerp(Current,Target,1.f-FMath::Exp(-Rate*Dt));
    }
    float Arc(float A,float B,float T){return FMath::SmoothStep(A,B,T);}
    constexpr float FallTime=16.f/24.f;
    constexpr float StepLength=.49f;
    constexpr float DayStride=.726f;
    // Reserve the last stride for the passage through the open portal.
    // Until then the lower hem of the rotating sail sweeps this space.
    float WalkingLimit(float End,bool InWood){return InWood?End:End-StepLength;}
}
void ABloomStage::SetPip(float S)
{
    Pip=FSmallWalk();
    Pip.S=Pip.CameraS=FMath::Clamp(S,Map.Start,WalkingLimit(Map.End,Night));
    Pip.Point=Map.Spot(Pip.S,0.f);
    Pip.Level=Pip.LensLevel=Map.Feet(Pip.Point);
    const auto At=Map.Station(Pip.S);
    Pip.Yaw=FMath::RadiansToDegrees(FMath::Atan2(At.DX,At.DY));
    if(FMath::Abs(S)<.2f)Pip.Yaw=Night?10.7f:2.65f;
}
void ABloomStage::ResetGarden()
{
    HasCalm=false;
    Ride=FGlider();
    ClearBrook();
    ClearTrails();
    FastKey=RunLock=false;
    for(float& Key:Keys)Key=0;
    ClearWood();
    ClearDoor();
    SetForest(false);
    FoldBack();
    for(auto& Visitor:Guests)Visitor.Depart=-1.f;
    SetPip(0.f);
    for(int32 I=0;I<3;I++)Tint(FName(*FString::Printf(TEXT("Pulse%d"),I)),0,0,-100);
    Elapsed=0.;
    TimeOfTake=0.f;
    if(Cover)PageOne();
    Quiet();
    if(Photo.IsEmpty())Tune();
}
void ABloomStage::CheckPose()
{
    static const float Stops[]={0.f,1.38f,3.62f,5.64f,6.45f,7.43f,8.17f,9.51f,10.84f,12.30f,13.91f,15.36f,16.73f,18.3f};
    if(Layout>=300){
        constexpr float SkyTimes[]={.0f,.62f,1.27f,1.62f,1.98f,2.52f,3.04f,3.82f,4.52f,5.75f,6.74f,7.77f,9.f,10.17f,11.55f,12.9f,14.42f,16.f,17.51f,19.22f,20.82f,22.33f,24.12f,25.57f,26.63f,27.98f,29.42f,30.91f,32.f,33.16f,34.4f};
        if(Layout==300){
            SetPip(Map.End-.139f);Pip.Landings=10;Pip.FirstBloom=-6.f;
            Rise();
        }
        float T=SkyTimes[Layout-300];
        Elapsed=Ride.T=T;Ride.Beat=T*7.56f;
        Sail(0.f);
        return;
    }
    if(Layout>=200){
        if(Layout==200) {Elapsed=0.;SetPip(Map.End-.799f);Landing();}
        constexpr float GateTimes[]={9.46f,10.14f,10.61f,11.07f,11.55f,12.24f,12.74f,13.12f,13.54f,13.88f,14.26f,14.75f,15.05f,15.38f,15.76f};
        const float T=GateTimes[Layout-200];Pip.Applause=Elapsed=T;
        Pip.Return=FMath::Clamp((T-7.96f)/3.54f,0.f,1.f);
        Pip.Watch=false;Pip.Yaw=9.48f;
        if(Layout==206)Depart();
        if(Layout>=206){Threshold=T-12.71f;Passage(0.f);}
        Pip.SailAngle=-129.f-31.5f*T;
        return;
    }
    if(Layout>=100){
        if(Layout==100){
            SetPip(Map.End-.139f);
            Elapsed=0.;Landing();
        }
        constexpr float Times[]={0.f,.81f,1.69f,2.52f,3.78f,4.87f,6.28f,7.85f,9.37f,10.51f,12.08f,14.65f};
        Elapsed=Pip.Applause=Times[Layout-100];
        Pip.SailAngle=-56.f-24.5f*(float)Elapsed;
        return;
    }
    if(Night){
        constexpr float ForestSteps[]={0.f,-1.38f,.81f,1.72f,2.68f,3.54f,4.51f,5.48f,6.45f,7.43f,8.48f,9.58f,10.41f,11.58f};
        SetPip(ForestSteps[Layout]);
    } else SetPip(Stops[Layout]);
    if(Layout>0&&Layout<13){Pip.WalkTime=Layout%2?.256f:.717f;Pip.Weight=1.f;}
}
void ABloomStage::Act(float Dt)
{
    if(Player->WasInputKeyJustPressed(EKeys::Escape)){
        UKismetSystemLibrary::QuitGame(this,Player,EQuitPreference::Quit,false);return;
    }
    if(Player->WasInputKeyJustPressed(EKeys::R)){ResetGarden();return;}
    auto Down=[this](const FKey& A,const FKey& B){return (Player->IsInputKeyDown(A)||Player->IsInputKeyDown(B))?1.f:0.f;};
    float Along=Down(EKeys::W,EKeys::Up)-Down(EKeys::S,EKeys::Down);
    float Side=Down(EKeys::D,EKeys::Right)-Down(EKeys::A,EKeys::Left);
    bool Pressed=Player->WasInputKeyJustPressed(EKeys::SpaceBar);
    PlayKeys(Dt,Along,Side,Pressed);
    if(PrologueActive){
        Unspool(Dt,Pressed||Along>0.f||Player->WasInputKeyJustPressed(EKeys::Enter));
        return;
    }
    if(Threshold>=0.f){Passage(Dt);return;}
    if(Ride.T>=0.f){Fly(Dt,Along,Side,Pressed);return;}
    if(Pip.Applause>=0.f) {
        Pip.Applause+=Dt*MeadowTempo;
        Pip.Return=FMath::Clamp((Pip.Applause-7.96f)/3.54f,0.f,1.f);
        // A tap as the last petals unfold is an entrance request, not
        // a second jump. Remember it until the camera reaches Pip.
        const bool AtRing=Looking && Pip.Applause>=10.97f && Pip.S>=Map.End-1.47f;
        if(!AtRing || Along<-.02f)Pip.EnterQueued=false;
        if(AtRing && Pressed){Pip.EnterQueued=true;Pressed=false;}
        if(AtRing && Pip.Applause>=11.91f && (Along>.02f || Pip.EnterQueued) && Pip.Hop<0){
            Depart();Passage(Dt);return;
        }
    }
    if(Pip.Hop>=0.f) {
        const float Prev=Pip.Hop;
        Pip.Hop+=Dt;
        if(Prev<FallTime && Pip.Hop>=FallTime){Landing();if(Ride.T>=0.f)return;}
        if(Pip.Hop>=1.f)Pip.Hop=-1.f;
    }
    Pip.Buffer=Pressed?.174f:FMath::Max(0.f,Pip.Buffer-Dt);
    if(!Night && Pressed && Pip.S>=Map.NearArch-.67f && Pip.S<=Map.FarArch-.13f)LeapFromBrook();
    if(Pip.Buffer>0.f && (Pip.Hop<0 || Pip.Hop>.846f)){Pip.Buffer=0;Pip.Hop=0;Note(TEXT("Hop"),.137f,Variations.FRandRange(.964f,1.057f));}
    if(HoldHop)Pip.Hop=.40f;
    FVector2D Desire(Along,Side);
    if(Desire.SizeSquared()>1.)Desire.Normalize();
    if(FMath::Abs(Side)>.01)Pip.SteerTime=0;
    else Pip.SteerTime+=Dt;
    float Sgn=Pip.S;
    // Keep each planted foot travelling at floor speed around the outside of a bend.
    float LocalLength=(Map.Spot(Sgn+.028f,Pip.Q)-Map.Spot(Sgn-.028f,Pip.Q)).Size()/.056f;
    float SpeedFactor=FMath::Clamp(LocalLength,.69f,1.52f);
    // Both gaits use the same stance phase. Interpolate distance per
    // stride with speed so the planted shoe still grips the felt.
    const float Walk=Night?.669f:DayStride;
    const bool WantRun=FastKey && Desire.SizeSquared()>.001;
    Pip.Run=Approach(Pip.Run,WantRun?1.f:0.f,WantRun?9.4f:10.3f,Dt);
    const float Pace=FMath::Lerp(Walk,Night?1.515f:1.694f,Pip.Run);
    float NewS=Desire.X*Pace/SpeedFactor;
    float NewQ=Desire.Y*Pace;
    if(FMath::Abs(Side)<.01f && FMath::Abs(Along)>.01f){
        float Assist=Arc(.11f,.86f,Pip.SteerTime);
        NewQ-=Assist*FMath::Clamp(Pip.Q*.68f,-.239f,.239f);
    }
    Pip.Speed.X=Approach(Pip.Speed.X,NewS,16.f,Dt);
    Pip.Speed.Y=Approach(Pip.Speed.Y,NewQ,15.f,Dt);
    const float Stop=WalkingLimit(Map.End,Night);
    Pip.S=FMath::Clamp(Pip.S+(float)Pip.Speed.X*Dt,Map.Start,Stop);
    FTrailKnot Here=Map.Station(Pip.S);
    // The path curves right at the door. Taper the inside edge over the
    // final bend so a sideways step cannot carry Pip under the blades.
    if(!Night)Here.Left=FMath::Min(Here.Left,.19f+.84f*(Stop-Pip.S));
    Pip.Q=FMath::Clamp(Pip.Q+(float)Pip.Speed.Y*Dt,-Here.Left,Here.Right);
    FVector2D Old=Pip.Point;
    Pip.Point=Map.Spot(Pip.S,Pip.Q);
    FVector2D Delta=Pip.Point-Old;
    float Travel=Delta.Size();
    float Fraction=FMath::Clamp(Travel/(Dt*Pace+.0000001f),0.f,1.f);
    if(Pip.Applause>.28f && (Pressed||Travel>.012f*Dt))Pip.Watch=false;
    if(Travel>.0002f*Dt){
        const float Target=FMath::RadiansToDegrees(FMath::Atan2(Delta.X,Delta.Y));
        const float Alpha=(1.f-FMath::Exp(-13.3f*Dt))*Arc(.009f,.12f,Fraction);
        float Turn=FMath::FindDeltaAngleDegrees(Pip.Yaw,Target);
        Pip.Yaw=FMath::UnwindDegrees(Pip.Yaw+FMath::Clamp(Alpha*Turn,-389.f*Dt,389.f*Dt));
    }
    const float OldPhase=Pip.WalkTime;
    float Actual=Travel/FMath::Max(.001f,Dt);
    Pip.Rush=Approach(Pip.Rush,Arc(Walk*.96f,Night?1.456f:1.590f,Actual),10.46f,Dt);
    const float Stride=FMath::Lerp(StepLength,.818f,Pip.Rush);
    Pip.WalkTime=FMath::Frac(Pip.WalkTime+Travel/Stride);
    Fleece(OldPhase);
    Pip.IdleTime=FMath::Frac(Pip.IdleTime+Dt*.20f);
    Pip.Weight=Approach(Pip.Weight,Arc(.025f,.94f,Fraction),16.3f,Dt);
    Pip.Level=Map.Feet(Pip.Point)+(Night?SwayAt(Pip.Point.Y):0.f);
}
void ABloomStage::Landing()
{
    const int32 Index=Pip.Landings%3;
    // Repeating a hop at the same spot grows concentric rings of meadow.
    // This also works at the edges of the bridge and after walking backwards.
    bool Revisit=Pip.Landings>0 && float(Elapsed)-Pip.LastBloom<6.5f
        && FVector2D::DistSquared(Pip.LastGarden,Pip.Point)<.45f*.45f;
    Pip.Rings=Revisit?FMath::Min(Pip.Rings+1,3):0;
    Pip.LastGarden=Pip.Point;
    ++Pip.Landings;
    if(Pip.Landings==1)Pip.FirstBloom=Elapsed;
    Pip.LastBloom=Elapsed;
    MoteHeight[Index]=Pip.Level;
    Tint(TEXT("Heights"),MoteHeight.X,MoteHeight.Y,MoteHeight.Z);
    Tint(FName(*FString::Printf(TEXT("Pulse%d"),Index)),Pip.Point.X,Pip.Point.Y,(float)Elapsed);
    if(Night){
        TouchDown(false);
        WakeGlade(false);
        if(Pip.S<=Map.End-1.35f)Rouse(false);
        if(Pip.S>Map.End-1.35f)Rise();
        UE_LOG(LogTemp,Display,TEXT("Bloom | Forest landing %d at %.3f"),Pip.Landings,Pip.S);
        return;
    }
    if(Pip.S>=Map.NearArch-.64f && Pip.S<=Map.FarArch-.07f&&BrookStart<0)LeapFromBrook();
    bool Crescendo=Pip.S>Map.End-1.39f && !Pip.Reached;
    if(Crescendo) {
        Pip.Reached=true;
        Pip.Watch=true;
        Pip.ArrivalYaw=Pip.Yaw;
        Tint(TEXT("Spool"),Pip.Point.X,Pip.Point.Y,.432f);
        Pip.Applause=0.f;
    }
    Unfurl(Crescendo);
    WakeWings(Crescendo);
    TouchDown(Crescendo);
    UE_LOG(LogTemp,Display,TEXT("Bloom | Landing %d at %.3f, %.3f (trail %.3f)"),Pip.Landings,Pip.Point.X,Pip.Point.Y,Pip.S);
}

void ABloomStage::Animate(float DT)
{
    if(HoldHop)Pip.Hop=.40f;
    const float Hop=Pip.Hop;
    const float Leap=Hop<0?0.f:Arc(0.f,.073f,Hop)*(1.f-Arc(.818f,1.f,Hop));
    const float U=FMath::Clamp((Hop-.125f)/(FallTime-.125f),0.f,1.f);
    const float Air=4.f*U*(1.f-U);
    Pip.Flight=.29625f*Air;
    const float Watch=Pip.Watch?Pip.Applause-1.03f:-1.f;
    const float Joy=Arc(0.f,.235f,Watch)*(1.f-Arc(5.12f,5.5f,Watch));
    if(Watch>0.f)Pip.Yaw=FMath::UnwindDegrees(Pip.ArrivalYaw+
        FMath::FindDeltaAngleDegrees(Pip.ArrivalYaw,-149.f)*Arc(.249f,1.84f,Watch));
    if(Pip.Watch && Pip.Return>0.f){
        Pip.Yaw=FMath::UnwindDegrees(Pip.Yaw+FMath::FindDeltaAngleDegrees(Pip.Yaw,5.1f)*Arc(.074f,.824f,Pip.Return));
    }
    const FVector Base(Pip.Point.Y*100.,Pip.Point.X*100.,Pip.Level*100.);
    const FQuat Turn=FRotator(0.,Pip.Yaw,0.).Quaternion();
    Doll->SetRelativeLocationAndRotation(Base,Ride.T>=0.f?Ride.Attitude.Quaternion():Turn);
    for(int32 J=0;J<Book.Names.Num();++J){
        const FString& Name=Book.Names[J];
        USceneComponent* Joint=Parts.FindRef(Name);
        FTransform Pose;
        FTransform Step;
        Step.Blend(Book.Pose(J,1,Pip.WalkTime),Book.Pose(J,4,Pip.WalkTime),Pip.Rush);
        Pose.Blend(Book.Pose(J,0,Pip.IdleTime),Step,Pip.Weight);
        if(Joy>0.f){FTransform TurnPose;TurnPose.Blend(Pose,Book.Pose(J,3,Watch/5.5f),Joy);Pose=TurnPose;}
        if(Leap>0.f){FTransform Blended;Blended.Blend(Pose,Book.Pose(J,2,Hop),Leap);Pose=Blended;}
        if(Name.StartsWith(TEXT("Button"))){
            int32 Petal=FCString::Atoi(*Name.Mid(6));
            float Delay=.037f*Petal;
            float Age=float(Elapsed)-Pip.FirstBloom-.067f-Delay;
            float Fresh=float(Elapsed)-Pip.LastBloom-.047f-Delay;
            float Size=Cover?Arc(6.977f,7.171f,ThreadTime-Delay):Arc(0.f,.32f,Age);
            float Lift=FMath::Sin(PI*Arc(0.f,.62f,Fresh));
            float Scale=(Cover||Pip.Landings>0)?Size*(1.f+.229f*Lift)*(1.f-.14f*Air):0.f;
            Pose.SetScale3D(FVector(FMath::Max(.001f,Scale)));
        }
        if(Name.StartsWith(TEXT("Boot"))){
            FVector Local=Pose.GetLocation();
            FVector Ground=(Base+Turn.RotateVector(Local))*.01;
            float Confidence=(1.f-Arc(0.f,.24f,Air))*(Ride.T<0.f?1.f:(1.f-Arc(.391f,1.846f,Ride.T))+Arc(33.77f,34.13f,Ride.T));
            FVector D=Turn.GetForwardVector()*.064;
            FVector R=Turn.GetRightVector()*.045;
            auto Z=[this](FVector V){return Map.Elevation(V.Y,V.X)+(Night?SwayAt(V.X):0.f);};
            float Pitch=FMath::RadiansToDegrees(FMath::Atan2(Z(Ground+D)-Z(Ground-D),.128f));
            float Roll=FMath::RadiansToDegrees(FMath::Atan2(Z(Ground-R)-Z(Ground+R),.090f));
            const float GroundLift=FMath::Clamp(Map.Feet(FVector2D(Ground.Y,Ground.X))+(Night?SwayAt(Ground.X):0.f)-Pip.Level,-.094f,.094f);
            Local.Z+=GroundLift*100.f*Confidence;
            Local.Z-=.52f*Confidence;
            Pose.SetLocation(Local);
            FVector Heel=(Base+Turn.RotateVector(Local+FVector(.95,0.,-.92)))*.01;
            Tint(Name.EndsWith(TEXT("L")) ? TEXT("LeftSole") : TEXT("RightSole"),Heel.Y,Heel.X,Heel.Z);
            FRotator Slope(FMath::Clamp(Pitch,-29.f,29.f)*Confidence,0,FMath::Clamp(Roll,-25.f,25.f)*Confidence);
            Pose.SetRotation(Slope.Quaternion()*Pose.GetRotation());
        }
        Joint->SetRelativeTransform(Pose);
    }
    if(Ride.T>=0.f)ReachForWind(DT);
    // A single pivot keeps the eyes, head and three locks together as
    // she follows a splash, then later greets the returning butterfly.
    auto Glance=[this](const FRotator& Angle,float Blink){
        const USceneComponent* Head=Parts.FindRef(TEXT("Head"));
        if(!Head)return;
        const FVector Pivot=Head->GetRelativeLocation();
        const FQuat Tilt=Angle.Quaternion();
        for(const TCHAR* Key:{TEXT("Head"),TEXT("Eyes"),TEXT("Locks"),TEXT("LocksL"),TEXT("LocksR")}){
            if(USceneComponent* Piece=Parts.FindRef(Key)){
                FTransform Pose=Piece->GetRelativeTransform();
                Pose.SetLocation(Pivot+Tilt.RotateVector(Pose.GetLocation()-Pivot));
                Pose.SetRotation(Tilt*Pose.GetRotation());
                if(Blink>0.f && FCString::Strcmp(Key,TEXT("Eyes"))==0)
                    Pose.SetScale3D(Pose.GetScale3D()*FVector(1.,1.,1.-.87*Blink));
                Piece->SetRelativeTransform(Pose);
            }
        }
    };
    if(!Night && BrookStart>=0.f){
        const float Age=float(Elapsed)-BrookStart;
        const float Look=Arc(.073f,.568f,Age)*(1.f-Arc(1.45f,2.064f,Age));
        const float Dip=Arc(.816f,1.39f,Age)*(1.f-Arc(1.46f,1.899f,Age));
        const FVector ToFish=FVector(8.392,.017,-.163)-Base*.01;
        const float Bearing=FMath::FindDeltaAngleDegrees(Pip.Yaw,float(ToFish.Rotation().Yaw));
        const float TurnTo=FMath::Clamp(Bearing,-52.f,52.f)*(1.f-Arc(109.f,164.f,FMath::Abs(Bearing)));
        Glance(FRotator((-3.47-9.67*Dip)*Look,Look*TurnTo,Look*(-7.82+10.66*Dip)),0.f);
    }
    if (Pip.Perch>=0.f){
        const float Age=float(Elapsed)-Pip.Perch;
        const float Interest=Arc(.23f,1.69f,Age)*(1.f-Arc(4.82f,6.41f,Age))*(1.f-Pip.Weight)*(1.f-Leap);
        const float Nod=Arc(1.956f,2.268f,Age)*(1.f-Arc(2.36f,2.972f,Age));
        const float Blink=Arc(2.13f,2.2f,Age)*(1.f-Arc(2.247f,2.367f,Age));
        if(Interest>0.f)Glance(FRotator((9.-11.*Nod)*Interest,18.*Interest,(-6.+9.*Nod)*Interest),Blink*Interest);
        if(!Pip.Answered && Age>=2.227f){
            Pip.Answered=true;
            if(Photo.IsEmpty())Note(TEXT("Bell7"),.171f);
        }
    }
    if(Night||Looking)Nocturne(DT);
    if(!Night){Flutter();Ripple();}
    Contrails(DT);
    Tint(TEXT("Walker"),Pip.Point.X,Pip.Point.Y,Pip.Level+Pip.Flight);
    float Faster=Arc(0.f,3.7f,Pip.Applause);
    Pip.SailAngle=FMath::Fmod(Pip.SailAngle-DT*(9.31f+27.81f*Faster),360.f);
    if(USceneComponent* Sails=Parts.FindRef(TEXT("Sails")))Sails->SetRelativeRotation(FRotator(0.,0.,Pip.SailAngle));
    // A small updraft lifts the two suspended clouds free of the horizon.
    const float Updraft=Arc(1.93f,9.16f,Pip.Applause)*(1.f-Arc(.0f,1.f,Pip.Return));
    if(USceneComponent* Wisp=Parts.FindRef(TEXT("Carded cotton"))) Wisp->SetRelativeLocation(Homes.FindRef(TEXT("Carded cotton"))+FVector(0.,78.*FMath::Sin(Elapsed*.118),7.3*FMath::Sin(Elapsed*.41)+51.*Updraft));
    if(USceneComponent* Wisp=Parts.FindRef(TEXT("Little puff"))) Wisp->SetRelativeLocation(Homes.FindRef(TEXT("Little puff"))+FVector(0.,43.*FMath::Sin(Elapsed*.169),5.2*FMath::Sin(Elapsed*.35)+114.*Updraft));
}
void ABloomStage::Direct(float Dt)
{
    Pip.CameraS=Approach(Pip.CameraS,Pip.S,5.63f+.63f*Pip.Drift,Dt);
    Pip.CameraQ=Approach(Pip.CameraQ,Pip.Q,4.65f,Dt);
    Pip.LensLevel=Approach(Pip.LensLevel,Pip.Level,4.88f+.63f*Pip.Drift,Dt);
    FBloomLens Frame=ComposeShot(Map,Pip,Night);
    if(Pip.Perch>=0.f){
        // A restrained push toward the traveler without taking over movement.
        const float Age=float(Elapsed)-Pip.Perch;
        const float Echo=Arc(0.f,3.08f,Age)*(1.f-Arc(6.31f,9.84f,Age));
        const FVector Stem(Pip.Point.Y*100.,Pip.Point.X*100.,Pip.Level*100.+14.);
        const double Push=.224*Echo;
        Frame.Eye=FMath::Lerp(Frame.Eye,Stem,Push);
        Frame.Focus*=1.-Push;
    }
    PanForPlay(Frame);
    ThresholdLens(Frame);
    if(Night)SoarLens(Frame);
    if(PrologueActive)PictureBook(Frame);
    FloatLens(Frame,Dt);
    CullThroughHoop(Frame);
    Lens(Frame.Eye,Frame.Look,Frame.Fov,Frame.Focus,Frame.Fstop);
}
