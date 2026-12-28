#pragma once

#include "CoreMinimal.h"

class APlayerController;
class UAudioComponent;

// The controller owns the registered audio component. The component retains
// the procedural wave and auto-destroys itself after playback stops.
class FPearlAudio
{
public:
    // Seek in the shared film timeline. A failed switch leaves playback alone.
    bool Start(APlayerController* Owner, bool Chinese = false, double Seconds = 0.);
    void Stop();
    void Pause(bool bPaused);
    bool IsPlaying() const;

private:
    struct FTrack
    {
        TSharedPtr<const TArray<uint8>, ESPMode::ThreadSafe> File;
        int32 DataOffset = 0;
        bool Load(bool Chinese);
    };

    TWeakObjectPtr<UAudioComponent> Component;
    FTrack Tracks[2];
};
