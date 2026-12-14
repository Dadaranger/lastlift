#include "BodyDriver.h"
#include "LiftMode.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Animation/AnimInstance.h"
#include "Materials/MaterialInstanceDynamic.h"

void ALiftPlayer::CreateBody()
{
    auto* Manny=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
    auto* Blueprint=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));
    if (!Manny || !Blueprint) { UE_LOG(LogTemp,Error,TEXT("Run Tools/Body.ps1 before building")); return; }
    Body=GetWorld()->SpawnActor<ALiftBody>();
    Body->SetActorEnableCollision(false);
    Body->GetCharacterMovement()->SetComponentTickEnabled(false);
    auto* Mesh=Body->GetMesh();
    Mesh->SetSkeletalMeshAsset(Manny);
    Mesh->SetRelativeRotation(FRotator(0,-90,0));
    Mesh->SetCastShadow(false);
    Mesh->SetAnimInstanceClass(Blueprint);
    Mesh->HideBoneByName(TEXT("spine_03"),PBO_None);
    auto* Fabric=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_Weave.M_Weave"));
    for (int I=0;Fabric && I<Mesh->GetNumMaterials();++I)
    {
        auto* Mat=UMaterialInstanceDynamic::Create(Fabric,Mesh);
        Mat->SetVectorParameterValue(TEXT("Color"),I==0 ? FLinearColor(.09f,.10f,.081f) : FLinearColor(.027f,.032f,.035f));
        Mesh->SetMaterial(I,Mat);
    }
    UE_LOG(LogTemp,Display,TEXT("LastLift animated body %s"),*GetNameSafe(Mesh->GetAnimInstance()));
}

void ALiftPlayer::UpdateBody()
{
    if (!Body) return;
    const FRotator Facing(0,Look.Yaw,0);
    Body->SetActorLocationAndRotation(Eye-FVector(0,0,165)-Facing.Vector()*24.,Facing);
    CastChecked<UBodyDrive>(Body->GetCharacterMovement())->Sample(Velocity);
}
