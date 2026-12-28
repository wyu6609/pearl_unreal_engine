#include "PearlViewer.h"
#include "UnrealClient.h"

// Exercise the same pointer handling, deprojection, live meshes and HUD as
// manual viewing. Captures are produced only by the opt-in package test.
void APearlController::CheckParts(int32 W,int32 H)
{
    if(Warmup>0) { --Warmup; return; }
    auto Fail=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Error,TEXT("PEARL part check %d failed: %s"),FrameIndex,Reason);
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    auto Click=[&](double X,double Y)
    {
        Mouse={W*X,H*Y};
        BeginPointer();
        UpdatePointer(true,false);
    };
    if(!Scene.CompleteCatalog) { Fail(TEXT("incomplete catalog")); return; }
    auto Press=[this](int32 Action)
    {
        const auto* B=Buttons.FindByPredicate([Action](const FPearlButton& Entry){return Entry.Action==Action;});
        if(!B) return false;
        Mouse=B->Rect.GetCenter();
        BeginPointer();
        UpdatePointer(true,false);
        return true;
    };
    if(FrameIndex==6)
    {
        if(!ProofStep)
        {
            if(!Press(ClearPart) || Picked.IsValid()) { Fail(TEXT("close button")); return; }
            Select(0);
            Act(UseEnglish);
        }
        if(++ProofStep<14) return;
        if(!Press(ToggleLanguages) || !LanguageMenu) { Fail(TEXT("dropdown")); return; }
        FScreenshotRequest::RequestScreenshot(CaptureDir/TEXT("Part0006.png"),false,false);
        ++FrameIndex;
        ProofStep=0;
        return;
    }
    if(FrameIndex>=7)
    {
        if(++ProofStep>1500) { Fail(TEXT("download timeout")); return; }
        if(ProofStep==2)
        {
            if(FrameIndex==7)
            {
                if(!Press(UseCantonese) || !IsChinese() || LanguageMenu) { Fail(TEXT("dropdown selection")); return; }
            }
            else Act(UseEnglish);
            if(!Press(DownloadMovie) || !MovieCopy.IsValid()) { Fail(TEXT("download button")); return; }
            return;
        }
        if(ProofStep<5 || MovieCopy.IsValid()) return;
        const FString Expected=FrameIndex==7?TEXT("Toyota-RAV4-XA50.mp4"):TEXT("Toyota-RAV4-XA50 (1).mp4");
        if(FPaths::GetCleanFilename(SavedMovie)!=Expected) { Fail(TEXT("saved film filename")); return; }
        if(FrameIndex==7)
        {
            FScreenshotRequest::RequestScreenshot(CaptureDir/TEXT("Part0007.png"),false,false);
            ++FrameIndex;
            ProofStep=0;
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("PEARL part inspection passed"));
        FPlatformMisc::RequestExitWithStatus(false,0);
        return;
    }
    if(ProofStep==0)
    {
        switch(FrameIndex)
        {
            case 0: Select(0); break;
            case 1:
                Act(UseCantonese);
                if(!IsChinese() || !Picked.IsValid()) { Fail(TEXT("language switch")); return; }
                break;
            case 2:
                Act(UseEnglish);
                Act(ToggleSection);
                if(Picked.IsValid()) { Fail(TEXT("hidden selection")); return; }
                Select(4,true);
                break;
            case 3: Spread=.78; Act(LanguageBase+PearlHindi); break;
            case 4: StartLesson(false); Act(LanguageBase+PearlBangla); break;
            case 5: Select(AcceleratorView,true); Accelerator=.45; Act(UseCantonese); break;
        }
        if(FrameIndex!=1 && FrameIndex!=3 && Picked.IsValid()) { Fail(TEXT("view reset")); return; }
    }
    if(++ProofStep==10 && FrameIndex!=1 && FrameIndex!=3)
    {
        if(FrameIndex==0)
        {
            Mouse={.43*W,.52*H};
            BeginPointer();
            Mouse.X+=12;
            UpdatePointer(true,true);
            UpdatePointer(true,false);
            if(Picked.IsValid() || Yaw==PearlViews()[0].Yaw) { Fail(TEXT("orbit gesture")); return; }
            Yaw=PearlViews()[0].Yaw;
            Click(.43,.52);
            if(!Picked.IsValid() || Scene.Pieces[Picked.Piece].Id!=TEXT("shell")) { Fail(TEXT("hood")); return; }
            Click(.24,.21);
            if(Picked.IsValid()) { Fail(TEXT("background")); return; }
            Click(.43,.52);
        }
        else
        {
            const double Center=InLesson?.63:Scene.View==AcceleratorView?.484:.57;
            for(int32 I=0; I<=10 && !Picked.IsValid(); ++I)
                for(int32 J=-I; J<=I && !Picked.IsValid(); ++J)
                    for(int32 K=-I; K<=I && !Picked.IsValid(); ++K)
                        if(FMath::Max(FMath::Abs(J),FMath::Abs(K))==I) Click(Center+K*.014,.5+J*.021);
        }
        if(!Picked.IsValid()) { Fail(TEXT("surface click")); return; }
        FVector2D Screen;
        if(!ProjectWorldLocationToScreen(Scene.Anchor(Picked),Screen) || (Screen-Mouse).Size()>2.)
            { Fail(TEXT("anchor projection")); return; }
    }
    if(ProofStep<18) return;
    if(!Picked.IsValid()) { Fail(TEXT("lost selection")); return; }
    const auto& Text=Scene.PartText(Picked);
    if(Text.Title.IsEmpty() || Text.TitleZh.IsEmpty() || Text.Description.IsEmpty() || Text.DescriptionZh.IsEmpty()
        || Text.Impact.IsEmpty() || Text.ImpactZh.IsEmpty()
        || Text.TitleHi.IsEmpty() || Text.DescriptionHi.IsEmpty() || Text.ImpactHi.IsEmpty()
        || Text.TitleBn.IsEmpty() || Text.DescriptionBn.IsEmpty() || Text.ImpactBn.IsEmpty())
        { Fail(TEXT("part text")); return; }
    UE_LOG(LogTemp,Display,TEXT("PEARL pick %d: %s range %d %s"),FrameIndex,*Scene.Pieces[Picked.Piece].Id,Picked.Range,*Text.Title);
    ProofStep=0;
    FScreenshotRequest::RequestScreenshot(CaptureDir/FString::Printf(TEXT("Part%04d.png"),FrameIndex++),false,false);
}
