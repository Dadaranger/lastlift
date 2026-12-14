#pragma once
#include <cmath>

namespace LastLift
{
// Exact integration of a damped velocity over one frame.
struct Stride
{
    static double Advance(double& Speed,double Goal,double Dt,double Rate)
    {
        const double Difference=Speed-Goal;
        const double Decay=std::exp(-Rate*Dt);
        Speed=Goal+Difference*Decay;
        return Goal*Dt+Difference*(1.-Decay)/Rate;
    }
};

// Each axis uses the same default of 0.04 degrees per raw mouse count.
struct MouseLook
{
    int Percent = 100;

    void Set(int Value)
    {
        Percent = Value < 20 ? 20 : Value > 300 ? 300 : Value;
    }
    double Delta(double Counts) const
    {
        return Counts * 0.04 * Percent / 100.0;
    }
};
}
