#pragma once

namespace LastLift
{
enum class Phase { Ready, Reach, Miss, Carry, Won, Lost };

struct Conditions
{
    bool Rookie = false;
    bool Scared = false;
    bool VariantB = true;

    bool Slips() const { return Rookie && Scared && VariantB; }
    double Duration() const { return Rookie && Scared ? 1.60 : Rookie || Scared ? 0.95 : 0.70; }
};

// One synchronous update per frame. Reset leaves no delayed grab callbacks.
struct Round
{
    Conditions Setup;
    Phase State = Phase::Ready;
    int Bank = 0;
    int Id = 0;
    int Attempt = 0;
    double Start = 0;
    double Pressed = 0;
    bool Triggered = false;

    void Reset(double Now)
    {
        Start = Now;
        Pressed = Now;
        State = Phase::Ready;
        Triggered = false;
        Attempt = 0;
        ++Id;
    }
    bool Ended() const { return State == Phase::Won || State == Phase::Lost; }
    bool Busy() const { return State == Phase::Reach || State == Phase::Miss; }

    void Step(double Now, bool Near, bool Press, bool AtLift)
    {
        if (Ended()) return;
        if (Now >= Start + 60) { State = Phase::Lost; return; }
        if (Near && Setup.Scared) Triggered = true;
        if (Busy() && !Near) { State = Phase::Ready; return; }
        if (Near && Press && State == Phase::Ready)
        {
            Pressed = Now;
            ++Attempt;
            State = Phase::Reach;
        }
        if (Busy())
        {
            if (Now >= Pressed + Setup.Duration()) State = Phase::Carry;
            else if (Setup.Slips() && Now >= Pressed + 0.55) State = Phase::Miss;
        }
        if (AtLift && State == Phase::Carry)
        {
            ++Bank;
            State = Phase::Won;
        }
    }
};
}
