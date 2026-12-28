#include "PearlViewer.h"
#include "CineCameraActor.h"
#include "CineCameraComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "ShowFlags.h"
#include "HAL/IConsoleManager.h"

void APearlController::SetupPhoto()
{
    Clean=Paused=true;
    bShowMouseCursor=false;
    Select(0);
    Scene.Pose(0.,0.,0.,0.,Drive,0.);
    Scene.Backdrop(0.,false);
    Scene.Frame(-37.,4.,1.,16./9.,false);
    auto* Cine=GetWorld()->SpawnActor<ACineCameraActor>();
    auto* Lens=Cine->GetCineCameraComponent();
    Lens->PostProcessSettings=Scene.Camera->GetCameraComponent()->PostProcessSettings;
    Lens->SetConstraintAspectRatio(false);
    FCameraFilmbackSettings Filmback;
    Filmback.SensorWidth=36.f;
    Filmback.SensorHeight=20.25f;
    Lens->SetFilmback(Filmback);
    Lens->SetCurrentFocalLength(50.f);
    Lens->SetCurrentAperture(2.8f);
    const FVector Target(18.,24.,85.);
    const FVector Eye=FRotator(0.,-38.,0.).Vector()*739.+FVector(0,0,76);
    Cine->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
    FCameraFocusSettings Focus;
    Focus.FocusMethod=ECameraFocusMethod::Manual;
    Focus.ManualFocusDistance=FVector::Distance(Eye,FVector(155.,-64.,78.));
    Focus.bSmoothFocusChanges=false;
    Lens->SetFocusSettings(Focus);
    auto& PP=Lens->PostProcessSettings;
    PP.bOverride_PathTracingSamplesPerPixel=true;
    PP.PathTracingSamplesPerPixel=256;
    PP.bOverride_PathTracingMaxBounces=true;
    PP.PathTracingMaxBounces=6;
    PP.bOverride_PathTracingEnableDenoiser=true;
    PP.PathTracingEnableDenoiser=true;
    SetViewTarget(Cine);
    if(PlayerCameraManager) PlayerCameraManager->SetGameCameraCutThisFrame();
    auto* Viewport=GetWorld()->GetGameViewport();
    if(auto* Bar=IConsoleManager::Get().FindConsoleVariable(TEXT("r.PathTracing.ProgressDisplay"))) Bar->Set(0,ECVF_SetByConsole);
    Viewport->ViewModeIndex=VMI_PathTracing;
    ApplyViewMode(VMI_PathTracing,true,Viewport->EngineShowFlags);
    UE_LOG(LogTemp,Display,TEXT("PEARL photo 50mm f/2.8 focus %.1f cm, PathTracing=%d"),Focus.ManualFocusDistance,int(Viewport->EngineShowFlags.PathTracing));
}
void APearlController::CapturePhoto()
{
    if(++FrameIndex<Warmup+320) return;
    if(FrameIndex==Warmup+320)
    {
        if(!GetWorld()->GetGameViewport()->EngineShowFlags.PathTracing) { FPlatformMisc::RequestExitWithStatus(false,1); return; }
        FScreenshotRequest::RequestScreenshot(CaptureDir/TEXT("RAV4-Studio.png"),false,false);
    }
    if(FrameIndex>Warmup+325) FPlatformMisc::RequestExitWithStatus(false,0);
}
