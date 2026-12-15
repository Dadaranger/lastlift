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
    if(Inside(380,442,128,270)) return false;
    if(Inside(113,298,-125,-69) || Inside(237,340,64,125) ||
       Inside(380,413,-270,-182) || Inside(542,686,136,270) ||
       Inside(131,217,353,504) || Inside(-140,-50,193,359)) return false;
    // Compressor against the service room's west wall, and the low box by the power room racks.
    if(Inside(-137,-69,357,574) || Inside(386,484,606,665)) return false;
    if (Y < -125)
    {
        if (Inside(-78,68,-370,-115) || Inside(415,550,-370,-240)) return true;
        if (Inside(-1050,1450,-1730,-345))
        {
            for(int I=0; I<3; ++I)
            {
                double X0=-550.+I*750;
                if(Inside(X0-84,X0+84,-1290,-1150)) return false;
            }
            // Shed pillars, and the post holding the 09 EXPRESS board on the platform.
            return !Inside(-305,-112,-860,-610) && !Inside(665,855,-860,-610) && !Inside(-1050,-988,-1675,-1564);
        }
    }
    return Inside(-78,68,-140,-110) || Inside(-410,390,-122,122) || Inside(380,687,-270,270)
        || Inside(-94,76,110,200) || Inside(-137,215,190,625)
        || Inside(180,335,520,665) || Inside(285,601,335,665)
        || Inside(600,641,335,422) || Inside(600,641,590,665)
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
