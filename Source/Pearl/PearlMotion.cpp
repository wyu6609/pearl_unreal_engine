#include "PearlMotion.h"
#include "PearlHybrid.h"

#include <initializer_list>

namespace PearlMotion
{
namespace
{
    bool Matches(const FString& Name, std::initializer_list<const TCHAR*> Choices)
    {
        for (const TCHAR* Choice : Choices)
        {
            if (Name == Choice)
            {
                return true;
            }
        }
        return false;
    }

    // Bind by the stable inspection labels in engineInternals.js, hybridLayout.js
    // and underpinnings.js. Bearings, cases and stators must stay fixed.
    enum class EMotion : uint8
    {
        Fixed, Crank, Piston, Rod, Cam, Valve, Spring, Chain,
        Planet, Ring, Sun, Traction, FrontCounter, FrontDiff,
        PumpInner, PumpOuter, RearRotor, RearCounter, RearDiff, RearGear,
        Axle, Blower, Coolant, RadiatorFan, Wheel, Knuckle,
        Column, Intermediate, LowerShaft, UpperCross, LowerCross, Pinion, PinionInput, WaterPump,
        AssistRotor, Rack, RackBoot, TieRod, Pedal, Pushrod, Bellows,
        ReturnSpring, Simulator, SimulatorSpring, Tread, Rocker
    };

