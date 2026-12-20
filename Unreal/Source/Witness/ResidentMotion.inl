// One performance clock per person. All six mesh sections, including the
// swappable dialogue face, receive the same head pivot in mesh-local space.
    struct FResidentMotion
    {
        FRandomStream Dice;
        double Last=-1, Phase=0, Breath=0, Blink=-1, NextBlink=0;
        double Elapsed=0, Length=1, Rest=0, Reach=0, Weight=.24;
        double EyeX=0,EyeY=0,NextFixation=0,FocusX=0,FocusY=0,Brow=0,Smile=0,Tone=0;
        double Glance=0, Dip=0, AimYaw=0, AimPitch=0, NextLook=0;
        int Action=-1, Number=0;
        bool Glancing=false;
        void Pick(bool Worker, bool Talking)
        {
            // Half reach, hold while considering, return, and a longer working stroke.
            int Next=Dice.RandRange(0,3);
            if(Next==Action)Next=(Next+Dice.RandRange(1,3))%4;
            Action=Next;
            ++Number;
            const double Tempo=Worker?.86:Talking?.79:1.;
            Length=Tempo*Dice.FRandRange(1.75f,4.1f);
            Reach=(Next==0?2.25:Next==1?3.4:Next==2?-2.55:5.6)*Dice.FRandRange(.76f,1.12f);
            if(Worker)Reach=FMath::Abs(Reach)+.95;
            Rest=Worker?Dice.FRandRange(.65f,3.1f):Talking?Dice.FRandRange(.65f,2.4f):Dice.FRandRange(2.3f,7.4f);
            Elapsed=0;
        }
    };
    static constexpr int PierCount=UE_ARRAY_COUNT(Shore::Bodies);
    static constexpr int LaneCount=UE_ARRAY_COUNT(Banks::People);
    static constexpr int StreetBase=PierCount+LaneCount+UE_ARRAY_COUNT(West::Actors);
    FResidentMotion Moves[StreetBase+2*Banks::StreetCount];

    template<typename TParts>
    void PerformResident(const TParts& Parts,int Id,int Model,double Sec,float Dt,
                         double Pace,bool Speaking=false,float Accent=0,bool Quiet=false,
                         int SpeechScene=-1,int SpeechLine=-1,float LocalSeconds=0)
    {
        // Average spine(141) including the baked terrain height from villagers.py.
        static const FVector Pivot[]={
            {448.1206,-281.8201,144.9432},{624.0897,-167.3100,141.0679},
            {50.2597,203.1864,134.8381},{1335.9242,-202.7056,143.3417},
            {1675.7809,106.5807,135.6952},{1617.5716,277.1858,136.4406},
            {1804.3397,-264.4930,100.5062}};
        static constexpr double Scale[]={1.015,1.014,.968,1.045,1.009,.975,.975};
        static_assert(UE_ARRAY_COUNT(Pivot)==PierCount);
        FResidentMotion& M=Moves[Id];
        const bool Work=Model==3 || Model==6;
        const bool Speaker=Model==0 || Model==4;
        const bool Fresh=M.Last<0 || Sec<M.Last;
        if(Fresh)
        {
            M.Dice.Initialize(85211+Id*719+(Test?0:FMath::RandRange(0,32000)));
            M.Phase=M.Dice.FRandRange(-3.14f,3.14f);
            M.Breath=M.Dice.FRandRange(0.f,6.28f);
            M.Pick(Work,Speaking);
            M.Elapsed=M.Dice.FRandRange(0.f,float(M.Length+M.Rest));
            M.NextBlink=Sec+M.Dice.FRandRange(.71f,5.12f);
            M.NextLook=Sec+M.Dice.FRandRange(.24f,2.96f);
        }
        // Advance the hand pose by the integrated ease curve. Vary arc, direction,
        // hold and follow-through independently of walking speed and head gaze.
        const double Step=FMath::Clamp(double(Dt),0.,.10);
        M.Last=Sec;
        const auto Ease=[](double T){ T=FMath::Clamp(T,0.,1.);return T*T*(3.-2.*T); };
        const double InMotion=FMath::Clamp(Pace,0.,1.);
        const double Before=M.Elapsed/M.Length;
        M.Elapsed+=Step*(Speaking?1.15:.95)*(1.-.72*InMotion);
        const double After=M.Elapsed/M.Length;
        const auto Curve=[&](double T)
        {
            if(M.Action==1)return .53*Ease(T/.40)+.47*Ease((T-.59)/.41);
            if(M.Action==2)return 1.16*Ease(T/.66)-.16*Ease((T-.66)/.34);
            return Ease(T);
        };
        M.Phase+=M.Reach*(Curve(After)-Curve(Before));
        if(M.Elapsed>=M.Length+M.Rest || (Speaking && M.Elapsed>M.Length+1.2))M.Pick(Work,Speaking);
        M.Breath+=Step*(1.19+.055*(Id%7)+.11*FMath::Cos(M.Breath*.67)+.26*InMotion);
        const double Breathing=FMath::Sin(M.Breath);
        const double Stroke=FMath::Sin(UE_DOUBLE_PI*FMath::Min(1.,M.Elapsed/M.Length));
        const double Strength=Quiet?.05:Work?.88:Speaking?.84:Speaker?.68:.57;
        const double Target=(.23+.77*Stroke)*Strength*(1.-.72*InMotion)+.12*Accent;
        M.Weight+=(Target-M.Weight)*(1.-FMath::Exp(-Step*4.3));
        const double A=M.Phase+.045*Breathing;
        const double S=M.Weight*FMath::Sin(A),C=M.Weight*FMath::Cos(A);
        const double D=M.Weight*FMath::Sin(2.*A),E=M.Weight*FMath::Cos(2.*A);
        // The neck moves with the shoulders. Use exactly the pose basis used to
        // bake the upper chest, in the same rotated space as the face and hands.
        const double Offset=Model*1.71;
        const double Forward=(Work?3.2:.9)*Scale[Model]*55./61.*
            (S*FMath::Cos(Offset)+C*FMath::Sin(Offset)+.18*(D*FMath::Cos(2*Offset-.52)+E*FMath::Sin(2*Offset-.52)));
        const double Side=Scale[Model]*91./95.*(1.42*(S*FMath::Cos(Offset-.6)+C*FMath::Sin(Offset-.6))
            +.54*(D*FMath::Cos(2.*Offset+Model)+E*FMath::Sin(2.*Offset+Model)));
        const double Raise=.44*Scale[Model]*51./60.*(C*FMath::Cos(Offset+.4)-S*FMath::Sin(Offset+.4))+.15*Breathing;
        const double H=Shore::Bodies[Model].Heading;
        const double X=FMath::Cos(H),Y=FMath::Sin(H);
        if(Sec>=M.NextLook)
        {
            M.Glancing=!M.Glancing;
            M.AimYaw=M.Glancing?M.Dice.FRandRange(-.235f,.235f):M.Dice.FRandRange(-.035f,.035f);
            M.AimPitch=M.Glancing?M.Dice.FRandRange(-.072f,.123f):M.Dice.FRandRange(-.035f,.035f);
            M.NextLook=Sec+(M.Glancing?M.Dice.FRandRange(.62f,2.35f):M.Dice.FRandRange(1.65f,5.95f));
        }
        const double Focus=Quiet?.11:Speaking?.20:Work?.58:1.-.55*InMotion;
        const double Follow=1.-FMath::Exp(-Step*6.);
        M.Glance+=(M.AimYaw*Focus+.054*S-M.Glance)*Follow;
        M.Dip+=(M.AimPitch*Focus+.046*C+.064*Accent-M.Dip)*Follow;
        if(Sec>=M.NextBlink){M.Blink=Sec;M.NextBlink=Sec+M.Dice.FRandRange(2.4f,6.7f);}
        const double Age=Sec-M.Blink;
        const float Lids=float(Ease(Age/.072)-Ease((Age-.093)/.122));
        const FVector& N=Pivot[Model];
        const float Values[]={float(S),float(C),float(D),float(E),float(N.X),float(N.Y),float(N.Z),
            float(Forward*X-Side*Y),float(Forward*Y+Side*X),float(Raise),float(M.Glance),float(M.Dip),float(X),float(Y),Lids};
        static_assert(17+UE_ARRAY_COUNT(Values)<=FCustomPrimitiveData::NumCustomPrimitiveDataFloats);
        // Saccades precede a turn, then partially counter-rotate as the
        // skull catches up. Workers check the net, listeners look back up.
        const bool Ambient=Id<PierCount || Id>=PierCount+LaneCount;
        if(Sec>=M.NextFixation || Fresh)
        {
            M.FocusX=M.Dice.FRandRange(-.038f,.038f);
            M.FocusY=M.Dice.FRandRange(-.027f,.026f);
            M.NextFixation=Sec+M.Dice.FRandRange(.54f,1.95f);
        }
        const double Fast=1.-FMath::Exp(-Step*32.);
        const double Steady=1.-FMath::Exp(-Step*5.6);
        M.EyeX+=(FMath::Clamp(M.FocusX+M.AimYaw*Focus-.73*M.Glance,-.155,.155)-M.EyeX)*Fast;
        M.EyeY+=(FMath::Clamp(M.FocusY-M.AimPitch*Focus+.78*M.Dip-(Work?.071:.005),-.14,.103)-M.EyeY)*Fast;
        const double Lift=(M.Glancing?.13:0.)+(Speaking?.23:0.)+(M.Action==1?.14:-.05)*Stroke;
        M.Brow+=(Lift+(Work?-.18:.026)-M.Brow)*Steady;
        M.Smile+=((Speaking?.25:.041)+(M.Action==2?.16:-.06)*Stroke+(Work?-.12:0.)-M.Smile)*Steady;
        M.Tone+=((Work?.125:.035)+.044*Stroke+.04*InMotion-M.Tone)*Steady;
        float Look[]={Speaking?float(.064+.075*FMath::Abs(S)):0.f,0.f,float(M.Smile),float(M.Brow),Lids,
            float(M.EyeX),float(M.EyeY),0.f,float(Shore::Bodies[Model].Heading),0.f,0.f,
            float(M.Glance*.55+M.FocusX),float(M.Tone),float((M.Action==2?.06:-.035)*Stroke)};
        if(SpeechScene>=0)StreetPose(SpeechScene,SpeechLine,LocalSeconds,Look);
        int Applied=0;
        for(const auto& P:Parts)if(P.IsValid())
        {
            auto* Comp=CastChecked<AStaticMeshActor>(P.Get())->GetStaticMeshComponent();
            if(Ambient && Campaign && Comp->GetStaticMesh())
            {
                const FString Name=Comp->GetStaticMesh()->GetName();
                if(Name.StartsWith(TEXT("SM_Resident")) || Name.EndsWith(TEXT("_Face_Iris")))
                    Comp->SetCustomPrimitiveDataFloatArray(0,MakeArrayView(Look));
                else if(Name.Contains(TEXT("_Residents_Skin")))
                    Comp->SetCustomPrimitiveDataFloatArray(0,MakeArrayView(Look,3));
            }
            Comp->SetCustomPrimitiveDataFloatArray(17,MakeArrayView(Values));
            ++Applied;
        }
        if(Test && Fresh) UE_LOG(LogTemp,Display,TEXT("RESIDENT rig=%d model=%d pieces=%d"),Id,Model,Applied);
    }
