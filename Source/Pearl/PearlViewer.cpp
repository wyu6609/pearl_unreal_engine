#include "PearlViewer.h"
#include "Camera/CameraActor.h"
#include "Engine/Engine.h"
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
    constexpr int32 FPS=30;
    constexpr int32 Duration=36;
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
    Proof=FParse::Param(FCommandLine::Get(),TEXT("PearlProof"));
    FParse::Value(FCommandLine::Get(),TEXT("Warmup="),Warmup);
    Ready=Scene.Load(GetWorld());
    if(!Ready)
    {
        UE_LOG(LogTemp,Error,TEXT("PEARL missing or invalid geometry / materials. Run Preview.cmd to provision the UE template assets."));
        if(Proof || Film) FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    bShowMouseCursor=!(Film || Proof);
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    Select(0);
    Goal=1.; Progress=0.; StartDelay=1.8;
    Touring=Film;
    if (Proof || Film)
    {
        IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Captures")),true);
        GEngine->bEnableOnScreenDebugMessages=false;
    }
    SetViewTarget(Scene.Camera);
}

void APearlController::Select(int32 Index)
{
    const auto& V=PearlViews()[Index];
    Cutaway=V.Cutaway;
    Scene.Select(Index,Cutaway);
    Yaw=V.Yaw; Pitch=V.Elevation; Zoom=1.;
    Spread=Goal=V.InitialSpread;
    Progress=1.; StartDelay=0;
}

void APearlController::Act(int32 Action)
{
    if(Action==24){ Paused=!Paused; return; }
    if(Action==25){ Clean=!Clean; return; }
    if(Action==26)
    {
        Touring=!Touring; Paused=false;
        TourTime=0; AutoOrbit=false;
        if(Touring) { Select(0); Drive=EDrive::Hybrid; }
        return;
    }
    Touring=false;
    if(PearlViews().IsValidIndex(Action)) Select(Action);
    if(Action>=20 && Action<=22) { Drive=EDrive(Action-20); Paused=false; }
    if(Action==23 && (Scene.View==0 || PearlViews()[Scene.View].Cutaway))
    {
        Cutaway=!Cutaway;
        if(Scene.View==0) { StartDelay=0.; Progress=1.; }
        Scene.Select(Scene.View,Cutaway);
    }
    if(Action==27) { Select(Scene.View); AutoOrbit=false; }
    if(Action==28) AutoOrbit=!AutoOrbit;
    if(Action==29 || Action==30)
    {
        From=Spread; Goal=Action==29?0.:1.;
        Progress=0; StartDelay=0; Paused=false;
    }
}

