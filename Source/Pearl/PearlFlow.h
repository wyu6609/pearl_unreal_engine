#pragma once

#include "CoreMinimal.h"
#include "PearlLesson.h"

// Documentary inset. Keep the battery on the left even when power reverses.
// All geometry is in the same logical canvas units as APearlHUD::DrawHUD.
template<class L, class B, class D>
inline void DrawPearlFlow(float W, float H, double T, bool Chinese, L& Label, B& Box, D& Line,
    const FPearlLesson* Live=nullptr)
{
    if (T < 11.3 || T >= 149. || H < 252.f) return;

    enum class EMark { Piston, Link, Crank, Gear, Motor, Pack, Converter, Wheel, Axle,
                       Pedal, Signal, Chip, Spring, Damper, Helm, Rack, Brake };
    struct FNode { EMark Mark; const TCHAR* English; const TCHAR* Simplified; };
    enum class ERoute { Chain, Join, Fork, Drive, Recover };
    enum class ETint { Mechanical, Electric, Control, Recovery };
    using M = EMark;
    using R = ERoute;
    using C = ETint;
    constexpr FNode Engine{M::Piston,TEXT("Engine"),TEXT("发动机")};
    constexpr FNode Crank{M::Crank,TEXT("Crankshaft"),TEXT("曲轴")};
    constexpr FNode Planets{M::Gear,TEXT("Planet gears"),TEXT("行星齿轮")};
    constexpr FNode Sun{M::Gear,TEXT("Sun gear"),TEXT("太阳轮")};
    constexpr FNode MG1{M::Motor,TEXT("MG1"),TEXT("MG1")};
    constexpr FNode MG2{M::Motor,TEXT("MG2"),TEXT("MG2")};
    constexpr FNode Pack{M::Pack,TEXT("Battery"),TEXT("动力电池")};
    constexpr FNode Inverter{M::Converter,TEXT("Inverter"),TEXT("逆变器")};
    constexpr FNode Rear{M::Motor,TEXT("Rear motor"),TEXT("后电机")};
    constexpr FNode FrontWheels{M::Wheel,TEXT("Front wheels"),TEXT("前轮")};
    constexpr FNode Motion{M::Wheel,TEXT("Wheel travel"),TEXT("车轮跳动")};
    constexpr FNode Spring{M::Spring,TEXT("Coil spring"),TEXT("螺旋弹簧")};
    constexpr FNode Damper{M::Damper,TEXT("Damper"),TEXT("减振器")};
    constexpr FNode Shaft{M::Link,TEXT("Shaft"),TEXT("转向轴")};
    constexpr FNode Pinion{M::Gear,TEXT("Pinion"),TEXT("小齿轮")};
    constexpr FNode Rack{M::Rack,TEXT("Rack"),TEXT("转向齿条")};
    constexpr FNode BrakeECU{M::Chip,TEXT("Brake ECU"),TEXT("制动控制器")};
    constexpr FNode Hydraulic{M::Brake,TEXT("Hydraulics"),TEXT("液压制动")};
    struct FShot
    {
        double Until;
        ERoute Route;
        ETint Tint;
        const TCHAR* English;
        const TCHAR* Simplified;
        FNode First, Second, Third;
    };
    // Exclusive end times match the camera and drive states in APearlController::Tour.
    // Join combines the first two nodes. Fork sends the first to the other two.
    static constexpr FShot Shots[] = {
        {18.,R::Chain,C::Mechanical,TEXT("From piston travel to rotation"),TEXT("活塞上下运动，带动曲轴旋转"),
            {M::Piston,TEXT("Piston"),TEXT("活塞")},{M::Link,TEXT("Connecting rod"),TEXT("连杆")},Crank},
        {24.5,R::Chain,C::Mechanical,TEXT("What turns the planet gears?"),TEXT("什么带动行星齿轮？"),
            Crank,{M::Crank,TEXT("Carrier"),TEXT("行星架")},Planets},
        {29.5,R::Chain,C::Mechanical,TEXT("The generator connection"),TEXT("行星齿轮如何连接发电机"),
            Planets,Sun,MG1},
        {38.,R::Chain,C::Control,TEXT("Speed control at steady road speed"),TEXT("车速不变，调节发动机转速"),
            MG1,Sun,{M::Piston,TEXT("Engine rpm"),TEXT("发动机转速")}},
        {44.,R::Chain,C::Electric,TEXT("Under the rear seat"),TEXT("后座下方的电池组"),
            {M::Pack,TEXT("70 cells"),TEXT("70 个电芯")},Pack,{M::Signal,TEXT("DC output"),TEXT("直流输出")}},
        {47.1,R::Drive,C::Electric,TEXT("Along the orange cables"),TEXT("电流沿橙色高压电缆传输"),Pack,Inverter,MG2},
        {51.5,R::Drive,C::Electric,TEXT("Direct to alternating current"),TEXT("直流电转换为交流电"),Pack,Inverter,MG2},
        {57.,R::Drive,C::Electric,TEXT("Front drive with the engine off"),TEXT("发动机停转，前电机驱动"),Pack,Inverter,MG2},
        {59.75,R::Chain,C::Control,TEXT("Driver torque request"),TEXT("油门信号传递扭矩需求"),
            {M::Pedal,TEXT("Pedal"),TEXT("油门踏板")},{M::Signal,TEXT("VPA + VPA2"),TEXT("VPA + VPA2")},
            {M::Chip,TEXT("Hybrid ECU"),TEXT("混动控制器")}},
        {64.,R::Join,C::Mechanical,TEXT("Two sources of front torque"),TEXT("发动机和电机共同驱动前轮"),
            Engine,MG2,{M::Axle,TEXT("Front axle"),TEXT("前轴")}},
        {70.,R::Chain,C::Electric,TEXT("Rear assist on demand"),TEXT("后电机按需提供助力"),
            Inverter,Rear,{M::Axle,TEXT("Rear axle"),TEXT("后轴")}},
        {77.,R::Chain,C::Mechanical,TEXT("Lower speed, more wheel torque"),TEXT("降低转速，增加车轮扭矩"),
            Rear,{M::Gear,TEXT("Reduction"),TEXT("减速齿轮")},{M::Wheel,TEXT("Rear wheels"),TEXT("后轮")}},
        {81.5,R::Fork,C::Mechanical,TEXT("How the chassis handles a bump"),TEXT("车轮遇到起伏路面"),Motion,Spring,Damper},
        {86.5,R::Fork,C::Mechanical,TEXT("Front spring surrounds the strut"),TEXT("前弹簧环绕减振支柱"),Motion,Spring,Damper},
        {95.,R::Fork,C::Mechanical,TEXT("Rear spring and damper sit apart"),TEXT("后弹簧和减振器分开安装"),Motion,Spring,Damper},
        {100.,R::Chain,C::Mechanical,TEXT("Steering input"),TEXT("从方向盘到转向轴"),
            {M::Helm,TEXT("Steering wheel"),TEXT("方向盘")},{M::Link,TEXT("Column"),TEXT("转向柱")},Shaft},
        {106.4,R::Chain,C::Mechanical,TEXT("Rotation through the joints"),TEXT("万向节改变传动角度"),
            Shaft,{M::Crank,TEXT("U-joints"),TEXT("万向节")},Pinion},
        {108.,R::Join,C::Mechanical,TEXT("Electric steering assist"),TEXT("电动助力转向"),
            Pinion,{M::Motor,TEXT("EPS motor"),TEXT("助力电机")},Rack},
        {112.,R::Chain,C::Mechanical,TEXT("Rack travel turns the wheels"),TEXT("齿条横移，前轮转向"),
            Rack,{M::Link,TEXT("Tie rods"),TEXT("横拉杆")},FrontWheels},
        {118.,R::Chain,C::Control,TEXT("Measuring brake demand"),TEXT("测量制动踏板行程"),
            {M::Pedal,TEXT("Pedal"),TEXT("制动踏板")},{M::Signal,TEXT("Travel sensor"),TEXT("行程传感器")},BrakeECU},
        {123.,R::Fork,C::Control,TEXT("Blending two braking forces"),TEXT("协调两种制动力"),
            BrakeECU,Hydraulic,{M::Motor,TEXT("Regeneration"),TEXT("再生制动")}},
        {127.,R::Chain,C::Mechanical,TEXT("Friction converts motion to heat"),TEXT("摩擦将动能转化为热能"),
            Hydraulic,{M::Brake,TEXT("Pads"),TEXT("制动片")},{M::Wheel,TEXT("Disc"),TEXT("制动盘")}},
        {130.,R::Chain,C::Recovery,TEXT("The wheels now drive MG2"),TEXT("前轮带动 MG2 发电"),FrontWheels,MG2,Inverter},
        {143.5,R::Recover,C::Recovery,TEXT("Power flows back to the battery"),TEXT("电能回流至电池"),Pack,Inverter,MG2},
        {149.,R::Drive,C::Electric,TEXT("Recovered energy helps the next start"),TEXT("回收的电能帮助车辆再次起步"),Pack,Inverter,MG2}
    };
    const FShot* Shot = Shots;
    while (T >= Shot->Until) ++Shot;

    // The high rear shock and far battery corner occupy the upper right.
    const bool LeftPanel=(T>=64. && T<70.) || (T>=86.5 && T<95.);
    const float X = LeftPanel ? 32.f : W-383.f, Y = 93.f;
    const float Alpha = FMath::Clamp(float(FMath::Min(T-11.3,149.-T)*4.),0.f,1.f);
    const FLinearColor White(.93f,.97f,1.f,Alpha), Rail(.27f,.42f,.53f,.75f*Alpha);
    const FLinearColor Blue(.18f,.82f,.95f,Alpha), Green(.31f,1.f,.49f,Alpha);
    const FLinearColor Amber(1.f,.59f,.21f,Alpha), Signal(.55f,.68f,1.f,Alpha);
    const FLinearColor Accent = Shot->Tint == C::Recovery ? Green : Shot->Tint == C::Electric ? Blue :
        Shot->Tint == C::Control ? Signal : Amber;
    Box(X,Y,351,159,FLinearColor(.004f,.011f,.019f,.87f*Alpha));
    Box(X+16,Y+20,18,2,Accent);
    Label(X+43,Y+11,Chinese ? Shot->Simplified : Shot->English,12,White,true,false);
    Line(X+16,Y+39,X+335,Y+39,Rail,1);

    // A shared set of miniature line drawings keeps the nodes recognizable
    // as they move between the three-column and two-branch arrangements.
    auto Node = [&](float U, float V, const FNode& Part, FLinearColor Color, bool Side=false)
    {
        const float A=X+U, B0=Y+V;
        auto Pen = [&](float X0,float Y0,float X1,float Y1)
        {
            Line(A+X0,B0+Y0,A+X1,B0+Y1,Color,1.8f);
        };
        auto Ring = [&](float Dx,float Dy,float Radius,FLinearColor Ink)
        {
            const int32 N=Radius>10.f ? 24 : 12;
            float Px=Dx+Radius, Py=Dy;
            for (int32 I=1; I<=N; ++I)
            {
                const float Angle=2.f*UE_PI*I/N;
                const float Qx=Dx+Radius*FMath::Cos(Angle), Qy=Dy+Radius*FMath::Sin(Angle);
                Line(A+Px,B0+Py,A+Qx,B0+Qy,Ink,1.45f);
                Px=Qx; Py=Qy;
            }
        };
        auto Rect = [&](float Dx,float Dy)
        {
            Pen(-Dx,-Dy,Dx,-Dy); Pen(Dx,-Dy,Dx,Dy); Pen(Dx,Dy,-Dx,Dy); Pen(-Dx,Dy,-Dx,-Dy);
        };
        Ring(0,0,Side ? 18.f : 22.f,Rail);
        switch (Part.Mark)
        {
        case M::Piston:
            Pen(-8,-9,8,-9); Pen(-8,-6,8,-6); Pen(-8,-9,-8,0); Pen(8,-9,8,0);
            Pen(-8,0,8,0); Pen(0,0,4,7); Ring(5,9,2,Color); break;
        case M::Link:
            Ring(-6,6,4,Color); Ring(7,-7,3,Color); Pen(-4,2,4,-6); Pen(-2,4,6,-4); break;
        case M::Crank:
            Pen(-11,3,-5,3); Pen(-5,3,-5,-5); Pen(-5,-5,5,-5); Pen(5,-5,5,3); Pen(5,3,11,3);
            Ring(0,-5,2,Color); break;
        case M::Gear:
            Ring(0,0,8,Color); Ring(0,0,3,Color);
            for (int32 I=0; I<8; ++I)
            {
                const float Dx=FMath::Cos(I*UE_PI/4.f), Dy=FMath::Sin(I*UE_PI/4.f);
                Pen(8*Dx,8*Dy,11*Dx,11*Dy);
            }
            break;
        case M::Motor:
            Ring(0,0,10,Color); Pen(-4,4,-4,-4); Pen(-4,-4,0,1); Pen(0,1,4,-4); Pen(4,-4,4,4); break;
        case M::Pack:
            Rect(10,6); Pen(12,-2,12,2);
            for (int32 I=-1; I<=1; ++I) Box(A+5*I-1.5f,B0-3,3,6,Color);
            break;
        case M::Converter:
            Rect(10,9); Pen(-10,9,10,-9); Pen(-7,-5,-1,-5); Pen(-7,-2,-4,-2);
            Pen(0,5,3,3); Pen(3,3,5,5); Pen(5,5,8,3); break;
        case M::Wheel:
        case M::Helm:
            Ring(0,0,10,Color); Ring(0,0,3,Color);
            Pen(-10,-2,-3,0); Pen(10,-2,3,0); Pen(0,3,0,10);
            if (Part.Mark==M::Wheel) Pen(0,-3,0,-10);
            break;
        case M::Axle:
            Pen(-8,0,8,0); Ring(0,0,4,Color); Box(A-11,B0-7,4,14,Color); Box(A+7,B0-7,4,14,Color); break;
        case M::Pedal:
            Pen(-10,9,10,9); Pen(-5,9,3,-10); Pen(-2,9,6,-10); Pen(3,-10,6,-10); break;
        case M::Signal:
            Pen(-11,6,-6,6); Pen(-6,6,-6,-6); Pen(-6,-6,0,-6); Pen(0,-6,0,6);
            Pen(0,6,6,6); Pen(6,6,6,-6); Pen(6,-6,11,-6); break;
        case M::Chip:
            Rect(7,7); Rect(3,3);
            for (int32 I=-4; I<=4; I+=4)
            {
                Pen(I,-11,I,-7); Pen(I,7,I,11); Pen(-11,I,-7,I); Pen(7,I,11,I);
            }
            break;
        case M::Spring:
            for (int32 I=-9; I<=3; I+=6) { Pen(-6,I,6,I+3); Pen(6,I+3,-6,I+6); }
            break;
        case M::Damper:
            Rect(4,6); Pen(0,-11,0,-6); Pen(0,6,0,11); Pen(-4,-2,4,-2); break;
        case M::Rack:
            Pen(-11,1,11,1); Pen(-11,5,11,5);
            for (int32 I=-8; I<=8; I+=4) Pen(I,1,I,-3);
            break;
        case M::Brake:
            Ring(0,0,9,Color); Ring(0,0,3,Color); Box(A+5,B0-6,6,12,Color); break;
        }
        Label(Side ? A+27 : A,Side ? B0-9 : B0+30,Chinese ? Part.Simplified : Part.English,
            Chinese ? 12.f : 11.f,White,true,!Side);
    };

    // Editorial time chooses the subject. The drive state supplies movement.
    // Control and suspension links are descriptive, so do not imply measured
    // power with traveling dots when a shot only shows their connectivity.
    auto Trace = [&](float U,float V,float EndX,float EndY,FLinearColor Color,float Phase,bool Secondary=false)
    {
        const float Dx=EndX-U, Dy=EndY-V;
        const float Scale=FMath::InvSqrt(Dx*Dx+Dy*Dy);
        const float Nx=Dx*Scale, Ny=Dy*Scale;
        Line(X+U,Y+V,X+EndX,Y+EndY,Rail,1.5f);
        double Progress=0.;
        bool Pulsing=false;
        if (Live)
        {
            const auto& HState=Live->Hybrid;
            const bool Back=Shot->Route==R::Recover;
            if (Back || Shot->Route==R::Drive)
            {
                // Upper-level label order is fixed. DC and AC can differ in
                // hybrid operation, so qualify each leg independently.
                const double Kw=Secondary ? HState.MG2Kw : HState.BatteryKw;
                if ((Back ? -Kw : Kw)<=.05) return;
                Progress=(Secondary ? Live->MG2Phase : Live->FlowPhase)*(Back ? -1. : 1.);
                Pulsing=true;
            }
            else if ((Shot->First.Mark==M::Motor && Shot->Tint==C::Mechanical) ||
                     Shot->First.Mark==M::Converter)
            {
                if (!Live->ShowRearFlow(0.)) return;
                Progress=Live->RearPhase;
                Pulsing=true;
            }
            else if (Shot->Tint==C::Recovery)
            {
                if (!Live->Recovering) return;
                Progress=-Live->MG2Phase;
                Pulsing=true;
            }
            else if (Shot->First.Mark==M::Piston || Shot->First.Mark==M::Crank ||
                     Shot->First.Mark==M::Gear || Shot->First.Mark==M::Pack)
            {
                if (Shot->First.Mark==M::Pack)
                {
                    if (HState.BatteryKw<=.05) return;
                    Progress=Live->FlowPhase;
                }
                else if (Secondary && Shot->Route==R::Join)
                {
                    if (HState.MG2Kw<=.05) return;
                    Progress=Live->MG2Phase;
                }
                else
                {
                    if (HState.EngineKw<=.05 || (Shot->First.Mark==M::Gear && HState.MG1Kw>=-.05)) return;
                    Progress=Live->Crank/UE_DOUBLE_PI;
                }
                Pulsing=true;
            }
            else if (Shot->First.Mark==M::Brake || (Shot->Route==R::Fork && Shot->Tint==C::Control))
            {
                if (Secondary ? !Live->Recovering : HState.FrictionKw<=.05) return;
                Progress=Secondary ? -Live->MG2Phase : Live->Road/UE_DOUBLE_PI;
                Pulsing=true;
            }
        }
        for (int32 I=-1; I<=1; I+=2)
            Line(X+EndX,Y+EndY,X+EndX-6*Nx+4*I*Ny,Y+EndY-6*Ny-4*I*Nx,Color,1.8f);
        if (!Pulsing) return;
        const float P=float(Progress+Phase-FMath::FloorToDouble(Progress+Phase));
        const float A=X+U+P*Dx, B0=Y+V+P*Dy;
        Line(A-8*Nx,B0-8*Ny,A,B0,Color,2.4f);
        Box(A-3,B0-2,6,4,Color); Box(A-2,B0-3,4,6,Color);
        Box(A-1,B0-1,2,2,White);
    };
    if (Shot->Route==R::Join)
    {
        Node(36,71,Shot->First,Amber,true);
        Node(36,126,Shot->Second,Blue,true);
        Node(283,91,Shot->Third,Accent);
        Trace(154,71,255,84,Amber,0);
        Trace(154,126,255,100,Blue,0,true);
    }
    else if (Shot->Route==R::Fork)
    {
        const FLinearColor Other=Shot->Tint==C::Control ? Green : Blue;
        Node(57,91,Shot->First,Accent);
        Node(188,71,Shot->Second,Amber,true);
        Node(188,126,Shot->Third,Other,true);
        Trace(85,84,164,71,Amber,0);
        Trace(85,100,164,126,Other,0,true);
    }
    else
    {
        const bool Reverse=Shot->Route==R::Recover;
        Node(58,86,Shot->First,Accent);
        Node(175,86,Shot->Second,Accent);
        Node(292,86,Shot->Third,Accent);
        if (Reverse || Shot->Route==R::Drive)
        {
            Label(X+116,Y+57,Chinese ? TEXT("直流") : TEXT("DC"),10,Accent,true,true);
            Label(X+234,Y+57,Chinese ? TEXT("交流") : TEXT("AC"),10,Accent,true,true);
        }
        Trace(Reverse ? 148 : 85,86,Reverse ? 85 : 148,86,Accent,Reverse ? .5f : 0.f);
        Trace(Reverse ? 265 : 202,86,Reverse ? 202 : 265,86,Accent,Reverse ? 0.f : .5f,true);
    }
}
