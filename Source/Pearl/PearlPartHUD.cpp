#include "PearlViewer.h"
#include "PearlText.h"
#include "CanvasItem.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"

namespace
{
    // Prefer the most specific existing component view for the small heading,
    // including when the selection came from Full vehicle or the city stop.
    const FString& PartSystem(const FString& Id)
    {
        static const TMap<FString,int32> Groups=[]
        {
            TMap<FString,int32> Result;
            // Later entries take priority over views that show several systems.
            for(int32 Index : {2,11,1,5,12,17,4,3,13,14,15,16,6,7,8,9,10,18,
                               PedalBoxView,AcceleratorView,FuelView,WiperView})
            {
                TArray<FString> Ids;
                PearlViews()[Index].Sections.ParseIntoArrayWS(Ids);
                for(const FString& Key:Ids) Result.Add(Key,Index);
            }
            Result.Add(TEXT("brakeLines"),16);
            Result.Add(TEXT("engineWiring"),12);
            Result.Add(TEXT("heater"),17);
            Result.Add(TEXT("sparePan"),17);
            return Result;
        }();
        return PearlViews()[Groups.FindRef(Id)].Label;
    }

    // Measure with the same face and scale used by the HUD. Prefer word
    // boundaries in English and avoid starting a Chinese line with punctuation.
    void WrapPartText(const FString& Text,const FSlateFontInfo& Font,float Width,TArray<FString>& Lines)
    {
        Lines.Reset();

        const FString Punctuation=TEXT("，、。；）.,)");
        int32 Start=0;
        while(Start<Text.Len())
        {
            int32 Break=Start;
            int32 End=Start+1;
            for(;End<=Text.Len();++End)
            {
                if(PearlText::Measure(Text.Mid(Start,End-Start),Font)>Width) break;
                if(End==Text.Len() || FChar::IsWhitespace(Text[End]) ||
                   ((Text[End-1]>=0x2e80 || Text[End]>=0x2e80) && !Punctuation.Contains(FString::Chr(Text[End]))))
                    Break=End;
            }
            if(Break==Start) Break=FMath::Max(Start+1,End-1);
            Lines.Add(Text.Mid(Start,Break-Start));
            Start=Break;
            while(Start<Text.Len() && FChar::IsWhitespace(Text[Start])) ++Start;
        }
    }
}

