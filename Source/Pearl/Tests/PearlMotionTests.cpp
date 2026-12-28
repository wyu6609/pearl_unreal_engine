#include "../PearlMotion.h"
#include "../PearlHybrid.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPearlCrankTest, "Pearl.Motion.RodClosure",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPearlCrankTest::RunTest(const FString& Parameters)
{
    // Source cylinder spacing is 100 mm. UE distances are in centimetres.
    using PearlMotion::Evaluate;
    for(int32 Index=0; Index<4; ++Index)
    {
        const FVector Center(-1.583,.511,-.295+Index*.100);
        const double Throw=(Index==0 || Index==3)?5.174:-5.174;
        const FVector Pin(158.3,-100.*Center.Z,51.1+Throw);
        const FVector Wrist=Pin+FVector(0,0,15.9);
        double Min=UE_DOUBLE_BIG_NUMBER, Max=-UE_DOUBLE_BIG_NUMBER;
        for(int32 Step=0; Step<=720; ++Step)
        {
            const double Angle=FMath::DegreesToRadians(double(Step));
            const auto Piston=Evaluate(TEXT("engine"),TEXT("Piston crown"),Center,Angle,0,0);
            const auto Rod=Evaluate(TEXT("engine"),TEXT("Connecting rod web"),Center,Angle,0,0);
            const auto Crank=Evaluate(TEXT("engine"),TEXT("Crankpin"),Center,Angle,0,0);
            const FVector NewWrist=Piston.TransformPosition(Wrist);
            if(!Rod.TransformPosition(Pin).Equals(Crank.TransformPosition(Pin),1.e-5) ||
               !Rod.TransformPosition(Wrist).Equals(NewWrist,1.e-5))
            {
                AddError(FString::Printf(TEXT("Rod lost contact at cylinder %d, crank %d degrees"),Index+1,Step));
                return false;
            }
            Min=FMath::Min(Min,NewWrist.Z);
            Max=FMath::Max(Max,NewWrist.Z);
        }
        TestTrue(TEXT("103.48 mm stroke"),FMath::IsNearlyEqual(Max-Min,10.348,1.e-5));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPearlSplitTest, "Pearl.Motion.PowerSplit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPearlSplitTest::RunTest(const FString& Parameters)
{
    // Small steps avoid ambiguity when reading a signed angle from a quaternion.
    for (const double ICE : {0.,.12})
    {
        for(const double Wheel : {.015,.027})
        {
            auto Angle=[=](const TCHAR* Name)
            {
                const auto T=PearlMotion::Evaluate(TEXT("powerSplit"), Name, FVector(-1.583,.511,.150),ICE,Wheel,0);
                const FVector R=T.TransformVector(FVector::UpVector);
                return FMath::Atan2(R.X,R.Z);
            };
            const double Ring=Angle(TEXT("Internal ring gear"));
            const double Sun=Angle(TEXT("MG1 sun gear"));
            const double Carrier=Angle(TEXT("Planet carrier"));
            TestTrue(TEXT("Power split obeys the 30/78 tooth ratio"),
                FMath::Abs(30.*Sun+78.*Ring-108.*Carrier)<1.e-6);
            if(ICE==0.) TestTrue(TEXT("Sun counter-rotates in EV"),Sun<0. && Ring>0.);
        }
    }
    TestTrue(TEXT("Block clears the cutaway"),PearlMotion::IsCutaway(TEXT("engine"),TEXT("Cylinder block")));
    TestFalse(TEXT("Cutaway retains rotating shafts"),PearlMotion::IsCutaway(TEXT("MG2"),TEXT("MG2 shaft")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPearlDrivenPartsTest, "Pearl.Motion.DrivenParts",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPearlDrivenPartsTest::RunTest(const FString& Parameters)
{
    using PearlMotion::Evaluate;
    FPearlHybrid Power;
    constexpr double Dt=1./120.;
    const FVector Center(1.345,.391,0.);
    // All output rotations derive from the same solver step, including an
    // unpowered rear rotor and a counter-rotating MG1 in electric mode.
    Power.Step(Dt,16.,.2,0.);
    auto RPM=[&](const TCHAR* Id,const TCHAR* Name)
    {
        const auto T=Evaluate(Id,Name,Center,Power.Crank,Power.Road,0.);
        const FVector R=T.TransformVector(FVector::UpVector);
        return FMath::Atan2(R.X,R.Z)*30./(Dt*UE_DOUBLE_PI);
    };
    TestTrue(TEXT("MG1 shaft agrees with solver"), FMath::IsNearlyEqual(
        RPM(TEXT("MG1"),TEXT("MG1 shaft")),Power.MG1RPM,1.e-5));
    TestTrue(TEXT("MG2 shaft agrees with solver"), FMath::IsNearlyEqual(
        RPM(TEXT("MG2"),TEXT("MG2 shaft")),Power.MG2RPM,1.e-5));
    TestTrue(TEXT("Rear rotor geared even with no rear torque"), Power.RearKw==0. && Power.RearRPM>0. &&
        FMath::IsNearlyEqual(RPM(TEXT("rear"),TEXT("Rotor shaft")),Power.RearRPM,1.e-5));
    const double QuarterTurn=UE_DOUBLE_PI*.5;
    const auto Spider=Evaluate(TEXT("rear"),TEXT("Spider pinion"),Center,0.,QuarterTurn,1.);
    const FVector Tip=Spider.TransformPosition(FVector(-134.5,0.,39.1))+FVector::UpVector*7.6;
    TestTrue(TEXT("Exploded spider stays on rotating pin"),Tip.Equals(FVector(-124.2,0.,36.4),1.e-6));

    PearlMotion::FAuxiliary Aux;
    auto Fan=[&](double Angle)
    {
        return Evaluate(TEXT("cooling"),TEXT("Radiator fan blade"),Center,0.,Angle,0.,0.,0.,0.,&Aux);
    };
    TestTrue(TEXT("Turning wheels alone do not spin the fan"),Fan(.1).Equals(FTransform::Identity));
    Aux.Integrate(.1,0.,1.,.5,0.);
    TestTrue(TEXT("Inverter load drives electric cooling at rest"),!Fan(0.).Equals(FTransform::Identity)
        && Aux.CoolantPump>0. && Aux.WaterPump==0. && Aux.Blower>0.);
    const double PriorFan=Aux.RadiatorFan;
    Aux.Integrate(.1,1.,0.,0.,1.);
    TestTrue(TEXT("High airflow lowers fan demand independently of water pump"),
        Aux.RadiatorFan==PriorFan && Aux.WaterPump>0.);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPearlChassisTest, "Pearl.Motion.Chassis",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPearlChassisTest::RunTest(const FString& Parameters)
{
    using PearlMotion::Evaluate;
    using PearlMotion::IsCutaway;
    const FVector Front(-1.345, .364, .800);
    const FVector Rear(1.345, .364, .8095);
    const double QuarterTurn = UE_DOUBLE_PI / 2.;
    for (const FVector& Center : {Front, Rear})
    {
        const FVector Hub(-Center.X * 100., -Center.Z * 100., 36.4);
        const FTransform Rim = Evaluate(TEXT("wheels"), TEXT("Black alloy"), Center, 0., QuarterTurn, 0.);
        const FTransform Disc = Evaluate(TEXT("brakes"), Center.X < 0. ? TEXT("Front brake disc") :
            TEXT("Rear brake disc"), Center, 0., QuarterTurn, 0.);
        const FTransform Shaft = Evaluate(Center.X < 0. ? TEXT("suspension") : TEXT("rearAxle"),
            TEXT("Half-shaft"), Center, 0., QuarterTurn, 0.);
        TestTrue(TEXT("Hub stays on axle"), Rim.TransformPosition(Hub).Equals(Hub, 1.e-6));
        TestTrue(TEXT("Top of wheel moves forward"), Rim.TransformVector(FVector::UpVector)
            .Equals(FVector::ForwardVector, 1.e-6));
        TestTrue(TEXT("Rim, disc and shaft synchronized"), Rim.Equals(Disc) && Rim.Equals(Shaft));
        for (const TCHAR* Label : {TEXT("Caliper"), TEXT("Brake dust shield")})
            TestTrue(TEXT("Brake hardware stays fixed"), Evaluate(TEXT("brakes"), Label, Center,
                0., QuarterTurn, 0.).Equals(FTransform::Identity));
    }
    const auto Fan = Evaluate(TEXT("cooling"), TEXT("Radiator fan blade"), Front, 0., QuarterTurn / 8., 0.);
    const FVector FanHub(196.5, 0., 57.4);
    TestTrue(TEXT("Fan spins about motor"), Fan.TransformPosition(FanHub).Equals(FanHub, 1.e-6)
        && Fan.TransformVector(FVector::RightVector).Equals(FVector::UpVector, 1.e-6));
    for (const double Angle : {-.75, 0., .75})
    {
        const auto Arm = Evaluate(TEXT("steering"), TEXT("Steering arm"), Front, 0., 0., 0., Angle);
        const auto End = Evaluate(TEXT("steering"), TEXT("Tie rod end"), Front, 0., 0., 0., Angle);
        const FVector Ball(120.3, -64.8, 36.2);
        TestTrue(TEXT("Tie rod follows steering arm"), End.TransformPosition(Ball)
            .Equals(Arm.TransformPosition(Ball), 1.e-6));
        const auto Rack = Evaluate(TEXT("steering"), TEXT("Rack bar"), Front, 0., 0., 0., Angle);
        TestTrue(TEXT("Rack travel follows handwheel"),
            FMath::IsNearlyEqual(Rack.GetTranslation().Y, -14.2 * FMath::Sin(Angle / 14.3), 1.e-6));
    }
    const FVector Axis(-FMath::Cos(.305),0.,FMath::Sin(.305));
    const FVector Top=FVector(50.,-39.4,104.5)-30.6*Axis;
    const FVector Bottom(110.1,-35.8,54.4);
    const FVector Shaft=(Top-Bottom).GetSafeNormal();
    const FVector Lower=(Bottom-FVector(113.2,-34.6,43.5)).GetSafeNormal();
    for(int32 I=-96; I<=96; ++I)
    {
        const double InputAngle=.86*I/96.;
        auto Pose=[&](const TCHAR* Part, double Side=1.)
        {
            return Evaluate(TEXT("steering"),Part,FVector(-1.16,.365,Side*.391),0.,0.,0.,InputAngle);
        };
        auto Joint=[&](const FVector& Pivot,const FVector& In,const FVector& Out,
                       const TCHAR* Drive,const TCHAR* Cross,const TCHAR* Driven)
        {
            const FVector A=(In^Out).GetSafeNormal(), B=Out^A;
            const FVector Ear1=Pivot+2.1*A, Ear2=Pivot+2.1*B;
            return Pose(Cross).TransformPosition(Ear1).Equals(Pose(Drive).TransformPosition(Ear1),1.e-6)
                && Pose(Cross).TransformPosition(Ear2).Equals(Pose(Driven).TransformPosition(Ear2),1.e-6);
        };
        if(!Joint(Top,Axis,Shaft,TEXT("Steering input shaft"),TEXT("Upper cross centre"),TEXT("Intermediate inner shaft"))
            || !Joint(Bottom,Shaft,Lower,TEXT("Intermediate sliding sleeve"),TEXT("Lower cross centre"),TEXT("Pinion yoke coupling")))
        {
            AddError(TEXT("Steering trunnions separated from a fork"));
            return false;
        }
        for(const double Sign : {-1.,1.})
        {
            const auto Boot=Pose(TEXT("Steering rack boot fold"),Sign);
            const FVector Fixed(116.,-Sign*33.6,36.5), Sliding(116.,-Sign*44.6,36.5);
            if(!Boot.TransformPosition(Fixed).Equals(Fixed,1.e-6) ||
               !Boot.TransformPosition(Sliding).Equals(Pose(TEXT("Rack bar")).TransformPosition(Sliding),1.e-6))
            {
                AddError(TEXT("A rack bellows slipped off its cuff"));
                return false;
            }
        }
    }
    const FVector Pump(175.7,24.8,63.3);
    const FTransform Impeller=Evaluate(TEXT("cooling"),TEXT("Water pump rotor swept vane"),Front,0.,QuarterTurn/12.,0.);
    TestTrue(TEXT("Impeller stays on pump axis"),Impeller.TransformPosition(Pump).Equals(Pump,1.e-6)
        && Impeller.TransformVector(FVector::UpVector).Equals(FVector::ForwardVector,1.e-6));
    const auto Pedal = Evaluate(TEXT("brakeControl"), TEXT("Brake pedal arm"), Front, 0., 0., 0., 0., 1.);
    const FVector Pivot(81.2, -42.3, 77.);
    TestTrue(TEXT("Pedal pivot stays fixed"), Pedal.TransformPosition(Pivot).Equals(Pivot, 1.e-6));
    const auto Pushrod = Evaluate(TEXT("brakeControl"), TEXT("Brake pushrod"), Front, 0., 0., 0., 0., 2.);
    TestTrue(TEXT("Master travel stops at 10.5 mm"), Pushrod.GetTranslation().Equals(FVector(1.05, 0., 0.), 1.e-6));
    TestTrue(TEXT("Brake cylinder clears cutaway"), IsCutaway(TEXT("brakeControl"), TEXT("Brake shell master cylinder")));
    TestTrue(TEXT("EPS casing clears cutaway"), IsCutaway(TEXT("steering"), TEXT("Electric steering assist")));
    TestFalse(TEXT("Rack teeth remain visible"), IsCutaway(TEXT("steering"), TEXT("Rack tooth")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPearlAcceleratorTest, "Pearl.Motion.Accelerator",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPearlAcceleratorTest::RunTest(const FString& Parameters)
{
    const FString Id = TEXT("accelerator");
    const auto Pose = [&Id](const TCHAR* Name, double Travel)
    {
        return PearlMotion::Evaluate(Id, Name, FVector::ZeroVector, 1., 2., 0., .7, 1., Travel);
    };
    const TCHAR* Tread = TEXT("Tread pad");
    const TCHAR* Rocker = TEXT("Rocker bent rod");
    for (const TCHAR* Name : {Tread, Rocker})
    {
        TestTrue(TEXT("Pivoted part remains independent"), PearlMotion::IsMoving(Id, Name));
        TestFalse(TEXT("Mechanism visible in cutaway"), PearlMotion::IsCutaway(Id, Name));
        TestTrue(TEXT("Released pose and low stop"), Pose(Name, 0.).Equals(FTransform::Identity)
            && Pose(Name, -1.).Equals(FTransform::Identity));
        TestTrue(TEXT("Full stop"), Pose(Name, 2.).Equals(Pose(Name, 1.)));
    }
    for (const TCHAR* Name : {TEXT("Sensor cover lid"), TEXT("Heel cover cap"), TEXT("Sensor board")})
    {
        TestFalse(TEXT("Fixed fitting stays batched"), PearlMotion::IsMoving(Id, Name));
        TestTrue(TEXT("Fixed fitting stays still"), Pose(Name, 1.).Equals(FTransform::Identity));
    }
    TestTrue(TEXT("Covers open for inspection"), PearlMotion::IsCutaway(Id, TEXT("Sensor cover lid"))
        && PearlMotion::IsCutaway(Id, TEXT("Heel cover cap")));
    TestFalse(TEXT("Sensor remains exposed"), PearlMotion::IsCutaway(Id, TEXT("Sensor board")));

    // Undo only the tread's motion. In this frame the rod tip must slide
    // along the original guide while retaining a constant rocker radius.
    const FVector Heel(65., -26.6, 45.4), Pivot(82.8, -26.6, 71.6);
    const FVector Tip(73.42038461, -26.6, 55.81859506);
    const FVector Along(FMath::Sin(.56), 0., FMath::Cos(.56));
    const FVector Offset(FMath::Cos(.56), 0., -FMath::Sin(.56));
    double Length = 13.3;
    for (int32 Step = 0; Step <= 100; ++Step)
    {
        const double Travel = Step / 100.;
        const auto Pad = Pose(Tread, Travel);
        const auto Lever = Pose(Rocker, Travel);
        const FVector Contact = Lever.TransformPosition(Tip);
        const FVector Local = Pad.InverseTransformPosition(Contact) - Heel;
        const double Slide = FVector::DotProduct(Local, Along);
        if (!Pad.TransformPosition(Heel).Equals(Heel, 1.e-6)
            || !Lever.TransformPosition(Pivot).Equals(Pivot, 1.e-6)
            || !FMath::IsNearlyEqual(FVector::Dist(Contact, Pivot), FVector::Dist(Tip, Pivot), 1.e-6)
            || !Local.Equals(Along * Slide + Offset * 1.6, 1.e-6) || Slide < Length - 1.e-6)
        {
            AddError(FString::Printf(TEXT("Pedal linkage lost guide contact at %d percent travel"), Step));
            return false;
        }
        Length = Slide;
    }
    const FVector FullPad = Pose(Tread, 1.).TransformVector(FVector::UpVector);
    const FVector FullLever = Pose(Rocker, 1.).TransformVector(FVector::UpVector);
    TestTrue(TEXT("Full guide length is 142.539 mm"), FMath::IsNearlyEqual(Length, 14.2539, .0001));
    TestTrue(TEXT("Forward tread rotation"), FMath::IsNearlyEqual(FMath::Atan2(FullPad.X, FullPad.Z), .21, 1.e-6));
    TestTrue(TEXT("Opposing sensor rotation"), FMath::IsNearlyEqual(FMath::Atan2(FullLever.X, FullLever.Z), -.160985, 1.e-6));
    for (const bool Secondary : {false, true})
    {
        const double Base = Secondary ? 1.60 : .80;
        TestTrue(TEXT("Sensor low stop, midpoint and high stop"),
            FMath::IsNearlyEqual(PearlMotion::PedalVoltage(-1., Secondary), Base, 1.e-6)
            && FMath::IsNearlyEqual(PearlMotion::PedalVoltage(.5, Secondary), Base + 1.194, 1.e-6)
            && FMath::IsNearlyEqual(PearlMotion::PedalVoltage(2., Secondary), Base + 2.388, 1.e-6));
    }
    return true;
}
#endif