    EMotion Classify(const FString& Id, const FString& Name)
    {
        using M = EMotion;
        if (Id == TEXT("engine"))
        {
            if (Name == TEXT("Timing chain roller")) return M::Chain;
            if (Name.StartsWith(TEXT("Crank")) && Name != TEXT("Crank ladder bolt")) return M::Crank;
            if (Matches(Name, {TEXT("Main journal"), TEXT("Pulley groove")})) return M::Crank;
            if (Name.StartsWith(TEXT("Piston")) || Matches(Name, {TEXT("Wrist pin"),
                TEXT("Compression ring"), TEXT("Oil control ring")})) return M::Piston;
            if (Matches(Name, {TEXT("Small end"), TEXT("Connecting rod web"), TEXT("Rod flange"),
                TEXT("Big end"), TEXT("Rod bearing shell")})) return M::Rod;
            if (Name.Contains(TEXT("phaser")) || Name.EndsWith(TEXT("camshaft")) ||
                Matches(Name, {TEXT("Cam lobe"), TEXT("Timing sprocket")})) return M::Cam;
            if (Name == TEXT("Valve spring")) return M::Spring;
            if (Matches(Name, {TEXT("Hydraulic lifter"), TEXT("Spring retainer"),
                TEXT("Valve stem"), TEXT("Intake valve"), TEXT("Exhaust valve")})) return M::Valve;
        }
        else if (Id == TEXT("powerSplit"))
        {
            if (Name == TEXT("Planet pinion")) return M::Planet;
            if (Name == TEXT("MG1 sun gear")) return M::Sun;
            if (Matches(Name, {TEXT("Internal ring gear"), TEXT("Compound output gear"),
                TEXT("Parking lock gear")})) return M::Ring;
            if (Name != TEXT("Ring thrust washer")) return M::Crank; // carrier, input damper and pins
        }
        else if (Id == TEXT("MG1") || Id == TEXT("MG2"))
        {
            if (Name.Contains(TEXT(" rotor")) || Name.EndsWith(TEXT(" shaft")) ||
                Name.EndsWith(TEXT(" magnet"))) return Id == TEXT("MG1") ? M::Sun : M::Traction;
        }
        else if (Id == TEXT("transaxle"))
        {
            if (Name == TEXT("MG2 reduction gear")) return M::Traction;
            if (Name == TEXT("Oil pump inner rotor")) return M::PumpInner;
            if (Name == TEXT("Oil pump outer rotor")) return M::PumpOuter;
            if (Name.StartsWith(TEXT("Counter")) || Name == TEXT("Final drive pinion")) return M::FrontCounter;
            if (Matches(Name, {TEXT("Front differential"), TEXT("Differential bolt"),
                TEXT("Differential ring gear")})) return M::FrontDiff;
        }
        else if (Id == TEXT("rear"))
        {
            if (Name.StartsWith(TEXT("Reduction gear")) || Name == TEXT("Gear shoulder")) return M::RearGear;
            if (Name == TEXT("Countershaft")) return M::RearCounter;
            if (Matches(Name, {TEXT("Permanent magnet rotor"), TEXT("Rotor shaft"),
                TEXT("Rotor magnet"), TEXT("Rotor balance ring"), TEXT("Pinion spindle")})) return M::RearRotor;
            if (Name.StartsWith(TEXT("Spider ")) || Name.StartsWith(TEXT("Differential cage")) ||
                Matches(Name, {TEXT("Output spline"), TEXT("Spline land"), TEXT("Differential side gear"),
                TEXT("Crown wheel spoke"), TEXT("Ring bolt"), TEXT("Ring gear flange")})) return M::RearDiff;
        }
        else if (Id == TEXT("suspension") || Id == TEXT("rearAxle") || Id == TEXT("rearLinks"))
        {
            if (Matches(Name, {TEXT("Splined output shaft"), TEXT("Inner tripod housing"),
                TEXT("Retaining ring"), TEXT("Half-shaft"), TEXT("Vibration damper"),
                TEXT("CV joint gaiter"), TEXT("Gaiter band"), TEXT("Shaft clip")})) return M::Axle;
            if (Matches(Name, {TEXT("Outer CV joint"), TEXT("Axle stub"), TEXT("Hub flange"),
                TEXT("Wheel stud"), TEXT("Axle nut")})) return M::Wheel;
            if (Matches(Name, {TEXT("Hub carrier"), TEXT("Ball joint support"),
                TEXT("Bearing carrier"), TEXT("Wheel bearing"), TEXT("Rear axle carrier pin"),
                TEXT("Carrier pin shoulder"), TEXT("Shock carrier boss"), TEXT("Shock carrier web")})) return M::Knuckle;
        }
        // Pearl's legacy wheel barrel label mentions a shield. The actual
        // splash shield belongs to the fixed side of the brake assembly.
        else if (Id == TEXT("wheels")) return M::Wheel;
        else if (Id == TEXT("brakes")) return Name.Contains(TEXT("brake disc")) ? M::Wheel : M::Knuckle;
        else if (Id == TEXT("steering"))
        {
            if (Name == TEXT("Steering wheel") || Name.StartsWith(TEXT("Steering input "))) return M::Column;
            if (Name.StartsWith(TEXT("Intermediate "))) return M::Intermediate;
            if (Name.StartsWith(TEXT("Pinion yoke "))) return M::LowerShaft;
            if (Name.StartsWith(TEXT("Upper cross "))) return M::UpperCross;
            if (Name.StartsWith(TEXT("Lower cross "))) return M::LowerCross;
            if (Name.StartsWith(TEXT("Rack end "))) return M::Rack;
            if (Name.StartsWith(TEXT("Tie joint "))) return M::Knuckle;
            if (Name == TEXT("Steering pinion") || Name == TEXT("Pinion tooth")) return M::Pinion;
            if (Name == TEXT("Pinion input")) return M::PinionInput;
            if (Name == TEXT("Assist motor shaft") || Name == TEXT("Assist motor rotor")) return M::AssistRotor;
            if (Matches(Name, {TEXT("Rack bar"), TEXT("Rack tooth"), TEXT("Inner tie rod")})) return M::Rack;
            if (Name == TEXT("Steering rack boot fold")) return M::RackBoot;
            if (Name == TEXT("Tie rod end")) return M::TieRod;
            if (Name == TEXT("Steering arm") || Name == TEXT("Outer tie-rod joint")) return M::Knuckle;
        }
        else if (Id == TEXT("accelerator"))
        {
            if (Name.StartsWith(TEXT("Tread "))) return M::Tread;
            if (Name.StartsWith(TEXT("Rocker "))) return M::Rocker;
        }
        else if (Id == TEXT("brakeControl") || Id == TEXT("brakeLines"))
        {
            if (Matches(Name, {TEXT("Brake pedal arm"), TEXT("Brake pedal pad"),
                TEXT("Brake pedal ribs"), TEXT("Brake pedal pin")})) return M::Pedal;
            if (Name == TEXT("Brake pushrod") || Name.StartsWith(TEXT("Master piston "))) return M::Pushrod;
            if (Name == TEXT("Pushrod bellows")) return M::Bellows;
            if (Name == TEXT("Master return spring")) return M::ReturnSpring;
            if (Name == TEXT("Stroke simulator piston")) return M::Simulator;
            if (Name == TEXT("Stroke simulator spring")) return M::SimulatorSpring;
            if (Name == TEXT("Caliper banjo") || Name == TEXT("Banjo bolt") ||
                Name.EndsWith(TEXT("speed pickup"))) return M::Knuckle;
        }
        else if (Id == TEXT("cooling") && Name.StartsWith(TEXT("Water pump rotor "))) return M::WaterPump;
        else if (Id == TEXT("cooling") && Matches(Name, {TEXT("Radiator fan blade"), TEXT("Fan hub")}))
            return M::RadiatorFan;
        else if (Id == TEXT("battery") && Matches(Name, {TEXT("Impeller blade"), TEXT("Fan plate")})) return M::Blower;
        else if (Id == TEXT("inverter") && Matches(Name, {TEXT("Pump rotor sleeve"), TEXT("Pump spindle"),
            TEXT("Coolant pump impeller"), TEXT("Impeller vane")})) return M::Coolant;
        return M::Fixed;
    }

