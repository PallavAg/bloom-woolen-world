#include "BloomStage.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Components/SceneComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Kismet/KismetSystemLibrary.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace
{
    // Source files keep the Blender axes, with Y forward and X to the right.
    FVector Place(double X,double Y,double Z){return FVector(Y,X,Z)*100.0;}
    struct FPiece {
        char Name[48];
        uint32 Vertices, Faces, Layer;
        float X,Y,Z;
    };
    struct FWoolSample {
        float X,Y,Z,NX,NY,NZ,U,V,Weave,Size,Open,Sun,Red,Green,R,G,B,Density;
    };
    static_assert(sizeof(FPiece)==72 && sizeof(FWoolSample)==72);
    // Each day mesh keeps a small per-vertex timing track in vertex alpha.
    // It is shared by the solid and nap shaders so fibres stay on their forms.
    struct FCasting
    {
        enum EKind { Ground,Arch,Path,River,Mill,Sails,Cloud,Tree,Distance,Small };
        EKind Kind;
        float Selvage=0.f;
        void FindCenter(const TArray<FWoolSample>& Strand){
            // The road has signed cross-track UVs, shifted for each piece.
            // Recover the offset for both the walk and its surface fibres.
            if(Kind!=Path || Strand.IsEmpty()) return;
            float lo=Strand[0].U,hi=lo;
            for(const FWoolSample& P:Strand){
                lo=FMath::Min(lo,P.U);
                hi=FMath::Max(hi,P.U);
            }
            Selvage=.5f*(lo+hi);
        }
        explicit FCasting(const FString& Name){
            Kind=Name.StartsWith(TEXT("Fold_"))?Ground:
                Name.StartsWith(TEXT("Walk "))?Path:
                Name.StartsWith(TEXT("Current_"))?River:
                Name==TEXT("Patchwork")?Distance:
                Name==TEXT("Stitched arches")?Arch:
                Name==TEXT("Pear trees")?Tree:
                Name==TEXT("The mill")?Mill:Name==TEXT("Sails")?Sails:
                (Name==TEXT("Carded cotton")||Name==TEXT("Little puff")||
                 Name==TEXT("South wind")||Name==TEXT("The last cloud")||
                 Name==TEXT("Welcome")||Name==TEXT("East bank")||Name==TEXT("Far blue"))?Cloud:Small;
        }
        float At(const FWoolSample& V) const {
            float x=V.X,y=V.Y,z=V.Z;
            float arc=FMath::Clamp(.515f*(x-1.52f)+.857f*(y-7.33f),-1.63f,1.63f);
            switch(Kind){
                case Distance:return .271f;
                case Ground:return .627f;
                // The thread lands on the centreline. A fraction later it
                // fans out into both edges, leaving a rounded rolling tip.
                case Path:{
                    const float stamp=TrailStamp(x,y);
                    // Leave a small cushion of felt under the first landing.
                    const float pad=.033f*(1.f-FMath::SmoothStep(2.02f,2.34f,stamp));
                    return stamp-pad+.184f*FMath::Square(V.U-Selvage);
                }
                case River:{
                    // Unroll the channel downstream while the ball is still
                    // airborne. Neighbouring strands lead by a few frames.
                    const float course=.857f*(x-1.52f)-.515f*(y-7.33f);
                    return 1.506f+.042f*FMath::Clamp(course,-4.35f,6.02f)+.012f*arc
                           +.024f*FMath::Sin(8.3f*arc+.64f*course)
                           -.012f*FMath::Cos(15.8f*arc-.28f*course);
                }
                case Arch:return 3.057f+arc*.197f+(V.Weave==16?.334f:V.Weave==19?.188f:0.f);
                case Mill:return 0.f;
                case Sails:return 4.923f;
                case Cloud:return .795f;
                case Tree:return 2.537f+.102f*FMath::Abs(x)+.048f*y+.074f*z;
                default:return 2.012f+.122f*FMath::Abs(x)+.062f*FMath::Abs(y-2.25f)+.163f*z;
            }
        }
    };
    uint8 Byte(float V){return (uint8)FMath::Clamp(FMath::RoundToInt(V*255.f),0,255);}
}

