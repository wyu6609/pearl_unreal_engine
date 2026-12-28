#include "PearlHybrid.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr double RadPerRpm=.10471975511965977;
    constexpr double GearEfficiency=.97;
    constexpr double MachineEfficiency=.93; // combined motor and inverter

    double Unit(double X) { return std::clamp(X,0.,1.); }

    // Positive into the machine. Include winding losses even at zero rpm.
    double DcKw(double ShaftKw,double RatedTorqueFraction)
    {
        const double Conversion=ShaftKw>0.?ShaftKw/MachineEfficiency:ShaftKw*MachineEfficiency;
        return Conversion+1.5*RatedTorqueFraction*RatedTorqueFraction;
    }

    // Largest feasible fraction of a torque request under a DC power limit.
    template<class F>
    double TorqueScale(F Accept)
    {
        if (Accept(1.)) return 1.;
        double Low=0., High=1.;
        for (int I=0;I<22;++I)
        {
            const double Mid=.5*(High+Low);
            if (Accept(Mid)) Low=Mid;
            else High=Mid;
        }
        return Low;
    }
}

void FPearlHybrid::Reset(double InitialSOC)
{
    *this=FPearlHybrid{};
    SOC=std::clamp(InitialSOC,MinSOC,MaxSOC);
}

void FPearlHybrid::ClearDemand(double SpeedKmhIn)
{
    const double PreviousCrank=Crank, PreviousRoad=Road;
    Reset(SOC);
    Crank=PreviousCrank;
    Road=PreviousRoad;
    SetShaftSpeed(SpeedKmhIn);
    MG1RPM=-78.*RingRPM/30.;
}

void FPearlHybrid::SetShaftSpeed(double SpeedKmhIn)
{
    SpeedKmh=SpeedKmhIn;
    const double WheelRPM=SpeedKmh/(3.6*RadiusM*RadPerRpm);
    RingRPM=WheelRPM*RingRatio;
    MG2RPM=WheelRPM*MG2Ratio;
    RearRPM=WheelRPM*RearRatio;
}

