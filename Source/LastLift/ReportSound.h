#pragma once
#include <cmath>
#include <initializer_list>
#include <cstdint>

namespace LastLift
{
// Original foley built offline at spawn, shared by the game and the sample tests.
struct ReportSound
{
    static constexpr int Rate = 48000, Count = 57600;
    static void Render(int16_t* Out, unsigned Seed, bool Hall)
    {
        double Slow=0, Mid=0, Tail=0, Prev=0;
        auto Random = [&Seed]() {
            Seed=1664525u*Seed+1013904223u;
            return (Seed>>8)/8388608.-1.;
        };
        const double Tune = 1.+Random()*.06;
        for (int I=0; I<Count; ++I)
        {
            const double T=double(I)/Rate;
            const double White=Random();
            Slow+=.024*(White-Slow);
            Mid+=.24*(White-Mid);
            Tail+=.055*(Random()-Tail);
            const double Snap=(White-Prev)*.65*std::exp(-230*T);
            Prev=White;
            const double Body=std::sin(Tune*(420*T+14*(1-std::exp(-65*T))))*.45*std::exp(-24*T);
            const double Burst=(1.65*Mid+2.6*Slow)*std::exp(-39*T);
            const double Room=Tail*1.36*std::exp(-(Hall?5.8:8.6)*T);
            double S=Snap+Body+Burst+Room;
            if (T>.073) S+=.62*(White-Mid)*std::exp(-215*(T-.073));
            if (T>.126) S+=.52*Mid*std::exp(-125*(T-.126));
            for (int D : {Hall?1633:913, Hall?3299:1783, Hall?5329:2927})
                if (I>=D) S+=Out[I-D]*(Hall?.216:.162)/22100.;
            Out[I]=int16_t(22100*std::tanh(S*1.24)*(I>Count-900 ? (Count-I)/900. : 1.));
        }
    }
};
}
