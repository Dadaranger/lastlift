#include "LiftMode.h"
#include "PilotLayout.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

using namespace LastLift::Layout;

namespace
{
using Color = FLinearColor;
const Color Steel(.13f,.16f,.17f), Edge(.32f,.35f,.34f), Ink(.016f,.024f,.029f);
const Color Teal(.035f,.115f,.13f), Paint(.30f,.33f,.30f), Rubber(.009f,.012f,.015f);
const Color Paper(.66f,.59f,.41f), Rust(.34f,.085f,.026f), Safety(.94f,.39f,.037f);
const Color Orange(.82f,.135f,.012f), Mint(.16f,.9f,.52f), White(.85f,.86f,.78f);

// Reuse a single material per finish. Only the case and hand need moving parts.
struct FWorkshop
{
    UWorld* World;
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    UStaticMesh* Pipe = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    TMap<FColor,UMaterialInstanceDynamic*> Materials;
    AStaticMeshActor* Parent = nullptr;
    explicit FWorkshop(UWorld* InWorld) : World(InWorld) { check(Cube && Ball && Pipe && Base); }

    AStaticMeshActor* Part(FVector P,FVector S,Color C,FRotator R = FRotator::ZeroRotator,UStaticMesh* Shape = nullptr)
    {
        auto* Actor = World->SpawnActor<AStaticMeshActor>();
        auto* Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetStaticMesh(Shape ? Shape : Cube);
        auto*& Surface = Materials.FindOrAdd(C.ToFColorSRGB());
        if (!Surface)
        {
            Surface = UMaterialInstanceDynamic::Create(Base,World);
            Surface->SetVectorParameterValue(TEXT("Color"),C);
        }
        Mesh->SetMaterial(0,Surface);
        Actor->SetActorLocationAndRotation(P,R);
        Actor->SetActorScale3D(S/100.);
        if (Parent) Actor->AttachToActor(Parent,FAttachmentTransformRules::KeepWorldTransform);
        return Actor;
    }
    void Mark(FVector P,const TCHAR* Text,float Height,Color C,double Yaw=180)
    {
        auto* Sign = World->SpawnActor<AActor>();
        auto* Label = NewObject<UTextRenderComponent>(Sign);
        Sign->SetRootComponent(Label);
        Label->SetHorizontalAlignment(EHTA_Center);
        Label->SetVerticalAlignment(EVRTA_TextCenter);
        Label->SetWorldSize(Height);
        Label->SetTextRenderColor(C.ToFColorSRGB());
        Label->SetText(FText::FromString(Text));
        Label->SetCastShadow(false);
        Label->RegisterComponent();
        Sign->SetActorLocationAndRotation(P,FRotator(0,Yaw,0));
        if (Parent) Sign->AttachToActor(Parent,FAttachmentTransformRules::KeepWorldTransform);
    }
    APointLight* Light(FVector P,Color Tint,float Power,float Radius,bool Shadows=false)
    {
        auto* Actor = World->SpawnActor<APointLight>();
        auto* L = CastChecked<UPointLightComponent>(Actor->GetLightComponent());
        L->SetMobility(EComponentMobility::Movable);
        Actor->SetActorLocation(P);
        L->SetAttenuationRadius(Radius);
        L->SetLightColor(Tint);
        L->SetIntensity(Power);
        L->SetSourceRadius(12);
        L->SetCastShadows(Shadows);
        return Actor;
    }

