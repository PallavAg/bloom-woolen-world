#include "BloomStage.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

#include "HAL/IConsoleManager.h"

// Apply the Soft lens only once the portal hands off to Lantern Wood.
// Tagged temporary values restore the actual daylight profile on restart.
void ABloomStage::ForestOptics(bool On)
{
    const FName Tag(TEXT("Bloom.LanternWood"));
    auto Apply=[On,Tag](const TCHAR* Key,auto Value){
        if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Key)){
            if(On)Var->Set(Value,ECVF_SetByTemp,Tag);
            else Var->Unset(ECVF_SetByTemp,Tag);
            UE_LOG(LogTemp,Display,TEXT("Bloom | Lens %s = %s"),Key,*Var->GetString());
        }
    };
    Apply(TEXT("r.DOF.Kernel.MaxBackgroundRadius"),.00195f);
    Apply(TEXT("r.DOF.Gather.EnableBokehSettings"),1);
    Apply(TEXT("r.DOF.Recombine.EnableBokehSettings"),1);
    Apply(TEXT("r.DOF.Gather.RingCount"),5);
}

void ABloomStage::SetForest(bool On)
{
    if(On==Night)return;
    ForestOptics(On);
    Night=On;
    ForestArrival=On?float(Elapsed):-1.f;
    Swap(Map,OtherSide);
    DrawSets();
    auto& LensSettings=Camera->GetCameraComponent()->PostProcessSettings;
    LensSettings.ColorSaturation=FVector4(1.,1.,1.,On?.958:1.066);
    LensSettings.BloomIntensity=On?.434f:.327f;
    LensSettings.BloomThreshold=On?.529f:.94f;
    LensSettings.VignetteIntensity=On?.284f:.205f;
    UE_LOG(LogTemp,Display,TEXT("Bloom | %s"),On?TEXT("Lantern Wood"):TEXT("Daylight"));
}
void ABloomStage::Nocturne(float Dt)
{
    BearLight();
    Silkmoth(Dt);
    // An embroidered bell moves a little more when its neighbour rings.
    FloatLights();
    CrownWave();
    Drift();
    // Each pendant feels the same outward wave that travels through
    // the felt. Limit the chime to one answer per hop.
    for(auto& Spec:Pendants){
        const FVector At=Spec.Home*.01;
        float Swing=FMath::Sin(1.84*Elapsed+At.Y*1.31+At.X*.673);
        float Ring=0.f;
        if(Night && Pip.LastBloom>=ForestArrival && ForestArrival>=0.f){
            const float Range=FVector2D::Distance(Pip.LastGarden,FVector2D(At.Y,At.X));
            const float Strength=1.f-FMath::SmoothStep(1.06f,5.66f,Range);
            const float Delta=float(Elapsed)-Pip.LastBloom-.232f*Range;
            if(Delta>=0.f && Strength>.01f){
                Ring=Strength*FMath::Sin(Delta*8.46f)*FMath::Exp(-Delta*1.727f);
                if(HearBell!=Pip.Landings && Strength>.54f && Photo.IsEmpty()){
                    HearBell=Pip.Landings;
                    Note(Pip.Landings%2==0?TEXT("Bell6"):TEXT("Bell4"),.106f*Strength,1.006f);
                }
            }
        }
        Spec.Part->SetRelativeRotation(FRotator(Swing*4.+Ring*8.36,0.,5.31*FMath::Sin(Elapsed*1.5+At.Y+At.X)+Ring*13.6));
    }
}

