#include "PearlScene.h"
#include "PearlLesson.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"

const TArray<FPearlView>& PearlViews()
{
    static const TArray<FPearlView> Views {
        {TEXT("Full vehicle"),TEXT("Blizzard Pearl   /   Original Pearl preset"),TEXT("*"),-48,16,false},
        {TEXT("Body & doors"),TEXT("Outer panels, liftgate and glazing"),TEXT("shell roofLamp washers frontWipers frontLeft frontRight rearLeft rearRight liftgate roofSkin roofRailLeft roofRailRight moonroof leftTrim rightTrim frontBumper rearBumper lampLeft lampRight rearLampLeft rearLampRight"),-58,21,false},
        {TEXT("Chassis"),TEXT("Structural members and suspension"),TEXT("chassis suspension strut brakes hitch sparePan rearLinks rearFrame rearAxle rearShock rearSpring steering brakeControl brakeLines accelerator hybridControl"),-46,29,false},
        {TEXT("Wheels & brakes"),TEXT("18-inch wheels, discs, calipers, struts and rear shocks"),TEXT("wheels brakes strut rearShock rearSpring"),-62,22,true},
        {TEXT("Engine"),TEXT("A25A-FXS   /   2.5 L inline four"),TEXT("engine bay engineHardware engineWiring cooling heater manifold fuel"),-137,31,true},
        {TEXT("Hybrid system"),TEXT("Traction battery, power control and e-AWD"),TEXT("engine transaxle powerSplit MG1 MG2 inverter battery cables rear"),-63,32,true},
        {TEXT("Transaxle"),TEXT("Front eCVT   /   MG1 and MG2"),TEXT("transaxle powerSplit MG1 MG2"),65,25,true},
        {TEXT("Power split"),TEXT("Sun, planet carrier and output ring"),TEXT("powerSplit"),-76,12,true},
        {TEXT("Battery"),TEXT("Lithium-ion   /   70 cells under the rear seat"),TEXT("battery"),-24,36,true},
        {TEXT("Inverter"),TEXT("Power control unit   /   DC and AC conversion"),TEXT("inverter"),-46,37,true},
        {TEXT("Rear drive"),TEXT("Independent rear electric motor and reduction gears"),TEXT("rear"),-61,22,true},
        {TEXT("Underbody"),TEXT("Fuel tank, exhaust, heat shields and suspension"),TEXT("underCover floor exhaust manifold suspension strut chassis rear rearFrame rearAxle rearLinks rearShock rearSpring steering brakeLines brakeControl"),-52,-32,false},
        {TEXT("Electrical"),TEXT("Body loom, engine harness and distribution"),TEXT("wiring roofWiring roofLamp distribution accelerator hybridControl engineWiring engineHardware forwardCamera backupCamera leftRadar rightRadar frontRadar"),-56,26,false},
        {TEXT("Front suspension"),TEXT("MacPherson struts, lower arms and stabilizer"),TEXT("suspension strut"),-31,16,false},
        {TEXT("Rear suspension"),TEXT("Multi-link rear axle with separate springs and shocks"),TEXT("rearLinks rearFrame rearAxle rearShock rearSpring rear"),-139,16,false},
        {TEXT("Steering"),TEXT("Electric assist   /   Rack and pinion"),TEXT("steering"),-157,22,true},
        {TEXT("Brake controls"),TEXT("Pedal, stroke sensor, booster and hydraulic actuator"),TEXT("brakeControl"),-148,22,true},
        {TEXT("Cabin & cargo"),TEXT("Dashboard, seating and spare wheel storage"),TEXT("cabin rearSeat rearTrim heater cargoDeck spareTrim spareWheel spareScrew spareJack spareHolder spareBag accelerator hybridControl"),-124,27,true},
        {TEXT("Cooling"),TEXT("Engine coolant   /   Pump, bypass plumbing and radiator"),TEXT("cooling heater"),-122,22,true},
        {TEXT("Energy recovery"),TEXT("Regenerative braking   /   Front motor to battery"),TEXT("MG2 inverter battery cables brakeControl brakeLines brakes rear"),-72,34,true},
        {TEXT("Accelerator"),TEXT("Floor hinge, bent rod and dual Hall sensor"),TEXT("accelerator"),-129,16,true},
        {TEXT("Pedals & ECU"),TEXT("Pedal box   /   Six wires connect A65 to the hybrid controller at A29"),TEXT("accelerator hybridControl"),-156,13,true},
        {TEXT("Fuel injection"),TEXT("D-4S   /   Port injectors, high-pressure pump and direct injectors"),TEXT("fuel"),-33,20,false},
        {TEXT("Wipers & washers"),TEXT("Front and rear wipers, reservoir and washer lines"),TEXT("washers frontWipers"),-48,27,true},
    };
    return Views;
}

