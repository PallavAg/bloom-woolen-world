#include "BloomStage.h"
#include "Algo/BinarySearch.h"
#include "Components/SceneComponent.h"

// The first page is in the level. No movie, screen-space plate or level cut.
// The ball moves from the lettering into the landscape in one continuous shot.
namespace {
    // Mesh alpha stores time along the needlework, in 5.8 units.
    // Roll more slowly at the bridge without changing the walking speed.
    constexpr float OpeningLength=7.42f;
    // Gather the cursive at 2.25x, then ease back to one beat per second
    // for the rolling yarn. Keep the needle, the lens and the puppet in sync.
    float ScoreTime(float seconds)
    {
        if(seconds<.8f)return seconds*2.25f;
        const float left=FMath::Max(0.f,(1.44f-seconds)/.64f);
        return seconds+1.4f-.4f*left*left;
    }
    float Needle(float seconds)
    {
        struct FBeat{float T,Cloth,Rate;};
        constexpr FBeat Beats[]={
            {0.f,0.f,0.f},{.887f,.159f,.36f},{1.966f,.943f,.882f},
            {3.463f,1.968f,.651f},{4.138f,2.467f,.82f},
            {5.067f,3.107f,.471f},{5.596f,3.407f,.683f},
            {6.939f,4.391f,.77f},{7.655f,5.017f,1.f},{8.4f,5.8f,1.f}
        };
        for(int j=1;j<int(UE_ARRAY_COUNT(Beats));++j){
            const auto& A=Beats[j-1];const auto& B=Beats[j];
            if(seconds>B.T)continue;
            const float d=B.T-A.T;
            return FMath::CubicInterp(A.Cloth,A.Rate*d,B.Cloth,B.Rate*d,(seconds-A.T)/d);
        }
        return 5.8f;
    }
    float In(float a,float b,float t){return FMath::SmoothStep(a,b,t);}
    // Arc length is in metres. The ball's visual radius is in centimetres.
    constexpr float FirstTap=3.411f,SecondTap=3.913f,LastTap=4.226f;
    constexpr float ArchTap=5.075f,FarTap=5.942f;
    constexpr float Lead=.032f;
    double RollRadius(float t)
    {
        return 34.12+8.41*In(2.31f,3.174f,t)+4.24*In(3.429f,4.18f,t);
    }
    double HopArc(float a,float b,float t)
    {
        const double u=FMath::Clamp(double(t-a)/(b-a),0.,1.);
        return 4.*u*(1.-u);
    }
    // A stationary ball accelerates into the first stitch over the last
    // part of its descent. Then the centre follows just behind the hem.
    FTrailKnot Follow(const FBloomMap& map,float t,const TArray<FQuat>& turns,FQuat* spin=nullptr)
    {
        const float delta=t-Lead-1.91f;
        const float stamp=1.91f+FMath::Max(delta,0.f)+FMath::Square(FMath::Max(0.f,.088f-FMath::Abs(delta)))/.352f;
        const auto& path=map.Trail;
        int32 lo=0,hi=path.Num()-1;
        auto when=[](const FTrailKnot& k){return TrailStamp(k.X,k.Y);};
        while(hi-lo>1){
            const int32 mid=(lo+hi)/2;
            if(when(path[mid])<stamp)lo=mid;
            else hi=mid;
        }
        const auto& a=path[lo];
        const auto& b=path[hi];
        const float u=FMath::Clamp((stamp-when(a))/FMath::Max(.0001f,when(b)-when(a)),0.f,1.f);
        if(spin)*spin=FQuat::Slerp(turns[lo],turns[hi],double(u));
        return map.Station(FMath::Lerp(a.S,b.S,u));
    }
    void WindTurns(const FBloomMap& map,TArray<FQuat>& turns)
    {
        // Multiply each new turn in world space. A moving point on the
        // bottom of the ball cancels the forward travel at contact.
        const auto& path=map.Trail;
        turns.SetNum(path.Num());
        turns[0]=FQuat::Identity;
        for(int32 n=1;n<path.Num();++n){
            const auto& a=path[n-1];
            const auto& b=path[n];
            const FVector step(b.Y-a.Y,b.X-a.X,b.Z-a.Z);
            const FVector axis=FVector::CrossProduct(FVector::UpVector,step).GetSafeNormal();
            const float t=.5f*(TrailStamp(a.X,a.Y)+TrailStamp(b.X,b.Y))+Lead;
            const double radians=step.Size()*100./RollRadius(t);
            turns[n]=(FQuat(axis,radians)*turns[n-1]).GetNormalized();
        }
        FQuat start;
        Follow(map,0.f,turns,&start);
        const FQuat inverse=start.Inverse();
        for(auto& q:turns)q=(q*inverse).GetNormalized();
    }
    FVector Beyond(const FVector& from,const FVector& via,const FVector& to,double u)
    {
        return FMath::Lerp(FMath::Lerp(from,via,u),FMath::Lerp(via,to,u),u);
    }
}
void ABloomStage::PageOne()
{
    PrologueActive=true;
    if(RollFrames.IsEmpty())WindTurns(Map,RollFrames);
    Weave=ThreadTime=-1.f;
    Cover->SetVisibility(true,true);
    Doll->SetVisibility(false,true);
    Tint(TEXT("Weaving"),0.f,1.f,0.f);
    if(auto* Fan=Parts.FindRef(TEXT("Sails")).Get())Fan->SetRelativeScale3D(FVector(.0001));
}