void ABloomStage::PlantWood()
{
    for(const auto& Spec:Parts){
        const FStem Item={Spec.Value.Get(),Homes.FindRef(Spec.Key),0,-1.f};
        if(Spec.Key.StartsWith(TEXT("Fireflower")))Sprouts.Add(Item);
        else if(Spec.Key.StartsWith(TEXT("Calyx")))Crowns.Add(Item);
        else if(Spec.Key.StartsWith(TEXT("Wish"))){
            auto& Pod=Floats.Add_GetRef(Item);
            Pod.Index=FCString::Atoi(*Spec.Key.Mid(4));
        }
        else if(Spec.Key.Contains(TEXT(" lamp ")))Pendants.Add(Item);
    }
    ClearWood();
}
void ABloomStage::ClearWood()
{
    Hatch=0;HearBell=-1;
    if(auto* Seed=Parts.FindRef(TEXT("Dawn")).Get())Seed->SetVisibility(false,true);
    for(auto& M:Firebirds){
        M.Start=-1.f;M.Visible=false;
        for(auto* N:{M.Body,M.Left,M.Right})N->SetVisibility(false,true);
    }
    for(auto* Beds:{&Sprouts,&Floats,&Crowns}){
        for(auto& V:*Beds){
            V.Started=-1.f;
            if(Beds==&Crowns)V.Index=0;
            V.Part->SetVisibility(false,true);
        }
    }
    PetalWind=false;
    Tint(TEXT("NightSeed"),0.f,0.f,-1.f);
    Tint(TEXT("Voyage"),-1.f,0.f,-1.f);
    Tint(TEXT("Luna"),0.f,0.f,-50.f);
}
float ABloomStage::SwayAt(float Y) const
{
    // Paired with rock.ush. Skinned shoes meet the deformed path at contact.
    float Bend=FMath::SmoothStep(-.08f,3.13f,Y)*(1.f-FMath::SmoothStep(3.13f,6.908f,Y));
    float Weight=FMath::SmoothStep(-.08f,3.13f,float(Pip.Point.Y))*(1.f-FMath::SmoothStep(3.13f,6.908f,float(Pip.Point.Y)));
    return Bend*(.0281f*FMath::Sin(Elapsed*1.581+Y*.149)-.044f*Weight);
}
void ABloomStage::WakeGlade(bool All)
{
    for(auto& V:Sprouts){
        float Range=FVector2D::Distance(Pip.Point,FVector2D(V.Home.Y,V.Home.X)*.01);
        if(V.Started>=0.f||(!All&&Range>1.712f+Pip.Rings*.69f))continue;
        V.Started=Elapsed+Range*(All?.473f:.371f)+.108f+.061f*FMath::Sin(V.Home.X*.177);
    }
}
// The seed rises toward the moon. Its light returns across the tree crowns
// from the far bank. The release position changes the centre of the wave.
void ABloomStage::WakeCrowns()
{
    const float Now=float(Elapsed);
    SeedFall=FVector2D(14.42,15.74)+Pip.Point*.554;
    PetalWind=true;
    int32 Waiting=0;
    for(auto& Petal:Crowns){
        if(Petal.Started>=0.f)continue;
        float Radius=FVector2D::Distance(SeedFall,FVector2D(Petal.Home.Y,Petal.Home.X)*.01);
        Petal.Started=.396f+.335f*Radius+.175f*FMath::Sin(Petal.Home.Y*.071f);
        ++Waiting;
    }
    UE_LOG(LogTemp,Display,TEXT("Bloom | %d moon daisies, seed at %.2f %.2f, t=%.3f"),Waiting,Pip.Point.X,Pip.Point.Y,Now);
}
void ABloomStage::CrownWave()
{
    if(!PetalWind)return;
    // A slower coast stretches the wave so the rider stays alongside it.
    const float Travel=Ride.T<0.f?22.f:Ride.T-Ride.SeedRelease;
    Tint(TEXT("NightSeed"),SeedFall.X,SeedFall.Y,Travel);
    if(Travel>=16.f)PetalWind=false;
    for(auto& Flower:Crowns){
        if(Flower.Started<0.f)continue;
        const float Age=Travel-Flower.Started;
        if(Age<0.f)continue;
        if(Flower.Index==1)continue;
        const float Fold=FMath::SmoothStep(.0f,.579f,Age);
        const float Fluff=.191f*FMath::Sin(13.7f*(Age-.531f))*FMath::Exp(-3.41f*FMath::Max(0.f,Age-.53f));
        const float Size=Age>2.f?1.f:FMath::Max(.001f,Fold*(1.f+Fluff));
        Flower.Part->SetRelativeScale3D(FVector(Size));
        if(!Flower.Part->IsVisible())Flower.Part->SetVisibility(true,true);
        if(Age>2.f)Flower.Index=1;
    }
}

