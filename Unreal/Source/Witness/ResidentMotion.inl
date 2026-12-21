// One performance clock per person. All six mesh sections, including the
// swappable dialogue face, receive the same head pivot in mesh-local space.
    struct FResidentMotion
    {
        FRandomStream Dice;
        double Last=-1, Phase=0, Breath=0, Blink=-1, NextBlink=0;
        double Elapsed=0, Length=1, Rest=0, Reach=0, Weight=.24;
        double EyeX=0,EyeY=0,NextFixation=0,FocusX=0,FocusY=0,Brow=0,Smile=0,Tone=0;
        double Glance=0, Dip=0, AimYaw=0, AimPitch=0, NextLook=0, TaskPitch=0;
        double LiftArc=0, Drift=0, FootPhase=0, Energy=1;
        int Action=-1, Number=0;
        bool Glancing=false;
        // Separate from the action stream so looking at someone never changes
        // which gesture or spoken emphasis comes next.
        FRandomStream StanceDice;
        double Hold=0.,Transfer=0.,Duration=1.,OldFoot=0.,NewFoot=0.,Foot=0.;
        double LeanFore=0.,ShiftSide=0.,RibTurn=0.,RibRoll=0.,RestBias=0.;
        double Inspect=0.;
        double Recognition=0.,Welcome=0.,Listen=0.,ReactionTime=4.;
        bool Greeted=false;
        int Goods=-1;
        void Settle(int Id,int Model,double Step,double Motion,double Breathing,double Stroke,
                    double TargetYaw,double Attention,double Accent,bool Speaking,bool Quiet,bool Parcel)
        {
            // The support leg takes the pelvis first. The rib cage turns and
            // settles a little later, keeping the chin free to lead a look.
            const auto Ease=[](double V){V=FMath::Clamp(V,0.,1.);return V*V*(3.-2.*V);};
            const bool Worker=Model==3 || Model==6;
            const bool Vendor=Id==2;
            const double Stand=(1.-Motion)*(1.-Motion);
            if(!Quiet && Motion<.35)
            {
                Hold-=Step*(Speaking?1.25:1.);
                if(Hold<=0.)
                {
                    OldFoot=Foot;
                    // Sometimes ease off the same leg without changing sides.
                    const double Sign=(Foot>0.?-1.:1.)*(StanceDice.RandRange(0,4)?1.:-1.);
                    NewFoot=Sign*StanceDice.FRandRange(.43f,1.f);
                    Duration=StanceDice.FRandRange(.83f,1.87f);
                    Transfer=0.;
                    Hold=Duration+StanceDice.FRandRange(2.15f,8.45f);
                }
                Transfer=FMath::Min(1.,Transfer+Step/Duration);
                Foot=FMath::Lerp(OldFoot,NewFoot,Ease(Transfer));
            }
            // Model identity survives changes of standing leg and duplicated
            // residents start at different points in their own transfer.
            static constexpr double Lean[]={1.65,-.55,1.06,.10,1.89,-.91,.20};
            static constexpr double Open[]={-.071,.089,-.046,0.,.062,-.09,0.};
            const double EaseOff=Quiet || Parcel?0.:Worker?.12:1.;
            const double Free=Stand*EaseOff;
            const double Extension=Ease((LiftArc-.39)/1.83);
            const double Emphasis=(Speaking?.88:.27)*Stroke+.7*Accent;
            const double CarrySide=Foot+RestBias;
            const double Lead=(Model==0 || Model==4)?-1.:1.;
            const double Fore=Lean[Model]+.42*Breathing+.9*Emphasis+Extension*(Vendor?3.8:1.5)+Inspect*2.65;
            const double Across=3.76*CarrySide+.23*Breathing+Lead*Extension*1.12;
            const double Turn=Open[Model]+.041*CarrySide+.28*TargetYaw-Lead*Extension*.111;
            const double Roll=-.054*CarrySide-.009*Breathing-Lead*Extension*.026;
            const double Follow=1.-FMath::Exp(-Step*(5.+10.*Motion));
            LeanFore+=(Free*Fore-LeanFore)*Follow;
            ShiftSide+=(Free*Across-ShiftSide)*Follow;
            RibTurn+=(Free*Turn-RibTurn)*(1.-FMath::Exp(-Step*(3.35+1.45*Attention+9.*Motion)));
            RibRoll+=(Free*Roll-RibRoll)*(1.-FMath::Exp(-Step*(3.9+9.*Motion)));
        }
        void BeginStance(int Id)
        {
            StanceDice.Initialize(71534+Id*817);
            RestBias=StanceDice.FRandRange(-.21f,.21f);
            Foot=OldFoot=NewFoot=(StanceDice.RandRange(0,1)?1.:-1.)*StanceDice.FRandRange(.45f,.89f);
            Hold=StanceDice.FRandRange(.34f,4.47f);
            Transfer=1.;
            LeanFore=ShiftSide=RibTurn=RibRoll=Inspect=0.;
            Recognition=Welcome=Listen=0.;
            ReactionTime=4.;
            Greeted=false;
            Goods=-1;
        }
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
            if(!Worker)
            {
                // Different activities have different recovery times. Most silent
                // movements are small resettlements, rarely a full hand gesture.
                Energy=Dice.FRandRange(.78f,1.06f);
                Rest*=Talking?.62:1.26;
            }
            Elapsed=0;
        }
        double ArmPhase(int Model,double Step,double Motion,double Accent,bool Talking,bool Quiet,bool AtTray=false)
        {
            // Track an arc through one real pose at a time. Scaling all four
            // Fourier components toward zero averaged two unlike arm lengths,
            // leaving a contracted elbow and a palm floating at chest height.
            const auto Ease=[](double T){T=FMath::Clamp(T,0.,1.);return T*T*(3.-2.*T);};
            const double T=Elapsed/Length;
            const double Up=Action==1?.27:Action==2?.46:.35;
            const double Down=Action==1?.65:Action==2?.50:.56;
            double Gesture=Ease(T/Up)-Ease((T-Down)/(1.-Down));
            if(Action==3)Gesture*=1.-.32*Ease((T-.28)/.17)+.32*Ease((T-.45)/.14);
            double Size=Talking?2.14:Action==0?.47:Action==1?1.96:Action==2?.78:1.29;
            if(AtTray && !Talking)
            {
                // The eye and chin lead the arm. Present the platter with
                // one sweep, pause, then let the elbow drop to the side.
                Size=Action==1?2.51:Action==3?2.16:Action==0?.91:.49;
                Gesture*=Ease((T-.06)/.22);
            }
            const double Target=Quiet?0.:(1.-Motion)*(Size*Energy*Gesture+(Talking?.45+.36*Accent:0.));
            FootPhase+=Step*Motion*10.5;
            Drift+=Step*(.52+.27*Energy);
            const double Balance=.16*FMath::Sin(Drift)+.075*FMath::Sin(1.71*Drift);
            const double Swing=.54*FMath::Sin(FootPhase-.21);
            const double Goal=Target+(Quiet?.08:1.)*FMath::Lerp(Balance,Swing,Motion);
            LiftArc+=FMath::Clamp((Goal-LiftArc)*(1.-FMath::Exp(-Step*(9.+8.*Motion))), -4.65*Step,4.65*Step);
            return UE_DOUBLE_PI-.35-Model*1.71+LiftArc;
        }
    };
    static constexpr int PierCount=UE_ARRAY_COUNT(Shore::Bodies);
    static constexpr int LaneCount=UE_ARRAY_COUNT(Banks::People);
    static constexpr int StreetBase=PierCount+LaneCount+UE_ARRAY_COUNT(West::Actors);
    FResidentMotion Moves[StreetBase+2*Banks::StreetCount];
    FResidentTurn FacingTurns[StreetBase+2*Banks::StreetCount];
    TUniquePtr<FStreetBody> StreetPlayers[StreetBase+2*Banks::StreetCount];
    TWeakObjectPtr<UProceduralMeshComponent> BakeryParcel;

    template<typename TParts>
    void PerformResident(const TParts& Parts,int Id,int Model,double Sec,float Dt,
                         double Pace,bool Speaking=false,float Accent=0,bool Quiet=false,
                         int SpeechScene=-1,int SpeechLine=-1,float LocalSeconds=0,
                         double Notice=0,double LookYaw=0,double LookPitch=0)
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
            M.BeginStance(Id);
            M.Phase=M.Dice.FRandRange(-3.14f,3.14f);
            M.LiftArc=0.;
            M.Drift=M.FootPhase=M.Phase;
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
        const int Local=Id-PierCount;
        const bool Parcel=Local==11 && Model==1;
        double A=M.Phase+.045*Breathing;
        if(!Work && !Parcel)
            A=M.ArmPhase(Model,Step,InMotion,Accent,Speaking,Quiet,Id==2)+.047*Breathing;
        const double Size=(Work || Parcel)?M.Weight:1.;
        double S=Size*FMath::Sin(A),C=Size*FMath::Cos(A);
        double D=Size*FMath::Sin(2.*A),E=Size*FMath::Cos(2.*A);
        // The bakery parcel uses an independent hand-bound carrying arc.
        if(InMotion>0. && Parcel)
        {
            const double Gait=LaneWalk[Local].Travel*(2.*UE_DOUBLE_PI/104.);
            const double LowArc=UE_DOUBLE_PI-.35-Model*1.71+.89*FMath::Sin(Gait-.21);
            S=FMath::Lerp(S,.94*FMath::Sin(LowArc),InMotion);
            C=FMath::Lerp(C,.94*FMath::Cos(LowArc),InMotion);
            D=FMath::Lerp(D,.94*FMath::Sin(2.*LowArc),InMotion);
            E=FMath::Lerp(E,.94*FMath::Cos(2.*LowArc),InMotion);
        }
        // The neck moves with the shoulders. Use exactly the pose basis used to
        // bake the upper chest, in the same rotated space as the face and hands.
        const double Offset=Model*1.71;
        const double Forward=(Work?3.2:.9)*Scale[Model]*55./61.*
            (S*FMath::Cos(Offset)+C*FMath::Sin(Offset)+.18*(D*FMath::Cos(2*Offset-.52)+E*FMath::Sin(2*Offset-.52)));
        const double Side=Scale[Model]*91./95.*(1.42*(S*FMath::Cos(Offset-.6)+C*FMath::Sin(Offset-.6))
            +.54*(D*FMath::Cos(2.*Offset+Model)+E*FMath::Sin(2.*Offset+Model)));
        const double Raise=.44*Scale[Model]*51./60.*(C*FMath::Cos(Offset+.4)-S*FMath::Sin(Offset+.4))+.15*Breathing;
        const double H=Shore::Bodies[Model].Heading;
        if(Parcel && BakeryParcel.IsValid())
        {
            // Mean and two harmonics of the right palm in resident1.bin.
            // The baked skin and the goods share the same deformation clock,
            // including when the traveler stops or the journal is opened.
            const auto& Origin=Shore::Bodies[Model].Feet;
            const FVector Palm=FVector(32.29,-1.594,116.647)+FVector(.013,1.878,-10.394)*S+
                FVector(3.517,1.069,-5.422)*C+FVector(-.012,.678,.10)*D+FVector(-.04,-1.833,-.023)*E;
            const FQuat Facing(FVector::UpVector,H);
            BakeryParcel->SetRelativeLocationAndRotation(Origin+FVector(0.,0.,BakedGround(Origin)+.08)+
                Facing.RotateVector((Palm+FVector(-6.,.3,9.))*Scale[Model]),Facing);
        }
        const double X=FMath::Cos(H),Y=FMath::Sin(H);
        if(Sec>=M.NextLook)
        {
            M.Glancing=!M.Glancing;
            if(Id==2 && M.Glancing)M.Goods=(M.Goods+1+M.StanceDice.RandRange(0,1))%3;
            M.AimYaw=M.Glancing?M.Dice.FRandRange(-.235f,.235f):M.Dice.FRandRange(-.035f,.035f);
            M.AimPitch=M.Glancing?M.Dice.FRandRange(-.072f,.123f):M.Dice.FRandRange(-.035f,.035f);
            M.NextLook=Sec+(M.Glancing?M.Dice.FRandRange(.62f,2.35f):M.Dice.FRandRange(1.65f,5.95f));
        }
        const double Focus=Quiet?.11:Speaking?.20:Work?.58:1.-.55*InMotion;
        const double Follow=1.-FMath::Exp(-Step*6.);
        const double Attention=FMath::Clamp(Notice,0.,1.);
        // A tray check uses the same gaze weight as an approaching customer.
        // Reserve the greeting for a face in the lane, never a bowl of olives.
        const bool Arrival=Attention>.31 && LookPitch<.265 && !Speaking && !Quiet;
        if(Arrival && !M.Greeted){M.ReactionTime=0.;M.Greeted=true;}
        if(Attention<.08 || LookPitch>.31)M.Greeted=false;
        M.ReactionTime+=Step;
        const double Moment=M.ReactionTime;
        const double LiftBrow=Ease(Moment/.12)-Ease((Moment-.14)/.33);
        const double Warm=Ease((Moment-.095)/.26)-Ease((Moment-.65)/.63);
        M.Recognition+=((Quiet?0.:LiftBrow)-M.Recognition)*(1.-FMath::Exp(-Step*19.));
        M.Welcome+=((Quiet?0.:Warm)-M.Welcome)*(1.-FMath::Exp(-Step*9.));
        M.Listen+=((Arrival?Attention:0.)-M.Listen)*(1.-FMath::Exp(-Step*7.));
        const double CheckHands=(!Work && !Parcel && !Speaking && !Quiet)?.091*FMath::Max(0.,M.LiftArc-.35)*(1.-InMotion):0.;
        double TargetYaw=FMath::Lerp(M.AimYaw*Focus+.054*S,LookYaw,Attention);
        double TargetPitch=FMath::Lerp((M.AimPitch+M.TaskPitch)*Focus+.046*C+.064*Accent+CheckHands,LookPitch,Attention);
        if(Id==2)
        {
            // Hannah's platter is at (54,139), jug at (91,141), olives at
            // (14,136). Her station points -1.12 radians into the lane.
            // Only Hannah has this bench. Other copies of model 2 don't.
            const bool Busy=M.Glancing && !Speaking && !Quiet;
            const double Check=Busy?(1.-Attention):0.;
            const double GoodsYaw=M.Goods==0?-.39:M.Goods==1?.12:-.59;
            const double GoodsPitch=M.Goods==0?.529:M.Goods==1?.431:.462;
            TargetYaw=FMath::Lerp(TargetYaw,GoodsYaw,Check);
            TargetPitch=FMath::Lerp(TargetPitch,GoodsPitch,Check);
            M.Inspect+=(Ease((TargetPitch-.12)/.32)-M.Inspect)*(1.-FMath::Exp(-Step*4.7));
        }
        // Track combined yaw so a later shoulder turn doesn't pull the eyes
        // back off the person during a glance.
        const double PreviousYaw=M.Glance+M.RibTurn;
        M.Settle(Id,Model,Step,InMotion,Breathing,Stroke,TargetYaw,Attention,Accent,Speaking,Quiet,Parcel);
        M.Glance=FMath::Lerp(PreviousYaw,TargetYaw,Follow)-M.RibTurn;
        M.Dip+=(TargetPitch-M.Dip)*Follow;
        if(Sec>=M.NextBlink){M.Blink=Sec;M.NextBlink=Sec+M.Dice.FRandRange(2.4f,6.7f);}
        const double Age=Sec-M.Blink;
        const float Lids=float(Ease(Age/.072)-Ease((Age-.093)/.122));
        const FVector& N=Pivot[Model];
        float Values[]={float(S),float(C),float(D),float(E),float(N.X),float(N.Y),float(N.Z),
            float(Forward*X-Side*Y),float(Forward*Y+Side*X),float(Raise),float(M.Glance),float(M.Dip),float(X),float(Y),Lids,
            float(M.LeanFore),float(M.ShiftSide),float(M.RibTurn),float(M.RibRoll)};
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
        M.EyeX+=(FMath::Clamp(M.FocusX+TargetYaw-(.73+.27*Attention)*(M.Glance+M.RibTurn),-.155,.155)-M.EyeX)*Fast;
        M.EyeY+=(FMath::Clamp(M.FocusY-TargetPitch+(.78+.22*Attention)*M.Dip-(Work?.071:.005)*(1.-Attention)-.057*M.Inspect,-.14,.103)-M.EyeY)*Fast;
        // Resting expressions and acknowledgment beats are independent of
        // the arm cycle. A watchful listener barely nods, a seller welcomes.
        struct FRest { double Brow,Corner,Squint,Greeting,Side; };
        static constexpr FRest Traits[]={
            {-.077,.018,.103,.150,-.076},{.096,-.031,.043,.130,.074},
            {.037,.095,.082,.296,-.093},{-.093,-.074,.122,.056,.048},
            {-.054,-.051,.121,.077,.096},{.035,.064,.054,.204,-.069},
            {-.052,-.018,.097,.101,-.041}};
        const auto& Rest=Traits[Model];
        const double Study=M.Inspect*(1.-M.Listen);
        const double Lift=Rest.Brow+(M.Glancing?.079:0.)+(Speaking?.23:0.)+
            (M.Action==1?.14:-.05)*Stroke+.318*M.Recognition-.163*Study;
        M.Brow+=(Lift+(Work?-.18:.026)-M.Brow)*Steady;
        M.Smile+=(Rest.Corner+(Speaking?.19:0.)+(M.Action==2?.114:-.029)*Stroke+
            Rest.Greeting*M.Welcome-.113*Study-M.Smile)*(1.-FMath::Exp(-Step*4.35));
        const double Narrow=Rest.Squint+.024*Stroke+.025*InMotion+.076*Study+
            .051*M.Welcome-.053*M.Recognition;
        M.Tone+=(FMath::Clamp(Narrow,.0,.22)-M.Tone)*Steady;
        float Look[]={Speaking?float(.064+.075*FMath::Abs(S)):0.f,0.f,float(M.Smile),float(M.Brow),Lids,
            float(M.EyeX),float(M.EyeY),0.f,float(Shore::Bodies[Model].Heading),0.f,0.f,
            float(FMath::Clamp(Rest.Side*(.56+M.Recognition)+M.Glance*.28+M.FocusX,-.26,.26)),
            float(M.Tone),float(Rest.Side*(.38+.67*M.Welcome)+(M.Action==2?.043:-.023)*Stroke)};
        if(SpeechScene>=0)StreetPose(SpeechScene,SpeechLine,LocalSeconds,Look);
        int Applied=0;
        const auto& PivotStep=FacingTurns[Id];
        // Limit this casting pass to the lane, the landing and their visiting pairs.
        // The injured man, net workers, delivery poses and offshore crew keep their grips.
        const bool LaneBody=Id==0 || Id==1 || Id==2 || Id==7 || Id==8 || Id==11 || Id==12 || Id==17 ||
            (Id>=StreetBase+2 && Id<StreetBase+8);
        FStreetBody* BodyRig=nullptr;
        if(LaneBody && !Parcel && !Work)
        {
            auto& Rig=StreetPlayers[Id];
            if(Fresh || !Rig)Rig=MakeUnique<FStreetBody>();
            BodyRig=Rig.Get();
            Rig->Sample(Id,Model,Step,InMotion,Speaking,Quiet,M.Inspect,Values,GraphicsTier,
                        Quiet?0.:PivotStep.ClipRate);
            Rig->Pieces=0;
        }
        if(PivotStep.Ready && !Quiet)
        {
            // Eyes, skull and ribs rotate in different frames. Subtract the
            // rib rotation once from skull yaw so the gaze doesn't double.
            const double Lead=Parcel?.46:1.;
            const double Rib=PivotStep.Ribs*Lead;
            Values[17]=float(FMath::Clamp(double(Values[17])+Rib,-.58,.58));
            Values[10]=float(FMath::Clamp(double(Values[10])+PivotStep.Head*Lead-Rib,-.98,.98));
            Values[16]+=float(PivotStep.Shift*Lead);
            Values[18]+=float(.012*PivotStep.Shift*Lead);
            Values[9]-=float(PivotStep.Drop*.42*Lead);
            Look[5]=float(FMath::Clamp(double(Look[5])+PivotStep.Eye,-.15,.15));
        }
        for(const auto& P:Parts)if(P.IsValid())
        {
            auto* Comp=CastChecked<AStaticMeshActor>(P.Get())->GetStaticMeshComponent();
            if(BodyRig && Comp->GetStaticMesh())
            {
                const FString Piece=Comp->GetStaticMesh()->GetName();
                if(Piece.Contains(TEXT("_Hands_")) || Piece.EndsWith(TEXT("_Retouched_Cloth")))
                {
                    Comp->SetCustomPrimitiveDataFloatArray(0,MakeArrayView(BodyRig->Pose));
                    if(Fresh)Comp->SetBoundsScale(2.45f);
                    ++BodyRig->Pieces;
                }
            }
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
        if(Test && BodyRig && (Fresh || BodyRig->Report))
            UE_LOG(LogTemp,Display,TEXT("STREET_BODY id=%d parts=%d take=%d wrist=%.2f hem=%.2f/%.2f"),Id,BodyRig->Pieces,
                BodyRig->Motion.ClipIndex,BodyRig->Reach,BodyRig->Pose[8]-16.f,BodyRig->Pose[9]-16.f);
        if(Test && Fresh) UE_LOG(LogTemp,Display,TEXT("RESIDENT rig=%d model=%d pieces=%d"),Id,Model,Applied);
    }