void ABloomStage::Unspool(float Dt,bool Begin)
{
    if(Weave<0.f){
        if(!Begin)return;
        Weave=ThreadTime=0.f;
        Note(TEXT("Spindle"),.55f);
        UE_LOG(LogTemp,Display,TEXT("Bloom | First thread at %.3fs"),Elapsed);
    }
    const float PreviousStitch=Weave;
    const float before=ThreadTime;
    ThreadTime=FMath::Min(OpeningLength,ThreadTime+Dt);
    const float score=ScoreTime(ThreadTime);
    Weave=Needle(score);
    Tint(TEXT("Weaving"),Weave,ThreadTime<OpeningLength?1.f:0.f,score);
    // One impulse per contact, even on a slow frame. Reuse the landing
    // ripples and the river's wake so the wool responds just as it does
    // to Pip. The fish remain asleep until the player reaches the bridge.
    constexpr float beats[]={FirstTap,SecondTap,ArchTap,FarTap};
    for(int j=0;j<4;j++){
        const float threshold=Needle(beats[j]);
        if(PreviousStitch>=threshold || Weave<threshold)continue;
        const FTrailKnot hit=Follow(Map,threshold,RollFrames);
        const int32 slot=j%3;
        const float at=float(Elapsed)-(score-beats[j]);
        MoteHeight[slot]=hit.Z;
        Tint(TEXT("Heights"),MoteHeight.X,MoteHeight.Y,MoteHeight.Z);
        Tint(FName(*FString::Printf(TEXT("Pulse%d"),slot)),hit.X,hit.Y,at);
        if(j==2){
            Tint(TEXT("Wake0"),hit.X+.653f,hit.Y-.392f,at+.038f);
            Tint(TEXT("Wake1"),hit.X-.653f,hit.Y+.392f,at+.084f);
        }
    }
    // Wait off the left edge for the roof. Follow the inside of the bend
    // as the red sails unfold, easing the last two footfalls into a stop.
    // Integrate a smoothstep slowdown so the walk stays tied to distance.
    constexpr float StartWalk=6.135f,StopWalk=7.388f,Brake=.325f,ApproachLength=2.061f;
    const float walk=FMath::Clamp(ThreadTime-StartWalk,0.f,StopWalk-StartWalk);
    const float brake=FMath::Clamp((walk-(StopWalk-StartWalk-Brake))/Brake,0.f,1.f);
    const float stride=walk-Brake*brake*brake*brake*(1.f-.5f*brake);
    const float enter=FMath::Clamp(stride/(StopWalk-StartWalk-.5f*Brake),0.f,1.f);
    const auto Path=[&](float u){
        return Map.Spot(-ApproachLength*(1.f-u),-.602f*(1.f-In(.036f,.941f,u)));
    };
    const FVector2D Last=Pip.Point;
    Pip.Point=Path(enter);
    Pip.Level=Map.Feet(Pip.Point);
    Pip.Weight=In(0.f,.087f,walk)*(1.f-In(.36f,1.f,brake));
    Pip.IdleTime=FMath::Frac(Pip.IdleTime+Dt*.20f);
    const float OldPhase=Pip.WalkTime;
    Pip.Rush=In(0.f,.069f,walk)*(1.f-In(.078f,.726f,brake));
    if(walk<=0.f)Pip.WalkTime=.122f;
    else {
        const float step=FMath::Lerp(.49f,.818f,Pip.Rush);
        Pip.WalkTime=FMath::Frac(Pip.WalkTime+float((Pip.Point-Last).Size())/step);
        Fleece(OldPhase);
    }
    const FVector2D Facing=Path(enter+.012f)-Path(enter-.012f);
    Pip.Yaw=FMath::Lerp(FMath::RadiansToDegrees(FMath::Atan2(Facing.X,Facing.Y)),2.65f,In(.784f,1.f,enter));
    if(!Doll->IsVisible() && walk>0.f)Doll->SetVisibility(true,true);
    // Her first flower is a gift from the page. Only waken a sparse
    // border, so a player who immediately hops can still fill the ring.
    if(before<7.127f && ThreadTime>=7.127f){
        for(int i=0;i<Seeds.Num();++i){
            FSeed& A=Seeds[i];
            float edge=FMath::Abs(A.X-.112f*A.Y);
            if(A.Moving||A.Index!=INDEX_NONE||edge<.617f||edge>1.529f||A.Y<-.34f||A.Y>2.24f)continue;
            if((i*373)%137>28)continue;
            A.Opening=float(Elapsed)+.191f*FMath::Abs(A.Y)+.179f*(edge-.6f)+.041f*A.Phase;
            A.Moving=true;
            Opening.Add(i);
        }
        if(Guests.Num()==12){
            FVisitor& W=Guests[0];
            W.Start=FVector(.932,.41,Map.Elevation(.932f,.41f)+.139);
            W.End=FVector(.739,3.53,Map.Elevation(.739f,3.53f)+.141);
            W.Size=.947f;W.Rise=1.004f;W.Depart=Elapsed+.52f;W.Span=4.844f;
        }
        Note(TEXT("Bell7"),.113f,.75f);
        UE_LOG(LogTemp,Display,TEXT("Bloom | Daisy reaches the backpack, %d buds"),Opening.Num());
    }
    if(ThreadTime>=OpeningLength){
        PrologueActive=false;
        Cover->SetVisibility(false,true);
        if(auto* Fan=Parts.FindRef(TEXT("Sails")).Get())Fan->SetRelativeScale3D(FVector::OneVector);
        UE_LOG(LogTemp,Display,TEXT("Bloom | The page turns at %.3fs"),Elapsed);
    }
}

