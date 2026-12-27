#pragma once

#include "CoreMinimal.h"

class APlayerController;
class UAudioComponent;

// The controller owns the registered audio component. The component retains
// the procedural wave and auto-destroys itself after playback stops.
class FPearlAudio
{
public:
    void Start(APlayerController* Owner);
    void Stop();
    void Pause(bool bPaused);
    bool IsPlaying() const;

private:
    TWeakObjectPtr<UAudioComponent> Component;
    TSharedPtr<const TArray<uint8>, ESPMode::ThreadSafe> Samples;
};
