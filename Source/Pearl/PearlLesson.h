#pragma once

#include "CoreMinimal.h"
#include "PearlHybrid.h"
#include "PearlMotion.h"

enum class EPearlStage : uint8 { Ready, Electric, Assist, Coast, Recover, Blend, Hold };

// Warm-start, level-road teaching scenario. Replay and manual input use
// the same powertrain. Only the driver changes in replay.
struct FPearlLesson
{
    static constexpr int32 StepsPerSecond = 120;
    static constexpr double ReplayDuration = 22.;

    // In manual mode the controller supplies pedal travel before Advance.
    // In replay the recorded driver supplies exactly the same inputs.
    double Accelerator = 0., Brake = 0.;
    bool Paused = false;

    FPearlHybrid Hybrid;
    PearlMotion::FAuxiliary Aux;
    static constexpr double DisplayScale=1./72.; // one slow-motion clock for all shafts
    double Crank = 0., Road = 0.; // slowed radians for PearlMotion::Evaluate
    double SpeedMps = 0., DistanceM = 0., AccelerationMps2 = 0.;
    double RecoveredWh = 0., FrictionWh = 0.;
    // Signed phase in cycles. Positive flows away from the battery.
    double FlowPhase=0., RearPhase=0., MG2Phase=0.;
    // Legacy 0..1 HUD meters. Friction is the non-regenerative share of pedal travel.
    double Time = 0., Speed = 0., Friction = 0.;
    bool EngineOn = false, RearAssist = false, Recovering = false, Driving = false;
    bool Replaying = false, RecoveryLimited = false;
    EPearlStage Stage = EPearlStage::Ready;

    void Reset();
    void StartReplay();
    void TakeControl();
    void SetPedals(bool GasKey, bool BrakeKey, double GasSlider, double BrakeSlider);
    void ClearInput();
    void Advance(double Dt);
    // Negative inputs select the default load for the isolated example.
    void Demonstrate(PearlMotion::EDrive Mode,double DeltaSeconds,double GasInput=-1.,double BrakeInput=-1.);
    bool ReplayFinished() const { return ReplayHold; }

    // Separated cables are no longer a continuous path for the animated dots.
    bool ShowFlow(double Separation) const
    {
        return Separation < .08 && (Driving || Recovering || EngineOn) && FMath::Abs(Hybrid.BatteryKw)>.05;
    }
    bool ShowRearFlow(double Separation) const
    {
        return Separation < .08 && RearAssist && FMath::Abs(Hybrid.RearKw)>.05;
    }
    bool BatteryCharging() const { return Hybrid.BatteryKw<-.05; }

private:
    int64 StepIndex = 0;
    double PendingSteps = 0.;
    bool ReplayHold = false;
    bool GasHeld = false, BrakeHeld = false;
    void Step();
    void UpdateOutputs(double Dt);
};
