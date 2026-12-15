// Included inside ALiftPlayer::CreateRoom, sharing the depot's finish cache.
{
    auto& W=Set;
    auto Strip=[&](FVector P,FVector S,Color C){
        W.Luminous(W.Part(P,S,White),C);
    };
    W.Concrete({200,-1050,-10},{2600,1500,20},{.49f,.56f,.61f},true);
    W.Concrete({0,-229,-5},{234,143,10},Paint,true);
    for(double X:{-114.,104.}) W.Part({X,-230,147},{10,144,300},Teal);
    for(auto P:{FVector(-600,-305,155),FVector(244,-305,155),FVector(1050,-305,155)})
        W.Concrete(P,{P.X<0 ? 1000. : P.X<300 ? 288. : 900.,14,310},Paint);
    for(double X:{0.,490.})
    {
        W.Part({X,-318,263},{218,20,82},Ink);
        W.Mark({X,-330,259},X==0 ? TEXT("01   /   LIFT") : TEXT("07   /   ARCHIVE"),23,White,-90);
        Strip({X,-331,225},{182,4,3},Mint);
    }
    W.Part({0,-152,262},{232,20,78},Ink);
    W.Mark({0,-138,252},TEXT("09    /    SKYLINE"),22,Safety,90);
    W.Light({0,-213,189},{1,.36f,.12f},570,283);
    W.Part({198,-586,361},{2600,591,24},Teal);
    for(double X:{-1088.,1488.})
    {
        W.Concrete({X,-1050,119},{24,1480,238},Paint);
        W.Part({X,-1050,245},{25,1480,13},Rust);
    }
    for(int I=0;I<9;++I)
    {
        const double X=-990.+I*297;
        W.Part({X,-586,333},{18,568,38},Steel);
        W.Part({X,-836,310},{22,123,7},Ink);
        Strip({X,-836,305},{13,110,3},{1.6f,2.2f,3});
        W.Part({X,-1060,.25},{2,1420,.44},Ink);
        if(I%2==0) W.Light({X,-690,265},{.72f,.82f,.89f},5400,718,true);
    }
    for(double X:{-208.,760.})
    {
        W.Concrete({X,-735,163},{89,84,350},Paint);
        W.Part({X,-735,57},{135,180,114},Steel);
        W.Part({X,-735,108},{143,186,14},Safety);
        W.Mark({X,-690,226},TEXT("09"),48,Paper,90);
        // Back face points players returning from the cache bays to the nearest door.
        // Readers face +Y here, so west (-X) is on their right.
        W.Part({X,-781,232},{150,3,34},Ink);
        W.Mark({X,-784,232},X<0 ? TEXT("<   01  LIFT") : TEXT("07  ARCHIVE   >"),17,Safety,-90);
        W.Asset(TEXT("cement_bag"),{X,-805,115},92,.58);
        for(double D:{-1.,1.}) W.Part({X+D*42,-687,215},{8,9,220},Rust);
    }
    W.Part({200,-867,330},{2590,30,51},Steel);
    W.Part({200,-888,344},{2590,9,17},Rust);
    for(double Y : {-900.,-1645.,-1710.}) W.Part({200,Y,.52},{2580,7,.7},Safety);
    for(int I=0;I<32;++I) W.Part({-1040.+I*80,-1680,.56},{32,52,.6},Paper,{0,25,0});
    for(double X:{-550.,200.,950.})
    {
        W.Asset(TEXT("wooden_crate_02"),{X,-1220,.1},1.);
        W.Asset(TEXT("wooden_crate_02"),{X,-1221,46.1},-2.);
        W.Part({X,-1220,93},{118,58,2},Steel);
        W.Part({X,-1190,67},{28,1,24},Ink);
        W.Mark({X,-1189,67},X<0 ? TEXT("A") : X>500 ? TEXT("C") : TEXT("B"),17,Paper,90);
        // The platform lies west of every bay; facing the crate (-Y), west is on the left.
        W.Part({X,-1190,24},{64,1,18},Ink);
        W.Mark({X,-1189,24},TEXT("<   09"),13,Safety,90);
        W.Light({X,-1045,202},{1,.81f,.58f},1250,450,true);
        W.Light({X,-1510,340},{.96f,.75f,.5f},4850,780,true);
        W.Fixed=false;
        auto* Cargo=W.Asset(TEXT("metal_toolbox"),{X,-1218,94},X<0 ? 176 : X>500 ? 183 : 1,1.19);
        Capsules.Add(Cargo);
        W.Fixed=true;
    }
    // Freight awaiting dispatch along the out-of-bounds service siding.
    W.Concrete({200,-2750,-84},{5200,1180,168},Paint,true);
    W.Concrete({200,-1976,-111},{5200,394,36},Steel,true);
    for(double Y:{-1900.,-2050.})
    {
        W.Part({200,Y,-70},{5200,12,28},Steel);
        W.Part({200,Y,-56},{5200,17,5},Edge);
    }
    for(int I=-21;I<=21;++I) W.Part({I*114.,-1980,-89},{31,285,14},Ink);
    for(int I=0;I<7;++I)
    {
        double X=-685.+I*356;
        W.Part({X,-1784,46},{6,6,92},Steel);
        if(I)
        {
            W.Part({X-178,-1784,89},{356,5,5},Steel);
            W.Part({X-178,-1784,39},{356,3,3},Steel);
        }
    }
    // Leave a clear view to the crane through a gap in the stacked timber.
    W.Asset(TEXT("industrial_storage_cart"),{-979,-2560,0},16);
    W.Asset(TEXT("industrial_storage_cart"),{1263,-2326,0},-14);
    W.Asset(TEXT("old_military_crate"),{418,-2430,0},11,1.14);
    W.Asset(TEXT("old_military_crate"),{412,-2435,34},9,1.14);
    for(double X:{-689.,-563.,-437.,676.,802.,928.})
    {
        const int CrateCount=X>900 || X<-600 ? 4 : X>800 ? 3 : 2;
        for(int I=0; I<CrateCount; ++I)
            W.Asset(TEXT("wooden_crate_02"),{X,-2390.+4*I,46.*I},3.*I-4.);
    }
    for(auto P:{FVector(-1130,-2285,0),FVector(-1064,-2285,0),FVector(-1090,-2350,0),FVector(1002,-2290,0)})
        W.Asset(TEXT("barrel_03"),P,P.X*.3);
    for(double X:{-1380.,-328.,1034.,1580.})
    {
        W.Part({X,-2912,280},{36,36,560},Steel);
        W.Part({X,-2912,52},{60,60,104},Paint);
        W.Part({X,-2850,548},{38,165,16},Ink);
        Strip({X,-2797,538},{30,51,4},{1.35f,1.19f,.88f});
    }
    W.Part({100,-2912,492},{4100,24,26},Rust);
    W.Part({100,-2912,468},{4100,20,9},Steel);
    for(double X:{-940.,0.,1000.})
        W.Light({X,-2300,470},{.82f,.84f,.89f},21000,1020,true);
    FRandomStream Litter(33);
    for(int I=0; I<112; ++I)
    {
        const double X=Litter.FRandRange(-1010,1390), Y=Litter.FRandRange(-1630,-864);
        const double Size=Litter.FRandRange(1.2,7.5);
        W.Part({X,Y,Size*.095},{Size,Size*.57,Size*.31},I%3 ? Steel : Paint,{9.,X,11.});
    }
    for(double X:{-900.,-208.,556.,1290.})
    {
        W.Light({X,-1120,385},{.69f,.74f,1.f},5400,790,true);
        for(int I=0; I<4; ++I)
            W.Part({X,-840.-165*I,.4},{3,61,.35},Paper);
    }
    W.Part({-900,-1565,1},{339,409,1},Teal);
    for(double X:{-1060.,-739.}) Strip({X,-1565,2},{6,403,2},Mint);
    Strip({-900,-1366,2},{324,6,2},Mint);
    W.Part({-1030,-1620,160},{28,55,320},Ink);
    W.Part({-900,-1620,281},{295,28,67},Teal);
    W.Mark({-900,-1603,278},TEXT("09    /    EXPRESS"),26,White,90);
    W.Light({-886,-1530,184},Mint,2800,551);
    // Photographic horizon. Near rails, gantries and suspended cables retain parallax.
    W.Fixed=false;
    auto* Sky=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/Finish/M_Horizon.M_Horizon"));
    check(Sky);
    for(auto P:{FVector(0,-14200,0),FVector(-12600,-6000,0),FVector(12600,-6000,0),FVector(0,-6000,11500),FVector(0,-6000,-5400)})
    {
        auto* Face=W.Part(P,P.X!=0 ? FVector(20,18000,25000) : P.Z!=0 ? FVector(26000,18000,20) : FVector(26000,20,25000),Ink);
        Face->GetStaticMeshComponent()->SetMaterial(0,Sky);
    }
    for(double X:{-1630.,1760.})
    {
        Strip({X,-2400,0},{38,38,1860},Ink);
        Strip({X,-2400,843},{532,24,28},Ink);
        Strip({X,-2400,940},{13,13,18},{3,.08f,.02f});
    }
    for(int J=0;J<3;++J)
    for(int I=0;I<20;++I)
    {
        auto Wire=[J](double T){return FVector(-1630+3390*T,-2400.+J*54,840.-(480+J*113)*T*(1-T));};
        FVector A=Wire(I*.05),B=Wire((I+1)*.05);
        W.Part((A+B)*.5,{3,3,(B-A).Size()+1},Rubber,FRotationMatrix::MakeFromZ(B-A).Rotator(),W.Pipe);
    }
    W.Parent=Shuttle=W.Part({0,-1980,125},{2050,334,310},Teal);
    W.Part({0,-1980,286},{2035,317,24},Steel);
    W.Part({0,-1810,83},{2050,10,18},Rust);
    for(int I=0; I<6; ++I) W.Part({0,-1808,17.+I*8},{2044,5,4},Steel);
    for(int I=-6; I<=6; ++I)
    {
        W.Part({I*150.+70,-1805,109},{3,5,211},Steel);
        if(I!=-4) W.Part({I*150.,-1805,247},{113,6,7},Edge);
    }
    W.Part({0,-1810,175},{2050,9,98},Ink);
    for(int I=-6;I<=6;++I)
    {
        if(I==-4) continue;
        Strip({I*150.,-1802,180},{118,7,68},{.046f,.063f,.065f});
        W.Part({I*150.,-1797,181},{5,5,74},Steel);
    }
    W.Part({-600,-1801,113},{196,18,226},Ink);
    W.Part({-600,-1790,115},{161,5,204},Teal);
    for(double Side:{-1.,1.})
    {
        Strip({-600+Side*75,-1786,115},{3,2,196},{.15f,.89f,.52f});
        W.Part({-600+Side*59,-1785,126},{3,3,159},Edge,FRotator::ZeroRotator,W.Pipe);
    }
    for(int I=0;I<8;++I)
        W.Part({-600,-1784,26.+6*I},{90,2,2},Ink);
    W.Mark({-600,-1785,146},TEXT("09"),42,Paper,90);
    for(double D:{-1.,1.})
    {
        W.Parent=Shuttle;
        W.Part({-600+D*102,-1794,114},{12,15,228},Edge);
        Strip({-600+D*98,-1784,119},{3,2,194},Mint);
        W.Parent=W.Part({-600+D*43,-1780,113},{85,8,220},Steel);
        TrainDoors.Add(W.Parent);
        W.Part({-600+D*43,-1774,150},{60,6,89},Rubber);
        Strip({-600+D*43,-1769,150},{53,3,81},{.028f,.041f,.046f});
        W.Part({-600+D*43,-1772,76},{85,9,19},Safety);
        W.Part({-600+D*4,-1770,113},{5,10,220},Ink);
    }
    W.Parent=Shuttle;
    Strip({-600,-1794,237},{184,7,5},{.52f,2.25f,1.6f});
    W.Mark({-346,-1795,253},TEXT("LL   /   RAPID TRANSIT"),19,Paper,90);
    W.Parent=nullptr;
    W.Light({-898,-1620,221},{.62f,.82f,1},3800,564);
    Headlight=W.Light({0,-1700,220},Mint,0,450);
    W.Parent=Courier=W.Part({0,0,0},{69,46,33},Safety);
    W.Part({0,0,-13},{77,52,14},Ink);
    Strip({0,25,3},{53,4,8},{4,.03f,.01f});
    for(double D:{-1.,1.})
    {
        W.Part({D*45,0,6},{23,18,10},Ink);
        W.Part({D*58,0,6},{37,37,16},Steel,FRotator::ZeroRotator,W.Pipe);
        Strip({D*58,0,-3},{22,22,3},{.14f,.92f,2});
        W.Part({D*28,0,-31},{5,6,26},Steel);
    }
    W.Parent=nullptr;
    Beacon=W.Light({0,0,0},{1,.07f,.02f},390,240);
    W.Fixed=true;
}
