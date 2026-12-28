#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

// Offsets are relative to the authored shot. The documentary clock and any
// explicit pause belong to the controller, not to the drag or the easing.
struct FPearlTourCamera
{
    FKey Button;
    bool PanDrag=false;
    double ScrollRemaining=0.;
    FVector2D Pan=FVector2D::ZeroVector;
    double Yaw=0., Pitch=0., Zoom=1.;
    double ReturnTime=0.;

    bool Held() const { return Button.IsValid() || ScrollRemaining>0.; }

    void Press(FKey Key,bool PanInstead)
    {
        Button=Key;
        PanDrag=PanInstead;
        ScrollRemaining=0.;
        ReturnTime=0.;
    }

    void Move(FVector2D Delta,FVector2D Size,double ShotPitch)
    {
        if(PanDrag)
        {
            // Fractions of the viewport. Keep the subject within reach.
            Pan.X=FMath::Clamp(Pan.X+Delta.X/Size.X,-.44,.44);
            Pan.Y=FMath::Clamp(Pan.Y+Delta.Y/Size.Y,-.41,.41);
        }
        else
        {
            Yaw=FMath::UnwindDegrees(Yaw-Delta.X*.25);
            Pitch=FMath::Clamp(Pitch+Delta.Y*.23,-84.-ShotPitch,86.-ShotPitch);
        }
    }

    void Scroll(double Steps)
    {
        Zoom=FMath::Clamp(Zoom*FMath::Pow(1.11,Steps),.65,3.25);
        // The mouse wheel has no release event. While dragging, mouse-up
        // releases both controls without waiting for the wheel timeout.
        ScrollRemaining=Button.IsValid()?0.:.28;
        ReturnTime=0.;
    }

    void Release()
    {
        Button=FKey();
        ScrollRemaining=0.;
        PanDrag=false;
    }

    void EaseBack(double Dt)
    {
        if(ReturnTime>=.65 || Held()) return;
        auto Weight=[](double T)
        {
            const double X=FMath::Clamp(1.-T/.65,0.,1.);
            return X*X*(3.-2.*X);
        };
        const double Before=Weight(ReturnTime);
        ReturnTime+=Dt;
        const double Decay=Before>0.?Weight(ReturnTime)/Before:0.;
        Pan*=Decay;
        Yaw*=Decay;
        Pitch*=Decay;
        Zoom=1.+(Zoom-1.)*Decay;
    }
};
