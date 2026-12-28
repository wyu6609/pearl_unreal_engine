#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "PearlScene.h"
#include "PearlAudio.h"
#include "PearlLesson.h"
#include "PearlViewer.generated.h"

UCLASS()
class APearlGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    APearlGameMode();
};

// Non-view controls sit outside the contiguous range of component indices.
enum EPearlAction : int32
{
    ToggleSection = 100, TogglePlayback, ToggleHUD, ToggleTour, ResetCamera, ToggleOrbit,
    AssembleCar, ExplodeCar, CycleAccelerator, UseEnglish, UseCantonese, ToggleSubtitles,
    ToggleLesson, ReplayLesson
};

struct FPearlCue { double Begin,End; FString Text; };

struct FPearlButton { FBox2D Rect; int32 Action; };

UCLASS()
class APearlController : public APlayerController
{
    GENERATED_BODY()
public:
    APearlController();
    void BeginPlay() override;
    void PlayerTick(float DeltaSeconds) override;
    bool ShouldFlushKeysWhenViewportFocusChanges() const override { return true; }
    void FlushPressedKeys() override;
    void StartLesson(bool Replay);
    void DriveLesson(double Dt, bool HasMouse);
    void CheckLesson();
    void Select(int32 Index, bool Reveal=false);
    void Act(int32 Action);
    void Manual(double Dt);
    void Tour(double Time);
    void Capture();
    void StopTour();
    FPearlAudio Audio;
    TArray<FPearlCue> Captions[2];
    bool Chinese=false, Subtitles=true, SwitchCheck=false;
    int32 SwitchStep=0;
    FPearlScene Scene;
    FPearlLesson Lesson;
    FString CaptureDir;
    bool InLesson=false, LessonCheck=false;
    bool DragThrottle=false, DragBrake=false;
    FBox2D ThrottleRail, BrakeRail;
    TArray<FPearlButton> Buttons;
    FBox2D Scrub, PedalRail;
    bool DragPedal=false, CyclePedal=true;
    double Accelerator=0., PedalTime=0.;
    FVector2D Mouse, LastMouse;
    bool Ready=false, Paused=false, Cutaway=false, Clean=false, Touring=false;
    bool Orbit=false, Scrubbing=false, AutoOrbit=false;
    bool Film=false, Proof=false;
    int32 FrameIndex=0, Warmup=100, ProofStep=0;
    bool TourCheck=false, StartTour=false, Demo=false;
    double Yaw=-48, Pitch=16, Zoom=1, Spread=0, From=0, Goal=0, StartDelay=0, Progress=1;
    double Time=0, TourTime=0, Crank=0, Road=0;
    PearlMotion::EDrive Drive=PearlMotion::EDrive::Hybrid;
};

UCLASS()
class APearlHUD : public AHUD
{
    GENERATED_BODY()
public:
    void DrawHUD() override;
    UPROPERTY() TObjectPtr<class UFont> Typeface;
};
