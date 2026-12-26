#include "Walk.h"
#include "Algo/BinarySearch.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

void FBloomMap::Load(const TCHAR* Name)
{
    TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*(FPaths::ProjectContentDir()/TEXT("Loom")/Name)));
    if(!File) return;
    uint32 Magic,Rows;
    *File<<Magic<<Rows<<NX<<NY<<OX<<OY<<Step<<Start<<End<<NearArch<<FarArch;
    if(Magic!=0x31305742u || Rows>10000 || NX<2 || NY<2 || NX>5000 || NY>5000) return;
    Trail.SetNumUninitialized(Rows);Height.SetNumUninitialized(NX*NY);
    File->Serialize(Trail.GetData(),sizeof(FTrailKnot)*Rows);
    File->Serialize(Height.GetData(),sizeof(float)*NX*NY);
    if(File->IsError()) Trail.Reset();
}

FTrailKnot FBloomMap::Station(float S) const
{
    int32 I=FMath::Clamp(Algo::LowerBoundBy(Trail,S,&FTrailKnot::S),1,Trail.Num()-1);
    const FTrailKnot &A=Trail[I-1], &B=Trail[I];
    float R=FMath::Clamp((S-A.S)/(B.S-A.S),0.f,1.f);
    #define BLEND(name) FMath::Lerp(A.name,B.name,R)
    return {S,BLEND(X),BLEND(Y),BLEND(Z),BLEND(Width),BLEND(DX),BLEND(DY),BLEND(Left),BLEND(Right)};
    #undef BLEND
}
FVector2D FBloomMap::Spot(float S,float Q) const
{
    auto K=Station(S);
    return FVector2D(K.X+K.DY*Q,K.Y-K.DX*Q);
}
float FBloomMap::Elevation(float X,float Y) const
{
    float U=FMath::Clamp((X-OX)/Step,0.f,(float)NX-1.01f);
    float V=FMath::Clamp((Y-OY)/Step,0.f,(float)NY-1.01f);
    int32 A=FMath::FloorToInt(U),B=FMath::FloorToInt(V),I=B*NX+A;
    return FMath::BiLerp(Height[I],Height[I+1],Height[I+NX],Height[I+NX+1],U-A,V-B);
}
float FBloomMap::Feet(FVector2D Position) const
{
    float X=Position.X,Y=Position.Y;
    // A felt sole flattens small tufts. Larger changes in slope stay intact.
    return Elevation(X,Y)*.4f+.15f*(Elevation(X-.054f,Y)+Elevation(X+.054f,Y)+Elevation(X,Y-.052f)+Elevation(X,Y+.052f));
}
void FStepBook::Load()
{
    TUniquePtr<FArchive> Book(IFileManager::Get().CreateFileReader(*(FPaths::ProjectContentDir()/TEXT("Loom/Steps.bin"))));
    if(!Book) return;
    int32 Magic=0,Count=0,N=0;
    *Book<<Magic<<Count<<N;
    if(Magic!=0x31305442 || Count<1 || Count>64 || N!=5)return;
    for(int32 I=0;I<Count;++I){
        char Name[25]{};Book->Serialize(Name,24);Names.Add(ANSI_TO_TCHAR(Name));
    }
    for (auto& Clip:Clips){
        int32 Samples=0;
        *Book<<Samples;
        if(Samples<2||Samples>1024){Names.Reset();return;}
        Clip.Reserve(Samples*Count);
        for(int32 I=0;I<Count*Samples;++I){
            float V[10];Book->Serialize(V,sizeof(V));
            // X and Y swap. Rotation axes are pseudovectors and change sign.
            const FQuat Q(-V[4],-V[3],-V[5],V[6]);
            Clip.Emplace(Q.GetNormalized(),FVector(V[1],V[0],V[2])*100.,FVector(V[8],V[7],V[9]));
        }
    }
    if(Book->IsError())Names.Reset();
}
FTransform FStepBook::Pose(int32 Joint,int32 Clip,float Phase) const
{
    const auto& T=Clips[Clip];
    int32 N=Names.Num(),Last=T.Num()/N-1;
    float U=FMath::Clamp(Phase,0.f,1.f)*Last;
    int32 I=FMath::Clamp(FMath::FloorToInt(U),0,Last-1);
    FTransform P;
    P.Blend(T[I*N+Joint],T[(I+1)*N+Joint],U-I);
    return P;
}

