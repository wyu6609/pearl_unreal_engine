#include "PearlViewer.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Font.h"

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
    auto Label=[&](float X,float Y,const FString& String,float Size,FLinearColor Color,bool Strong=false,bool Center=false)
    {
        const FSlateFontInfo Font(Typeface.Get(),FMath::Max(8.f,Size*S),Strong?TEXT("Bold"):TEXT("Regular"));
        FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X*S),FMath::RoundToFloat(Y*S)),FText::FromString(String),Font,Color);
        Item.bCentreX=Center;
        Canvas->DrawItem(Item);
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
        Label(X+Wid*.5f,Y+8,Title,11,On?Ice:Hot?Snow:Silver,true,true);
    };
    if(!C->Ready)
    {
        Label(42,54,TEXT("Missing vehicle assets. Run Preview.cmd to set up the Concept Car materials."),16,Snow);
        return;
    }
    const int32 View=C->Scene.View, Mode=int32(C->Drive);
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
    if(View==5 && C->Spread<.04 && C->Zoom<=1.06 && C->Yaw>=-94 && C->Yaw<-49 && C->Pitch>16 && C->Pitch<54)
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
        Pin({136,-28,69},-80,-161,Mode==2 ? TEXT("Generating") : TEXT("Front drive"),116);
        Pin({-78,0,54},-179,-106,Mode==2 ? TEXT("Charging") : TEXT("Traction battery"),144);
        Pin({-148,1,37},27,108,Mode==1 ? TEXT("Rear assist") : TEXT("Rear motor"),117);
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
        if(View==15) Detail=T<100.?TEXT("Steering wheel, column and intermediate shaft"):TEXT("Electric motor assistance    /    14.3 to 1 steering ratio");
        if(View==3) { Title=TEXT("Friction braking"); Detail=TEXT("Hydraulic pressure pushes the pads against each disc."); }
        if(View==16) Detail=T<118.?TEXT("The stroke sensor measures pedal travel."):TEXT("Electronic control coordinates hydraulic braking and regeneration.");
        if(View==2) {Title=TEXT("The XA50 chassis"); Detail=TEXT("Sport-tuned suspension on the Hybrid SE");}
        Label(42,H-106,Title,26,Snow,true);
        Label(43,H-58,Detail,13,Silver);
        Box(42,H-21,(W-84),1,Rule);
        Box(42,H-22,(W-84)*T/149.,2,Accent);
        if(!C->Film)
        {
            Button(W-294,24,112,C->Paused?TEXT("Resume"):TEXT("Pause"),24,C->Paused);
            Button(W-175,24,142,TEXT("Exit film    T"),26,false);
        }
        return;
    }
    Button(W-213,24,181,TEXT("Play documentary"),26,false);
    Line(32,80,W-32,80,Rule);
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
        Label(78,Y+4,PearlViews()[I].Label,12,On?Snow:Hot?Ice:Silver,On);
    }
    Label(266,99,View==0 && C->Cutaway ? FString(TEXT("Drivetrain, suspension and wheels")) : V.Caption,13,Snow,true);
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
        Button(W-213,98,181,C->Cutaway?TEXT("Show body    C"):TEXT("Show drivetrain    C"),23,C->Cutaway);
    else if(View==3)
        Button(W-213,98,181,C->Cutaway?TEXT("Show wheels    C"):TEXT("Front brake    C"),23,C->Cutaway);
    else if(V.HasCutaway)
        Button(W-213,98,181,C->Cutaway?TEXT("Show covers    C"):TEXT("Show inside    C"),23,C->Cutaway);
    Button(30,H-126,201,TEXT("Auto orbit    O"),28,C->AutoOrbit);
    Line(32,H-84,W-32,H-84,Rule);
    Button(32,H-64,110,C->Paused?TEXT("Play"):TEXT("Pause"),24,C->Paused);
    Button(146,H-64,115,TEXT("Reset    R"),27,false);
    Button(283,H-64,116,TEXT("Assemble"),29,C->Spread<.001f);
    const float Left=423, Right=W-383, Mid=H-47;
    C->Scrub=FBox2D(FVector2D(Left*S,(Mid-20)*S),FVector2D(Right*S,(Mid+20)*S));
    Box(Left,Mid-2,Right-Left,4,FLinearColor(.09f,.145f,.195f,.94f));
    const float Progress=(Right-Left)*C->Spread;
    Box(Left,Mid-2,Progress,4,Ice);
    Box(Left+Progress-3,Mid-9,6,18,Snow);
    Label(Right+41,H-56,FString::Printf(TEXT("%d%%"),int32(FMath::RoundToInt(C->Spread*100))),12,Ice,true,true);
    Button(W-313,H-64,115,TEXT("Explode"),30,C->Spread>.999f);
    Button(W-184,H-64,152,TEXT("Hide controls    H"),25,false);
    Label(W-369,H-125,TEXT("Drag to orbit     /     Scroll to zoom     /     Space to pause"),10,Silver);
}
