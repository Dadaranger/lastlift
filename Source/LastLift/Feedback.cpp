#include "LiftMode.h"
#include "ReportSound.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

void ALiftPlayer::ResetFeedback()
{
    Motion={};
    Contacts=0;
    bContact=false;
    for (auto& Mark:Marks) Mark->SetActorHiddenInGame(true);
    for (auto& Tail:Tails) if (IsValid(Tail)) Tail->Stop();
    Tails.Reset();
    View->GetCameraComponent()->SetFieldOfView(90);
    if (Reports.IsEmpty())
    {
        for (int I=0;I<6;++I)
        {
            auto& Samples=Reports.AddDefaulted_GetRef();
            Samples.SetNumUninitialized(LastLift::ReportSound::Count);
            LastLift::ReportSound::Render(Samples.GetData(),135+I*57,I>=3);
        }
    }
}

void ALiftPlayer::EmitReport()
{
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->NumChannels=1;
    Wave->SetSampleRate(LastLift::ReportSound::Rate);
    Wave->Duration=1.2f;
    const auto& PCM=Reports[(InAnnex()?3:0)+Motion.Shots%3];
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    Tails.RemoveAll([](const TObjectPtr<UAudioComponent>& A){return !IsValid(A)||!A->IsPlaying();});
    if (Tails.Num()>=6) { Tails[0]->Stop(); Tails.RemoveAt(0); }
    if (auto* Audio=UGameplayStatics::SpawnSound2D(this,Wave,.57f))
    {
        Tails.Add(Audio);
        Audio->FadeOut(1.2f,0);
    }
    FHitResult Hit;
    const FVector From=View->GetActorLocation();
    FCollisionQueryParams Params;
    if (Supplies.Packed)
    {
        TArray<AActor*> Parts;
        Kit->GetAttachedActors(Parts);
        Params.AddIgnoredActors(Parts);
        Params.AddIgnoredActor(Kit);
    }
    bContact=GetWorld()->LineTraceSingleByChannel(Hit,From,From+Look.Vector()*3000,ECC_Visibility,Params);
    if (bContact)
    {
        Contact=Hit.ImpactPoint+Hit.ImpactNormal*4;
        auto* Mark=Marks[Contacts++%Marks.Num()].Get();
        Mark->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        Mark->SetActorHiddenInGame(false);
        Mark->SetActorLocationAndRotation(Hit.ImpactPoint+Hit.ImpactNormal*.18,FRotationMatrix::MakeFromZ(Hit.ImpactNormal).Rotator());
        if (Hit.GetActor() && (Hit.GetActor()==CaseActor || Hit.GetActor()->IsAttachedTo(CaseActor)
            || Hit.GetActor()==Kit || Hit.GetActor()->IsAttachedTo(Kit)
            || Hit.GetActor()==DoorLeft || Hit.GetActor()==DoorRight
            || Hit.GetActor()->IsAttachedTo(DoorLeft) || Hit.GetActor()->IsAttachedTo(DoorRight)))
            Mark->AttachToActor(Hit.GetActor(),FAttachmentTransformRules::KeepWorldTransform);
    }
    Record(TEXT("shot"));
}

void ALiftPlayer::UpdateFeedback()
{
    const double Flash=Motion.Flash();
    const FVector Source=Sidearm->GetActorLocation()+Sidearm->GetActorQuat().RotateVector(FVector(19,0,6.7));
    Spark->SetActorHiddenInGame(Flash<=0);
    if (Flash>0)
    {
        Spark->SetActorLocationAndRotation(Source,Sidearm->GetActorQuat());
        Spark->SetActorScale3D(FVector(.087,.045,.045)*Flash);
        BurstLight->SetActorLocation(Source);
        if (bContact) ContactLight->SetActorLocation(Contact);
    }
    CastChecked<UPointLightComponent>(BurstLight->GetLightComponent())->SetIntensity(Flash*360.f);
    CastChecked<UPointLightComponent>(ContactLight->GetLightComponent())->SetIntensity(bContact?Flash*140.f:0.f);
    const double Z=Motion.Alpha();
    View->GetCameraComponent()->SetFieldOfView(90.-22.*Z+.64*Motion.Pulse());
    View->SetActorRotation(Look+FRotator(1.16*Motion.Pulse(),0,.28*Motion.Pulse()));
    UpdateBody();
}
