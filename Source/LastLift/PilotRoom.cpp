#include "LiftMode.h"
#include "ProceduralMeshComponent.h"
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
    UMaterialInterface* Weather = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_Patina.M_Patina"));
    UMaterialInterface* CastWall = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/Concrete/M_Cast.M_Cast"));
    UMaterialInterface* Slab = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/Concrete/M_Slab.M_Slab"));
    TMap<FColor,UMaterialInstanceDynamic*> WallFinishes, FloorFinishes;
    UMaterialInterface* Enamel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_Enamel.M_Enamel"));
    UMaterialInterface* Weave=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_Weave.M_Weave"));
    UMaterialInterface* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_Indicator.M_Indicator"));
    bool Fixed = true;
    bool Foreground = false;
    TMap<FColor,UMaterialInstanceDynamic*> Materials;
    AStaticMeshActor* Parent = nullptr;
    explicit FWorkshop(UWorld* InWorld) : World(InWorld) { check(Cube && Ball && Pipe && Base); }

    AStaticMeshActor* Part(FVector P,FVector S,Color C,FRotator R = FRotator::ZeroRotator,UStaticMesh* Shape = nullptr)
    {
        auto* Actor = World->SpawnActor<AStaticMeshActor>();
        auto* Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(Fixed ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        if (Fixed) Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        if (!Fixed) Mesh->SetCastShadow(false);
        if (Foreground) Mesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
        Mesh->SetStaticMesh(Shape ? Shape : Cube);
        auto*& Surface = Materials.FindOrAdd(C.ToFColorSRGB());
        if (!Surface)
        {
            Surface = UMaterialInstanceDynamic::Create(Fixed && Weather ? Weather : Base,World);
            if (Fixed && Weather && (C==Steel || C==Rust || C==Edge || C==Teal))
                Surface->SetScalarParameterValue(TEXT("Metal"),C==Steel ? .57f : .36f);
            Surface->SetVectorParameterValue(TEXT("Color"),C);
        }
        Mesh->SetMaterial(0,Surface);
        Actor->SetActorLocationAndRotation(P,R);
        Actor->SetActorScale3D(S/100.);
        if (Parent) Actor->AttachToActor(Parent,FAttachmentTransformRules::KeepWorldTransform);
        return Actor;
    }
    void Luminous(AStaticMeshActor* A,Color Tint)
    {
        auto* M=UMaterialInstanceDynamic::Create(Glow,World);
        M->SetVectorParameterValue(TEXT("Color"),Tint);
        A->GetStaticMeshComponent()->SetMaterial(0,M);
        A->GetStaticMeshComponent()->SetCastShadow(false);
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

    // World-projected scan materials keep the same texel density on every panel.
    void Concrete(FVector P,FVector S,Color Tone,bool Floor=false)
    {
        auto* Surface = Floor ? Slab : CastWall;
        auto* Mesh = Part(P,S,Paint)->GetStaticMeshComponent();
        if (!ensure(Surface)) return;
        auto*& Finish = (Floor ? FloorFinishes : WallFinishes).FindOrAdd(Tone.ToFColorSRGB());
        if (!Finish)
        {
            Finish = UMaterialInstanceDynamic::Create(Surface,World);
            Finish->SetVectorParameterValue(TEXT("Color"),Tone);
        }
        Mesh->SetMaterial(0,Finish);
    }

    void Utilities()
    {
        for (int Strand=0; Strand<3; ++Strand)
        {
            auto Point=[Strand](double T)
            {
                return FVector(109.+220*T,-119.+Strand*5+7*FMath::Sin(T*PI),
                    263-4*T*(1-T)*(43+Strand*13));
            };
            for (int I=0; I<14; ++I)
            {
                const FVector A=Point(I/14.),B=Point((I+1)/14.);
                Part((A+B)*.5,{2.3,2.3,(A-B).Size()+.35},Rubber,
                    FRotationMatrix::MakeFromZ(B-A).Rotator(),Pipe);
            }
        }
        for (double X : {-128.,285.,525.})
        {
            Part({X,0,.19},{19,139,.32},Ink);
            for (int I=-16; I<=16; ++I)
                Part({X,I*4.,.44},{17,1.64,.25},Steel);
            for (double Y : {-68.,68.})
                Part({X,Y,.45},{19,2,.34},Rust);
        }
        // Conduit and distribution boxes framing the archive entrance.
        for (double Y : {-129.,129.})
        {
            Part({320,Y,170},{13,18,40},Steel);
            Part({313,Y,170},{1,16,36},Ink);
            Part({312,Y,180},{1,11,6},Paper);
            for (int I=0; I<4; ++I)
                Part({312,Y,158.+3*I},{1,10,.9},Edge);
            for (double Offset : {-4.,4.})
                Part({320,Y+Offset,221},{2.7,2.7,65},Edge,FRotator::ZeroRotator,Pipe);
        }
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
                Concrete({-400.+Row*100,50.+Col*100,-.5},{99.5,99.5,1},Color(.59f,.66f,.71f)*Random.FRandRange(.87f,1.f),true);
            }
        for (double Side : {-1.,1.})
        {
            auto Wall = [&](double A,double B)
            {
                const double Mid=(A+B)*.5, Len=B-A;
                Concrete({Mid,Side*155,150},{Len,10,300},{.93f,.99f,.96f});
                Concrete({Mid,Side*149,54},{Len,2,108},{.24f,.37f,.37f});
                Part({Mid,Side*148,116},{Len,1,4},Safety);
                Part({Mid,Side*146,12},{Len,7,24},Ink);
                Part({Mid,Side*136,87},{6,6,Len},Edge,{90,0,0},Pipe);
            };
            if (Side<0)
            {
                Wall(-450,350);
                Concrete({650,-305,150},{600,10,300},{.93f,.99f,.96f});
            }
            else
            {
                Wall(-450,-126);
                Wall(106,350);
                Concrete({365,305,150},{30,10,300},{.93f,.99f,.96f});
                Concrete({770,305,150},{360,10,300},{.93f,.99f,.96f});
            }
            Part({350,Side*225,150},{10,150,300},Teal);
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
            Mark({Side>0 ? 220. : -5.,Side*147,172},TEXT("B  /  07"),34,Ink,-90*Side);
            for (int J=0; J<5; ++J)
                Part({-245.+J*135,Side*117,.2},{44,10,.25},Paper,{0,Side*30,0});
        }
        for (double X : {-210.,25.,252.,568.,820.})
        {
            Part({X,0,292},{86,30,12},Rubber);
            for (double Y : {-7.,7.}) Luminous(Part({X,Y,285},{77,5,3},White),{2.3f,3.1f,3.6f});
        }
        Part({346,0,256},{28,287,47},Ink);
        Part({330,0,235},{2,286,4},Safety);
        Mark({330,0,260},TEXT("07     /     DISPATCH"),23,White);
        Light({-118,26,224},{.62f,.77f,1},990,390,true);
        Light({169,-22,226},{.62f,.79f,1},1290,390,true);
        Light({315,0,216},{1,.70f,.34f},260,176);
    }

    AStaticMeshActor* Service()
    {
        // Two connected rooms, with a dogleg around the power partition.
        Part({255,525,-6},{850,450,10},Ink);
        Part({90,225,-6},{520,150,10},Ink);
        Part({255,525,305},{850,450,10},Ink);
        Part({90,225,305},{520,150,10},Ink);
        FRandomStream R(372);
        for (int I=0;I<8;I++)
            for (int J=0;J<6;J++)
            {
                if (J<2 && I>=5) continue;
                Concrete({-115.+I*105,200.+J*100,-.5},{104.5,99.5,1},Color(.58f,.62f,.66f)*R.FRandRange(.85f,.99f),true);
            }
        Concrete({-175,450,150},{10,600,300},{.93f,.99f,.96f});
        Concrete({255,745,150},{850,10,300},{.93f,.99f,.96f});
        Part({675,522,150},{10,435,300},Teal);
        Concrete({250,324,150},{12,338,300},{.93f,.99f,.96f});
        Part({250,490,125},{24,18,250},Rust);
        Part({-10,150,260},{230,18,80},Ink);
        Mark({-10,139,246},TEXT("03   /   SERVICE"),22,Safety,-90);
        Part({485,300,268},{210,16,64},Ink);
        Mark({485,310,250},TEXT("07   /   ARCHIVE"),20,White,90);
        Mark({-10,162,249},TEXT("01   /   LIFT"),20,White,90);
        Mark({238,358,182},TEXT("POWER LOSS"),19,Rust);
        for (double X : {-110.,-78.,-52.,540.,574.})
        {
            Part({X,716,146},{18,18,293},Rust,FRotator::ZeroRotator,Pipe);
            for (double Z : {35.,188.,244.})
                Part({X,716,Z},{23,23,7},Steel,FRotator::ZeroRotator,Pipe);
        }
        for (int I=0;I<7;++I)
        {
            const double X=337.+I*43;
            Part({X,711,104},{41,52,208},I==4 ? Ink : Teal);
            for (int J=0;J<5;++J) Part({X,684,180.-5*J},{25,2,2},Rubber);
            Part({X-12,682,105},{4,6,16},Edge);
            Part({X,683,140},{15,2,6},Paper);
        }
        Part({44,707,64},{158,68,128},Steel);
        Part({44,671,77},{153,5,92},Teal);
        Part({44,669,75},{90,4,9},White);
        Part({44,668,75},{9,4,71},White);
        Part({44,719,178},{187,16,62},Ink);
        Mark({44,709,178},TEXT("03  /  MEDICAL"),20,White,-90);
        for (double X : {0.,62.,122.})
            Part({X,701,136},{28,37,14},Paper,{0,X*.3,0});
        for (int I=0;I<6;++I)
        {
            const double Z = 270.-I*13;
            Part({134.+14*I,467,Z},{3,4,68},Rubber,{-28,0,0},Pipe);
        }
        Light({45,594,219},{.51f,.76f,.91f},1240,392,true);
        Light({443,578,164},{1,.35f,.09f},810,353,true);
        Light({-67,172,195},{1,.28f,.09f},410,281);
        Part({106,150,202},{10,9,23},Orange);
        Part({-120,150,202},{10,9,23},Orange);
        // A split concrete surface with exposed reinforcement and scattered scree.
        for (int I=0;I<37;++I)
        {
            const double X=149.+I*4;
            const double H=FMath::Sqrt(1.-FMath::Square((I-18.)/18.5))*49.;
            const double Top=179+H+R.FRandRange(-9,10);
            const double Bottom=176-H+R.FRandRange(-12,7);
            Part({X,-149,(Top+Bottom)*.5},{4.08,2,Top-Bottom},Steel*R.FRandRange(.26f,.43f));
            for (double Z : {Bottom,Top})
                Part({X,-148,Z},{R.FRandRange(3,7),R.FRandRange(1,3),R.FRandRange(4,10)},
                    Paint*R.FRandRange(.4f,.74f),{R.FRandRange(-56,56),0,0});
        }
        for (int I=0;I<4;++I)
            Part({171.+32*I,-146,179},{1.55,1.55,I==0 || I==3 ? 77. : 96.},Rust,{I*2.-4,0,0},Pipe);
        for (double Z : {156.,187.,213.})
            Part({222,-145,Z},{1.3,1.3,114},Rust,{90,0,0},Pipe);
        for (int I=0;I<120;++I)
        {
            double X=R.FRandRange(-85,580), Y=I<70 ? R.FRandRange(-132,-44) : R.FRandRange(368,646);
            double W=R.FRandRange(2,14);
            Part({X,Y,W*.12},{W,W*.65,W*.42},I%3 ? Paint : Ink,{16,R.FRandRange(-90,90),12});
        }
        for (int I=0;I<26;++I)
            Part({R.FRandRange(40,563),R.FRandRange(-90,112),.38+I*.014},{28,19,.07},
                Paper*R.FRandRange(.35f,.78f),{0,R.FRandRange(-80,80),0});
        Parent=Part({52,679,148},{62,36,33},Orange);
        Part({52,679,164},{64,38,5},Paper);
        Part({52,660,149},{25,2,6},White);
        Part({52,660,149},{6,2,24},White);
        auto* Result=Parent;
        Parent=nullptr;
        return Result;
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

    AStaticMeshActor* Prop()
    {
        // Original LL-07 view model with inset trim and contrasting wear.
        Parent=Part({0,0,0},{1,1,1},Ink);
        const Color Slate(.086f,.105f,.119f), Bronze(.37f,.223f,.113f);
        Part({0,0,-.6},{5,3.7,13},Rubber,{12,0,0});
        Part({-1,0,-7},{5.8,4.1,1.4},Slate);
        Part({5,0,4},{17,3.9,4},Ink);
        Part({6,0,6.8},{21,4.2,3.4},Slate);
        Part({6,0,8.49},{20,3.46,.48},Ink);
        Part({6,0,8.75},{15,2.16,.12},Rubber);
        for (int J=0;J<12;++J)
            Part({-.6+J*.94,0,8.83},{.14,1.8,.08},Slate);
        for (double D : {-1.,1.})
        {
            Part({6,1.92*D,8.43},{20.8,.36,.38},Steel,{0,0,45});
            Part({-4.69,1.74*D,6.84},{.34,.43,2.83},Steel);
            Part({-4.85,1.29*D,6.11},{.16,.37,.37},Bronze,{90,0,0},Pipe);
            Part({2.65,2.19*D,4.81},{1.1,.33,.66},Bronze);
        }
        Part({-4.93,0,7.42},{.09,1.48,.17},Bronze);
        Part({-4.93,0,6.79},{.09,1.23,.65},Ink);
        Part({-4.99,0,6.79},{.07,.44,.44},Rubber,{90,0,0},Pipe);
        Part({-4.6,0,6.77},{.34,3.38,2.65},Rubber);
        Part({-4.8,0,6.77},{.22,2.1,1.84},Slate);
        for (double Side : {-1.,1.})
        {
            Part({-2.9,Side*1.4,9.1},{2.1,.85,1.2},Ink);
            Luminous(Part({-4,Side*1.4,9.19},{.14,.38,.38},Mint),{.18f,2.4f,1.65f});
            Part({6,Side*2.13,5.33},{19,.14,.25},Rubber);
            Part({7,Side*2.13,7.13},{6,.15,1.45},Ink);
            Part({6,Side*2.23,7.1},{3.4,.12,.52},Bronze);
            for (int I=0;I<6;++I)
                Part({-3.+.83*I,Side*2.15,6.95},{.36,.24,2.5},Rubber,{15,0,0});
        }
        Part({15,0,9.1},{1.5,.72,.96},Rubber);
        Luminous(Part({14.2,0,9.1},{.14,.32,.55},Orange),{5.f,.84f,.11f});
        Part({6,0,.24},{7,1,.72},Ink);
        Part({9,0,1.6},{.82,1,3.6},Ink,{15,0,0});
        auto* Result=Parent;
        Parent=nullptr;
        return Result;
    }
    AStaticMeshActor* Hand()
    {
        Parent=Part(Grip,{1,1,1},{.053f,.046f,.033f});
        for (int I=0;I<4;++I)
            Part(Grip+FVector(3,2.36*I-3.54,2.24),{3.7,2.23,1.78},Ink,{-8,0,0},Ball);
        Part(Grip+FVector(-1,0,2.7),{5.1,7.4,.7},Ink);
        for (int I=0; I<5;++I)
            Part(Grip+FVector(-3+I,0,3.1),{.5,6,.24},Steel);
        Part(Grip+FVector(-6,0,0),{10.8,10.8,4.6},Rubber,{90,0,0},Pipe);
        for (double X : {-8.2,-7.8,-4.3,-3.9})
            Part(Grip+FVector(X,0,0),{11.05,11.05,.23},Steel,{90,0,0},Pipe);
        for (int I=0;I<12;++I)
        {
            const double A=I*PI/6.;
            Part(Grip+FVector(-6.,5.43*FMath::Cos(A),5.43*FMath::Sin(A)),
                {2.6,.36,1.4},Ink,{0,0,-I*30.});
        }
        Part(Grip+FVector(-6,0,5.3),{3,5,.64},Steel);
        Part(Grip+FVector(-6,0,5.7),{1,3,.18},Safety);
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
    Post.VignetteIntensity=.38f;
    Post.bOverride_ColorSaturation=true;
    Post.ColorSaturation=FVector4(1,1,1,.78);
    Post.bOverride_FilmGrainIntensity=true;
    Post.FilmGrainIntensity=.14f;
    Post.bOverride_MotionBlurAmount=true;
    Post.MotionBlurAmount=0;
    FWorkshop Set(GetWorld());
    Set.Corridor();
    Set.Utilities();
    Set.Lift();
    Set.Files();
    Set.Desk();
    Kit=Set.Service();
    Emergency=Set.Light({166,354,182},{1,.12f,.026f},640,372,true);
    Set.Fixed=false;
    Set.Materials.Reset();
    CaseActor=Set.Case();
    CaseActor->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    CaseActor->GetStaticMeshComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Set.Materials.Reset();
    Set.Base=Set.Enamel;
    Set.Foreground=true;
    Sidearm=Set.Prop();
    Spark=Set.Part(Grip,{1,1,1},White,FRotator::ZeroRotator,Set.Ball);
    Set.Luminous(Spark,{24.f,8.f,.83f});
    BurstLight=Set.Light(Grip,{1,.46f,.14f},0,225);
    ContactLight=Set.Light(Grip,{1,.65f,.23f},0,97);
    Set.Foreground=false;
    for (int I=0;I<24;++I)
    {
        auto* Mark=Set.Part(Grip,{4.7,4.7,.22},Rubber,FRotator::ZeroRotator,Set.Pipe);
        Marks.Add(Mark);
    }
    Set.Materials.Reset();
    Set.Foreground=true;
    Set.Base=Set.Weave;
    Glove=Set.Hand();
    Skin=NewObject<UProceduralMeshComponent>(Glove);
    Skin->SetupAttachment(Glove->GetRootComponent());
    // The 1 cm attachment pivot uses a 100 cm cube. Skin vertices already use cm.
    Skin->SetAbsolute(false,false,true);
    Skin->SetWorldScale3D(FVector::OneVector);
    Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Skin->SetMaterial(0,Glove->GetStaticMeshComponent()->GetMaterial(0));
    Skin->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    Skin->RegisterComponent();
    View->GetCameraComponent()->SetEnableFirstPersonScale(true);
    View->GetCameraComponent()->SetEnableFirstPersonFieldOfView(true);
    Sleeve=Set.Part(Grip,{50,14,14},Ink,FRotator::ZeroRotator,Set.Ball);
    Lamp=Set.Light({679,-34,205},{1,.81f,.58f},760,302,true);
}

void ALiftPlayer::Present(double Now)
{
    const bool Holding = Run.State == LastLift::Phase::Carry || Run.State == LastLift::Phase::Won;
    const bool Visible = Run.Busy() || Holding;
    auto* Camera=View->GetCameraComponent();
    Camera->SetFirstPersonScale(Visible ? 1.f : .43f);
    Camera->SetFirstPersonFieldOfView(Visible ? 90.f : float(91.-16.*Motion.Alpha()));
    Kit->GetStaticMeshComponent()->SetVisibility(!Supplies.Packed,true);
    CastChecked<UPointLightComponent>(Emergency->GetLightComponent())->SetIntensity(
        440.f+180.f*FMath::Sin(Now*3.)+(FMath::Fmod(Now,5.3)<.18 ? -224.f : 0.f));
    Sidearm->GetStaticMeshComponent()->SetVisibility(!Visible,true);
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
    if (!Visible)
    {
        const double Z=Motion.Alpha(), K=Motion.Pulse();
        const double Walk=Velocity.Size()/275.;
        const double Bob=Walk*FMath::Sin(Gait*PI);
        const FVector Rest(37,17.3+Drift.X+.76*Bob,
            -14.4+Drift.Y+.26*FMath::Sin(Now*2.8)+.46*Walk*FMath::Sin(Gait*2*PI));
        const FVector Origin=View->GetActorLocation();
        const FQuat RestQ=FRotator(-5.,-16.+Bob,-5.).Quaternion();
        const FQuat Aim=Look.Quaternion()*FQuat::Slerp(RestQ,FQuat::Identity,Z)*
            FRotator(K*(6.6-2.3*Z),.7*K,-1.6*K).Quaternion();
        const FVector Local=FMath::Lerp(Rest+RestQ.RotateVector(FVector(4,-3.7,0)),FVector(41,0,-9.19),Z)
            +FVector(-3.9*K,0,.66*K-.94*FMath::Sin(PI*Z));
        const FVector PropCenter=Origin+Look.RotateVector(Local);
        const FVector Palm=PropCenter-Aim.RotateVector(FVector(4,-3.7,0));
        Sidearm->SetActorLocationAndRotation(PropCenter,Aim);
        Glove->SetActorLocationAndRotation(Palm,Aim*FRotator(0,0,90).Quaternion());
        const FVector Wrist=Palm-Aim.GetForwardVector()*6.;
        const FVector Elbow=Eye+Look.RotateVector(FVector(6,28,-32));
        Sleeve->SetActorLocationAndRotation((Elbow+Wrist)*.5,(Wrist-Elbow).Rotation());
        Sleeve->SetActorScale3D(FVector((FVector::Dist(Elbow,Wrist)+8)/100.,.124,.128));
        PoseGlove(1.);
    }
    else
    {
        PoseGlove(Holding ? 1. : LastLift::Conditions::Ease((Now-Run.Pressed)/Run.Setup.Duration()));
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
    UpdateFeedback();
    CastChecked<UPointLightComponent>(Lamp->GetLightComponent())->SetIntensity(
        Now-CueTime < .65 ? 245.f : 760.f);
}
