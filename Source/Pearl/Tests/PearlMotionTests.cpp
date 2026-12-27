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
#endif
