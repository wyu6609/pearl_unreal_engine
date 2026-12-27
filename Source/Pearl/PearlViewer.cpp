#include "PearlViewer.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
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
    constexpr int32 FPS=24;
    constexpr int32 Duration=149;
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
    StartTour=FParse::Param(FCommandLine::Get(),TEXT("Documentary"));
    TourCheck=FParse::Param(FCommandLine::Get(),TEXT("TourCheck"));
    Demo=Film && FParse::Param(FCommandLine::Get(),TEXT("PearlDemo"));
    Clean=Demo;
    Touring=Film;
    if (Proof || Film)
    {
        IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Captures")),true);
        GEngine->bEnableOnScreenDebugMessages=false;
    }
    if(Film)
    {
        // A high quality JPEG sequence avoids a long blocking PNG write on every frame.
        UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,
            [this](int32 W, int32 H, const TArray<FColor>& Pixels)
            {
                TArray64<uint8> Data;
                const FString Path=FPaths::ProjectSavedDir()/TEXT("Captures")/
                    FString::Printf(TEXT("%s%04d.jpg"),TourCheck?TEXT("Check"):Demo?TEXT("Demo"):TEXT("Film"),FrameIndex-1);
                if(!FImageUtils::CompressImage(Data,TEXT("jpg"),FImageView(Pixels.GetData(),W,H),96) ||
                    !FFileHelper::SaveArrayToFile(Data,*Path))
                    FPlatformMisc::RequestExitWithStatus(false,1);
            });
    }
    SetViewTarget(Scene.Camera);
}

void APearlController::Select(int32 Index, bool Reveal)
{
    const auto& V=PearlViews()[Index];
    Drive=Index==19 ? EDrive::Regen : EDrive::Hybrid;
    Cutaway=Reveal && V.HasCutaway;
    Scene.Select(Index,Cutaway);
    if(PlayerCameraManager) PlayerCameraManager->SetGameCameraCutThisFrame();
    Yaw=V.Yaw; Pitch=V.Elevation; Zoom=1.;
    // A manual selection always cancels any pending separation, even on reselect.
    Spread=Goal=From=0.;
    Progress=1.; StartDelay=0;
}

void APearlController::StopTour()
{
    if(!Touring) return;
    Audio.Stop();
    Touring=false;
    Drive=Scene.View==19 ? EDrive::Regen : EDrive::Hybrid;
}

