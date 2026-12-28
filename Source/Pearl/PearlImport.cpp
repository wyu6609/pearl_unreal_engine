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
    enum class EFinish { Standard, Paint, Glass, Rubber, Metal, Lens, Privacy, Satin };
    // UV2.y carries the process used to finish this part. Reuse each existing
    // batch and its exact triangle ranges for picking and animated cutaways.
    enum class ESurface : uint8 { Original, Cast, Turned, Rotor, Copper, Molded, Alloy, Fabric, Plated };
    ESurface HardwareSurface(const FString& Id,const FString& Name,const FVector& Color,double Metal)
    {
        if (Id==TEXT("wheels") && Name==TEXT("Black alloy")) return ESurface::Alloy;
        if (Id==TEXT("brakes") && Name.Contains(TEXT("brake disc"))) return ESurface::Rotor;
        if (Id==TEXT("cables") && Metal<.2) return ESurface::Molded;
        if ((Id==TEXT("cabin") || Id==TEXT("rearSeat")) && Name.Contains(TEXT("seat"))
            && Metal<.22 && Color.X<.08) return ESurface::Fabric;
        if (Name.Contains(TEXT("winding")) || Name.Contains(TEXT("copper")) || Name.Contains(TEXT("busbar")))
            return ESurface::Copper;
        if (Id.Contains(TEXT("Lamp")) || Id.StartsWith(TEXT("lamp")))
            return ESurface::Original;
        if (Metal>.24 && (Name.Contains(TEXT("bolt")) || Name.Contains(TEXT("stud")) ||
            Name.Contains(TEXT("nut")) || Name.Contains(TEXT("fastener")) || Name.Contains(TEXT("screw"))))
            return ESurface::Plated;
        if (Metal<.29 || Color.X<.025)
            return ESurface::Original;
        if (Name.Contains(TEXT("piston")) || Name.Contains(TEXT("gear")) || Name.Contains(TEXT("shaft"))
            || Name.Contains(TEXT("bearing")) || Name.Contains(TEXT("journal")) || Name.Contains(TEXT("lobe"))
            || Name.Contains(TEXT("tooth")) || Name.Contains(TEXT("guide pin")) || Name.Contains(TEXT("pinion"))
            || Name.Contains(TEXT("wrist pin")) || Name.Contains(TEXT("carrier pin")) || Name.Contains(TEXT("rotor"))
            || Name.Contains(TEXT("valve stem")) || Name.Contains(TEXT("spline")) || Name.Contains(TEXT("crank pin")))
            return ESurface::Turned;
        if (Name.Contains(TEXT("casting")) || Name.Contains(TEXT("case")) || Name.Contains(TEXT("housing"))
            || Name.Contains(TEXT("caliper")) || Name.Contains(TEXT("block")) || Name.Contains(TEXT("cylinder head"))
            || Name.Contains(TEXT("end bell")) || Name.Contains(TEXT("knuckle")) || Name.Contains(TEXT("motor barrel")))
            return ESurface::Cast;
        return ESurface::Original;
    }

    // Mirrored exterior patches in the source can face the cabin. Fix whole
    // sheets only, never individual triangles. A closed volume has faces in
    // both directions, so it does not pass the 97% area consensus test.
    bool InwardSheet(const FProcMeshSection& Mesh,int32 First)
    {
        double Total=0.,Inside=0.;
        const auto& Faces=Mesh.ProcIndexBuffer;
        const auto& Verts=Mesh.ProcVertexBuffer;
        const FVector Center(0.,0.,80.);
        for (int32 J=First;J<Faces.Num();J+=3)
        {
            const FVector& A=Verts[Faces[J]].Position;
            const FVector& B=Verts[Faces[J+1]].Position;
            const FVector& C=Verts[Faces[J+2]].Position;
            const FVector Area=(C-A)^(B-A);
            const double Weight=Area.Size();
            Total+=Weight;
            if ((Area|(A-Center))<0.) Inside+=Weight;
        }
        return Total>12. && Inside>.97*Total;
    }
    // Adjacent faces rising above the local tangent plane form a recess.
    // Encode only that local cavity term so separating a part never leaves
    // behind a shadow from a different mesh. No extra textures or draw calls.
    void EncodeCavities(FProcMeshSection& Part)
    {
        auto& Verts=Part.ProcVertexBuffer;
        const auto& Faces=Part.ProcIndexBuffer;
        for (int32 J=0; J<Faces.Num(); J+=3)
        {
            for (int32 K=0; K<3; ++K)
            {
                auto& A=Verts[Faces[J+K]];
                auto& B=Verts[Faces[J+(K+1)%3]];
                const FVector Edge=B.Position-A.Position;
                const double D2=Edge.SizeSquared();
                if (D2<1.e-6 || D2>36.) continue;
                const double Weight=67.*(1.-D2/36.)*FMath::InvSqrt(D2);
                const int32 DA=FMath::Max(0,FMath::RoundToInt((A.Normal|Edge)*Weight));
                const int32 DB=FMath::Max(0,FMath::RoundToInt(-(B.Normal|Edge)*Weight));
                A.Color.A=uint8(FMath::Min<int32>(A.Color.A,255-DA));
                B.Color.A=uint8(FMath::Min<int32>(B.Color.A,255-DB));
            }
        }
        // Keep the surface class at the integer part, with a fractional
        // cavity mask. Restore full vertex alpha for fallback materials.
        for(auto& V:Verts)
        {
            V.UV2.Y+=(255-V.Color.A)/255.;
            V.Color.A=255;
        }
    }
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
    auto* Base = Asset(TEXT("/Game/ConceptCar/Car/Assets/M_PearlMachined.M_PearlMachined"));
    if (!Base) Base=Asset(TEXT("/Game/Pearl/M_Hardware.M_Hardware"));
    auto* Lacquer = Asset(TEXT("/Game/ConceptCar/Car/Assets/M_PearlPhoto.M_PearlPhoto"));
    auto* Rubber = Asset(TEXT("/Game/ConceptCar/Car/Assets/M_StudioTire.M_StudioTire"));
    auto* Glass = Asset(TEXT("/Game/ConceptCar/Car/Assets/M_StudioWindow.M_StudioWindow"));
    auto* Lens = Asset(TEXT("/Game/Pearl/M_Lens.M_Lens"));
    auto* Metal = Asset(TEXT("/Game/ConceptCar/Car/Assets/M_Metal.M_Metal"));
    auto* Satin = Asset(TEXT("/Game/ConceptCar/Car/Assets/M_StudioSatin.M_StudioSatin"));
    if (!Satin || !Base || !Lens || !Lacquer || !Rubber || !Glass || !Metal) return false;
    auto* Paint = UMaterialInstanceDynamic::Create(Lacquer, Owner);
    Paint->SetVectorParameterValue(TEXT("PaintColor"), FLinearColor(.831f,.831f,.823f,1));
    Paint->SetScalarParameterValue(TEXT("BaseRough"), .26f);
    Paint->SetScalarParameterValue(TEXT("CoatWeight"), 1.f);
    Paint->SetScalarParameterValue(TEXT("CoatPolish"), .05f);
    Paint->SetScalarParameterValue(TEXT("FlakeIntensity"), .12f);
    Paint->SetScalarParameterValue(TEXT("FlakeTiling"), 9.f);
    auto Tint = [&](float Density)
    {
        auto* Window = UMaterialInstanceDynamic::Create(Glass, Owner);
        Window->SetScalarParameterValue(TEXT("Tint"), Density);
        if(Density<.4f) Window->SetVectorParameterValue(TEXT("Transmission"),FLinearColor(.66f,.74f,.76f,1));
        return Window;
    };
    UMaterialInterface* Finishes[] = { Base, Paint, Tint(.21f), Rubber, Metal, Lens, Tint(.52f), Satin };

    TMap<FString,int32> Keys, PartKeys;
    CompleteCatalog=LoadParts(PartKeys);
    TArray<FBatch> Batches;
    // Merge only ranges that have identical displacement, visibility and shading.
    // Independently driven pieces keep their exact bind-pose centre and pivot.
    TArray<int32> Local;
    Local.Init(INDEX_NONE,NV);
    int32 Next = 0, CorrectedSheets=0;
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
                TEXT("Description unavailable for this part."),TEXT("此零件暂无说明。"),FString(),FString()}));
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
        else if (Name.Contains(TEXT("Wheel arch molding")) || Name.Contains(TEXT("Lower bumper cover"))
            || Name.Contains(TEXT("Lower bumper garnish")) || Name.Contains(TEXT("Rocker molding")))
            Finish = EFinish::Satin;
        else if (Name == TEXT("Lug nuts"))
            Finish = EFinish::Metal;

        FString Key = FString::Printf(TEXT("%s:%d:%d:%.5f:%.5f:%.5f"),*Id,int32(Finish),int32(Cover),Offset.X,Offset.Y,Offset.Z);
        // Keep the per-corner spring and damper travel groups independent of
        // authored explosion distances. The paired rear seats share a name.
        if (Id==TEXT("strut") || Id==TEXT("rearShock") || Id==TEXT("rearSpring")
            || (Id==TEXT("rearLinks") && Name.StartsWith(TEXT("Shock ")))) Key+=TEXT(":")+Name;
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
        FLinearColor Pigment(C.X,C.Y,C.Z,1.f);
        FVector2D Surface(R->GetNumberField(TEXT("metal")),R->GetNumberField(TEXT("rough")));
        const auto Treatment=Finish==EFinish::Standard ? HardwareSurface(Id,Name,C,Surface.X) : ESurface::Original;
        switch(Treatment)
        {
            case ESurface::Cast: Surface=FVector2D(.75,.46); break;
            case ESurface::Turned: Surface=FVector2D(.82,.245); break;
            case ESurface::Plated: Surface=FVector2D(.78,.31); break;
            case ESurface::Rotor: Surface=FVector2D(.83,.34); break;
            case ESurface::Copper: Surface=FVector2D(.86,.28); break;
            case ESurface::Molded: Surface=FVector2D(.01,.51); break;
            case ESurface::Alloy: Surface=FVector2D(.36,.185); Pigment=FLinearColor(.028f,.031f,.038f); break;
            case ESurface::Fabric: Surface=FVector2D(.01,.72); break;
            default: break;
        }
        const FColor Color=Pigment.ToFColor(false);
        const int32 FirstVertex=Verts.Num();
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
                V.UV2 = FVector2D(Glow,static_cast<uint8>(Treatment));
                // The length lost by interpolating unit normals measures the bend
                // across a fillet. Flat lands stay unpolished even on thin ribs.
                // Use negative UV2.x for the third component, reserving positive
                // values for lamps. Bind space remains fixed through animation.
                if (Glow==0. && (Treatment==ESurface::Turned || Treatment==ESurface::Cast ||
                    Treatment==ESurface::Plated || Treatment==ESurface::Rotor))
                {
                    V.UV0=FVector2D(V.Normal.X,V.Normal.Y);
                    V.UV2.X=-2.-V.Normal.Z;
                }
                // Bind-space coordinates prevent grain swimming as parts move.
                V.UV3 = Treatment==ESurface::Rotor
                    ? FVector2D(FMath::Abs(V.Position.X)-134.5,V.Position.Z-36.4)
                    : FVector2D(V.Position.X+.31*V.Position.Z,V.Position.Y-.63*V.Position.Z);
                V.Color = Color;
                Section.SectionLocalBox += V.Position;
                Range.Bounds += V.Position;
            }
            // Three's right-handed winding becomes Unreal's clockwise winding.
            Section.ProcIndexBuffer.Add(Local[I]);
        }
        if (Treatment==ESurface::Turned && Range.Bounds.IsValid)
        {
            const TArray<TSharedPtr<FJsonValue>>* AxisValues=nullptr;
            if (R->TryGetArrayField(TEXT("turningAxis"),AxisValues) && AxisValues->Num()==3)
            {
                const FVector W=ToUE(Triple(*AxisValues)).GetSafeNormal();
                for (int32 J=FirstVertex;J<Verts.Num();++J)
                {
                    auto& V=Verts[J];
                    const FVector P=V.Position-Range.Bounds.GetCenter();
                    const double Along=P|W;
                    const FVector Out=P-W*Along;
                    // Face cuts are concentric, barrel cuts advance axially.
                    // The second coordinate breaks up the feed with fine grain.
                    V.UV3=FVector2D(Out.X+.73*Out.Y-.47*Out.Z+.38*Along,Out.Size()+Along);
                }
            }
        }
        if ((Finish==EFinish::Paint || Finish==EFinish::Glass || Finish==EFinish::Privacy)
            && InwardSheet(Section,Range.FirstIndex))
        {
            ++CorrectedSheets;
            for (int32 J=Range.FirstIndex;J<Section.ProcIndexBuffer.Num();J+=3)
                Section.ProcIndexBuffer.Swap(J+1,J+2);
            for (int32 J=FirstVertex;J<Verts.Num();++J)
                Verts[J].Normal*=-1.;
        }
        for (int32 J=Start; J<Next; ++J) Local[Faces[J]]=INDEX_NONE;
    }
    if (Next != NI || Pieces.IsEmpty()) return false;
    for (int32 I=0; I<Pieces.Num(); ++I)
    {
        auto& P=Pieces[I];
        auto& Batch=Batches[I];
        if (Batch.Finish==EFinish::Standard) EncodeCavities(Batch.Part);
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
    UE_LOG(LogTemp,Display,TEXT("PEARL corrected %d inward exterior sheets"),CorrectedSheets);
    return Studio();
}
