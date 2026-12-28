#include "PearlViewer.h"
#include "Camera/CameraActor.h"
#include "UnrealClient.h"

// Live packaged regression check. Exercise the production pointer handlers,
// camera projection, controller clock and a real procedural audio component.
// Never synthesize OS events or take control of the user's mouse.
void APearlController::CheckTourCamera(double Dt,FVector2D Size)
{
    if(Warmup>0) { --Warmup; return; }
    auto& P=CameraProbe;
    const auto Fail=[&](const TCHAR* Message)
    {
        UE_LOG(LogTemp,Error,TEXT("PEARL camera check failed in step %d at %.3f s: %s"),FrameIndex,TourTime,Message);
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    auto CaptureFrame=[&](int Index)
    {
        FScreenshotRequest::RequestScreenshot(CaptureDir/FString::Printf(TEXT("Camera%04d.png"),Index),false,false);
    };
    if(FrameIndex==0)
    {
        Stand.Reset();
        Touring=true;
        TourTime=18.65;
        Tour(TourTime);
        if(!Audio.Start(this,Language,TourTime)) { Fail(TEXT("no audio device")); return; }
        P.Stream=Audio.Stream();
        ++FrameIndex;
        return;
    }
    if(!Touring || !P.Stream || P.Stream!=Audio.Stream()) { Fail(TEXT("stream stopped or replaced")); return; }
    P.Seconds+=Dt;
    auto Next=[&](){ ++FrameIndex; P.Seconds=0.; };
    LastMouse=Mouse;
    const auto Bookmark=[&]()
    {
        P.Clock=Time; P.Crank=Stand.Crank; P.Position=TourTime;
    };
    const auto Frozen=[&]()
    {
        return PlaybackHeld() && Audio.IsPaused() && Time==P.Clock && Stand.Crank==P.Crank && TourTime==P.Position;
    };
    switch(FrameIndex)
    {
    case 1:
        if(P.Seconds<.28) break;
        if(!Scene.CrankTrace || !Audio.IsPlaying()) {Fail(TEXT("expected narrated shaft shot")); return;}
        P.Initial=Scene.Camera->GetActorTransform();
        Bookmark();
        Mouse=Size*.5;
        BeginPointer();
        CaptureFrame(0);
        Next();
        break;
    case 2:
        Mouse=Size*FVector2D(.62,.56);
        UpdateTourCamera(Dt,true,true,0.,Size);
        if(!Frozen() || PendingPick || TourCamera.Yaw==0.) {Fail(TEXT("left hold")); return;}
        if(P.Seconds>.42)
        {
            if(P.Initial.Equals(Scene.Camera->GetActorTransform(),.001)) {Fail(TEXT("orbit did not move camera")); return;}
            CaptureFrame(1);
            UpdateTourCamera(Dt,true,false,0.,Size);
            if(!Audio.IsPlaying() || PlaybackHeld()) {Fail(TEXT("orbit release")); return;}
            Next();
        }
        break;
    case 3:
        if(P.Seconds<.25) break;
        if(TourTime<=P.Position || Time<=P.Clock || Stand.Crank==P.Crank) {Fail(TEXT("simulation never resumed")); return;}
        Bookmark();
        Mouse=Size*.5;
        BeginPointer(EKeys::RightMouseButton);
        LastMouse=Mouse;
        Mouse+=Size*FVector2D(.077,-.045);
        UpdateTourCamera(Dt,true,true,2.,Size);
        Next();
        break;
    case 4:
        UpdateTourCamera(Dt,true,true,0.,Size);
        if(!Frozen() || TourCamera.Pan.X<=0. || TourCamera.Pan.Y>=0. || TourCamera.Zoom<=1.)
            {Fail(TEXT("pan and wheel"));return;}
        if(P.Seconds>.43)
        {
            CaptureFrame(2);
            UpdateTourCamera(Dt,false,false,0.,Size);
            if(!Audio.IsPlaying()) {Fail(TEXT("out-of-window release"));return;}
            Next();
        }
        break;
    case 5:
        if(P.Seconds<.80) break;
        if(!TourCamera.Pan.IsNearlyZero() || TourCamera.Zoom!=1. || TourCamera.Yaw!=0. || !Audio.IsPlaying())
            {Fail(TEXT("camera did not return"));return;}
        CaptureFrame(3);
        Bookmark();
        UpdateTourCamera(Dt,true,false,-1.,Size);
        if(!Frozen() || TourCamera.Zoom>=1.) {Fail(TEXT("wheel did not pause"));return;}
        Next();
        break;
    case 6:
        if(P.Seconds<.18)
        {
            UpdateTourCamera(Dt,true,false,1.,Size);
            if(!Frozen()) {Fail(TEXT("wheel burst"));return;}
        }
        else
        {
            UpdateTourCamera(Dt,true,false,0.,Size);
            if(!TourCamera.Held())
            {
                if(!Audio.IsPlaying()) {Fail(TEXT("wheel timeout"));return;}
                Next();
            }
            else if(P.Seconds>1.) {Fail(TEXT("stuck wheel hold"));return;}
        }
        break;
    case 7:
        Act(TogglePlayback);
        Bookmark();
        Mouse=Size*.5;
        BeginPointer(EKeys::LeftMouseButton,true);
        UpdateTourCamera(Dt,true,true,0.,Size);
        Next();
        break;
    case 8:
        UpdateTourCamera(Dt,true,false,0.,Size);
        if(!Paused || !Frozen()) {Fail(TEXT("manual pause lost"));return;}
        Act(UseCantonese);
        if(Language!=PearlCantonese || !Frozen()) {Fail(TEXT("language during pause"));return;}
        P.Stream=Audio.Stream();
        Act(TogglePlayback);
        BeginPointer(EKeys::MiddleMouseButton);
        FlushPressedKeys();
        if(!Audio.IsPlaying() || TourCamera.Held()) {Fail(TEXT("focus flush"));return;}
        Next();
        break;
    default:
        if(P.Seconds<.28) break;
        if(!Audio.IsPlaying() || TourTime<=P.Position) {Fail(TEXT("no progress after focus flush"));return;}
        BeginPointer();
        Act(ToggleTour);
        const bool CleanExit=!Touring && !TourCamera.Held() && !Audio.Stream() && Scene.View==0;
        if(!CleanExit) {Fail(TEXT("explicit film exit"));return;}
        UE_LOG(LogTemp,Display,TEXT("PEARL tour camera passed: orbit, pan, zoom, clock, same audio stream, manual pause, language, release, exit"));
        FPlatformMisc::RequestExitWithStatus(false,0);
        return;
    }
    AdvanceTour(Dt);
}