    // All shaft origins below are in the source model's millimetres. The
    // transverse source Z axis maps to UE -Y, with a change of handedness.
    FVector Point(double X, double Y, double Z = 0.0)
    {
        return FVector(-0.1 * X, -0.1 * Z, 0.1 * Y);
    }

    FTransform SpinAt(const FVector& Pivot, double Angle, const FVector& Axis = FVector::RightVector)
    {
        const FQuat Q(Axis, Angle);
        return FTransform(Q, Pivot - Q.RotateVector(Pivot));
    }

    constexpr double CrankX = -1583.0;
    constexpr double CrankY = 511.0;
    constexpr double MotorX = CrankX + 244.0;
    constexpr double AxleX = 1345.0;
    constexpr double AxleY = 364.0;

    // Keep the shaft axes in the same frame as SteeringDetails.mjs. All
    // motions below happen before the per-piece explosion offset is added.
    // Given the upstream fork, the second trunnion is perpendicular to
    // both the first trunnion and the downstream shaft. This also gives
    // the small cyclic speed variation across a Cardan joint.
    struct FUniversal
    {
        double Output;
        FQuat Cross;
    };

    FUniversal Universal(const FVector& In, const FVector& Out, double Angle)
    {
        const FVector A = (In ^ Out).GetSafeNormal();
        const FVector B = Out ^ A;
        const FQuat Input(In, Angle);
        const FVector Turned = Input.RotateVector(A);
        const double Phase = FMath::Atan2(Turned | B, Turned | A);
        const FVector Before = Input.RotateVector(B);
        const FVector After = FQuat(Out, Phase).RotateVector(B);
        const double Twist = FMath::Atan2(Turned | (Before ^ After), Before | After);
        return {Phase, FQuat(Turned, Twist) * Input};
    }

    FTransform Steering(EMotion Motion, const FVector& Center, double Angle, double Road)
    {
        using M = EMotion;
        const double Side = Center.Z < 0.0 ? -1.0 : 1.0;
        const double Yaw = Angle / 14.3;
        const FVector Kingpin = Point(-AxleX, AxleY, Side * 685.0);
        if (Motion == M::Knuckle || Motion == M::Wheel)
        {
            const bool bFront = Center.X < 0.0;
            const FTransform Turn = bFront ? SpinAt(Kingpin, Yaw, FVector::UpVector) : FTransform::Identity;
            if (Motion == M::Knuckle) return Turn;
            // FTransform composes from left to right. Turn the axle after
            // spinning the rim, so a steered wheel rolls about its local Y.
            return SpinAt(Point(bFront ? -AxleX : AxleX, AxleY), Road) * Turn;
        }
        if (Angle == 0.0) return FTransform::Identity;

        // The tie rod joint sits 142 mm aft of the steering axis. Both sides
        // share the same rack displacement in this small-angle demonstration.
        const FVector RackTravel = Point(0.0, 0.0, 142.0 * FMath::Sin(Yaw));
        if (Motion == M::Rack) return FTransform(RackTravel);
        if (Motion == M::RackBoot)
        {
            // One continuous bellows. The 336 mm cuff stays fixed while
            // the 446 mm cuff moves with the inner tie rod.
            const double Stretch = RackTravel.Y / (-Side * 11.);
            return FTransform(FQuat::Identity, FVector(0., Side * 33.6 * Stretch, 0.),
                FVector(1., 1. + Stretch, 1.));
        }
        if (Motion == M::TieRod)
        {
            // Pivot the outer link between its moving ball stud and the
            // inner rod. Their 11 mm overlap absorbs the small axial slip.
            const FVector Inner = Point(-1160, 365, Side * 542.0);
            const FVector Ball = Point(-1203, 362, Side * 648.0);
            const FVector Target = SpinAt(Kingpin, Yaw, FVector::UpVector).TransformPosition(Ball);
            const FQuat Q = FQuat::FindBetweenVectors(Inner - Ball, Inner + RackTravel - Target);
            return FTransform(Q, Target - Q.RotateVector(Ball));
        }

        const FVector Hub = Point(-500, 1045, 394);
        const FVector Axis(-FMath::Cos(.305), 0., FMath::Sin(.305));
        const FVector Top = Hub - Axis * 30.6;
        if (Motion == M::Column) return SpinAt(Hub, Angle, Axis);
        const FVector Bottom = Point(-1101, 544, 358);
        const FVector Input = Point(-1132, 435, 346);
        const FVector Shaft = (Top - Bottom).GetSafeNormal();
        const FVector Lower = (Bottom - Input).GetSafeNormal();
        const FUniversal UpperJoint = Universal(Axis, Shaft, Angle);
        if (Motion == M::Intermediate) return SpinAt(Top, UpperJoint.Output, Shaft);
        if (Motion == M::UpperCross)
            return FTransform(UpperJoint.Cross, Top - UpperJoint.Cross.RotateVector(Top));
        const FUniversal LowerJoint = Universal(Shaft, Lower, UpperJoint.Output);
        const FVector Pinion = Point(-1188, 365, 319);
        const FVector PinionAxis = Point(.313, .944, .105).GetSafeNormal();
        switch (Motion)
        {
        case M::LowerCross:
            return FTransform(LowerJoint.Cross, Bottom - LowerJoint.Cross.RotateVector(Bottom));
        case M::LowerShaft: return SpinAt(Bottom, LowerJoint.Output, Lower);
        case M::Pinion: return SpinAt(Pinion, LowerJoint.Output, PinionAxis);
        case M::PinionInput:
        {
            const FVector Base = Pinion + PinionAxis * 2.4;
            return SpinAt(Base, LowerJoint.Output, (Input - Base).GetSafeNormal());
        }
        case M::AssistRotor: return SpinAt(Point(-1096, 425), 12.0 * Angle);
        default: return FTransform::Identity;
        }
    }

