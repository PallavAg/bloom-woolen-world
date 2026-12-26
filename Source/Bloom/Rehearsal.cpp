// Optional project QA. Send the same key events as the Mac viewport. Never
// set position, bloom state, camera, time on a jump or other gameplay state.
#include "BloomStage.h"
#include "Components/SceneComponent.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Kismet/KismetSystemLibrary.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif
#if PLATFORM_MAC
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#if !UE_BUILD_SHIPPING
namespace {
    // macOS can report modifier changes with pointer motion even when an
    // offscreen window is not focused. Keep those out of a recorded run.
    bool SendingPilotKey=false;
}
#endif

void ABloomStage::Press(const FKey& Key,bool State)
{
    if(Held.Contains(Key)==State)return;
    UGameViewportClient* Screen=GetWorld()->GetGameViewport();
    if(!Screen||!Screen->Viewport)return;
    if(State)Held.Add(Key); else Held.Remove(Key);
    FInputKeyEventArgs Input(Screen->Viewport,FInputDeviceId::CreateFromInternalId(0),Key,
        State?IE_Pressed:IE_Released,State?1.f:0.f,false,FPlatformTime::Cycles64());
#if !UE_BUILD_SHIPPING
    TGuardValue<bool> Sending(SendingPilotKey,true);
#endif
    Screen->InputKey(Input);
}

