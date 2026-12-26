#include "BloomStage.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RHI.h"

void ABloomStage::MakePrint()
{
    Prints.SetNumZeroed(Map.NX*Map.NY*4);
    FlowerPrint=UTexture2D::CreateTransient(Map.NX,Map.NY,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(Prints.GetData(),Prints.Num()));
    if(!FlowerPrint) return;
    FlowerPrint->SRGB=false;
    FlowerPrint->NeverStream=true;
    FlowerPrint->Filter=TF_Bilinear;
    FlowerPrint->AddressX=TA_Clamp;FlowerPrint->AddressY=TA_Clamp;
    FlowerPrint->UpdateResource();
    for(UMaterialInstanceDynamic* D:Dyes)D->SetTextureParameterValue(TEXT("FlowerPrint"),FlowerPrint);
}
void ABloomStage::Stamp(const FSeed& S,float Factor)
{
    if(!FlowerPrint)return;
    // Store root, penumbra and cast lobes. Only update texels touched by each new bud.
    const float H=S.Height;
    auto Dab=[&](float X,float Y,float Radius,float Strength,int32 Channel){
        float U=(X-Map.OX)/Map.Step;
        float V=(Y-Map.OY)/Map.Step;
        float W=Radius/Map.Step;
        int32 A=FMath::Max(1,(int32)(U-W-1)),B=FMath::Min(Map.NX-1,(int32)(U+W+2));
        int32 C=FMath::Max(1,(int32)(V-W-1)),D=FMath::Min(Map.NY-1,(int32)(V+W+2));
        if(B<=A||D<=C)return;
        if(Affected.Width()<=0)Affected=FIntRect(A,C,B,D);
        else {
            Affected.Min.X=FMath::Min(Affected.Min.X,A); Affected.Min.Y=FMath::Min(Affected.Min.Y,C);
            Affected.Max.X=FMath::Max(Affected.Max.X,B); Affected.Max.Y=FMath::Max(Affected.Max.Y,D);
        }
        float k=1.f/(W*W);
        for(int32 J=C;J<D;J++)for(int32 I=A;I<B;I++){
            float D2=((U-I)*(U-I)+(V-J)*(V-J))*k;
            float Wt=FMath::Max(1.f-D2,0.f);
            auto& L=Prints[(J*Map.NX+I)*4+Channel];
            L=FMath::Max(L,(uint8)FMath::Clamp(Wt*Wt*Factor*Strength*255.f,0.f,255.f));
        }
    };
    Dab(S.X,S.Y,.71f*H,.43f,2);
    Dab(S.X,S.Y,.30f*H,.95f,2);
    float DX=.944f*H,DY=-1.175f*H;
    // Foreshorten the shadow where the meadow faces the light.
    float Z=Map.Elevation(S.X+DX,S.Y+DY);
    float K=FMath::Clamp(1.f-(Z-S.Z)/FMath::Max(.08f,H),.52f,1.46f);
    DX*=K;DY*=K;
    for(int J=1;J<=6;++J){
        float T=J/6.f;
        Dab(S.X+DX*T,S.Y+DY*T,H*(.286f+T*.111f),.406f-.147f*T,1);
    }
    Dab(S.X+DX,S.Y+DY,H*.694f,.685f,1);
}
void ABloomStage::Settle()
{
    if(!FlowerPrint||Affected.Width()<=0) return;
    const int W=Affected.Width(),H=Affected.Height(),U=Affected.Min.X,V=Affected.Min.Y;
    auto* Region=new FUpdateTextureRegion2D(U,V,0,0,W,H);
    uint8* Buffer=(uint8*)FMemory::Malloc(W*H*4);
    for(int J=0;J<H;++J) FMemory::Memcpy(Buffer+J*W*4,Prints.GetData()+((V+J)*Map.NX+U)*4,W*4);
    FlowerPrint->UpdateTextureRegions(0,1,Region,W*4,4,Buffer,[](uint8* Bytes,const FUpdateTextureRegion2D* Rects){FMemory::Free(Bytes);delete Rects;});
    Affected=FIntRect(0,0,0,0);
}
