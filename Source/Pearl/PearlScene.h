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

struct FPearlPartText
{
    FString Title, TitleZh;
    FString Description, DescriptionZh;
    FString Impact, ImpactZh;
    FString TitleHi, TitleBn, DescriptionHi, DescriptionBn, ImpactHi, ImpactBn;
};

// One original source section inside a merged rendering batch.
struct FPearlRange
{
    int32 FirstIndex, NumIndices, TextIndex;
    FBox Bounds = FBox(ForceInit);
};

struct FPearlPick
{
    int32 Piece = INDEX_NONE, Range = INDEX_NONE;
    FVector LocalPoint = FVector::ZeroVector;
    bool IsValid() const { return Piece != INDEX_NONE; }
};

struct FPearlPiece
{
    UProceduralMeshComponent* Mesh = nullptr;
    FString Id, Name;
    TArray<FPearlRange> Ranges;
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
    class UPointLightComponent* CabinFill = nullptr;
    TArray<FPearlPiece> Pieces;
    TArray<FPearlPartText> Catalog;
    bool CompleteCatalog = true;
    bool LoadParts(TMap<FString,int32>& Keys);
    FPearlPick Pick(const FVector& Origin, const FVector& Direction, double MaxDistance=100000.) const;
    FVector Anchor(const FPearlPick& Hit) const;
    const FPearlPartText& PartText(const FPearlPick& Hit) const;
    TArray<UStaticMeshComponent*> Tracers;
    bool Load(UWorld* World);
    bool Studio();
    class UMaterialInstanceDynamic* CoveMaterial = nullptr;
    void Backdrop(double Spread, bool ShowGrid=true);
    void Select(int32 Index, bool Cutaway, bool TraceCrank=false);
    bool CrankTrace=false;
    double TraceProgress=0.;
    void Pose(double Spread, double Crank, double Road, double Clock, PearlMotion::EDrive Mode, double Accelerator, const FPearlLesson* Lesson=nullptr);
    void Frame(double Yaw, double Pitch, double Zoom, double Aspect, bool WithMenu, bool Lesson=false, FVector2D Pan=FVector2D::ZeroVector);
    bool Exposed=false;
    int32 View = 0;
    FVector Shift = FVector::ZeroVector;
    FBox Bounds = FBox(ForceInit);
    TArray<FBox> VisualBounds;
    int32 MovingCount = 0;
    double LastSpread = -1;
    PearlMotion::EDrive LastMode = PearlMotion::EDrive::Hybrid;
};
