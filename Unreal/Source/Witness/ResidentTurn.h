#pragma once
#include <algorithm>
#include <cmath>

// Radians, seconds and bind-space centimetres. Each actor owns its own state.
// The route owns translation. A turn can redirect the gaze immediately, but
// must finish transferring weight before committing another support foot.
struct FResidentTurn
{
    double Yaw=0, Head=0, Ribs=0, Eye=0, Rate=0, ClipRate=0;
    double Left=0, Right=0, Shift=0, Drop=0, Swing=0, PlantX=0, PlantY=0;
    double Start=0, Arc=0, Elapsed=0, Length=0, Prepare=0, Tail=0;
    int Foot=0, Count=0;
    bool Ready=false;
    static double Wrap(double A){return std::remainder(A,6.283185307179586);}
    static double Ramp(double T){T=std::clamp(T,0.,1.);return T*T*(3.-2.*T);}
    static double Vary(int Id,int Sequence)
    {
        unsigned H=(unsigned(Id)+17u)*2654435761u+(unsigned(Sequence)+71u)*2246822519u;
        H^=H>>16; H*=0x7feb352du; H^=H>>15;
        return (H&65535u)/65535.;
    }
    void Reset(double Initial){*this=FResidentTurn{};Ready=true;Yaw=Initial;}
    void Advance(int Id,double Target,double Delta,bool Travel)
    {
        if(!Ready)Reset(Target);
        if(Delta<=0.)return;
        const double Span=std::min(Delta,.15);
        const double Initial=Yaw;
        const int Steps=int(std::ceil(Span*120.));
        const double Dt=Span/Steps;
        const double Tempo=.90+.20*Vary(Id,0);
        for(int I=0;I<Steps;++I)
        {
            double Gap=Wrap(Target-Yaw);
            if(std::abs(Gap)>3.04 && std::abs(Arc)>.1)Gap=std::copysign(std::abs(Gap),Arc);
            const double A=std::abs(Gap);
            const double Gate=Travel?.034:.31+.10*Vary(Id,1);
            Tail=std::max(0.,Tail-Dt);
            if(Length<=0. && A>Gate)
            {
                Start=Yaw;
                const double MaxArc=(Travel?1.25:1.02)+.22*Vary(Id,Count+7);
                const int Parts=int(std::ceil(A/MaxArc));
                Arc=Gap/(Parts==1?1.:Parts-.19);
                const bool Continue=Tail>0. && Foot;
                // +Y is anatomical right. Step out with the inside foot,
                // transferring weight to the other sandal first.
                Foot=Continue?-Foot:(Gap>0.?-1:1);
                const double Variation=Vary(Id,Count+12);
                Prepare=Continue?.020+.029*Variation:Travel?.085+.060*Variation:.13+.080*Variation;
                // Let small course corrections flow through the walking stride.
                if(Travel && A<.46)Prepare=0.;
                Length=Prepare+Tempo*((Travel?.095:.16)+std::abs(Arc)*.149+.041*Variation+
                    (Travel?.062:.031)*Ramp((std::abs(Arc)-.32)/.57));
                Elapsed=0.;
                ++Count;
            }
            const double Prev=Yaw;
            if(Length>0.)
            {
                Elapsed+=Dt;
                // A glance that ends before unloading a foot never becomes a pivot.
                if(Elapsed<Prepare && (A<Gate*.52 || Gap*Arc<0.))
                {
                    Length=0.; Arc=0.; Tail=0.;
                    // A cancelled step never raises a foot. Release the early
                    // load below instead of leaving a permanent lean.
                }
                else
                {
                    const double Phase=std::clamp((Elapsed-Prepare)/(Length-Prepare),0.,1.);
                    const double Weight=Ramp(Phase/.43)*(1.-Ramp((Phase-.48)/.52));
                    const double Drive=Ramp(Phase);
                    Yaw=Start+Arc*Drive;
                    const double Amount=Ramp(std::abs(Arc)/.78);
                    const double Load=Amount*Ramp(Elapsed/(Prepare+.046))*(1.-Ramp((Phase-.56)/.44));
                    Left=Foot>0?3.35*Weight*Amount:0.;
                    Right=Foot<0?3.35*Weight*Amount:0.;
                    Shift=Foot*Load*1.85;
                    Drop=Load*1.12;
                    // Counter the planted ankle's circular travel. The shoe
                    // shader has one shared stride axis. Resolve the residual
                    // in the root frame, then let go as the other foot lands.
                    const double Hold=1.-Ramp((Phase-.39)/.61);
                    const double C=std::cos(Arc*Drive)-1.,S=std::sin(Arc*Drive);
                    const double Forward=(7.*C+12.*S)*Hold;
                    Swing=Forward*.67;
                    PlantX=Foot*(Forward-Swing);
                    PlantY=Foot*(12.*C-7.*S)*Hold;
                    if(Elapsed>=Length)
                    {
                        Length=0.;
                        Tail=.15;
                    }
                }
            }
            if(Length<=0. && Arc==0.)
            {
                const double Release=std::exp(-21.*Dt);
                Shift*=Release; Drop*=Release;
                if(std::abs(Shift)<1.e-5)Shift=Drop=0.;
            }
            const double Motion=Yaw-Prev;
            // Inertial compensation keeps the gaze on its target as the pelvis catches up.
            const double Lead=std::clamp(Gap*.9,-.88,.88);
            const double RibGoal=std::clamp(Gap*.41,-.34,.34);
            Eye+=(std::clamp(Lead-Head,-.102,.102)-Eye)*(1.-std::exp(-36.*Dt));
            Head+=std::clamp((Lead-Head)*(1.-std::exp(-14.*Dt))-.80*Motion,-5.1*Dt,5.1*Dt);
            Ribs+=std::clamp((RibGoal-Ribs)*(1.-std::exp(-8.5*Dt))-.43*Motion,-2.7*Dt,2.7*Dt);
            if(std::abs(Arc)>.28 && std::abs(Motion)>.74*Dt)ClipRate=std::clamp(Motion/Dt,-3.,3.);
            if(Length<=0. && Tail<=0.)ClipRate=0.;
        }
        Rate=(Yaw-Initial)/Span;
    }
};