void FPearlHybrid::Step(double Dt,double SpeedKmhIn,double Accelerator,double Brake,
    bool Reverse,bool Handbrake,double FrontSlip,bool AllowCreep,bool bGlide)
{
    if (Dt<=0.) return;
    SetShaftSpeed(SpeedKmhIn);
    const double Speed=std::abs(SpeedKmh);
    const double WheelRad=SpeedKmh/(3.6*RadiusM);
    Road+=WheelRad*Dt;

    Brake=Unit(Brake);
    const bool Stopping=Brake>0. || Handbrake;
    const double Pedal=Stopping || bGlide?0.:Unit(Accelerator);
    const bool Released=!Stopping && Pedal==0. && !bGlide;
    const double Creep=AllowCreep && Released?285.*Unit(1.-Speed/6.):0.;
    const double Demand=Reverse?-(Creep+Pedal*1450.*Unit((30.-Speed)/6.)):Creep+Pedal*3150.;

    // Pedal demand, road speed and SOC govern engine joining. No gear shifts.
    const bool Recharge=SOC<.48 && Speed<.1 && Demand==0. && !bGlide;
    const bool NeedsEngine=!Reverse && Pedal>0. &&
        (Pedal>(EngineOn?.36:.46) || Speed>57. || SOC<.50);
    DemandSeconds=NeedsEngine?DemandSeconds+Dt:0.;
    EngineOn=Recharge || (NeedsEngine && (DemandSeconds>=.35 || SOC<.47));
    const double Target=std::max(78.*RingRPM/108.+500.,1250.+Pedal*(1250.+32.*Speed));
    const double PreviousRPM=EngineRPM;
    EngineRPM=EngineOn?std::clamp(Target,std::max(1100.,PreviousRPM-Dt*5000.),
        std::min(5700.,std::max(1100.,PreviousRPM)+Dt*5000.)):0.;
    Crank+=EngineRPM*RadPerRpm*Dt;
    // Engine on carrier, MG1 on sun, output on ring. MG1 can spin
    // backwards with the engine stopped. RPM alone does not imply power.
    MG1RPM=(108.*EngineRPM-78.*RingRPM)/30.;

    const double KJ=PackKwh*3600.;
    const double Discharge=std::min(35.*Unit((SOC-MinSOC)/.06),(SOC-MinSOC)*KJ/Dt);
    const double Charge=std::min(25.*Unit((MaxSOC-SOC)/.06),(MaxSOC-SOC)*KJ/Dt);
    AuxKw=std::min(.5,Discharge);
    const double W=std::abs(WheelRad);
    const double RegenFade=Unit((Speed-3.)/5.);
    const double Coast=Released?115.*Unit((Speed-6.)/2.):0.;
    const double Service=Brake*4900.;
    const double RequestedRegen=Handbrake || Charge==0.?0.:std::min(Service+Coast,1100.)*RegenFade;
    const double FrontLimit=std::min(202.*MG2Ratio,88000./std::max(.01,W))*GearEfficiency;
    const double RearLimit=std::min(121.*RearRatio,40000./std::max(.01,W))*GearEfficiency;
    const double RearFraction=.34*std::max(Unit((Pedal-.70)/.15),Unit(FrontSlip));
    const double RequestedRear=Reverse?0.:std::min(Demand*RearFraction,RearLimit);

    // Shaft torque is limited by the engine envelope, ring demand, and
    // reaction power on MG1. A stationary recharge uses MG2 to hold the ring.
    const double RingFactor=RingRatio*(78./108.)*GearEfficiency;
    const double Envelope=std::min(221.,131200./std::max(1.,EngineRPM*RadPerRpm));
    const double MG1Limit=60000./std::max(1.,std::abs(MG1RPM)*RadPerRpm)*(108./30.);
    const double TorqueRequest=Recharge?75.:std::min((Demand-RequestedRear)/RingFactor,
        Envelope*Unit(Pedal+.32));
    const double EngineLimit=EngineOn && MG1RPM>0.?std::min(TorqueRequest,MG1Limit):0.;

    // Solve the DC bus, keeping the geared engine path separate. First
    // curtail excess generation, then electric assist or regen as needed.
    auto Solve=[&](double EngineScale,double MotorScale)
    {
        EngineNm=EngineLimit*EngineScale;
        EngineKw=EngineNm*EngineRPM*RadPerRpm*.001;
        MG1Nm=-EngineNm*30./108.;
        MG1Kw=MG1Nm*MG1RPM*RadPerRpm*.001;
        RingKw=EngineKw+MG1Kw;
        const double Direct=EngineNm*RingFactor;
        const double RequestedFront=std::clamp(Demand-RequestedRear-Direct,-FrontLimit,FrontLimit);
        RearNm=RequestedRear*MotorScale;
        FrontNm=Recharge?0.:Direct+RequestedFront*MotorScale;
        DriveNm=FrontNm+RearNm;
        RegenNm=RequestedRegen*MotorScale;
        const double RegenSign=WheelRad<0.?-1.:1.;
        MG2Nm=((FrontNm-Direct)/GearEfficiency-RegenSign*RegenNm*GearEfficiency)/MG2Ratio;
        RearMotorNm=RearNm/(GearEfficiency*RearRatio);
        MG2Kw=MG2Nm*MG2RPM*RadPerRpm*.001;
        RearKw=RearMotorNm*RearRPM*RadPerRpm*.001;
        BatteryKw=AuxKw+DcKw(MG1Kw,MG1Nm/65.)+DcKw(MG2Kw,MG2Nm/202.)+DcKw(RearKw,RearMotorNm/121.);
    };
    // At a full pack, reduce regeneration instead of increasing the DC load.
    const double EngineScale=TorqueScale([&](double S)
    {
        Solve(S,1.);
        return EngineLimit==0. || BatteryKw>=-Charge;
    });
    const double MotorScale=TorqueScale([&](double S)
    {
        Solve(EngineScale,S);
        // With MG1 generating, reducing traction increases net charging.
        // Search only the monotone upper bound here. The lower bound was
        // handled by curtailing the engine for the requested wheel torque.
        if (RequestedRegen>0.) return BatteryKw>=-Charge;
        return BatteryKw<=Discharge && EngineKw+BatteryKw<=163.3;
    });
    Solve(EngineScale,MotorScale);
    SOC=std::clamp(SOC-BatteryKw*Dt/KJ,MinSOC,MaxSOC);
    RegenKw=RegenNm>0.?std::max(0.,-BatteryKw):0.;
    Recovering=RegenKw>0.;
    RearAssist=RearNm>0.;

    // Pads fill any service-brake deficit. Lift-off regen may taper freely.
    // Brake torque is a positive magnitude even when backing up.
    const double Pads=std::max(0.,Service-RegenNm);
    FrontBrakeNm=RegenNm+.64*Pads;
    RearBrakeNm=Handbrake?6800.:.36*Pads;
    FrictionNm=.64*Pads+RearBrakeNm;
    FrictionKw=FrictionNm*W*.001;
    const double ShaftOutKw=(DriveNm*WheelRad-RegenNm*W)*.001;
    WheelKw=ShaftOutKw-FrictionKw;
    const double GearLossKw=RingKw+MG2Kw+RearKw-ShaftOutKw;
    const double ElectricalLossKw=BatteryKw-AuxKw-MG1Kw-MG2Kw-RearKw;
    LossKw=GearLossKw+ElectricalLossKw;
}
