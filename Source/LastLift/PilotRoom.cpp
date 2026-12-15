#include "LiftMode.h"
#include "ProceduralMeshComponent.h"
#include "PilotLayout.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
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
const Color Teal(.096f,.118f,.11f), Paint(.30f,.33f,.30f), Rubber(.009f,.012f,.015f);
const Color Paper(.66f,.59f,.41f), Rust(.34f,.085f,.026f), Safety(.54f,.31f,.088f);
const Color Orange(.82f,.135f,.012f), Mint(.35f,.67f,.48f), White(.85f,.86f,.78f);

// Reuse a single material per finish. Only the case and hand need moving parts.
struct FWorkshop
{
    UWorld* World;
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Blank=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Foundry/Finish/SM_Blank.SM_Blank"));
    UStaticMesh* Strip=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Foundry/Finish/SM_Strip.SM_Strip"));
    UStaticMesh* Plate=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Foundry/Finish/SM_Plate.SM_Plate"));
    UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    UStaticMesh* Pipe = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    UMaterialInterface* Weather = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_Patina.M_Patina"));
    UMaterialInterface* CastWall = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/Concrete/M_Cast.M_Cast"));
    UMaterialInterface* Slab = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/Concrete/M_Slab.M_Slab"));
    TMap<FColor,UMaterialInstanceDynamic*> WallFinishes, FloorFinishes;
    UMaterialInterface* Enamel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/Finish/M_Burnished.M_Burnished"));
    UMaterialInterface* Weave=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_Weave.M_Weave"));
    UMaterialInterface* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_Indicator.M_Indicator"));
    bool Fixed = true;
    TArray<APointLight*> Circuit;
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
        // Rounded stock for close shots. Preserve world bounds and attachment pivots.
        if(Foreground && !Shape && !Parent && S==FVector(1.)) Shape=Cube;
        if((Foreground || (Fixed && S.GetMin()>=3. && S.GetMax()<82.)) && !Shape && Blank && Plate && Strip)
        {
            if(S.X>2.5*S.Y && S.X>2.5*S.Z) { Shape=Strip; S.X/=4.; }
            else if(S.Z<.35*FMath::Min(S.X,S.Y)) { Shape=Plate; S.Z/=.16; }
            else Shape=Blank;
        }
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
        M->SetVectorParameterValue(TEXT("Color"),Foreground ? Color(.14f,.16f,.127f) : Tint);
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

