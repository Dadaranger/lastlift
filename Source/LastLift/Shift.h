#pragma once
#include <algorithm>

namespace LastLift
{
struct Shift
{
    static constexpr double ScanTime=1.6, ExitTime=2.;
    double Scan=0, Exit=0, Stamina=1, Deadline=60;
    bool Disk=false, Tired=false, Sprint=false, Overtime=false, Paid=false;
    int Credits=0, LastPayout=0;
    bool Harness=false;
    static constexpr int Price=2800;

    void Reset()
    {
        Scan=Exit=0;
        Stamina=1;
        Deadline=60;
        Disk=Tired=Sprint=Overtime=Paid=false;
        LastPayout=0;
    }
    int Value(bool Kit) const { return 600+(Kit ? 350 : 0)+(Disk ? 1450 : 0); }
    void Settle(bool Won, bool Kit, int Extra=0)
    {
        if (Paid) return;
        Paid=true;
        if (Won) { LastPayout=Value(Kit)+Extra; Credits+=LastPayout; }
    }
    bool Upgrade()
    {
        if (Harness || Credits<Price) return false;
        Credits-=Price;
        Harness=true;
        return true;
    }
    bool Download(bool Held, double Dt, double Elapsed, bool Kit)
    {
        if (Disk || Elapsed>=Deadline) return false;
        Scan=Held ? Scan+Dt : 0.;
        if (Scan<ScanTime) return false;
        Disk=true;
        Scan=0;
        Deadline=std::min(Deadline,Elapsed+12.);
        Extend(Kit);
        return true;
    }
    void Extend(bool Kit)
    {
        if (Disk && Kit && !Overtime)
        {
            Deadline=std::min(60.,Deadline+5.);
            Overtime=true;
        }
    }
    bool Board(bool Inside,double Dt)
    {
        Exit=Inside ? std::min(ExitTime,Exit+Dt) : 0.;
        return Exit>=ExitTime;
    }
    double Pace(bool Wants,bool Carry,bool Kit,double Dt)
    {
        Sprint=Wants && !Tired;
        const double Load=(Carry ? .19 : 0.)+(Disk ? .12 : 0.)+(Kit ? .05 : 0.);
        Stamina=std::clamp(Stamina+Dt*(Sprint ? -(.32+Load*.5) : .21),0.,1.);
        if (Stamina<=0.) Tired=true;
        if (Stamina>=.35) Tired=false;
        return (1.-Load*(Harness ? .5 : 1.))*(Sprint ? 1.52 : 1.);
    }
};
}
