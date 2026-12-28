#include "PearlScene.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextureCube.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

bool FPearlScene::Studio()
{
    Camera=Owner->GetWorld()->SpawnActor<ACameraActor>();
    UCameraComponent* Lens=Camera->GetCameraComponent();
    Lens->SetConstraintAspectRatio(false);
    Lens->SetFieldOfView(36.f);
    auto& PP=Lens->PostProcessSettings;
    PP.bOverride_AutoExposureMethod=true;
    PP.AutoExposureMethod=AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    PP.AutoExposureApplyPhysicalCameraExposure=false;
    PP.bOverride_AutoExposureBias=true;
    PP.AutoExposureBias=0.f;
    PP.bOverride_BloomIntensity=true;
    PP.BloomIntensity=.24f;
    PP.bOverride_VignetteIntensity=true;
    PP.VignetteIntensity=.38f;
    PP.bOverride_LensFlareIntensity=true;
    PP.LensFlareIntensity=0.f;

    auto* Sky=NewObject<USkyLightComponent>(Owner);
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SourceType=SLS_SpecifiedCubemap;
    auto* Environment=LoadObject<UTextureCube>(nullptr,TEXT("/Game/Pearl/Studio.Studio"));
    if(!Environment) return false;
    Sky->SetCubemap(Environment);
    Sky->SetLowerHemisphereColor(FLinearColor(.18f,.19f,.22f));
    Sky->SetIntensity(1.05f);
    Sky->RegisterComponent();

    auto Softbox = [this](FVector Location, FVector Target, double Width, double Height, double Candelas,
        FLinearColor Color, bool Shadow)
    {
        auto* L=NewObject<URectLightComponent>(Owner);
        L->SetMobility(EComponentMobility::Movable);
        L->SetWorldLocationAndRotation(Location,(Target-Location).Rotation());
        L->SetIntensityUnits(ELightUnits::Candelas);
        L->SetIntensity(Candelas);
        L->SetLightColor(Color,false);
        L->SetAttenuationRadius(1750.f);
        L->SetSourceWidth(Width);
        L->SetSourceHeight(Height);
        L->SetCastShadows(Shadow);
        L->RegisterComponent();
    };
    Softbox({315,-350,635},{0,0,95},520,205,103,{1,.953f,.89f},true);
    Softbox({-385,285,465},{0,0,120},425,108,124,{.64f,.82f,1},true);
    Softbox({-210,-500,200},{0,0,85},350,48,24,{.71f,.82f,1},false);
    Softbox({175,-190,-280},{0,0,100},280,95,17,{.72f,.82f,1},false);
    Softbox({455,230,260},{100,0,110},225,80,37,{1,.93f,.85f},false);

    // A seamless cove. Keep the floor in the scene for underbody inspection.
    FProcMeshSection Cove;
    constexpr int32 Segments=96;
    const FVector2D Profile[]={{.01,0},{440,0},{880,0},{965,13},{1040,54},{1090,119},
        {1110,195},{1110,500},{1110,1400},{.01,1600}};
    for (int32 J=0; J<int32(UE_ARRAY_COUNT(Profile)); ++J)
    {
        const FVector2D Tangent=(Profile[FMath::Min(9,J+1)]-Profile[FMath::Max(0,J-1)]).GetSafeNormal();
        for (int32 I=0;I<Segments; ++I)
        {
            const double A=2.*UE_DOUBLE_PI*I/Segments;
            const FVector Radial(FMath::Cos(A),FMath::Sin(A),0);
            auto& V=Cove.ProcVertexBuffer.AddDefaulted_GetRef();
            V.Position=Radial*Profile[J].X+FVector::UpVector*Profile[J].Y;
            V.Normal=FVector::UpVector*Tangent.X-Radial*Tangent.Y;
            V.Tangent=FProcMeshTangent(FVector::CrossProduct(Radial,FVector::UpVector),false);
            V.Color=FColor(2,3,5);
            V.UV1=FVector2D(.03, J<3?.76:.92);
            V.UV2=FVector2D(J==6?1.2:J>=8?.36:J<2?.20:.76,0);
            Cove.SectionLocalBox+=V.Position;
            if (J==0) continue;
            const uint32 K=(J-1)*Segments+I, B=(J-1)*Segments+(I+1)%Segments;
            Cove.ProcIndexBuffer.Append({K,B,K+Segments,B,B+Segments,K+Segments});
        }
    }
    Floor=NewObject<UProceduralMeshComponent>(Owner);
    auto* Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pearl/M_Hardware.M_Hardware"));
    if(!Ground) return false;
    Floor->SetMaterial(0,Ground);
    Floor->SetCastShadow(false);
    Floor->SetVisibleInRayTracing(false);
    Floor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Floor->SetProcMeshSection(0,Cove);
    Floor->RegisterComponent();

    UStaticMesh* Dot=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Light=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pearl/M_Light.M_Light"));
    if (Dot && Light)
    {
        auto* Pulse=UMaterialInstanceDynamic::Create(Light,Owner);
        Pulse->SetVectorParameterValue(TEXT("Light"),FLinearColor(.07f,3.4f,4.8f,1));
        for (int32 I=0;I<22;++I)
        {
            auto* M=NewObject<UStaticMeshComponent>(Owner);
            M->SetStaticMesh(Dot);
            M->SetMaterial(0,Pulse);
            M->SetCastShadow(false);
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetVisibility(false);
            M->RegisterComponent();
            Tracers.Add(M);
        }
    }
    return Tracers.Num()==22;
}