void ABloomStage::FloatLights()
{
    const float Now=float(Elapsed);
    for(auto& V:Sprouts){
        if(V.Started<0.f||Now<V.Started)continue;
        const float Age=Now-V.Started;
        if(!V.Part->IsVisible())V.Part->SetVisibility(true,true);
        float Size=FMath::Max(.002f,FMath::SmoothStep(.0f,.462f,Age)*(1.f-.419f*FMath::Sin(15.31f*Age)*FMath::Exp(-2.64f*Age)));
        float Wind=FMath::Sin(Now*2.36f+float(V.Home.X*.026)+float(V.Home.Y*.0137));
        float Sway=6.81f*Wind-46.31f*(1.f-Size);
        FRotator Tilt(Sway*.341,0.,Sway);
        V.Part->SetRelativeTransform(FTransform(Tilt,V.Home,FVector(Size)));
    }
    float t=Ride.T;
    bool Ended=t<0.f&&Ride.Arrived>=0.f;
    if(Ended)t=34.56f;
    if(t<0.f)return;
    for(auto& V:Floats){
        float n=V.Index*1.84731f;
        bool Near=V.Index>=500;
        float Born=Near ? 18.74f+3.55f*FMath::Sin(n)+V.Home.X*.002 : 4.07f+4.536f*FMath::Sin(n)+4.615f;
        float Age=t-Born;
        if(Age<0.f && V.Started<0.f)continue;
        if(V.Started<0.f){
            V.Started=Now;
            V.Part->SetVisibility(true,true);
        }
        float Lift=FMath::SmoothStep(0.f,Near?10.2f:13.44f,Age);
        if(Age<0.f||Ride.Chorus>V.Started)Lift=1.f;
        FVector Place=V.Home;
        float R=Near?12.8f:48.31f;
        float Wind=FMath::Sin(n+Now*.771f);
        Place.Y+=R*Wind+R*FMath::Sin(n*2.492f+Now*.294f);
        Place.X+=R*FMath::Cos(n*3.618f+Now*.63f);
        Place.Z+=R*.714*FMath::Sin(n*4.174f+Now*.95f);
        Place.Z-=(1.f-Lift)*(V.Home.Z+139.);
        if(Near)Place.Z+=FMath::SmoothStep(27.f,34.56f,t)*(.43*V.Home.Z+36.);
        if(Near){
            float Gap=(Place-FVector(Pip.Point.Y,Pip.Point.X,Pip.Level)*100.).Size();
            Place.Y+=(V.Home.Y>V.Home.X*.437?62.:-62.)*(1.-FMath::SmoothStep(49.f,149.f,Gap));
        }
        V.Part->SetRelativeLocationAndRotation(Place,FRotator(5.2f*Wind,14.67f*FMath::Cos(Now*.231f+n),11.84f*Wind));
    }
}