void APearlController::Act(int32 Action)
{
    if(Action==24){ Paused=!Paused; if(Touring) Audio.Pause(Paused); return; }
    if(Action==25){ Clean=!Clean; return; }
    if(Action==26)
    {
        Paused=false; AutoOrbit=false;
        if(Touring) { StopTour(); Select(0); }
        else { Select(0); Touring=true; TourTime=0; Audio.Start(this); }
        return;
    }
    StopTour();
    if(PearlViews().IsValidIndex(Action)) Select(Action);
    if(Action==23 && (Scene.View==0 || PearlViews()[Scene.View].HasCutaway))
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
    if(StartTour) { StartTour=false; Act(26); }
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
    if(Tap(EKeys::Right) || Tap(EKeys::Down)) Act((Scene.View+1)%PearlViews().Num());
    if(Tap(EKeys::Left) || Tap(EKeys::Up)) Act((Scene.View+PearlViews().Num()-1)%PearlViews().Num());
    if(Tap(EKeys::Escape)) { ConsoleCommand(TEXT("quit")); return; }
    if(HasMouse && Tap(EKeys::LeftMouseButton))
    {
        int32 Action=INDEX_NONE;
        if(!Clean) for(const auto& B : Buttons) if(B.Rect.IsInside(Mouse)) { Action=B.Action; break; }
        Scrubbing=!Clean && !Touring && Scrub.IsInside(Mouse);
        Orbit=Action<0 && !Scrubbing;
        if(Action>=0) Act(Action);
        if(Orbit || Scrubbing) StopTour();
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
        StopTour();
        Zoom=FMath::Clamp(Zoom*(Tap(EKeys::MouseScrollUp)?1.11:1./1.11),.82,4.);
    }
    if(Paused) return;
    if(Touring)
    {
        TourTime+=Dt; Tour(TourTime);
        if(TourTime>=Duration){ StopTour(); Select(0); }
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
    auto Shot=[&](int32 Index,double Angle,double Elevation,double Amount,
                   EDrive Power=EDrive::Hybrid,bool Inside=true,double Magnification=1.)
    {
        if(Scene.View!=Index || Cutaway!=(Inside && PearlViews()[Index].HasCutaway)) Select(Index,Inside);
        Drive=Power; Yaw=Angle; Pitch=Elevation; Spread=Amount; Progress=1.; Zoom=Magnification;
    };
    const auto Hybrid=EDrive::Hybrid, EV=EDrive::Electric, Regen=EDrive::Regen;
    // Opening question, then follow the crank into the transaxle.
    if(T<11.3) Shot(0,-33.-T*3.8,9.+14.*Ramp(T/9.),Ramp((T-4.1)/6.1),Hybrid,false,.955+.038*Ramp(T/4.));
    else if(T<18.) Shot(4,34.-(T-11.3)*7.5,12.+4.*Ramp((T-11.)/6.),.29*(1.-Ramp((T-11.3)/3.2)));
    else if(T<24.5) Shot(7,-45.-(T-18.)*6.5,20.-10.*Ramp((T-18.)/6.),.29*(1.-Ramp((T-18.)/4.)));
    else if(T<29.5) Shot(7,-87.-(T-24.5)*4.8,10.,0.,Hybrid,true,1.+.11*Ramp((T-24.5)/4.));
    else if(T<38.) Shot(6,42.+(T-29.5)*5.1,23.,.34*(1.-Ramp((T-31.)/6.)));
    else if(T<44.) Shot(8,-26.+(T-38.)*6.,36.+8.*Ramp((T-38.)/6.),.62*(1.-Ramp((T-38.)/5.)),EV);
    else if(T<47.1) Shot(5,-57.-(T-44.)*5.,30.,0.,EV);
    else if(T<51.5) Shot(9,-42.-(T-47.1)*10.,39.,.42*(1.-Ramp((T-47.)/4.)),EV);
    else if(T<57.) Shot(5,-71.-(T-51.5)*3.,34.,0.,EV);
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
    else if(T<143.5) Shot(5,-87.+(T-130.)*2.1,40.-10.*Ramp((T-130.)/12.),0.,Regen);
    else Shot(0,-72.+(T-143.5)*6.,22.-10.*Ramp((T-143.5)/4.5),1.-Ramp((T-143.5)/4.4),EV,false);
}

void APearlController::Capture()
{
    if(Warmup>0) { --Warmup; return; }
    static constexpr double Shots[]={1.,9.,16.,21.,26.,33.,41.,45.,49.,54.,61.,68.,74.,79.,84.,91.,97.,104.,110.,115.,120.,125.,128.,137.,146.,148.5};
    const int32 Count=PearlViews().Num()+5;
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
            else if(Special==0) { Act(0); Act(23); }
            else if(Special==1) { Act(4); Act(23); }
            else if(Special==2) { Act(15); Act(23); }
            else { Act(16); Act(23); }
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
            if(Inside!=Cutaway) Act(23);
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
    const double Dt=Film?1./FPS:Touring?double(DeltaSeconds):FMath::Min(.067,double(DeltaSeconds));
    if(Film || Proof) Capture(); else Manual(Dt);
    if(!Paused && (!Film || Warmup==0))
    {
        Time+=Dt;
        Road+=Dt*(Drive==EDrive::Regen ? .32 : .48);
        if(Drive==EDrive::Hybrid) Crank+=Dt*3.4;
    }
    Scene.Pose(Spread,Crank,Road,Time,Drive);
    Scene.Frame(Yaw,Pitch,Zoom,double(W)/H,!Clean && !Film && !Touring);
}
