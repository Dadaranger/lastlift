#include "LiftMode.h"
#include "PilotLayout.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

using namespace LastLift::Layout;

void ALiftPlayer::CreateRoom()
{
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Paint = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    checkf(Cube && Paint, TEXT("Missing cooked /Engine/BasicShapes assets"));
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
    const FLinearColor Leather(.26f,.22f,.15f);
    for (int Finger=0; Finger<4; ++Finger)
    {
        auto* Tip = Block(Grip+FVector(8.,Finger*2.7-4.,-2.),{6,2.3,6},Leather);
        Tip->AttachToActor(Glove,FAttachmentTransformRules::KeepWorldTransform);
    }
    auto* Cuff = Block(Grip-FVector(10,0,0),{6,13,10},Dark);
    Cuff->AttachToActor(Glove,FAttachmentTransformRules::KeepWorldTransform);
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
}

void ALiftPlayer::Present(double Now)
{
    const bool Holding = Run.State == LastLift::Phase::Carry || Run.State == LastLift::Phase::Won;
    Glove->GetStaticMeshComponent()->SetVisibility(Run.Busy(),true);
    Glove->SetActorHiddenInGame(!Run.Busy());
    if (Run.Busy())
    {
        const FVector Home = Eye + Look.RotateVector(FVector(43,22,-21));
        const auto Pose = Run.Setup.Sample(Now-Run.Pressed);
        const FVector Hand = FMath::Lerp(Home,Grip,Pose.Reach)
            + FVector(-2,25,-3)*Pose.Offset + FVector(0,0,12*Pose.Reach*(1-Pose.Reach));
        Glove->SetActorLocationAndRotation(Hand,FRotator(0,Look.Yaw*(1-Pose.Reach),0));
    }
    if (Holding)
    {
        const FVector Forward = FRotator(0,Look.Yaw,0).Vector();
        const FVector Right(-Forward.Y,Forward.X,0);
        CaseActor->SetActorLocationAndRotation(Eye + Forward*60 + Right*27 - FVector(0,0,56),
            FRotator(0,Look.Yaw,0));
    }
    else CaseActor->SetActorLocationAndRotation(BoxHome,FRotator::ZeroRotator);
    CastChecked<UPointLightComponent>(Lamp->GetLightComponent())->SetIntensity(
        Now-CueTime < .65 ? 1100.f : 3200.f);
}
