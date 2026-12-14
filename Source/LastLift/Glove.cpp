#include "LiftMode.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Animation/AnimSequence.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
UMaterialInstanceDynamic* Dyed(UObject* Outer,const TCHAR* Path,FLinearColor Color)
{
    auto* M=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,Path),Outer);
    M->SetVectorParameterValue(TEXT("Color"),Color);
    return M;
}

// A continuous fabric surface. Each ring follows the elbow-to-wrist axis.
void MakeSleeve(UProceduralMeshComponent* Mesh)
{
    constexpr int Sides=48, Rows=58;
    TArray<FVector> V,N;
    TArray<FVector2D> UV;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Tris;
    for(int Row=0;Row<=Rows;++Row)
    {
        double U=double(Row)/Rows;
        for(int J=0;J<=Sides;++J)
        {
            double A=2*PI*J/Sides;
            const double Fold=U*34.+1.3*FMath::Sin(A*2.+U*6.)+.5*FMath::Cos(3*A);
            const double R=(.57-.12*U+.032*FMath::Sin(3*A+U*4.)+
                (.043+.034*U)*FMath::Sin(Fold)+.017*FMath::Sin(1.97*Fold))*
                (1.-.93*LastLift::Conditions::Ease((U-.83)/.17));
            V.Add({100*(U-.5),100*R*FMath::Cos(A),100*R*FMath::Sin(A)});
            UV.Add({1.12*U,1.55*J/Sides});
        }
    }
    for(int Row=0;Row<=Rows;++Row)
        for(int J=0;J<=Sides;++J)
        {
            int I=Row*(Sides+1)+J;
            auto X=(V[I+(Row<Rows?Sides+1:0)]-V[I-(Row?Sides+1:0)]).GetSafeNormal();
            auto Y=V[I+(J<Sides?1:1-Sides)]-V[I+(J?-1:Sides-1)];
            N.Add(FVector::CrossProduct(Y,X).GetSafeNormal());
            Tangents.Emplace(X,true);
            if (J<Sides && Row<Rows)
                Tris.Append({I,I+Sides+1,I+Sides+2,I,I+Sides+2,I+1});
        }
    Mesh->CreateMeshSection(0,V,Tris,N,UV,{},Tangents,false);
}
}

void ALiftPlayer::CreateHands()
{
    auto* Model=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/XRMannequins/Meshes/SKM_MannyXR_right.SKM_MannyXR_right"));
    check(Model);
    HandMesh=NewObject<UPoseableMeshComponent>(Glove);
    HandMesh->SetSkinnedAssetAndUpdate(Model);
    HandMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HandMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    HandMesh->RegisterComponent();
    auto* Leather=Dyed(HandMesh,TEXT("/Game/Foundry/Depot/M_fabric_leather_01.M_fabric_leather_01"),{.095f,.097f,.086f});
    for (int I=0;I<HandMesh->GetNumMaterials();++I) HandMesh->SetMaterial(I,Leather);

    // Sample the template once. Runtime posing blends the local bone transforms.
    auto* Reader=NewObject<USkeletalMeshComponent>(Glove);
    Reader->SetSkeletalMeshAsset(Model);
    Reader->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Reader->SetVisibility(false);
    Reader->RegisterComponent();
    Reader->SetForcedLOD(1);
    const auto Read=[&](const TCHAR* Tag)
    {
        const FString Name=FString::Printf(TEXT("A_MannequinsXR_%s_Right"),Tag);
        auto* Clip=LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/XRMannequins/Animations/%s.%s"),*Name,*Name));
        check(Clip);
        Reader->PlayAnimation(Clip,false);
        Reader->SetPosition(Clip->GetPlayLength(),false);
        Reader->TickAnimation(0,false);
        Reader->RefreshBoneTransforms();
        return Reader->GetBoneSpaceTransforms();
    };
    Relaxed=Read(TEXT("Idle"));
    Closed=Read(TEXT("Grasp"));
    IndexClosed=Read(TEXT("IndexCurl"));
    Reader->DestroyComponent();
    const auto& Ref=Model->GetRefSkeleton();
    const auto Bone=[&](const TCHAR* Name){
        int I=Ref.FindBoneIndex(Name);
        check(I>=0);
        FTransform T=Relaxed[I];
        while ((I=Ref.GetParentIndex(I))>=0) T=T*Relaxed[I];
        return T.GetLocation();
    };
    const FVector Wrist=Bone(TEXT("hand_r"));
    const FVector Forward=Bone(TEXT("middle_01_r"))-Wrist;
    const FVector Across=Bone(TEXT("pinky_01_r"))-Bone(TEXT("index_01_r"));
    PalmFrame=FTransform(FRotationMatrix::MakeFromXY(Forward,Across).ToQuat(),Wrist).Inverse();
    UE_LOG(LogTemp,Display,TEXT("LastLift XR hand bones=%d span=%.2f"),Relaxed.Num(),Forward.Size());

    // The actor's transform controls the procedural sleeve. Only its fabric is visible.
    Sleeve->GetStaticMeshComponent()->SetVisibility(false);
    Cloth=NewObject<UProceduralMeshComponent>(Sleeve);
    Cloth->SetupAttachment(Sleeve->GetRootComponent());
    Cloth->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Cloth->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    Cloth->SetMaterial(0,Dyed(Cloth,TEXT("/Game/Foundry/Depot/M_denim_fabric_04.M_denim_fabric_04"),{.078f,.092f,.071f}));
    Cloth->RegisterComponent();
    MakeSleeve(Cloth);
}

void ALiftPlayer::PoseGlove(double Curl)
{
    const auto& Ref=HandMesh->GetSkinnedAsset()->GetRefSkeleton();
    auto& Bones=HandMesh->BoneSpaceTransforms;
    check(Bones.Num()==Relaxed.Num() && Bones.Num()==Closed.Num() && Bones.Num()==IndexClosed.Num());
    for(int I=0;I<Bones.Num();++I)
    {
        const bool Index=Ref.GetBoneName(I).ToString().StartsWith(TEXT("index_"));
        const double Blend=Index && Run.State==LastLift::Phase::Ready ? .79+.19*Motion.Flash() : Curl;
        Bones[I].Blend(Relaxed[I],Index ? IndexClosed[I] : Closed[I],Blend);
    }
    HandMesh->MarkRefreshTransformDirty();
    const FQuat Orientation=Glove->GetActorQuat();
    const FVector Wrist=Glove->GetActorLocation()-Orientation.GetForwardVector()*6.;
    HandMesh->SetWorldTransform(PalmFrame*FTransform(Orientation,Wrist));
}
