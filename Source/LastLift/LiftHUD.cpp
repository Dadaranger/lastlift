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
    const float Scale = FMath::Clamp(H/660.f,1.f,2.f);
    const FLinearColor Mint(.33f,1,.70f);
    DrawRect({.015f,.025f,.04f,.86f},20,20,335*Scale,50*Scale);
    DrawText(FString::Printf(TEXT("LAST LIFT    /    %02d s    /    STORED  %02d"),
        FMath::CeilToInt32(Run.Remaining(GetWorld()->GetTimeSeconds())), Run.Bank),
        Mint,32,20+14*Scale,nullptr,Scale);
    FString Hint = TEXT("Find the orange case");
    if (Player->InReach) Hint = TEXT("[E]  Take case");
    if (Run.Busy()) Hint = TEXT("");
    if (Run.State == Phase::Carry) Hint = TEXT("Return to the green lift");
    if (Run.State == Phase::Won) Hint = TEXT("DELIVERED    /    [R] Restart");
    if (Run.State == Phase::Lost) Hint = TEXT("TIME UP    /    [R] Restart");
    DrawRect(FLinearColor::White,W/2-1,H/2-1,3,3);
    float TW, TH;
    GetTextSize(Hint,TW,TH,nullptr,Scale);
    if (!Hint.IsEmpty())
    {
        DrawRect({0,0,0,.72f},(W-TW)/2-16,H*.81f-10,TW+32,TH+20);
        DrawText(Hint,FLinearColor::White,(W-TW)/2,H*.81f,nullptr,Scale);
    }
    if (Player->DebugPanel)
        DrawText(FString::Printf(TEXT("F2 %s   F3 %s   F4 %s   F1 hide"),
            Run.Setup.Rookie ? TEXT("Rookie") : TEXT("Expert"),
            Run.Setup.Scared ? TEXT("Startled") : TEXT("Calm"),
            Run.Setup.VariantB ? TEXT("B") : TEXT("A")),FLinearColor::Yellow,32,
            30+55*Scale,nullptr,Scale);
}