void APearlHUD::DrawPart(APearlController* C,float S,float W,float H)
{
    const auto& Scene=C->Scene;
    const auto& Pick=C->Picked;
    const auto& Text=Scene.PartText(Pick);
    const int32 TextIndex=Scene.Pieces[Pick.Piece].Ranges[Pick.Range].TextIndex;
    const FLinearColor White(.94f,.97f,1.f), Ice(.18f,.82f,.95f), Body(.64f,.74f,.82f);
    const FLinearColor Ink(.005f,.013f,.023f,.97f),Shadow(.001f,.004f,.008f,.65f);
    const FSlateFontInfo Small(Typeface.Get(),FMath::Max(8.f,10.f*S),TEXT("Bold"));
    const FSlateFontInfo Title(Typeface.Get(),FMath::Max(8.f,18.f*S),TEXT("Bold"));
    const FSlateFontInfo Detail(Typeface.Get(),FMath::Max(8.f,13.f*S),TEXT("Regular"));
    constexpr float Width=366.f, Pad=19.f;
    if(LastText!=TextIndex || LastScale!=S || LastLanguage!=C->Language)
    {
        WrapPartText(C->Language==PearlHindi?Text.TitleHi:C->Language==PearlBangla?Text.TitleBn:C->IsChinese()?Text.TitleZh:Text.Title,Title,(Width-2*Pad)*S,NameLines);
        WrapPartText(C->Language==PearlHindi?Text.DescriptionHi:C->Language==PearlBangla?Text.DescriptionBn:C->IsChinese()?Text.DescriptionZh:Text.Description,Detail,(Width-2*Pad)*S,DetailLines);
        WrapPartText(C->Language==PearlHindi?Text.ImpactHi:C->Language==PearlBangla?Text.ImpactBn:C->IsChinese()?Text.ImpactZh:Text.Impact,Detail,(Width-2*Pad)*S,ImpactLines);
        LastText=TextIndex;
        LastScale=S;
        LastLanguage=C->Language;
    }
    const float NameStep=FMath::Max(30.f,14.f/S), DetailStep=FMath::Max(23.f,14.f/S);
    const float Height=66.f+NameStep*NameLines.Num()+DetailStep*DetailLines.Num()
        +(ImpactLines.IsEmpty()?0.f:44.f+DetailStep*ImpactLines.Num());
    const bool Pedals=Scene.View==AcceleratorView || Scene.View==PedalBoxView;
    const float Left=C->InLesson?399.f:264.f, Right=W-Width-(Pedals?333.f:32.f);
    const float Top=157.f, Bottom=H-146.f-Height;
    const FVector World=Scene.Anchor(Pick);
    FVector2D Point=FVector2D::ZeroVector;
    bool Visible=C->ProjectWorldLocationToScreen(World,Point);
    Point/=S;
    Visible=Visible && Point.X>Left-17 && Point.X<W-(Pedals?315.f:12.f) && Point.Y>86 && Point.Y<H-90;
    // Keep the card steady while the car turns. Change corners only if a
    // moving point would disappear under its own card.
    float X=C->CardLeft?Left:Right, Y=C->CardTop?Top:Bottom;
    if(Visible && Point.X>X-15 && Point.X<X+Width+15 && Point.Y>Y-15 && Point.Y<Y+Height+15)
    {
        const float OtherX=C->CardLeft?Right:Left;
        if(Point.X<OtherX-15 || Point.X>OtherX+Width+15)
        {
            C->CardLeft=!C->CardLeft;
            X=OtherX;
        }
        else
        {
            C->CardTop=Point.Y>H*.5;
            Y=C->CardTop?Top:Bottom;
        }
    }
    if(Visible && FPlatformTime::Seconds()>=C->NextPinCheck)
    {
        // A hidden surface should never appear to point at a different part.
        // Throttle this test independently of the full-rate projected marker.
        const FVector Eye=C->PlayerCameraManager->GetCameraLocation();
        const FVector Ray=World-Eye;
        C->PinVisible=!Scene.Pick(Eye,Ray.GetSafeNormal(),Ray.Size()-.04).IsValid();
        C->NextPinCheck=FPlatformTime::Seconds()+.12;
    }
    const bool Pinned=Visible && C->PinVisible;
    auto Line=[&](float X1,float Y1,float X2,float Y2,FLinearColor Color,float Thickness)
    {
        DrawLine(X1*S,Y1*S,X2*S,Y2*S,Color,Thickness*S);
    };
    if(Pinned)
    {
        const float PX=Point.X,PY=Point.Y;
        const float EndX=FMath::Clamp(PX,X+24,X+Width-24);
        const float EndY=PY<Y?Y:PY>Y+Height?Y+Height:Y+Height*.5f;
        const float Edge=EndY==Y || EndY==Y+Height ? EndX : (PX<X?X:X+Width);
        for(int32 Pass=0;Pass<2;++Pass)
        {
            const auto Color=Pass==0?Shadow:Ice;
            Line(PX,PY,Edge,EndY,Color,Pass==0?3.6f:1.4f);
            for(int32 I=0;I<32;++I)
            {
                const float A=I*UE_PI/16.f,B=(I+1)*UE_PI/16.f;
                Line(PX+10*FMath::Cos(A),PY+10*FMath::Sin(A),PX+10*FMath::Cos(B),PY+10*FMath::Sin(B),Color,Pass==0?5.f:2.f);
            }
        }
        DrawRect(Ink,(PX-4)*S,(PY-4)*S,8*S,8*S);
        DrawRect(White,(PX-2)*S,(PY-2)*S,4*S,4*S);
    }
    DrawRect(FLinearColor(0,0,0,.22f),(X+3)*S,(Y+5)*S,Width*S,Height*S);
    DrawRect(Ink,X*S,Y*S,Width*S,Height*S);
    Line(X,Y,X+Width,Y,Ice,2);
    auto Label=[&](float Row,const FString& Value,const FSlateFontInfo& Font,FLinearColor Color)
    {
        PearlText::Draw(Canvas,FVector2D(FMath::RoundToFloat((X+Pad)*S),FMath::RoundToFloat(Row*S)),Value,Font,Color,false,(Width-Pad*2)*S);
    };
    const FString& View=PartSystem(Scene.Pieces[Pick.Piece].Id);
    const FString Heading=PearlText::Translate(TEXT("PART"),C->Language)+TEXT("    /    ")+PearlText::Translate(View,C->Language).ToUpper();
    Label(Y+14,Heading,Small,Ice);
    float Row=Y+38;
    for(const auto& L:NameLines) { Label(Row,L,Title,White); Row+=NameStep; }
    Row+=8;
    for(const auto& L:DetailLines) { Label(Row,L,Detail,Body); Row+=DetailStep; }
    if(!ImpactLines.IsEmpty())
    {
        Line(X+Pad,Row+9,X+Width-Pad,Row+9,FLinearColor(.12f,.24f,.31f),1);
        Label(Row+17,PearlText::Translate(TEXT("WHY IT MATTERS"),C->Language),Small,Ice);
        Row+=44;
        for(const auto& L:ImpactLines) { Label(Row,L,Detail,White); Row+=DetailStep; }
    }
    const float CX=X+Width-22, CY=Y+22;
    const FBox2D Close(FVector2D((CX-18)*S,(CY-18)*S),FVector2D((CX+18)*S,(CY+18)*S));
    const auto Color=Close.IsInside(C->Mouse)?Ice:Body;
    Line(CX-5,CY-5,CX+5,CY+5,Color,1.8f);
    Line(CX-5,CY+5,CX+5,CY-5,Color,1.8f);
    C->Buttons.Add(FPearlButton{Close,ClearPart});
    C->Buttons.Add(FPearlButton{FBox2D(FVector2D(X*S,Y*S),FVector2D((X+Width)*S,(Y+Height)*S)),PanelBackground});
}
