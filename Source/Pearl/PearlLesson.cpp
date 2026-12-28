#include "PearlLesson.h"

namespace
{
    // Keyframes describe pedal travel only. The same integrator drives the
    // interactive and recorded runs. Rear assist is a separate scripted cue.
    struct FPedalKey
    {
        double Seconds, Accelerator, Brake;
    };
    constexpr FPedalKey CityStop[] = {
        {0.,0.,0.}, {1.,0.,0.}, {2.5,.30,0.}, {5.,.30,0.}, {6.5,.64,0.},
        {8.,.64,0.}, {8.8,.86,0.}, {10.,.86,0.}, {11.,0.,0.}, {13.,0.,0.},
        {14.,0.,.24}, {16.2,0.,.24}, {17.5,0.,.61}, {19.5,0.,.61},
        {20.5,0.,.30}, {FPearlLesson::ReplayDuration,0.,.30}
    };

    void SamplePedals(double Seconds, double& Accelerator, double& Brake)
    {
        for (int32 I=1; I<int32(UE_ARRAY_COUNT(CityStop)); ++I)
        {
            const FPedalKey& A=CityStop[I-1];
            const FPedalKey& B=CityStop[I];
            if (Seconds>B.Seconds) continue;
            const double U=(Seconds-A.Seconds)/(B.Seconds-A.Seconds);
            const double S=U*U*(3.-2.*U);
            Accelerator=FMath::Lerp(A.Accelerator,B.Accelerator,S);
            Brake=FMath::Lerp(A.Brake,B.Brake,S);
            return;
        }
    }

    double PedalTravel(double Input)
    {
        return FMath::IsFinite(Input) ? FMath::Clamp(Input,0.,1.) : 0.;
    }
}

void FPearlLesson::Reset()
{
    *this=FPearlLesson{};
}

void FPearlLesson::StartReplay()
{
    Reset();
    Replaying=true;
}

void FPearlLesson::TakeControl()
{
    if (Replaying || ReplayHold) ClearInput();
}

void FPearlLesson::ClearInput()
{
    Replaying=ReplayHold=false;
    GasHeld=BrakeHeld=false;
    Accelerator=Brake=0.;
    UpdateOutputs();
}

void FPearlLesson::SetPedals(bool GasKey,bool BrakeKey,double GasSlider,double BrakeSlider)
{
    TakeControl();
    if(!GasKey || !GasHeld) Accelerator=GasSlider;
    if(!BrakeKey || !BrakeHeld) Brake=BrakeSlider;
    GasHeld=GasKey;
    BrakeHeld=BrakeKey;
}

void FPearlLesson::Advance(double Dt)
{
    if (Paused || ReplayHold || !FMath::IsFinite(Dt) || Dt<=0.) return;
    // Keep fractional steps across frames. Bound catch-up after a long sleep.
    PendingSteps+=FMath::Min(Dt,30.)*StepsPerSecond;
    while (PendingSteps>=1.-1.e-9)
    {
        PendingSteps-=1.;
        Step();
        if (ReplayHold)
        {
            PendingSteps=0.;
            break;
        }
    }
}

void FPearlLesson::Step()
{
    constexpr double StepSeconds=1./StepsPerSecond;
    Time=double(++StepIndex)/StepsPerSecond;
    if (Replaying) SamplePedals(Time,Accelerator,Brake);
    // Integrate held keys on the same clock as the drivetrain.
    if(GasHeld) Accelerator=FMath::Min(1.,FMath::Max(.18,Accelerator)+.30*StepSeconds);
    if(BrakeHeld) Brake=FMath::Min(1.,FMath::Max(.14,Brake)+.56*StepSeconds);
    Brake=PedalTravel(Brake);
    Accelerator=Brake>0. ? 0. : PedalTravel(Accelerator);

    // Use total requested braking to slow the vehicle. The split between
    // electrical and friction braking must not apply that deceleration twice.
    const double PreviousSpeed=Speed;
    const double Pull=.43*Accelerator*(1.-.84*Speed);
    const double Resistance=.02*Speed+(Accelerator>0. ? 0. : .022);
    Speed=FMath::Clamp(Speed+(Pull-Resistance-.30*Brake)*StepSeconds,0.,1.);
    UpdateOutputs();

    // Slow visual time for the gear train. Leave the crank at its last angle
    // when combustion stops so the pistons do not jump to a new phase.
    Road+=.5*(PreviousSpeed+Speed)*StepSeconds;
    if (EngineOn) Crank+=(1.6+2.8*Accelerator)*StepSeconds;
    if (Replaying && Time>=ReplayDuration)
    {
        Replaying=false;
        ReplayHold=true;
    }
}

void FPearlLesson::UpdateOutputs()
{
    Driving=Accelerator>0. && Speed>0.;
    EngineOn=Driving && Accelerator>=(EngineOn ? .43 : .50);
    RearAssist=Replaying && EngineOn && Time>=8.5 && Time<10.;

    // In this example the motor can take a moderate braking demand. Fade
    // that capability near rest, with friction supplying the balance.
    const double Capacity=.36*FMath::Clamp((Speed-.04)/.24,0.,1.);
    const double Regeneration=FMath::Min(Brake,Capacity);
    Friction=Brake-Regeneration;
    Recovering=Regeneration>0.;
    RecoveryLimited=Speed>0. && Friction>0.;

    if (Speed<=0.) Stage=Brake>0. ? EPearlStage::Hold : EPearlStage::Ready;
    else if (Brake>0.) Stage=RecoveryLimited ? EPearlStage::Blend : EPearlStage::Recover;
    else if (Driving) Stage=EngineOn ? EPearlStage::Assist : EPearlStage::Electric;
    else Stage=EPearlStage::Coast;
}
