#pragma once

namespace LastLift
{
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
