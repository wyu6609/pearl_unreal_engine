#include "PearlScene.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

bool FPearlScene::LoadParts(TMap<FString,int32>& Keys)
{
    for (const TCHAR* Name : {TEXT("Parts-Body.tsv"),TEXT("Parts-Drive.tsv"),TEXT("Parts-Systems.tsv")})
    {
        TArray<FString> Lines;
        const FString Path=FPaths::ProjectContentDir()/TEXT("Pearl/Data")/Name;
        if (!FFileHelper::LoadFileToStringArray(Lines,*Path))
        {
            UE_LOG(LogTemp,Error,TEXT("PEARL missing component catalog %s"),Name);
            return false;
        }
        for (const FString& Line : Lines)
        {
            TArray<FString> Fields;
            Line.ParseIntoArray(Fields,TEXT("\t"),false);
            if (Fields.Num()!=6 || Fields.ContainsByPredicate([](const FString& F){return F.IsEmpty();}))
            {
                UE_LOG(LogTemp,Error,TEXT("PEARL invalid component entry in %s"),Name);
                return false;
            }
            const FString Key=Fields[0]+TEXT(":")+Fields[1];
            if (Keys.Contains(Key)) return false;
            Keys.Add(Key,Catalog.Add(FPearlPartText{MoveTemp(Fields[2]),MoveTemp(Fields[3]),
                MoveTemp(Fields[4]),MoveTemp(Fields[5])}));
        }
    }
    UE_LOG(LogTemp,Display,TEXT("PEARL loaded %d bilingual part descriptions"),Catalog.Num());
    return true;
}

namespace
{
    // Two-sided ray/triangle intersection. Thin covers and cut surfaces can be
    // viewed from either side. Keep distances in the original world ray units.
    bool HitTriangle(const FVector& O,const FVector& D,const FVector& A,
                     const FVector& B,const FVector& C,double& Best)
    {
        const FVector AB=B-A, AC=C-A, P=D^AC;
        const double Det=AB|P;
        if (FMath::Abs(Det)<1.e-12) return false;
        const FVector T=O-A;
        const double U=(T|P)/Det;
        if (U<0. || U>1.) return false;
        const FVector Q=T^AB;
        const double V=(D|Q)/Det;
        if (V<0. || U+V>1.) return false;
        const double Distance=(AC|Q)/Det;
        if (Distance<=0. || Distance>=Best) return false;
        Best=Distance;
        return true;
    }
}

FPearlPick FPearlScene::Pick(const FVector& Origin,const FVector& Direction,double MaxDistance) const
{
    FPearlPick Result;
    // The studio, floor and flow tracers are intentionally outside Pieces.
    // No physics bodies, extra draw calls or second copy of the triangle data.
    for (int32 I=0; I<Pieces.Num(); ++I)
    {
        const auto& Piece=Pieces[I];
        if (!Piece.Shown || !Piece.Mesh->IsVisible() || !Piece.Mesh->IsMeshSectionVisible(0)) continue;
        const FTransform& World=Piece.Mesh->GetComponentTransform();
        const FVector O=World.InverseTransformPosition(Origin);
        const FVector D=World.InverseTransformVector(Direction);
        const FVector Delta=D*MaxDistance;
        if (!FMath::LineBoxIntersection(Piece.Bounds,O,O+Delta,Delta)) continue;
        const FProcMeshSection& Mesh=*Piece.Mesh->GetProcMeshSection(0);
        const auto& Vertices=Mesh.ProcVertexBuffer;
        const auto& Indices=Mesh.ProcIndexBuffer;
        for (int32 J=0; J<Piece.Ranges.Num(); ++J)
        {
            const auto& Range=Piece.Ranges[J];
            if (!FMath::LineBoxIntersection(Range.Bounds,O,O+Delta,Delta)) continue;
            for (int32 K=Range.FirstIndex; K<Range.FirstIndex+Range.NumIndices; K+=3)
            {
                if (HitTriangle(O,D,Vertices[Indices[K]].Position,Vertices[Indices[K+1]].Position,
                    Vertices[Indices[K+2]].Position,MaxDistance))
                    Result={I,J,O+D*MaxDistance};
            }
        }
    }
    return Result;
}

FVector FPearlScene::Anchor(const FPearlPick& Hit) const
{
    return Pieces[Hit.Piece].Mesh->GetComponentTransform().TransformPosition(Hit.LocalPoint);
}

const FPearlPartText& FPearlScene::PartText(const FPearlPick& Hit) const
{
    return Catalog[Pieces[Hit.Piece].Ranges[Hit.Range].TextIndex];
}
