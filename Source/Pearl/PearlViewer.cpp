#include "PearlViewer.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

using EDrive = PearlMotion::EDrive;
namespace
{
    double Ramp(double T)
    {
        const double X=FMath::Clamp(T,0.,1.);
        return X*X*X*(10.+X*(6.*X-15.));
    }
    void ReadCaptions(int32 Language,TArray<FPearlCue>& Out)
    {
        const FString File=FPaths::ProjectContentDir()/TEXT("Pearl/Data")/PearlLanguages[Language].AssetStem+TEXT(".srt");
        FString Input;
        if(!FFileHelper::LoadFileToString(Input,*File))
        {
            UE_LOG(LogTemp, Warning, TEXT("PEARL captions unavailable: %s"), *File);
            return;
        }
        Input.ReplaceInline(TEXT("\r"),TEXT(""));
        TArray<FString> Blocks;
        Input.ParseIntoArray(Blocks,TEXT("\n\n"),true);
        auto Timecode=[](const FString& Stamp)
        {
            return FCString::Atoi(*Stamp)*3600.+FCString::Atoi(*Stamp.Mid(3))*60.
                +FCString::Atoi(*Stamp.Mid(6))+FCString::Atoi(*Stamp.Mid(9))*.001;
        };
        for(const auto& Block:Blocks)
        {
            TArray<FString> Lines;
            Block.ParseIntoArrayLines(Lines,true);
            if(Lines.Num()<3 || Lines[1].Len()!=29 || Lines[1].Mid(12,5)!=TEXT(" --> ")) continue;
            FPearlCue Cue{Timecode(Lines[1]),Timecode(Lines[1].Mid(17)),Lines[2]};
            for(int32 I=3; I<Lines.Num(); ++I) Cue.Text+=TEXT(" ")+Lines[I];
            if(Cue.End>Cue.Begin && Cue.End<=169.) Out.Add(MoveTemp(Cue));
        }
        UE_LOG(LogTemp,Display,TEXT("PEARL %s captions %d"),PearlLanguages[Language].Code,Out.Num());
    }
    constexpr int32 FPS=24;
    constexpr int32 Duration=169;
    constexpr int32 DemoDuration=16;
}

APearlGameMode::APearlGameMode()
{
    DefaultPawnClass=nullptr;
    PlayerControllerClass=APearlController::StaticClass();
    HUDClass=APearlHUD::StaticClass();
}

APearlController::APearlController()
{
    bAutoManageActiveCameraTarget=false;
}

void APearlController::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalController()) return;
    Film=FParse::Param(FCommandLine::Get(),TEXT("PearlFilm"));
    DetailProof=FParse::Param(FCommandLine::Get(),TEXT("PearlDetailCheck"));
    Proof=DetailProof || FParse::Param(FCommandLine::Get(),TEXT("PearlProof"));
    CameraCheck=FParse::Param(FCommandLine::Get(),TEXT("PearlCameraCheck"));
    SwitchCheck=FParse::Param(FCommandLine::Get(),TEXT("PearlLanguageCheck"));
    LessonCheck=FParse::Param(FCommandLine::Get(),TEXT("PearlLessonCheck"));
    Photo=FParse::Param(FCommandLine::Get(),TEXT("PearlPhoto"));
    PickCheck=FParse::Param(FCommandLine::Get(),TEXT("PearlPickCheck"));
    FParse::Value(FCommandLine::Get(),TEXT("Warmup="),Warmup);
    Ready=Scene.Load(GetWorld()) && LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/Roboto.Roboto"));
    if(!Ready)
    {
        UE_LOG(LogTemp,Error,TEXT("PEARL missing vehicle geometry, studio assets or fonts. Restore the complete installation."));
        if(Proof || Film || CameraCheck || SwitchCheck || LessonCheck || PickCheck || Photo) FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    bShowMouseCursor=!(Film || Proof || LessonCheck || PickCheck);
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    for(int32 I=0;I<PearlLanguageCount;++I) ReadCaptions(I,Captions[I]);
    Language=!SwitchCheck && FParse::Param(FCommandLine::Get(),TEXT("Cantonese"))?PearlCantonese:PearlEnglish;
    if(!SwitchCheck && FParse::Param(FCommandLine::Get(),TEXT("Hindi"))) Language=PearlHindi;
    if(!SwitchCheck && FParse::Param(FCommandLine::Get(),TEXT("Bangla"))) Language=PearlBangla;
    if(!SwitchCheck && FParse::Param(FCommandLine::Get(),TEXT("Mandarin"))) Language=PearlMandarin;
    StartTour=SwitchCheck || FParse::Param(FCommandLine::Get(),TEXT("Documentary"));
    TourCheck=FParse::Param(FCommandLine::Get(),TEXT("TourCheck"));
    Demo=Film && FParse::Param(FCommandLine::Get(),TEXT("PearlDemo"));
    Clean=Demo || DetailProof;
    Touring=Film;
    if (Proof || Film || CameraCheck || SwitchCheck || LessonCheck || PickCheck || Photo)
    {
        if(!FParse::Value(FCommandLine::Get(),TEXT("PearlCaptureDir="),CaptureDir) || CaptureDir.IsEmpty())
            CaptureDir=FPaths::ProjectSavedDir()/TEXT("Captures");
        CaptureDir=FPaths::ConvertRelativePathToFull(CaptureDir);
        IFileManager::Get().MakeDirectory(*CaptureDir,true);
#if !UE_BUILD_SHIPPING
        GEngine->bEnableOnScreenDebugMessages=false;
#endif
    }
    if(LessonCheck || (!Film && !Proof && !StartTour && FParse::Param(FCommandLine::Get(),TEXT("CityStop"))))
        StartLesson(LessonCheck);
    else
        Select(!Film && !Proof && FParse::Param(FCommandLine::Get(),TEXT("Accelerator")) ? AcceleratorView : 0);
    if(Film)
    {
        // A high quality JPEG sequence avoids a long blocking PNG write on every frame.
        UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,
            [this](int32 W, int32 H, const TArray<FColor>& Pixels)
            {
                TArray64<uint8> Data;
                const FString Path=CaptureDir/
                    FString::Printf(TEXT("%s%04d.jpg"),TourCheck?TEXT("Check"):Demo?TEXT("Demo"):TEXT("Film"),FrameIndex-1);
                if(!FImageUtils::CompressImage(Data,TEXT("jpg"),FImageView(Pixels.GetData(),W,H),96) ||
                    !FFileHelper::SaveArrayToFile(Data,*Path))
                    FPlatformMisc::RequestExitWithStatus(false,1);
            });
    }
    SetViewTarget(Scene.Camera);
    if(Photo) SetupPhoto();
}