void APearlController::Manual(double Dt)
{
    LastMouse=Mouse;
    const bool HasMouse=GetMousePosition(Mouse.X,Mouse.Y);
    auto Tap=[this](FKey K){return WasInputKeyJustPressed(K);};
    if(Tap(EKeys::SpaceBar)) Act(24);
    if(Tap(EKeys::H)) Act(25);
    if(Tap(EKeys::T)) Act(26);
    if(Tap(EKeys::C)) Act(23);
    if(Tap(EKeys::Home) || Tap(EKeys::R)) Act(27);
    if(Tap(EKeys::O)) Act(28);
    if(Tap(EKeys::A)) Act(29);
    if(Tap(EKeys::E)) Act(30);
    if(Tap(EKeys::One)) Act(20);
    if(Tap(EKeys::Two)) Act(21);
    if(Tap(EKeys::Three)) Act(22);
    if(Tap(EKeys::Right) || Tap(EKeys::Down)) Act((Scene.View+1)%PearlViews().Num());
    if(Tap(EKeys::Left) || Tap(EKeys::Up)) Act((Scene.View+PearlViews().Num()-1)%PearlViews().Num());
    if(Tap(EKeys::Escape)) { ConsoleCommand(TEXT("quit")); return; }
    if(HasMouse && Tap(EKeys::LeftMouseButton))
    {
        int32 Action=INDEX_NONE;
        if(!Clean) for(const auto& B : Buttons) if(B.Rect.IsInside(Mouse)) { Action=B.Action; break; }
        Scrubbing=!Clean && Scrub.IsInside(Mouse);
        Orbit=Action<0 && !Scrubbing;
        if(Action>=0) Act(Action);
        if(Orbit || Scrubbing) Touring=false;
        LastMouse=Mouse;
    }
    if(HasMouse && Orbit)
    {
        AutoOrbit=false;
        Yaw-=(Mouse.X-LastMouse.X)*.25;
        Pitch=FMath::Clamp(Pitch+(Mouse.Y-LastMouse.Y)*.23,-84.,86.);
    }
    if(HasMouse && Scrubbing)
    {
        StartDelay=0; Progress=1.;
        Spread=Goal=FMath::Clamp((Mouse.X-Scrub.Min.X)/Scrub.GetSize().X,0.,1.);
    }
    // A complete tap can arrive in one input frame. Consume its position first.
    if(!IsInputKeyDown(EKeys::LeftMouseButton)) Orbit=Scrubbing=false;
    if(Tap(EKeys::MouseScrollUp) || Tap(EKeys::MouseScrollDown))
    {
        Touring=false;
        Zoom=FMath::Clamp(Zoom*(Tap(EKeys::MouseScrollUp)?1.11:1./1.11),.82,4.);
    }
    if(Paused) return;
    if(Touring)
    {
        TourTime+=Dt; Tour(TourTime);
        if(TourTime>=Duration){ Touring=false; Select(0); }
    }
    else
    {
        if(AutoOrbit) Yaw+=Dt*9.;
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
    auto Shot=[&](int32 Index,double Angle,double Elevation,double Amount,EDrive Power=EDrive::Hybrid)
    {
        if(Scene.View!=Index) Select(Index);
        Drive=Power; Yaw=Angle; Pitch=Elevation; Spread=Amount; Progress=1.;
    };
    if(T<9.) Shot(0,-43.-T*2.85,13.+9.*Ramp((T-1.)/6.),Ramp((T-1.6)/6.1));
    else if(T<14.) Shot(4,22.-(T-9.)*7.,10.+7.*Ramp((T-9.)/5.),.42*(1.-Ramp((T-9.)/2.6)));
    else if(T<18.) Shot(7,-64.-(T-14.)*8.,14.,.28*(1.-Ramp((T-14.)/2.5)));
    else if(T<22.) Shot(8,-25.+(T-18.)*11.,35.,.75*(1.-Ramp((T-18.)/3.5)));
    else if(T<31.) Shot(5,-58.-(T-22.)*3.3,31.+10.*Ramp((T-22.)/9.),0.,
        T<25.?EDrive::Electric:T<28.?EDrive::Hybrid:EDrive::Regen);
    else Shot(0,-72.+(T-31.)*6.,22.-9.*Ramp((T-31.)/4.),1.-Ramp((T-31.)/4.));
}

void APearlController::Capture()
{
    if(Warmup>0) { --Warmup; return; }
    const int32 Count=PearlViews().Num()+2;
    if((Film && FrameIndex>=FPS*Duration) || (Proof && FrameIndex>=Count))
    {
        UE_LOG(LogTemp,Display,TEXT("PEARL finished %d captures"),FrameIndex);
        FPlatformMisc::RequestExit(false); return;
    }
    if(Proof)
    {
        if(ProofStep==0)
        {
            Act(FrameIndex==Count-1 ? 0 : FMath::Max(0,FrameIndex-1));
            if(FrameIndex==1) Spread=1.;
            if(FrameIndex==Count-1) Act(23);
        }
        if(++ProofStep<14) return;
        ProofStep=0;
    }
    if(Film) Tour(TourTime=double(FrameIndex)/FPS);
    const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Captures") /
        FString::Printf(TEXT("%s%04d.png"),Film?TEXT("Tour"):TEXT("View"),FrameIndex++));
    FScreenshotRequest::RequestScreenshot(File,false,false);
}

void APearlController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if(!Ready) return;
    int32 W=0,H=0;
    GetViewportSize(W,H);
    if(H<1 || W<1) return;
    const double Dt=Film?1./FPS:FMath::Min(.067,double(DeltaSeconds));
    if(Film || Proof) Capture(); else Manual(Dt);
    if(!Paused && (!Film || Warmup==0))
    {
        Time+=Dt;
        Road+=Dt*.48;
        if(Drive==EDrive::Hybrid) Crank+=Dt*3.4;
    }
    Scene.Pose(Spread,Crank,Road,Time,Drive);
    Scene.Frame(Yaw,Pitch,Zoom,double(W)/H,!Clean && !Film);
}
