#include "LiftMode.h"
#include "PilotLayout.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ConfigCacheIni.h"
#include "GameFramework/PlayerInput.h"
#include "Camera/CameraActor.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundWaveProcedural.h"
#include "ShaderPipelineCache.h"
#include "UnrealClient.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, LastLift, "LastLift");

using LastLift::Phase;
using namespace LastLift::Layout;

ALiftMode::ALiftMode()
{
    PlayerControllerClass = ALiftPlayer::StaticClass();
    HUDClass = ALiftHUD::StaticClass();
    DefaultPawnClass = nullptr;
}

ALiftPlayer::ALiftPlayer()
{
    bAutoManageActiveCameraTarget = false;
}

void ALiftPlayer::BeginPlay()
{
    Super::BeginPlay();
    View = GetWorld()->SpawnActor<ACameraActor>();
    SetViewTarget(View);
    SetInputMode(FInputModeGameOnly());
    int32 SavedSpeed = 100;
    if (GConfig->GetInt(TEXT("LastLift.Input"),TEXT("HorizontalPercent"),SavedSpeed,GGameUserSettingsIni))
        MouseX.Set(SavedSpeed);
    if (GConfig->GetInt(TEXT("LastLift.Input"),TEXT("VerticalPercent"),SavedSpeed,GGameUserSettingsIni))
        MouseY.Set(SavedSpeed);
    else
        MouseY = MouseX;

    CreateRoom();
    CreateBody();
    ResetFeedback();
#if !UE_BUILD_SHIPPING
    bSmoke = FParse::Param(FCommandLine::Get(), TEXT("LastLiftSmoke"));
#endif
    // Point at the level during warmup so its materials are actually drawn.
    Eye = {0,0,165};
    Look = FRotator(-6,0,0);
    View->SetActorLocationAndRotation(Eye,Look);
    Present(0);
    Run.Start = GetWorld()->GetTimeSeconds();
}

void ALiftPlayer::Record(const TCHAR* Event)
{
    UE_LOG(LogTemp, Display, TEXT("LastLift v0.1 round=%d attempt=%d rookie=%d scared=%d B=%d t=%.4f %s"),
        Run.Id, Run.Attempt, Run.Setup.Rookie, Run.Setup.Scared, Run.Setup.VariantB,
        GetWorld()->GetTimeSeconds()-Run.Start, Event);
}

void ALiftPlayer::RestartRound()
{
    if (IsValid(Cue)) Cue->Stop();
    ResetFeedback();
    Supplies.Reset();
    NearKit = false;
    Velocity = FVector::ZeroVector;
    Drift = FVector2D::ZeroVector;
    Gait = LastStep = 0;
    CueTime = -10;
    Eye = {0,0,165};
    Look = FRotator(-6,0,0);
    Run.Reset(GetWorld()->GetTimeSeconds());
    InReach = false;
    View->SetActorLocationAndRotation(Eye,Look);
    Present(Run.Start);
    Record(TEXT("reset"));
}

void ALiftPlayer::PlayCue(Phase Event)
{
    if (Event == Phase::Ready)
    {
        CueTime = GetWorld()->GetTimeSeconds();
        Record(TEXT("cue"));
    }
    if (IsValid(Cue)) Cue->Stop();
    auto* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->NumChannels = 1;
    Wave->SetSampleRate(24000);
    Wave->Duration = 0.5f;
    TArray<int16> Samples;
    for (int i=0; i<12000; ++i)
    {
        const float T = i / 24000.f;
        auto Tone = [T](float Hz,float Decay,float Start=0.f)
        {
            const float Time = T-Start;
            return Time <= 0 ? 0.f : FMath::Exp(-Decay*Time)*FMath::Sin(2.f*PI*Hz*Time);
        };
        float Sample = 0.f;
        switch (Event)
        {
        case Phase::Carry:
            Sample = Tone(185,42)+.6f*Tone(1440,76)+Tone(102,25,.06f);
            break;
        case Phase::Won:
            Sample = .65f*Tone(523,6)+.74f*Tone(784,5,.14f);
            break;
        case Phase::Lost:
            Sample = .8f*Tone(164,7)+.72f*Tone(110,5,.16f);
            break;
        default:
            Sample = Tone(450,11)+Tone(988,11);
            break;
        }
        Samples.Add(int16(4200.f*Sample));
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num()*sizeof(int16));
    Cue = UGameplayStatics::SpawnSound2D(this, Wave);
    if (Cue) Cue->FadeOut(.5f,0);
}

