#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Round.h"
#include "MouseLook.h"
#include "LiftMode.generated.h"

UCLASS()
class ALiftMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ALiftMode();
};

UCLASS()
class ALiftPlayer : public APlayerController
{
    GENERATED_BODY()
public:
    ALiftPlayer();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float Seconds) override;
    LastLift::Round Run;
    LastLift::MouseLook MouseX, MouseY;
    double ShowSensitivityUntil = 0;
    float IntroProgress = 0;
    bool DebugPanel = false;
    bool InReach = false;

private:
    void CreateRoom();
    void Present(double Now);
    void MoveCamera(float Seconds, float Ahead, float Strafe, float DX, float DY);
#if !UE_BUILD_SHIPPING
    bool bSmoke = false;
    int SmokeCycle = 0;
    bool bSawMiss = false;
    int CaptureStage = 0;
    void DriveSmoke(float& Ahead, bool& Press);
#endif
    FVector Eye;
    FRotator Look;
    double CueTime = -10;
    UPROPERTY() TObjectPtr<class ACameraActor> View;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> CaseActor;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> Glove;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> Sleeve;
    UPROPERTY() TObjectPtr<class APointLight> Lamp;
    UPROPERTY() TObjectPtr<class UAudioComponent> Cue;
    void RestartRound();
    void PlayCue(LastLift::Phase Event);
    void Record(const TCHAR* Event);
};

UCLASS()
class ALiftHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
