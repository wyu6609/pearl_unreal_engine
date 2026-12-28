#include "PearlText.h"
#include "PearlChinese.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontCache.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Misc/FileHelper.h"

namespace PearlText
{
FString Translate(const FString& Original,int32 Language)
{
    if(Language==PearlEnglish) return Original;
    if(PearlIsChinese(Language))
    {
        static const TMap<FString,FString> More={
            {TEXT("The engine turns MG1 to charge"),TEXT("发动机驱动 MG1，")},
            {TEXT("the battery while stopped."),TEXT("停车时为电池充电。")},
            {TEXT("Ready"),TEXT("就绪")},
            {TEXT("PART"),TEXT("零件")},{TEXT("WHY IT MATTERS"),TEXT("为什么重要")}};
        if(const auto* Found=More.Find(Original)) return *Found;
        return PearlChinese(Original);
    }
    static const TMap<FString,TPair<FString,FString>> Labels=[]()
    {
        TMap<FString,TPair<FString,FString>> Map;
        TArray<FString> Rows;
        FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectContentDir()/TEXT("Pearl/Data/Interface.indic.tsv")));
        for(const FString& R:Rows)
        {
            TArray<FString> F;
            if(R.ParseIntoArray(F,TEXT("\t"),false)==3) Map.Add(F[0],TPair<FString,FString>(F[1],F[2]));
        }
        return Map;
    }();
    if(const auto* Found=Labels.Find(Original)) return Language==PearlHindi ? Found->Key : Found->Value;
    return Original;
}

static bool Indic(const FString& S)
{
    for(TCHAR Ch:S) if(Ch>=0x900 && Ch<=0x9ff) return true;
    return false;
}

// A composite font keeps Latin badges and units alongside the correct Indic script.
// The Canvas default character-by-character path cannot shape conjuncts or pre-base vowels.
static FShapedGlyphSequenceRef Shape(const FString& S,const FSlateFontInfo& Original)
{
    static const TSharedPtr<const FCompositeFont> Face=[]()
    {
        auto F=MakeShared<FCompositeFont>();
        auto Set=[](FTypeface& Font,const FString& Prefix)
        {
            for(const TCHAR* Weight:{TEXT("Regular"),TEXT("Bold")})
                Font.Fonts.Emplace(FName(Weight),Prefix+TEXT("-")+Weight+TEXT(".ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        };
        Set(F->DefaultTypeface,FPaths::EngineContentDir()/TEXT("Slate/Fonts/Roboto"));
        for(int32 I=0;I<2;++I)
        {
            auto& Sub=F->SubTypefaces.AddDefaulted_GetRef();
            Sub.CharacterRanges.Add(FInt32Range(0x900+I*128,0x980+I*128));
            Set(Sub.Typeface,FPaths::ProjectContentDir()/TEXT("Pearl/Data/Fonts")/(I?TEXT("NotoSansBengali"):TEXT("NotoSansDevanagari")));
        }
        return F;
    }();
    const FSlateFontInfo Font(Face,Original.Size,Original.TypefaceFontName);
    return FSlateApplication::Get().GetRenderer()->GetFontCache()->ShapeUnidirectionalText(S,Font,1.f,
        TextBiDi::ETextDirection::LeftToRight,ETextShapingMethod::FullShaping);
}
float Measure(const FString& S,const FSlateFontInfo& Font)
{
    if(Indic(S)) return Shape(S,Font)->GetMeasuredWidth();
    return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S,Font).X;
}
void Draw(UCanvas* Canvas,FVector2D Pos,const FString& S,const FSlateFontInfo& Font,FLinearColor Color,bool Center,float Max)
{
    if(Indic(S))
    {
        auto Glyphs=Shape(S,Font);
        const float Width=Glyphs->GetMeasuredWidth();
        const float Scale=Max>0 && Width>Max ? Max/Width : 1.f;
        if(Center) Pos.X-=Width*Scale*.5;
        FCanvasShapedTextItem Item(Pos,Glyphs,Color);
        Item.Scale=FVector2D(Scale,Scale);
        Canvas->DrawItem(Item);
        return;
    }
    FCanvasTextItem Item(Pos,FText::FromString(S),Font,Color);
    Item.bCentreX=Center;
    Canvas->DrawItem(Item);
}
}
