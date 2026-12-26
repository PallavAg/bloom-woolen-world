#include "BloomStage.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace
{
    // Build each tiny felt pattern once. All plants of that species share its
    // buffers and material, including their 3D stamens and two folded leaves.
    UStaticMesh* CutShape(UObject* Owner,FArchive& File,UMaterialInterface* Material)
    {
        struct FPattern {char Name[48];int32 N,F,Layer;float X,Y,Z;};
        struct FDyed {float X,Y,Z,NX,NY,NZ,U,V,Weave,Size,Open,Sun,R,G,C0,C1,C2,T;};
        FPattern P{};
        File.Serialize(&P,sizeof(P));
        if(P.N<1||P.N>200000||P.F<1||P.F>400000)return nullptr;
        TArray<FDyed> Thread;Thread.SetNumUninitialized(P.N);
        TArray<int32> Faces;Faces.SetNumUninitialized(P.F*3);
        File.Serialize(Thread.GetData(),P.N*sizeof(FDyed));
        File.Serialize(Faces.GetData(),Faces.Num()*sizeof(int32));
        if(File.IsError())return nullptr;
        UStaticMesh* Mesh=NewObject<UStaticMesh>(Owner);
        FName Slot=Mesh->AddMaterial(Material);
        FMeshDescription Desc;
        FStaticMeshAttributes At(Desc);At.Register();
        auto G=Desc.CreatePolygonGroup();
        At.GetPolygonGroupMaterialSlotNames()[G]=Slot;
        auto Positions=At.GetVertexPositions();
        auto Normals=At.GetVertexInstanceNormals();
        auto Tangents=At.GetVertexInstanceTangents();
        auto Signs=At.GetVertexInstanceBinormalSigns();
        auto UVs=At.GetVertexInstanceUVs();
        auto Colors=At.GetVertexInstanceColors();
        UVs.SetNumChannels(4);
        Desc.ReserveNewVertices(P.N);
        Desc.ReserveNewVertexInstances(P.N);
        Desc.ReserveNewTriangles(P.F);
        for (const FDyed& V:Thread) {
            const auto Id=Desc.CreateVertex();
            Positions[Id]=FVector3f(V.Y-P.Y,V.X-P.X,V.Z-P.Z)*100.f;
            const auto I=Desc.CreateVertexInstance(Id);
            const auto N=FVector3f(V.NY,V.NX,V.NZ).GetSafeNormal();
            Normals[I]=N;
            Tangents[I]=((FMath::Abs(N.Z)<.995f?FVector3f(0,0,1):FVector3f(1,0,0))^N).GetSafeNormal();
            Signs[I]=1.f;
            Colors[I]=FVector4f(FMath::Pow(V.C0,2.2f),FMath::Pow(V.C1,2.2f),FMath::Pow(V.C2,2.2f),1.f);
            UVs.Set(I,0,FVector2f(V.U,V.V));
            UVs.Set(I,1,FVector2f(V.Weave,V.Size));
            UVs.Set(I,2,FVector2f(.18f+.82f*V.Open,.34f+.66f*V.Sun));
            UVs.Set(I,3,FVector2f(V.Z-P.Z,0));
        }
        for(int32 I=0;I<Faces.Num();I+=3){
            FVertexInstanceID Corner[]={FVertexInstanceID(Faces[I]),FVertexInstanceID(Faces[I+1]),FVertexInstanceID(Faces[I+2])};
            Desc.CreateTriangle(G,MakeArrayView(Corner));
        }
        UStaticMesh::FBuildMeshDescriptionsParams Params;
        Params.bFastBuild=true;
        Params.bCommitMeshDescription=false;
        Params.bMarkPackageDirty=false;
        Params.bBuildSimpleCollision=false;
        Params.bUseHashAsGuid=true;
        TArray<const FMeshDescription*> Sources{&Desc};
        if(!Mesh->BuildFromMeshDescriptions(Sources,Params))return nullptr;
        return Mesh;
    }
}
void ABloomStage::Plant()
{
    const FString Base=FPaths::ProjectContentDir()/TEXT("Loom");
    TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*(Base/TEXT("Petals.loom"))));
    TUniquePtr<FArchive> Field(IFileManager::Get().CreateFileReader(*(Base/TEXT("Seeds.bin"))));
    if(!File||!Field) return;
    int32 Magic=0,N=0;
    *File<<Magic<<N;
    if(Magic!=0x314D4F4C || N>128 || N<=0)return;
    for(int32 I=0;I<N;I++){
        UStaticMesh* Asset=CutShape(this,*File,Dyes[9]);
        if(!Asset){UE_LOG(LogTemp,Error,TEXT("Bloom | Could not make flower %d"),I);return;}
        auto* Pot=NewObject<UInstancedStaticMeshComponent>(this);
        Pot->SetupAttachment(DaySet);
        Pot->SetStaticMesh(Asset);
        Pot->SetCanEverAffectNavigation(false);
        Pot->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Pot->SetMobility(EComponentMobility::Movable);
        Pot->SetCastShadow(false);
        Pot->SetMaterial(0,Dyes[9]);
        Pot->RegisterComponent();
        Planters.Add(Pot);
    }
    MakePrint();
    FRandomStream Random(2737);
    int32 Count=Field->TotalSize()/(8*sizeof(float));
    Seeds.Reserve(Count);
    for(int32 I=0;I<Count;I++){
        FSeed Seed;
        *Field<<Seed.X<<Seed.Y<<Seed.Z<<Seed.Height<<Seed.Yaw<<Seed.Lean<<Seed.Pattern<<Seed.Bed;
        Seed.Phase=Random.FRand();
        if(Planters.IsValidIndex(int32(Seed.Pattern)))Seeds.Add(Seed);
    }
    UE_LOG(LogTemp,Display,TEXT("Bloom | %d flower templates, %d seeds"),N,Seeds.Num());
}
void ABloomStage::FoldBack()
{
    Opening.Reset();
    FirstYear.Reset();
    for(UInstancedStaticMeshComponent* P:Planters)P->ClearInstances();
    for(FSeed& Seed:Seeds){Seed.Opening=-1.f;Seed.Index=INDEX_NONE;Seed.Moving=false;Seed.Shade=0;}
    if(!Prints.IsEmpty()){FMemory::Memzero(Prints.GetData(),Prints.Num());Affected=FIntRect(0,0,Map.NX,Map.NY);Settle();}
}

