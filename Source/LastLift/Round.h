#pragma once

namespace LastLift
{
enum class Phase { Ready, Reach, Miss, Carry, Won, Lost };

struct Motion
{
    double Reach;
    double Offset;
};

struct Conditions
{
    bool Rookie = false;
    bool Scared = false;
    bool VariantB = true;

    bool Slips() const { return Rookie && Scared && VariantB; }
    double Duration() const { return Rookie && Scared ? 1.60 : Rookie || Scared ? 0.95 : 0.70; }
    static constexpr double MissAt = 0.55;
    static constexpr double RetryAt = 0.93;

    // Smooth endpoints keep the wrist still during the missed grip.
    static double Ease(double T)
    {
        if (T <= 0) return 0;
        if (T >= 1) return 1;
        return T*T*(3-2*T);
    }

    Motion Sample(double Seconds) const
    {
        if (Slips())
        {
            const double Reach = Ease(Seconds / MissAt);
            return {Reach, Reach * (1-Ease((Seconds-RetryAt)/(Duration()-RetryAt)))};
        }
        const double Delay = Rookie && !Scared ? .16 : !Rookie && Scared ? .09 : 0.;
        return {Ease((Seconds-Delay)/(Duration()-Delay)), 0};
    }
};

// One synchronous update per frame. Reset leaves no delayed grab callbacks.
struct Round
{
    static constexpr double Limit = 60.0;
    double Cutoff = Limit;
    Conditions Setup;
    Phase State = Phase::Ready;
    int Bank = 0;
    int Id = 0;
    int Attempt = 0;
    double Start = 0;
    double Pressed = 0;
    bool Triggered = false;
    double Finished = 0;

    double Remaining(double Now) const
    {
        const double Seconds = Start + Cutoff - (Ended() ? Finished : Now);
        return Seconds > 0 ? Seconds : 0;
    }

    void Reset(double Now)
    {
        Start = Now;
        Cutoff = Limit;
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
        if (Remaining(Now) <= 0) { Finished = Now; State = Phase::Lost; return; }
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
            else if (Setup.Slips() && Now >= Pressed + Conditions::MissAt) State = Phase::Miss;
        }
        if (AtLift && State == Phase::Carry)
        {
            ++Bank;
            Finished = Now;
            State = Phase::Won;
        }
    }
};
}
