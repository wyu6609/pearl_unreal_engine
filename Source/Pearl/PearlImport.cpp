#include "PearlScene.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"

namespace
{
    struct FRawVertex { float X,Y,Z, Nx,Ny,Nz; };
    static_assert(sizeof(FRawVertex) == 24);
    FVector Triple(const TArray<TSharedPtr<FJsonValue>>& A)
    {
        return FVector(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber());
    }
    FVector ToUE(const FVector& P) { return FVector(-P.X, -P.Z, P.Y) * 100.; }
    enum class EFinish { Standard, Paint, Glass, Rubber, Metal, Lens, Privacy };
    struct FBatch
    {
        FProcMeshSection Part;
        EFinish Finish = EFinish::Standard;
    };
}

bool FPearlScene::Load(UWorld* World)
{
    const FString Path = FPaths::ProjectContentDir() / TEXT("Pearl/Data/Car");
    FString Text;
    TSharedPtr<FJsonObject> Doc;
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToString(Text, *(Path+TEXT(".json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Doc) ||
        !FFileHelper::LoadFileToArray(Bytes, *(Path+TEXT(".bin")))) return false;
    const int32 NV = Doc->GetIntegerField(TEXT("vertices")), NI = Doc->GetIntegerField(TEXT("indices"));
    if (NV < 1 || NI < 1 || Bytes.Num() != int64(NV)*24 + int64(NI)*4) return false;
    const FRawVertex* Src = reinterpret_cast<const FRawVertex*>(Bytes.GetData());
    const uint32* Faces = reinterpret_cast<const uint32*>(Src+NV);
    Owner = World->SpawnActor<AActor>();
    USceneComponent* Root = NewObject<USceneComponent>(Owner);
    Owner->SetRootComponent(Root);
    Root->RegisterComponent();

    auto Asset = [](const TCHAR* Name) { return LoadObject<UMaterialInterface>(nullptr, Name); };
    auto* Base = Asset(TEXT("/Game/Pearl/M_Hardware.M_Hardware"));
    auto* Lacquer = Asset(TEXT("/Game/ConceptCar/Car/Assets/M_PearlCoat.M_PearlCoat"));
    auto* Rubber = Asset(TEXT("/Game/ConceptCar/Car/Assets/M_TireRubber.M_TireRubber"));
    auto* Glass = Asset(TEXT("/Game/ConceptCar/Car/Assets/M_PearlGlass.M_PearlGlass"));
    auto* Lens = Asset(TEXT("/Game/Pearl/M_Lens.M_Lens"));
    auto* Metal = Asset(TEXT("/Game/ConceptCar/Car/Assets/M_Metal.M_Metal"));
    if (!Base || !Lens || !Lacquer || !Rubber || !Glass || !Metal) return false;
    auto* Paint = UMaterialInstanceDynamic::Create(Lacquer, Owner);
    Paint->SetVectorParameterValue(TEXT("PaintColor"), FLinearColor(.831f,.831f,.823f,1));
    Paint->SetScalarParameterValue(TEXT("BaseRough"), .26f);
    Paint->SetScalarParameterValue(TEXT("ClearCoatRoughness"), .105f);
    Paint->SetScalarParameterValue(TEXT("FlakeIntensity"), .19f);
    Paint->SetScalarParameterValue(TEXT("FlakeTiling"), 9.f);
    auto Tint = [&](float Density)
    {
        auto* Window = UMaterialInstanceDynamic::Create(Glass, Owner);
        Window->SetScalarParameterValue(TEXT("Tint"), Density);
        return Window;
    };
    UMaterialInterface* Finishes[] = { Base, Paint, Tint(.48f), Rubber, Metal, Lens, Tint(.78f) };

    TMap<FString,int32> Keys, PartKeys;
    CompleteCatalog=LoadParts(PartKeys);
    TArray<FBatch> Batches;
    // Merge only ranges that have identical displacement, visibility and shading.
    // Independently driven pieces keep their exact bind-pose centre and pivot.
    TArray<int32> Local;
    Local.Init(INDEX_NONE,NV);
    int32 Next = 0;
    for (const auto& Value : Doc->GetArrayField(TEXT("sections")))
    {
        const auto& R = Value->AsObject();
        FString Id = R->GetStringField(TEXT("id"));
        const FString Name = R->GetStringField(TEXT("name"));
        // Look up the authored pair before the viewer reassigns some sections
        // (e.g. the steering wheel was originally part of the body shell).
        const FString PartKey=Id + TEXT(":") + Name;
        const int32* TextIndex = PartKeys.Find(PartKey);
        if (!TextIndex)
        {
            // An incomplete export should not prevent the car from opening.
            // Never substitute another part's explanation from the same batch.
            if(CompleteCatalog) UE_LOG(LogTemp,Warning,TEXT("PEARL missing part entry %s"),*PartKey);
            CompleteCatalog=false;
            TextIndex=&PartKeys.Add(PartKey,Catalog.Add(FPearlPartText{Name,Name,
                TEXT("Description unavailable for this part."),TEXT("此零件暂无说明。")}));
        }
        if (Id == TEXT("shell"))
        {
            static const TSet<FString> Interior = {
                TEXT("Dashboard and console"),TEXT("Front seat"),TEXT("Front pillar restraint"),TEXT("Analog dials"),
                TEXT("Multi-information display"),TEXT("Hybrid system ready"),TEXT("Parking brake"),
                TEXT("Speedometer needle"),TEXT("Fuel needle"),TEXT("Coolant needle"),TEXT("Hybrid power needle"),
                TEXT("Infotainment"),TEXT("Navigation key"),TEXT("Interior trim"),TEXT("A-pillar trim"),
                TEXT("Rear quarter trim"),TEXT("Cargo area trim"),TEXT("Cargo side trim")};
            if (Name==TEXT("Steering wheel")) Id=TEXT("steering");
            else if (Name==TEXT("Rear seat") || Name==TEXT("Center console rear")) Id=TEXT("rearSeat");
            else if (Interior.Contains(Name)) Id=TEXT("cabin");
        }
        else if (Id==TEXT("cabin")) Id=(Name.StartsWith(TEXT("Rear dome ")) || Name.StartsWith(TEXT("Dome ")))
            ? TEXT("roofLamp") : TEXT("rearTrim");
        else if (Id==TEXT("cooling") && Name.StartsWith(TEXT("Cabin heater "))) Id=TEXT("heater");
        else if (Id==TEXT("manifold") &&
            (Name==TEXT("Port injector") || Name==TEXT("Injector seal") || Name==TEXT("Injector plug") ||
             Name==TEXT("Fuel rail") || Name==TEXT("Rail union"))) Id=TEXT("fuel");
        else if (Id==TEXT("bay") && Name.StartsWith(TEXT("Washer filler "))) Id=TEXT("washers");
        else if (Id==TEXT("liftgate") && (Name.StartsWith(TEXT("Wiper ")) || Name==TEXT("Rear wiper arm and blade")))
            Id=TEXT("washers");
        if (Id==TEXT("washers") && (Name.StartsWith(TEXT("Front wiper ")) ||
            Name.StartsWith(TEXT("Driver wiper ")) || Name.StartsWith(TEXT("Passenger wiper "))))
            Id=TEXT("frontWipers");
        // Keep the pedal and booster separate from the four long pipe runs.
        if (Id == TEXT("brakeControl") && (Name.Contains(TEXT("brake tube")) ||
            Name.Contains(TEXT("flex hose")) || Name.Contains(TEXT("speed lead")) ||
            Name.Contains(TEXT("tube clip")) || Name.Contains(TEXT("sensor lead")) ||
            Name.Contains(TEXT("Connector sleeve")) || Name.Contains(TEXT("clip retainer")) ||
            Name.Contains(TEXT("Hose ferrule")) || Name.Contains(TEXT("hose stay")) ||
            Name.Contains(TEXT("hose union")) || Name.Contains(TEXT("banjo")) ||
            Name.Contains(TEXT("speed pickup")) || Name.Contains(TEXT("actuator lead")) ||
            Name.Contains(TEXT("actuator connector")) || Name==TEXT("Sensor connector") ||
            Name==TEXT("Line collar") || Name==TEXT("Flare nut")))
            Id=TEXT("brakeLines");
        const int32 Start = R->GetIntegerField(TEXT("start")), N = R->GetIntegerField(TEXT("count"));
        if (Start != Next || N < 3 || N%3 != 0 || N > NI-Next) return false;
        Next += N;
        const FVector Offset = ToUE(Triple(R->GetArrayField(TEXT("offset"))));
        const bool Dynamic = PearlMotion::IsMoving(Id,Name), Cover = PearlMotion::IsCutaway(Id,Name);
        FString Label;
        R->TryGetStringField(TEXT("finish"),Label);
        EFinish Finish = EFinish::Standard;
        if (Label == TEXT("pearl-paint")) Finish = EFinish::Paint;
        else if (Label == TEXT("pearl-lens-cover")) Finish = EFinish::Lens;
        else if (Label == TEXT("windshield") || Label == TEXT("side-glass")) Finish = EFinish::Glass;
        else if (Label.Contains(TEXT("glass")) || Label == TEXT("smoked-moonroof")) Finish = EFinish::Privacy;
        else if (Id == TEXT("wheels") && Name.Contains(TEXT("tread"))) Finish = EFinish::Rubber;
        else if (Name == TEXT("Lug nuts") || Name == TEXT("Main journal") || Name == TEXT("Wrist pin"))
            Finish = EFinish::Metal;

        FString Key = FString::Printf(TEXT("%s:%d:%d:%.5f:%.5f:%.5f"),*Id,int32(Finish),int32(Cover),Offset.X,Offset.Y,Offset.Z);
        if (Dynamic) Key += FString::FromInt(Start);
        int32* Found = Keys.Find(Key);
        const int32 Index = Found ? *Found : Batches.Num();
        if (!Found)
        {
            Keys.Add(Key,Index);
            FPearlPiece& P = Pieces.AddDefaulted_GetRef();
            P.Id = Id; P.Name = Name; P.Offset = Offset; P.Moving = Dynamic; P.Cover = Cover;
            Batches.AddDefaulted_GetRef().Finish = Finish;
            MovingCount += Dynamic;
        }
        auto& Section = Batches[Index].Part;
        auto& Range = Pieces[Index].Ranges.AddDefaulted_GetRef();
        Range.FirstIndex = Section.ProcIndexBuffer.Num();
        Range.NumIndices = N;
        Range.TextIndex = *TextIndex;
        auto& Verts = Section.ProcVertexBuffer;
        const FVector C = Triple(R->GetArrayField(TEXT("color")));
        const FColor Color = FLinearColor(C.X,C.Y,C.Z,1.f).ToFColor(false);
        const FVector2D Surface(R->GetNumberField(TEXT("metal")),R->GetNumberField(TEXT("rough")));
        double Glow = R->HasField(TEXT("emission")) ? .7 : 0.;
        if (Label.StartsWith(TEXT("pearl-drl"))) Glow = 4.2;
        if (Label == TEXT("pearl-projector")) Glow = 5.;
        for (int32 J=Start; J<Next; ++J)
        {
            const uint32 I = Faces[J];
            if (I >= uint32(NV)) return false;
            if (Local[I] == INDEX_NONE)
            {
                Local[I] = Verts.Num();
                FProcMeshVertex& V = Verts.AddDefaulted_GetRef();
                const auto& S = Src[I];
                V.Position = ToUE(FVector(S.X,S.Y,S.Z));
                V.Normal = FVector(-S.Nx,-S.Nz,S.Ny).GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
                const FVector Axis = FMath::Abs(V.Normal.Z) > .75 ? FVector::RightVector : FVector::UpVector;
                const FVector U = FVector::CrossProduct(Axis,V.Normal).GetSafeNormal();
                V.Tangent = FProcMeshTangent(U,false);
                V.UV0 = FVector2D(FVector::DotProduct(U,V.Position),FVector::DotProduct(Axis,V.Position)) / 100.;
                V.UV1 = Surface;
                V.UV2 = FVector2D(Glow,0);
                V.Color = Color;
                Section.SectionLocalBox += V.Position;
                Range.Bounds += V.Position;
            }
            // Three's right-handed winding becomes Unreal's clockwise winding.
            Section.ProcIndexBuffer.Add(Local[I]);
        }
        for (int32 J=Start; J<Next; ++J) Local[Faces[J]]=INDEX_NONE;
    }
    if (Next != NI || Pieces.IsEmpty()) return false;
    for (int32 I=0; I<Pieces.Num(); ++I)
    {
        auto& P=Pieces[I];
        auto& Batch=Batches[I];
        P.Bounds = Batch.Part.SectionLocalBox;
        const FVector C=P.Bounds.GetCenter();
        P.SourceCenter = FVector(-C.X,C.Z,-C.Y)*.01;
        auto* M=NewObject<UProceduralMeshComponent>(Owner);
        P.Mesh=M;
        M->SetupAttachment(Root);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetCanEverAffectNavigation(false);
        M->SetMaterial(0, Finishes[int32(Batch.Finish)]);
        if (Batch.Finish == EFinish::Glass || Batch.Finish == EFinish::Lens || Batch.Finish == EFinish::Privacy)
            M->SetCastShadow(false);
        M->SetProcMeshSection(0,Batch.Part);
        Batch.Part.Reset();
        M->RegisterComponent();
    }
    UE_LOG(LogTemp,Display,TEXT("PEARL loaded %d triangles, %d rigid batches, %d moving"),NI/3,Pieces.Num(),MovingCount);
    return Studio();
}
