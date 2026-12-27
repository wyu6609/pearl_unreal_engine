#include "../PearlMotion.h"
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
#endif