    void Corridor()
    {
        Part({250,0,-6},{1400,620,10},Rubber);
        Part({250,0,305},{1400,620,10},Ink);
        Part({-455,0,150},{10,620,300},Ink);
        Part({955,0,150},{10,620,300},Teal);
        FRandomStream Random(71);
        for (int Row=0; Row<14; ++Row)
            for (int Col=-3; Col<3; ++Col)
            {
                if (Row<8 && (Col < -2 || Col > 1)) continue;
                Part({-400.+Row*100,50.+Col*100,-.5},{99.3,99.3,1},Steel*Random.FRandRange(.65f,1.f));
            }
        for (double Side : {-1.,1.})
        {
            Part({-50,Side*155,150},{800,10,300},Paint);
            Part({650,Side*305,150},{600,10,300},Paint);
            Part({350,Side*225,150},{10,150,300},Teal);
            Part({-50,Side*149,54},{800,2,108},Teal);
            Part({-50,Side*148,116},{800,1,4},Safety);
            Part({-50,Side*146,12},{800,7,24},Ink);
            Part({-50,Side*136,87},{6,6,800},Edge,{90,0,0},Pipe);
            Part({-50,Side*82,.12},{790,4,.2},Safety);
            Part({-50,Side*91,.12},{790,1,.2},Paper);
            Part({250,Side*105,266},{14,14,1370},Rust,{90,0,0},Pipe);
            Part({250,Side*128,266},{10,10,1370},Steel,{90,0,0},Pipe);
            for (double X : {-358.,-126.,106.,338.})
            {
                Part({X,Side*143,132},{16,14,264},Ink);
                Part({X,Side*134,132},{10,5,264},Steel);
                Part({X,Side*130,126},{8,3,29},Safety);
                Part({X,Side*130,177},{6,3,31},White);
                Part({X,Side*105,266},{17,17,8},Ink,{90,0,0},Pipe);
                if (Side > 0) Part({X,0,284},{18,300,10},Steel);
            }
            Mark({-5,Side*147,172},TEXT("B  /  07"),34,Ink,-90*Side);
            for (int J=0; J<5; ++J)
                Part({-245.+J*135,Side*117,.2},{44,10,.25},Paper,{0,Side*30,0});
        }
        for (double X : {-210.,25.,252.,568.,820.})
        {
            Part({X,0,292},{86,30,12},Rubber);
            for (double Y : {-7.,7.}) Part({X,Y,285},{77,5,3},White);
        }
        Part({346,0,256},{28,287,47},Ink);
        Part({330,0,235},{2,286,4},Safety);
        Mark({330,0,260},TEXT("07     /     DISPATCH"),23,White);
        Light({-118,26,224},{.37f,.65f,1},840,390,true);
        Light({169,-22,226},{.55f,.8f,1},1100,390,true);
        Light({315,0,216},{1,.70f,.34f},260,176);
    }

    void Lift()
    {
        for (double Side : {-1.,1.})
        {
            Part({-442,Side*112,118},{16,22,236},Steel);
            Part({-431,Side*110,135},{5,5,170},Mint);
            Part({-445,Side*50,110},{8,99,220},Teal);
            Part({-439,Side*4,110},{3,5,220},Ink);
            Part({-438,Side*48,38},{5,80,45},Steel);
            for (int N=0; N<9; ++N)
                Part({-431,Side*122,20.+N*22},{3,18,9},Safety,{0,0,35*Side});
            for (int N=0; N<4; ++N)
                Part({-438,Side*52,171.+N*6},{4,52,3},Ink);
            Light({-402,Side*102,151},Mint,340,174);
        }
        Part({-436,0,244},{22,245,42},Ink);
        Mark({-422,0,244},TEXT("LIFT    /    01"),29,Mint,0);
        Mark({-433,55,119},TEXT("01"),42,White,0);
        Part({LiftEdge,0,1},{16,297,2},Ink);
        for (int J=-8;J<=8;J++) Part({LiftEdge,17.*J,2.1},{15,9,.25},Safety,{0,24,0});
        Part({LiftEdge+12,0,.2},{5,289,.3},Mint);
        Light({-318,0,192},{.45f,1,.71f},1200,335,true);
    }