void ABloomStage::Unfurl(bool Last)
{
    int Buds=0;
    for(int32 I=0;I<Seeds.Num();I++){
        FSeed& A=Seeds[I];
        float D=FVector2D::Distance(Pip.Point,FVector2D(A.X,A.Y));
        if(!Last && (D>1.058f+.288f*Pip.Rings-.144f*A.Phase||D<.19f))continue;
        if(A.Moving)continue;
        if(Last && A.Index!=INDEX_NONE) continue;
        const float Delay=Last?((D*.432f+.229f*A.Phase+.063f*FMath::Sin(A.X*3.f+A.Y*1.67f))/MeadowTempo):(.027f+D*.45f+.068f*A.Phase);
        A.Opening=float(Elapsed)+Delay;
        A.Moving=true;
        Opening.Add(I);
        if(A.Index==INDEX_NONE)++Buds;
    }
    UE_LOG(LogTemp,Display,TEXT("Bloom | %d flowers waking, %d new"),Opening.Num(),Buds);
}

void ABloomStage::Grow(float DT)
{
    if(Opening.IsEmpty())return;
    for(int32 I=Opening.Num()-1;I>=0;--I){
        FSeed& A=Seeds[Opening[I]];
        const float Time=(float)Elapsed-A.Opening;
        if(Time<0.f) continue;
        UInstancedStaticMeshComponent* Pot=Planters[int32(A.Pattern)];
        const float U=FMath::Min(Time/(.47f+.22f*A.Phase),1.f);
        const float Bud=FMath::SmoothStep(0.f,.56f,U);
        const float Petals=FMath::SmoothStep(.037f,.587f,U);
        const float Flutter=FMath::Sin((U-.23f)*11.69f)*FMath::Square(1.-U);
        const float Spring=1.f+.354f*Flutter;
        // The stem grows a fraction before the petals. The wool springs back
        // once, then settles so a walk through the garden stays quiet.
        const bool Repeat=A.Index!=INDEX_NONE && !FirstYear.Contains(Opening[I]);
        float Height=Repeat?1.f+.14f*FMath::Sin(U*PI):FMath::Max(.015f,Bud*Spring);
        float Width=Repeat?1.f+.08f*FMath::Sin(U*PI):FMath::Max(.015f,Petals*(1.02f-.02f*U));
        float Tilt=A.Lean+.383f*Flutter;
        FQuat Twist=FRotator(FMath::RadiansToDegrees(Tilt),FMath::RadiansToDegrees(A.Yaw+.164f*Flutter),A.Phase*16.f-8.f).Quaternion();
        FTransform Pose(Twist,FVector(A.Y,A.X,A.Z)*100.,FVector(Width,Width,Height)*A.Height);
        if(A.Index==INDEX_NONE){
            A.Index=Pot->AddInstance(Pose);
            FirstYear.Add(Opening[I]);
        }
        else Pot->UpdateInstanceTransform(A.Index,Pose,false,false,true);
        int32 Shade=FMath::Clamp(FMath::FloorToInt(8.01f*Petals),0,8);
        if(Shade>A.Shade){Stamp(A,Shade*.125f);A.Shade=Shade;}
        if(U>=1.f) {
            A.Moving=false;
            FirstYear.Remove(Opening[I]);
            Opening.RemoveAtSwap(I,1,EAllowShrinking::No);
        }
    }
    Settle();
}
