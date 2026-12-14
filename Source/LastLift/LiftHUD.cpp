#include "LiftMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"

using LastLift::Phase;

void ALiftHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Player = Cast<ALiftPlayer>(GetOwningPlayerController());
    if (!Player || !Canvas) return;
    const auto& Run = Player->Run;
    const auto& Job=Player->Shift;
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float S = FMath::Clamp(FMath::Min(H/720.f,W/1200.f),.74f,2.6f);
    const float Width = W/S, Height=H/S;
    const double Now = GetWorld()->GetTimeSeconds();
    const int32 Left = FMath::CeilToInt32(Run.Remaining(Now));
    const FLinearColor Base(.008f,.011f,.011f,.62f), White(.94f,.94f,.88f);
    const FLinearColor Orange(.94f,.61f,.26f), Muted(.52f,.63f,.62f), Green(.60f,.79f,.55f);
    const bool Returning = Run.State == Phase::Carry || Run.State == Phase::Won;
    const FLinearColor Ice(.62f,.74f,.75f), Red(1.f,.24f,.12f);
    const FLinearColor Accent = Returning ? Green : Orange;
    auto Panel=[&](float X,float Y,float A,float B,FLinearColor C) {
        DrawRect(C,X*S,Y*S,A*S,B*S);
    };
    auto Label=[&](const FString& Text,float X,float Y,float Size,FLinearColor C,bool Center=false) {
        if(!DisplayFont && GEngine->GetSmallFont())
        {
            DisplayFont=DuplicateObject<UFont>(GEngine->GetSmallFont(),this);
            DisplayFont->LegacyFontSize*=3;
        }
        UFont* Face=Size*S>=1.22f ? DisplayFont.Get() : nullptr;
        const float Scale=S*Size/(Face ? 3.f : 1.f);
        float TW=0,TH=0;
        GetTextSize(Text,TW,TH,Face,Scale);
        const float PX=X*S-(Center ? TW/2 : 0);
        DrawText(Text,FLinearColor(0,0,0,.65f),PX+1,Y*S+1,Face,Scale);
        DrawText(Text,C,PX,Y*S,Face,Scale);
    };
    const auto& Rail=Player->Rail;
    const FVector Here=Player->LocationOnMap();
    const bool Outside=Here.Y < -305;
    const auto Goods=[&](int I){
        return Rail.Item(I)==0 ? TEXT("核心") : Rail.Item(I)==1 ? TEXT("光纤") : TEXT("电池");
    };
    if (Player->IntroProgress < 1.f)
    {
        const float P=Player->IntroProgress;
        Panel(0,0,Width,46,Base);
        Panel(0,Height-205,Width,205,{.003f,.008f,.013f,.91f});
        for(int I=0; I<80; ++I)
        {
            const int Y0=FMath::RoundToInt(S*(46+I*(Height-251)/80));
            const int Y1=FMath::RoundToInt(S*(46+(I+1)*(Height-251)/80));
            DrawRect({.002f,.006f,.012f,.04f+.59f*I*I/6400},0,Y0,W,Y1-Y0);
        }
        Label(TEXT("LAST LIFT     /     SECTOR  09                                   TRANSIT AUTHORITY"),48,11,1.02f,White);
        Label(TEXT("04   /   FREIGHT"),Width-230,11,1.f,Orange);
        Panel(58,Height-354,6,111,Orange);
        Label(TEXT("余晖快线"),85,Height-371,3.62f,White);
        Label(TEXT("A F T E R G L O W       /       09     高架货运站"),89,Height-283,1.18f,Orange);
        Label(TEXT("主任务      07 档案室  →  01 货梯"),60,Height-177,1.34f,White);
        Label(TEXT("直行拿橙箱，在绿线内停留两秒。"),60,Height-134,1.12f,Muted);
        Label(FString::Printf(TEXT("高风险      左转抢 %c 柜核心  →  09 快线"),'A'+Rail.Route),Width*.51,Height-177,1.34f,Orange);
        Label(TEXT("带核心和档案箱登车，额外奖励 1,200 CR。"),Width*.51,Height-134,1.12f,White);
        Label(TEXT("WASD   移动     SHIFT   冲刺     CTRL   慢走     E   搜取     TAB   地图     Q   延缓回收"),60,Height-77,1.05f,Muted);
        Panel(60,Height-29,Width-120,3,Muted);
        Panel(60,Height-29,(Width-120)*P,3,Orange);
        return;
    }
    if (Run.Ended())
    {
        Panel(0,0,Width,Height,{.003f,.008f,.01f,.68f});
        const float Mid=Height*.5f;
        const float L=Width/2-258;
        Panel(L,Mid-182,516,364,Base);
        Panel(L,Mid-182,516,4,Returning ? Green : Red);
        Label(Rail.Express ? TEXT("09   /   EXPRESS      +      REPORT") : TEXT("01   /   LAST LIFT      +      REPORT"),L+30,Mid-159,1.f,Muted);
        Label(Returning ? (Rail.Express ? TEXT("快线撤离成功") : TEXT("货梯撤离成功")) :
            (Rail.Air<=0 ? TEXT("供氧耗尽") : TEXT("错过末班车")),L+29,Mid-128,1.88f,White);
        Label(FString::Printf(TEXT("+%d CR"),Job.LastPayout),L+335,Mid-119,1.5f,Returning ? Green : Red);
        Label(FString::Printf(TEXT("%.1f 秒    /    站台货物 %d    /    奖励 %d CR"),Run.Finished-Run.Start,
            Rail.Cargo(),Rail.Bonus),L+30,Mid-72,1.13f,White);
        Label(Returning ? FString::Printf(TEXT("连续撤离 × %d     /     单局最高 %d CR"),Rail.Streak,Rail.Best) :
            FString(TEXT("本局物资遗失，连胜中断，账户余额保留")),L+30,Mid-38,1.05f,Returning ? Green : Red);
        Panel(L+30,Mid-5,456,1,Muted);
        Label(FString::Printf(TEXT("账户余额    %d CR"),Job.Credits),L+30,Mid+5,1.28f,White);
        Label(Job.Harness ? TEXT("已装备承重背带") : TEXT("[ B ]   承重背带   2,800 CR    /    减轻负重影响"),
            L+30,Mid+47,1.07f,Job.Harness || Job.Credits>=Job.Price ? Green : Muted);
        Label(Rail.Filter ? TEXT("已装备滤芯") : TEXT("[ V ]   高效滤芯   4,200 CR    /    耗氧降低 40%"),
            L+30,Mid+78,1.07f,Rail.Filter || Job.Credits>=Rail.Cost ? Green : Muted);
        Label(TEXT("[ R ]  下一班                     [ ESC ]  退出"),L+30,Mid+124,1.16f,Orange);
        return;
    }
    const auto Timer = Left <= 10 ? FLinearColor(1,.18f,.06f) : White;
    Panel(32,30,204,59,Base);
    Panel(32,30,2,59,Accent);
    Label(Returning ? TEXT("02    /    EXTRACTION") : TEXT("01    /    DISPATCH"),46,36,.92f,Accent);
    Label(Returning ? (Rail.Core() ? TEXT("前往 09 或 01") : TEXT("返回 01 号货梯")) : TEXT("取回橙色档案箱"),46,55,1.21f,White);
    if (Player->InAnnex() || Player->Supplies.Packed)
    {
        Panel(32,105,234,32,Base);
        Label(Player->Supplies.Packed ? TEXT("补给已装包   /   撤离后入库") : TEXT("检修区   /   搜索补给"),48,110,1.1f,Green);
    }
    Panel(Width-167,30,135,54,Base);
    Label(FString::Printf(TEXT("%02d:%02d"),Left/60,Left%60),Width-155,39,1.68f,Timer);
    Label(TEXT("LIFT"),Width-83,36,.95f,Muted);
    Label(Job.Disk ? TEXT("LOCK") : TEXT("/ 01"),Width-83,53,.94f,Job.Disk ? Red : White);
    Panel(Width-167,82,135,3,{.12f,.14f,.13f});
    Panel(Width-167,82,135*Run.Remaining(Now)/FMath::Max(1.,Run.Cutoff),3,Left<=10 ? Timer : Accent);
    const float X=Width*.5f,Y=Height*.5f;
    const bool Kit=Player->Supplies.Packed;
    const int Value=Rail.Cargo()+Job.Value(Kit)-(Returning ? 0 : 600);
    if (Job.Disk || Player->InAnnex())
    {
        Panel(Width-254,106,222,33,Base);
        Label(Job.Disk ? (Job.Overtime ? TEXT("提前封梯   /   补给 +5 秒") : TEXT("提前封梯   /   立即撤离")) : TEXT("04   配电间   /   搜取加密盘"),Width-242,112,1.f,Job.Disk ? Red : Ice);
    }
    if (Job.Disk || Player->TorchOn)
        Label(Player->TorchOn ? TEXT("F  /  手电已开") : TEXT("F  /  手电已关"),Width-145,Height-115,1.f,Ice);
    Panel(32,Height-74,188,44,Base);
    Label(Job.Tired ? TEXT("恢复中") : Job.Sprint ? TEXT("冲刺") : Player->SlowWalk ? TEXT("慢走") : TEXT("体力"),43,Height-68,1.03f,Job.Tired ? Red : White);
    Label(FString::Printf(TEXT("%.1f KG"),(Returning ? 8. : 0.)+(Kit ? 2. : 0.)+(Job.Disk ? 4. : 0.)+2*Rail.Count()),143,Height-68,1.f,Muted);
    Panel(43,Height-42,165,2,Muted);
    Panel(43,Height-42,165*Job.Stamina,2,Job.Tired ? Red : White);
    Panel(Width-221,Height-74,189,44,Base);
    Label(TEXT("TAB    /    背包"),Width-210,Height-61,.97f,Muted);
    Label(FString::Printf(TEXT("%d CR"),Value),Width-123,Height-64,1.16f,Value ? Orange : White);
    if(Outside || Rail.Core())
    {
        const float Top=Player->InAnnex() || Kit ? 142 : 106;
        Panel(32,Top,263,Outside ? 110 : 63,Base);
        Label(Rail.Core() ? (Rail.Docked() ? FString(TEXT("09    快线已到站")) : FString::Printf(TEXT("09    快线进站  %.1fs"),Rail.ETA())) :
            Rail.Available(Rail.Route) ? FString::Printf(TEXT("左侧站台    /    %c 柜核心"),'A'+Rail.Route) : FString(TEXT("核心已被回收   /   走货梯")),46,Top+7,1.09f,Orange);
        Label(Rail.Target<0 ? FString(TEXT("回收结束")) : FString::Printf(TEXT("%c 柜回收 %.1fs   %s"),'A'+Rail.Target,Rail.UntilPickup(),
            Rail.Delayed ? TEXT("已延缓") : TEXT("Q +8s")),46,Top+34,1.f,White);
        if(Outside)
        {
            Label(FString::Printf(TEXT("O2  %03d    /    %s"),int(Rail.Air),Here.Y<-900 ? TEXT("露天耗氧") : TEXT("棚下补氧中")),46,Top+61,1.f,Rail.Air<30 ? Red : Ice);
            Panel(46,Top+92,231,4,Muted);
            Panel(46,Top+92,2.31f*Rail.Air,4,Rail.Air<30 ? Red : Ice);
        }
    }
    if(Outside && Rail.Near>=0)
    {
        Panel(X-172,Y+96,344,57,Base);
        Label(Rail.Count()==2 ? FString(TEXT("额外货位已满")) :
            FString::Printf(TEXT("按住 E    /    %c   %s     %d CR"),'A'+Rail.Near,Goods(Rail.Near),Rail.Price(Rail.Near)),X,Y+105,1.16f,Orange,true);
        Panel(X-153,Y+138,306*Rail.Progress/Rail.SearchTime,4,Orange);
    }
    if(LastLift::Rail::Platform(Here.X,Here.Y) && Job.Exit==0)
        Label(!Returning ? TEXT("需携带 07 档案箱") : !Rail.Core() ? TEXT("需要站台核心") : TEXT("等待列车进站"),X,Y+68,1.3f,Orange,true);
    if (Job.Exit>0 || Job.Scan>0 || Player->NearDisk || Run.Busy())
    {
        const double Ratio=Job.Exit>0 ? Job.Exit/Job.ExitTime : Run.Busy() ? (Now-Run.Pressed)/Run.Setup.Duration() : Job.Scan/Job.ScanTime;
        const auto Tint=Job.Exit>0 ? Green : Run.Busy() ? Orange : Ice;
        const float DY=Y+(Player->NearDisk ? 183 : 66);
        Panel(X-171,DY,342,57,Base);
        Label(Job.Exit>0 ? (Player->OnRail ? TEXT("09 快线    /    正在登车") : TEXT("正在撤离   /   留在绿线内")) : Run.Busy() ? TEXT("正在收取档案") :
            (Kit ? TEXT("按住 E  取盘   /   最多剩 17 秒") : TEXT("按住 E  取盘   /   最多剩 12 秒")),X,DY+12,1.18f,Tint,true);
        Panel(X-145,DY+42,290,4,{.12f,.16f,.18f});
        Panel(X-145,DY+42,290*Ratio,4,Tint);
    }
    else if ((Run.State == Phase::Ready && Player->InReach) || (Player->NearKit && !Player->Supplies.Packed))
    {
        Panel(X-89,Y+64,178,43,Base);
        Panel(X-82,Y+71,29,29,Orange);
        DrawText(TEXT("E"),FLinearColor::Black,(X-73)*S,(Y+74)*S,nullptr,1.3f*S);
        Label(Player->NearKit ? TEXT("搜取补给") : TEXT("拿起档案箱"),X-41,Y+74,1.23f,White);
    }
    if (Run.State==Phase::Ready)
    {
        const float Focus=Player->Motion.Alpha();
        const float Gap=6+12*FMath::Abs(Player->Motion.Pulse());
        const FLinearColor Reticle(1,1,.92f,.78f*(1-Focus));
        for (float D : {-1.f,1.f})
        {
            Panel(X+D*(Gap+2)-2,Y-.65f,4,1.3f,Reticle);
            Panel(X-.65f,Y+D*(Gap+2)-2,1.3f,4,Reticle);
        }
        if (Focus<.9f) Panel(X-1,Y-1,2,2,White);
    }
    const double Yaw=Player->Heading();
    const auto Bearing=[&](double B){return FRotator::NormalizeAxis(B-Yaw);};
    const auto Goal=Returning ? (Rail.Core() ? FVector(-900,-1500,165) : FVector(-330,0,165)) : FVector(760,0,165);
    const float Dir=Bearing((Goal-Here).Rotation().Yaw);
    if (Player->Motion.Alpha()<.5 && Job.Exit==0)
    {
        Panel(X-126,12,252,32,Base);
        for (int I=0;I<72;++I)
        {
            const double A=Bearing(I*5.);
            if (FMath::Abs(A)>46) continue;
            const float U=X+A*2.5;
            Panel(U,15,1,I%3 ? 4 : 9,Muted);
            if(I%6==0) Label(FString::Printf(TEXT("%03d"),I*5),U,25,.86f,Muted,true);
        }
        Panel(X-1,12,2,13,White);
        const float Marker=X+FMath::Clamp(Dir,-46.f,46.f)*2.5f;
        Panel(Marker-5,42,10,3,Accent);
        if (FMath::Abs(Dir)>46) Panel(Marker+(Dir<0 ? -8 : 5),38,3,8,Accent);
    }
    if (Player->MapOpen)
    {
        const float L=X-412,T=Y-214;
        Panel(0,0,Width,Height,{.002f,.005f,.009f,.58f});
        Panel(L,T,824,428,{.007f,.018f,.023f,.98f});
        Label(TEXT("B  /  07     +     设施平面图"),L+25,T+16,1.35f,White);
        Label(FString::Printf(TEXT("封梯   %02d:%02d"),Left/60,Left%60),L+664,T+16,1.3f,Timer);
        Panel(L+25,T+55,774,1,Muted);
        const float A=L+207,B=T+301;
        auto Room=[&](int X0,int Y0,int DX,int DY,FLinearColor C){
            Panel(A+X0*.128f,B+Y0*.128f,DX*.128f,DY*.128f,C);
        };
        const FLinearColor Tile(.082f,.136f,.155f);
        for(int I=0;I<16;++I) Panel(L+32+I*30,T+70,1,331,{.014f,.032f,.04f});
        for(int I=0;I<12;++I) Panel(L+32,T+70+I*30,451,1,{.014f,.032f,.04f});
        Room(-1100,-1790,2600,1470,Tile);
        Room(-1100,-1790,380,440,{.02f,.29f,.19f});
        Room(-1100,-900,2600,570,{.055f,.085f,.1f});
        Room(-305,-860,193,250,Base);
        Room(665,-860,190,250,Base);
        Room(-430,-146,805,292,Tile);
        Room(350,-280,570,580,Tile);
        Room(-117,110,220,210,Tile);
        Room(-150,300,386,405,Tile);
        Room(201,510,160,195,Tile);
        Room(276,325,379,380,Tile);
        Room(392,260,184,129,Tile);
        Room(-430,-146,166,292,{.02f,.29f,.19f});
        Room(-100,-360,200,220,Tile);
        Room(391,-360,200,120,Tile);
        Label(TEXT("09"),A-117,B-212,1.1f,Green,true);
        Label(TEXT("01"),A-46,B-11,1.05f,Green,true);
        Label(TEXT("07"),A+83,B-11,1.09f,Orange,true);
        Label(TEXT("03"),A+6,B+48,1.08f,Green,true);
        Label(TEXT("04"),A+61,B+48,1.08f,Ice,true);
        for(int I=0;I<3;++I)
        {
            const float U=A+.128*Rail.Bay(I);
            Label(FString::Printf(TEXT("%c %s"),'A'+I,Goods(I)),U,B-170,1.04f,Rail.Has(I) ? Green : !Rail.Available(I) ? Muted : Rail.Route==I ? Orange : White,true);
            if(I==Rail.Target) Panel(U-22,B-144,44,3,Red);
        }
        const float PX=A+Here.X*.128,PY=B+Here.Y*.128;
        const FVector V=FRotator(0,Yaw,0).Vector();
        DrawLine(PX*S,PY*S,(PX+19*V.X)*S,(PY+19*V.Y)*S,White,2*S);
        Panel(PX-6,PY-6,12,12,Base);
        Panel(PX-4,PY-4,8,8,White);
        const float Col=L+519;
        Label(TEXT("携行清单    /    CARGO"),Col,T+77,1.13f,Muted);
        auto Row=[&](int Id,const TCHAR* Item,int CR,bool Got){
            const float Z=T+117+Id*46;
            Panel(Col,Z,275,37,{.024f,.047f,.055f});
            Panel(Col,Z,4,37,Got ? Green : Muted);
            Label(Item,Col+15,Z+7,1.12f,Got ? Green : White);
            Label(FString::Printf(TEXT("%d"),CR),Col+209,Z+7,1.1f,Got ? Green : Muted);
        };
        Row(0,TEXT("07   档案箱    必需"),600,Returning);
        Row(1,TEXT("03   医疗包    +5 秒"),350,Kit);
        Row(2,TEXT("04   加密盘    选取"),1450,Job.Disk);
        Label(FString::Printf(TEXT("站台货位  %d / 2      %d CR"),Rail.Count(),Rail.Cargo()),Col,T+258,1.04f,Ice);
        Label(FString::Printf(TEXT("已携带    %d CR"),Value),Col,T+289,1.32f,Orange);
        Label(TEXT("核心 + 档案箱可走 09 快线"),Col,T+330,1.f,White);
        Label(TEXT("红线标记下一处回收柜"),Col,T+356,.98f,Muted);
        Label(TEXT("松开 TAB 返回     /     计时继续"),Col,T+389,.98f,Muted);
    }
    if (Player->DebugPanel || Now < Player->ShowSensitivityUntil)
    {
        Panel(32,143,405,Player->DebugPanel ? 67 : 36,Base);
        Label(FString::Printf(TEXT("X %d%%  [ ]    Y %d%%  Shift+[ ]    I  %s"),Player->MouseX.Percent,Player->MouseY.Percent,Player->Inverted ? TEXT("已反转") : TEXT("正常")),46,151,1.04f,White);
    }
    if (Player->DebugPanel)
        Label(FString::Printf(TEXT("F2  %s      F3  %s      F4  %s      F1  隐藏"),
            Run.Setup.Rookie ? TEXT("新手") : TEXT("熟手"),
            Run.Setup.Scared ? TEXT("受惊") : TEXT("平静"),
            Run.Setup.VariantB ? TEXT("B") : TEXT("A")),46,180,1.04f,Orange);
}
