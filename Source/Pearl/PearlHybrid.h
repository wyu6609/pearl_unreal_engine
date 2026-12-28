#pragma once

// Quasi-static AWD hybrid model for the component views, documentary and
// longitudinal lesson. Positive battery power = discharge. See Docs/HybridModel.md.
struct FPearlHybrid
{
    static constexpr double RadiusM=.364, MassKg=1715., CdA=.33*2.55, RollingCrr=.012;
    static constexpr double PackKwh=252.*3.7/1000., MinSOC=.40, MaxSOC=.80;
    static constexpr double RingRatio=(78./20.)*(49./53.);
    static constexpr double MG2Ratio=(78./20.)*(49./16.);
    static constexpr double RearRatio=(71./18.)*(41./15.);

    void Reset(double InitialSOC=.60);
    void ClearDemand(double SpeedKmhIn);
    // Signed road speed in km/h, seconds, normalized pedals and front slip.
    // Glide represents the zero wheel-torque balance point of the accelerator.
    void Step(double Dt,double SpeedKmhIn,double Accelerator,double Brake,bool Reverse=false,
        bool Handbrake=false,double FrontSlip=0.,bool AllowCreep=true,bool bGlide=false);

    bool EngineOn=false, RearAssist=false, Recovering=false;
    double SOC=.60, SpeedKmh=0., Crank=0., Road=0.;
    double EngineRPM=0., RingRPM=0., MG1RPM=0., MG2RPM=0., RearRPM=0.;
    double EngineNm=0., MG1Nm=0., MG2Nm=0., RearMotorNm=0.;
    double EngineKw=0., MG1Kw=0., MG2Kw=0., RearKw=0., RingKw=0.;
    double BatteryKw=0., RegenKw=0., WheelKw=0., LossKw=0., FrictionKw=0., AuxKw=0.;
    // Propulsion is signed. Both brake torques include recovery and are
    // positive magnitudes, independent of direction of travel.
    double FrontNm=0., RearNm=0., FrontBrakeNm=0., RearBrakeNm=0.;
    double DriveNm=0., RegenNm=0., FrictionNm=0.;

private:
    void SetShaftSpeed(double SpeedKmhIn);
    double DemandSeconds=0.;
};
