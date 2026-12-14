#pragma once

namespace LastLift
{
// These walkable rectangles include player clearance. Overlaps are doorways.
inline bool Walkable(double X,double Y)
{
    auto Inside = [=](double Left,double Right,double Near,double Far)
    {
        return X>=Left && X<=Right && Y>=Near && Y<=Far;
    };
    return Inside(-410,390,-122,122) || Inside(380,687,-270,270)
        || Inside(-94,76,110,200) || Inside(-137,215,190,625)
        || Inside(180,335,520,665) || Inside(285,641,335,665)
        || Inside(410,558,245,365);
}

struct Salvage
{
    int Stored = 0;
    bool Packed = false;
    void Reset() { Packed = false; }
    bool Search(bool Near)
    {
        if (Packed || !Near) return false;
        Packed = true;
        return true;
    }
    void Settle(bool Won)
    {
        if (Won && Packed) ++Stored;
        Reset();
    }
};
}