void APearlController::Select(int32 Index, bool Reveal)
{
    Picked={};
    PendingPick=false;
    if(InLesson)
    {
        InLesson=false;
        Lesson.Reset();
        Paused=DragThrottle=DragBrake=false;
    }
    const auto& V=PearlViews()[Index];
    Drive=(Index==19 || Index==3 || Index==16) ? EDrive::Regen : EDrive::Hybrid;
    Cutaway=Reveal && (Index==0 || V.HasCutaway);
    Scene.Select(Index,Cutaway);
    if(PlayerCameraManager) PlayerCameraManager->SetGameCameraCutThisFrame();
    Yaw=V.Yaw; Pitch=V.Elevation; Zoom=1.;
    // A manual selection always cancels any pending separation, even on reselect.
    Spread=Goal=From=0.;
    PedalTime=Accelerator=0.;
    DragPedal=false; CyclePedal=true;
    Progress=1.; StartDelay=0;
}

void APearlController::StopTour()
{
    if(!Touring) return;
    Audio.Stop();
    Touring=false;
    TourCamera={};
    if(Scene.CrankTrace) Scene.Select(7,Cutaway);
    Drive=Scene.View==19 ? EDrive::Regen : EDrive::Hybrid;
}

void APearlController::Act(int32 Action)
{
    if(Action==ToggleLanguages)
    {
        LanguageMenu=!LanguageMenu;
        LanguageCursor=Language;
        return;
    }
    LanguageMenu=false;
    if(Action==DownloadMovie) { DownloadFilm(); return; }
    if(Action==RevealMovie)
    {
        if(!SavedMovie.IsEmpty()) FPlatformProcess::ExploreFolder(*SavedMovie);
        MovieNoticeUntil=0.;
        return;
    }
    if(Action==PanelBackground) return;
    if(Action==ClearPart) { Picked={}; PendingPick=false; return; }
    if(Action==ToggleLesson || Action==ReplayLesson)
    {
        if(InLesson && Action==ToggleLesson) Select(0);
        else StartLesson(Action==ReplayLesson);
        return;
    }
    if(Action==ResetCamera && InLesson) { StartLesson(false); return; }
    if(Action==TogglePlayback)
    {
        // Space latches an explicit pause even during a wheel gesture.
        if(Touring && !TourCamera.Button.IsValid()) TourCamera.Release();
        Paused=!Paused;
        if(InLesson) Lesson.Paused=Paused;
        if(Touring) Audio.Pause(PlaybackHeld());
        return;
    }
    if(Action==ToggleHUD){ Clean=!Clean; return; }
    if(Action>=LanguageBase && Action<LanguageBase+PearlLanguageCount)
    {
        const int32 NextLanguage=Action-LanguageBase;
        if(Language!=NextLanguage && (!Touring || Audio.Start(this,NextLanguage,TourTime)))
        {
            Language=NextLanguage;
            if(Touring) Audio.Pause(PlaybackHeld());
        }
        return;
    }
    if(Action==ToggleSubtitles) { Subtitles=!Subtitles; return; }
    if(Action==ToggleTour)
    {
        Paused=AutoOrbit=Orbit=Scrubbing=DragBrake=DragThrottle=false;
        TourCamera={};
        if(Touring) { StopTour(); Select(0); }
        else { Select(0); Stand.Reset(); Touring=true; TourTime=0; Audio.Start(this,Language); }
        return;
    }
    StopTour();
    if(PearlViews().IsValidIndex(Action)) Select(Action);
    if(Action==ToggleSection && (Scene.View==0 || PearlViews()[Scene.View].HasCutaway))
    {
        Cutaway=!Cutaway;
        if(Scene.View==0) { StartDelay=0.; Progress=1.; }
        Scene.Select(Scene.View,Cutaway);
        if(Picked.IsValid() && !Scene.Pieces[Picked.Piece].Shown) Picked={};
        if(Scene.View==17 || Scene.View==WiperView)
        {
            Zoom=1.;
            Yaw=Cutaway?(Scene.View==17?-64.:-18.):PearlViews()[Scene.View].Yaw;
            Pitch=Cutaway?(Scene.View==17?12.:25.):PearlViews()[Scene.View].Elevation;
        }
        if(Scene.View==18)
        {
            Zoom=1.;
            Yaw=Cutaway?-36.:PearlViews()[18].Yaw;
            Pitch=Cutaway?19.:PearlViews()[18].Elevation;
        }
    }
    if(Action==ResetCamera) { Select(Scene.View); AutoOrbit=false; }
    if(Action==ToggleOrbit) AutoOrbit=!AutoOrbit;
    if(Action==CycleAccelerator && (Scene.View==AcceleratorView || Scene.View==PedalBoxView))
    {
        CyclePedal=!CyclePedal;
        if(CyclePedal)
        {
            // Resume at the matching point of the press, even after a manual drag.
            PedalTime=FMath::Acos(1.-2.*Accelerator)*2./UE_DOUBLE_PI;
            Paused=false;
        }
    }
    if(Action==AssembleCar || Action==ExplodeCar)
    {
        From=Spread; Goal=Action==AssembleCar?0.:1.;
        Progress=0; StartDelay=0;
        if(!InLesson) Paused=false;
    }
}

