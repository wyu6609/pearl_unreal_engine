#pragma once
#include "PearlLanguages.h"
#include "Fonts/SlateFontInfo.h"

class UCanvas;
namespace PearlText
{
    FString Translate(const FString& English,int32 Language);
    float Measure(const FString& Value,const FSlateFontInfo& Font);
    void Draw(UCanvas* Canvas,FVector2D Pos,const FString& Value,const FSlateFontInfo& Font,
        FLinearColor Color,bool Center=false,float MaxWidth=0);
}
