#pragma once

#include "CoreMinimal.h"

enum class EPearlStage : uint8 { Ready, Electric, Assist, Coast, Recover, Blend, Hold };

// A single warm-start teaching scenario. All demand and speed values are
// dimensionless. The shape of the response is for illustration only.
struct FPearlLesson
{
    static constexpr int32 StepsPerSecond = 120;
    static constexpr double ReplayDuration = 22.;

    // In manual mode the controller supplies pedal travel before Advance.
    // In replay the recorded driver supplies exactly the same inputs.
    double Accelerator = 0., Brake = 0.;
    bool Paused = false;

    double Crank = 0., Road = 0.; // accumulated radians for PearlMotion::Evaluate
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
    bool ReplayFinished() const { return ReplayHold; }

    // Separated cables are no longer a continuous path for the animated dots.
    bool ShowFlow(double Separation) const
    {
        return Separation < .08 && Speed > 0. && (Driving || Recovering);
    }

private:
    int64 StepIndex = 0;
    double PendingSteps = 0.;
    bool ReplayHold = false;
    bool GasHeld = false, BrakeHeld = false;
    void Step();
    void UpdateOutputs();
};