    // FBX exports have different pivots. Place by the bottom centre of their bounds.
    AStaticMeshActor* Asset(const TCHAR* Name,FVector Foot,double Yaw,double Scale=1.)
    {
        const FString Path=FString::Printf(TEXT("/Game/Foundry/Depot/SM_%s.SM_%s"),Name,Name);
        auto* Model=LoadObject<UStaticMesh>(nullptr,*Path);
        check(Model);
        auto B=Model->GetBounds();
        B.Origin.Z-=B.BoxExtent.Z;
        const FRotator R(0,Yaw,0);
        auto* A=Part(Foot-R.RotateVector(B.Origin*Scale),FVector(100*Scale),Steel,R,Model);
        auto* Component=A->GetStaticMeshComponent();
        for(int I=0;I<Model->GetStaticMaterials().Num();++I)
            Component->SetMaterial(I,Model->GetMaterial(I));
        return A;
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
            Asset(TEXT("power_box_01"),{319,Y,148},Y<0 ? 0 : 180,.91);
            for (double Offset : {-4.,4.})
                Part({320,Y+Offset,221},{2.7,2.7,65},Edge,FRotator::ZeroRotator,Pipe);
        }
    }

    void Corridor()
    {
        Part({250,0,-6},{1400,620,10},Rubber);
        Part({250,0,305},{1400,620,10},Ink);
        for(double Sign : {-1.,1.}) Part({-455,Sign*205,150},{10,210,300},Ink);
        Part({-455,0,260},{10,200,80},Ink);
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
                Wall(-450,-126);
                Wall(106,350);
                // West platform has two open access points.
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
            if(Side>0) Mark({220.,Side*147,172},TEXT("B  /  07"),34,Ink,-90*Side);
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
        Mark({330,0,260},TEXT("07      DISPATCH"),17,White);
        // Back of the board: the way out for a player turning from the archive desk with the case.
        Mark({361,0,256},TEXT("01      LIFT"),17,Mint,0);
        Circuit.Add(Light({-118,26,224},{.62f,.77f,1},990,390,true));
        Circuit.Add(Light({169,-22,226},{.62f,.79f,1},1290,390,true));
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
        Asset(TEXT("old_military_compressor"),{-126,465,0},1,.96);
        Asset(TEXT("metal_tool_chest"),{189,693,0},175,1.18);
        Asset(TEXT("metal_jerrycan_green"),{116,687,0},146);
        Asset(TEXT("cardboard_box_01"),{435,653,.6},15,.82);
        Part({44,707,64},{158,68,128},Steel);
        Part({44,671,77},{153,5,92},Teal);
        for(int I=0; I<5; ++I) Part({-9,667,105.-4*I},{32,2,1.9},Ink);
        for(double X:{-28.,114.})
        {
            Part({X,665,79},{3,4,93},Steel);
            for(double Z:{49.,91.}) Part({X,661,Z},{6,5,14},Edge);
        }
        Part({44,668,75},{44,4,8},White);
        Part({44,668,75},{8,4,44},White);
        Part({44,719,178},{187,16,62},Ink);
        Mark({44,709,178},TEXT("03  /  MEDICAL"),15,White,-90);
        Asset(TEXT("cardboard_box_01"),{-5,699,128},176,.56);
        for (int I=0;I<6;++I)
        {
            const double Z = 270.-I*13;
            Part({134.+14*I,467,Z},{3,4,68},Rubber,{-28,0,0},Pipe);
        }
        Light({-69,421,150},{.52f,.84f,1.f},680,290);
        Light({150,584,147},{1,.51f,.21f},390,244);
        Circuit.Add(Light({45,594,219},{.51f,.76f,.91f},1240,392,true));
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
        for (int I=0;I<12;++I)
            Part({R.FRandRange(40,563),R.FRandRange(-90,112),.38+I*.014},{28,19,.07},
                Paper*R.FRandRange(.35f,.78f),{0,R.FRandRange(-80,80),0});
        Parent=Asset(TEXT("medical_box"),{52,695,128},179,1.12);
        auto* Result=Parent;
        Parent=nullptr;
        return Result;
    }

    void Freight()
    {
        Asset(TEXT("barrel_03"),{382,-231,0},31,.64);
        Asset(TEXT("trashbag"),{579,235,0},15,.87);
        Asset(TEXT("cement_bag"),{600,187,0},-14,.81);
        Asset(TEXT("trashbag"),{188,397,0},114,.83);
        Asset(TEXT("barrel_03"),{192,461,0},17,.92);
        Asset(TEXT("cement_bag"),{-98,299,0},22,.85);
        Asset(TEXT("trashbag"),{-113,249,0},-18,.95);
        Asset(TEXT("trashbag"),{165,-117,0},39,.88);
        Asset(TEXT("cement_bag"),{235,-113,.5},78,.95);
        Asset(TEXT("cement_bag"),{231,-111,16},85,.87);
        Asset(TEXT("barrel_03"),{289,111,0},31,.87);
        Asset(TEXT("cardboard_box_01"),{285,111,81},14,.59);
        Asset(TEXT("old_military_crate"),{658,226,0},89,.45);

        Asset(TEXT("wooden_crate_02"),{391,237,0},88,.55);
        Asset(TEXT("trashbag"),{401,174,0},44,.81);
        for(int I=0;I<3;++I)
        {
            Part({927,-82+I*5.,201},{4,4,192},Steel,{0,0,0},Pipe);
        }
    }

    void Lift(TObjectPtr<AStaticMeshActor>& Left,TObjectPtr<AStaticMeshActor>& Right)
    {
        for (double Side : {-1.,1.})
        {
            Part({-442,Side*112,118},{16,22,236},Steel);
            Part({-431,Side*110,135},{5,5,170},Mint);
            Parent=Part({-445,Side*50,110},{8,99,220},Teal);
            if (Side<0) Left=Parent; else Right=Parent;
            Part({-439,Side*4,110},{3,5,220},Ink);
            Part({-438,Side*48,38},{5,80,45},Steel);
            Parent=nullptr;
            for (int N=0; N<9; ++N)
                Part({-431,Side*122,20.+N*22},{3,18,9},Safety,{0,0,35*Side});
            Parent=Side<0 ? Left.Get() : Right.Get();
            for (int N=0; N<4; ++N)
                Part({-438,Side*52,171.+N*6},{4,52,3},Ink);
            if(Side>0) Mark({-433,55,119},TEXT("01"),42,White,0);
            Parent=nullptr;
            Light({-402,Side*102,151},Mint,340,174);
        }
        Part({-436,0,244},{22,245,42},Ink);
        Mark({-422,0,244},TEXT("LIFT    /    01"),29,Mint,0);
        // Recessed cabin behind the sliding panels.
        Concrete({-565,0,-4},{230,222,8},{.58f,.64f,.68f},true);
        Part({-565,0,223},{230,224,6},Steel);
        Part({-677,0,110},{5,228,220},Ink);
        for (double Y : {-110.,110.})
        {
            Part({-565,Y,110},{230,5,220},Steel);
            Luminous(Part({-560,Y*.95,185},{174,3,5},White),{1.5f,3.3f,3.1f});
            Part({-563,Y*.9,84},{200,4,6},Rubber);
        }
        Mark({-673,0,155},TEXT("LIFT   /   01"),23,White,0);
        for (int I=-4;I<=4;++I) Part({-670,22.*I,58},{5,17,110},Teal);
        Luminous(Part({-568,0,218},{127,30,3},White),{3.f,4.f,4.f});
        Part({LiftEdge,0,1},{16,297,2},Ink);
        for (int J=-8;J<=8;J++) Part({LiftEdge,17.*J,2.1},{15,9,.25},Safety,{0,24,0});
        Part({LiftEdge+12,0,.2},{5,289,.3},Mint);
        Light({-318,0,192},{.45f,1,.71f},1200,335,true);
    }

    void Files()
    {
        Asset(TEXT("old_military_compressor"),{888,-202,0},0,1.02);
        Asset(TEXT("metal_tool_chest"),{822,-181,0},96,1.2);
        Asset(TEXT("metal_stool_01"),{745,-152,0},23,.95);
        Asset(TEXT("metal_jerrycan_green"),{815,123,0},135);
        Asset(TEXT("cardboard_box_01"),{787,181,.65},-8,1.14);
        Asset(TEXT("cardboard_box_01"),{800,242,.65},25,.9);
        for (double Side : {-1.,1.})
        {
            Asset(TEXT("worn_metal_rack"),{894,200+Side*49,0},90,1.05);
            for (int Row=0;Row<3;++Row)
            {
                const double Z=(Row==0 ? 25. : Row==1 ? 66. : 116.)*1.05;
                if (Row==1 && Side<0) continue;
                Asset(TEXT("cardboard_box_01"),{892,204+Side*49,Z+.56},Row*5.-6.,.89);
                Asset(TEXT("metal_jerrycan_green"),{885,167+Side*49,Z},90,.78);
            }
            Part({943,Side*64,143},{9,115,258},Paint);
            for (int N=0;N<5;++N)
                Part({931,Side*(92+N*7),142},{5,5,280},Steel,FRotator::ZeroRotator,Pipe);
        }
        Part({935,0,164},{10,162,178},Teal);
        Part({929,0,114},{2,150,4},Safety);
        Mark({928,0,181},TEXT("07"),64,Paper);
        Mark({928,0,238},TEXT("LOGISTICS    /    ARCHIVE"),11,White);
        Mark({928,0,98},TEXT("SECTOR    B"),16,Paper);
        // Shift roster on the north wall. The last night shift signed in and never signed out.
        Part({660,298,165},{112,3,118},Paper);
        Part({660,296,212},{102,1,2},Ink);
        Mark({660,296,218},TEXT("NIGHT  SHIFT  /  07"),8,Ink,-90);
        const TCHAR* Rows[]={TEXT("DATE     IN       OUT"),TEXT("12/11   21:40   06:05"),
            TEXT("12/12   21:38   06:02"),TEXT("12/13   21:45   06:10"),TEXT("12/14   21:52   ______")};
        for(int I=0;I<5;++I) Mark({660,296,198.-I*16},Rows[I],7,I==4 ? Rust : Ink,-90);
        Light({866,0,196},{.36f,.73f,1},410,228);
        Light({755,-168,163},{1,.65f,.31f},1160,324,true);
        Light({787,202,129},{.45f,.72f,.92f},760,246);
        Light({520,-70,106},{.68f,.81f,1.f},260,373);
        Light({735,166,178},{.47f,.72f,1},295,245);
        Circuit.Add(Light({575,145,240},{.38f,.64f,.87f},1250,435,true));
    }
    void Desk()
    {
        Asset(TEXT("metal_office_desk"),{760,0,0},90,1.015);
        Asset(TEXT("medical_box"),{770,60,80},-95,.89);
        for (int N=0;N<5;++N)
            Part({751.+N, -66.+N,80.5+N*.26},{33,25,.24},N==4 ? Paper : Paint,{0.,N*4.-5,0.});
        for (int N=0;N<8;++N)
            Part({764.-N*2.,-60.-N*.35,81.8},{.5,14,.08},Steel,{0,11,0});
        Part({743,-64,81.9},{2,15,.16},Rust,{0,11,0});
        Part({794,-85,82},{21,21,4},Ink,FRotator::ZeroRotator,Pipe);
        Part({794,-85,114},{4,4,66},Steel,FRotator::ZeroRotator,Pipe);
        Part({791,-68,149},{6,39,5},Ink);
        Part({791,-45,148},{26,22,10},Rust,{0,0,-18});
        Part({791,-44,143},{23,19,2},White,{0,0,-18});
        Light({785,-44,134},{1,.55f,.21f},132,152,true);
    }

    AStaticMeshActor* Case(TObjectPtr<AStaticMeshActor>& Cover,TObjectPtr<AStaticMeshActor>& Bail)
    {
        auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/Depot/M_metal_toolbox.M_metal_toolbox"));
        auto* Finish=UMaterialInstanceDynamic::Create(Surface,World);
        Finish->SetVectorParameterValue(TEXT("Color"),Color(2.32f,.82f,.39f));
        auto Piece=[&](const TCHAR* Suffix)
        {
            const FString Path=FString::Printf(TEXT("/Game/Foundry/Depot/Case/LLCase_metal_toolbox%s.LLCase_metal_toolbox%s"),Suffix,Suffix);
            auto* Model=LoadObject<UStaticMesh>(nullptr,*Path);
            check(Model);
            auto* A=Part(BoxHome,FVector(140.),Steel,{0,90,0},Model);
            auto* Mesh=A->GetStaticMeshComponent();
            Mesh->SetMaterial(0,Finish);
            Mesh->SetCastShadow(true);
            Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            return A;
        };
        auto* Body=Piece(TEXT(""));
        Parent=Body;
        Piece(TEXT("_tray"));
        Cover=Piece(TEXT("_lid"));
        Parent=Cover;
        Piece(TEXT("_handle_latch_l"));
        Piece(TEXT("_handle_latch_r"));
        Bail=Piece(TEXT("_handle"));
        Parent=nullptr;
        return Body;
    }

    AStaticMeshActor* Prop()
    {
        // One authored silhouette, with a shared worn finish and separate paint regions.
        auto* Shape=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Foundry/Finish/SM_Relief.SM_Relief"));
        check(Shape && Enamel);
        auto* Model=Part(FVector::ZeroVector,FVector(100.),Ink,FRotator::ZeroRotator,Shape);
        auto* Mesh=Model->GetStaticMeshComponent();
        const TMap<FName,Color> Palette={
            {TEXT("Carbon"),{.027f,.028f,.025f}},
            {TEXT("Oxide"),{.082f,.084f,.078f}},
            {TEXT("Ash"),{.173f,.164f,.135f}},
            {TEXT("Anodized"),{.047f,.054f,.057f}},
            {TEXT("Ochre"),{.66f,.33f,.088f}},
            {TEXT("Stencil"),{.66f,.67f,.58f}}};
        for(int I=0;I<Shape->GetStaticMaterials().Num();++I)
        {
            const FName Slot=Shape->GetStaticMaterials()[I].MaterialSlotName;
            const Color* Tint=Palette.Find(Slot);
            auto* Finish=UMaterialInstanceDynamic::Create(Enamel,World);
            Finish->SetVectorParameterValue(TEXT("Color"),Tint ? *Tint : Steel);
            Mesh->SetMaterial(I,Finish);
        }
        return Model;
    }
    AStaticMeshActor* Hand()
    {
        Parent=Part(Grip,{1,1,1},{.053f,.046f,.033f});
        Parent->GetStaticMeshComponent()->SetVisibility(false);
        Part(Grip+FVector(-6,0,0),{8.35,8.35,3.6},Rubber,{90,0,0},Pipe);
        for (double X : {-7.6,-4.4})
            Part(Grip+FVector(X,0,0),{8.4,8.4,.15},Rubber,{90,0,0},Pipe);
        Part(Grip+FVector(-6,0,4.5),{3,5,.64},Ink);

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
    Post.AutoExposureBias=-.74f;
    Post.bOverride_AmbientOcclusionIntensity=true;
    Post.AmbientOcclusionIntensity=1.36f;
    Post.bOverride_AmbientOcclusionRadius=true;
    Post.AmbientOcclusionRadius=61.f;
    Post.bOverride_BloomIntensity=true;
    Post.BloomIntensity=.22f;
    Post.bOverride_ColorContrast=true;
    Post.ColorContrast=FVector4(.99,1.01,1.02,1.02);
    Post.bOverride_ColorGain=true;
    Post.ColorGain=FVector4(.975,1.,.988,1.);
    Post.bOverride_ColorOffset=true;
    Post.ColorOffset=FVector4(.002,.003,.004,0.);
    Post.bOverride_AutoExposureSpeedUp=true;
    Post.bOverride_AutoExposureSpeedDown=true;
    Post.AutoExposureSpeedUp=10.f;
    Post.AutoExposureSpeedDown=20.f;
    Post.bOverride_VignetteIntensity=true;
    Post.VignetteIntensity=.26f;
    Post.bOverride_ColorSaturation=true;
    Post.ColorSaturation=FVector4(1,1,1,.64);
    Post.bOverride_FilmGrainIntensity=true;
    Post.FilmGrainIntensity=.085f;
    Post.bOverride_MotionBlurAmount=true;
    Post.MotionBlurAmount=0;
    FWorkshop Set(GetWorld());
    Set.Corridor();
    Set.Utilities();
    Set.Lift(DoorLeft,DoorRight);
    Cabin=Set.Light({-530,0,176},{.65f,1.f,.91f},820,290,true);
    Set.Files();
#include "Platform.inl"
    Set.Desk();
    Set.Freight();
    Kit=Set.Service();
    for (auto* Source : Set.Circuit) Mains.Add(Source);
    Torch=NewObject<USpotLightComponent>(View);
    Torch->SetMobility(EComponentMobility::Movable);
    Torch->SetupAttachment(View->GetCameraComponent());
    Torch->SetRelativeLocation({6,0,4});
    Torch->SetInnerConeAngle(11);
    Torch->SetOuterConeAngle(32);
    Torch->SetAttenuationRadius(760);
    Torch->SetIntensity(1450);
    Torch->SetLightColor({.88f,.94f,1.f});
    Torch->SetCastShadows(false);
    Torch->SetVisibility(false);
    Torch->RegisterComponent();
    // Data rack on the east wall of the power room, clear of the dogleg.
    Set.Part({665,507,116},{10,118,230},Ink);
    Set.Part({657,507,124},{8,96,158},Steel);
    Set.Part({650,507,140},{8,61,52},Rubber);
    Set.Mark({651,507,183},TEXT("04  /  CIPHER"),12,White);
    Set.Mark({650,507,96},TEXT("OFFLINE  STORAGE"),6,Paper);
    for (double Y : {455.,559.})
    {
        Set.Part({651,Y,114},{8,6,210},Safety);
        for (int I=0;I<4;++I)
            Set.Part({646,Y,45.+I*39},{3,7,9},Ink);
    }
    for(int I=0;I<8;++I) Set.Part({651,507,37.+I*5},{7,72,2},Rubber);
    auto* Rack=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Foundry/NightShift/SM_Cipher.SM_Cipher"));
    check(Rack);
    Cipher=Set.Part({638,507,139},FVector(100),Steel,FRotator(0,90,0),Rack);
    Set.Parent=Cipher;
    Set.Luminous(Set.Part({628,507,141},{1,18,.65},White),{.03f,1.2f,1.7f});
    Set.Part({628,507,146},{1,19,6},Safety);
    Set.Mark({627,507,146},TEXT("C  /  04"),3,Ink);
    for(double Y : {496.,518.}) Set.Part({628,Y,140},{1,1,16},Rubber);
    Set.Parent=nullptr;
    DiskGlow=Set.Light({586,546,182},{.34f,.74f,1},176,183);
    // Read facing +Y, where east (towards the cipher rack) is on the left.
    Set.Mark({508,677,147},TEXT("<  04"),15,White,-90);
    Set.Mark({178,737,182},TEXT("<  04"),17,Safety,-90);
    // Recessed path lighting shows which side of the threshold starts boarding.
    for(double X : {-260.,-54.,150.,328.})
    {
        for(double Side : {-1.,1.})
        {
            Set.Part({X,Side*73,.5},{33,5,.65},Rubber);
            Set.Luminous(Set.Part({X,Side*73,.95},{18,1.2,.45},Mint),{.10f,.41f,.29f});
        }
        Guides.Add(Set.Light({X,-78,20},Mint,0,152));
    }
    Set.Luminous(Set.Part({LiftEdge,0,.55},{3,146,.35},Mint),{.08f,1.6f,.8f});
    for(int I=0;I<9;++I) Set.Part({LiftEdge-10.,-64.+16*I,.5},{12,6,.4},Mint,{0,24,0});
    Emergency=Set.Light({166,354,182},{1,.12f,.026f},640,372,true);
    Set.Fixed=false;
    Set.Materials.Reset();
    CaseActor=Set.Case(Lid,Handle);
    CaseActor->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    CaseActor->GetStaticMeshComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Set.Materials.Reset();
    auto* Fill=Set.Light({0,0,0},{.96f,.95f,.87f},3.8f,52.f);
    Fill->AttachToActor(View,FAttachmentTransformRules::KeepRelativeTransform);
    Fill->SetActorRelativeLocation({6,-11,9});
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
    Set.Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/Depot/M_metal_plate_02.M_metal_plate_02"));
    Glove=Set.Hand();
    View->GetCameraComponent()->SetEnableFirstPersonScale(true);
    View->GetCameraComponent()->SetEnableFirstPersonFieldOfView(true);
    Sleeve=Set.Part(Grip,{50,14,14},Ink,FRotator::ZeroRotator,Set.Ball);
    CreateHands();
    Lamp=Set.Light({679,-34,205},{1,.81f,.58f},760,302,true);
}

