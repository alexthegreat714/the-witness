// A brief look up at an arrival. Inputs are relative to the feet, not the camera.
// An onlooker has to leave and come back before they can attract another look.
struct FPassingLook
{
    double Last=-1., Start=0., Release=0., Ready=0., Weight=0., Yaw=0., Pitch=0.;
    bool Inside=false;
    int Encounters=0;
    void Update(int Id,double Sec,double X,double Y,double Heading,double Height,bool Rider,bool Free)
    {
        if(Last<0. || Sec<Last || Sec-Last>.55)*this=FPassingLook{};
        Last=Sec;
        const double D2=X*X+Y*Y;
        const double Range=(Rider?475.:278.)+13.*((Id*13+7)%6);
        const double Angle=FMath::UnwindRadians(FMath::Atan2(Y,X)-Heading);
        const bool Visible=Free && D2>42.*42. && FMath::Abs(Angle)<1.34;
        if(D2>(Range+112.)*(Range+112.))Inside=false;
        if(Visible && !Inside && D2<Range*Range)
        {
            Inside=true;
            const int Key=(Id*31+Encounters++*43+17)%97;
            if(Sec>=Ready && (Rider || Key%5!=0))
            {
                Start=Sec+.09+.015*(Key%12);
                Release=Start+.51+.064*(Key%9)+(Rider?.18:0.);
                Ready=Release+5.+.45*(Key%11);
            }
        }
        if(!Visible || !Inside)Release=FMath::Min(Release,Sec);
        const auto Ramp=[](double X0)
        {
            const double T=FMath::Clamp(X0,0.,1.);
            return T*T*(3.-2.*T);
        };
        Weight=Ramp((Sec-Start)/.16)*Ramp((Release-Sec)/.29);
        if(Weight>0.)
        {
            Yaw=FMath::Clamp(.72*Angle,-.57,.57);
            Pitch=FMath::Clamp(FMath::Atan2(Height,FMath::Sqrt(D2)),-.23,.24);
        }
    }
};
FPassingLook BystanderLooks[PierCount+LaneCount];
