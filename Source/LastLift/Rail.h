#pragma once
#include <algorithm>
#include <cmath>

namespace LastLift
{
// Cache indices identify physical plinths. Route rotates the manifest each run.
struct Rail
{
    int Route=0, Taken=0, Gone=0, Target=-1, Near=-1, Searching=-1;
    double Clock=0, Progress=0, Called=-1, Air=100;
    bool Delayed=false, Filter=false, Express=false;
    int Streak=0, Best=0, Bonus=0;
    static constexpr double SearchTime=1.25;
    static constexpr int Cost=4200;
    static constexpr double Bay(int I) { return -550.+750*I; }
    static bool Platform(double X,double Y) { return X<=-735 && Y<=-1360; }
    void Reset(int Seed)
    {
        const int Chain=Streak, High=Best;
        const bool Owned=Filter;
        *this={};
        Streak=Chain; Best=High; Filter=Owned;
        Route=Seed%3;
        Target=Route;
    }
    int Item(int I) const { return (I+3-Route)%3; }
    bool Has(int I) const { return (Taken & (1<<I))!=0; }
    bool Available(int I) const { return I>=0 && I<3 && !((Taken|Gone)&(1<<I)); }
    bool Core() const { return Has(Route); }
    int Count() const { return int(Has(0))+int(Has(1))+int(Has(2)); }
    int Price(int I) const { return Item(I)==0 ? 1800 : Item(I)==1 ? 850 : 450; }
    int Cargo() const
    {
        int Total=0;
        for(int I=0; I<3; ++I) if(Has(I)) Total+=Price(I);
        return Total;
    }
    double ETA() const { return std::max(0.,8.-Called); }
    bool Docked() const { return Core() && Called>=8.; }
    double UntilPickup() const { return 16.+(Delayed ? 8. : 0.)-Clock; }
    bool Tick(double X,double Y,double Dt,bool Held,bool Delay)
    {
        if(Core()) Called+=Dt;
        if(Delay && Target>=0) Delayed=true;
        Clock+=Dt;
        if(Target>=0 && UntilPickup()<=0.)
            Gone|=1<<Target;
        if(!Available(Target))
        {
            Target=-1;
            for(int K=0;K<3;++K)
                if(Available((K+Route)%3)) { Target=(K+Route)%3; break; }
            Clock=Delayed ? 8. : 0.;
        }
        Air=std::clamp(Air+Dt*(Y < -900 ? (Filter ? -3. : -5.) : 7.),0.,100.);
        Near=-1;
        for(int I=0; I<3; ++I)
            if(Available(I) && std::hypot(X-Bay(I),Y+1220)<162) Near=I;
        if(!Held || Near!=Searching || Count()>=2) Progress=0;
        Searching=Near;
        if(!Held || Near<0 || Count()>=2) return false;
        Progress+=Dt;
        if(Progress<SearchTime) return false;
        Taken|=1<<Near;
        if(Near==Route) Called=0;
        Near=Searching=-1;
        Progress=0;
        return true;
    }
    bool Trade(int& Credits)
    {
        if(Filter || Credits<Cost) return false;
        Credits-=Cost;
        Filter=true;
        return true;
    }
    int Settle(bool Won,bool Train)
    {
        Express=Won && Train;
        Streak=Won ? std::min(5,Streak+1) : 0;
        Bonus=Won ? (Express ? 1200 : 0) + 100*(Streak-1) : 0;
        return Won ? Cargo()+Bonus : 0;
    }
};
}
