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

    GConfig->GetBool(TEXT("LastLift.Input"),TEXT("Inverted"),Inverted,GGameUserSettingsIni);
    CreateRoom();
    CreateBody();
    ResetFeedback();
#if !UE_BUILD_SHIPPING
    bSmoke = FParse::Param(FCommandLine::Get(), TEXT("LastLiftSmoke"));
#endif
    for (const TCHAR* Name : {TEXT("Brief"),TEXT("Close"),TEXT("Lock"),TEXT("Chime"),TEXT("Rail")})
    {
        const FString Path=FString::Printf(TEXT("/Game/Foundry/NightShift/LL_%s.LL_%s"),Name,Name);
        auto* Sound=LoadObject<USoundWave>(nullptr,*Path);
        ensure(Sound);
        Lines.Add(Sound);
    }
    GConfig->GetInt(TEXT("LastLift.Shift"),TEXT("Credits"),Shift.Credits,GGameUserSettingsIni);
    GConfig->GetBool(TEXT("LastLift.Shift"),TEXT("Harness"),Shift.Harness,GGameUserSettingsIni);
#if !UE_BUILD_SHIPPING
    if (bSmoke) Shift={};
#endif
    GConfig->GetBool(TEXT("LastLift.Shift"),TEXT("Filter"),Rail.Filter,GGameUserSettingsIni);
    GConfig->GetInt(TEXT("LastLift.Shift"),TEXT("Best"),Rail.Best,GGameUserSettingsIni);
    RailSeed=FMath::RandRange(0,2);
#if !UE_BUILD_SHIPPING
    if (bSmoke) { Rail={}; RailSeed=0; }
#endif
    Rail.Reset(RailSeed);
    Radio(0);
    // Point at the level during warmup so its materials are actually drawn.
    Eye = {0,0,165};
    Look = FRotator(-6,0,0);
    View->SetActorLocationAndRotation(Eye,Look);
    Present(0);
    Run.Start = GetWorld()->GetTimeSeconds();
}

