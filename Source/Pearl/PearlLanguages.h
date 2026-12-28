#pragma once

#include "CoreMinimal.h"

// Menu order, localized presentation, narration and captions share an index.
// AssetStem is relative to Pearl/Data, without the .wav or .srt extension.
struct FPearlLanguage
{
    const TCHAR* Code;
    const TCHAR* Name;
    const TCHAR* Voice;
    const TCHAR* AssetStem;
};

inline constexpr FPearlLanguage PearlLanguages[]={
    {TEXT("en"),TEXT("English"),TEXT("English audio"),TEXT("Tour")},
    {TEXT("zh"),TEXT("中文 · 粤语"),TEXT("Cantonese   /   简体字幕"),TEXT("Tour.zh")},
    {TEXT("hi-IN"),TEXT("हिन्दी"),TEXT("हिन्दी में वर्णन"),TEXT("Tour.hi")},
    {TEXT("bn-BD"),TEXT("বাংলা"),TEXT("বাংলা ধারাভাষ্য (বাংলাদেশ)"),TEXT("Tour.bn-BD")},
    {TEXT("cmn-Hans"),TEXT("中文 · 普通话"),TEXT("Mandarin   /   简体字幕"),TEXT("Tour.cmn")}
};
inline constexpr int32 PearlLanguageCount=UE_ARRAY_COUNT(PearlLanguages);
inline constexpr int32 PearlEnglish=0, PearlCantonese=1, PearlHindi=2, PearlBangla=3, PearlMandarin=4;

// The two narrations have distinct audio and timed captions, but share written UI and part cards.
inline constexpr bool PearlIsChinese(int32 Language)
{
    return Language==PearlCantonese || Language==PearlMandarin;
}