ABloomStage::ABloomStage()
{
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Stage"));
}
void ABloomStage::Tint(const FName& Name, float A, float B, float C)
{
    for (UMaterialInstanceDynamic* D:Dyes) D->SetVectorParameterValue(Name,FLinearColor(A,B,C,1));
}

void ABloomStage::ReadLoom(const FString& Name)
{
    const bool Wood=Name==TEXT("Breezes")||Name==TEXT("Grove")||Name==TEXT("Luna")||Name==TEXT("Kindles")||Name==TEXT("Wishes")||Name==TEXT("Acorn")||Name==TEXT("Skippers")||Name==TEXT("Crowns");
    const bool Hoop=Name==TEXT("Buttonhole");
    const bool Title=Name==TEXT("Prelude");
    auto& Nodes=Title?CoverParts:Parts;
    auto& Origins=Title?CoverHomes:Homes;
    const bool WeaveTrack=Name==TEXT("Valley") || Name==TEXT("Thistledown");
    USceneComponent* Stage=Title?Cover:Hoop?Buttonhole:Wood?WoodSet:DaySet;
    const uint32 BaseDye=Wood?4:0;
    const FString Path=FPaths::ProjectContentDir()/TEXT("Loom")/(Name+TEXT(".loom"));
    TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*Path));
    if(!File){UE_LOG(LogTemp,Warning,TEXT("Bloom | Missing %s"),*Path);return;}
    uint32 Magic=0, Count=0;
    *File<<Magic<<Count;
    if(Magic!=0x314D4F4C || Count>6000) return;
    int32 Tris=0;
    for(uint32 Index=0;Index<Count;++Index) {
        FPiece Piece{};
        File->Serialize(&Piece,sizeof(FPiece));
        if(File->IsError() || Piece.Vertices>12000000 || Piece.Faces>18000000 || BaseDye+Piece.Layer>=(uint32)Dyes.Num()) return;
        FString Label=ANSI_TO_TCHAR(Piece.Name);
        FCasting Casting(Label);
        FVector Origin=Place(Piece.X,Piece.Y,Piece.Z);
        USceneComponent* Node=Nodes.FindRef(Label);
        if(!Node){
            Node=NewObject<USceneComponent>(this);
            Node->SetupAttachment(Stage);
            Node->SetRelativeLocation(Origin);
            Node->RegisterComponent();
            Nodes.Add(Label,Node);
            Origins.Add(Label,Origin);
        }
        TArray<FWoolSample> Strand;
        Strand.SetNumUninitialized(Piece.Vertices);
        File->Serialize(Strand.GetData(),sizeof(FWoolSample)*Piece.Vertices);
        if(WeaveTrack) Casting.FindCenter(Strand);
        FProcMeshSection Cloth;
        Cloth.ProcVertexBuffer.SetNumUninitialized(Piece.Vertices);
        Cloth.ProcIndexBuffer.SetNumUninitialized(Piece.Faces*3);
        File->Serialize(Cloth.ProcIndexBuffer.GetData(),Piece.Faces*12);
        if(File->IsError()) return;
        FBox Bounds(ForceInit);
        for(int32 I=0;I<Strand.Num();++I){
            const FWoolSample& V=Strand[I];
            FProcMeshVertex& Out=Cloth.ProcVertexBuffer[I];
            Out.Position=Place(V.X,V.Y,V.Z)-Origin;
            Bounds+=Out.Position;
            Out.Normal=FVector(V.NY,V.NX,V.NZ).GetSafeNormal();
            FVector Basis=FMath::Abs(Out.Normal.Z)<.98 ? FVector::UpVector : FVector::ForwardVector;
            Out.Tangent=FProcMeshTangent((Basis^Out.Normal).GetSafeNormal(),false);
            Out.UV0=FVector2D(V.U,V.V);
            Out.UV1=FVector2D(V.Weave,V.Size);
            Out.UV2=FVector2D(V.Open,V.Sun);
            Out.UV3=FVector2D(V.Red,V.Green);
            Out.Color=FColor(Byte(V.R),Byte(V.G),Byte(V.B),Byte(WeaveTrack?Casting.At(V)/5.8f:V.Density));
        }
        Cloth.SectionLocalBox=Bounds.ExpandBy(Title?2000.:Wood && Piece.Layer==3?128.:22.);
        UProceduralMeshComponent* Mesh=NewObject<UProceduralMeshComponent>(this);
        Mesh->SetupAttachment(Node);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->CastShadow=false;
        // The miniature has two distant focus groups. Opaque cores give
        // us their depth without rasterizing the millions of loose fibres twice.
        if(Piece.Layer==0 && !Strand.IsEmpty()){
            const bool Cotton=Strand[0].Weave==5.f;
            const bool Backdrop=Label==TEXT("Patchwork") || (Wood && (Label.StartsWith(TEXT("Moonwood"))||Label==TEXT("Blue distance")));
            if(Cotton||Backdrop){
                Mesh->SetRenderCustomDepth(true);
                Mesh->SetCustomDepthStencilValue(Cotton?7:3);
            }
        }
        const uint32 Shade=Title?17:Hoop?(Piece.Layer==3?7:8):
            Name==TEXT("Pip")?15+Piece.Layer:
            Piece.Layer==3?BaseDye+3:(Wood?12:9)+Piece.Layer;
        check(Shade<(uint32)Dyes.Num());
        Mesh->SetMaterial(0,Dyes[Shade]);
        Mesh->SetProcMeshSection(0,Cloth);
        Mesh->RegisterComponent();
        Tris+=Piece.Faces;
    }
    UE_LOG(LogTemp,Display,TEXT("Bloom | %s, %u groups, %d triangles"),*Name,Count,Tris);
}
void ABloomStage::Lens(FVector Position, FRotator Direction,float HorizontalFov,float Focus,float Aperture)
{
    Camera->SetActorLocationAndRotation(Position,Direction);
    auto* LensComponent=Camera->GetCameraComponent();
    LensComponent->SetFieldOfView(HorizontalFov);
    if(LensDye)LensDye->SetVectorParameterValue(TEXT("Objective"),FLinearColor(Focus*100.f,Night?1.f:FMath::SmoothStep(.131f,2.471f,Threshold),Aperture,0.f));
    LensComponent->PostProcessSettings.DepthOfFieldFocalDistance=Focus*100.f;
    LensComponent->PostProcessSettings.DepthOfFieldFstop=Aperture;
}

