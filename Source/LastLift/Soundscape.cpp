#include "LiftMode.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

void ALiftPlayer::Soundscape()
{
    constexpr int Rate = 24000;
    if (!Ambience)
    {
        Ambience = NewObject<USoundWaveProcedural>(this);
        Ambience->NumChannels = 1;
        Ambience->SetSampleRate(Rate);
        Ambience->Duration = INDEFINITELY_LOOPING_DURATION;
    }
    // Keep a small queue so the ventilation changes when crossing the doorway.
    if (Ambience->GetAvailableAudioByteCount() < Rate/2)
    {
        TArray<int16> PCM;
        PCM.Reserve(Rate/4);
        const float Fan = InAnnex() ? 1.7f : .68f;
        for (int I=0;I<Rate/4;++I)
        {
            const double T = double(AudioIndex++)/Rate;
            Wind += .064f*(Noise.FRandRange(-1.f,1.f)-Wind);
            const double Impact = FMath::Fmod(T+3.,10.7);
            const double Ping = FMath::Fmod(T,4.37);
            const double Air = 1400.*Wind + 93.*FMath::Sin(2*PI*63*T)+51.*FMath::Sin(2*PI*126.6*T);
            const double Rumble = FMath::Exp(-3.2*Impact)*(1100*FMath::Sin(2*PI*49*Impact)+3200*Wind);
            const double Drip = 350*FMath::Exp(-13*Ping)*FMath::Sin(2*PI*(710+60*Ping)*Ping);
            PCM.Add(int16(Air*Fan*(1.+.18*FMath::Sin(T))+Rumble+Drip));
        }
        Ambience->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*2);
        if (!Vent) Vent = UGameplayStatics::SpawnSound2D(this,Ambience);
    }
    if (Gait-LastStep < 1.) return;
    LastStep = FMath::FloorToDouble(Gait);
    auto* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels = 1;
    Wave->Duration = .48f;
    TArray<int16> PCM;
    const double Pitch = Noise.FRandRange(77.f,93.f);
    float Sole = 0;
    for (int I=0; I<11520; ++I)
    {
        const double T = double(I)/Rate;
        Sole += .29f*(Noise.FRandRange(-1.f,1.f)-Sole);
        double S = FMath::Exp(-27*T)*(4100*FMath::Sin(2*PI*Pitch*T)+6100*Sole);
        if (T>.067) S+=3100*Sole*FMath::Exp(-32*(T-.067));
        if (InAnnex()) S+=1100*FMath::Exp(-15*T)*FMath::Sin(2*PI*390*T);
        if (I>2560) S+=PCM[I-2560]*(InAnnex() ? .38 : .19);
        PCM.Add(int16(S));
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*2);
    if (auto* Step = UGameplayStatics::SpawnSound2D(this,Wave)) Step->FadeOut(.48f,0);
}