void APearlController::StartLesson(bool Replay)
{
    StopTour();
    // Apply the chassis filter once on entry and replay.
    Select(0,true);
    InLesson=true;
    AutoOrbit=Paused=Orbit=Scrubbing=DragThrottle=DragBrake=false;
    Yaw=-65.; Pitch=32.;
    Lesson.Reset();
    if(Replay) Lesson.StartReplay();
}

void APearlController::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    if(Touring && TourCamera.Held())
    {
        TourCamera.Release();
        Audio.Pause(Paused);
    }
    LanguageMenu=false;
    PendingPick=false;
    Orbit=Scrubbing=DragPedal=DragThrottle=DragBrake=false;
    if(InLesson && !Lesson.Replaying && !Lesson.ReplayFinished()) Lesson.ClearInput();
}

void APearlController::DriveLesson(double Dt,bool HasMouse)
{
    const bool Throttle=IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up);
    const bool Brake=IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down);
    if(Throttle || Brake || DragThrottle || DragBrake || (!Lesson.Replaying && !Lesson.ReplayFinished()))
    {
        auto Travel=[this,HasMouse](const FBox2D& Rail)
        {
            return HasMouse ? FMath::Clamp((Mouse.X-Rail.Min.X)/Rail.GetSize().X,0.,1.) : 0.;
        };
        Lesson.SetPedals(Throttle && !DragThrottle,Brake && !DragBrake,
            DragThrottle ? Travel(ThrottleRail) : 0.,DragBrake ? Travel(BrakeRail) : 0.);
    }
    Lesson.Advance(Dt);
}

void APearlController::InspectAt(const FVector2D& Pixel)
{
    FVector Origin,Ray;
    Picked=DeprojectScreenPositionToWorld(Pixel.X,Pixel.Y,Origin,Ray) ? Scene.Pick(Origin,Ray) : FPearlPick{};
    if(!Picked.IsValid()) return;
    int32 W,H;
    GetViewportSize(W,H);
    CardLeft=Pixel.X>W*(InLesson?.63:.57) || (Scene.View==0 && !InLesson && Pixel.Y>H*.5);
    CardTop=Pixel.Y>H*.5;
    PinVisible=true;
    NextPinCheck=0.;
}

void APearlController::BeginPointer(FKey Key,bool PanInstead)
{
    int32 Action=INDEX_NONE;
    if(!Clean) for(const auto& B : Buttons) if(B.Rect.IsInside(Mouse)) { Action=B.Action; break; }
    if(Key!=EKeys::LeftMouseButton && (!Touring || Action>=0 || LanguageMenu)) return;
    if(LanguageMenu && Action!=ToggleLanguages && Action<LanguageBase)
    {
        LanguageMenu=false;
        PendingPick=Orbit=false;
        return;
    }
    const bool Free=!Clean && !Touring && (Action<0 || Action==PanelBackground);
    Scrubbing=Free && Scrub.IsInside(Mouse);
    DragPedal=Free && (Scene.View==AcceleratorView || Scene.View==PedalBoxView) && PedalRail.IsInside(Mouse);
    DragThrottle=Free && InLesson && ThrottleRail.IsInside(Mouse);
    DragBrake=Free && InLesson && BrakeRail.IsInside(Mouse);
    Orbit=false;
    PendingPick=Action<0 && !Scrubbing && !DragPedal && !DragThrottle && !DragBrake;
    PressPos=LastMouse=Mouse;
    if(Action>=0) { Act(Action); return; }
    if(Touring)
    {
        PendingPick=false;
        TourCamera.Press(Key,PanInstead || Key!=EKeys::LeftMouseButton);
        Audio.Pause(true);
    }
    else if(Clean) { Orbit=PendingPick; PendingPick=false; }
}

