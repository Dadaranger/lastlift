#include "LiftMode.h"
#include "Camera/CameraActor.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundWaveProcedural.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, LastLift, "LastLift");

using LastLift::Phase;
namespace
{
    const FVector BoxHome(760, 0, 94);
    const FVector Grip(760, 0, 116);
    constexpr double LiftEdge = -260;
}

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

    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Paint = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto Block = [&](FVector Pos, FVector Size, FLinearColor Tint)
    {
        auto* Actor = GetWorld()->SpawnActor<AStaticMeshActor>();
        auto* Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetStaticMesh(Cube);
        Actor->SetActorLocation(Pos);
        Actor->SetActorScale3D(Size / 100.0);
        if (auto* Mat = Mesh->CreateDynamicMaterialInstance(0, Paint))
            Mat->SetVectorParameterValue(TEXT("Color"), Tint);
        return Actor;
    };
    const FLinearColor Wall(.23f,.30f,.34f), Dark(.045f,.055f,.065f);
    const FLinearColor Green(.08f,.85f,.46f), Orange(1,.18f,.015f);
    Block({250,0,-5},{1400,620,10},Dark);
    Block({250,0,305},{1400,620,10},Wall);
    Block({-455,0,150},{10,620,300},Wall);
    Block({955,0,150},{10,620,300},Wall);
    for (int Side : {-1,1})
    {
        Block({-50,Side*155.,150},{800,10,300},Wall);
        Block({650,Side*305.,150},{600,10,300},Wall);
        Block({350,Side*225.,150},{10,150,300},Wall);
        Block({-442,Side*105.,120},{10,12,240},Green);
        Block({-446,Side*50.,115},{5,98,230},Dark);
    }
    Block({-441,0,240},{10,218,12},Green);
    Block({LiftEdge,0,1},{12,300,2},Green);
    Block({760,0,40},{90,170,80},Wall);
    CaseActor = Block(BoxHome,{38,65,28},Orange);
    auto Attach = [&](AStaticMeshActor* Part)
    {
        Part->AttachToActor(CaseActor, FAttachmentTransformRules::KeepWorldTransform);
    };
    Attach(Block(Grip,{5,31,5},Dark));
    for (int Side : {-1,1})
        Attach(Block({760,Side*13.,112},{5,5,9},Dark));
    Glove = Block(Grip,{16,11,8},FLinearColor(.48f,.39f,.25f));
    Glove->SetActorHiddenInGame(true);

    for (double X : {-310.,100.,615.,875.})
    {
        auto* Light = GetWorld()->SpawnActor<APointLight>();
        auto* Component = CastChecked<UPointLightComponent>(Light->GetLightComponent());
        Component->SetMobility(EComponentMobility::Movable);
        Light->SetActorLocation({X,0,245});
        Component->SetAttenuationRadius(650);
        Component->SetIntensity(3200);
        if (X == 615) Lamp = Light;
    }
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
    CaseActor->SetActorLocation(BoxHome);
    Glove->SetActorHiddenInGame(true);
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
    if (Reset) RestartRound();
    if (Run.Ended()) return;
    const double Now = GetWorld()->GetTimeSeconds();
    float DX, DY;
    GetInputMouseDelta(DX,DY);
    Look.Yaw += DX*.14;
    Look.Pitch = FMath::Clamp(Look.Pitch + DY*.14,-82.,82.);
    const FVector Forward = FRotator(0,Look.Yaw,0).Vector();
    const FVector Right(-Forward.Y,Forward.X,0);
    FVector Move = Forward*(IsInputKeyDown(EKeys::W)-IsInputKeyDown(EKeys::S))
                 + Right*(IsInputKeyDown(EKeys::D)-IsInputKeyDown(EKeys::A));
    // Keep the viewer inside the corridor, room and in front of the desk.
    const FVector Previous = Eye;
    Eye += Move.GetSafeNormal() * (FMath::Min(Seconds,.05f)*275.);
    Eye.X = FMath::Clamp(Eye.X,-410.,687.);
    if (Eye.X < 380 && FMath::Abs(Previous.Y)>122) Eye.X = 380;
    const double HalfWidth = Eye.X < 380 ? 122. : 270.;
    Eye.Y = FMath::Clamp(Eye.Y,-HalfWidth,HalfWidth);
    View->SetActorLocationAndRotation(Eye,Look);
    InReach = FVector::Dist(Eye,Grip) <= 145;
    const Phase Before = Run.State;
    const bool HadCue = Run.Triggered;
    Run.Step(Now,InReach,Tap(EKeys::E),Eye.X <= LiftEdge);
    if (!HadCue && Run.Triggered) PlayCue();
    CastChecked<UPointLightComponent>(Lamp->GetLightComponent())->SetIntensity(
        Now-CueTime < .65 ? 1100.f : 3200.f);
    if (Before != Run.State)
    {
        const TCHAR* Events[] = {TEXT("cancel"),TEXT("press"),TEXT("miss"),
            TEXT("acquired"),TEXT("won"),TEXT("timeout")};
        Record(Events[static_cast<int>(Run.State)]);
    }

    Glove->SetActorHiddenInGame(!Run.Busy());
    if (Run.Busy())
    {
        const FVector Home = Eye + Look.RotateVector({43,22,-21});
        const double T = Now-Run.Pressed;
        FVector Hand;
        if (Run.Setup.Slips())
        {
            const FVector Miss = Grip + FVector(-2,25,-3);
            if (T < .55) Hand = FMath::Lerp(Home,Miss,T/.55);
            else if (T < .93) Hand = Miss;
            else Hand = FMath::Lerp(Miss,Grip,(T-.93)/.67);
        }
        else
        {
            const double Pause = Run.Setup.Rookie ? .16 : Run.Setup.Scared ? .09 : 0.;
            const double Delay = Run.Setup.Rookie && Run.Setup.Scared ? 0. : Pause;
            Hand = FMath::Lerp(Home,Grip,FMath::Max(0.,T-Delay)/(Run.Setup.Duration()-Delay));
        }
        Glove->SetActorLocation(Hand);
    }
    if (Run.State == Phase::Carry)
        CaseActor->SetActorLocationAndRotation(Eye + Forward*60 + Right*27 - FVector(0,0,56),
            FRotator(0,Look.Yaw,0));
    else if (Run.State == Phase::Lost) CaseActor->SetActorLocation(BoxHome);
}

void ALiftHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Player = Cast<ALiftPlayer>(GetOwningPlayerController());
    if (!Player || !Canvas) return;
    const auto& Run = Player->Run;
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float Scale = FMath::Clamp(H/660.f,1.f,2.f);
    const FLinearColor Mint(.33f,1,.70f);
    DrawRect({.015f,.025f,.04f,.86f},20,20,335*Scale,50*Scale);
    DrawText(FString::Printf(TEXT("LAST LIFT    /    %02d s    /    STORED  %02d"),
        FMath::Max(0,FMath::CeilToInt(60.0+Run.Start-GetWorld()->GetTimeSeconds())), Run.Bank),
        Mint,32,20+14*Scale,nullptr,Scale);
    FString Hint = TEXT("Find the orange case");
    if (Player->InReach) Hint = TEXT("[E]  Take case");
    if (Run.Busy()) Hint = TEXT("");
    if (Run.State == Phase::Carry) Hint = TEXT("Return to the green lift");
    if (Run.State == Phase::Won) Hint = TEXT("DELIVERED    /    [R] Restart");
    if (Run.State == Phase::Lost) Hint = TEXT("TIME UP    /    [R] Restart");
    DrawRect(FLinearColor::White,W/2-1,H/2-1,3,3);
    float TW, TH;
    GetTextSize(Hint,TW,TH,nullptr,Scale);
    if (!Hint.IsEmpty())
    {
        DrawRect({0,0,0,.72f},(W-TW)/2-16,H*.81f-10,TW+32,TH+20);
        DrawText(Hint,FLinearColor::White,(W-TW)/2,H*.81f,nullptr,Scale);
    }
    if (Player->DebugPanel)
        DrawText(FString::Printf(TEXT("F2 %s   F3 %s   F4 %s   F1 hide"),
            Run.Setup.Rookie ? TEXT("Rookie") : TEXT("Expert"),
            Run.Setup.Scared ? TEXT("Startled") : TEXT("Calm"),
            Run.Setup.VariantB ? TEXT("B") : TEXT("A")),FLinearColor::Yellow,32,
            30+55*Scale,nullptr,Scale);
}
