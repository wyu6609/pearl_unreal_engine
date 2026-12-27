#include "PearlAudio.h"

#include "Audio.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

void FPearlAudio::Start(APlayerController* Owner)
{
    Stop();
    const TCHAR* Args = FCommandLine::Get();
    if (!IsValid(Owner) || !Owner->IsLocalController() ||
        FParse::Param(Args, TEXT("PearlFilm")) || FParse::Param(Args, TEXT("PearlProof")) ||
        FParse::Param(Args, TEXT("RenderOffscreen")) || FParse::Param(Args, TEXT("NoSound")))
    {
        return;
    }

    const FString Path = FPaths::ProjectContentDir() / TEXT("Pearl/Data/Tour.wav");
    TArray<uint8> File;
    FWaveModInfo Info;
    if (!FFileHelper::LoadFileToArray(File, *Path) || File.Num() < 44 ||
        !Info.ReadWaveInfo(File.GetData(), File.Num()) ||
        *Info.pFormatTag != FWaveModInfo::WAVE_INFO_FORMAT_PCM ||
        *Info.pSamplesPerSec != 48000 || *Info.pChannels != 2 ||
        *Info.pBitsPerSample != 16 || *Info.pBlockAlign != 4 ||
        !Info.SampleDataSize || Info.SampleDataSize % 4 != 0 ||
        Info.SampleDataEnd > File.GetData() + File.Num())
    {
        UE_LOG(LogTemp, Warning, TEXT("Tour audio unavailable. Expected a stereo 48 kHz PCM16 WAV at %s"), *Path);
        return;
    }

    USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>();
    Wave->NumChannels = *Info.pChannels;
    Wave->SetSampleRate(*Info.pSamplesPerSec);
    const uint32 Frames = Info.SampleDataSize / *Info.pBlockAlign;
    Wave->SetNumFrames(Frames);
    Wave->Duration = float(Frames) / *Info.pSamplesPerSec;
    Wave->bLooping = false;

    // Feed small, frame-aligned blocks. Queueing the entire file at once
    // makes the procedural FIFO shift megabytes on every mixer callback.
    // Pin the file for just one callback so repeated Stop/Start cycles release
    // the full mix immediately, without waiting for UObject garbage collection.
    const int32 StartByte = int32(Info.SampleDataStart - File.GetData());
    const int32 EndByte = StartByte + int32(Info.SampleDataSize);
    Samples = MakeShared<TArray<uint8>, ESPMode::ThreadSafe>(MoveTemp(File));
    const TWeakPtr<const TArray<uint8>, ESPMode::ThreadSafe> Source = Samples;
    Wave->OnSoundWaveProceduralUnderflow.BindLambda(
        [Source, Offset = StartByte, EndByte](USoundWaveProcedural* Stream, int32) mutable
        {
            const auto Data = Source.Pin();
            const int32 Bytes = FMath::Min(32 * 1024, EndByte - Offset);
            if (Data && Bytes > 0)
            {
                Stream->QueueAudio(Data->GetData() + Offset, Bytes);
                Offset += Bytes;
            }
        });

    if (UAudioComponent* Player = UGameplayStatics::CreateSound2D(Owner, Wave))
    {
        Player->bStopWhenOwnerDestroyed = true;
        Component = Player;
        Player->Play();
        UE_LOG(LogTemp, Display, TEXT("PEARL tour mix started (%.2f seconds)"), Wave->Duration);
    }
    else
    {
        Samples.Reset();
    }
}

void FPearlAudio::Stop()
{
    // The tour timeline ends playback explicitly. A procedural wave would
    // otherwise continue producing silence after its final buffer drains.
    if (UAudioComponent* Player = Component.Get())
    {
        Player->Stop();
    }
    Component.Reset();
    Samples.Reset();
}

void FPearlAudio::Pause(bool bPaused)
{
    if (UAudioComponent* Player = Component.Get())
    {
        Player->SetPaused(bPaused);
    }
}

bool FPearlAudio::IsPlaying() const
{
    const UAudioComponent* Player = Component.Get();
    return Player && Player->GetPlayState() == EAudioComponentPlayState::Playing;
}