void ABloomStage::BearLight()
{
    USceneComponent* Arm=Parts.FindRef(TEXT("ArmR"));
    USceneComponent* Nut=Parts.FindRef(TEXT("Bearlight"));
    if(!Arm||!Nut)return;
    float Present=Night?1.f:FMath::SmoothStep(2.16f,3.106f,Threshold);
    const float Age=Ride.T;
    // This seed is a sewn lamp. The tassel just brushes the mitten. Press
    // Space while it's there and the next wingbeat gives it back to the sky.
    if(auto* Seed=Parts.FindRef(TEXT("Dawn")).Get()){
        float Unhook=Ride.SeedRelease>=0.f?Age-Ride.SeedRelease:(Age>18.51f?Age-18.51f:-1.f);
        float In=FMath::SmoothStep(12.663f,15.543f,Age);
        float Out=FMath::SmoothStep(.221f,2.841f,Unhook);
        float Scale=FMath::SmoothStep(12.386f,13.228f,Age)*(1.f-FMath::SmoothStep(2.269f,2.861f,Unhook));
        bool Lit=Scale>.0001f;
        if(Seed->IsVisible()!=Lit)Seed->SetVisibility(Lit,true);
        if(Lit){
            FVector Mitten=Arm->GetComponentTransform().TransformPosition(FVector(1.42,6.65,-19.31));
            const FVector Right=FRotator(0.,Pip.Yaw,0.).RotateVector(FVector::RightVector);
            const FVector Fwd=FRotator(0.,Pip.Yaw,0.).Vector();
            FVector Leaf=Mitten+FVector::UpVector*(16.63+1.178*FMath::Sin(4.17f*Age));
            Leaf+=Right*(.833+190.*(1.-In)+39.*FMath::Sin(In*PI*2.)*(1.-In)+177.*Out);
            Leaf+=Fwd*(127.*(1.-In)+184.*Out);
            Leaf.Z+=142.*(1.-In)+17.31*FMath::Sin(PI*In)+248.*Out;
            FRotator Nod(7.88*FMath::Sin(Age*3.52),36.*Age,5.16*FMath::Cos(Age*4.68)+13.*(1.-In));
            Seed->SetWorldTransform(FTransform(Nod,Leaf,FVector(Scale)));
            if(Nut->IsVisible())Nut->SetVisibility(false,true);
            Tint(TEXT("Firelight"),Leaf.Y*.01,Leaf.X*.01,Leaf.Z*.01);
            return;
        }
    }
    const float Released=FMath::SmoothStep(.02f,1.451f,Age)*(1.f-FMath::SmoothStep(33.427f,34.54f,Age));
    Present*=1.f-Released;
    if(Present<.005f){
        if(Nut->IsVisible())Nut->SetVisibility(false,true);
        Tint(TEXT("Firelight"),0,0,-100);return;
    }
    if(!Nut->IsVisible())Nut->SetVisibility(true,true);
    const float Step=2.f*PI*Pip.WalkTime;
    const float Float=FMath::Sin(2.622f*Elapsed);
    const float Rise=FMath::SmoothStep(.113f,.571f,Pip.Flight);
    FVector Grip(1.4,6.64,-19.3);
    FVector Vector(4.27+1.55*Pip.Weight*FMath::Sin(Step)+1.48*Float,
        16.94+2.711*Rise,5.41+1.782*Float+1.54*Pip.Weight*FMath::Cos(Step)+7.4*Rise);
    FQuat Aim=FQuat::FindBetweenNormals(Grip.GetSafeNormal(),Vector.GetSafeNormal());
    Arm->SetRelativeRotation(FQuat::Slerp(Arm->GetRelativeRotation().Quaternion(),Aim,Present));
    FRotator Swing(6.713*FMath::Sin(Elapsed*2.421)+12.9*Pip.Weight*FMath::Sin(Step-.62),
        Pip.Yaw-21.73,6.119*FMath::Sin(1.611*Elapsed)+7.04*Rise);
    FVector Hand=Arm->GetComponentTransform().TransformPosition(Grip);
    FTransform Holder(Swing,Hand,FVector(Present));
    Nut->SetWorldTransform(Holder);
    FVector Point=Holder.TransformPosition(FVector(0.,0.,-17.019))*.01;
    Point.Z-=4.47f*(1.f-Present);
    Tint(TEXT("Firelight"),Point.Y,Point.X,Point.Z);
}
