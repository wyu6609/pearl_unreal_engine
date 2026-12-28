#include "../PearlHybrid.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPearlHybridDriveTest, "Pearl.Motion.Hybrid.Drive",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPearlHybridDriveTest::RunTest(const FString& Parameters)
{
    FPearlHybrid H;
    H.Step(.1,0.,1.,0.);
    TestTrue(TEXT("Electric launch draws current even at zero shaft speed"),
        !H.EngineOn && H.MG2Nm>0. && H.BatteryKw>H.AuxKw && H.WheelKw==0.);
    H.Step(.1,8.,1.,0.);
    TestTrue(TEXT("Engine stopped with MG1 spinning backwards"),
        H.MG1RPM<0. && H.MG1Kw==0. && H.MG2Kw>0. && H.EngineRPM==0.);
    for (int32 I=0;I<120;++I) H.Step(1./120.,46.,1.,0.);
    TestTrue(TEXT("Engine through carrier, MG1 generating and front and rear driving"),
        H.EngineOn && H.EngineKw>0. && H.MG1Kw<0. && H.RingKw>0. &&
        H.MG2Kw>0. && H.RearAssist && H.RearKw>0.);
    H.Step(.1,44.,0.,0.);
    TestTrue(TEXT("Lift-off recovery without friction or propulsion"),
        H.DriveNm==0. && H.Recovering && H.RegenNm>0. && H.FrictionNm==0.);
    H.Step(.1,40.,.8,.7);
    TestTrue(TEXT("Brake wins with both pedals pressed"),
        H.DriveNm==0. && H.FrictionNm>0. && H.RegenKw>0. &&
        FMath::IsNearlyEqual(H.RegenNm+H.FrictionNm,.7*4900.,1.e-6));
    H.Step(.1,0.,0.,1.);
    TestTrue(TEXT("Stationary hold cannot recover energy"),
        H.RegenNm==0. && H.FrictionNm>0. && H.RegenKw==0.);
    H.Step(.1,0.,0.,0.);
    TestTrue(TEXT("Creep after brake release"),H.DriveNm>0.);
    H.Step(.1,-6.,.5,0.,true);
    TestTrue(TEXT("Electric reverse uses negative motor speed and torque"),
        H.MG2RPM<0. && H.DriveNm<0. && H.MG2Kw>0. && H.BatteryKw>0. && !H.EngineOn);
    H.Step(.1,-8.,0.,.3,true);
    TestTrue(TEXT("Braking in reverse still recovers"),H.BatteryKw<0. && H.MG2Nm>0. && H.WheelKw<0.);
    H.Step(.1,20.,1.,0.,false,true);
    TestTrue(TEXT("Handbrake only acts on rear axle"),H.FrontBrakeNm==0. && H.RearBrakeNm>0. && H.DriveNm==0.);
    H.Step(.1,30.,.35,0.);
    TestFalse(TEXT("Low load front drive"),H.RearAssist);
    H.Step(.1,30.,.35,0.,false,false,1.);
    TestTrue(TEXT("Front slip requests rear assist"),H.RearAssist);
    H.Reset(1.);
    H.Step(.1,50.,0.,.5);
    TestTrue(TEXT("No charge headroom transfers all braking to pads"),
        H.RegenNm==0. && H.FrictionNm==2450. && H.SOC<=FPearlHybrid::MaxSOC);
    H.Reset(0.);
    H.Step(.1,0.,0.,.4);
    TestTrue(TEXT("Low charge at rest uses MG1 without driving the car"),
        H.EngineOn && H.MG1Kw<0. && H.SOC>FPearlHybrid::MinSOC && H.DriveNm==0. && !H.Recovering);
    H.Reset();
    TestTrue(TEXT("Reset clears angles, torque and flow"),H.SOC==.60 && H.Crank==0. && H.Road==0. &&
        H.EngineRPM==0. && H.DriveNm==0. && H.FrictionNm==0. && H.BatteryKw==0.);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPearlHybridPowerTest, "Pearl.Motion.Hybrid.PowerBalance",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPearlHybridPowerTest::RunTest(const FString& Parameters)
{
    FPearlHybrid H;
    constexpr double Dt=1./60.;
    for (double StartSOC : {.4,.46,.6,.77,.8})
    {
        H.Reset(StartSOC);
        for (int32 I=0;I<2400;++I)
        {
            const double Last=H.SOC;
            const double Kmh=I<1200?I*.12:(2400-I)*.12;
            H.Step(Dt,Kmh,I<1200?1.:0.,I>=1300?.75:0.);
            const double Omega=Kmh/(3.6*FPearlHybrid::RadiusM);
            const double EnergyRate=(Last-H.SOC)*FPearlHybrid::PackKwh*3600./Dt;
            const double Contact=(H.FrontNm+H.RearNm-H.FrontBrakeNm-H.RearBrakeNm)*Omega*.001;
            const double Split=30.*H.MG1RPM+78.*H.RingRPM-108.*H.EngineRPM;
            const double Balance=H.EngineKw+EnergyRate-Contact-H.LossKw-H.FrictionKw-H.AuxKw;
            if (!FMath::IsFinite(Balance) || FMath::Abs(Balance)>1.e-6 || H.LossKw< -1.e-6 ||
                FMath::Abs(Split)>1.e-6 || FMath::Abs(EnergyRate-H.BatteryKw)>1.e-6 ||
                FMath::Abs(H.WheelKw-Contact)>1.e-6 || H.BatteryKw>35.0001 || H.BatteryKw< -25.0001 ||
                H.EngineKw>131.2001 || H.EngineKw+H.BatteryKw>163.3001 ||
                FMath::Abs(H.MG2Kw)>88.0001 || FMath::Abs(H.RearKw)>40.0001 ||
                FMath::Abs(H.MG2Nm)>202.0001 || FMath::Abs(H.RearMotorNm)>121.0001 ||
                H.SOC<FPearlHybrid::MinSOC || H.SOC>FPearlHybrid::MaxSOC)
            {
                AddError(FString::Printf(TEXT("Power or shaft limit at sample %d, SOC %.6f, residual %.8f kW"),
                    I,H.SOC,Balance));
                return false;
            }
        }
    }
    return true;
}
#endif
