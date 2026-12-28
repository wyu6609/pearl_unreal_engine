#pragma once

#include "CoreMinimal.h"
#include "PearlMotion.h"

class ACameraActor;
class UProceduralMeshComponent;
class UStaticMeshComponent;
struct FPearlLesson;

// A view is a set of original Pearl Garage section IDs and a starting orbit.
struct FPearlView
{
    FString Label;
    FString Caption;
    FString Sections;
    double Yaw, Elevation;
    bool HasCutaway;
};
const TArray<FPearlView>& PearlViews();

// Keep the documentary's original view indices stable.
inline constexpr int32 AcceleratorView = 20;
inline constexpr int32 PedalBoxView = 21;
inline constexpr int32 FuelView = 22;
inline constexpr int32 WiperView = 23;

struct FPearlPiece
{
    UProceduralMeshComponent* Mesh = nullptr;
    FString Id, Name;
    FVector Offset, SourceCenter;
    FBox Bounds;
    bool Moving = false, Cover = false, Shown = false;
};

// All generated components are registered with Owner, which the world owns.
struct FPearlScene
{
    AActor* Owner = nullptr;
    ACameraActor* Camera = nullptr;
    UProceduralMeshComponent* Floor = nullptr;
    TArray<FPearlPiece> Pieces;
    TArray<UStaticMeshComponent*> Tracers;
    bool Load(UWorld* World);
    bool Studio();
    void Select(int32 Index, bool Cutaway);
    void Pose(double Spread, double Crank, double Road, double Clock, PearlMotion::EDrive Mode, double Accelerator, const FPearlLesson* Lesson=nullptr);
    void Frame(double Yaw, double Pitch, double Zoom, double Aspect, bool WithMenu, bool Lesson=false);
    bool Exposed=false;
    int32 View = 0;
    FVector Shift = FVector::ZeroVector;
    FBox Bounds = FBox(ForceInit);
    TArray<FBox> VisualBounds;
    int32 MovingCount = 0;
    double LastSpread = -1;
    PearlMotion::EDrive LastMode = PearlMotion::EDrive::Hybrid;
};
