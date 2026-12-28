#include "../PearlLesson.h"
#include "../PearlMotion.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
    // Compare all displayed quantities and drivetrain inputs at a common
    // instant. Exact equality is expected: the same fixed steps ran in order.
    bool SameLesson(const FPearlLesson& A, const FPearlLesson& B)
    {
        return A.Stage==B.Stage && A.Time==B.Time && A.Speed==B.Speed &&
            A.Road==B.Road && A.Crank==B.Crank && A.Friction==B.Friction &&
            A.Accelerator==B.Accelerator && A.Brake==B.Brake &&
            A.Driving==B.Driving && A.EngineOn==B.EngineOn && A.RearAssist==B.RearAssist &&
            A.Recovering==B.Recovering && A.RecoveryLimited==B.RecoveryLimited &&
            A.Paused==B.Paused && A.Replaying==B.Replaying;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPearlLessonReplayTest, "Pearl.Motion.Lesson.Replay",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPearlLessonReplayTest::RunTest(const FString& Parameters)
{
    FPearlLesson A, B;
    A.StartReplay();
    B.StartReplay();
    constexpr int32 Frames=int32(FPearlLesson::ReplayDuration*30);
    for (int32 Frame=1; Frame<=Frames; ++Frame)
    {
        const double LastRoad=A.Road, LastSpeed=A.Speed;
        A.Advance(1./30.);
        B.Advance(1./60.);
        B.Advance(1./60.);
        if (!SameLesson(A,B) || A.Road<LastRoad || A.ShowFlow(.08) ||
            (A.Recovering && (A.Driving || A.Speed>=LastSpeed || A.Speed<=0.)) ||
            (A.RearAssist && (!A.EngineOn || A.Time<8.5 || A.Time>=10.)))
        {
            AddError(FString::Printf(TEXT("Replay mismatch or invalid power flow at frame %d"),Frame));
            return false;
        }
        if (Frame==15)
            TestTrue(TEXT("Ready has no flow"),A.Stage==EPearlStage::Ready && !A.ShowFlow(0.) && A.Road==0.);
        if (Frame==4*30)
        {
            TestTrue(TEXT("Battery launch leaves crank still"),A.Stage==EPearlStage::Electric &&
                A.ShowFlow(.079) && A.Driving && !A.EngineOn && A.Crank==0. && A.Road>0.);
            const FTransform Sun=PearlMotion::Evaluate(TEXT("powerSplit"),TEXT("MG1 sun gear"),
                FVector(-1.583,.511,.150),A.Crank,A.Road,0.);
            TestFalse(TEXT("Sun gear rotates with crank stopped"),Sun.GetRotation().IsIdentity());
        }
        if (Frame==7*30)
            TestTrue(TEXT("Engine joins MG2"),A.Stage==EPearlStage::Assist && A.Crank>0. &&
                A.EngineOn && A.Driving && !A.RearAssist);
        if (Frame==9*30)
            TestTrue(TEXT("Rear assist demonstration"),A.RearAssist && A.Driving);
        if (Frame==12*30)
            TestTrue(TEXT("Coast has no drive pulses"),A.Stage==EPearlStage::Coast &&
                A.Speed>0. && !A.ShowFlow(0.) && !A.EngineOn);
        if (Frame==15*30)
            TestTrue(TEXT("Moving wheels power MG2"),A.Stage==EPearlStage::Recover && A.ShowFlow(0.) &&
                A.Recovering && A.Friction==0. && A.Road>LastRoad);
        if (Frame==18*30)
            TestTrue(TEXT("Blended stop"),A.Stage==EPearlStage::Blend && A.Recovering &&
                A.RecoveryLimited && A.Friction>0. && A.Friction<A.Brake);
        if (Frame==21*30)
            TestTrue(TEXT("Friction holds at rest"),A.Stage==EPearlStage::Hold && !A.ShowFlow(0.) &&
                A.Speed==0. && A.Road==LastRoad && A.Friction==A.Brake && A.Brake>0.);
    }
    TestTrue(TEXT("Replay ends at the stop"),!A.Replaying && A.Stage==EPearlStage::Hold &&
        A.Time==FPearlLesson::ReplayDuration);
    A.Advance(1.);
    TestTrue(TEXT("End frame is stable"),SameLesson(A,B));
    A.StartReplay();
    A.Advance(FPearlLesson::ReplayDuration);
    TestTrue(TEXT("Repeated run matches"),SameLesson(A,B));
    A.TakeControl();
    A.Accelerator=.25;
    A.Advance(.25);
    TestTrue(TEXT("Launch after stop"),A.Stage==EPearlStage::Electric && A.Road>B.Road && A.Brake==0.);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPearlLessonControlsTest, "Pearl.Motion.Lesson.Controls",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPearlLessonControlsTest::RunTest(const FString& Parameters)
{
    FPearlLesson A, B;
    for (int32 Frame=0; Frame<300; ++Frame)
    {
        const double Gas=Frame<90 ? .25 : .80;
        const double Brake=Frame<180 ? 0. : .90;
        A.Accelerator=Gas;
        A.Brake=Brake;
        A.Advance(1./30.);
        for (int32 Half=0; Half<2; ++Half)
        {
            B.Accelerator=Gas;
            B.Brake=Brake;
            B.Advance(1./60.);
        }
        if (!SameLesson(A,B) || A.RearAssist ||
            (Brake>0. && (A.EngineOn || A.Accelerator>0. || A.Driving)))
        {
            AddError(FString::Printf(TEXT("Manual input mismatch or brake override failure at frame %d"),Frame));
            return false;
        }
    }
    TestTrue(TEXT("Brake wins even at high accelerator travel"),A.Stage==EPearlStage::Hold && A.Speed==0.);
    A.StartReplay();
    A.Advance(9.);
    A.Paused=true;
    B=A;
    A.Advance(1.);
    TestTrue(TEXT("Pause freezes replay and motion"),SameLesson(A,B));
    A.TakeControl();
    TestTrue(TEXT("Manual takeover clears scripted demand"),!A.Replaying && A.Paused &&
        A.Accelerator==0. && A.Brake==0. && !A.ShowFlow(0.) && A.Speed==B.Speed && A.Time==B.Time);
    A.Paused=false;
    A.Accelerator=1.5;
    A.Advance(.1);
    TestTrue(TEXT("Manual travel is clamped"),A.Accelerator==1. && A.EngineOn && !A.RearAssist);
    A.ClearInput();
    TestTrue(TEXT("Focus loss clears acceleration"),!A.EngineOn && !A.Driving &&
        A.Accelerator==0. && A.Stage==EPearlStage::Coast);
    A.Brake=.6;
    A.Advance(.1);
    TestTrue(TEXT("Recovery before focus loss"),A.Recovering && A.Friction>0.);
    A.ClearInput();
    TestTrue(TEXT("Focus loss clears braking"),A.Brake==0. && A.Friction==0. &&
        !A.Recovering && !A.RecoveryLimited && !A.ShowFlow(0.));
    A.Reset();
    TestTrue(TEXT("Reset clears timing, angles and inputs"),SameLesson(A,FPearlLesson{}));
    B.Reset();
    for(int32 Frame=0;Frame<210;++Frame)
    {
        const bool Gas=Frame<105, Brake=Frame>=90 && Frame<180;
        A.SetPedals(Gas,Brake,0.,0.);
        A.Advance(1./30.);
        for(int32 Half=0;Half<2;++Half)
        {
            B.SetPedals(Gas,Brake,0.,0.);
            B.Advance(1./60.);
        }
        if(!SameLesson(A,B) || (Brake && A.Accelerator!=0.))
        {
            AddError(FString::Printf(TEXT("Held keys mismatch at frame %d"),Frame));
            return false;
        }
    }
    A.SetPedals(false,false,.4,0.);
    A.Advance(.1);
    TestTrue(TEXT("Slider sets demand"),A.Accelerator==.4 && A.Driving);
    A.SetPedals(false,false,0.,0.);
    A.Advance(.1);
    TestTrue(TEXT("Slider releases"),A.Accelerator==0. && A.Brake==0. && !A.Driving);
    return true;
}
#endif
