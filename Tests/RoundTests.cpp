#include "../Source/LastLift/Round.h"
#include "../Source/LastLift/MouseLook.h"
#include "../Source/LastLift/Annex.h"
#include "../Source/LastLift/ViewMotion.h"
#include "../Source/LastLift/ReportSound.h"
#include <cassert>
#include <initializer_list>
using namespace LastLift;

int main()
{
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