void ALiftPlayer::AnimateDepot(double Now,bool Holding)
{
    using LastLift::Conditions;
    const double Progress=Holding ? 1. : Run.Busy() ? (Now-Run.Pressed)/Run.Setup.Duration() : 0.;
    auto Pivot=[](AStaticMeshActor* Piece,FVector Axis,double Angle)
    {
        const FQuat Q(FVector::ForwardVector,FMath::DegreesToRadians(Angle));
        Piece->GetRootComponent()->SetRelativeLocationAndRotation(Axis-Q.RotateVector(Axis),Q);
    };
    Pivot(Lid,{0,-10.3134,11.9594},24.*(1.-Conditions::Ease(Progress/.41)));
    Pivot(Handle,{0,0,20.526},-86.*Conditions::Ease((Progress-.28)/.43));
    const double Open=Holding ? Conditions::Ease((Now-Run.Pressed-Run.Setup.Duration()-.27)/1.15) : 0.;
    DoorLeft->SetActorLocation({-445,-50.-96*Open,110});
    DoorRight->SetActorLocation({-445,50.+96*Open,110});
    CastChecked<UPointLightComponent>(Cabin->GetLightComponent())->SetIntensity(180+1080*Open);
}

void ALiftPlayer::Present(double Now)
{
    const bool Holding = Run.State == LastLift::Phase::Carry || Run.State == LastLift::Phase::Won;
    const bool Visible = Run.Busy() || Holding;
    auto* Camera=View->GetCameraComponent();
    Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView,Shift.Sprint ? 98.f : 90.f,
        GetWorld()->GetDeltaSeconds(),6.f));
    Torch->SetVisibility(TorchOn);
    for (auto& Source : Mains)
        Source->GetLightComponent()->SetVisibility(!Shift.Disk);
    Cipher->GetStaticMeshComponent()->SetVisibility(!Shift.Disk,true);
    CastChecked<UPointLightComponent>(DiskGlow->GetLightComponent())->SetIntensity(
        Shift.Disk ? 32 : 176+38*FMath::Sin(Now*(Shift.Scan>0 ? 7. : 2.)));
    for (int I=0;I<Guides.Num();++I)
        CastChecked<UPointLightComponent>(Guides[I]->GetLightComponent())->SetIntensity(
            Holding ? 92+80*FMath::Sin(Now*4+I*1.52) : 0);
    Camera->SetFirstPersonScale(Visible ? 1.f : .43f);
    Camera->SetFirstPersonFieldOfView(Visible ? 90.f : float(98.-23.*Motion.Alpha()));
    Kit->GetStaticMeshComponent()->SetVisibility(!Supplies.Packed,true);
    CastChecked<UPointLightComponent>(Emergency->GetLightComponent())->SetIntensity(
        Shift.Disk ? 940.f+420.f*FMath::Sin(Now*4.) :
        440.f+180.f*FMath::Sin(Now*3.)+(FMath::Fmod(Now,5.3)<.18 ? -224.f : 0.f));
    Sidearm->GetStaticMeshComponent()->SetVisibility(!Visible,true);
    const FRotator Facing(0,Look.Yaw,0);
    FVector Target = Grip;
    if (Holding)
    {
        const double T = LastLift::Conditions::Ease((Now-Run.Pressed-Run.Setup.Duration())/.32);
        const double Walk=Velocity.Size()/275.;
        const FVector Local(65+Walk*1.3*FMath::Cos(PI*Gait),34+Walk*2.1*FMath::Sin(PI*Gait),
            -72+1.1*FMath::Sin(Now*3.)+Walk*1.4*FMath::Cos(2*PI*Gait));
        const FVector Center = FMath::Lerp(BoxHome,Eye+Facing.RotateVector(Local),T);
        const FRotator Turn(0,Facing.Yaw*T,Walk*2.8*T*FMath::Sin(PI*Gait));
        CaseActor->SetActorLocationAndRotation(Center,Turn.Quaternion()*FRotator(0,90,0).Quaternion());
        Target = Center + Turn.RotateVector(Grip-BoxHome);
    }
    else CaseActor->SetActorLocationAndRotation(BoxHome,FRotator(0,90,0));
    if (!Visible)
    {
        const double Z=Motion.Alpha(), K=Motion.Pulse();
        const double Walk=Velocity.Size()/275.;
        const double Bob=Walk*FMath::Sin(Gait*PI);
        const FVector Rest(38,16.2+Drift.X+.39*Bob,
            -17.8+Drift.Y+.14*FMath::Sin(Now*2.8)+.22*Walk*FMath::Sin(Gait*2*PI));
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
        Sleeve->SetActorScale3D(FVector((FVector::Dist(Elbow,Wrist)+8)/100.,.114,.118));
        PoseGlove(.81);
    }
    else
    {

        const FVector Home=Eye+Look.RotateVector(FVector(32,23,-29));
        const auto Pose=Run.Setup.Sample(Now-Run.Pressed);
        const FVector Hand=FMath::Lerp(Home,Target+Facing.RotateVector(FVector(-6.4,0,3.6)),Pose.Reach)
            + FVector(-2,24,-3)*Pose.Offset + FVector(0,0,34*Pose.Reach*(1-Pose.Reach));
        Glove->SetActorLocationAndRotation(Hand,Facing);
        PoseGlove(Holding ? .97 : .12+.83*LastLift::Conditions::Ease(((Now-Run.Pressed)/Run.Setup.Duration()-.64)/.36));
        const FVector Elbow=Eye+Facing.RotateVector(FVector(10,26,-43));
        const FVector Wrist=Hand-Facing.Vector()*7.;
        Sleeve->SetActorLocationAndRotation((Elbow+Wrist)*.5,(Wrist-Elbow).Rotation());
        Sleeve->SetActorScale3D(FVector((FVector::Dist(Elbow,Wrist)+9)/100.,.123,.12));
    }
    AnimateRail(Now);
    AnimateDepot(Now,Holding);
    UpdateFeedback();
    CastChecked<UPointLightComponent>(Lamp->GetLightComponent())->SetIntensity(
        Now-CueTime < .65 ? 245.f : 760.f);
}
