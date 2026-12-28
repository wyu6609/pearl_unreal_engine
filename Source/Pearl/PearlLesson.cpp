#include "PearlLesson.h"

namespace
{
    // Keyframes describe pedal travel only. The same integrator drives the
    // interactive and recorded runs. Torque and motor selection are outputs.
    struct FPedalKey
    {
        double Seconds, Accelerator, Brake;
    };
    constexpr FPedalKey CityStop[] = {
        {0.,0.,0.}, {1.,0.,0.}, {2.5,.30,0.}, {5.,.30,0.}, {6.5,.64,0.},
        {8.,.64,0.}, {8.8,.86,0.}, {10.,.86,0.}, {11.,0.,0.}, {13.,0.,0.},
        {14.,0.,.095}, {16.2,0.,.095}, {17.5,0.,.58}, {19.5,0.,.58},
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
    // Clear requests immediately even on a paused frame. Do not advance
    // simulation time, SOC, angular positions or integrated work.
    Friction=AccelerationMps2=0.;
    EngineOn=RearAssist=Driving=Recovering=RecoveryLimited=false;
    Hybrid.ClearDemand(SpeedMps*3.6);
    Stage=SpeedMps>0. ? EPearlStage::Coast : EPearlStage::Ready;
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

    // Treat a released lesson pedal as a zero-wheel-torque glide, with no
    // creep. Brake demand commands recovery before blending friction.
    // Keep manual runs in the city lesson's displayed range. Reduce the
    // demand smoothly until axle force balances road load. This is a lesson
    // boundary only, not an estimate of the vehicle's production governor.
    const double SpeedKmh=SpeedMps*3.6;
    const double Demand=FMath::Min(Accelerator,FMath::Clamp((100.-SpeedKmh)/10.,0.,1.));
    Hybrid.Step(StepSeconds,SpeedKmh,Demand,Brake,false,false,0.,false,Demand==0. && Brake==0.);
    // Axle torques in N m, radius in m, forces in N. Sum both brake
    // contributions once. Static rolling resistance cannot reverse the car.
    const double PreviousSpeed=SpeedMps;
    const double WheelForce=(Hybrid.DriveNm-Hybrid.RegenNm-Hybrid.FrictionNm)/FPearlHybrid::RadiusM;
    const double Resistance=FPearlHybrid::RollingCrr*FPearlHybrid::MassKg*9.81
        +.5*1.225*FPearlHybrid::CdA*SpeedMps*SpeedMps;
    SpeedMps=FMath::Max(0.,SpeedMps+(WheelForce-Resistance)*StepSeconds/FPearlHybrid::MassKg);
    DistanceM+=.5*(PreviousSpeed+SpeedMps)*StepSeconds;
    AccelerationMps2=(SpeedMps-PreviousSpeed)/StepSeconds;
    UpdateOutputs(StepSeconds);
    if (Replaying && Time>=ReplayDuration)
    {
        Replaying=false;
        ReplayHold=true;
    }
}

void FPearlLesson::UpdateOutputs(double Dt)
{
    Crank=Hybrid.Crank*DisplayScale;
    Road=Hybrid.Road*DisplayScale;
    Speed=FMath::Clamp(SpeedMps*3.6/100.,0.,1.);
    Driving=Hybrid.DriveNm>0. && SpeedMps>0.;
    EngineOn=Hybrid.EngineOn;
    RearAssist=Hybrid.RearAssist && Driving;
    Recovering=Hybrid.Recovering && SpeedMps>0.;
    const double Braking=Hybrid.FrictionNm+Hybrid.RegenNm;
    Friction=SpeedMps>0. && Braking>0. ? Brake*Hybrid.FrictionNm/Braking : Brake;
    RecoveryLimited=SpeedMps>0. && Friction>0.;
    RecoveredWh+=Hybrid.RegenKw*Dt/3.6;
    FrictionWh+=Hybrid.FrictionKw*Dt/3.6;
    // Pulse direction follows signed power, with a sublinear frequency
    // to keep both gentle recovery and hard acceleration readable.
    const auto Pulses=[Dt](double Kw)
    {
        return FMath::Abs(Kw)>.05 ? Dt*FMath::Sign(Kw)*.14*FMath::Sqrt(FMath::Abs(Kw)) : 0.;
    };
    if (ShowFlow(0.)) FlowPhase+=Pulses(Hybrid.BatteryKw);
    if (ShowRearFlow(0.)) RearPhase+=Pulses(Hybrid.RearKw);
    MG2Phase+=Pulses(Hybrid.MG2Kw);
    Aux.Integrate(Dt,Hybrid.EngineKw/131.,(FMath::Abs(Hybrid.MG2Kw)+FMath::Abs(Hybrid.RearKw)
        +FMath::Abs(Hybrid.MG1Kw))/128.,FMath::Abs(Hybrid.BatteryKw)/30.,SpeedMps/22.);

    if (Speed<=0.) Stage=Brake>0. ? EPearlStage::Hold : EPearlStage::Ready;
    else if (RecoveryLimited) Stage=EPearlStage::Blend;
    else if (Recovering) Stage=EPearlStage::Recover;
    else if (Driving) Stage=EngineOn ? EPearlStage::Assist : EPearlStage::Electric;
    else Stage=EPearlStage::Coast;
}

void FPearlLesson::Demonstrate(PearlMotion::EDrive Mode,double DeltaSeconds,double GasInput,double BrakeInput)
{
    if (Paused || !FMath::IsFinite(DeltaSeconds) || DeltaSeconds<=0.) return;
    // A constant-speed dynamometer demonstration for isolated systems.
    // The test stand supplies or absorbs the nonzero wheel force. Do not
    // confuse it with the free-running longitudinal city lesson above.
    const bool Assist=Mode==PearlMotion::EDrive::Hybrid, Regen=Mode==PearlMotion::EDrive::Regen;
    Brake=BrakeInput>=0. ? PedalTravel(BrakeInput) : (Regen ? .36 : 0.);
    Accelerator=Brake>0. ? 0. : GasInput>=0. ? PedalTravel(GasInput) : (Regen ? 0. : Assist ? .82 : .24);
    SpeedMps=(Assist ? 42. : 28.)/3.6;
    PendingSteps+=FMath::Min(DeltaSeconds,30.)*StepsPerSecond;
    while (PendingSteps>=1.-1.e-9)
    {
        PendingSteps-=1.;
        Time=double(++StepIndex)/StepsPerSecond;
        constexpr double Dt=1./StepsPerSecond;
        // Each test point starts at 60% charge. A virtual external supply
        // absorbs the net energy so an idle exhibit can loop indefinitely.
        Hybrid.SOC=.60;
        Hybrid.Step(Dt,SpeedMps*3.6,Accelerator,Brake,false,false,0.,false);
        DistanceM+=SpeedMps*Dt;
        UpdateOutputs(Dt);
    }
}
