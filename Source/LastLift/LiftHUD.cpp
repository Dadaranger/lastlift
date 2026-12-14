#include "LiftMode.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

using LastLift::Phase;

void ALiftHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Player = Cast<ALiftPlayer>(GetOwningPlayerController());
    if (!Player || !Canvas) return;
    const auto& Run = Player->Run;
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float S = FMath::Clamp(FMath::Min(H/720.f,W/1200.f),.74f,2.6f);
    const float Width = W/S, Height=H/S;
    const double Now = GetWorld()->GetTimeSeconds();
    const int32 Left = FMath::CeilToInt32(Run.Remaining(Now));
    const FLinearColor Base(.006f,.012f,.014f,.83f), White(.94f,.94f,.88f);
    const FLinearColor Orange(1,.48f,.08f), Muted(.52f,.63f,.62f), Green(.29f,.98f,.65f);
    const bool Returning = Run.State == Phase::Carry || Run.State == Phase::Won;
    const FLinearColor Accent = Returning ? Green : Orange;
    auto Panel=[&](float X,float Y,float A,float B,FLinearColor C) {
        DrawRect(C,X*S,Y*S,A*S,B*S);
    };
    auto Label=[&](const FString& Text,float X,float Y,float Size,FLinearColor C,bool Center=false) {
        float TW=0,TH=0;
        GetTextSize(Text,TW,TH,nullptr,S*Size);
        const float PX=X*S-(Center ? TW/2 : 0);
        DrawText(Text,FLinearColor(0,0,0,.65f),PX+1,Y*S+1,nullptr,S*Size);
        DrawText(Text,C,PX,Y*S,nullptr,S*Size);
    };
    if (Player->IntroProgress < 1.f)
    {
        const float P = Player->IntroProgress;
        const float Mid = Height*.5f;
        Panel(0,0,Width,Height,{.004f,.009f,.013f,.998f});
        for (int I=0; I<16; ++I)
            Panel(Width-126,Mid-136+I*17,I%5==0 ? 72 : 24,2,{.11f,.15f,.14f});
        Panel(72,Mid-124,6,181,Orange);
        Label(TEXT("B    /    07       +       LOGISTICS   DIVISION"),104,Mid-125,1.16f,Orange);
        Label(TEXT("LAST LIFT"),99,Mid-93,5.2f,White);
        Label(TEXT("末班货梯     /     07 号档案室"),104,Mid+17,1.65f,White);
        Label(TEXT("直行取回档案箱，沿标线返回货梯。右侧检修区有额外补给。"),104,Mid+101,1.25f,Muted);
        Label(TEXT("WASD  移动     左键  射击     按住右键  瞄准     E  拿取     R  重开"),104,Mid+144,1.13f,White);
        Panel(72,Height-64,Width-144,3,{.08f,.12f,.12f});
        Panel(72,Height-64,(Width-144)*P,3,Orange);
        return;
    }
    if (Run.Ended())
    {
        Panel(0,0,Width,Height,{.003f,.008f,.01f,.68f});
        const float Mid=Height*.5f;
        Label(TEXT("L A S T   L I F T     /     0 7"),Width/2,Mid-111,1.03f,Accent,true);
        Panel(Width/2-24,Mid-79,48,3,Accent);
        Label(Returning ? TEXT("档案已入库") : TEXT("错过末班货梯"),Width/2,Mid-54,2.65f,White,true);
        Label(FString::Printf(TEXT("累计入库    档案 %02d     补给 %02d"),Run.Bank,Player->Supplies.Stored),Width/2,Mid+14,1.32f,Muted,true);
        Label(TEXT("[ R ]   再来一局          [ ESC ]   退出"),Width/2,Mid+88,1.15f,White,true);
        return;
    }
    const auto Timer = Left <= 10 ? FLinearColor(1,.18f,.06f) : White;
    Panel(32,30,234,71,Base);
    Panel(32,30,4,71,Accent);
    Label(Returning ? TEXT("02    /    EXTRACTION") : TEXT("01    /    DISPATCH"),51,40,.985f,Accent);
    Label(Returning ? TEXT("返回 01 号货梯") : TEXT("取回橙色档案箱"),50,63,1.38f,White);
    if (Player->InAnnex() || Player->Supplies.Packed)
    {
        Panel(32,105,234,32,Base);
        Label(Player->Supplies.Packed ? TEXT("补给已装包   /   撤离后入库") : TEXT("检修区   /   搜索补给"),48,110,1.1f,Green);
    }
    Panel(Width-188,30,156,71,Base);
    Label(FString::Printf(TEXT("%02d:%02d"),Left/60,Left%60),Width-171,39,1.97f,Timer);
    Label(TEXT("LIFT"),Width-91,43,.95f,Muted);
    Label(FString::Printf(TEXT("/ %02d"),Run.Bank),Width-91,61,.94f,White);
    Panel(Width-172,86,124,3,{.12f,.14f,.13f});
    Panel(Width-172,86,124*Run.Remaining(Now)/LastLift::Round::Limit,3,Left<=10 ? Timer : Accent);
    const float X=Width*.5f,Y=Height*.5f;
    if ((Run.State == Phase::Ready && Player->InReach) || (Player->NearKit && !Player->Supplies.Packed))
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
        if (Now-Run.Start<6. && Focus<.1f && !Player->Motion.Shots)
        {
            Panel(32,Height-76,239,39,Base);
            Label(TEXT("左键  射击      按住右键  瞄准"),45,Height-68,1.15f,White);
        }
    }
    if (Player->DebugPanel || Now < Player->ShowSensitivityUntil)
    {
        Panel(32,143,405,Player->DebugPanel ? 67 : 36,Base);
        Label(FString::Printf(TEXT("X  %d%%   [ ]          Y  %d%%   Shift+[ ]"),Player->MouseX.Percent,Player->MouseY.Percent),46,151,1.04f,White);
    }
    if (Player->DebugPanel)
        Label(FString::Printf(TEXT("F2  %s      F3  %s      F4  %s      F1  隐藏"),
            Run.Setup.Rookie ? TEXT("新手") : TEXT("熟手"),
            Run.Setup.Scared ? TEXT("受惊") : TEXT("平静"),
            Run.Setup.VariantB ? TEXT("B") : TEXT("A")),46,180,1.04f,Orange);
}