void ABloomStage::BeginPlay()
{
    Super::BeginPlay();
    Player=GetWorld()->GetFirstPlayerController();
    if(!Player) {SetActorTickEnabled(false);return;}
    GEngine->bEnableOnScreenDebugMessages=false;
    Player->bAutoManageActiveCameraTarget=false;
    // Bloom uses only keys. The recording pilot injects them directly, so
    // an offscreen render never needs to take desktop focus or the pointer.
    Player->bShowMouseCursor=true;
    const bool Background=FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))
        || FParse::Param(FCommandLine::Get(),TEXT("BloomCapture"));
    if(!Background){
        FInputModeGameAndUI Mode;
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        Mode.SetHideCursorDuringCapture(false);
        Player->SetInputMode(Mode);
    }
    // GameAndUI requests a temporary grab on clicks. Undo it last.
    if(auto* View=GetWorld()->GetGameViewport()){
        View->SetMouseLockMode(EMouseLockMode::DoNotLock);
        View->SetHideCursorDuringCapture(false);
        View->SetMouseCaptureMode(EMouseCaptureMode::NoCapture);
        UE_LOG(LogTemp,Display,TEXT("Bloom | Keyboard input, offscreen %d, pointer free %d"),
            int32(Background),int32(View->GetMouseCaptureMode()==EMouseCaptureMode::NoCapture &&
            View->GetMouseLockMode()==EMouseLockMode::DoNotLock && Player->bShowMouseCursor));
    }
    Camera=GetWorld()->SpawnActor<ACameraActor>();
    auto* C=Camera->GetCameraComponent();
    C->bConstrainAspectRatio=true;
    C->AspectRatio=16.f/9.f;
    C->PostProcessBlendWeight=1.f;
    FPostProcessSettings& S=C->PostProcessSettings;
    #define SET_LENS(param,val) S.bOverride_##param=true; S.param=val
    SET_LENS(AutoExposureMethod,AEM_Manual);
    SET_LENS(AutoExposureApplyPhysicalCameraExposure,false);
    SET_LENS(AutoExposureBias,0.f);
    SET_LENS(BloomIntensity,.327f);
    SET_LENS(BloomThreshold,.94f);
    SET_LENS(LensFlareIntensity,0.f);
    SET_LENS(MotionBlurAmount,.17f);
    SET_LENS(MotionBlurMax,1.3f);
    SET_LENS(MotionBlurTargetFPS,60);
    SET_LENS(FilmGrainIntensity,0.f);
    SET_LENS(VignetteIntensity,.205f);
    SET_LENS(DepthOfFieldFocalDistance,560.f);
    SET_LENS(DepthOfFieldFstop,1.0f);
    SET_LENS(DepthOfFieldMinFstop,.5f);
    SET_LENS(DepthOfFieldBladeCount,9);
    SET_LENS(DepthOfFieldSensorWidth,46.f);
    SET_LENS(ColorSaturation,FVector4(1.,1.,1.,1.066));
    #undef SET_LENS
    Lens(Place(.77,-5.58,1.28),FRotator(-4.3,0,0),42.f,5.72f,1.53f);
    Player->SetViewTarget(Camera);
    for(const TCHAR* Key : {TEXT("M_Felt"),TEXT("M_Fringe"),TEXT("M_Horizon"),TEXT("M_Lint"),TEXT("M_Forest"),TEXT("M_Staple"),TEXT("M_Dusk"),TEXT("M_Halo"),TEXT("M_Rosette"),
            TEXT("M_Pasture"),TEXT("M_Spool"),TEXT("M_Arc"),TEXT("M_Thicket"),TEXT("M_Down"),TEXT("M_Night"),TEXT("M_Ride"),TEXT("M_Cocoon"),TEXT("M_Title")}) {
        FString Asset=FString::Printf(TEXT("/Game/Felt/%s.%s"),Key,Key);
        UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,*Asset);
        if (!Mat) {UE_LOG(LogTemp,Error,TEXT("Bloom | Missing %s"),Key);SetActorTickEnabled(false);return;}
        Dyes.Add(UMaterialInstanceDynamic::Create(Mat,this));
    }
    if(!FParse::Param(FCommandLine::Get(),TEXT("BloomNoGlass"))){
        if(auto* Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Felt/M_Loupe.M_Loupe"))){
            LensDye=UMaterialInstanceDynamic::Create(Glass,this);
            C->AddOrUpdateBlendable(LensDye,1.f);
        }else{
            UE_LOG(LogTemp,Error,TEXT("Bloom | Missing macro lens material"));
        }
    }
    FParse::Value(FCommandLine::Get(),TEXT("BloomPhoto="),Photo);
    Photo=FPaths::GetCleanFilename(Photo);
    DaySet=NewObject<USceneComponent>(this);
    DaySet->SetupAttachment(RootComponent);DaySet->RegisterComponent();
    WoodSet=NewObject<USceneComponent>(this);
    WoodSet->SetupAttachment(RootComponent);WoodSet->RegisterComponent();
    Buttonhole=NewObject<USceneComponent>(this);
    Buttonhole->SetupAttachment(RootComponent);Buttonhole->RegisterComponent();
    ReadLoom(TEXT("Buttonhole"));
    ReadLoom(TEXT("Valley"));
    ReadLoom(TEXT("Thistledown"));
    ReadLoom(TEXT("Grove"));
    ReadLoom(TEXT("Luna"));
    ReadLoom(TEXT("Kindles"));
    ReadLoom(TEXT("Crowns"));
    ReadLoom(TEXT("Wishes"));
    ReadLoom(TEXT("Acorn"));
    ReadLoom(TEXT("Skippers"));
    CutLanterns();
    PlantWood();
    ReadLoom(TEXT("Pip"));
    ReadLoom(TEXT("Lint"));
    ReadLoom(TEXT("Visitors"));
    ReadLoom(TEXT("Brook"));
    ReadLoom(TEXT("Breezes"));
    ClearBrook();ClearTrails();
    CutWings();
    Map.Load();OtherSide.Load(TEXT("Canopy.bin"));
    Plant();
    Book.Load();
    if(Map.Trail.IsEmpty() || OtherSide.Trail.IsEmpty() || Book.Names.IsEmpty()) {
        UE_LOG(LogTemp,Error,TEXT("Bloom | Missing path or animation. Check Content/Loom."));
        SetActorTickEnabled(false);return;
    }
    Doll=NewObject<USceneComponent>(this);
    Doll->SetupAttachment(RootComponent);Doll->RegisterComponent();
    for(const FString& Joint: Book.Names){
        USceneComponent* Part=Parts.FindRef(Joint);
        if(!Part) {UE_LOG(LogTemp,Error,TEXT("Bloom | No part %s"),*Joint); SetActorTickEnabled(false);return;}
        Part->AttachToComponent(Doll,FAttachmentTransformRules::KeepRelativeTransform);
    }
    auto Cache=[](USceneComponent* Parent,TArray<TWeakObjectPtr<UPrimitiveComponent>>& Set){
        TArray<USceneComponent*> Children;
        Parent->GetChildrenComponents(true,Children);
        for(auto* C:Children)if(auto* M=Cast<UPrimitiveComponent>(C))Set.Add(M);
    };
    Cache(DaySet,FieldPrimitives);
    Cache(WoodSet,WoodPrimitives);
    WholeSet=FParse::Param(FCommandLine::Get(),TEXT("BloomAllSets"));
    if(FParse::Param(FCommandLine::Get(),TEXT("BloomWood")))SetForest(true);
    else DrawSets();
    float Start=0.f;
    FParse::Value(FCommandLine::Get(),TEXT("BloomMark="),Start);
    SetPip(Start);
    if(!Photo.IsEmpty())FParse::Value(FCommandLine::Get(),TEXT("BloomFacing="),Pip.Yaw);
    if(FParse::Param(FCommandLine::Get(),TEXT("BloomSheet")) && !Photo.IsEmpty()){Layout=0;CheckPose();}
    if(FParse::Param(FCommandLine::Get(),TEXT("BloomCrane")) && !Photo.IsEmpty()){Layout=100;CheckPose();}
