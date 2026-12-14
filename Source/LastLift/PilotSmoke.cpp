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
        if (Shift.Exit<2. || (SmokeCycle==1 && (!Shift.Disk || !Shift.Overtime || Shift.LastPayout!=2500)))
            return Fail(TEXT("night shift contract"));
        if(SmokeCycle==3 && (!Rail.Express || Rail.Count()!=2 || Shift.LastPayout!=4750))
            return Fail(TEXT("express payout"));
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
    if (Capture && Shift.Exit>.8 && !SawBoard)
    {
        SawBoard=true;
        FScreenshotRequest::RequestScreenshot(TEXT("Boarding"),true,true,false);
    }
    if (SmokeCycle==3)
    {
        const FVector Path[]={{0,-1040,165},{-550,-1105,165},{200,-1105,165},
            {484,-1000,165},{484,0,165},{678,0,165},{484,0,165},{484,-1000,165},
            {-904,-1020,165},{-904,-1500,165}};
        const FVector To=Path[RailNode]-Eye;
        Look=To.Rotation();
        Look.Pitch=-8;
        Ahead=1;
        Press=false;
        if(RailNode==0 && Capture && Eye.Y < -515 && CaptureStage==7)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("Skyline"),true,true,false);
            ++CaptureStage;
        }
        if(To.Size()<23)
        {
            Ahead=0;
            if((RailNode==1 || RailNode==2) && !Rail.Has(RailNode-1))
            {
                Look=FRotator(-19,-90,0);
                AutoDownload=true;
                if(Capture && RailNode==1 && Rail.Progress>.55 && CaptureStage==8)
                {
                    FScreenshotRequest::RequestScreenshot(TEXT("Salvage"),true,true,false);
                    ++CaptureStage;
                }
                return;
            }
            if(RailNode==5 && Run.State!=Phase::Carry)
            {
                Look=FRotator(-24,0,0);
                Press=Run.State==Phase::Ready;
                return;
            }
            if(RailNode==9)
            {
                Look=FRotator(-6,-90,0);
                if(Capture && Shift.Exit>.4 && CaptureStage==9)
                {
                    FScreenshotRequest::RequestScreenshot(TEXT("Express"),true,true,false);
                    ++CaptureStage;
                }
                return;
            }
            ++RailNode;
        }
        return;
    }
    if (SmokeCycle == 1 && RouteNode < 5)
    {
        const FVector Waypoints[]={{0,595,165},{486,595,165},{572,507,165},{486,410,165},{486,0,165}};
        const FVector To=Waypoints[RouteNode]-Eye;
        Look=To.Rotation();
        Look.Pitch=-7;
        Ahead=1;
        Press=false;
        if (Capture && RouteNode==1 && Eye.X>130 && Eye.X<280)
        {
            MapOpen=true;
            if (!SawChart)
            {
                SawChart=true;
                FScreenshotRequest::RequestScreenshot(TEXT("Manifest"),true,true,false);
            }
        }
        if (RouteNode==2 && (To.Size()<24 || Shift.Scan>0) && !Shift.Disk)
        {
            Ahead=0;
            AutoDownload=true;
            Look=FRotator(-16,0,0);
            if (Capture && Shift.Scan>.65 && CaptureStage==4)
            {
                CaptureStage=5;
                FScreenshotRequest::RequestScreenshot(TEXT("Cipher"),true,true,false);
            }
            return;
        }
        if (Capture && RouteNode==0 && Eye.Y>209 && CaptureStage==3)
        {
            FScreenshotRequest::RequestScreenshot(TEXT("Service"),true,true,false);
            ++CaptureStage;
        }
        if (To.Size()<22 || (RouteNode==2 && Shift.Disk))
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
    if (Capture && SmokeCycle==1 && Shift.Disk && CaptureStage==5 && Run.State==Phase::Carry && Eye.X<160)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Emergency"),true,true,false);
        CaptureStage=6;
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
        if (Capture && CaptureStage==6)
        {
            ++CaptureStage;
            FScreenshotRequest::RequestScreenshot(TEXT("Body"),true,true,false);
        }
    }
    Press = Eye.X >= 675 && Run.State == Phase::Ready;
    Ahead = Run.State == Phase::Carry ? -1.f : Eye.X < 675 ? 1.f : 0.f;
}
#endif
