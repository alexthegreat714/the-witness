#pragma once
namespace LakeRescue
{
    // The original action is still interrupted by movement. Leave enough
    // time after contact for the trailing hand and planted foot to return.
    inline constexpr float RecoverySeconds=1.99f;
    inline constexpr float HoldStart=.595f,HoldEnd=1.025f;
    inline float ReturnAt(float Elapsed){return FMath::SmoothStep(HoldStart,HoldEnd,Elapsed);}
}
namespace LakeSpill
{
    inline float Drift(float Time)
    {
        return .25f*FMath::SmoothStep(.12f,1.08f,Time)+.75f*FMath::SmoothStep(1.08f,3.92f,Time);
    }
    inline float Slide(float Time){return FMath::SmoothStep(4.45f,5.8f,Time);}
    inline FTransform Basket(float Slip)
    {
        return FTransform(FRotator(0,11.-9.*Slip,0),FVector(12.+2.*Slip,18.+17.*Slip,0),FVector(.79));
    }
    inline FTransform Fish(float Slip)
    {
        return FTransform(FRotator(0,3.*Slip,0),FVector(52.,36.+20.*Slip,0));
    }
}