    FTransform BrakeTravel(EMotion Motion, const FVector& Center, double Brake)
    {
        using M = EMotion;
        const double Stroke = FMath::Clamp(Brake, 0.0, 1.0);
        if (Stroke == 0.0) return FTransform::Identity;
        const double Travel = 1.05 * Stroke;
        const auto Compress = [Travel](double Seat, double Length)
        {
            const double Fraction = Travel / Length;
            return FTransform(FQuat::Identity, FVector(Seat * Fraction, 0., 0.), FVector(1. - Fraction, 1., 1.));
        };
        switch (Motion)
        {
        case M::Pedal: return SpinAt(Point(-812, 770, 423), -.15 * Stroke);
        case M::Bellows:
            return FTransform(FVector(Travel * FMath::Clamp((Center.X + 975.) / 37., 0., 1.), 0., 0.));
        case M::SimulatorSpring: return Compress(115.3, 7.9);
        case M::ReturnSpring:
            // Both master pistons advance together. Only the spring
            // against the fixed end seat shortens.
            if (Center.X < -1100.) return Compress(113.9, 3.2);
            break;
        default: break;
        }
        return FTransform(FVector(Travel, 0., 0.));
    }

    FTransform AcceleratorTravel(EMotion Motion, double Travel)
    {
        const double Press = .21 * FMath::Clamp(Travel, 0., 1.);
        if (Press == 0.) return FTransform::Identity;
        const FVector2D Heel(-650., 454.), Pivot(-828., 716.);
        if (Motion == EMotion::Tread)
            return SpinAt(Point(Heel.X, Heel.Y, 266.), Press);

        // In the pedal plane (mm), the tip of the rigid bent rod slides along
        // a guide 16 mm behind the tread. Intersect the guide with the circle
        // about the sensor pivot, choosing the near root (133 mm at rest).
        const FVector2D RestArm = FVector2D(-734.2038461, 558.1859506) - Pivot;
        const double Angle = .56 + Press;
        const FVector2D Normal(FMath::Cos(Angle), FMath::Sin(Angle));
        const FVector2D Along(-Normal.Y, Normal.X);
        const FVector2D Guide = Heel - Pivot - Normal * 16.;
        const double Distance = FVector2D::DotProduct(Guide, Normal);
        const double Length = -FVector2D::DotProduct(Guide, Along)
            - FMath::Sqrt(FMath::Max(0., RestArm.SizeSquared() - Distance * Distance));
        const FVector2D Arm = Guide + Along * Length;
        const double Rotation = FMath::Atan2(FVector2D::CrossProduct(RestArm, Arm),
            FVector2D::DotProduct(RestArm, Arm));
        return SpinAt(Point(Pivot.X, Pivot.Y, 266.), Rotation);
    }

    int32 Cylinder(double Z)
    {
        // Cylinder centres: -295, -195, -95, +5 mm.
        return FMath::Clamp(FMath::RoundToInt32((Z + 295.0) / 100.0), 0, 3);
    }

