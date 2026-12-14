#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BodyDriver.generated.h"

// Supply animation data without giving a second movement simulation control of the view.
UCLASS()
class UBodyDrive : public UCharacterMovementComponent
{
    GENERATED_BODY()
public:
    void Sample(FVector V)
    {
        Velocity=V;
        Acceleration=V.GetSafeNormal()*MaxAcceleration;
        UpdateComponentVelocity();
    }
};

UCLASS()
class ALiftBody : public ACharacter
{
    GENERATED_BODY()
public:
    ALiftBody(const FObjectInitializer& Init)
        : Super(Init.SetDefaultSubobjectClass<UBodyDrive>(ACharacter::CharacterMovementComponentName)) {}
};
