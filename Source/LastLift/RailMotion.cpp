#include "LiftMode.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMeshActor.h"

void ALiftPlayer::AnimateRail(double Time)
{
    for(int I=0; I<3; ++I)
        Capsules[I]->GetRootComponent()->SetVisibility(Rail.Available(I),true);
    const double Arrive=LastLift::Conditions::Ease(Rail.Called/8.);
    const FVector Train(-300.-5300.*(1.-Arrive),-1980,125);
    Shuttle->SetActorLocation(Train);
    const double Open=LastLift::Conditions::Ease((Rail.Called-7.1)/.9);
    for(int I=0; I<TrainDoors.Num(); ++I)
        TrainDoors[I]->SetActorLocation(Train+FVector(-600+(I ? 1. : -1.)*(43+89*Open),200,-12));
    Headlight->SetActorLocation(Train+FVector(990,278,13));
    CastChecked<UPointLightComponent>(Headlight->GetLightComponent())->SetIntensity(1850.*Arrive);
    const double Approach=LastLift::Conditions::Ease(1.-Rail.UntilPickup()/16.);
    const double Bay=Rail.Target<0 ? 2700. : Rail.Bay(Rail.Target);
    const FVector Goal(Bay+110.*FMath::Cos(Time*1.45)*(1.-Approach),
        -1220.-(1.-Approach)*257.,226.+(1.-Approach)*85.+FMath::Sin(3.*Time)*7.);
    const FVector P=Rail.Clock<=.1 ? Goal : FMath::VInterpConstantTo(Courier->GetActorLocation(),Goal,
        GetWorld()->GetDeltaSeconds(),415.);
    Courier->SetActorLocationAndRotation(P,FRotator(3.*FMath::Cos(Time*2.),16.*FMath::Sin(Time),4.*FMath::Cos(Time)));
    Beacon->SetActorLocation(P+FVector(0,28,-40));
    CastChecked<UPointLightComponent>(Beacon->GetLightComponent())->SetIntensity(380.+230.*FMath::Sin(8.*Time));
}
