#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Round.h"
#include "Shift.h"
#include "Rail.h"
#include "Annex.h"
#include "MouseLook.h"
#include "ViewMotion.h"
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
    LastLift::Shift Shift;
    LastLift::Rail Rail;
    bool OnRail=false;
    int RailSeed=0;
    bool NearDisk=false, MapOpen=false, Warned=false, HasKit=false;
    bool SlowWalk=false, Inverted=false;
    bool TorchOn=false;
    FVector LocationOnMap() const { return Eye; }
    double Heading() const { return Look.Yaw; }
    LastLift::ViewMotion Motion;
    LastLift::MouseLook MouseX, MouseY;
    double ShowSensitivityUntil = 0;
    float IntroProgress = 0;
    bool DebugPanel = false;
    LastLift::Salvage Supplies;
    bool NearKit = false;
    bool InAnnex() const { return Eye.Y > (Eye.X < 350 ? 150 : 300); }
    bool InReach = false;

private:
    void SaveWallet();
    void Radio(int Index);
    UPROPERTY() TArray<TObjectPtr<class USoundWave>> Lines;
    UPROPERTY() TObjectPtr<class UAudioComponent> Broadcast;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> Cipher;
    UPROPERTY() TObjectPtr<class APointLight> DiskGlow;
    UPROPERTY() TObjectPtr<class USpotLightComponent> Torch;
    UPROPERTY() TArray<TObjectPtr<class APointLight>> Mains;
    UPROPERTY() TArray<TObjectPtr<class APointLight>> Guides;
    void CreateRoom();
    void AnimateRail(double Time);
    UPROPERTY() TObjectPtr<class AStaticMeshActor> Shuttle;
    UPROPERTY() TArray<TObjectPtr<class AStaticMeshActor>> TrainDoors;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> Courier;
    UPROPERTY() TArray<TObjectPtr<class AStaticMeshActor>> Capsules;
    UPROPERTY() TObjectPtr<class APointLight> Beacon;
    UPROPERTY() TObjectPtr<class APointLight> Headlight;
    void CreateBody();
    void UpdateBody();
    void EmitReport();
    void ResetFeedback();
    void UpdateFeedback();
    TArray<TArray<int16>> Reports;
    UPROPERTY() TObjectPtr<class ACharacter> Body;
    UPROPERTY() TObjectPtr<class APointLight> BurstLight;
    UPROPERTY() TObjectPtr<class APointLight> ContactLight;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> Spark;
    UPROPERTY() TArray<TObjectPtr<class AStaticMeshActor>> Marks;
    UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> Tails;
    int Contacts = 0;
    FVector Contact = FVector::ZeroVector;
    bool bContact = false;
    void Present(double Now);
    void MoveCamera(float Seconds, float Ahead, float Strafe, float DX, float DY);
#if !UE_BUILD_SHIPPING
    bool bSmoke = false;
    int SmokeCycle = 0;
    bool bCapturedAim = false;
    bool bSawMiss = false;
    int RouteNode = 0, RailNode=0;
    int CaptureStage = 0;
    bool AutoDownload=false, SawBoard=false, SawChart=false;
    void DriveSmoke(float& Ahead, bool& Press);
#endif
    FVector Eye;
    FVector Velocity = FVector::ZeroVector;
    FVector2D Drift = FVector2D::ZeroVector;
    double Gait = 0, LastStep = 0;
    void Soundscape();
    void CreateHands();
    void PoseGlove(double Curl);
    TArray<FTransform> Relaxed, Closed, IndexClosed;
    FTransform PalmFrame;
    UPROPERTY() TObjectPtr<class UPoseableMeshComponent> HandMesh;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Cloth;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> Sidearm;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> Kit;
    UPROPERTY() TObjectPtr<class APointLight> Emergency;
    UPROPERTY() TObjectPtr<class USoundWaveProcedural> Ambience;
    UPROPERTY() TObjectPtr<class UAudioComponent> Vent;
    int64 AudioIndex = 0;
    FRandomStream Noise{830};
    float Wind = 0;
    FRotator Look;
    double CueTime = -10;
    UPROPERTY() TObjectPtr<class ACameraActor> View;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> CaseActor;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> Lid;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> Handle;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> DoorLeft;
    UPROPERTY() TObjectPtr<class AStaticMeshActor> DoorRight;
    UPROPERTY() TObjectPtr<class APointLight> Cabin;
    void AnimateDepot(double Now,bool Holding);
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
private:
    UPROPERTY() TObjectPtr<class UFont> DisplayFont;
};