#if !UE_BUILD_SHIPPING
    Pilot=FParse::Param(FCommandLine::Get(),TEXT("BloomPilot"));
#endif
    int32 Pass=0;
    FParse::Value(FCommandLine::Get(),TEXT("BloomPass="),Pass);
    if(Photo.IsEmpty() && !Night && Start==0 && (!Pilot||Pass==24||Pass==23||Pass==22)){
        Cover=NewObject<USceneComponent>(this);
        Cover->SetupAttachment(RootComponent);Cover->RegisterComponent();
        ReadLoom(TEXT("Prelude"));
        PageOne();
    }
    if(Photo.IsEmpty() && !Pilot)Tune();
    HoldHop=FParse::Param(FCommandLine::Get(),TEXT("BloomApex"));
    float BloomAge=0;
    if(!Photo.IsEmpty() && FParse::Value(FCommandLine::Get(),TEXT("BloomAge="),BloomAge)){
        Landing();
        Elapsed+=BloomAge;
        if(Pip.Reached)Pip.Applause=BloomAge;
        Grow(0.f);
    }
    if(!Photo.IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("BloomGate"))){
        Layout=200;CheckPose();
    }
    if(!Photo.IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("BloomSkyline"))){
        Layout=300;CheckPose();
    }
    Animate(0.f);
    Direct(0.f);
    WarmCloth();
    UE_LOG(LogTemp,Display,TEXT("Bloom | The valley is awake."));
}

