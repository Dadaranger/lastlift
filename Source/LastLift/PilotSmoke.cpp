#include "LiftMode.h"

#if !UE_BUILD_SHIPPING
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "PilotLayout.h"
#include "Misc/CoreMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

// Feed movement and grab intent through the same controller as normal play.
// No simulated keyboard events, renderer or human perception checks here.
void ALiftPlayer::DriveSmoke(float& Ahead, bool& Press)
{
    using LastLift::Phase;
    constexpr int Deliveries = 15;
    const auto Fail = [this](const TCHAR* Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("LastLift smoke FAIL cycle=%d %s"),SmokeCycle,Reason);
        FPlatformMisc::RequestExit(false);
    };
    if (Run.Ended())
    {
        if (SmokeCycle == Deliveries)
        {
            if (Run.State != Phase::Lost || Run.Bank != Deliveries) return Fail(TEXT("timeout"));
            RestartRound();
            if (Run.Bank != Deliveries || Run.State != Phase::Ready || Run.Triggered)
                return Fail(TEXT("reset"));
            UE_LOG(LogTemp, Display, TEXT("LastLift smoke PASS"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (Run.State != Phase::Won || Run.Bank != SmokeCycle+1 ||
            bSawMiss != Run.Setup.Slips() || Run.Triggered != Run.Setup.Scared)
            return Fail(TEXT("delivery"));
        if (!Body || (SmokeCycle==0 && (Motion.Shots!=2 || Contacts!=2 || Motion.Zoom!=0)))
            return Fail(TEXT("body, aim, fire, impact or carry lock"));
        if (SmokeCycle>=1 && Supplies.Stored!=1) return Fail(TEXT("salvage settlement"));
        ++SmokeCycle;
        bSawMiss = false;
        RestartRound();
    }
    // Three trials of each condition. Alternate A/B for the final six.
    const int Group = SmokeCycle < 9 ? SmokeCycle/3 : 3+(SmokeCycle-9)%2;
    Run.Setup = {Group == 1 || Group >= 3, Group >= 2, Group == 4};
    const bool Capture = FParse::Param(FCommandLine::Get(),TEXT("LastLiftCapture"));
    if (SmokeCycle == 0 && Capture)
    {
        if (Eye.X > 40 && CaptureStage == 0)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("Dispatch"),true,true,false);
            ++CaptureStage;
        }
        if (Eye.X >= 640 && CaptureStage == 1)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("Pickup"),true,true,false);
            ++CaptureStage;
        }
        if (Eye.X < 140 && CaptureStage == 2)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("Return"),true,true,false);
            ++CaptureStage;
        }
    }
    if (SmokeCycle == 1 && RouteNode < 3)
    {
        const FVector Waypoints[]={{0,595,165},{486,595,165},{486,0,165}};
        const FVector To=Waypoints[RouteNode]-Eye;
        Look=To.Rotation();
        Look.Pitch=-7;
        Ahead=1;
        Press=false;
        if (Capture && RouteNode==0 && Eye.Y>209 && CaptureStage==3)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("Service"),true,true,false);
            ++CaptureStage;
        }
        if (To.Size()<22)
        {
            if (RouteNode==0)
            {
                if (!NearKit) return Fail(TEXT("kit out of reach"));
                Press=true;
                if (Capture) FScreenshotRequest::RequestScreenshot(TEXT("Cache"),true,true,false);
            }
            ++RouteNode;
        }
        return;
    }
    if (Run.State == Phase::Miss)
    {
        if (!CaseActor->GetActorLocation().Equals(LastLift::Layout::BoxHome,.01))
            return Fail(TEXT("box moved before contact"));
        if (!bSawMiss && SmokeCycle == 10 && FParse::Param(FCommandLine::Get(),TEXT("LastLiftCapture")))
            FScreenshotRequest::RequestScreenshot(TEXT("PilotMiss"),true,true,false);
        bSawMiss = true;
    }
    if (Run.State == Phase::Carry && SmokeCycle == Deliveries)
        Run.Start = GetWorld()->GetTimeSeconds()-LastLift::Round::Limit;
    Look = FRotator(Eye.X > 570 ? -25 : -6,0,0);
    if (Run.State == Phase::Carry && Eye.X < 330)
    {
        Look = FRotator(-8,180,0);
        Ahead = 1;
        Press = false;
        return;
    }
    if (SmokeCycle==2 && Eye.X>180 && Eye.X<290 && Run.State==Phase::Ready)
    {
        Look.Pitch=-81;
        if (Capture && CaptureStage==4)
        {
            ++CaptureStage;
            FScreenshotRequest::RequestScreenshot(TEXT("Body"),true,true,false);
        }
    }
    Press = Eye.X >= 675 && Run.State == Phase::Ready;
    Ahead = Run.State == Phase::Carry ? -1.f : Eye.X < 675 ? 1.f : 0.f;
}
#endif