namespace {
    struct FStageMark {float S, Distance, Yaw, Pitch, X, Y, Lens, Stop;};
    constexpr FStageMark Marks[]={
        {-1.05f,5.86f,  0,-5.2f,.327f,.832f,43,1.49f},
        {0,5.73f,1.3f,-4.33f,.319f,.853f,42,1.53f},
        {1.46f,5.55f,4.7f,-5.14f,.356f,.838f,43.61f,1.58f},
        {3.62f,5.09f,13.9f,-6.8f,.382f,.813f,44.48f,1.52f},
        {5.24f,5.06f,6.f,-14.8f,.454f,.753f,46.73f,1.478f},
        {6.48f,4.48f,-3.3f,-22.f,.596f,.766f,48.68f,1.69f},
        {7.83f,4.01f,-3.f,-29.16f,.632f,.713f,50.485f,1.885f},
        {9.20f,4.57f,-5.f,-23.1f,.479f,.707f,48.26f,1.681f},
        {10.49f,5.30f,4.5f,-12.9f,.376f,.783f,46.8f,1.77f},
        {12.42f,5.95f,8.f,1.59f,.394f,.865f,51.7f,1.61f},
        {13.91f,6.18f, 1.f,3.11f,.389f,.869f,52.8f,1.58f},
        {15.26f,6.12f, 0.f,4.38f,.335f,.878f,54.7f,1.55f},
        {16.82f,5.64f,-13.f,1.01f,.301f,.852f,51.8f,1.55f},
        {18.47f,4.37f,-33.7f,-6.18f,.293f,.817f,47.5f,1.64f}
    };
    constexpr FStageMark Lamps[]={
        {-1.7f,5.21f,9.5f,-6.25f,.46f,.819f,44.19f,1.22f},
        {0,5.78f,-.84f,-.76f,.47f,.824f,43.f,1.146f},
        {1.36f,5.53f,0.5f,-2.32f,.408f,.832f,43.4f,1.23f},
        {2.74f,5.13f,7.f,-6.6f,.371f,.812f,43.8f,1.29f},
        {4.69f,4.74f,15.f,-12.f,.406f,.764f,46.5f,1.34f},
        {6.18f,4.66f,23.f,-12.32f,.51f,.735f,47.47f,1.36f},
        {7.57f,4.73f,22.f,-5.7f,.52f,.79f,48.3f,1.39f},
        {8.98f,5.13f,9.f,1.9f,.412f,.834f,49.85f,1.32f},
        {10.12f,4.97f,-6.f,1.2f,.383f,.849f,49.3f,1.28f},
        {11.57f,4.187f,-20.f,-4.7f,.334f,.827f,48.47f,1.46f}
    };
    template<int N> FStageMark Seek(float S,const FStageMark (&Keys)[N]){
        int32 I=1;
        const int32 Last=N-1;
        while(I<Last && S>Keys[I].S)++I;
        const auto &A=Keys[FMath::Max(0,I-2)],&B=Keys[I-1],&C=Keys[I],&D=Keys[FMath::Min(Last,I+1)];
        float U=FMath::Clamp((S-B.S)/(C.S-B.S),0.f,1.f);
        #define P(name) FMath::CubicInterp(B.name,(C.name-A.name)*((C.S-B.S)/(C.S-A.S)),C.name,(D.name-B.name)*((C.S-B.S)/(D.S-B.S)),U)
        return {S,P(Distance),P(Yaw),P(Pitch),P(X),P(Y),P(Lens),P(Stop)};
        #undef P
    }
}
FBloomLens ComposeShot(const FBloomMap& Map,const FSmallWalk& P,bool Wood)
{
    auto Mark=Wood?Seek(P.CameraS,Lamps):Seek(P.CameraS,Marks);
    FVector2D A=Map.Spot(P.CameraS,P.CameraQ*.78f);
    FVector Feet(A.Y,A.X,P.LensLevel);
    FRotator R(Mark.Pitch,Mark.Yaw,0.);
    FRotationMatrix M(R);
    float K=2.f*FMath::Tan(FMath::DegreesToRadians(Mark.Lens*.5f));
    FVector D=M.GetUnitAxis(EAxis::X)+M.GetUnitAxis(EAxis::Y)*((Mark.X-.5)*K)+M.GetUnitAxis(EAxis::Z)*((.5-Mark.Y)*K*9./16.);
    FVector Eye=Feet-D*Mark.Distance;
    float Focus=Mark.Distance+.064f;
    const float T=P.Applause;
    if(!Wood && T>0.f){
        // Track the flower front around the river, then take the inside
        // of the bend back to Pip. The last tangent lands on the portal.
        struct FCrane {float At; FVector From,To; float Fov,Stop;};
        const FVector Aim=Eye+R.Vector()*Focus;
        const FCrane Keys[]={
            {0.f,Eye,Aim,Mark.Lens,Mark.Stop},
            {1.60f,FVector(8.31,10.63,2.98),FVector(14.32,5.53,2.19),51.2f,1.68f},
            {3.26f,FVector(5.21,12.55,4.79),FVector(11.89,4.62,1.77),55.6f,1.88f},
            {4.82f,FVector(1.64,11.92,6.25),FVector(9.815,3.86,1.42),58.3f,1.87f},
            {6.28f,FVector(-1.74,8.44,6.86),FVector(9.17,3.34,1.65),58.9f,1.84f},
            {7.58f,FVector(-2.92,4.14,6.55),FVector(9.67,2.99,1.83),57.2f,1.77f},
            {8.56f,FVector(-.43,1.44,5.52),FVector(10.99,3.51,1.846),55.4f,1.68f},
            {9.63f,FVector(4.11,2.847,3.75),FVector(13.27,4.771,1.95),52.1f,1.63f},
            {10.74f,FVector(8.35,6.238,2.26),FVector(14.32,5.73,1.779),48.8f,1.49f},
            {11.91f,MillEye,MillAim,MillFov,MillStop}
        };
        constexpr int32 Last=UE_ARRAY_COUNT(Keys)-1;
        int32 I=1;
        while(I<Last&&Keys[I].At<T)++I;
        const auto &A0=Keys[FMath::Max(0,I-2)],&B0=Keys[I-1],&C0=Keys[I],&D0=Keys[FMath::Min(Last,I+1)];
        float L=C0.At-B0.At;
        float U=FMath::Clamp((T-B0.At)/L,0.f,1.f);
        double T0=I==1?0.:L/(C0.At-A0.At);
        double T1=I==Last?0.:L/(D0.At-B0.At);
        #define CRANE(name) FMath::CubicInterp(B0.name,(C0.name-A0.name)*T0,C0.name,(D0.name-B0.name)*T1,double(U))
        FVector From=CRANE(From),To=CRANE(To);
        float Fov=FMath::CubicInterp(B0.Fov,(C0.Fov-A0.Fov)*(float)T0,C0.Fov,(D0.Fov-B0.Fov)*(float)T1,U);
        float Stop=FMath::Lerp(B0.Stop,C0.Stop,FMath::SmoothStep(0.f,1.f,U));
        #undef CRANE
        // A player can still turn away and revisit the meadow.
        const float Leave=FMath::SmoothStep(1.52f,3.71f,Map.End-P.S);
        const float Blend=1.f-Leave*FMath::SmoothStep(7.91f,11.91f,T);
        FVector Target=FMath::Lerp(Aim,To,Blend);
        Eye=FMath::Lerp(Eye,From,Blend);
        R=(Target-Eye).Rotation();
        Focus=(Target-Eye).Size();
        Mark.Lens=FMath::Lerp(Mark.Lens,Fov,Blend);
        Mark.Stop=FMath::Lerp(Mark.Stop,Stop,Blend);
    }
    return {Eye*100.,R,Mark.Lens,Focus,Mark.Stop};
}
