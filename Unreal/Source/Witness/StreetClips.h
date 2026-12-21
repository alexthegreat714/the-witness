#pragma once

// The data used in this project was obtained from mocap.cs.cmu.edu.
// The database was created with funding from NSF EIA-0196217.
// BVH conversion by Bruce Hahne. See ArtSource/RigLab/Movement/street.json.
namespace StreetClips
{
    enum EJoint
    {
        Pelvis, Spine, Chest, Neck, Head, Nose,
        LShoulder, LElbow, LWrist, LHand, RShoulder, RElbow, RWrist, RHand,
        LHip, LKnee, LAnkle, LToe, RHip, RKnee, RAnkle, RToe, JointCount
    };
    enum EKind { Idle, Talk, Task, Walk, Turn };
    struct FPoint { float X,Y,Z; };
    // Centimetres, +X forward, +Y right, +Z up. Joints include body sway.
    // Root motion is relative to frame 0. Angular units are radians.
    struct FPose
    {
        FPoint J[JointCount];
        float RootX,RootY,Yaw,Speed,TurnRate;
    };
    struct FClip { EKind Kind; const char* Name; int First,Count; };
    inline constexpr int Rate=24;
    // Quantized joints at 0.1 mm, trajectory at 1 mm and angles at .001 rad.
    struct FEncoded
    {
        short J[JointCount*3];
        short RootX,RootY,Yaw,Speed,TurnRate;
    };
    #include "StreetClipData.inl"
    inline constexpr int ClipCount=sizeof(Clips)/sizeof(Clips[0]);
    inline FPose Frame(int ClipIndex,int LocalFrame)
    {
        if(ClipIndex<0 || ClipIndex>=ClipCount)return {};
        const FClip& Clip=Clips[ClipIndex];
        const int N=LocalFrame<0?0:LocalFrame>=Clip.Count?Clip.Count-1:LocalFrame;
        const FEncoded& Key=Frames[Clip.First+N];
        FPose P;
        for(int I=0;I<JointCount;++I)
            P.J[I]={.01f*Key.J[3*I],.01f*Key.J[3*I+1],.01f*Key.J[3*I+2]};
        P.RootX=Key.RootX*.1f;
        P.RootY=Key.RootY*.1f;
        P.Yaw=Key.Yaw*.001f;
        P.Speed=Key.Speed*.1f;
        P.TurnRate=Key.TurnRate*.001f;
        return P;
    }
    inline FPose Sample(int ClipIndex,double Seconds)
    {
        if(ClipIndex<0 || ClipIndex>=ClipCount)return {};
        const double T=Seconds*Rate;
        if(!(T>0.))return Frame(ClipIndex,0);
        if(T>=Clips[ClipIndex].Count-1)return Frame(ClipIndex,Clips[ClipIndex].Count-1);
        const int N=int(T);
        FPose A=Frame(ClipIndex,N);
        const FPose B=Frame(ClipIndex,N+1);
        const float Alpha=float(T-N);
        auto Mix=[Alpha](float X,float Y){return X+(Y-X)*Alpha;};
        for(int I=0;I<JointCount;++I)
        {
            FPoint& U=A.J[I];
            const FPoint& V=B.J[I];
            U={Mix(U.X,V.X),Mix(U.Y,V.Y),Mix(U.Z,V.Z)};
        }
        A.RootX=Mix(A.RootX,B.RootX);
        A.RootY=Mix(A.RootY,B.RootY);
        A.Yaw=Mix(A.Yaw,B.Yaw);
        A.Speed=Mix(A.Speed,B.Speed);
        A.TurnRate=Mix(A.TurnRate,B.TurnRate);
        return A;
    }
}