void ALiftPlayer::PlayerTick(float Seconds)
{
    Super::PlayerTick(Seconds);
    if (!View) return;
    auto Tap = [this](FKey Key){ return WasInputKeyJustPressed(Key); };
    if (Tap(EKeys::Escape))
        UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
    if (IntroProgress < 1.f)
    {
        const double Elapsed = GetWorld()->GetTimeSeconds()-Run.Start;
        const bool Pending = FShaderPipelineCache::NumPrecompilesRemaining() > 0 && Elapsed < 20.;
        IntroProgress = FMath::Min(float(Elapsed/4.5), Pending ? .96f : 1.f);
        if (IntroProgress >= 1.f) RestartRound();
        return;
    }
    if (Tap(EKeys::F1)) DebugPanel = !DebugPanel;
    const int Change = int(Tap(EKeys::RightBracket))-int(Tap(EKeys::LeftBracket));
    if (Change || Tap(EKeys::Backslash))
    {
        const bool Vertical = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
        auto& Axis = Vertical ? MouseY : MouseX;
        Axis.Set(Change ? Axis.Percent + Change*10 : 100);
        ShowSensitivityUntil = GetWorld()->GetTimeSeconds() + 1.8;
        GConfig->SetInt(TEXT("LastLift.Input"),TEXT("HorizontalPercent"),MouseX.Percent,GGameUserSettingsIni);
        GConfig->SetInt(TEXT("LastLift.Input"),TEXT("VerticalPercent"),MouseY.Percent,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    bool Reset = Tap(EKeys::R);
    if (DebugPanel)
    {
        if (Tap(EKeys::F2)) { Run.Setup.Rookie ^= true; Reset = true; }
        if (Tap(EKeys::F3)) { Run.Setup.Scared ^= true; Reset = true; }
        if (Tap(EKeys::F4)) { Run.Setup.VariantB ^= true; Reset = true; }
    }
    if (Reset) { RestartRound(); return; }
    float Ahead = IsInputKeyDown(EKeys::W)-IsInputKeyDown(EKeys::S);
    const float Strafe = IsInputKeyDown(EKeys::D)-IsInputKeyDown(EKeys::A);
    bool Press = Tap(EKeys::E);
#if !UE_BUILD_SHIPPING
    if (bSmoke) DriveSmoke(Ahead, Press);
#endif
    if (Run.Ended()) return;
    const double Now = GetWorld()->GetTimeSeconds();
    // Raw mouse displacement already accumulates over the frame.
    const float DX = PlayerInput ? PlayerInput->GetRawKeyValue(EKeys::MouseX) : 0.f;
    const float DY = PlayerInput ? PlayerInput->GetRawKeyValue(EKeys::MouseY) : 0.f;
    const float Sensitivity=Motion.Sensitivity();
    MoveCamera(Seconds,Ahead,Strafe,DX*Sensitivity,DY*Sensitivity);
    InReach = FVector::Dist(Eye,Grip) <= 145;
    const Phase Before = Run.State;
    const bool HadCue = Run.Triggered;
    NearKit = InAnnex() && FVector::Dist(Eye,FVector(52,670,105)) < 155;
    if (Press && !Run.Busy() && Supplies.Search(NearKit))
    {
        PlayCue(Phase::Carry);
        Record(TEXT("supplies"));
        Press = false;
    }
    Run.Step(Now,InReach,Press,Eye.X <= LiftEdge);
    if (!HadCue && Run.Triggered) PlayCue(Phase::Ready);
    if (Before != Run.State)
    {
        if (Run.Ended()) Supplies.Settle(Run.State == Phase::Won);
        if (Run.State == Phase::Carry || Run.Ended()) PlayCue(Run.State);
        const TCHAR* Events[] = {TEXT("cancel"),TEXT("press"),TEXT("miss"),
            TEXT("acquired"),TEXT("won"),TEXT("timeout")};
        Record(Events[static_cast<int>(Run.State)]);
    }

    bool Focus=IsInputKeyDown(EKeys::RightMouseButton);
    bool Click=Tap(EKeys::LeftMouseButton);
#if !UE_BUILD_SHIPPING
    if (bSmoke)
    {
        Focus=SmokeCycle==0 && Eye.X>76 && Eye.X<377;
        Click=SmokeCycle==0 && ((Eye.X>207 && Motion.Shots==0) ||
              (Eye.X>460 && Motion.Shots==1) || Run.State==Phase::Carry);
        if (SmokeCycle==0 && FParse::Param(FCommandLine::Get(),TEXT("LastLiftCapture")))
        {
            if (Motion.Shots==0 && Click) FScreenshotRequest::RequestScreenshot(TEXT("Pulse"),true,true,false);
            if (Motion.Shots==0 && Motion.Zoom>=1 && !bCapturedAim)
            {
                bCapturedAim=true;
                FScreenshotRequest::RequestScreenshot(TEXT("Focus"),true,true,false);
            }
        }
    }
#endif
    if (Motion.Tick(Seconds,Run.State==Phase::Ready,Focus,Click)) EmitReport();
    Present(Now);
    Soundscape();
}

void ALiftPlayer::MoveCamera(float Seconds, float Ahead, float Strafe, float DX, float DY)
{
    Look.Yaw = FRotator::NormalizeAxis(Look.Yaw + MouseX.Delta(DX));
    Look.Pitch = FMath::Clamp(Look.Pitch + MouseY.Delta(DY),-82.,82.);
    const FVector Forward = FRotator(0,Look.Yaw,0).Vector();
    const FVector Right(-Forward.Y,Forward.X,0);
    const FVector Move = Forward*Ahead + Right*Strafe;
    const double Dt = FMath::Min(Seconds,.05f);
    Velocity = FMath::VInterpTo(Velocity,Move.GetSafeNormal()*(275.-86.*Motion.Alpha()),Dt,Move.IsZero() ? 18 : 12);
    const FVector Old = Eye;
    const FVector Offset = Velocity*Dt;
    if (LastLift::Walkable(Eye.X+Offset.X,Eye.Y)) Eye.X += Offset.X;
    if (LastLift::Walkable(Eye.X,Eye.Y+Offset.Y)) Eye.Y += Offset.Y;
    Gait += FVector::Dist(Eye,Old)/84.;
    const double Speed = Velocity.Size()/275.;
    Drift = FMath::Vector2DInterpTo(Drift,FVector2D(
        FMath::Clamp(-MouseX.Delta(DX)/Dt,-240.,240.)*.008,
        FMath::Clamp(-MouseY.Delta(DY)/Dt,-240.,240.)*.006),Dt,10);
    View->SetActorLocationAndRotation(Eye+FVector(0,0,.63*Speed*(1.-Motion.Alpha())*FMath::Sin(Gait*2*PI)),Look);
}