    void Files()
    {
        FRandomStream R(402);
        for (double Side : {-1.,1.})
        {
            const double Y=Side*191;
            for (double D : {-78.,78.})
                Part({862,Y+D,118},{7,6,236},Steel);
            for (int Row=0; Row<5; ++Row)
            {
                const double Z=14.+Row*50;
                Part({896,Y,Z},{78,164,5},Ink);
                Part({856,Y,Z},{3,164,4},Rust);
                for (int Col=0; Col<3; ++Col)
                {
                    if (R.FRand()<.20f) continue;
                    const double CY=Y-50+50*Col;
                    const double Face=R.FRandRange(861,875);
                    Color Card=R.FRand()<.27f ? Teal : Paper*R.FRandRange(.36f,.77f);
                    Part({Face+29,CY,Z+20},{58,45,35},Card);
                    Part({Face+29,CY,Z+37},{60,47,6},Card*1.26f);
                    Part({Face-.6,CY,Z+25},{1,14,4},Ink);
                    Part({Face-.7,CY,Z+13},{1,25,10},White);
                    Part({Face-1.3,CY,Z+14},{.6,18,1.4},Steel);
                }
            }
            Part({943,Side*64,143},{9,115,258},Paint);
            for (int N=0;N<5;++N)
                Part({931,Side*(92+N*7),142},{5,5,280},Steel,FRotator::ZeroRotator,Pipe);
        }
        Part({935,0,164},{10,162,178},Teal);
        Part({929,0,114},{2,150,4},Safety);
        Mark({928,0,181},TEXT("07"),95,Paper);
        Mark({928,0,238},TEXT("LOGISTICS    /    ARCHIVE"),11,White);
        Mark({928,0,98},TEXT("SECTOR    B"),16,Paper);
        Light({866,0,196},{.36f,.73f,1},410,228);
        Light({735,-166,178},{1,.66f,.37f},365,245);
        Light({735,166,178},{.47f,.72f,1},295,245);
        Light({575,145,240},{.38f,.64f,.87f},1250,435,true);
    }
    void Desk()
    {
        Part({760,0,76},{94,220,7},Ink);
        Part({760,0,79.5},{94,220,1},Steel);
        Part({760,0,80.1},{78,124,.2},Teal);
        for (double Side : {-1.,1.})
        {
            Part({767,Side*82,37},{74,47,74},Ink);
            for (int I=0;I<3;I++)
            {
                Part({730,Side*82,13.+24*I},{3,44,22},Teal);
                Part({726,Side*82,17.+24*I},{6,20,3},Edge);
            }
            Part({712,Side*82,76},{2,29,4},Safety);
            Part({760,Side*49,80.35},{47,1,.2},Paper);
        }
        for (int N=0;N<5;++N)
            Part({751.+N, -66.+N,80.5+N*.26},{33,25,.24},N==4 ? Paper : Paint,{0.,N*4.-5,0.});
        for (int N=0;N<8;++N)
            Part({764.-N*2.,-60.-N*.35,81.8},{.5,14,.08},Steel,{0,11,0});
        Part({743,-64,81.9},{2,15,.16},Rust,{0,11,0});
        Part({731,66,82},{16,22,4},Ink,{0,-12,0});
        Part({731,66,84.2},{14,20,.4},Rust,{0,-12,0});
        Part({786,77,89},{16,16,18},Steel,FRotator::ZeroRotator,Pipe);
        Part({786,77,98},{14,14,.4},Ink,FRotator::ZeroRotator,Pipe);
        for (int I=0;I<7;I++) Part({786,74.+I,101},{1,1,24},I%2 ? Ink : Safety,{0,0,4.*I-12},Pipe);
        Part({794,-85,82},{21,21,4},Ink,FRotator::ZeroRotator,Pipe);
        Part({794,-85,114},{4,4,66},Steel,FRotator::ZeroRotator,Pipe);
        Part({791,-68,149},{6,39,5},Ink);
        Part({791,-45,148},{26,22,10},Rust,{0,0,-18});
        Part({791,-44,143},{23,19,2},White,{0,0,-18});
        Light({785,-44,134},{1,.55f,.21f},132,152,true);
    }

    AStaticMeshActor* Case()
    {
        Parent = Part(BoxHome,{38,65,28},Orange);
        Part({760,0,102},{39,66,1.7},Rubber);
        Part({760,0,107.7},{33,61,1},Orange*.7f);
        for (double Side : {-1.,1.})
        {
            Part({760,Side*30,94},{40,4,28},Ink);
            Part({760,Side*30,108.5},{41,5,2},Steel);
            Part({760,Side*24,108.5},{36,3,1.6},Orange);
            Part({740,Side*21,100},{3,8,14},Ink);
            Part({738,Side*21,102},{2,6,6},Edge);
            Part({738,Side*21,97},{1.2,5,2},Rubber);
            Part({760,Side*13,109},{10,7,2},Ink);
            Part({760,Side*13,113},{4,4,8},Steel);
            for (double X : {744.,776.})
                Part({X,Side*30,109.7},{2,2,.6},Edge,FRotator::ZeroRotator,Pipe);
        }
        Part({741,0,93},{1,30,12},Ink);
        Mark({740,0,93},TEXT("LL   /   07"),6,White);
        Part({750,-13,108.6},{9,14,.35},Paper);
        for (int I=0;I<13;I++)
            Part({750,-18.+.8*I,108.85},{6,I%3 ? .26 : .55,.2},Ink);
        Part({750,16,108.7},{9,11,.3},Rubber);
        for (int I=0;I<3;I++)
            Part({750,13.+I*3,109},{7,1.6,.2},Safety,{0,18,0});
        Part(Grip,{4,4,30},Ink,{0,0,90},Pipe);
        for (int I=-7;I<=7;I++)
            Part({760,I*1.35,116},{4.65,4.65,1.17},Rubber,{0,0,90},Pipe);
        auto* Result=Parent;
        Parent=nullptr;
        return Result;
    }

