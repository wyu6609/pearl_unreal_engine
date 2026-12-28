#include "PearlViewer.h"
#include "PearlText.h"
#include "PearlFlow.h"
#include "PearlLesson.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"

namespace
{
struct FCityCue
{
    const TCHAR* Title;
    const TCHAR* First;
    const TCHAR* Second;
};

// Keep the copy tied to the same outputs as the chassis, including manual
// transitions that do not follow the order of the replay.
FCityCue CityCue(const FPearlLesson& Lesson)
{
    switch(Lesson.Stage)
    {
        case EPearlStage::Electric:
            return {TEXT("Electric launch"), TEXT("Front motor MG2 turns the wheels."),
                    TEXT("Press farther to bring in the engine.")};
        case EPearlStage::Assist:
            if(Lesson.RearAssist)
                return {TEXT("Rear assist example"), TEXT("The rear motor adds drive at the"),
                        TEXT("back wheels when extra grip helps.")};
            return {TEXT("Engine joins in"), TEXT("The engine and front motor share"),
                    TEXT("the load. Release to coast.")};
        case EPearlStage::Coast:
            return {TEXT("Coasting"), TEXT("The wheels are still turning."),
                    TEXT("Brake gently to recover energy.")};
        case EPearlStage::Recover:
            return {TEXT("Regenerative braking"), TEXT("The wheels turn MG2 to generate"),
                    TEXT("electricity that charges the battery.")};
        case EPearlStage::Blend:
            if(Lesson.Recovering)
                return {TEXT("Blended braking"), TEXT("MG2 still generates electricity."),
                        TEXT("Disc brakes add stopping force.")};
            return {TEXT("Friction braking"), TEXT("Recovery fades at low speed."),
                    TEXT("Disc brakes bring the car to rest.")};
        case EPearlStage::Hold:
            return {TEXT("Stopped"), TEXT("The brakes hold the car still."),
                    TEXT("Stored energy can help it start again.")};
        default:
            if(Lesson.EngineOn)
                return {TEXT("Charging"), TEXT("The engine turns MG1 to charge"), TEXT("the battery while stopped.")};
            return {TEXT("Ready to roll"), TEXT("The engine is off."),
                    TEXT("Press the accelerator gently to start.")};
    }
}
}

void APearlHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* C=Cast<APearlController>(GetOwningPlayerController());
    if(!C || !Canvas || C->Clean) return;
    C->Buttons.Reset();
    if(!Typeface) Typeface=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/Roboto.Roboto"));
    const float S=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    if(S<.1f) return;
    const float W=Canvas->SizeX/S, H=Canvas->SizeY/S;
    const FLinearColor Snow(.94f,.97f,1), Silver(.55f,.65f,.74f), Slate(.31f,.40f,.48f);
    const FLinearColor Ice(.18f,.82f,.95f), Ink(.005f,.011f,.017f,.88f), Rule(.29f,.44f,.55f,.35f);
    auto Label=[&](float X,float Y,const FString& String,float Size,FLinearColor Color,bool Strong=false,bool Center=false,float Max=0)
    {
        const float Points=FMath::Max(8.f,Size*S);
        const FName Face(Strong?TEXT("Bold"):TEXT("Regular"));
        const FSlateFontInfo Font=Typeface?FSlateFontInfo(Typeface.Get(),Points,Face):
            FCoreStyle::GetDefaultFontStyle(Face,Points);
        PearlText::Draw(Canvas,FVector2D(FMath::RoundToFloat(X*S),FMath::RoundToFloat(Y*S)),
            PearlText::Translate(String,C->Language),Font,Color,Center,Max*S);
    };
    auto Box=[&](float X,float Y,float Width,float Height,FLinearColor Color)
    {
        DrawRect(Color,X*S,Y*S,Width*S,Height*S);
    };
    auto Line=[&](float X,float Y,float X1,float Y1,FLinearColor Color,float Thick=1)
    {
        DrawLine(X*S,Y*S,X1*S,Y1*S,Color,Thick*S);
    };
    auto Hit=[&](float X,float Y,float Width,float Height,int32 Action)
    {
        const FBox2D Rect(FVector2D(X*S,Y*S),FVector2D((X+Width)*S,(Y+Height)*S));
        C->Buttons.Add(FPearlButton{Rect,Action});
        return !C->Proof && Rect.IsInside(C->Mouse);
    };
    auto Button=[&](float X,float Y,float Wid,const FString& Title,int32 Index,bool On)
    {
        const bool Hot=Hit(X,Y,Wid,34,Index);
        Box(X,Y,Wid,34,On?FLinearColor(.035f,.153f,.192f,.92f):Hot?FLinearColor(.07f,.11f,.15f,.88f):Ink);
        if(On) Box(X,Y+32,Wid,2,Ice);
        Label(X+Wid*.5f,Y+8,Title,11,On?Ice:Hot?Snow:Silver,true,true,Wid-10);
    };
    if(!C->Ready)
    {
        Box(0,0,W,H,Ink);
#if WITH_EDITOR
        Label(42,54,TEXT("Vehicle files unavailable"),18,Snow,true);
        Label(42,97,TEXT("Extract the complete Windows ZIP again. Developers can run Tools/Build.ps1 to restore materials."),14,Silver);
#else
        // A standalone user may never have reached the language selector.
        Label(W*.5f,H*.5f-85,TEXT("Vehicle files unavailable"),21,Snow,true,true);
        Label(W*.5f,H*.5f-34,TEXT("Extract the entire ZIP to a new folder, then run Pearl.exe from that folder."),14,Silver,false,true);
        Label(W*.5f,H*.5f-5,TEXT("If the problem continues, download a fresh copy of the ZIP."),14,Silver,false,true);
        Label(W*.5f,H*.5f+43,TEXT("无法加载车辆文件。请将整个压缩包解压到新文件夹，然后在该文件夹中运行 Pearl.exe。"),13,Silver,false,true);
        Label(W*.5f,H*.5f+71,TEXT("如果问题仍然存在，请重新下载压缩包。"),13,Silver,false,true);
#endif
        return;
    }
    const int32 View=C->Scene.View;
    const auto& DisplayState=C->InLesson?C->Lesson:C->Stand;
    const int32 Mode=DisplayState.Recovering?2:DisplayState.EngineOn?1:0;
    const auto& V=PearlViews()[View];
    const TCHAR* States[]={TEXT("Electric drive"),TEXT("Hybrid drive"),TEXT("Regenerative braking")};
    const TCHAR* Paths[]={
        TEXT("The battery feeds the inverter and front motor. The engine is off."),
        TEXT("Engine and MG2 drive the front axle. The rear motor assists."),
        TEXT("Green pulses follow recovered energy back to the battery.")};
    // Subtle edge fades keep white captions readable on a reflected light strip.
    for (int32 J=0; J<36; ++J)
    {
        const float A=1.f-J/36.f;
        const FLinearColor Wash(.002f,.006f,.012f,A*A*.84f);
        Box(0,J*5,W,5,Wash);
        Box(0,H-(J+1)*5,W,5,Wash);
        if(!C->Touring) Box(J*9,0,9,H,FLinearColor(.003f,.008f,.014f,A*.78f));
    }
    // Three offset chevrons form the layer mark.
    for(int32 I=0; I<3; ++I)
    {
        const int32 Y=31+I*7;
        Line(33,Y,46,Y+6,Ice,2.5f);
        Line(46,Y+6,59,Y,Ice,2.5f);
    }
    Label(76,25,TEXT("Toyota RAV4 5th Gen Hybrid"),17,Snow,true);
    Line(382,28,382,54,Rule);
    Label(404,30,TEXT("XA50    /    2022 HYBRID SE"),12,Silver,true);
    if(!C->Film)
    {
        if(C->Touring)
            Button(W-464,24,155,C->IsChinese()?(C->Subtitles?TEXT("字幕 开    S"):TEXT("字幕 关    S")):
                (C->Subtitles?TEXT("Subtitles on    S"):TEXT("Subtitles off    S")),ToggleSubtitles,C->Subtitles);
    }
    // Draw last and register hits first so a dropdown never activates the
    // cutaway, the pin card or the documentary underneath it.
    auto HeaderTools=[&]()
    {
        if(C->Film) return;
        const float End=W-(C->Touring?478.f:C->InLesson?227.f:409.f);
        const float SaveX=End-156, LangX=SaveX-170;
        const FLinearColor Dark(.005f,.014f,.024f,.99f), Hover(.034f,.102f,.135f);
        auto Tool=[&](float X,float Y,float Width,float Height,int32 Action,bool On=false)
        {
            const FBox2D R(FVector2D(X*S,Y*S),FVector2D((X+Width)*S,(Y+Height)*S));
            C->Buttons.Insert(FPearlButton{R,Action},0);
            const bool Hot=R.IsInside(C->Mouse) && !C->Proof;
            Box(X,Y,Width,Height,On || Hot ? Hover : Dark);
            return Hot || On ? Ice : Snow;
        };
        const bool Busy=C->MovieCopy.IsValid();
        const auto SaveColor=Tool(SaveX,24,156,34,DownloadMovie,Busy);
        Line(SaveX+17,32,SaveX+17,43,Ice,1.6f);
        Line(SaveX+12,39,SaveX+17,44,Ice,1.6f);
        Line(SaveX+22,39,SaveX+17,44,Ice,1.6f);
        Line(SaveX+10,48,SaveX+24,48,Ice,1.6f);
        Label(SaveX+33,32,Busy?(C->IsChinese()?TEXT("正在保存"):TEXT("Saving...")):
            (C->IsChinese()?TEXT("下载 MP4"):TEXT("Download MP4")),11,SaveColor,true);
        const auto LangColor=Tool(LangX,24,156,34,ToggleLanguages,C->LanguageMenu);
        Label(LangX+15,32,PearlLanguages[C->Language].Name,11,LangColor,true);
        const float Tip=C->LanguageMenu?38:44;
        Line(LangX+129,82-Tip,LangX+135,Tip,Ice,1.8f);
        Line(LangX+135,Tip,LangX+141,82-Tip,Ice,1.8f);
        if(C->LanguageMenu)
        {
            const float Width=256, RowHeight=56;
            Box(LangX+3,68,Width,RowHeight*PearlLanguageCount,FLinearColor(0,0,0,.25f));
            for(int32 I=0;I<PearlLanguageCount;++I)
            {
                const float Y=64+I*RowHeight;
                const auto Tint=Tool(LangX,Y,Width,RowHeight,LanguageBase+I,C->LanguageCursor==I);
                Label(LangX+16,Y+7,PearlLanguages[I].Name,12,Tint,true);
                Label(LangX+16,Y+30,PearlLanguages[I].Voice,10,Silver);
                if(I==C->Language)
                {
                    Line(LangX+220,Y+27,LangX+225,Y+32,Ice,2);
                    Line(LangX+225,Y+32,LangX+236,Y+21,Ice,2);
                }
            }
            Line(LangX,64,LangX+Width,64,Ice,2);
        }
        else if(C->MovieNoticeUntil>FPlatformTime::Seconds())
        {
            const bool OK=!C->SavedMovie.IsEmpty();
            Tool(End-367,65,367,61,OK?RevealMovie:DownloadMovie);
            Label(End-351,73,OK?(C->IsChinese()?TEXT("已保存至下载文件夹"):TEXT("Saved to Downloads")):
                (C->IsChinese()?TEXT("保存失败，点击重试"):TEXT("Save failed. Click to retry.")),11,OK?Ice:Snow,true);
            Label(End-351,98,OK?FPaths::GetCleanFilename(C->SavedMovie)+(C->IsChinese()?FString(TEXT("    打开文件夹")):PearlText::Translate(TEXT("    Show in folder"),C->Language)):
                (C->IsChinese()?TEXT("请检查磁盘空间及影片文件。"):TEXT("Check disk space and the included MP4.")),10,Silver);
        }
    };
    if(C->Scene.CrankTrace || (View==5 && !C->Picked.IsValid() && C->Spread<.04 && C->Zoom<=1.06 && C->Yaw>=-94 && C->Yaw<-49 && C->Pitch>16 && C->Pitch<54))
    {
        auto Pin=[&](const FVector& Point,float Dx,float Dy,const TCHAR* Text,float Width)
        {
            const FVector Screen=Project(Point+C->Scene.Shift);
            const float X=Screen.X/S, Y=Screen.Y/S;
            const float Tx=FMath::Clamp(X+Dx,C->Touring?24.f:248.f,W-Width-24.f);
            const float Ty=FMath::Clamp(Y+Dy,C->Touring?96.f:156.f,H-160.f);
            const float End=FMath::Clamp(X,Tx+10,Tx+Width-10);
            Line(X,Y,End,Ty+14,Ice,1.2f);
            Box(X-3,Y-3,6,6,Ice);
            Box(Tx,Ty,Width,28,Ink);
            Label(Tx+Width*.5f,Ty+5,Text,11,Snow,true,true);
        };
        if(C->Scene.CrankTrace)
        {
            // Project the crank axis in UE centimetres. Its five journals run
            // from source z=-345 to +55 mm. The carrier lies at +123 mm.
            const double U=C->Scene.TraceProgress;
            if(U<.81) Pin({158.3,14.5,51.1},-147,-167,C->IsChinese()?TEXT("曲轴"):TEXT("Crankshaft"),145);
            const FVector A(158.3,14.5,51.1), B(158.3,-12.3,51.1);
            const FVector From=Project(A+C->Scene.Shift);
            const FVector To=Project(FMath::Lerp(A,B,FMath::Clamp((C->TourTime-18.1)/2.55,0.,1.))+C->Scene.Shift);
            const FLinearColor Warm(1.f,.65f,.21f);
            Line(From.X/S,From.Y/S,To.X/S,To.Y/S,Warm.CopyWithNewOpacity(.63f),2.f);
            Box(To.X/S-4,To.Y/S-4,8,8,Warm);
            // The plate is annular. Anchor the label on its near rim, away
            // from the sun gear and the bore at its centre.
            if(C->TourTime>=20.45) Pin({164.1,-12.3,52.7},171,-157,C->IsChinese()?TEXT("行星架"):TEXT("Carrier"),132);
        }
        else
        {
            const auto& Live=C->InLesson?C->Lesson:C->Stand;
            Pin({136,-28,69},-80,-161,Live.Hybrid.MG2Kw<-.05 ? TEXT("Generating") : TEXT("Front drive"),116);
            Pin({-78,0,54},-179,-106,Live.BatteryCharging() ? TEXT("Charging") : TEXT("Traction battery"),144);
            Pin({-148,1,37},27,108,Live.RearAssist ? TEXT("Rear assist") : TEXT("Rear motor"),117);
        }
    }
    if(C->Touring)
    {
        const float T=C->TourTime;
        const TCHAR* Title=*V.Label;
        const TCHAR* Detail=*V.Caption;
        const FLinearColor Accent=Mode==2 ? FLinearColor(.31f,1.f,.49f) : Ice;
        if(View==0)
        {
            Title = T<5.?TEXT("Toyota RAV4 5th Gen Hybrid"):T<12.?TEXT("Beneath the bodywork"):TEXT("Back on the road");
            Detail = T<12.?TEXT("2022 Hybrid SE    /    XA50    /    Electronic on-demand AWD"):TEXT("Recovered energy helps power the next start.");
        }
        if(View==4) { Title=TEXT("Inside the engine"); Detail=TEXT("A25A-FXS    /    2.5 L inline four    /    Atkinson cycle"); }
        if(View==7) {Title=TEXT("The power split"); Detail=T<24.5?TEXT("The crankshaft drives the planet carrier."):TEXT("The sun gear connects to the motor-generator MG1.");}
        if(View==6) {Title=TEXT("Electronic CVT"); Detail=TEXT("MG1 helps control engine speed independently of road speed.");}
        if(View==5) { Title=States[Mode]; Detail=Paths[Mode]; }
        if(View==5 && T>=57. && T<64.) Detail=TEXT("219 combined net horsepower    /    Gasoline and electric drive");
        if(View==5 && T>=64. && T<70.) Detail=TEXT("An electric cable links the rear drive to the inverter.");
        if(View==AcceleratorView) Detail=TEXT("Two sensors report pedal travel to the hybrid controller.");
        if(View==15) Detail=T<100.?TEXT("Steering wheel, column and intermediate shaft"):TEXT("Electric motor assistance    /    14.3 to 1 steering ratio");
        if(View==3) { Title=TEXT("Friction braking"); Detail=TEXT("Hydraulic pressure pushes the pads against each disc."); }
        if(View==16) Detail=T<118.?TEXT("The stroke sensor measures pedal travel."):TEXT("Electronic control coordinates hydraulic braking and regeneration.");
        if(View==2) {Title=TEXT("The XA50 chassis"); Detail=TEXT("Sport-tuned suspension on the Hybrid SE");}
        const bool Comparing=T>=130. && T<149.;
        if(Comparing)
        {
            Title=T<134.8?TEXT("Friction braking"):T<140.?TEXT("Recovering energy"):TEXT("City fuel economy");
            Detail=T<134.8?TEXT("The discs turn motion into heat."):T<140.?TEXT("MG2 converts part of that motion into electricity."):TEXT("2022 RAV4   /   EPA estimates, U.S. mpg");
            if(C->IsChinese())
            {
                Title=T<134.8?TEXT("摩擦制动"):T<140.?TEXT("回收能量"):TEXT("市区油耗对比");
                Detail=T<134.8?TEXT("制动盘把动能转化为热量。"):T<140.?TEXT("二号电机把部分动能转化为电能。"):TEXT("2022 款 RAV4   /   美国环保署估算值，每加仑英里数");
            }
        }
        if(!Comparing && T<166.5 && !C->Scene.CrankTrace)
            DrawPearlFlow(W,H,T>=149.?T-19.:T,C->IsChinese(),Label,Box,Line,&C->Stand);
        if(Comparing)
        {
            const float X=W-408, Y=95;
            const FLinearColor Gold(1.f,.59f,.24f), Green(.27f,.92f,.58f);
            Box(X,Y,376,178,Ink);
            const bool Compare=T>=140.;
            Label(X+20,Y+15,Compare?(C->IsChinese()?TEXT("2022 款四驱车型   /   美国 EPA"):TEXT("2022 RAV4 AWD    /    EPA MPG")):
                (C->IsChinese()?TEXT("制动时，动能去了哪里？"):TEXT("Where does braking energy go?")),13,Snow,true);
            for(int32 I=0;I<2;I++)
            {
                const bool HybridRow=I==0;
                const float Row=Y+52+I*52;
                const FLinearColor Tint=HybridRow?Green:Gold;
                const double Reveal=Compare?(HybridRow?140.:140.32):(HybridRow?134.8:130.);
                const float Progress=FMath::Clamp((T-Reveal)/.85,0.,1.);
                if(Compare && T>=Reveal)
                    Box(X+6,Row-4,3,27,Tint);
                Label(X+20,Row,HybridRow?(C->IsChinese()?TEXT("混动 SE"):TEXT("Hybrid SE")):
                    (C->IsChinese()?TEXT("汽油 XLE"):TEXT("Gas XLE")),12,Tint,true);
                if(Compare)
                {
                    const int City=HybridRow?41:27, Highway=HybridRow?38:33;
                    Box(X+118,Row+6,153,8,Rule);
                    Box(X+118,Row+6,153*Progress*City/41.f,8,Tint);
                    if(T>=Reveal)
                    {
                        Label(X+293,Row-3,FString::FromInt(City),15,Tint,true,true);
                        Label(X+342,Row-1,FString::FromInt(Highway),13,Silver,true,true);
                    }
                }
                else
                {
                    const auto& Live=C->Stand;
                    const double Work=HybridRow?Live.RecoveredWh:Live.FrictionWh;
                    const float Pulse=float(Work-FMath::FloorToDouble(Work));
                    Line(X+113,Row+9,X+189,Row+9,Rule,2);
                    if(Progress>0. && (HybridRow?Live.Hybrid.RegenKw:Live.Hybrid.FrictionKw)>.05) Box(X+113+71*Pulse,Row+6,6,6,Tint);
                    Label(X+204,Row,HybridRow?(C->IsChinese()?TEXT("部分电能存入电池"):TEXT("Some stored in pack")):
                        (C->IsChinese()?TEXT("主要转化为热量"):TEXT("Mostly heat")),11,Snow,true);
                }
            }
            Label(X+19,Y+145,Compare?(C->IsChinese()?TEXT("横条为市区里程，右列为高速里程"):TEXT("Bars show city mpg. Right column shows highway.")):
                (C->IsChinese()?TEXT("混动车也会使用摩擦制动。"):TEXT("The hybrid also uses friction brakes.")),10,Silver);
        }
        Label(42,H-106,Title,24,Snow,true);
        Label(43,H-58,Detail,12,Silver);
        if(!C->Film && C->Subtitles)
        {
            for(const FPearlCue& Cue:C->Captions[C->Language])
            {
                if(T<Cue.Begin) break;
                if(T>=Cue.End) continue;
                const FSlateFontInfo SubFont(Typeface.Get(),FMath::Max(8.f,16.f*S),TEXT("Regular"));
                const float Wid=FMath::Clamp(PearlText::Measure(Cue.Text,SubFont)/S+48.f,260.f,W-94.f);
                Box((W-Wid)*.5f,H-163,Wid,42,Ink);
                Label(W*.5f,H-156,Cue.Text,16,Snow,false,true,Wid-20);
                break;
            }
        }
        Box(42,H-21,(W-84),1,Rule);
        Box(42,H-22,(W-84)*T/169.,2,Accent);
        if(!C->Film)
        {
            if(C->TourCamera.Held() && !C->Paused)
            {
                Button(W-294,24,112,TEXT("PAUSED"),TogglePlayback,true);
            }
            else Button(W-294,24,112,C->Paused?TEXT("Resume"):TEXT("Pause"),TogglePlayback,C->Paused);
            Button(W-175,24,142,TEXT("Exit film    T"),ToggleTour,false);
        }
        HeaderTools();
        return;
    }
    auto Primary=[&](float X,float Y,float Width,const FString& Title,int32 Action)
    {
        const bool Hot=Hit(X,Y,Width,34,Action);
        Box(X,Y,Width,34,Hot?Snow:Ice);
        Label(X+Width*.5f,Y+8,Title,11,FLinearColor(.004f,.02f,.03f),true,true);
    };
    Line(32,80,W-32,80,Rule);
    auto BottomBar=[&](bool IsPaused)
    {
        Line(32,H-84,W-32,H-84,Rule);
        Button(32,H-64,110,IsPaused?TEXT("Play"):TEXT("Pause"),TogglePlayback,IsPaused);
        Button(146,H-64,115,TEXT("Reset    R"),ResetCamera,false);
        Button(283,H-64,116,TEXT("Assemble"),AssembleCar,C->Spread<.001f);
        const float Left=423, Right=W-383, Mid=H-47;
        C->Scrub=FBox2D(FVector2D(Left*S,(Mid-20)*S),FVector2D(Right*S,(Mid+20)*S));
        Box(Left,Mid-2,Right-Left,4,FLinearColor(.09f,.145f,.195f,.94f));
        const float Progress=(Right-Left)*C->Spread;
        Box(Left,Mid-2,Progress,4,Ice);
        Box(Left+Progress-3,Mid-9,6,18,Snow);
        Label(Right+41,H-56,FString::Printf(TEXT("%d%%"),int32(FMath::RoundToInt(C->Spread*100))),12,Ice,true,true);
        Button(W-313,H-64,115,TEXT("Explode"),ExplodeCar,C->Spread>.999f);
        Button(W-184,H-64,152,TEXT("Hide controls    H"),ToggleHUD,false);
        Label(W-369,H-125,TEXT("Drag to orbit     /     Scroll to zoom     /     Space to pause"),10,Silver);
        if(C->Picked.IsValid()) DrawPart(C,S,W,H);
        else Label(C->InLesson?406:266,H-125,C->IsChinese()?TEXT("点击零件查看名称和功能"):TEXT("Click a part to see what it does"),11,Ice,true);

        // Register background regions last, so the controls inside still win.
        Hit(0,0,W,82,PanelBackground);
        Hit(0,H-84,W,84,PanelBackground);
        if(C->InLesson) Hit(32,H*.5f-298,346,596,PanelBackground);
        else Hit(30,98,201,H-183,PanelBackground);
        if(View==AcceleratorView || View==PedalBoxView) Hit(W-314,H*.49f-213,282,423,PanelBackground);
        HeaderTools();
    };
    if(C->InLesson)
    {
        const FPearlLesson& L=C->Lesson;
        const FCityCue Cue=CityCue(L);
        const FLinearColor Green(.30f,1.f,.49f), Amber(1.f,.56f,.20f);
        const FLinearColor Accent=L.Recovering ? Green : (L.Friction>0. ? Amber : Ice);
        const float X=54, Y=H*.5f-298, Width=302;
        Button(W-213,24,181,TEXT("Exit city stop    D"),ToggleLesson,false);
        Button(W-213,98,181,C->Cutaway?TEXT("Show body    C"):TEXT("Show drivetrain    C"),ToggleSection,C->Cutaway);
        Box(32,Y,Width+44,596,FLinearColor(.005f,.012f,.021f,.95f));
        Box(32,Y,Width+44,2,Accent);
        Label(X,Y+20,TEXT("CITY STOP"),11,Accent,true);
        Label(X+249,Y+20,L.Paused?TEXT("PAUSED"):L.Replaying?TEXT("REPLAY"):L.ReplayFinished()?TEXT("FINISHED"):TEXT("MANUAL"),10,Silver,true,true);
        Label(X,Y+46,Cue.Title,20,Snow,true);
        Label(X,Y+87,Cue.First,12,Silver);
        Label(X,Y+109,Cue.Second,12,Silver);
        Line(X,Y+145,X+Width,Y+145,Rule);

        // The flow graphic and 3D cables share a clock and a visibility test.
        // Keep the component order fixed so reversals are easy to follow.
        const bool Flowing=C->Cutaway && L.ShowFlow(C->Spread);
        const FLinearColor Path=Flowing?Accent:Slate;
        const float Axis=Y+178, PitchX=80;
        const TCHAR* Nodes[]={TEXT("Battery"),TEXT("Inverter"),TEXT("MG2"),TEXT("Front wheels")};
        for(int32 I=0; I<4; ++I)
        {
            const float Center=X+31+PitchX*I;
            Label(Center,Axis+17,Nodes[I],10,Flowing?Snow:Silver,true,true);
            if(I==0)
            {
                Box(Center-12,Axis-7,22,14,Path);
                Box(Center+10,Axis-3,3,6,Path);
                Box(Center-10,Axis-5,18,10,Ink);
            }
            else if(I==1)
            {
                Box(Center-10,Axis-8,20,16,Path);
                for(int32 K=-1; K<=1; ++K) Box(Center+K*5-1,Axis-5,2,10,Ink);
            }
            else
            {
                // Motor rotor and wheel.
                for(int32 K=0; K<16; ++K)
                {
                    const float A=K*UE_PI/8.f, B=(K+1)*UE_PI/8.f;
                    Line(Center+9*FMath::Cos(A),Axis+9*FMath::Sin(A),
                         Center+9*FMath::Cos(B),Axis+9*FMath::Sin(B),Path,I==2?2.f:4.f);
                }
                if(I==2) Box(Center-4,Axis-4,8,8,Path);
                else for(int32 K=0; K<5; ++K)
                {
                    const float A=K*2*UE_PI/5.f;
                    Line(Center,Axis,Center+8*FMath::Cos(A),Axis+8*FMath::Sin(A),Path,2);
                }
            }
            if(I==3) continue;
            const float Start=Center+19, End=Center+PitchX-19;
            const bool Motor=I!=0;
            const bool Active=Motor ? C->Cutaway && C->Spread<.08 && FMath::Abs(L.Hybrid.MG2Kw)>.05 : Flowing;
            const bool Back=Motor ? L.Hybrid.MG2Kw<0. : L.BatteryCharging();
            Line(Start,Axis,End,Axis,Active?(Back?Green:Ice):Rule,1.5f);
            if(!Active) continue;
            const float Tip=Back?Start:End, Tail=Tip+(Back?6:-6);
            Line(Tail,Axis-5,Tip,Axis,Back?Green:Ice,2);
            Line(Tail,Axis+5,Tip,Axis,Back?Green:Ice,2);
            const double Cycle=Motor?L.MG2Phase:L.FlowPhase;
            Box(FMath::Lerp(Start,End,float(Cycle-FMath::FloorToDouble(Cycle)))-2.5f,Axis-2.5f,5,5,Snow);
        }
        if(!C->Cutaway)
            Label(X,Y+229,TEXT("Press C to see the drivetrain."),11,Ice,true);
        else if(C->Spread>=.08)
            Label(X,Y+229,TEXT("Assemble to follow the energy flow."),11,Ice,true);
        else
        {
            auto Meter=[&](float Left,const TCHAR* Caption,double Value,FLinearColor Color)
            {
                Label(Left,Y+223,Caption,10,Silver);
                Box(Left,Y+246,138,4,Rule);
                Box(Left,Y+246,138*Value,4,Color);
            };
            Meter(X,TEXT("Wheel speed"),L.Speed,Ice);
            Meter(X+164,TEXT("Friction braking"),L.Friction,Amber);
        }
        Line(X,Y+270,X+Width,Y+270,Rule);
        Label(X,Y+286,TEXT("PEDAL TRAVEL"),10,Silver,true);
        auto Pedal=[&](float Top,bool Brake,FBox2D& Rail)
        {
            const float Value=Brake?L.Brake:L.Accelerator;
            const float Left=X+49, Length=Width-49, Mid=Top+38;
            Rail=FBox2D(FVector2D(Left*S,(Mid-18)*S),FVector2D((Left+Length)*S,(Mid+18)*S));
            const bool Hot=!C->Proof && Rail.IsInside(C->Mouse);
            const FLinearColor Color=Brake?Amber:Ice;
            const FLinearColor Pad=Hot || Value>0?Color:Slate;
            // Wide hanging brake pad and narrow floor-hinged accelerator.
            const float Face=Top+(Brake?19+Value*7:6+Value*12);
            if(Brake)
            {
                Line(X+11,Top+2,X+18,Face+1,Pad,4);
                Box(X+1,Face,34,19,Pad);
                for(int32 I=0; I<5; ++I) Box(X+5+I*6,Face+4,2,11,Ink);
            }
            else
            {
                Box(X+8,Face,20,Top+42-Face,Pad);
                for(int32 I=0; I<3; ++I) Box(X+12+I*5,Face+4,2,Top+38-Face,Ink);
                Box(X+6,Top+44,24,3,Pad);
            }
            Box(Left,Top,24,21,FLinearColor(.042f,.074f,.10f));
            Label(Left+12,Top+2,Brake?TEXT("S"):TEXT("W"),10,Color,true,true);
            Label(Left+33,Top,Brake?TEXT("Brake"):TEXT("Accelerator"),12,Snow,true);
            Label(X+Width-20,Top,FString::Printf(TEXT("%d%%"),FMath::RoundToInt(100.f*Value)),11,Color,true,true);
            Box(Left,Mid-2,Length,4,Rule);
            Box(Left,Mid-2,Length*Value,4,Color);
            Box(Left+Length*Value-3,Mid-9,6,18,Hot?Color:Snow);
        };
        Pedal(Y+314,false,C->ThrottleRail);
        Pedal(Y+381,true,C->BrakeRail);
        Label(X,Y+445,L.Paused?TEXT("Press Space to resume."):
            TEXT("Hold W or S, or drag a slider. Release to lift."),10,Silver);
        if(L.Replaying)
        {
            Button(X,Y+481,Width,TEXT("Restart replay    Enter"),ReplayLesson,false);
            Box(X,Y+513,Width*L.Time/FPearlLesson::ReplayDuration,2,Ice);
        }
        else Primary(X,Y+481,Width,TEXT("Replay city stop    /    22 s    /    Enter"),ReplayLesson);
        Label(X,Y+537,TEXT("Illustrative example"),11,Silver,true);
        Label(X,Y+559,TEXT("Warm engine, room to charge the battery."),10,Silver);
        BottomBar(L.Paused);
        return;
    }
    Primary(W-395,24,174,TEXT("Try a city stop    D"),ToggleLesson);
    Button(W-213,24,181,TEXT("Play documentary"),ToggleTour,false);
    Label(36,108,TEXT("COMPONENTS"),10,Slate,true);
    const float Step=FMath::Min(35.f,(H-278.f)/PearlViews().Num());
    for(int32 I=0; I<PearlViews().Num(); ++I)
    {
        const float Y=139+I*Step;
        const bool On=View==I, Hot=Hit(30,Y,201,Step,I);
        if(On || Hot)
        {
            Box(30,Y,201,Step-1,On?FLinearColor(.045f,.18f,.23f,.78f):FLinearColor(.1f,.16f,.22f,.4f));
            if(On) Box(30,Y,2.4f,Step-1,Ice);
        }
        Label(45,Y+5,FString::Printf(TEXT("%02d"),I+1),10,On?Ice:Slate,true);
        Label(78,Y+4,PearlViews()[I].Label,12,On?Snow:Hot?Ice:Silver,On,false,150);
    }
    FString Caption=V.Caption;
    if(C->Cutaway && View==0) Caption=TEXT("Drivetrain, suspension and wheels");
    if(C->Cutaway && View==17) Caption=TEXT("Second row   /   Center belt, vents and USB-C sockets");
    if(C->Cutaway && View==WiperView) Caption=TEXT("Windshield wipers   /   Motor, linkage and two pivots");
    if(C->Cutaway && View==18) Caption=TEXT("Electric water pump   /   Impeller, stator and thermostat");
    Label(266,99,Caption,13,Snow,true,false,W-750);
    if(View==5)
    {
        const TCHAR* Flow[]={
            TEXT("Battery to front motor. The gas engine is off."),
            TEXT("Engine and front motor drive together. The rear motor assists."),
            TEXT("Front motor to battery. Braking recovers energy.")};
        Label(266,125,C->Spread>=.08 ? TEXT("Assemble to follow the energy flow.") : Flow[Mode],
            12,Mode==2?FLinearColor(.34f,1.f,.52f):Ice);
    }
    if(View==0)
        Button(W-213,98,181,C->Cutaway?TEXT("Show body    C"):TEXT("Show drivetrain    C"),ToggleSection,C->Cutaway);
    else if(View==3)
        Button(W-213,98,181,C->Cutaway?TEXT("Show wheels    C"):TEXT("Front brake    C"),ToggleSection,C->Cutaway);
    else if(View==17)
        Button(W-213,98,181,C->Cutaway?TEXT("Full cabin    C"):TEXT("Second row    C"),ToggleSection,C->Cutaway);
    else if(View==WiperView)
        Button(W-213,98,181,C->Cutaway?TEXT("Full system    C"):TEXT("Front linkage    C"),ToggleSection,C->Cutaway);
    else if(View==18)
        Button(W-213,98,181,C->Cutaway?TEXT("Cooling loop    C"):TEXT("Inside pump    C"),ToggleSection,C->Cutaway);
    else if(V.HasCutaway)
        Button(W-213,98,181,C->Cutaway?TEXT("Show covers    C"):TEXT("Show inside    C"),ToggleSection,C->Cutaway);
    if(View==AcceleratorView || View==PedalBoxView)
    {
        const FLinearColor Amber(.98f,.61f,.25f);
        const float X=W-314, Y=H*.49f-213, Inner=X+21, Length=240;
        const float Demand=C->Accelerator;
        Box(X,Y,282,423,Ink);
        Box(X,Y,282,2,Ice);
        Label(Inner,Y+16,TEXT("PEDAL TRAVEL"),11,Silver,true);
        Label(X+221,Y+12,FString::Printf(TEXT("%d%%"),FMath::RoundToInt(Demand*100)),14,Snow,true,true);
        C->PedalRail=FBox2D(FVector2D(Inner*S,(Y+41)*S),FVector2D((Inner+Length)*S,(Y+75)*S));
        Box(Inner,Y+56,Length,4,Rule);
        Box(Inner,Y+56,Length*Demand,4,Ice);
        Box(Inner+Length*Demand-3,Y+49,6,18,Snow);
        Label(Inner,Y+75,TEXT("Drag to press"),11,Silver);
        Button(X+143,Y+72,119,C->CyclePedal?TEXT("Hold    P"):TEXT("Cycle    P"),CycleAccelerator,C->CyclePedal);
        Line(Inner,Y+121,Inner+Length,Y+121,Rule);
        Label(Inner,Y+136,TEXT("A65     /     DUAL HALL SENSOR"),10,Silver,true);
        for(int32 J=0;J<2;++J)
        {
            const float Volts=PearlMotion::PedalVoltage(Demand,J==1);
            const FLinearColor Color=J==0?Ice:Amber;
            const float Top=Y+164+48*J;
            Label(Inner,Top,J==0?TEXT("VPA    Position"):TEXT("VPA2    Cross-check"),12,Color,true);
            Label(X+231,Top,FString::Printf(TEXT("%.2f V"),Volts),12,Snow,true,true);
            Box(Inner,Top+26,Length,3,Rule);
            Box(Inner,Top+26,Length*Volts/5.f,3,Color);
        }
        Label(Inner,Y+254,TEXT("Illustrative voltages   /   5 V scale"),10,Silver);
        Line(Inner,Y+287,Inner+Length,Y+287,Rule);
        Label(Inner,Y+302,TEXT("A29     /     HYBRID CONTROL ECU"),10,Silver,true);
        Label(Inner,Y+328,TEXT("The ECU checks both signals"),12,Snow);
        Label(Inner,Y+349,TEXT("and uses speed and battery state"),12,Snow);
        Label(Inner,Y+370,TEXT("to request motor torque and"),12,Snow);
        Label(Inner,Y+391,TEXT("engine power as needed."),12,Snow);
    }
    Button(30,H-126,201,TEXT("Auto orbit    O"),ToggleOrbit,C->AutoOrbit);
    BottomBar(C->Paused);
}