void ABloomStage::PictureBook(FBloomLens& Frame)
{
    const float t=FMath::Max(0.f,Weave);
    const float idle=float(Elapsed);
    const float time=ScoreTime(FMath::Max(0.f,ThreadTime));
    const float back=1.f-In(.437f,5.66f,t);
    Frame.Eye+=FVector(94.,-9.65,49.)*back;
    Frame.Look.Pitch-=2.5f*back;
    Frame.Look.Yaw+=1.31f*back;
    // Follow the ball with a single slow push. Relax the lens as Pip
    // enters the frame, with no movement tied to the individual hops.
    const float dip=In(1.982f,3.481f,time)*(1.f-In(3.519f,5.575f,time));
    const float close=In(2.148f,4.803f,time)*(1.f-In(4.993f,7.345f,time));
    Frame.Look.Pitch-=6.16f*dip;
    Frame.Look.Yaw-=3.31f*dip+1.34f*close;
    Frame.Fov+=2.213f*back-3.46f*close;
    Frame.Focus=FMath::Lerp(3.282f-.246f*In(.09f,.818f,time),Frame.Focus,In(2.39f,4.107f,time));
    Frame.Focus+=1.885f*In(3.12f,4.994f,time)*(1.f-In(5.68f,7.87f,time));
    Frame.Fstop=FMath::Lerp(1.112f+1.66f*In(1.47f,3.42f,time),Frame.Fstop,In(3.185f,4.715f,t));

    const float opening=1.f-In(.0f,2.54f,t);
    const float push=.0033f*FMath::Sin(idle*1.081f)*opening+.049f*In(.026f,2.194f,time);
    constexpr double Depth=338.;
    const double scale=Depth*2.*FMath::Tan(FMath::DegreesToRadians(Frame.Fov*.5))/6.91*(1.+push);
    const FQuat Page=Frame.Look.Quaternion()*FRotator(90.,0.,0.).Quaternion();
    const FVector R=Page.GetRightVector()*scale,U=Page.GetForwardVector()*scale;
    const FVector Center=Frame.Eye+Frame.Look.Vector()*Depth+U*(.117+.0097*FMath::Sin(idle*.894));
    const FTransform Bind(Page,Center,FVector(scale*.01));
    Cover->SetWorldTransform(Bind);
    auto Vector=[this](const TCHAR* name,FVector p){Tint(name,p.X,p.Y,p.Z);};
    Vector(TEXT("HoopR"),R);
    Vector(TEXT("HoopU"),U);
    Vector(TEXT("HoopO"),Center);
    auto Pin=[this](const TCHAR* name,double k,double spin=0.,FVector D=FVector::ZeroVector){
        if(auto* P=CoverParts.FindRef(name).Get()){
            P->SetRelativeScale3D(FVector(FMath::Max(.0001,k)));
            P->SetRelativeRotation(FRotator(0.,spin,0.));
            P->SetRelativeLocation(CoverHomes.FindRef(name)+D);
        }
    };
    for(int j=0;j<12;j++){
        const FString Key=FString::Printf(TEXT("Starlight %02d"),j);
        const float glow=FMath::Sin(.864*j+2.309*idle);
        Pin(*Key,(1.+.231*glow)*(1.-In(.33f+.087f*j,1.10f+.091f*j,t)),glow*7.7);
    }

    Pin(TEXT("Pinpricks"),1.-In(.728f,2.367f,t),0.,FVector(7.,2.,0.)*FMath::Sin(.451*Elapsed));
    // Push between the banks with increasing parallax on the closer flowers.
    for(int i=0;i<4;++i){
        const double d=In(1.046f-.048f*i,2.005f-.038f*i,t);
        Pin(*FString::Printf(TEXT("Bank %d"),i),1.+d*.317,0.,FVector(-167.,0.,81.)*d);
    }
    for(int side:{-1,1}){
        const double e=In(.413f,1.879f,t);
        Pin(side<0?TEXT("Hedgerow L"):TEXT("Hedgerow R"),1.+.384*e,side*2.7*e,FVector(-98.,197.*side,96.)*e);
    }
    const double depart=In(1.137f,3.477f,time);
    const double turn=In(1.596f,2.66f,time);
    const FVector hovering(139.*depart+11.*depart*FMath::Sin(depart*15.),288.*depart*turn-37.*depart,-188.*depart);
    const FVector perch=CoverHomes.FindRef(TEXT("Fritillary"));
    const double flap=16.6+12.4*FMath::Sin(idle*5.34)+depart*(22.+24.*FMath::Sin(idle*34.51));
    for(int i=-1;i<=1;++i){
        if(auto* P=CoverParts.FindRef(i?i<0?TEXT("Wing L"):TEXT("Wing R"):TEXT("Fritillary")).Get()){
            P->SetRelativeLocation(perch+hovering);
            P->SetRelativeRotation(FRotator(0.,-3.+55.*turn,-flap*i));
            P->SetRelativeScale3D(FVector(FMath::Max(.0001,1.-depart)));
        }
    }

    if(auto* Fan=Parts.FindRef(TEXT("Sails")).Get()){
        const double spin=In(4.924f,5.674f,t);
        const double size=In(4.925f,5.396f,t)+.054*FMath::Sin(PI*In(5.238f,5.637f,t));
        Fan->SetRelativeScale3D(FVector(FMath::Max(.0001,size)));
        Pip.SailAngle=float(126.*(1.-spin)+4.*spin)-9.31f*FMath::Max(0.f,t-5.674f)-9.31f*FMath::Max(0.f,time-8.4f);
        Fan->SetRelativeRotation(FRotator(0.,0.,Pip.SailAngle));
    }
    auto Puff=[&](const TCHAR* name,float first){
        if(auto* P=Parts.FindRef(name).Get()){
            const double k=In(first,first+1.08f,t);
            const double fill=k+.054*FMath::Sin(PI*In(first+.576f,first+1.328f,t));
            P->SetRelativeScale3D(FVector(FMath::Max(.0001,fill)));
        }
    };
    Puff(TEXT("Carded cotton"),1.74f);
    Puff(TEXT("Little puff"),2.58f);

    // The yarn that formed the letters now traces the precise timing field
    // baked into the path. This follows its curves even over the felt arch.
    auto Spot=[](const FTrailKnot& K){return FVector(K.Y,K.X,K.Z)*100.;};
    const double h=(t-4.36)/.26;
    const double angle=FMath::Max(0.,(t-4.36)*14.58);
    const double r=.893-.244*h+.079*FMath::Sin(PI*h/1.92)+.132*In(4.73f,4.812f,t);
    const double k=In(4.317f,4.411f,t)*(1.-In(4.878f,5.033f,t));
    const FVector pivot(1614.,623.5,83.5+100.*h);
    if(auto* Spindle=CoverParts.FindRef(TEXT("Spindle")).Get()){
        Spindle->SetWorldTransform(FTransform(FRotator(0.,180.+FMath::RadiansToDegrees(angle),0.),pivot,
            FVector(FMath::Max(.0001,r*k))));
    }
    if(auto* P=CoverParts.FindRef(TEXT("Bobbin")).Get()){
        // Roll along the cover, over the B, then down onto the path.
        const double take=In(.012f,2.155f,time);
        const double up=In(.033f,.68f,time);
        const double x=2.393-4.588*take;
        const double y=-.768+.656*up+.31*In(.997f,1.775f,time)+.081*FMath::Sin(PI*take*4.);
        const double z=.332+.345*up+.041*FMath::Sin(PI*take);
        const FVector book=Bind.TransformPosition(FVector(y,x,z)*100.);
        const double u=FMath::Clamp((time-2.039)/(FirstTap-2.039),0.,1.);
        const double roll=u*u*(3.-2.*u);
        FQuat spin;
        const FTrailKnot K=Follow(Map,t,RollFrames,&spin);
        const double radius1=scale*.462*(1.+.163*take);
        const double wind=In(4.256f,4.455f,t);
        const double radius=FMath::Lerp(radius1,RollRadius(t),roll)*(1.-.473*wind)*(1.-In(4.619f,4.947f,t));

        // Unequal rebounds die away in the soft felt. A second small
        // skip at the bridge sends a wave out on either side of its arch.
        const double lift=14.3*HopArc(FirstTap,SecondTap,time)+5.2*HopArc(SecondTap,LastTap,time)
            +9.4*HopArc(4.614f,ArchTap,time)+3.7*HopArc(ArchTap,5.351f,time)
            +6.1*HopArc(5.528f,FarTap,time)+2.4*HopArc(FarTap,6.212f,time);
        double squeeze=0.,pulse=0.,since=1.;
        auto Tap=[&](double at,double strength){
            const double age=time-at;
            squeeze+=strength*(.132*FMath::Exp(-FMath::Square(age/.047))-.036*FMath::Exp(-FMath::Square((age-.084)/.061)));
            if(age>=0. && age<.309){pulse=strength;since=age;}
        };
        Tap(FirstTap,1.);Tap(SecondTap,.62);Tap(LastTap,.22);Tap(ArchTap,.71);
        Tap(5.351,.24);Tap(FarTap,.45);Tap(6.212,.15);
        Vector(TEXT("Rebound"),FVector(squeeze,since,pulse));
        const FVector place=Spot(K)+FVector(0.,0.,radius*(.977-squeeze)+lift+1.38);
        const FVector control(-153.,38.,189.);
        FVector bound=Beyond(book,control,place,roll);
        // Land with a little downward speed, without affecting the lens.
        bound.Z=Beyond(book,control,place,.65*roll+.35*u*u).Z;
        const FVector wrist=pivot+FVector(-100.*r*FMath::Cos(angle),-100.*r*FMath::Sin(angle),3.);
        const FVector position=FMath::Lerp(bound,wrist,wind);
        P->SetWorldLocation(position);
        P->SetRelativeScale3D(FVector(FMath::Max(.0001,radius/(scale*.462))));

        // On the vertical title page the top turns left with the ball.
        // On touchdown the camera's orientation no longer drives the roll.
        const double sweep=-529.*take*(1.+.077*(1.-take))+FMath::Sin(idle*2.)*2.13*(1.-up);
        const FQuat facing=FQuat::Slerp(Page,FRotator(84.,1.,0.).Quaternion(),roll);
        const FQuat gather=facing*FRotator(0.,sweep,0.).Quaternion();
        const FQuat tumble(FVector(-.76,.65,0.).GetSafeNormal(),2.86*roll);
        const FQuat wrap(FVector::UpVector,angle*wind);
        const FQuat orientation=(wrap*spin*tumble*gather).GetNormalized();
        P->SetWorldRotation(orientation);
        Vector(TEXT("Cotton"),position);
        Vector(TEXT("Honey"),FVector(x,y,radius));
#if !UE_BUILD_SHIPPING
        static const bool Trace=FParse::Param(FCommandLine::Get(),TEXT("BloomTraceYarn"));
        if(Trace && radius>.001){
            const double values[]={time,t,position.X,position.Y,position.Z,radius,orientation.X,orientation.Y,orientation.Z,orientation.W,lift,squeeze};
            FString row;
            for(double value:values)row+=FString::Printf(TEXT(" %.8f"),value);
            UE_LOG(LogTemp,Display,TEXT("Bobbin |%s"),*row);
        }
#endif
    }
    // The daisy floats clear as the ball passes underneath it.
    if(auto* P=CoverParts.FindRef(TEXT("Morning daisy")).Get()){
        const double u=In(.39f,3.592f,time);
        const double v=In(4.485f,8.607f,time);
        const FVector origin=Bind.TransformPosition(CoverHomes.FindRef(TEXT("Morning daisy")));
        const FVector high(297.,-23.,165.);
        // Aim above the path while Pip is offstage, then catch the clasp.
        const FVector clasp=Doll->GetComponentLocation()+FVector(-22.,0.,55.);
        const FVector destination=FMath::Lerp(FVector(48.,-45.,117.),clasp,double(In(7.795f,8.59f,time)));
        FVector path=Beyond(origin,FVector(-104.,123.,217.),high,u);
        path=Beyond(path,FVector(180.,134.,139.),destination,v);
        // Keep the blossom clear of the top edge as the lens tips down.
        path.Z-=32.*In(2.388f,3.435f,time)*(1.-In(3.719f,5.753f,time));
        const double size=(1.+.112*FMath::Sin(PI*u))*(1.-.304*u)*(1.-In(7.324f,8.623f,time));
        P->SetWorldLocation(path);
        P->SetRelativeScale3D(FVector(FMath::Max(.0001,size)));
        P->SetRelativeRotation(FRotator(0.,u*192.+v*276.+4.*FMath::Sin(1.72*idle),19.7*FMath::Sin(u*4.+v*3.)));
    }
}