    AStaticMeshActor* Hand()
    {
        const Color Leather(.115f,.085f,.059f);
        const FRotator Flat=FRotator::ZeroRotator;
        Parent=Part(Grip,{15,12,7},Leather,Flat,Ball);
        for (int I=0; I<4; ++I)
        {
            double Y=I*2.6-3.9;
            double D=I==3 ? -1.3 : 0.;
            Part(Grip+FVector(7+D,Y,0),{8,2.6,3.3},Leather,{-22,0,0},Ball);
            Part(Grip+FVector(10+D,Y,-3.),{6,2.5,3},Ink,{-68,0,0},Ball);
            Part(Grip+FVector(3,Y,2.5),{4,2.5,2.5},Ink,Flat,Ball);
        }
        Part(Grip+FVector(2,-5,-2),{10,4,4},Leather,{-24,22,0},Ball);
        Part(Grip+FVector(-2,0,3),{7,8,1.5},Ink,Flat,Ball);
        Part(Grip+FVector(-7,0,0),{11,11,5},Ink,{90,0,0},Pipe);
        Part(Grip+FVector(-7,0,5.4),{3,5,1},Safety);
        auto* Result=Parent;
        Parent=nullptr;
        return Result;
    }
};
}

void ALiftPlayer::CreateRoom()
{
    auto& Post=View->GetCameraComponent()->PostProcessSettings;
    Post.bOverride_AutoExposureBias=true;
    Post.AutoExposureBias=-1.05f;
    Post.bOverride_AutoExposureSpeedUp=true;
    Post.bOverride_AutoExposureSpeedDown=true;
    Post.AutoExposureSpeedUp=10.f;
    Post.AutoExposureSpeedDown=20.f;
    Post.bOverride_VignetteIntensity=true;
    Post.VignetteIntensity=.48f;
    Post.bOverride_MotionBlurAmount=true;
    Post.MotionBlurAmount=0;
    FWorkshop Set(GetWorld());
    Set.Corridor();
    Set.Lift();
    Set.Files();
    Set.Desk();
    CaseActor=Set.Case();
    Glove=Set.Hand();
    Sleeve=Set.Part(Grip,{50,14,14},Ink,FRotator::ZeroRotator,Set.Ball);
    Lamp=Set.Light({679,-34,205},{1,.81f,.58f},760,302,true);
}

void ALiftPlayer::Present(double Now)
{
    const bool Holding = Run.State == LastLift::Phase::Carry || Run.State == LastLift::Phase::Won;
    const bool Visible = Run.Busy() || Holding;
    Glove->GetStaticMeshComponent()->SetVisibility(Visible,true);
    Sleeve->SetActorHiddenInGame(!Visible);
    const FRotator Facing(0,Look.Yaw,0);
    FVector Target = Grip;
    if (Holding)
    {
        const double T = LastLift::Conditions::Ease((Now-Run.Pressed-Run.Setup.Duration())/.32);
        const FVector Local(65,34,-57+1.4*FMath::Sin(Now*3.));
        const FVector Center = FMath::Lerp(BoxHome,Eye+Facing.RotateVector(Local),T);
        const FRotator Turn(0,Facing.Yaw*T,0);
        CaseActor->SetActorLocationAndRotation(Center,Turn);
        Target = Center + Turn.RotateVector(Grip-BoxHome);
    }
    else CaseActor->SetActorLocationAndRotation(BoxHome,FRotator::ZeroRotator);
    if (Visible)
    {
        const FVector Home=Eye+Look.RotateVector(FVector(32,23,-29));
        const auto Pose=Run.Setup.Sample(Now-Run.Pressed);
        const FVector Hand=FMath::Lerp(Home,Target+Facing.RotateVector(FVector(-4,0,4)),Pose.Reach)
            + FVector(-2,24,-3)*Pose.Offset + FVector(0,0,34*Pose.Reach*(1-Pose.Reach));
        Glove->SetActorLocationAndRotation(Hand,Facing);
        const FVector Elbow=Eye+Facing.RotateVector(FVector(10,26,-43));
        const FVector Wrist=Hand-Facing.Vector()*7.;
        Sleeve->SetActorLocationAndRotation((Elbow+Wrist)*.5,(Wrist-Elbow).Rotation());
        Sleeve->SetActorScale3D(FVector((FVector::Dist(Elbow,Wrist)+9)/100.,.149,.145));
    }
    CastChecked<UPointLightComponent>(Lamp->GetLightComponent())->SetIntensity(
        Now-CueTime < .65 ? 245.f : 760.f);
}
