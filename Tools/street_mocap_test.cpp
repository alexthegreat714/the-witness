#include "StreetMatcher.h"
#include <cstdio>
#include <cmath>
#include <cassert>

using namespace StreetClips;

static float length(FPoint A,FPoint B)
{
    const float X=A.X-B.X,Y=A.Y-B.Y,Z=A.Z-B.Z;
    return std::sqrt(X*X+Y*Y+Z*Z);
}

int main()
{
    int Total=0;
    for(int C=0; C<ClipCount; ++C)
    {
        assert(Clips[C].First==Total);
        Total+=Clips[C].Count;
        assert(Frame(C,-1).J[Head].Z==Sample(C,-1.).J[Head].Z);
        assert(Frame(C,1000000).J[Head].Z==Sample(C,1000000.).J[Head].Z);
        for(int N=0;N<Clips[C].Count;N++)
        {
            FPose A=Frame(C,N),B=Frame(C,N+1),Half=Sample(C,(N+.5)/Rate);
            assert(A.J[Pelvis].Z>90.f && A.J[Pelvis].Z<112.f);
            assert(A.J[LShoulder].Y<A.J[RShoulder].Y);
            assert(std::abs(length(A.J[Head],A.J[Nose])-10.f)<.04f);
            assert(std::abs(Half.Speed-.5f*(A.Speed+B.Speed))<.001f);
            for(int J=0;J<JointCount;++J)
            {
                const FPoint M={.5f*(A.J[J].X+B.J[J].X),.5f*(A.J[J].Y+B.J[J].Y),
                                .5f*(A.J[J].Z+B.J[J].Z)};
                assert(length(M,Half.J[J])<.001f);
            }
        }
    }
    assert(Total==sizeof(Frames)/sizeof(Frames[0]));
    assert(Clips[4].Count==Clips[5].Count);
    FMatcher M;
    M.Reset(3,5.);
    FPose P=M.Tick(0.,Idle,0.f,0.f);
    float WorstStep=0.f,MaxRoot=0.f;
    int Transitions=0;
    auto Play=[&](EKind K,float V,float W,int Preferred,int Duration)
    {
        auto Start=P;
        for(int FrameNo=0;FrameNo<Duration*60;++FrameNo)
        {
            auto Previous=P;
            auto Before=M.ClipIndex;
            auto Time=M.Seconds;
            P=M.Tick(1./60.,K,V,W,Preferred);
            assert(Clips[M.ClipIndex].Kind==K);
            if(Preferred>=0)assert(M.ClipIndex==Preferred);
            if(Before!=M.ClipIndex || Time>M.Seconds)++Transitions;
            for(int J=0;J<JointCount;++J)
            {
                float D=length(P.J[J],Previous.J[J]);
                assert(std::isfinite(D));
                if(D>WorstStep)WorstStep=D;
            }
            const float DRoot=std::hypot(P.RootX-Previous.RootX,P.RootY-Previous.RootY);
            if(DRoot>MaxRoot)MaxRoot=DRoot;
            assert(std::abs(P.Yaw-Previous.Yaw)<.06f);
        }
        float Travel=std::hypot(P.RootX-Start.RootX,P.RootY-Start.RootY);
        std::printf("%s   %.2f cm  %.2f rad\n",Clips[M.ClipIndex].Name,Travel,P.Yaw-Start.Yaw);
        if(K==Walk)assert(std::abs(Travel-V*Duration)<.06f*V*Duration);
        if(K==Turn)assert(std::abs((P.Yaw-Start.Yaw)-Duration*W)<Duration*.15f);
    };
    Play(Idle,0,0,-1,24);
    Play(Walk,85,0,-1,14);
    Play(Walk,148,0,-1,16);
    Play(Turn,0,-1.2f,-1,7);
    Play(Turn,0,1.2f,-1,8);
    Play(Idle,0,0,0,3);
    Play(Talk,0,0,4,15);
    Play(Talk,0,0,5,15);
    Play(Task,0,0,6,8);
    Play(Task,0,0,7,8);
    Play(Task,0,0,8,8);
    std::printf("%d transitions. Largest joint / root step = %.2f cm / %.2f cm\n",
                Transitions,WorstStep,MaxRoot);
    assert(WorstStep<9.f && MaxRoot<5.f);
    assert(Transitions>=16 && Transitions<60);
    // Two residents of different origins can play the aligned two-person take.
    FMatcher A,B;
    A.Reset(1,2.5);
    B.Reset(11,1.);
    for(int N=0;N<1000;++N)
    {
        A.Tick(1./30.,Talk,0,0,4);
        B.Tick(1./30.,Talk,0,0,5);
        assert(A.ClipIndex==4 && B.ClipIndex==5 && A.Seconds==B.Seconds);
    }
    // Stress rapid interruptions. A zero-delta change may choose another
    // clip but must not move a single joint until game time advances.
    for(int N=0;N<200;++N)
    {
        EKind K=EKind(N%5);
        int Preferred=K==Talk?4:K==Task?6:-1;
        const FPose Before=M.Tick(0.,K,120.f,.9f,Preferred);
        for(int J=0;J<JointCount;++J)assert(length(Before.J[J],P.J[J])==0.f);
        for(int I=0;I<6;++I)
        {
            P=M.Tick(1./30.,K,120.f,.9f,Preferred);
            for(int J=0;J<JointCount;++J)assert(std::abs(P.J[J].Z)<225.f);
        }
    }
    std::printf("%d frames verified\n",Total);
}
