#include "LiftMode.h"
#include "ProceduralMeshComponent.h"

// A palm and five joint chains. Each joint drives a shared elliptical ring,
// so the skin stays closed across the knuckles as the fingers bend.
void ALiftPlayer::PoseGlove(double Curl)
{
    const bool Grasp = Run.Busy() || Run.State==LastLift::Phase::Carry || Run.State==LastLift::Phase::Won;
    if (Curl == LastCurl && LastGrasp == Grasp) return;
    LastGrasp=Grasp;
    TArray<FVector> V,N;
    TArray<int32> Indices;
    constexpr int Sides=16;
    auto Ring = [&](FVector P,FRotator Bone,double Width,double Height,bool First=false)
    {
        int Start=V.Num();
        for (int J=0; J<Sides; ++J)
        {
            double A=2*PI*J/Sides;
            double Y=FMath::Cos(A), Z=FMath::Sin(A);
            V.Add(P+Bone.RotateVector(FVector(0,Width*Y,Height*Z)));
            N.Add(Bone.RotateVector(FVector(0,Y/Width,Z/Height)).GetSafeNormal());
            if (First || LastCurl>=0) continue;
            int A0=Start+J,B0=Start+(J+1)%Sides;
            Indices.Append({A0-Sides,A0,B0,B0,B0-Sides,A0-Sides});
        }
    };
    Ring({-8,0,0},{0,0,0},4.4,4,true);
    Ring({-4,0,0},{0,0,0},4.5,3.35);
    Ring({-.5,0,0},{0,0,0},5.32,3.08);
    Ring({3,0,0},{0,0,0},5.14,2.5);
    Ring({5,0,-.35},{-12,0,0},4.78,1.86);
    Ring({5.4,0,-.35},{-12,0,0},4.3,.06);
    const bool Resting = !Grasp;
    for (int Finger=0;Finger<5;++Finger)
    {
        const bool Thumb=Finger==4;
        FVector Joint=Thumb ? FVector(-2,Resting ? -1.55 : -3.3,-.83) : FVector(3.9,2.39*Finger-3.58,-.12);
        const double Lengths[]={.97,1.05,1.,.82,1.1};
        const double Size=Lengths[Finger];
        const double R=Thumb ? 1.69 : 1.28*FMath::Sqrt(Size);
        Ring(Joint,{0,0,0},R,R,true);
        FRotator Bone=FRotator::ZeroRotator;
        for (int K=0;K<3;++K)
        {
            const double Bend[]={37,78,47};
            Bone.Pitch-=Thumb ? (K==0 ? 43 : (Resting ? -8 : 16)) : 6+Curl*Bend[K];
            Bone.Yaw=Thumb ? (Resting ? 12.+K*8. : -45+K*(28+15*Curl)) : (Finger-1.5)*4*(1-Curl);
            Joint+=Bone.Vector()*(Size*(K==0 ? 3.75 : K==1 ? 2.62 : 1.86));
            Ring(Joint,Bone,R*(1-K*.09),R*(1-K*.1));
        }
        Ring(Joint+Bone.Vector()*.62,Bone,R*.64,R*.62);
        Ring(Joint+Bone.Vector()*1.04,Bone,.04,.04);
    }
    if (LastCurl<0) Skin->CreateMeshSection(0,V,Indices,N,{},{},{},false);
    else Skin->UpdateMeshSection(0,V,N,{},{},{});
    LastCurl=Curl;
}