    FTransform SliderCrank(EMotion Motion, double Z, double Angle)
    {
        // The two inner throws are 180 degrees out of phase with the outer
        // pair. Solve the small end on the bore axis, keeping rod length fixed.
        constexpr double RodLength = 159.0;
        const int32 Index = Cylinder(Z);
        const double Throw = (Index == 0 || Index == 3) ? 51.74 : -51.74;
        const double PinX = -Throw * FMath::Sin(Angle);
        const double PinY = Throw * FMath::Cos(Angle);
        const double Rise = FMath::Sqrt(RodLength * RodLength - PinX * PinX);
        if (Motion == EMotion::Piston)
        {
            return FTransform(Point(0.0, PinY - Throw + Rise - RodLength));
        }
        const FVector RestPin = Point(CrankX, CrankY + Throw);
        const FVector NewPin = Point(CrankX + PinX, CrankY + PinY);
        const FQuat Q(FVector::RightVector, FMath::Atan2(PinX, Rise));
        return FTransform(Q, NewPin - Q.RotateVector(RestPin));
    }

    FTransform ValveTrain(EMotion Motion, const FVector& Center, double Angle)
    {
        // Idealised four-stroke events, 1-3-4-2. A smooth 8 mm lift shows
        // the sequence without claiming to emulate Toyota's VVT calibration.
        constexpr int32 FiringSlot[] = {0, 3, 1, 2};
        const int32 Stroke = Center.X < CrankX ? 2 : 1; // intake / exhaust after firing
        const double Phase = FMath::Fmod(Angle / UE_DOUBLE_PI - FiringSlot[Cylinder(Center.Z)] - Stroke + 8.0, 4.0);
        const double Lift = Phase < 1.0 ? 8.0 * FMath::Square(FMath::Sin(UE_DOUBLE_PI * Phase)) : 0.0;
        if (Motion == EMotion::Spring)
        {
            // Keep the lower spring seat at y=802 mm while the retainer moves.
            const double Compression = Lift / 43.0;
            return FTransform(FQuat::Identity, Point(0.0, 802.0 * Compression),
                FVector(1.0, 1.0, 1.0 - Compression));
        }
        return FTransform(Point(0.0, -Lift));
    }

    FTransform TimingChain(const FVector& Center, double Angle)
    {
        // Arc-length samples in clockwise order, from the 104 exported roller
        // centres relative to the crank's X. Keep the source rail shape at the
        // two guide bends instead of approximating it with a triangular belt.
        static const FVector2D Track[] = {
            {-99, 877}, {-97.494, 887.273}, {-94.884, 897.33}, {-90.778, 906.847},
            {-84.738, 915.263}, {-76.483, 921.457}, {-66.622, 924.611}, {-56.376, 926.332},
            {-46.116, 927.785}, {-35.805, 928.715}, {-25.399, 929.305}, {-15.024, 929.653},
            {-4.618, 929.807}, {5.779, 929.782}, {16.176, 929.579}, {26.548, 929.178},
            {36.952, 928.527}, {47.313, 927.507}, {57.522, 926.047}, {67.749, 924.294},
            {77.523, 920.884}, {85.555, 914.391}, {91.387, 905.834}, {95.289, 896.216},
            {97.719, 886.138}, {99.108, 875.873}, {99.447, 865.559}, {98.992, 855.179},
            {98.034, 844.806}, {96.729, 834.449}, {95.187, 824.218}, {93.454, 814.002},
            {91.567, 803.772}, {89.558, 793.539}, {87.467, 783.377}, {85.301, 773.218},
            {83.074, 763.054}, {80.807, 752.915}, {78.507, 742.773}, {76.19, 732.636},
            {73.876, 722.538}, {71.555, 712.372}, {69.26, 702.216}, {67.013, 692.088},
            {64.836, 681.989}, {62.712, 671.818}, {60.59, 661.722}, {58.43, 651.552},
            {56.245, 641.374}, {54.039, 631.202}, {51.815, 621.062}, {49.562, 610.91},
            {47.282, 600.762}, {44.976, 590.641}, {42.636, 580.525}, {40.247, 570.38},
            {37.813, 560.253}, {35.322, 550.151}, {32.757, 540.072}, {30.085, 530.014},
            {27.254, 520.01}, {24.116, 510.082}, {20.512, 500.523}, {14.123, 492.568},
            {4.602, 488.547}, {-5.667, 488.807}, {-15.017, 493.204}, {-20.937, 501.527},
            {-24.485, 511.235}, {-27.475, 521.085}, {-30.212, 531.105}, {-32.805, 541.196},
            {-35.302, 551.333}, {-37.725, 561.475}, {-40.071, 571.536}, {-42.388, 581.665},
            {-44.675, 591.838}, {-46.926, 601.985}, {-49.148, 612.129}, {-51.351, 622.299},
            {-53.53, 632.454}, {-55.696, 642.636}, {-57.844, 652.816}, {-59.967, 662.95},
            {-62.09, 673.156}, {-64.202, 683.372}, {-66.297, 693.566}, {-68.372, 703.585},
            {-70.577, 713.767}, {-72.84, 723.876}, {-75.155, 733.999}, {-77.499, 744.131},
            {-79.851, 754.26}, {-82.191, 764.38}, {-84.507, 774.517}, {-86.778, 784.667},
            {-88.983, 794.819}, {-91.095, 804.968}, {-93.097, 815.169}, {-94.95, 825.42},
            {-96.601, 835.697}, {-97.98, 846.007}, {-98.982, 856.354}, {-99.43, 866.72},
        };
        constexpr int32 N = UE_ARRAY_COUNT(Track);
        const FVector2D Rest(Center.X - CrankX, Center.Y);
        int32 Index = 0;
        double Closest = UE_DOUBLE_BIG_NUMBER;
        for (int32 I = 0; I < N; ++I)
        {
            const double Distance = (Track[I] - Rest).SizeSquared();
            if (Distance < Closest)
            {
                Index = I;
                Closest = Distance;
            }
        }
        // 23 mm pitch radius at the crank, 46 mm at the cams.
        const double Progress = FMath::Fmod(Angle * 23.0 / 1080.0894, 1.0);
        const double Sample = Index + N * (1.0 - Progress);
        const int32 Base = FMath::FloorToInt32(Sample);
        const FVector2D P = FMath::Lerp(Track[Base % N], Track[(Base + 1) % N], Sample - Base);
        return FTransform(Point(P.X - Track[Index].X, P.Y - Track[Index].Y));
    }