void FPearlScene::Select(int32 Index, bool Cutaway, bool TraceCrank)
{
    View=Index;
    CrankTrace=TraceCrank && Index==7;
    TraceProgress=0.;
    const auto& V=PearlViews()[Index];
    TArray<FString> List;
    V.Sections.ParseIntoArrayWS(List);
    // On the full car, remove the skin and seats so C reveals the whole
    // drivetrain in situ. Wheels and suspension preserve its orientation.
    const bool RollingChassis=Index==0 && Cutaway;
    Exposed=RollingChassis;
    if(RollingChassis)
    {
        List.Reset();
        PearlViews()[5].Sections.ParseIntoArrayWS(List);
        List.Append({TEXT("wheels"),TEXT("suspension"),TEXT("strut"),TEXT("brakes"),TEXT("exhaust"),
            TEXT("rearLinks"),TEXT("rearFrame"),TEXT("rearAxle"),TEXT("rearShock"),TEXT("rearSpring"),
            TEXT("steering"),TEXT("brakeControl"),TEXT("brakeLines"),TEXT("manifold"),TEXT("fuel"),TEXT("accelerator"),TEXT("hybridControl")});
    }
    int32 Count=0;
    for (auto& P : Pieces)
    {
        const bool InGroup = Index==0 && !RollingChassis ? (P.Id!=TEXT("wiring") && P.Id!=TEXT("roofWiring")) : List.Contains(P.Id);
        const bool CabinWheel=Index==17 && P.Id==TEXT("steering") && P.Name==TEXT("Steering wheel");
        const bool BrakePedal=(Index==17 || Index==PedalBoxView) && P.Id==TEXT("brakeControl")
            && (P.Name.StartsWith(TEXT("Brake pedal ")) || P.Name.StartsWith(TEXT("Pedal support"))
                || P.Name.StartsWith(TEXT("Pedal pivot")) || P.Name==TEXT("Pedal stroke sensor"));
        const bool FrontHub=Index==15 && P.Id==TEXT("suspension") && P.SourceCenter.X<0.
            && (P.Name==TEXT("Hub carrier") || P.Name==TEXT("Bearing carrier") || P.Name==TEXT("Hub flange")
                || P.Name==TEXT("Ball joint support") || P.Name==TEXT("Wheel bearing")
                || P.Name==TEXT("Axle stub") || P.Name==TEXT("Wheel stud") || P.Name==TEXT("Axle nut"));
        const bool EngineDetail=Cutaway && Index==4;
        P.Shown=(InGroup || CabinWheel || BrakePedal || FrontHub) && !(Cutaway && P.Cover) && (!EngineDetail || P.Id==TEXT("engine"));
        // Show one front brake at inspection scale. The other wheels would hide the pads.
        if (Cutaway && Index==3)
            P.Shown=P.Id==TEXT("brakes") && P.SourceCenter.X<0. && P.SourceCenter.Z>0.;
        if (Cutaway && Index==17)
            P.Shown=P.Id==TEXT("rearSeat") || P.Id==TEXT("rearTrim");
        if (Cutaway && Index==WiperView) P.Shown=P.Id==TEXT("frontWipers");
        // Frame the small pump at inspection scale, without the distant radiator.
        if (Cutaway && Index==18)
            P.Shown=P.Id==TEXT("cooling") && !P.Cover
                && (P.Name.StartsWith(TEXT("Water pump ")) || P.Name.StartsWith(TEXT("Thermostat ")));
        // Documentary close-up. The regular power-split cutaway hides both
        // the input hub and carrier. Keep the moving crank and driven parts
        // together in their assembled frame until the narration reaches the gears.
        if (CrankTrace)
        {
            const bool Engine=P.Id==TEXT("engine") && P.Moving &&
                (P.Name==TEXT("Main journal") || P.Name==TEXT("Crankpin") ||
                 P.Name==TEXT("Crank web") || P.Name==TEXT("Crank counterweight") ||
                 P.Name==TEXT("Crank pulley") || P.Name==TEXT("Pulley groove"));
            const bool Transmission=P.Id==TEXT("powerSplit") &&
                P.Name!=TEXT("Parking lock gear") && P.Name!=TEXT("Ring thrust washer");
            P.Shown=Engine || Transmission;
        }
        if (P.Shown) ++Count;
        // A cutaway can switch thousands of batches at once. Keep their
        // scene proxies and ray-tracing resources alive. UE's procedural mesh
        // visibility flag controls both raster and ray-tracing submission.
        if(P.Mesh->IsMeshSectionVisible(0)!=P.Shown)
            P.Mesh->SetMeshSectionVisible(0,P.Shown);
    }
    LastSpread=-1;
    UE_LOG(LogTemp,Display,TEXT("PEARL view %d %s, %d batches, cutaway %d"),View,*V.Label,Count,int(Cutaway));
}