void APearlController::UpdateTourCamera(double Dt,bool HasMouse,bool Down,double Wheel,FVector2D Size)
{
    const bool WasHeld=TourCamera.Held();
    if(TourCamera.Button.IsValid())
    {
        if(HasMouse && Size.X>0. && Size.Y>0.)
            TourCamera.Move(Mouse-LastMouse,Size,Pitch);
        if(!Down) TourCamera.Release();
    }
    if(Wheel!=0.) TourCamera.Scroll(Wheel);
    else TourCamera.ScrollRemaining=FMath::Max(0.,TourCamera.ScrollRemaining-Dt);
    if(WasHeld!=TourCamera.Held()) Audio.Pause(PlaybackHeld());
}

void APearlController::AdvanceTour(double Dt)
{
    if(PlaybackHeld()) return;
    const int32 OldView=Scene.View;
    const bool OldCut=Cutaway, OldTrace=Scene.CrankTrace;
    TourTime+=Dt;
    if(TourTime>=Duration) { StopTour(); Select(0); return; }
    Tour(TourTime);
    if(OldView!=Scene.View || OldCut!=Cutaway || OldTrace!=Scene.CrankTrace)
        TourCamera={};
    else TourCamera.EaseBack(Dt);
}

void APearlController::UpdatePointer(bool HasMouse,bool Down)
{
    if(PendingPick && HasMouse && (Mouse-PressPos).SizeSquared()>25.)
    {
        PendingPick=false;
        Orbit=true;
        LastMouse=PressPos;
    }
    if(HasMouse && Orbit)
    {
        AutoOrbit=false;
        Yaw-=(Mouse.X-LastMouse.X)*.25;
        Pitch=FMath::Clamp(Pitch+(Mouse.Y-LastMouse.Y)*.23,-84.,86.);
    }
    if(!Down)
    {
        if(PendingPick && HasMouse && !Clean && !Touring) InspectAt(Mouse);
        PendingPick=Orbit=false;
    }
}

void APearlController::Manual(double Dt)
{
    if(StartTour) { StartTour=false; Act(ToggleTour); }
    LastMouse=Mouse;
    const bool HasMouse=GetMousePosition(Mouse.X,Mouse.Y);
    auto Tap=[this](FKey K){return WasInputKeyJustPressed(K);};
    const bool MenuWasOpen=LanguageMenu;
    if(Tap(EKeys::L)) Act(LanguageBase+(Language+1)%PearlLanguageCount);
    if(MenuWasOpen)
    {
        if(Tap(EKeys::Escape)) LanguageMenu=false;
        if(Tap(EKeys::Down)) LanguageCursor=(LanguageCursor+1)%PearlLanguageCount;
        if(Tap(EKeys::Up)) LanguageCursor=(LanguageCursor+PearlLanguageCount-1)%PearlLanguageCount;
        if(Tap(EKeys::Enter)) Act(LanguageBase+LanguageCursor);
    }
    if(!MenuWasOpen)
    {
        if(Tap(EKeys::D)) Act(ToggleLesson);
        if(InLesson && Tap(EKeys::Enter)) Act(ReplayLesson);
        if(!InLesson && Tap(EKeys::S)) Act(ToggleSubtitles);
        if(Tap(EKeys::SpaceBar)) Act(TogglePlayback);
        if(Tap(EKeys::H)) Act(ToggleHUD);
        if(Tap(EKeys::T)) Act(ToggleTour);
        if(Tap(EKeys::C)) Act(ToggleSection);
        if(Tap(EKeys::Home) || Tap(EKeys::R)) Act(ResetCamera);
        if(Tap(EKeys::O)) Act(ToggleOrbit);
        if(!Touring && Tap(EKeys::P) && (Scene.View==AcceleratorView || Scene.View==PedalBoxView)) Act(CycleAccelerator);
        if(Tap(EKeys::A)) Act(AssembleCar);
        if(Tap(EKeys::E)) Act(ExplodeCar);
        if(Tap(EKeys::Right) || (!InLesson && Tap(EKeys::Down))) Act((Scene.View+1)%PearlViews().Num());
        if(Tap(EKeys::Left) || (!InLesson && Tap(EKeys::Up))) Act((Scene.View+PearlViews().Num()-1)%PearlViews().Num());
        if(Tap(EKeys::Escape))
        {
            if(Picked.IsValid() && !Clean) Act(ClearPart);
            else if(InLesson) Act(ToggleLesson);
            else if(GetWorld()->WorldType==EWorldType::Game) FPlatformMisc::RequestExit(false);
            else ConsoleCommand(TEXT("quit"));
            return;
        }
    }
    if(HasMouse && !TourCamera.Button.IsValid())
    {
        if(Tap(EKeys::LeftMouseButton))
            BeginPointer(EKeys::LeftMouseButton,IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift));
        else if(Touring && Tap(EKeys::RightMouseButton)) BeginPointer(EKeys::RightMouseButton);
        else if(Touring && Tap(EKeys::MiddleMouseButton)) BeginPointer(EKeys::MiddleMouseButton);
    }
    const double Wheel=LanguageMenu || MenuWasOpen ? 0. :
        (Tap(EKeys::MouseScrollUp)?1.:0.)-(Tap(EKeys::MouseScrollDown)?1.:0.);
    if(Touring)
    {
        int32 W,H;
        GetViewportSize(W,H);
        UpdateTourCamera(Dt,HasMouse,TourCamera.Button.IsValid() && IsInputKeyDown(TourCamera.Button),Wheel,FVector2D(W,H));
        AdvanceTour(Dt);
        return;
    }
    UpdatePointer(HasMouse,IsInputKeyDown(EKeys::LeftMouseButton));
    if(HasMouse && Scrubbing)
    {
        StartDelay=0; Progress=1.;
        Spread=Goal=FMath::Clamp((Mouse.X-Scrub.Min.X)/Scrub.GetSize().X,0.,1.);
    }
    if(HasMouse && DragPedal)
    {
        CyclePedal=false;
        Accelerator=FMath::Clamp((Mouse.X-PedalRail.Min.X)/PedalRail.GetSize().X,0.,1.);
    }
    // A complete tap can arrive in one input frame. Consume its position first.
    if(InLesson && !Paused) DriveLesson(Dt,HasMouse);
    if(!IsInputKeyDown(EKeys::LeftMouseButton)) Orbit=Scrubbing=DragPedal=DragThrottle=DragBrake=false;
    if(Wheel!=0.) Zoom=FMath::Clamp(Zoom*(Wheel>0.?1.11:1./1.11),.82,4.);
    if(!Paused)
    {
        if(AutoOrbit) Yaw+=Dt*9.;
        if(CyclePedal && (Scene.View==AcceleratorView || Scene.View==PedalBoxView))
        {
            PedalTime=FMath::Fmod(PedalTime+Dt,5.);
            const double Stroke=PedalTime<2.5 ? PedalTime : 4.5-PedalTime;
            Accelerator=.5-.5*FMath::Cos(FMath::Clamp(Stroke,0.,2.)*UE_DOUBLE_PI*.5);
        }
        if(StartDelay>0) StartDelay-=Dt;
        else if(Progress<1)
        {
            Progress=FMath::Min(1.,Progress+Dt/(Scene.View==0?5.2:3.1));
            Spread=FMath::Lerp(From,Goal,Ramp(Progress));
        }
    }
}

