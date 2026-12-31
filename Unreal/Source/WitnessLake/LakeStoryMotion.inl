#pragma once

// Body-space transfers shared by the two opening chapters. Camera movement
// must never swing a carried person or a load through the player's torso.
namespace LakeStoryMotion
{
    inline float Ease(float T) { return FMath::SmoothStep(0.f,1.f,T); }

    inline FTransform Frame(ALakeWalker& Walker)
    {
        const double Yaw=Walker.bSeated?Walker.GetControlRotation().Yaw:Walker.CarryYaw();
        return FTransform(FRotator(0,Yaw,0),Walker.GetActorLocation());
    }

    inline FTransform Transfer(const FTransform& From,const FTransform& To,float T,float Lift)
    {
        const float A=Ease(T);
        FTransform Out;
        Out.Blend(From,To,A);
        Out.AddToTranslation(FVector(0,0,Lift*4*A*(1-A)));
        return Out;
    }

    inline void Support(ALakeWalker& Walker,const FVector& Centre,float Span,float Weight)
    {
        const FTransform Body=Frame(Walker);
        FVector Local=Body.InverseTransformPosition(Centre);
        // Slide out of the grip as a load passes beyond the player's reach.
        Local.X=FMath::Clamp(Local.X,34.,53.);
        Local.Y=FMath::Clamp(Local.Y,-8.,8.);
        Local.Z=FMath::Clamp(Local.Z,-9.,25.);
        const FVector Side(0,Span,0);
        Walker.GuideHands(Body.TransformPosition(Local-Side),Body.TransformPosition(Local+Side),Weight);
    }

    inline FTransform Litter(const FVector& Centre,const FVector& Along)
    {
        return FTransform(FRotationMatrix::MakeFromYZ(FVector::UpVector,Along).ToQuat(),Centre);
    }

    inline FTransform Cradle(ALakeWalker& Walker)
    {
        const FTransform Body=Frame(Walker);
        return Litter(Body.TransformPosition({43,0,22}),Body.TransformVector({0,1,.12}));
    }

    inline void Bear(ALakeWalker& Walker,FLakePerson& Person,const FTransform& Pose,float Weight)
    {
        Person.Lie(Pose.GetLocation(),Pose.GetUnitAxis(EAxis::Z),Pose.GetUnitAxis(EAxis::Y));
        if(Weight>0)Support(Walker,Pose.GetLocation()-FVector(0,0,10),24,Weight);
    }
}
