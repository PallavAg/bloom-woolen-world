#include "BloomHUD.h"
#include "BloomStage.h"
#include "Engine/Texture2D.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool ABloomHUD::OpenBook()
{
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Loom/Keys.bin")))||Bytes.Num()<8)return false;
    uint32 Size[2]; FMemory::Memcpy(Size,Bytes.GetData(),8);
    if(Size[0]!=1792||Size[1]!=1408||int64(Size[0])*Size[1]*4!=Bytes.Num()-8)return false;
    Atlas=UTexture2D::CreateTransient(Size[0],Size[1],PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(Bytes.GetData()+8,Bytes.Num()-8));
    if(!Atlas)return false;
    Atlas->SRGB=true;
    Atlas->NeverStream=true;
    Atlas->Filter=TF_Bilinear;
    Atlas->AddressX=TA_Clamp;
    Atlas->AddressY=TA_Clamp;
    Atlas->UpdateResource();
    SheetWidth=Size[0]*.5f;SheetHeight=Size[1]*.5f;
    return true;
}

void ABloomHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas)return;
    if(!Stage.IsValid()){
        TActorIterator<ABloomStage> A(GetWorld());
        if(A)Stage=*A;
    }
    ABloomStage* S=Stage.Get();
    if(!S||!S->Hints||S->Layout>=0||!S->Photo.IsEmpty())return;
    if(!Atlas&&!OpenBook())return;
    auto Ease=[](float a,float b,float x){return FMath::SmoothStep(a,b,x);};
    auto& P=S->Pip;
    const auto& R=S->Ride;
    const float age=float(S->Elapsed);
    const float time=R.T;
    const bool air=time>=0.f;
    // Account for distance covered in the hop. Once pressed, keep the
    // action caption under the player's thumb through the landing.
    const float runAhead=FMath::Clamp(float(P.Speed.X),0.f,1.84f);
    const float toward=P.S+.649f*runAhead;
    const bool river=!S->Night && (S->BrookStart<0.f
        ? (toward>=S->Map.NearArch-.64f && P.S<S->Map.FarArch-.53f)
        : age-S->BrookStart<.721f);
    const bool door=toward>S->Map.End-(S->Night?1.35f:1.39f);
    const bool gate=S->Threshold>=0.f || (S->Looking && P.Applause>=10.97f && P.S>=S->Map.End-1.47f);
    const bool moon=time>=15.91f && R.SeedRelease<0.f;
    float alpha=1.f;
    if(S->PrologueActive)alpha=1.f-Ease(.085f,.413f,S->ThreadTime)+Ease(4.92f,5.54f,S->Weave);
    // The same keys stay lit from the windmill to the forest floor.
    if(air)alpha*=(1.f-Ease(.063f,.426f,time)+Ease(2.41f,3.17f,time))*(1.f-Ease(31.36f,32.364f,time));
    if(P.Perch>=0.f && !S->Looking)alpha*=Ease(4.61f,5.29f,age-P.Perch);
    if(alpha<.002f)return;
    const float scale=FMath::Min(Canvas->SizeX/1920.f,Canvas->SizeY/1080.f);
    const float dx=(Canvas->SizeX-1920.f*scale)*.5f,dy=(Canvas->SizeY-1080.f*scale)*.5f;
    auto tile=[&](int n,float x,float y,float w,float h,float u,float v,float uw,float vh,float opacity){
        auto at=[&](float z){return float(FMath::RoundToInt(z));};
        DrawTexture(Atlas,at(dx+x*scale),at(dy+y*scale),at(w*scale),at(h*scale),
                    (n%4*224+u)/SheetWidth,(n/4*64+v)/SheetHeight,uw/SheetWidth,vh/SheetHeight,
                    FLinearColor(1,1,1,opacity*alpha),BLEND_Translucent);
    };
    const float y=1018.f+9.f*(1.f-alpha);
    auto label=[&](int i,float x,float cy,float opacity=1.f){
        tile(20+i,x-9,cy-32,216,62,0,1,216,62,opacity);
    };
    auto key=[&](int i,float x,float cy){
        const float widths[]={31,31,31,31,72,83,36,36,36,36};
        float down=i<8?S->Keys[i]:(i==8&&S->RunLock?1.f:0.f);
        float w=widths[i]+21.f;
        float h=62;
        float sy=cy-31.f+2.17f*down;
        tile(i,x-11,sy,w,h,1,1,w,h,.87f);
        if(down>.005f)tile(i+10,x-11,sy,w,h,1,1,w,h,down);
    };
    tile(43,0,858,1920,222,7,1,209,62,.80f);
    // The cross mirrors WASD and accepts the equivalents on the arrow keys.
    key(0,86,y-17);key(1,50,y+18);key(2,86,y+18);key(3,122,y+18);
    label(air?7:0,165,y+7);
    if(S->RunLock)key(8,301,y+7);
    else key(4,265,y+7);
    label(air?8:1,348,y+7);
    const bool Begin=S->PrologueActive&&S->Weave<1.f;
    key(5,air?451:Begin?867:429,y+7);
    int action=Begin?16:gate?5:air?(moon?10:9):(door?(S->Night?20:P.Reached && P.Applause>11.91f?2:4):river?12:2);
    label(action,air?545:Begin?960:523,y+7);
    if(!air || (time>=9.9f && time<26.f)){
        key(6,1718,y+7);key(7,1760,y+7);label(3,1806,y+7);
    }
}
