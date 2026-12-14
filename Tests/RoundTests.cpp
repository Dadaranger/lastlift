#include "../Source/LastLift/Round.h"
#include "../Source/LastLift/MouseLook.h"
#include "../Source/LastLift/Annex.h"
#include "../Source/LastLift/Shift.h"
#include "../Source/LastLift/ViewMotion.h"
#include "../Source/LastLift/ReportSound.h"
#include "../Source/LastLift/Rail.h"
#include <cassert>
#include <initializer_list>
using namespace LastLift;

int main()
{
    Rail rail;
    rail.Reset(2);
    assert(!rail.Tick(950,-1100,.8,true,true) && rail.Delayed);
    assert(!rail.Tick(950,-1100,.5,false,false) && rail.Progress==0);
    assert(rail.Tick(950,-1100,1.3,true,false) && rail.Core());
    assert(!rail.Docked() && rail.ETA()==8);
    rail.Tick(0,0,8,false,false);
    assert(rail.Docked() && rail.Air==100);
    assert(rail.Tick(-550,-1100,1.3,true,false));
    assert(!rail.Tick(200,-1100,1.3,true,false) && rail.Cargo()==2650);
    assert(rail.Settle(true,true)==3850 && rail.Settle(false,true)==0 && !rail.Streak);
    int budget=4300;
    assert(rail.Trade(budget) && !rail.Trade(budget) && budget==100);
    rail.Reset(1);
    assert(rail.Filter && !rail.Core() && !rail.Delayed);
    rail.Tick(200,-1100,16,true,false);
    assert(!rail.Core() && rail.Gone==2 && rail.Target==2);
    rail.Tick(200,-1100,20,false,false);
    assert(rail.Air==0);
    for(int y=0;y>=-1050;--y) assert(Walkable(0,y) && Walkable(484,y));
    for(int x=-900;x<1000;++x) assert(Walkable(x,-1040));
    assert(!Walkable(-550,-1220) && !Walkable(755,-703));
    Shift shift;
    assert(!shift.Download(true,.8,3,false) && !shift.Download(false,.2,3.2,false));
    assert(shift.Scan==0 && shift.Download(true,1.6,5,false) && shift.Deadline==17);
    shift.Extend(true);
    shift.Extend(true);
    assert(shift.Deadline==22 && !shift.Download(true,2.,7,true));
    assert(!shift.Board(true,1.8) && !shift.Board(false,.1) && shift.Exit==0);
    assert(shift.Board(true,2.));
    shift.Settle(true,true);
    shift.Settle(true,true);
    assert(shift.Credits==2400 && !shift.Upgrade());
    shift.Reset();
    assert(!shift.Disk && shift.Deadline==60 && shift.Exit==0);
    shift.Settle(false,true);
    assert(shift.Credits==2400);
    shift.Reset();
    shift.Settle(true,false);
    assert(shift.Upgrade() && !shift.Upgrade() && shift.Credits==200);
    shift.Reset();
    for(int i=0;i<27;++i) shift.Pace(true,true,true,.1);
    assert(shift.Tired && !shift.Sprint);
    for(int i=0;i<20;++i) shift.Pace(false,true,true,.1);
    assert(!shift.Tired);
    assert(shift.Download(true,1.6,55,true) && shift.Deadline==60);
    shift.Reset();
    assert(!shift.Download(true,1.6,60,false) && !shift.Disk);
    assert(shift.Download(true,1.6,10,true) && shift.Deadline==27);
    shift.Extend(true);
    assert(shift.Deadline==27 && shift.Harness && shift.Credits==200);
    Shift basic;
    assert(shift.Pace(false,true,true,.016)>basic.Pace(false,true,true,.016));
    assert(!Walkable(637,510) && Walkable(570,510));
    Round expired;
    expired.Reset(5);
    expired.State=Phase::Carry;
    expired.Cutoff=12;
    expired.Step(17,false,false,true);
    assert(expired.State==Phase::Lost);
    for (int i=0;i<=600;++i) assert(Walkable(0,i));
    for (int i=0;i<=480;++i) assert(Walkable(i,600));
    for (int i=0;i<=600;++i) assert(Walkable(480,i));
    assert(!Walkable(250,420) && !Walkable(120,150) && !Walkable(630,305));
    Salvage kit;
    assert(!kit.Search(false) && kit.Search(true) && !kit.Search(true));
    kit.Settle(false);
    assert(!kit.Packed && kit.Stored==0);
    assert(kit.Search(true));
    kit.Settle(true);
    kit.Settle(true);
    assert(!kit.Packed && kit.Stored==1);
    for (int hz : {30,60,144,240})
    {
        ViewMotion m;
        for (int i=0;i<hz;++i) m.Tick(1./hz,true,true,false);
        assert(m.Alpha()==1. && m.Sensitivity()<1.);
        assert(m.Tick(0,true,true,true) && m.Flash()==1.);
        assert(!m.Tick(.025,true,true,true) && m.Pulse()>.5);
        assert(m.Tick(.12,true,false,true) && m.Shots==2);
        assert(!m.Tick(.3,false,true,true) && m.Alpha()==0 && m.Flash()==0 && m.Pulse()==0);
        for (int i=0;i<hz;++i) m.Tick(1./hz,true,false,false);
        assert(m.Zoom==0 && m.Shots==2);
    }
    static int16_t audio[ReportSound::Count];
    for (bool room : {true,false})
    {
        ReportSound::Render(audio,51,room);
        int peak=0;
        for (auto s : audio) { if (std::abs(s)>peak) peak=std::abs(s); }
        assert(peak>10000 && peak<=22100 && std::abs(audio[ReportSound::Count-1])<10);
    }
    for(int rate:{30,60,144,240})
    {
        double speed=0,position=0;
        for(int i=0;i<rate;++i) position+=Stride::Advance(speed,275,1./rate,21);
        assert(std::abs(position-(275.-275./21))<.00001);
        double slide=0;
        for(int i=0;i<rate;++i) slide+=Stride::Advance(speed,0,1./rate,39);
        assert(slide<7.1 && std::abs(speed)<.001);
    }
    MouseLook mouse;
    assert(mouse.Delta(4500) == 180.0 && mouse.Delta(-4500) == -180.0);
    for (int fps : {30,60,120})
    {
        double yaw = 0;
        for (int i=0; i<fps; ++i) yaw += mouse.Delta(6000/fps);
        assert(yaw == 240.0);
    }
    MouseLook vertical = mouse;
    assert(vertical.Delta(-500) == -20.0);
    vertical.Set(150);
    assert(vertical.Delta(500) == 30.0 && mouse.Delta(500) == 20.0);
    mouse.Set(-50);
    assert(mouse.Delta(1000) == 8.0);
    mouse.Set(900);
    assert(mouse.Delta(1000) == 120.0);
    Round r;
    r.Step(0,false,false,true);
    assert(r.Bank == 0);
    r.Step(1,true,true,false);
    r.Step(1.5,true,true,false);
    assert(r.Attempt == 1);
    r.Step(1.71,true,false,false);
    r.Step(2,false,false,true);
    r.Step(3,false,false,true);
    assert(r.Bank == 1 && r.State == Phase::Won);
    assert(r.Remaining(90) == 58);

    r.Setup = {true,true,true};
    r.Reset(4);
    r.Step(5,true,true,false);
    r.Step(5.6,true,false,false);
    assert(r.State == Phase::Miss && r.Triggered);
    r.Step(6,false,false,false);
    r.Step(8,true,false,false);
    assert(r.State == Phase::Ready);
    r.Step(9,true,true,false);
    r.Step(9.6,true,false,false);
    r.Reset(10);
    r.Step(12,false,false,false);
    assert(!r.Triggered && r.State == Phase::Ready && r.Setup.Slips());
    r.Step(13,true,true,false);
    r.Step(15,true,false,false);
    r.Step(70,false,false,true);
    assert(r.State == Phase::Lost && r.Bank == 1);

    for (int i=0; i<8; ++i)
    {
        r.Setup = {bool(i&1),bool(i&2),bool(i&4)};
        const double expected[] = {0.70,0.95,0.95,1.60};
        const Motion Mid = r.Setup.Sample(.7);
        assert(Mid.Offset == (i==7 ? 1.0 : 0.0));
        assert(r.Setup.Sample(0).Reach == 0);
        assert(r.Setup.Sample(expected[i%4]).Reach == 1);
        assert(r.Setup.Sample(expected[i%4]).Offset == 0);
        for (int fps : {30,60,120})
        {
            r.Reset(0);
            r.Step(0,true,true,false);
            int frames = 0;
            while (r.Busy()) r.Step(++frames/double(fps),true,false,false);
            assert(r.State == Phase::Carry);
            assert((frames-1)/double(fps) < expected[i%4]);
            assert(frames/double(fps) >= expected[i%4]);
        }
        for (int n=0; n<3; ++n)
        {
            r.Reset(0);
            r.Step(0,true,true,false);
            r.Step(0.60,true,false,false);
            assert((r.State == Phase::Miss) == (i==7));
            r.Step(expected[i%4]-0.001,true,false,false);
            assert(r.Busy());
            r.Step(expected[i%4],true,false,false);
            assert(r.State == Phase::Carry);
            r.Step(60,false,false,false);
            assert(r.State == Phase::Lost && r.Bank == 1);
        }
    }
}