    FTransform PlanetGear(const FVector& Center, double Carrier, double Ring)
    {
        // The pin orbits with the input carrier, while the planet spins about
        // its own pin. Snap asymmetric gear bounds to the four known pin axes.
        const FVector Origin = Point(CrankX, CrankY);
        const double X = Center.X - CrankX;
        const double Y = Center.Y - CrankY;
        const FVector Arm = FMath::Abs(X) > FMath::Abs(Y)
            ? Point(FMath::Sign(X) * 52.65, 0.0) : Point(0.0, FMath::Sign(Y) * 52.65);
        const FQuat Orbit(FVector::RightVector, Carrier);
        const FQuat Spin(FVector::RightVector, Carrier + (Ring - Carrier) * (78.0 / 23.0));
        return FTransform(Spin, Origin + Orbit.RotateVector(Arm) - Spin.RotateVector(Origin + Arm));
    }

    FTransform FrontMachine(double ShaftX, double Angle, const FVector& Center, bool bMagnet, double Spread)
    {
        const FVector Origin = Point(ShaftX, CrankY);
        FTransform Result = SpinAt(Origin, Angle);
        if (bMagnet)
        {
            // Each magnet fans radially 10 mm in its original explosion path.
            // Rotate that displacement too, before the caller adds its offset.
            const FVector Offset = (Point(Center.X, Center.Y) - Origin).GetSafeNormal() * Spread;
            Result.AddToTranslation(Result.TransformVector(Offset) - Offset);
        }
        return Result;
    }
}

bool IsCutaway(const FString& Id, const FString& Name)
{
    if (Id == TEXT("accelerator"))
        return Name.StartsWith(TEXT("Sensor cover ")) || Name.StartsWith(TEXT("Heel cover "));
    if (Id == TEXT("cooling")) return Name.StartsWith(TEXT("Water pump cover "));
    if (Id == TEXT("brakeControl")) return Name.StartsWith(TEXT("Brake shell "));
    if (Id == TEXT("steering"))
    {
        return Name.StartsWith(TEXT("Column shell")) || Name.StartsWith(TEXT("Floor cover ")) ||
            Name.StartsWith(TEXT("Rack shell ")) || Name.StartsWith(TEXT("Rack mount")) ||
            Matches(Name, {TEXT("Rack lower mounting bolt"), TEXT("Rack bolt head"), TEXT("Rack seat washer"),
            TEXT("Rack upper flange washer"), TEXT("Rack upper locknut"), TEXT("Steering rack"),
            TEXT("Electric steering assist"), TEXT("Cooling fin"), TEXT("Assist reduction housing")});
    }
    if (Id == TEXT("engine"))
    {
        return Matches(Name, {TEXT("Cylinder block"), TEXT("Deck face"), TEXT("Head gasket"),
            TEXT("Jacket flange"), TEXT("Core plug boss"), TEXT("Core plug"), TEXT("Water jacket rib"),
            TEXT("Block side web"), TEXT("Cast-in cylinder liner"), TEXT("Block end plate"),
            TEXT("End plate fastener"), TEXT("Auxiliary bearing"), TEXT("Bearing seal"),
            TEXT("Cylinder head"), TEXT("Cam carrier"), TEXT("Runner flange"), TEXT("Intake port"),
            TEXT("Exhaust port"), TEXT("Head bolt"), TEXT("Head bolt washer"), TEXT("Hex flange")});
    }
    if (Id == TEXT("bay")) return true;
    if (Id == TEXT("powerSplit"))
    {
        return Name.Contains(TEXT("damper")) || Matches(Name, {TEXT("Drive plate bolt"),
            TEXT("Planet carrier"), TEXT("Parking lock gear"), TEXT("Input hub")});
    }
    if (Id == TEXT("transaxle"))
    {
        return Matches(Name, {TEXT("Transaxle end cover"), TEXT("Machined bearing seat"),
            TEXT("Casting rib"), TEXT("Cover screw"), TEXT("Oil pump cover"), TEXT("Oil pump cover bolt")});
    }
    if (Id == TEXT("MG1") || Id == TEXT("MG2"))
    {
        return Name.Contains(TEXT(" case")) || Name.EndsWith(TEXT(" bearing shield"));
    }
    if (Id == TEXT("rear"))
    {
        return Name.StartsWith(TEXT("Gear case")) || Name.StartsWith(TEXT("End bell")) ||
            Name.StartsWith(TEXT("Case ")) || Matches(Name, {TEXT("Cover rib"), TEXT("Bearing retainer"),
            TEXT("Pinion cap"), TEXT("Motor barrel"), TEXT("Casting rib"), TEXT("Barrel stud"),
            TEXT("Bearing boss")});
    }
    if (Id == TEXT("battery"))
    {
        return Name.StartsWith(TEXT("Lid ")) || Matches(Name, {TEXT("Pack lid"), TEXT("Upper mounting flange"),
            TEXT("Case fastener"), TEXT("Case washer"), TEXT("Pressed cover rib"), TEXT("Electrical hazard decal"),
            TEXT("High voltage symbol"), TEXT("Pack data plate"), TEXT("Data plate rule"), TEXT("Terminal shield"),
            TEXT("Blower cover"), TEXT("Cooling louvre"), TEXT("Battery air intake elbow"), TEXT("Blower inlet gasket")});
    }
    if (Id == TEXT("inverter"))
    {
        return Matches(Name, {TEXT("Power control unit cover"), TEXT("Cover fastener"),
            TEXT("Pump cover"), TEXT("Pump inlet"), TEXT("Pump housing bolt")});
    }
    return false;
}

bool IsMoving(const FString& Id, const FString& Name)
{
    return Classify(Id, Name) != EMotion::Fixed;
}

double PedalVoltage(double Travel, bool Secondary)
{
    return (Secondary ? 1.60 : .80) + 2.388 * FMath::Clamp(Travel, 0., 1.);
}

void FAuxiliary::Integrate(double Dt,double EngineLoad,double InverterLoad,double PackLoad,double Airflow)
{
    // Visual load proxies. No measured fan maps or coolant temperatures.
    // Ram air reduces radiator fan demand. Battery air comes from the cabin.
    const double Engine=FMath::Clamp(EngineLoad,0.,1.);
    const double Power=FMath::Clamp(InverterLoad,0.,1.);
    WaterPump+=Dt*6.*FMath::Sqrt(Engine);
    RadiatorFan+=Dt*8.*FMath::Sqrt(FMath::Max(Engine,Power))*(1.-FMath::Clamp(Airflow,0.,1.));
    Blower+=Dt*5.*FMath::Sqrt(FMath::Clamp(PackLoad,0.,1.));
    CoolantPump+=Dt*7.*FMath::Sqrt(Power);
}

FTransform Evaluate(const FString& Id, const FString& Name, const FVector& CenterMeters,
    double CrankAngle, double DriveAngle, double Spread, double SteeringAngle, double Brake, double Accelerator,
    const FAuxiliary* Aux)
{
    using M = EMotion;
    const M Motion = Classify(Id, Name);
    if (Motion == M::Fixed) return FTransform::Identity;
    const FVector Center = CenterMeters * 1000.0;
    const FVector CrankAxis = Point(CrankX, CrankY);

    // Both axles see the same road speed in this straight-line demonstration.
    // Work back from the wheels through the two independent reduction trains.
    const double Counter = -DriveAngle * (78.0 / 20.0);
    const double Ring = DriveAngle * FPearlHybrid::RingRatio;
    const double MG2 = DriveAngle * FPearlHybrid::MG2Ratio;
    // Willis equation for the power split. With the engine stopped the sun
    // runs backwards. Reversing energy flow does not reverse wheel rotation.
    const double MG1 = (108.0 * CrankAngle - 78.0 * Ring) / 30.0;
    const double RearCounter = -DriveAngle * (71.0 / 18.0);
    const double RearMotor = DriveAngle * FPearlHybrid::RearRatio;
    const double RearCounterX = AxleX + FMath::Sqrt(101.0 * 101.0 + 46.0 * 46.0);
    const double RearMotorX = AxleX + FMath::Sqrt(165.0 * 165.0 + 75.0 * 75.0);
    switch (Motion)
    {
    case M::Crank:
    case M::PumpInner: return SpinAt(CrankAxis, CrankAngle);
    case M::PumpOuter: return SpinAt(Point(CrankX + 3.0, CrankY), CrankAngle * 7.0 / 8.0);
    case M::Piston:
    case M::Rod: return SliderCrank(Motion, Center.Z, CrankAngle);
    case M::Cam: return SpinAt(Point(CrankX + (Center.X < CrankX ? -54.0 : 54.0), 882.0), CrankAngle * 0.5);
    case M::Valve:
    case M::Spring: return ValveTrain(Motion, Center, CrankAngle);
    case M::Chain: return TimingChain(Center, CrankAngle);
    case M::Planet: return PlanetGear(Center, CrankAngle, Ring);
    case M::Ring: return SpinAt(CrankAxis, Ring);
    case M::Sun: return FrontMachine(CrankX, MG1, Center, Name.EndsWith(TEXT(" magnet")), Spread);
    case M::Traction: return FrontMachine(MotorX, MG2, Center, Name.EndsWith(TEXT(" magnet")), Spread);
    case M::FrontCounter:
    {
        // Intersect the ring and MG2 output pitch circles as in engineInternals.js.
        constexpr double Primary = (53.0 + 49.0) * 1.66;
        constexpr double Secondary = (16.0 + 49.0) * 1.66;
        constexpr double OffsetX = (Primary * Primary - Secondary * Secondary) / 488.0 + 122.0;
        return SpinAt(Point(CrankX + OffsetX, CrankY - FMath::Sqrt(Primary * Primary - OffsetX * OffsetX)), Counter);
    }
    case M::FrontDiff: return SpinAt(Point(-AxleX, AxleY), DriveAngle);
    case M::RearGear:
        if (Center.X > 1490.0) return SpinAt(Point(RearMotorX, AxleY), RearMotor);
        if (Center.X > 1400.0) return SpinAt(Point(RearCounterX, AxleY), RearCounter);
        return SpinAt(Point(AxleX, AxleY), DriveAngle);
    case M::RearCounter: return SpinAt(Point(RearCounterX, AxleY), RearCounter);
    case M::RearRotor: return SpinAt(Point(RearMotorX, AxleY), RearMotor);
    case M::RearDiff:
    {
        FTransform Result = SpinAt(Point(AxleX, AxleY), DriveAngle);
        // The two spider gears withdraw along the rotating cross pin, not
        // along a world-fixed vertical. Correct the authored 76 mm offset,
        // which the scene adds after this transform, for the teeth as well.
        if (Name == TEXT("Spider pinion") || Name == TEXT("Spider tooth"))
        {
            const FVector Travel = Point(0., FMath::Sign(Center.Y - AxleY) * 76.0 * Spread);
            Result.AddToTranslation(Result.TransformVector(Travel) - Travel);
        }
        return Result;
    }
    case M::Axle: return SpinAt(Point(Center.X < 0.0 ? -AxleX : AxleX, AxleY), DriveAngle);
    case M::Wheel: case M::Knuckle: case M::Column: case M::Intermediate: case M::LowerShaft:
    case M::UpperCross: case M::LowerCross: case M::Pinion: case M::PinionInput: case M::AssistRotor:
    case M::Rack: case M::RackBoot: case M::TieRod:
        return Steering(Motion, Center, SteeringAngle, DriveAngle);
    case M::Pedal: case M::Pushrod: case M::Bellows: case M::ReturnSpring:
    case M::Simulator: case M::SimulatorSpring:
        return BrakeTravel(Motion, Center, Brake);
    case M::Tread: case M::Rocker:
        return AcceleratorTravel(Motion, Accelerator);
    // Inspection without a running powertrain retains its demonstration spin.
    case M::WaterPump: return SpinAt(Point(-1757, 633, -248), Aux ? Aux->WaterPump : DriveAngle * 12.0);
    case M::RadiatorFan: return SpinAt(Point(-1965, 574), Aux ? Aux->RadiatorFan : DriveAngle * 8.0, FVector::ForwardVector);
    case M::Blower: return SpinAt(Point(693.0, 500.0, -546.0), Aux ? Aux->Blower : DriveAngle * 7.0, FVector::UpVector);
    case M::Coolant: return SpinAt(Point(-1835.0, 616.0, -18.0), Aux ? Aux->CoolantPump : DriveAngle * 11.0, FVector::ForwardVector);
    default: return FTransform::Identity;
    }
}
}