void ALiftPlayer::SaveWallet()
{
#if !UE_BUILD_SHIPPING
    if (bSmoke) return;
#endif
    GConfig->SetInt(TEXT("LastLift.Shift"),TEXT("Credits"),Shift.Credits,GGameUserSettingsIni);
    GConfig->SetInt(TEXT("LastLift.Shift"),TEXT("Best"),Rail.Best,GGameUserSettingsIni);
    GConfig->SetBool(TEXT("LastLift.Shift"),TEXT("Filter"),Rail.Filter,GGameUserSettingsIni);
    GConfig->SetBool(TEXT("LastLift.Shift"),TEXT("Harness"),Shift.Harness,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

void ALiftPlayer::Radio(int Index)
{
    if (IsValid(Broadcast)) Broadcast->Stop();
    Broadcast=UGameplayStatics::SpawnSound2D(this,Lines[Index],Index==3 ? .34f : .58f);
}

void ALiftPlayer::Record(const TCHAR* Event)
{
    UE_LOG(LogTemp, Display, TEXT("LastLift v0.4 round=%d attempt=%d rookie=%d scared=%d B=%d t=%.4f %s"),
        Run.Id, Run.Attempt, Run.Setup.Rookie, Run.Setup.Scared, Run.Setup.VariantB,
        GetWorld()->GetTimeSeconds()-Run.Start, Event);
}

void ALiftPlayer::RestartRound()
{
    if (IsValid(Cue)) Cue->Stop();
    ResetFeedback();
    Supplies.Reset();
    if (Run.Id && IsValid(Broadcast)) Broadcast->Stop();
    if(Run.Id && !Run.Ended()) Rail.Streak=0;
    Rail.Reset(RailSeed+Run.Id);
    OnRail=false;
    Shift.Reset();
    Warned=NearDisk=MapOpen=HasKit=false;
    SlowWalk=TorchOn=false;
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
        const float Previous=IntroProgress;
        const double T=FMath::Min(Elapsed,4.5);
        View->SetActorLocationAndRotation({-145.+T*48,-435.-T*73,202.+T*3},FRotator(-5,-78,0));
        AnimateRail(T);
        IntroProgress = FMath::Min(float(Elapsed/4.5), Pending ? .96f : 1.f);
#if !UE_BUILD_SHIPPING
        if (Previous<.67f && IntroProgress>=.67f && bSmoke && FParse::Param(FCommandLine::Get(),TEXT("LastLiftCapture")))
            FScreenshotRequest::RequestScreenshot(TEXT("Briefing"),true,true,false);
#endif
        if (IntroProgress >= 1.f) RestartRound();
        return;
    }
    if (Tap(EKeys::F1)) DebugPanel = !DebugPanel;
    const int Change = int(Tap(EKeys::RightBracket))-int(Tap(EKeys::LeftBracket));
    if (Tap(EKeys::I))
    {
        Inverted=!Inverted;
        GConfig->SetBool(TEXT("LastLift.Input"),TEXT("Inverted"),Inverted,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
        ShowSensitivityUntil=GetWorld()->GetTimeSeconds()+1.8;
    }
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
    if (Run.Ended() && Tap(EKeys::B) && Shift.Upgrade()) { SaveWallet(); Radio(2); }
    if (Run.Ended() && Tap(EKeys::V) && Rail.Trade(Shift.Credits)) { SaveWallet(); Radio(2); }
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
    bool Held=IsInputKeyDown(EKeys::E);
    MapOpen=IsInputKeyDown(EKeys::Tab);
#if !UE_BUILD_SHIPPING
    if (bSmoke)
    {
        AutoDownload=false;
        DriveSmoke(Ahead, Press);
        Held=AutoDownload;
    }
#endif
    if (Run.Ended()) return;
    if (Tap(EKeys::F)) TorchOn=!TorchOn;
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
    NearDisk=Eye.X>510 && Eye.Y>375 && Eye.Y<630 && !Shift.Disk &&
        FVector::Dist(Eye,FVector(642,507,139))<152;
    const double Dt=FMath::Min(Seconds,.1f);
    const bool HadCore=Rail.Core();
    if(Rail.Tick(Eye.X,Eye.Y,Dt,Held && !Run.Busy() && Run.Remaining(Now)>0,Tap(EKeys::Q)))
    {
        Radio(!HadCore && Rail.Core() ? 4 : 2);
        Record(TEXT("cache"));
    }
    OnRail=Rail.Docked() && LastLift::Rail::Platform(Eye.X,Eye.Y);
    if (Shift.Download(NearDisk && Held && !Run.Busy(),Dt,Now-Run.Start,Supplies.Packed))
    {
        TorchOn=true;
        Radio(2);
        Record(TEXT("cipher"));
    }
    if (Press && !Run.Busy() && Run.Remaining(Now)>0 && Supplies.Search(NearKit))
    {
        Shift.Extend(true);
        Radio(2);
        Record(TEXT("supplies"));
        Press = false;
    }
    Run.Cutoff=Rail.Air<=0 ? 0. : Shift.Deadline;
    const bool Boarded=Shift.Board(Run.State==Phase::Carry && (OnRail || (Eye.X<=LiftEdge && Eye.Y>=-122)),Dt);
    Run.Step(Now,InReach,Press,Boarded);
    if (!Warned && !Run.Ended() && Run.Remaining(Now)<=8 && Shift.Exit==0)
    {
        Warned=true;
        Radio(1);
    }
    if (!HadCue && Run.Triggered) PlayCue(Phase::Ready);
    if (Before != Run.State)
    {
        if (Run.Ended())
        {
            const bool Won=Run.State==Phase::Won;
            HasKit=Supplies.Packed;
            Shift.Settle(Won,HasKit,Rail.Settle(Won,OnRail));
            Rail.Best=FMath::Max(Rail.Best,Shift.LastPayout);
            if(Rail.Express) Record(TEXT("express"));
#if !UE_BUILD_SHIPPING
            if (bSmoke && SmokeCycle==1 && FParse::Param(FCommandLine::Get(),TEXT("LastLiftCapture")))
                FScreenshotRequest::RequestScreenshot(TEXT("Debrief"),true,true,false);
#endif
            Supplies.Settle(Won);
            if (Won) { SaveWallet(); Radio(3); }
            else if (IsValid(Broadcast)) Broadcast->Stop();
        }
        if (Run.State == Phase::Carry || Run.Ended()) PlayCue(Run.State);
        const TCHAR* Events[] = {TEXT("cancel"),TEXT("press"),TEXT("miss"),
            TEXT("acquired"),TEXT("won"),TEXT("timeout")};
        Record(Run.Ended() && Rail.Air<=0 ? TEXT("oxygen") : Events[static_cast<int>(Run.State)]);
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
    Look.Pitch = FMath::Clamp(Look.Pitch + MouseY.Delta(Inverted ? -DY : DY),-82.,82.);
    const FVector Forward = FRotator(0,Look.Yaw,0).Vector();
    const FVector Right(-Forward.Y,Forward.X,0);
    const FVector Move = Forward*Ahead + Right*Strafe;
    const double Dt = FMath::Min(Seconds,.05f);
    SlowWalk=IsInputKeyDown(EKeys::LeftControl);
    const bool Fast=!SlowWalk && Rail.Progress==0 && IsInputKeyDown(EKeys::LeftShift) && Ahead>0 && !Run.Busy() &&
        Motion.Alpha()<.05 && !MapOpen && Shift.Scan==0;
    const double Pace=Shift.Pace(Fast,Run.State==Phase::Carry,Supplies.Packed,Dt);
    const FVector Wish=Move.GetSafeNormal()*(275.-86.*Motion.Alpha())*Pace*(1.-.05*Rail.Count())*(SlowWalk ? .44 : 1.);
    const double Rate=Move.IsZero() ? 39. : FVector::DotProduct(Wish,Velocity)<0 ? 31. : 21.;
    const FVector Old=Eye;
    const double StepX=LastLift::Stride::Advance(Velocity.X,Wish.X,Dt,Rate);
    const double StepY=LastLift::Stride::Advance(Velocity.Y,Wish.Y,Dt,Rate);
    // Substeps keep diagonal motion sliding along door jambs on slow frames.
    const int Steps=FMath::Max(1,FMath::CeilToInt(FMath::Max(FMath::Abs(StepX),FMath::Abs(StepY))/3.));
    for(int I=0; I<Steps; ++I)
    {
        if(LastLift::Walkable(Eye.X+StepX/Steps,Eye.Y)) Eye.X+=StepX/Steps;
        else Velocity.X=0;
        if(LastLift::Walkable(Eye.X,Eye.Y+StepY/Steps)) Eye.Y+=StepY/Steps;
        else Velocity.Y=0;
    }
    const double Distance=FVector::Dist(Eye,Old);
    Gait += Distance/84.;
    const double Speed = Distance/(275.*FMath::Max(.0001,Dt));
    Drift = FMath::Vector2DInterpTo(Drift,FVector2D(
        FMath::Clamp(-MouseX.Delta(DX)/FMath::Max(.0001,Dt),-240.,240.)*.0032,
        FMath::Clamp(-MouseY.Delta(DY)/FMath::Max(.0001,Dt),-240.,240.)*.0028),Dt,16);
    View->SetActorLocationAndRotation(Eye+FVector(0,0,.29*Speed*(1.-Motion.Alpha())*FMath::Sin(Gait*2*PI)),Look);
}