void ABloomStage::WarmCloth()
{
    // On Metal, the first draw of a masked shader can briefly use a fallback
    // while its pipeline is prepared. Touch every transition material at
    // launch with a zero-area swatch which cannot cover a pixel.
    Samples=NewObject<UProceduralMeshComponent>(this);
    Samples->SetupAttachment(RootComponent);
    Samples->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Samples->SetCanEverAffectNavigation(false);
    Samples->CastShadow=false;
    Samples->SetRenderCustomDepth(true);
    Samples->SetRelativeLocation(Camera->GetActorLocation()+Camera->GetActorForwardVector()*160.);
    FProcMeshSection Patch;
    Patch.ProcVertexBuffer.SetNum(3);
    for(auto& V:Patch.ProcVertexBuffer){
        V.Position=FVector::ZeroVector;
        V.Normal=FVector::UpVector;
        V.UV1=FVector2D(24.,1.);
    }
    Patch.ProcIndexBuffer={0,1,2};
    Patch.SectionLocalBox=FBox(FVector(-24.),FVector(24.));
    for(int32 I=7;I<Dyes.Num();I++){
        Samples->SetMaterial(I-7,Dyes[I]);
        Samples->SetProcMeshSection(I-7,Patch);
    }
    Samples->RegisterComponent();
}