void APearlController::Tour(double T)
{
    // Fixed editorial cuts. Each shot is a normal live view, with a repeatable
    // orbit and independent assembly progress. User input can exit at any time.
    auto Shot=[&](int32 Index,double Angle,double Elevation,double Amount,
                   EDrive Power=EDrive::Hybrid,bool Inside=true,double Magnification=1.)
    {
        if(Scene.View!=Index || Scene.CrankTrace || Cutaway!=(Inside && PearlViews()[Index].HasCutaway)) Select(Index,Inside);
        Drive=Power; Yaw=Angle; Pitch=Elevation; Spread=Amount; Progress=1.; Zoom=Magnification;
    };
    const auto Hybrid=EDrive::Hybrid, EV=EDrive::Electric, Regen=EDrive::Regen;
    // Opening question, then follow the crank into the transaxle.
    if(T<11.3) Shot(0,-33.-T*3.8,9.+14.*Ramp(T/9.),Ramp((T-4.1)/6.1),Hybrid,false,.955+.038*Ramp(T/4.));
    else if(T<18.) Shot(4,34.-(T-11.3)*7.5,12.+4.*Ramp((T-11.)/6.),.29*(1.-Ramp((T-11.3)/3.2)));
    else if(T<21.65)
    {
        if(!Scene.CrankTrace)
        {
            Cutaway=true;
            Scene.Select(7,true,true);
            if(PlayerCameraManager) PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        Drive=Hybrid; Spread=0.; Progress=1.; Zoom=1.;
        Scene.TraceProgress=Ramp((T-18.42)/3.23);
        Yaw=-11.-12.*Scene.TraceProgress;
        Pitch=12.-5.*Scene.TraceProgress;
    }
    else if(T<24.5) Shot(7,-50.-37.*Ramp((T-21.65)/2.85),11.-Ramp((T-21.65)/2.85),0.);
    else if(T<29.5) Shot(7,-87.-(T-24.5)*4.8,10.,0.,Hybrid,true,1.+.11*Ramp((T-24.5)/4.));
    else if(T<38.) Shot(6,42.+(T-29.5)*5.1,23.,.34*(1.-Ramp((T-31.)/6.)));
    else if(T<44.) Shot(8,-26.+(T-38.)*6.,36.+8.*Ramp((T-38.)/6.),.62*(1.-Ramp((T-38.)/5.)),EV);
    else if(T<47.1) Shot(5,-57.-(T-44.)*5.,30.,0.,EV);
    else if(T<51.5) Shot(9,-42.-(T-47.1)*10.,39.,.42*(1.-Ramp((T-47.)/4.)),EV);
    else if(T<57.) Shot(5,-71.-(T-51.5)*3.,34.,0.,EV);
    else if(T<59.75)
    {
        Shot(AcceleratorView,-120.-(T-57.)*9.,14.,0.,Hybrid,true,.97);
        Accelerator=Ramp((T-57.15)/2.);
    }
    else if(T<64.) Shot(5,-87.+(T-57.)*3.2,34.+7.*Ramp((T-57.)/6.),0.);
    else if(T<70.) Shot(5,-65.-(T-64.)*4.4,41.+28.*Ramp((T-64.)/5.8),0.);
    else if(T<77.) Shot(10,-44.-(T-70.)*7.,24.,.34*(1.-Ramp((T-70.)/6.)));
    else if(T<81.5) Shot(2,-115.+(T-77.)*9.,25.,0.);
    else if(T<86.5) Shot(13,-18.-(T-81.5)*7.,13.,.12*Ramp((T-81.5)/4.));
    else if(T<95.) Shot(14,-156.+(T-86.5)*5.5,18.,.16*Ramp((T-87.)/4.)*(1.-Ramp((T-92.)/3.)));
    else if(T<100.) Shot(15,-135.-(T-95.)*3.,19.,0.,Hybrid,false);
    else if(T<108.) Shot(15,-56.+(T-100.)*4.,22.+9.*Ramp((T-100.)/8.),0.);
    else if(T<112.) Shot(15,-24.+(T-108.)*6.,31.-14.*Ramp((T-108.)/4.),0.);
    else if(T<118.) Shot(16,-147.+(T-112.)*6.,17.,0.,Regen,false);
    else if(T<123.) Shot(16,-135.-(T-118.)*7.,26.,.13*Ramp((T-118.)/4.),Regen);
    else if(T<127.) Shot(3,-62.-(T-123.)*4.,15.,.64*(1.-Ramp((T-123.)/3.2)),Regen);
    else if(T<130.) Shot(19,-70.-(T-127.)*5.,42.,0.,Regen);
    else if(T<134.8) Shot(3,-54.+(T-130.)*7.,19.,.31*(1.-Ramp((T-130.)/3.5)),Regen,true,.87);
    else if(T<140.) Shot(5,-73.+(T-134.8)*4.,32.,0.,Regen,true,.84);
    else if(T<149.) Shot(0,-58.+(T-140.)*2.8,13.+3.*Ramp((T-140.)/8.),0.,EV,false,.72);
    else if(T<162.5) Shot(5,-87.+(T-149.)*2.1,40.-10.*Ramp((T-149.)/12.),0.,Regen);
    else
    {
        // Land on the opening three-quarter composition, with time to read the answer.
        const double Close=Ramp((T-162.5)/4.8);
        Shot(0,-72.+39.*Close,22.-13.*Close,1.-Ramp((T-162.5)/3.5),EV,false,.88+.075*Close);
    }
}

void APearlController::Capture()
{
    if(Warmup>0) { --Warmup; return; }
    if(DetailProof)
    {
        // Fixed millimetre targets in the exporter's bind pose. Frame identical
        // shots on different packs without relying on the changing outer bounds.
        struct FMacro { int32 Index; FVector Target,Direction; double DistanceCm; bool Open=false; };
        static const FMacro Details[]={
            {13,{-1241.38,858.26,546.8},{-1.,.52,1.},14.},
            {13,{-1323.,622.,596.},{-1.,.4,1.},33.},
            {7,{-1583.,511.,148.},{.72,.23,-1.},46.,true},
            {4,{-1583.,752.,-195.},{1.,.62,.27},56.,true},
            {3,{-1345.,364.,800.},{.32,.5,1.},106.,true},
            {10,{1440.,450.,-90.},{-1.,1.,-.35},57.},
            {7,{-1583.,510.,-122.},{.92,.31,.19},78.},
            {4,{-1443.,800.,5.},{.6,1.,1.},35.},
              {4,{-1773.,468.,-292.},{0.,.63,-.78},25.},
              {13,{-1323.,628.,596.},{-1.,-.65,.3},23.},
              {7,{-1583.,511.,148.},{.24,.13,-1.},32.,true},
        };
        if(FrameIndex>=int32(UE_ARRAY_COUNT(Details))) { FPlatformMisc::RequestExit(false); return; }
        const auto& Shot=Details[FrameIndex];
        if(!ProofStep)
        {
            Select(Shot.Index,Shot.Open);
            if(FrameIndex==6) Scene.Select(7,true,true);
            if(PlayerCameraManager) PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        Paused=true;
        Scene.Pose(0.,0.,0.,0.,Drive,0.);
        Scene.Backdrop(0.);
        Scene.Frame(0.,12.,1.,16./9.,false);
        const auto Axes=[](FVector A){return FVector(-A.X,-A.Z,A.Y);};
        const FVector Eye=Axes(Shot.Direction).GetSafeNormal();
        Scene.Camera->SetActorLocationAndRotation(Scene.Shift+Axes(Shot.Target)*.1+Eye*Shot.DistanceCm,(-Eye).Rotation());
        if(++ProofStep<32) return;
        FScreenshotRequest::RequestScreenshot(CaptureDir/FString::Printf(TEXT("Detail%04d.png"),FrameIndex++),false,false);
        ProofStep=0;
        return;
    }
    static constexpr double Shots[]={1.,9.,16.,18.25,19.65,21.,22.7,26.,33.,41.,45.,49.,54.,58.5,61.,68.,74.,79.,84.,91.,97.,104.,110.,115.,120.,125.,128.,137.,146.,148.5,151.,157.,162.,167.};
    const int32 Count=PearlViews().Num()+11;
    if((Film && FrameIndex>=(TourCheck ? int32(UE_ARRAY_COUNT(Shots)) : FPS*(Demo ? DemoDuration : Duration))) || (Proof && FrameIndex>=Count))
    {
        UE_LOG(LogTemp,Display,TEXT("PEARL finished %d captures"),FrameIndex);
        FPlatformMisc::RequestExit(false); return;
    }
    if(Proof)
    {
        if(ProofStep==0)
        {
            const int32 Special=FrameIndex-PearlViews().Num()-1;
            if(Special<0)
            {
                Act(FMath::Max(0,FrameIndex-1));
                if(Spread!=0. || Goal!=0. || Progress!=1. || Cutaway || StartDelay>0.)
                {
                    UE_LOG(LogTemp,Error,TEXT("Selection did not start fully assembled"));
                    FPlatformMisc::RequestExitWithStatus(false,1);
                    return;
                }
                if(FrameIndex==1) Spread=1.;
            }
            else if(Special==0) { Act(0); Act(ToggleSection); }
            else if(Special==1) { Act(4); Act(ToggleSection); }
            else if(Special==2) { Act(15); Act(ToggleSection); }
            else if(Special==3) { Act(16); Act(ToggleSection); }
            else if(Special==4) { Act(AcceleratorView); Act(ToggleSection); Accelerator=1.; }
            else if(Special==5) { Act(AcceleratorView); Spread=1.; Accelerator=.45; }
            else if(Special==6) { Act(PedalBoxView); Act(ToggleSection); Accelerator=.6; }
            else if(Special==7) { Act(18); Act(ToggleSection); }
            else if(Special==8) { Act(17); Act(ToggleSection); }
            else { Act(WiperView); Act(ToggleSection); }
        }
        if(++ProofStep<14) return;
        ProofStep=0;
    }
    if(Film)
    {
        TourTime=TourCheck ? Shots[FrameIndex] : double(FrameIndex)/FPS;
        if(Demo)
        {
            // Match the camera at both cuts. Each eight-second pass starts
            // and ends fully assembled, with a short hold at full separation.
            const bool Inside=TourTime>=DemoDuration*.5;
            if(Inside!=Cutaway) Act(ToggleSection);
            const double T=TourTime-(Inside ? DemoDuration*.5 : 0.);
            const double Pan=Ramp((T-.55)/6.9);
            Yaw=-37.-28.*(Inside ? 1.-Pan : Pan);
            Pitch=14.+12.*(Inside ? 1.-Pan : Pan);
            Spread=Ramp((T-.95)/2.65)*(1.-Ramp((T-4.38)/2.65));
            Zoom=.99;
        }
        else Tour(TourTime);
        if(TourCheck && ++ProofStep<18) return;
        ProofStep=0;
    }
    const FString File=FPaths::ConvertRelativePathToFull(CaptureDir /
        FString::Printf(TEXT("%s%04d.png"),Film?TEXT("Tour"):TEXT("View"),FrameIndex++));
    FScreenshotRequest::RequestScreenshot(File,false,false);
}

void APearlController::CheckLesson()
{
    if(Warmup>0) { --Warmup; return; }
    struct FCheckpoint { double Seconds; EPearlStage Stage; int32 Pulses; };
    static constexpr FCheckpoint Scenes[]={
        {.5,EPearlStage::Ready,0}, {4.,EPearlStage::Electric,9}, {7.,EPearlStage::Assist,9},
        {9.,EPearlStage::Assist,22}, {12.,EPearlStage::Coast,0}, {15.,EPearlStage::Recover,9},
        {18.,EPearlStage::Blend,9}, {21.,EPearlStage::Hold,0}
    };
    if(FrameIndex>=int32(UE_ARRAY_COUNT(Scenes)))
    {
        Act(ResetCamera);
        const bool Reset=InLesson && Cutaway && !Lesson.Replaying && Lesson.Time==0. && Spread==0.;
        Lesson.Accelerator=.3;
        Lesson.Advance(.1);
        FlushPressedKeys();
        const bool Passed=Reset && !Lesson.Driving && Lesson.Accelerator==0. && Lesson.Brake==0.;
        UE_LOG(LogTemp,Display,TEXT("PEARL city stop %s"),Passed?TEXT("passed"):TEXT("failed"));
        FPlatformMisc::RequestExitWithStatus(false,Passed ? 0 : 1);
        return;
    }
    const auto& Shot=Scenes[FrameIndex];
    if(ProofStep==0)
    {
        Lesson.Advance(Shot.Seconds-Lesson.Time);
        Act(TogglePlayback);
        Lesson.Advance(.25);
        Act(TogglePlayback);
        // Exercise the cutoff on the actual meshes before returning to the pose.
        if(FrameIndex==1) Spread=.08;
    }
    if(++ProofStep==2 && FrameIndex==1)
    {
        for(auto* Pulse:Scene.Tracers)
            if(Pulse->IsVisible()) { FPlatformMisc::RequestExitWithStatus(false,1); return; }
        Spread=0.;
    }
    if(ProofStep<18) return;
    int32 Visible=0;
    for(auto* Pulse:Scene.Tracers) if(Pulse->IsVisible()) ++Visible;
    if(!InLesson || !Cutaway || !FMath::IsNearlyEqual(Lesson.Time,Shot.Seconds) ||
       Lesson.Stage!=Shot.Stage || Visible!=Shot.Pulses)
    {
        UE_LOG(LogTemp,Error,TEXT("PEARL lesson checkpoint %d failed, time %.2f stage %d pulses %d"),
            FrameIndex,Lesson.Time,int32(Lesson.Stage),Visible);
        FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    ProofStep=0;
    FScreenshotRequest::RequestScreenshot(CaptureDir/FString::Printf(TEXT("Lesson%04d.png"),FrameIndex++),false,false);
}

void APearlController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    PollDownload();
    if(!Ready) return;
    if(Photo) { CapturePhoto(); return; }
    int32 W=0,H=0;
    GetViewportSize(W,H);
    if(H<1 || W<1) return;
    const double Dt=Film?1./FPS:(Touring || InLesson)?double(DeltaSeconds):FMath::Min(.067,double(DeltaSeconds));
    if(CameraCheck) CheckTourCamera(Dt,FVector2D(W,H));
    else if(PickCheck) CheckParts(W,H);
    else if(LessonCheck) CheckLesson();
    else if(Film || Proof) { Capture(); if(DetailProof) return; }
    else if(SwitchCheck)
    {
        // Keep the live audio test independent of input over the test window.
        if(StartTour) { StartTour=false; Act(ToggleTour); }
        AdvanceTour(Dt);
    }
    else Manual(Dt);
    if(SwitchCheck && Touring && TourTime>.9+SwitchStep*1.35)
    {
        constexpr int32 Order[]={PearlCantonese,PearlEnglish,PearlHindi,PearlBangla,PearlMandarin,PearlEnglish};
        constexpr const TCHAR* Files[]={TEXT("LiveZH.png"),TEXT("LiveEN.png"),TEXT("LiveHI.png"),TEXT("LiveBN.png"),TEXT("LiveCMN.png"),nullptr};
        if(SwitchStep>=int32(UE_ARRAY_COUNT(Order)))
        {
            UE_LOG(LogTemp,Display,TEXT("PEARL language switch passed"));
            FPlatformMisc::RequestExitWithStatus(false,0);
            return;
        }
        const int32 Next=Order[SwitchStep];
        if(SwitchStep%2) Act(TogglePlayback);
        Act(LanguageBase+Next);
        if(SwitchStep%2) Act(TogglePlayback);
        if(Language!=Next || !Audio.IsPlaying() || Captions[Language].IsEmpty())
        {
            UE_LOG(LogTemp,Error,TEXT("PEARL language switch failed at step %d"),SwitchStep);
            FPlatformMisc::RequestExitWithStatus(false,1);
            return;
        }
        if(Files[SwitchStep])
            FScreenshotRequest::RequestScreenshot(CaptureDir/Files[SwitchStep],false,false);
        ++SwitchStep;
    }
    if(InLesson)
    {
        Drive=Lesson.Recovering ? EDrive::Regen : Lesson.EngineOn ? EDrive::Hybrid : EDrive::Electric;
        Scene.Pose(Spread,Lesson.Crank,Lesson.Road,Lesson.Time,Drive,Lesson.Accelerator,&Lesson);
    }
    else
    {
        if(!PlaybackHeld() && (!Film || Warmup==0))
        {
            Time+=Dt;
            const bool Pedal=Scene.View==AcceleratorView || Scene.View==PedalBoxView;
            const double Stroke=Touring ? Ramp((TourTime-112.)/4.) : .5-.5*FMath::Cos(Time*2.9);
            const double Braking=Scene.View==16 ? .62*Stroke :
                Drive==EDrive::Regen && Scene.View!=3 ? .14 : -1.;
            Stand.Demonstrate(Drive,Dt,Pedal?Accelerator:-1.,Braking);
        }
        Scene.Pose(Spread,Stand.Crank,Stand.Road,Time,Drive,Stand.Accelerator,&Stand);
    }
    Scene.Backdrop(Spread);
    Scene.Frame(Yaw+TourCamera.Yaw,Pitch+TourCamera.Pitch,Zoom*TourCamera.Zoom,
        double(W)/H,!Clean && !Film && !Touring,InLesson,TourCamera.Pan);
}
