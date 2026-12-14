#include "LiftMode.h"
#include "PilotLayout.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Camera/CameraActor.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundWaveProcedural.h"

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

    CreateRoom();
#if !UE_BUILD_SHIPPING
    bSmoke = FParse::Param(FCommandLine::Get(), TEXT("LastLiftSmoke"));
#endif
    RestartRound();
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
    CueTime = -10;
    Eye = {0,0,165};
    Look = FRotator(-6,0,0);
    Run.Reset(GetWorld()->GetTimeSeconds());
    InReach = false;
    View->SetActorLocationAndRotation(Eye,Look);
    Present(Run.Start);
    Record(TEXT("reset"));
}

void ALiftPlayer::PlayCue()
{
    CueTime = GetWorld()->GetTimeSeconds();
    auto* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->NumChannels = 1;
    Wave->SetSampleRate(24000);
    Wave->Duration = 0.5f;
    TArray<int16> Samples;
    for (int i=0; i<12000; ++i)
    {
        const float T = i / 24000.f;
        Samples.Add(int16(4200.f * FMath::Exp(-11.f*T) *
            (FMath::Sin(2830.f*T) + FMath::Sin(6210.f*T))));
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num()*sizeof(int16));
    Cue = UGameplayStatics::SpawnSound2D(this, Wave);
    if (Cue) Cue->FadeOut(.5f,0);
    Record(TEXT("cue"));
}

void ALiftPlayer::PlayerTick(float Seconds)
{
    Super::PlayerTick(Seconds);
    if (!View) return;
    auto Tap = [this](FKey Key){ return WasInputKeyJustPressed(Key); };
    if (Tap(EKeys::Escape))
        UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
    if (Tap(EKeys::F1)) DebugPanel = !DebugPanel;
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
    float DX = 0, DY = 0;
    GetInputMouseDelta(DX,DY);
    MoveCamera(Seconds,Ahead,Strafe,DX,DY);
    InReach = FVector::Dist(Eye,Grip) <= 145;
    const Phase Before = Run.State;
    const bool HadCue = Run.Triggered;
    Run.Step(Now,InReach,Press,Eye.X <= LiftEdge);
    if (!HadCue && Run.Triggered) PlayCue();
    if (Before != Run.State)
    {
        const TCHAR* Events[] = {TEXT("cancel"),TEXT("press"),TEXT("miss"),
            TEXT("acquired"),TEXT("won"),TEXT("timeout")};
        Record(Events[static_cast<int>(Run.State)]);
    }

    Present(Now);
}

void ALiftPlayer::MoveCamera(float Seconds, float Ahead, float Strafe, float DX, float DY)
{
    Look.Yaw += DX*.14;
    Look.Pitch = FMath::Clamp(Look.Pitch + DY*.14,-82.,82.);
    const FVector Forward = FRotator(0,Look.Yaw,0).Vector();
    const FVector Right(-Forward.Y,Forward.X,0);
    const FVector Move = Forward*Ahead + Right*Strafe;
    // Keep the viewer inside the corridor, room and in front of the desk.
    const FVector Previous = Eye;
    Eye += Move.GetSafeNormal() * (FMath::Min(Seconds,.05f)*275.);
    Eye.X = FMath::Clamp(Eye.X,-410.,687.);
    if (Eye.X < 380 && FMath::Abs(Previous.Y)>122) Eye.X = 380;
    const double HalfWidth = Eye.X < 380 ? 122. : 270.;
    Eye.Y = FMath::Clamp(Eye.Y,-HalfWidth,HalfWidth);
    View->SetActorLocationAndRotation(Eye,Look);
}