bool ABloomStage::RunPilot(float& DT)
{
    if(Finished){
        if(TailFrames>0&&--TailFrames==0)UKismetSystemLibrary::QuitGame(this,Player,EQuitPreference::Quit,false);
        return false;
    }
    if(!Ready){
#if WITH_EDITOR
        if(GShaderCompilingManager && GShaderCompilingManager->IsCompiling()){Settled=0;return false;}
#endif
        if(++Settled<74)return false;
        FParse::Value(FCommandLine::Get(),TEXT("BloomHz="),TakeFPS);
        FParse::Value(FCommandLine::Get(),TEXT("BloomPass="),Rehearsal);
        FParse::Value(FCommandLine::Get(),TEXT("BloomDuration="),Duration);
        TakeFPS=FMath::Clamp(TakeFPS,0,120);
        Capture=FParse::Param(FCommandLine::Get(),TEXT("BloomCapture"));
        if(Capture){
#if PLATFORM_MAC
            FString Pipe=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Work/Bloom.pipe"));
            struct stat Info;
            if(!lstat(TCHAR_TO_UTF8(*Pipe),&Info)&&S_ISFIFO(Info.st_mode)) {
                FramePipe=open(TCHAR_TO_UTF8(*Pipe),O_WRONLY|O_NONBLOCK|O_NOFOLLOW);
                if(FramePipe>=0)fcntl(FramePipe,F_SETFL,0);
            }
#endif
            if(FramePipe<0||TakeFPS<1){
                UE_LOG(LogTemp,Error,TEXT("Bloom | Missing editor capture pipe or rate"));
                Finished=true;
                UKismetSystemLibrary::QuitGame(this,Player,EQuitPreference::Quit,false);
                return false;
            }
#if !UE_BUILD_SHIPPING
            auto& Filter=GetWorld()->GetGameViewport()->OnOverrideInputKey();
            if(FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) && !Filter.IsBound()){
                Filter.BindWeakLambda(this,[](FInputKeyEventArgs& Event){
                    return !SendingPilotKey && (Event.Key==EKeys::LeftShift || Event.Key==EKeys::RightShift);
                });
                UE_LOG(LogTemp,Display,TEXT("Bloom | Offscreen sprint keys isolated"));
            }
#endif
            UGameViewportClient::OnScreenshotCaptured().AddUObject(this,&ABloomStage::ProcessFrame);
        }
        SoundTest=FParse::Param(FCommandLine::Get(),TEXT("BloomMix"));
        if(SoundTest)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,Duration+1.f);
        UE_LOG(LogTemp,Display,TEXT("Bloom | Viewport %dx%d"),GetWorld()->GetGameViewport()->Viewport->GetSizeXY().X,GetWorld()->GetGameViewport()->Viewport->GetSizeXY().Y);
        Tune();
        Route=TEXT("time,trail,side,x,y,z,yaw,hop,weight,landings,flowers,finale,camera_y,camera_x,camera_z,yaw_camera,pitch_camera,frame_ms,night,gate,flight,lean,wingbeat,buds,speed,tilt,angle,fov,crown_x,crown_y,crown_z,moon_blooms,sprint,pan,fish,space,forward,shift\n");
        Ready=true;
        PerfStart=Previous=FPlatformTime::Seconds();
        UE_LOG(LogTemp,Display,TEXT("Bloom | Taking %.2fs, pass %d, %s"),Duration,Rehearsal,Capture?TEXT("capture"):TEXT("test"));
    }
    const double Now=FPlatformTime::Seconds();
    if(FrameCount>0) Durations.Add(float(Now-Previous)*1000.f);
    Previous=Now;
    if((TakeFPS>0 && FrameCount>=FMath::RoundToInt(Duration*TakeFPS))||(TakeFPS==0&&PilotTime>=Duration)){
        EndRoll();
        if(SoundTest){
            UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("BloomMix"),FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SoundCheck")));
            TailFrames=65;
        } else UKismetSystemLibrary::QuitGame(this,Player,EQuitPreference::Quit,false);
        return false;
    }
    if(TakeFPS>0)DT=1.f/TakeFPS;
    const float t=PilotTime;
    PilotTime+=DT;
    // Pass 24 moves the forest and flight inputs five seconds earlier.
    const bool Swift=Rehearsal==24;
    const float follow=Swift?(t-1.f+(t>=28.1f?5.f:0.f)):Rehearsal==23?t-1.f:Rehearsal==22?t-3.f:t;
    const auto At=[follow](float Begin,float End){return follow>=Begin&&follow<End;};
    if(Rehearsal==25){
        // Start at the windmill to frame a short test of the entire passage.
        Press(EKeys::SpaceBar,At(.284f,.477f)||At(5.305f,5.483f));
        Press(EKeys::W,At(7.284f,8.93f));
    }else if(Swift||Rehearsal==23||Rehearsal==22){
        // One continuous playthrough. Only keyboard input reaches the game.
        Press(EKeys::W,At(7.55f,20.947f)||At(32.75f,43.52f)||At(46.46f,55.98f)||At(58.406f,61.617f));
        Press(EKeys::LeftShift,At(9.38f,12.18f)||At(14.83f,20.303f)||
            At(34.05f,36.68f)||At(39.906f,42.884f)||At(47.42f,52.343f));
        Press(EKeys::D,At(10.06f,10.294f)||At(33.364f,33.635f)||At(47.82f,48.58f)||At(60.34f,61.05f));
        Press(EKeys::A,At(16.69f,16.929f)||At(36.16f,36.43f)||At(50.78f,51.35f)||At(63.6f,64.2f));
        bool Tap=(Swift||Rehearsal==23)?(t>=.945f && t<1.11f):(t>=1.545f && t<1.71f);
        Tap|=Swift?At(25.77f,25.953f):At(29.23f,29.39f);
        for(float X:{12.51f,20.72f,35.15f,42.82f,48.4f,52.9f,57.05f})Tap|=At(X,X+.16f);
        Press(EKeys::SpaceBar,Tap);
    } else if(Rehearsal==20){
        // One continuous take. The pilot can only send physical key events.
        Press(EKeys::W,At(.341f,13.347f)||At(24.647f,35.403f)||At(38.36f,47.87f)||At(50.306f,59.867f));
        Press(EKeys::LeftShift,At(1.334f,4.468f)||At(6.755f,13.199f)||
            At(25.947f,28.581f)||At(31.806f,34.784f)||At(39.321f,44.243f)||At(51.452f,56.714f));
        Press(EKeys::D,At(2.106f,2.439f)||At(8.726f,8.979f)||At(25.264f,25.531f)||
            At(39.72f,40.501f)||At(44.64f,45.207f)||At(52.24f,53.033f));
        Press(EKeys::A,At(10.745f,11.02f)||At(28.062f,28.341f)||At(32.592f,32.827f)||
            At(42.68f,43.257f)||At(49.831f,50.584f)||At(55.48f,56.091f));
        Press(EKeys::Q,At(2.913f,3.78f)||At(7.39f,8.062f)||At(28.03f,28.712f)||At(45.32f,46.09f));
        Press(EKeys::E,At(5.314f,6.081f)||At(10.238f,10.924f)||At(26.3f,27.087f)||At(32.12f,32.989f)||At(52.56f,53.46f));
        bool Hop=false;
        for(float X:{.396f,2.778f,5.013f,7.452f,9.866f,12.642f,21.13f,
            24.756f,27.326f,30.32f,32.742f,34.721f,38.52f,41.61f,44.815f,48.936f,52.77f,56.106f})Hop|=At(X,X+.158f);
        Press(EKeys::SpaceBar,Hop);
    } else if(Rehearsal==19){
        // Hold a bank through a boosted climbing turn and reverse over the caps.
        Press(EKeys::SpaceBar,At(.168f,.314f)||At(12.057f,12.21f)||At(15.61f,15.74f)||
            At(18.42f,18.56f)||At(21.69f,21.89f)||At(24.88f,25.03f)||At(29.87f,29.99f));
        Press(EKeys::A,At(9.35f,12.823f)||At(19.37f,21.87f));
        Press(EKeys::D,At(13.85f,16.41f)||At(22.76f,25.72f));
    } else if(Rehearsal==18){
        // A shorter uninterrupted route. Hold forward for brisk flight,
        // ease off for the seed and let the player land without a cut.
        Press(EKeys::W,At(.451f,24.74f)||At(36.741f,39.685f)||At(40.47f,57.26f)||
            At(60.42f,70.34f)||At(72.026f,84.04f));
        Press(EKeys::D,At(4.562f,5.006f)||At(44.814f,45.102f)||At(60.85f,61.71f)||
            At(67.51f,68.143f)||At(76.72f,77.637f));
        Press(EKeys::Left,At(16.461f,16.871f)||At(49.14f,49.595f)||At(64.32f,64.963f)||
            At(72.762f,73.711f)||At(79.58f,80.316f));
        bool Hop=false;
        for(float X:{.412f,3.482f,7.236f,10.609f,13.43f,17.054f,20.737f,23.97f,
            40.524f,43.37f,47.94f,51.71f,54.29f,56.432f,60.76f,64.07f,67.23f,71.67f,77.14f,80.686f})Hop|=At(X,X+.125f);
        Press(EKeys::SpaceBar,Hop);
    } else if(Rehearsal==17){
        // Hop at the last board, come home, walk out again and repeat.
        Press(EKeys::W,At(36.54f,56.26f));
        Press(EKeys::SpaceBar,At(.178f,.329f)||At(56.763f,56.94f));
    } else if(Rehearsal==16){
        Press(EKeys::SpaceBar,At(.168f,.314f)||At(7.17f,7.32f)||At(17.871f,18.01f)||At(25.74f,25.94f));
        Press(EKeys::A,At(5.672f,6.59f)||At(18.54f,19.21f));
        Press(EKeys::D,At(13.761f,14.051f));
    } else if(Rehearsal==14||Rehearsal==15){
        // Walk directly to both doors. Check a reset in mid-passage too.
        Press(EKeys::W,At(.12f,26.59f)||At(40.8f,64.01f));
        Press(EKeys::SpaceBar,At(27.1f,27.31f)||At(64.55f,64.76f));
        Press(EKeys::R,Rehearsal==15&&At(42.47f,42.66f));
    } else if(Rehearsal>=11&&Rehearsal<=13){
        // Start this clearance study in the wood by the door (-BloomWood -BloomMark=11.21).
        Press(EKeys::SpaceBar,At(.168f,.287f)||(Rehearsal!=11&&FMath::Fmod(t+.913f,3.041f)<.147f));
        Press(EKeys::Left,Rehearsal==12);
        Press(EKeys::Right,Rehearsal==13);
        Press(EKeys::W,Rehearsal!=11&&t>2.4f);
    } else if(Rehearsal==7||Rehearsal==8){
        // Complete walk, changing direction and steering in both worlds.
        Press(EKeys::Down,At(2.28f,2.72f));
        Press(EKeys::W,At(3.95f,11.20f)||At(12.26f,15.87f)||At(17.15f,31.28f)||
            At(45.08f,48.05f)||At(50.45f,68.35f)||At(73.72f,76.17f)||At(92.16f,94.9f));
        Press(EKeys::S,At(84.11f,86.53f)||(Rehearsal==8&&At(107.28f,111.f)));
        Press(EKeys::D,At(6.05f,6.645f)||At(53.741f,54.07f)||At(74.05f,75.382f)||At(82.915f,83.51f)||At(93.98f,95.086f));
        Press(EKeys::Left,At(21.924f,22.465f)||At(59.42f,59.94f)||At(78.43f,79.137f)||At(88.329f,89.568f)||At(96.42f,97.332f));
        bool Hop=false;
        for(float X:{1.09f,2.87f,8.32f,11.f,15.38f,19.31f,24.18f,27.f,31.65f,49.41f,54.06f,58.42f,62.75f,65.82f,68.86f,74.75f,78.33f,81.74f,87.69f,94.78f,98.37f})Hop|=At(X,X+.129f);
        if(Rehearsal==8){
            Press(EKeys::R,At(111.36f,111.61f));
            Hop|=At(108.54f,108.76f)||At(112.07f,112.26f);
        }
        Press(EKeys::SpaceBar,Hop);
    } else if(Rehearsal==9||Rehearsal==10){
        // Hold controls against both banks. Repeated boosts and an airborne reset.
        Press(EKeys::Up,t>.45f);
        Press(Rehearsal==9?EKeys::Left:EKeys::Right,t>.46f);
        Press(EKeys::SpaceBar,FMath::Fmod(t,1.061f)<.193f);
        Press(EKeys::R,At(101.23f,101.51f));
    } else if(Rehearsal==1||Rehearsal==2){
        Press(EKeys::W,t>.5f);
        Press(Rehearsal==1?EKeys::A:EKeys::D,t>.5f);
        Press(EKeys::SpaceBar,FMath::Fmod(t,3.72f)<.117f);
    } else if(Rehearsal==3){
        Press(EKeys::Right,At(.38f,2.6f));Press(EKeys::Left,At(2.72f,6.45f));
        Press(EKeys::Down,At(6.85f,10.45f));Press(EKeys::Up,At(10.51f,14.3f));
        Press(EKeys::D,At(14.82f,16.42f));Press(EKeys::A,At(16.55f,18.621f));
        Press(EKeys::W,At(18.80f,20.87f));Press(EKeys::S,At(21.5f,23.44f));
        Press(EKeys::SpaceBar,(t<5.6f&&FMath::Fmod(t+.17f,.872f)<.12f)||At(8.62f,9.91f)||At(24.62f,24.79f));
        Press(EKeys::R,At(26.54f,26.76f));
    } else if(Rehearsal==4) {
        // Exercise the garden while standing still and near the edge of
        // the summit. Walk out of the final view, then replay and hop again.
        Press(EKeys::W,At(6.3f,43.48f));
        Press(EKeys::S,At(57.34f,64.53f));
        Press(EKeys::R,At(66.1f,66.23f));
        bool Jump=false;
        for(float Begin:{.45f,1.69f,3.10f,4.43f,43.87f,59.76f,67.14f})Jump|=At(Begin,Begin+.138f);
        Press(EKeys::SpaceBar,Jump);
    } else {
        // The first flower surprises Pip. Look back at the garden, then set off.
        Press(EKeys::Down,At(2.61f,3.25f));
        Press(EKeys::W,At(4.50f,16.02f)||At(25.16f,36.07f)||At(38.16f,51.24f));
        Press(EKeys::Up,At(17.94f,23.49f));
        Press(EKeys::D,At(8.22f,8.91f));
        Press(EKeys::Left,At(33.33f,33.94f));
        bool Hop=false;
        for(float X:{1.09f,3.42f,10.70f,15.49f,22.78f,29.49f,35.32f,43.08f,52.03f})Hop|=At(X,X+.116f);
#if !UE_BUILD_SHIPPING
        // Walk back through the whole garden. The last hop lands facing
        // the lens, with the sails turning and the path still in bloom.
        if(Rehearsal==5 || Rehearsal==6) {
            Press(EKeys::S,At(67.14f,76.425f));
            Hop|=At(79.92f,80.06f);
            if(Rehearsal==6){
                // Verify the wing attachment under free movement, mid-hop and at reset.
                Press(EKeys::Down,At(80.94f,86.9f));
                Press(EKeys::Right,At(82.47f,83.15f));
                Press(EKeys::R,At(87.34f,87.47f));
                Hop|=At(83.98f,84.10f)||At(88.36f,88.50f);
            }
        }
#endif
        Press(EKeys::SpaceBar,Hop);
    }
    return true;
}
void ABloomStage::Shoot()
{
    FVector Point=Camera->GetActorLocation()*.01;
    FRotator View=Camera->GetActorRotation();
    FVector Crown=FVector::ZeroVector;
    if(const auto* Head=Parts.FindRef(TEXT("Head")).Get())
        Crown=Head->GetComponentTransform().TransformPosition(FVector(-1.5,0.,20.73))*.01;
    int Buds=0;
    for(const FSeed& A:Seeds)Buds+=(A.Index>=0);
    int Lit=0;
    for(const FStem& Plant:Sprouts)Lit+=int(Plant.Started>=0.f&&Plant.Started<Elapsed);
    int MoonBlooms=0;
    for(const FStem& Plant:Crowns)MoonBlooms+=int(Plant.Part->IsVisible());
    Route+=FString::Printf(TEXT("%.6f,%.5f,%.5f,%.5f,%.5f,%.5f,%.4f,%.4f,%.4f,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.3f,%d,%.5f,%.5f,%.4f,%.4f,%d,%.4f,%.4f,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%.3f,%.3f,%.3f,%.4f,%.4f,%.4f\n"),
        PilotTime,Pip.S,Pip.Q,Pip.Point.X,Pip.Point.Y,Pip.Level,Pip.Yaw,Pip.Hop,Pip.Weight,Pip.Landings,Buds,Pip.Applause,
        Point.X,Point.Y,Point.Z,View.Yaw,View.Pitch,Durations.IsEmpty()?0.f:Durations.Last(),int(Night),Threshold,Ride.T,Ride.Side,Ride.Lift,Lit,Ride.Velocity,View.Roll,Ride.Roll,
        Camera->GetCameraComponent()->FieldOfView,Crown.Y,Crown.X,Crown.Z,MoonBlooms,Pip.Rush,Pip.Pan,BrookStart<0?-1.f:float(Elapsed)-BrookStart,Keys[5],Keys[0],Keys[4]);
    if(Ride.T>=0.f){
        WingTrace+=FString::Printf(TEXT("%.6f,%.6f"),PilotTime,Ride.T);
        for(const TCHAR* Name:{TEXT("Luna"),TEXT("ForeL"),TEXT("ForeR"),TEXT("HindL"),TEXT("HindR")}){
            if(USceneComponent* Part=Parts.FindRef(Name)){
                auto Pose=Part->GetComponentTransform();
                const auto Origin=Pose.GetLocation()*.01;
                const auto X=Pose.TransformVector(FVector::RightVector);
                const auto Y=Pose.TransformVector(FVector::ForwardVector);
                const auto Z=Pose.TransformVector(FVector::UpVector);
                for(const FVector& Axis:{Origin,X,Y,Z})
                    WingTrace+=FString::Printf(TEXT(",%.6f,%.6f,%.6f"),Axis.Y,Axis.X,Axis.Z);
            }
        }
        WingTrace+=TEXT("\n");
    }
    ++FrameCount;
    if(Capture)FScreenshotRequest::RequestScreenshot(false);
#if WITH_EDITOR
    if(!Capture && Rehearsal==5){
        constexpr double Photos[]={75.59,76.52,76.9,77.3,78.57,79.79,80.32,81.3,84.381};
        if(NumberOfShots<UE_ARRAY_COUNT(Photos) && PilotTime>=Photos[NumberOfShots]){
            FString Label=FString::Printf(TEXT("Home_%02d.png"),NumberOfShots++);
            FString Output=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Captures")/Label);
            FScreenshotRequest::RequestScreenshot(Output,false,false);
        }
    }
#endif
}
void ABloomStage::ProcessFrame(int32 W,int32 H,const TArray<FColor>& Pixels)
{
#if PLATFORM_MAC
    if(FramePipe<0||Pixels.Num()!=W*H)return;
    const uint8* P=reinterpret_cast<const uint8*>(Pixels.GetData());
    int32 Length=Pixels.Num()*sizeof(FColor);
    while(Length>0){
        ssize_t Done=write(FramePipe,P,Length);
        if(Done<=0) {
            UE_LOG(LogTemp,Error,TEXT("Bloom | Encoder stopped"));
            Duration=0.f;return;
        }
        P+=Done;Length-=Done;
    }
    if(Written%240==0)UE_LOG(LogTemp,Display,TEXT("Bloom | Frame %d at %dx%d, t %.2f, s %.3f"),Written,W,H,Elapsed,Pip.S);
    ++Written;
#endif
}
void ABloomStage::EndRoll()
{
    if(Finished)return;
    Finished=true;
    if(Capture){
#if !UE_BUILD_SHIPPING
        if(auto* Screen=GetWorld()->GetGameViewport()){
            auto& Filter=Screen->OnOverrideInputKey();
            if(Filter.IsBoundToObject(this))Filter.Unbind();
        }
#endif
        UGameViewportClient::OnScreenshotCaptured().RemoveAll(this);
#if PLATFORM_MAC
        if(FramePipe>=0)close(FramePipe);
        FramePipe=-1;
#endif
    }
    if(!Ready)return;
    double Seconds=FPlatformTime::Seconds()-PerfStart;
    Durations.Sort();
    const FString Folder=FPaths::ConvertRelativePathToFull((FPlatformProperties::RequiresCookedData()?FPaths::ProjectSavedDir():FPaths::ProjectDir())/TEXT("Work"));
    IFileManager::Get().MakeDirectory(*Folder,true);
    auto Save=[&Folder](const TCHAR* Name,const FString& Data){
        FFileHelper::SaveStringToFile(Data,*(Folder/Name),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    };
    Save(TEXT("Wings.csv"),WingTrace);
    Save(TEXT("Route.csv"),Route);Save(TEXT("Cues.csv"),CueLog);Save(TEXT("Faders.csv"),FaderLog);
    int32 N=Durations.Num();
    if(N>0){
        UE_LOG(LogTemp,Display,TEXT("Bloom | %d frames (%d saved), %.2f fps. Frame times median %.2f, p95 %.2f, p99 %.2f, worst %.2f ms"),
            FrameCount,Written,FrameCount/FMath::Max(.001,Seconds),Durations[N/2],Durations[N*95/100],Durations[N*99/100],Durations.Last());
        UE_LOG(LogTemp,Display,TEXT("Bloom | Finish at %.3f, %d jumps, %s"),Pip.S,Pip.Landings,Ride.Arrived>=0.f?TEXT("flight completed"):Pip.Reached?TEXT("valley in flower"):TEXT("in progress"));
    }
}
