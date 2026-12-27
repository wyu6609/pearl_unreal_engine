#include "PearlScene.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

const TArray<FPearlView>& PearlViews()
{
    static const TArray<FPearlView> Views {
        {TEXT("Full vehicle"),TEXT("Blizzard Pearl   /   Original Pearl preset"),TEXT("*"),-48,16,0,false},
        {TEXT("Body & doors"),TEXT("Outer panels, liftgate and glazing"),TEXT("shell frontLeft frontRight rearLeft rearRight liftgate roofSkin roofRailLeft roofRailRight moonroof leftTrim rightTrim frontBumper rearBumper lampLeft lampRight rearLampLeft rearLampRight"),-58,21,.54,false},
        {TEXT("Chassis"),TEXT("Structural members and suspension"),TEXT("chassis suspension strut brakes hitch sparePan"),-46,29,.35,false},
        {TEXT("Wheels & brakes"),TEXT("18-inch alloy, tire, rotor and caliper"),TEXT("wheels brakes strut"),-62,22,.52,false},
        {TEXT("Engine"),TEXT("A25A-FXS   /   2.5 L inline four"),TEXT("engine"),18,12,0,true},
        {TEXT("Hybrid system"),TEXT("Traction battery, power control and e-AWD"),TEXT("engine transaxle powerSplit MG1 MG2 inverter battery cables rear"),-63,32,0,true},
        {TEXT("Transaxle"),TEXT("Front eCVT   /   MG1 and MG2"),TEXT("transaxle powerSplit MG1 MG2"),65,25,.24,true},
        {TEXT("Power split"),TEXT("Sun, planet carrier and output ring"),TEXT("powerSplit"),-76,12,.12,true},
        {TEXT("Battery"),TEXT("Lithium-ion   /   70 cells under the rear seat"),TEXT("battery"),-24,36,.24,true},
        {TEXT("Inverter"),TEXT("Power control unit   /   DC and AC conversion"),TEXT("inverter"),-46,37,.32,true},
        {TEXT("Rear drive"),TEXT("Independent rear electric motor and reduction gears"),TEXT("rear"),-61,22,.25,true},
        {TEXT("Underbody"),TEXT("Fuel tank, exhaust, heat shields and suspension"),TEXT("underCover floor exhaust suspension strut chassis rear"),-52,-32,.46,false},
        {TEXT("Electrical"),TEXT("Body loom, engine harness and distribution"),TEXT("wiring roofWiring distribution engineWiring engineHardware forwardCamera backupCamera leftRadar rightRadar frontRadar"),-56,26,.4,false},
        {TEXT("Headlamp"),TEXT("Driver-side LED projector and guide optics"),TEXT("lampLeft"),-34,23,.68,false},
    };
    return Views;
}

void FPearlScene::Select(int32 Index, bool Cutaway)
{
    View=Index;
    const auto& V=PearlViews()[Index];
    TArray<FString> List;
    V.Sections.ParseIntoArrayWS(List);
    // On the full car, remove the skin and seats so C reveals the whole
    // drivetrain in situ. Wheels and suspension preserve its orientation.
    const bool RollingChassis=Index==0 && Cutaway;
    if(RollingChassis)
    {
        List.Reset();
        PearlViews()[5].Sections.ParseIntoArrayWS(List);
        List.Append({TEXT("wheels"),TEXT("suspension"),TEXT("strut"),TEXT("brakes"),TEXT("exhaust")});
    }
    int32 Count=0;
    for (auto& P : Pieces)
    {
        const bool InGroup = Index==0 && !RollingChassis ? (P.Id!=TEXT("wiring") && P.Id!=TEXT("roofWiring")) : List.Contains(P.Id);
        P.Shown=InGroup && !(Cutaway && P.Cover);
        if (P.Shown) ++Count;
        P.Mesh->SetVisibility(P.Shown);
    }
    LastSpread=-1;
    UE_LOG(LogTemp,Display,TEXT("PEARL view %d %s, %d batches, cutaway %d"),View,*V.Label,Count,int(Cutaway));
}

namespace
{
    // Path follows the DC pair and the separate rear three-phase harness in
    // hybridLayout.js. Arc length keeps the pulses at constant visual speed.
    FVector SampleCable(const TArray<FVector>& Points,double T)
    {
        double Length=0;
        for(int32 I=1; I<Points.Num(); ++I) Length+=FVector::Dist(Points[I-1],Points[I]);
        double D=T*Length;
        for(int32 I=1; I<Points.Num(); ++I)
        {
            const double Part=FVector::Dist(Points[I-1],Points[I]);
            if(D<=Part) return FMath::Lerp(Points[I-1],Points[I],D/Part);
            D-=Part;
        }
        return Points.Last();
    }
}