namespace
{
    // In vehicle views the rear motor has to lift clear of the cradle before
    // the end bell can slide out along its shaft. Use a shallower drop and
    // delay axial travel past the upper arm pivots. Match the framing path.
    FVector Separation(const FPearlPiece& Part, double Spread, double Axial, bool WithCradle)
    {
        FVector Travel = Part.Offset * Spread;
        if (WithCradle && Part.Id == TEXT("rear"))
        {
            // Delay the spiders' radial motion until the barrel clears too.
            Travel.Z = -48.3 * Spread + (Part.Offset.Z + 58.3) * Axial;
            Travel.Y = Part.Offset.Y * Axial;
        }
        return Travel;
    }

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

void FPearlScene::Pose(double Spread,double Crank,double Road,double Clock,PearlMotion::EDrive Mode,double Accelerator,const FPearlLesson* Lesson)
{
    const bool WithCradle = View==0 || View==11 || View==14;
    const double Taper = FMath::Clamp((Spread - .6) / .4, 0., 1.);
    const double Axial = WithCradle ? Taper * Taper * (3. - 2. * Taper) : Spread;
    const bool Reframe = LastSpread!=Spread;
    if (Reframe)
    {
        VisualBounds.Reset();
        Bounds.Init();
        for (const auto& P : Pieces)
        {
            if (!P.Shown) continue;
            const FBox Box=P.Bounds.ShiftBy(Separation(P,Spread,Axial,WithCradle));
            VisualBounds.Add(Box);
            Bounds+=Box;
        }
        // Centre each selected assembly on the light stage. All side-to-side
        // separation and relative elevations stay exactly as authored.
        Shift=-Bounds.GetCenter();
        Shift.Z=-Bounds.Min.Z+(View==0 ? .15 : 6.);
        if(CabinFill)
        {
            CabinFill->SetRelativeLocation(Shift+FVector(31.,0.,139.));
            CabinFill->SetVisibility(View==0 && !Exposed && Spread<.08);
        }
        LastSpread=Spread;
    }
    const double Steer=View==15 ? .86*FMath::Sin(Clock*1.9) : 0.;
    const double Brake=Lesson ? Lesson->Brake : 0.;
    for(auto& P : Pieces)
    {
        if(!P.Shown || (!Reframe && !P.Moving)) continue;
        FTransform T=P.Moving ? PearlMotion::Evaluate(P.Id,P.Name,P.SourceCenter,Crank,View==15?0.:Road,
            P.Id==TEXT("rear") ? Axial : Spread,Steer,Brake,Accelerator,Lesson?&Lesson->Aux:nullptr) : FTransform::Identity;
        T.AddToTranslation(Shift + Separation(P,Spread,Axial,WithCradle));
        P.Mesh->SetRelativeTransform(T);
    }

    // Electrical paths reverse during recovery. The wheels still turn forwards.
    static const TArray<FVector> DC={{-57,-54,49},{-51,-51,49},{-46,-43,39},{-40,-33,31},
        {-30,-31,30},{-1,-31,30},{92,-31,30},{107,-27,35},{118,-24,60},{132,-25,79}};
    static const TArray<FVector> AC={{132,-29,79},{118,-28,60},{107,-31,35},{92,-35,30},
        {-30,-35,30},{-45,-37,32},{-81,-41,34},{-104,-35,33},{-111,-29,36},{-121,-21,45},{-136,-10,49},{-142,-3,50}};
    const bool Regen=Lesson && Lesson->BatteryCharging();
    const auto CableMode=Regen?PearlMotion::EDrive::Regen:PearlMotion::EDrive::Electric;
    if (LastMode!=CableMode && !Tracers.IsEmpty())
    {
        if (auto* Pulse=Cast<UMaterialInstanceDynamic>(Tracers[0]->GetMaterial(0)))
            Pulse->SetVectorParameterValue(TEXT("Light"),Regen ? FLinearColor(.03f,4.8f,.62f) : FLinearColor(.07f,3.4f,4.8f));
        LastMode=CableMode;
    }
    for(int32 J=0;J<Tracers.Num();++J)
    {
        auto* M=Tracers[J];
        const bool Rear=J>=9;
        const bool Show=Lesson && ((Exposed && View==0) || View==5 || View==19)
            && (Rear ? Lesson->ShowRearFlow(Spread) : Lesson->ShowFlow(Spread));
        M->SetVisibility(Show);
        if(!Show) continue;
        const double Phase=Rear ? Lesson->RearPhase+(J-9)/13. : Lesson->FlowPhase+J/9.;
        const FVector Center=SampleCable(Rear?AC:DC, Phase-FMath::FloorToDouble(Phase));
        const FVector Lift(0,-8.5*Spread,2.25-56.5*Spread);
        M->SetWorldLocation(Shift+Center+Lift);
        M->SetWorldScale3D(FVector((View==0?.055:.039)*(1.-Spread/.08)));
    }
}

void FPearlScene::Frame(double Yaw, double Pitch, double Zoom, double Aspect, bool WithMenu, bool Lesson, FVector2D Pan)
{
    const FVector Eye=FRotator(Pitch,Yaw,0.).Vector();
    const FRotator Look=(-Eye).Rotation();
    const FVector Right=Look.RotateVector(FVector::RightVector),Up=Look.RotateVector(FVector::UpVector);
    const FVector C=CrankTrace ? FMath::Lerp(Bounds.GetCenter(),FVector(158.3,-12.3,51.1),TraceProgress)
                                : Bounds.GetCenter();
    // Solve the perspective fit for the actual visible pieces rather than
    // reserving empty space for the entire vehicle throughout the flight.
    const double Tx=FMath::Tan(FMath::DegreesToRadians(18.)), Ty=Tx/Aspect;
    const bool Signals=WithMenu && (View==AcceleratorView || View==PedalBoxView);
    const double Panel=Lesson && WithMenu ? 382./FMath::Max(1440.,810.*Aspect) : 0.;
    const double XExtent=Panel>0.?.95-Panel:Signals?.54:WithMenu?.757:.915, YExtent=WithMenu?.69:.785;
    double Distance=1.;
    const FVector AbsEye=Eye.GetAbs(), AbsR=Right.GetAbs(), AbsU=Up.GetAbs();
    for(const auto& Box : VisualBounds)
    {
        const FVector V=Box.GetCenter()-C, E=Box.GetExtent();
        const double Z=(Eye|V)+(AbsEye|E);
        Distance=FMath::Max(Distance,Z+FMath::Max((FMath::Abs(Right|V)+(AbsR|E))/(Tx*XExtent),
            (FMath::Abs(Up|V)+(AbsU|E))/(Ty*YExtent)));
    }
    if(CrankTrace)
    {
        // Keep the carrier the same apparent size during the orbit. The
        // pulley leaves the frame as the camera tracks along the crank.
        Distance=FMath::Lerp(116.,99.,TraceProgress)*FMath::Max(1.,Aspect/(16./9.));
    }
    Distance/=Zoom;
    const FVector Focus=C+Shift-Right*((Panel>0.?Panel:Signals?-.034:WithMenu?.145:0.)*Distance*Tx)+Up*(.015*Distance*Ty);
    // Match the drag in screen space, independent of the selected assembly's size.
    const FVector Origin=Focus+Eye*Distance-Right*(2.*Pan.X*Distance*Tx)+Up*(2.*Pan.Y*Distance*Ty);
    Camera->SetActorLocationAndRotation(Origin,Look);
    Floor->SetWorldScale3D(FVector(3.4,3.4,3.4));
    Floor->SetWorldLocation(FVector(0,0,FMath::Min(0.,Origin.Z-155.)));
}
