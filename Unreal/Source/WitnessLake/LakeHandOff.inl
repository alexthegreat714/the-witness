// Counter movements share an exact contact interval. Outside it the
// supporting hand arrives first and leaves last. No timers on worker threads.
namespace LakeHandOff
{
    struct Motion
    {
        double Reach,Close,Outward,Forward,Up;
        float Follow;
    };

    inline Motion Sample(int Kind,int Stock,int Hand,double Reach,double Close)
    {
        const bool Support=((Kind+Stock)&1)==Hand;
        const double Bias=Support?.62:-.58;
        // Monotone remapping keeps the original zero-velocity endpoints.
        const double A=Reach+Bias*Reach*(1.-Reach);
        const double Fingers=Close+Bias*.57*Close*(1.-Close);
        const double Arc=A*(1.-A);
        // Clear the rim sideways before lowering the wrist. A fish sits
        // on a raised cutting board with room for a wider supporting arc.
        const double Out=(Support?14.:9.)+(Stock==0?3.:0.);
        // Keep a little flexion while the weight comes off the fingers.
        // This drives the existing damped arm controls, independent of IK.
        const float Follow=float(4.*Arc*(Support?.205:.135));
        return {A,Fingers,Out*Arc,(Support?1.:5.)*Arc,(Support?36.:29.)*Arc,Follow};
    }
}
