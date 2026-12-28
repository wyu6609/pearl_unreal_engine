#include "../PearlScene.h"
#include "Misc/AutomationTest.h"
#include "ProceduralMeshComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPearlPartTest,"Pearl.Motion.PartInspection",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPearlPartTest::RunTest(const FString& Parameters)
{
    // Put two plates in the same draw batch, farthest first. Both cover
    // the same pixel and have opposite winding. A third plate can occlude them.
    FPearlScene Scene;
    auto AddPlate=[](FPearlPiece& P,FProcMeshSection& Mesh,double Z,bool Flip)
    {
        FPearlRange& Range=P.Ranges.AddDefaulted_GetRef();
        Range.FirstIndex=Mesh.ProcIndexBuffer.Num();
        Range.NumIndices=3;
        Range.TextIndex=P.Ranges.Num()-1;
        const int32 First=Mesh.ProcVertexBuffer.Num();
        for(const FVector& Point:{FVector(-2,-2,Z),FVector(2,-2,Z),FVector(0,2,Z)})
        {
            Mesh.ProcVertexBuffer.AddDefaulted_GetRef().Position=Point;
            Range.Bounds+=Point;
            Mesh.SectionLocalBox+=Point;
        }
        Mesh.ProcIndexBuffer.Add(First);
        Mesh.ProcIndexBuffer.Add(First+(Flip?2:1));
        Mesh.ProcIndexBuffer.Add(First+(Flip?1:2));
    };
    for(int32 I=0; I<2; ++I)
    {
        auto& Piece=Scene.Pieces.AddDefaulted_GetRef();
        Piece.Mesh=NewObject<UProceduralMeshComponent>();
        FProcMeshSection Mesh;
        if(I==0) AddPlate(Piece,Mesh,0,false);
        AddPlate(Piece,Mesh,I==0?2.:4.,true);
        Piece.Bounds=Mesh.SectionLocalBox;
        Piece.Mesh->SetProcMeshSection(0,Mesh);
        Piece.Shown=true;
    }
    const FVector Eye(0,0,10), Ray(0,0,-1);
    TestEqual(TEXT("nearest visible batch"),Scene.Pick(Eye,Ray).Piece,1);
    Scene.Pieces[1].Mesh->SetMeshSectionVisible(0,false);
    TestEqual(TEXT("hidden section"),Scene.Pick(Eye,Ray).Piece,0);
    Scene.Pieces[1].Mesh->SetMeshSectionVisible(0,true);
    Scene.Pieces[1].Shown=false;
    const auto Hit=Scene.Pick(Eye,Ray);
    TestEqual(TEXT("hidden batch is ignored"),Hit.Piece,0);
    TestEqual(TEXT("second range wins"),Hit.Range,1);
    TestFalse(TEXT("short ray"),Scene.Pick(Eye,Ray,6.).IsValid());
    TestFalse(TEXT("empty corner of bounds"),Scene.Pick({1.8,1.8,10},Ray).IsValid());
    TestFalse(TEXT("behind camera"),Scene.Pick(Eye,-Ray).IsValid());
    if(!Hit.IsValid()) return false;
    auto* M=Scene.Pieces[0].Mesh;
    const FTransform Move(FRotator(15,35,72),FVector(35,40,15));
    M->SetWorldTransform(Move);
    TestTrue(TEXT("anchor follows moving mesh"),Scene.Anchor(Hit).Equals(Move.TransformPosition({0,0,2}),1.e-5));
    TestEqual(TEXT("pick after rotation"),Scene.Pick(Move.TransformPosition(Eye),Move.TransformVector(Ray)).Range,1);
    M->SetVisibility(false);
    TestFalse(TEXT("hidden mesh"),Scene.Pick(Move.TransformPosition(Eye),Move.TransformVector(Ray)).IsValid());
    return true;
}
#endif
