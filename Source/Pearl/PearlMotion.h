#pragma once

#include "CoreMinimal.h"

namespace PearlMotion
{
    enum class EDrive : uint8 { Electric, Hybrid, Regen };

    // Display angles for the independent electric auxiliaries in radians.
    struct FAuxiliary
    {
        double WaterPump=0., RadiatorFan=0., Blower=0., CoolantPump=0.;
        void Integrate(double Dt, double EngineLoad, double InverterLoad, double PackLoad, double Airflow);
    };

    // Remove covers in cutaway mode. Leave rotating and reciprocating parts separate
    // at import so their individual pivots remain available to Evaluate.
    bool IsCutaway(const FString& Id, const FString& Name);
    bool IsMoving(const FString& Id, const FString& Name);

    // Illustrative dual-channel accelerator sensor output, in volts.
    double PedalVoltage(double Travel, bool Secondary);

    // Angles are radians. DriveAngle is measured at the road wheel,
    // SteeringAngle at the handwheel. Brake and Accelerator are normalized travel.
    // CenterMeters is in Pearl Garage coordinates. The output acts on UE vertices
    // in centimetres before adding the part's separate explosion displacement.
    FTransform Evaluate(const FString& Id, const FString& Name, const FVector& CenterMeters,
        double CrankAngle, double DriveAngle, double Spread, double SteeringAngle = 0., double Brake = 0.,
        double Accelerator = 0., const FAuxiliary* Aux = nullptr);
}