void FPearlScene::Pose(double Spread,double Crank,double Road,double Clock,PearlMotion::EDrive Mode)
{
    const bool Reframe = LastSpread!=Spread;
    if (Reframe)
    {
        VisualBounds.Reset();
        Bounds.Init();
        for (const auto& P : Pieces)
        {
            if (!P.Shown) continue;
            const FBox Box=P.Bounds.ShiftBy(P.Offset*Spread);
            VisualBounds.Add(Box);
            Bounds+=Box;
        }
        // Centre each selected assembly on the light stage. All side-to-side
        // separation and relative elevations stay exactly as authored.
        Shift=-Bounds.GetCenter();
        Shift.Z=-Bounds.Min.Z+(View==0 ? .15 : 6.);
        LastSpread=Spread;
    }
    for(auto& P : Pieces)
    {
        if(!P.Shown || (!Reframe && !P.Moving)) continue;
        FTransform T=P.Moving ? PearlMotion::Evaluate(P.Id,P.Name,P.SourceCenter,Crank,Road,Spread) : FTransform::Identity;
        T.AddToTranslation(Shift + P.Offset*Spread);
        P.Mesh->SetRelativeTransform(T);
    }

    // Electrical paths reverse during recovery. The wheels still turn forwards.
    static const TArray<FVector> DC={{-57,-54,49},{-51,-51,49},{-46,-43,39},{-40,-33,31},
        {-30,-31,30},{-1,-31,30},{92,-31,30},{107,-27,35},{118,-24,60},{132,-25,79}};
    static const TArray<FVector> AC={{132,-29,79},{118,-28,60},{107,-31,35},{92,-35,30},
        {-30,-35,30},{-45,-37,32},{-81,-41,34},{-104,-35,33},{-111,-29,36},{-121,-21,45},{-136,-10,49},{-142,-3,50}};
    const bool Regen=Mode==PearlMotion::EDrive::Regen;
    for(int32 J=0;J<Tracers.Num();++J)
    {
        auto* M=Tracers[J];
        const bool Rear=J>=9;
        const bool Show=View==5 && Spread<.08 && (!Rear || Mode==PearlMotion::EDrive::Hybrid);
        M->SetVisibility(Show);
        if(!Show) continue;
        const double T=FMath::Frac(Clock*(Rear?.38:.51)+(Rear?(J-9)/13.:J/9.));
        const FVector Center=SampleCable(Rear?AC:DC, Regen?1.-T:T);
        const FVector Lift(0,-8.5*Spread,2.25-56.5*Spread);
        M->SetWorldLocation(Shift+Center+Lift);
        M->SetWorldScale3D(FVector(.039*(1.-Spread/.08)));
    }
}

void FPearlScene::Frame(double Yaw, double Pitch, double Zoom, double Aspect, bool WithMenu)
{
    const FVector Eye=FRotator(Pitch,Yaw,0.).Vector();
    const FRotator Look=(-Eye).Rotation();
    const FVector Right=Look.RotateVector(FVector::RightVector),Up=Look.RotateVector(FVector::UpVector);
    const FVector C=Bounds.GetCenter();
    // Solve the perspective fit for the actual visible pieces rather than
    // reserving empty space for the entire vehicle throughout the flight.
    const double Tx=FMath::Tan(FMath::DegreesToRadians(18.)), Ty=Tx/Aspect;
    const double XExtent=WithMenu?.757:.915, YExtent=WithMenu?.69:.785;
    double Distance=1.;
    const FVector AbsEye=Eye.GetAbs(), AbsR=Right.GetAbs(), AbsU=Up.GetAbs();
    for(const auto& Box : VisualBounds)
    {
        const FVector V=Box.GetCenter()-C, E=Box.GetExtent();
        const double Z=(Eye|V)+(AbsEye|E);
        Distance=FMath::Max(Distance,Z+FMath::Max((FMath::Abs(Right|V)+(AbsR|E))/(Tx*XExtent),
            (FMath::Abs(Up|V)+(AbsU|E))/(Ty*YExtent)));
    }
    Distance/=Zoom;
    const FVector Focus=C+Shift-Right*(WithMenu?.145*Distance*Tx:0.)+Up*(.015*Distance*Ty);
    const FVector Origin=Focus+Eye*Distance;
    Camera->SetActorLocationAndRotation(Origin,Look);
    Floor->SetWorldScale3D(FVector(3.4,3.4,3.4));
    Floor->SetWorldLocation(FVector(0,0,FMath::Min(0.,Origin.Z-155.)));
}