void ABloomStage::Photograph()
{
    if(Photo.IsEmpty()) return;
#if WITH_EDITOR
    if(GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) {Settled=0;return;}
#endif
    ++Settled;
    if((Layout<0&&Settled==20) || (Layout>=0&&Settled==1)) PerfStart=FPlatformTime::Seconds();
    if(Settled==(Layout>=0?36:65) && !Click) {
        FString Suffix=Layout<0?TEXT(""):FString::Printf(TEXT("_%02d"),Layout%100);
        FString Output=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Captures")/(Photo+Suffix+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(Output,false,false);
        UE_LOG(LogTemp,Display,TEXT("Bloom | Exposing %s, %.1f frames/s"),*Output,(Layout<0?45.:35.)/FMath::Max(0.001,FPlatformTime::Seconds()-PerfStart));
        Click=1;
    }
    if(Click && !FScreenshotRequest::IsScreenshotRequested() && ++Click==5){
        if((Layout>=0 && Layout<13)||(Layout>=100&&Layout<111)||(Layout>=200&&Layout<214)||(Layout>=300&&Layout<330)){++Layout;Click=0;Settled=0;CheckPose();return;}
        UKismetSystemLibrary::QuitGame(this,Player,EQuitPreference::Quit,false);
    }
}
void ABloomStage::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if(Samples&&++WarmFrames==28){Samples->DestroyComponent();Samples=nullptr;}
    float DT=FMath::Min(Seconds,.05f);
    if(Pilot && !RunPilot(DT))return;
    if(Layout<100)Elapsed+=DT;
    if(Layout<0)Act(DT);
    Iris(DT);
    Animate(DT);
    Grow(DT);
    Conduct();
    Direct(DT);
    Tint(TEXT("Clock"),(float)Elapsed,Pip.Applause,Pip.SailAngle);
    Photograph();
    if(Pilot)Shoot();
}
