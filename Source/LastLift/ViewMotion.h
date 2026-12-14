#pragma once
#include "Round.h"
#include <cmath>

namespace LastLift
{
// Input and presentation share one clock. Impulses never overwrite raw mouse angles.
struct ViewMotion
{
    double Zoom = 0, Age = 10;
    int Shots = 0;
    bool Tick(double Dt, bool Free, bool Focus, bool Click)
    {
        Age += Dt;
        if (!Free) { Zoom=0; Age=10; return false; }
        Zoom += Focus ? Dt/.185 : -Dt/.145;
        Zoom = Zoom>1 ? 1 : Zoom<0 ? 0 : Zoom;
        if (!Click || Age < .115) return false;
        ++Shots;
        Age = 0;
        return true;
    }
    double Alpha() const { return Conditions::Ease(Zoom); }
    double Sensitivity() const { return 1.-.32*Alpha(); }
    double Flash() const { return 1.-Conditions::Ease(Age/.059); }
    double Pulse() const
    {
        return Age>=.36 ? 0. : std::exp(-Age*13.)*(.52*std::cos(Age*29.)+1.35*std::sin(Age*29.));
    }
};
}
