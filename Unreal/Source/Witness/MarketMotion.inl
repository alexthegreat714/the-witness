// Included inside FWitnessModule. All seven parts of a merchant were baked in
// the same space. Rotate each rigid section around its own anatomical joint.
    struct FMarketTrack
    {
        FVector Value=FVector::ZeroVector, Velocity=FVector::ZeroVector;
        // Exact critically damped step for a held target. Retain the incoming
        // velocity when an interrupted offer changes into a different gesture.
        FVector Follow(FVector Target,double Rate,double Dt,bool Snap)
        {
            if(Snap){Value=Target;Velocity=FVector::ZeroVector;return Value;}
            const FVector Gap=Value-Target;
            const FVector Slope=Velocity+Gap*Rate;
            const double Fade=FMath::Exp(-Rate*Dt);
            Value=Target+(Gap+Slope*Dt)*Fade;
            Velocity=(Velocity-Slope*(Rate*Dt))*Fade;
            return Value;
        }
    };
    enum class EMarketHabit : uint8 { Lane, Inspect, Cuff, Stretch, Count };
    struct FMerchant
    {
        TArray<TWeakObjectPtr<AStaticMeshActor>> Parts[7];
        FMarketTrack Eyes,Spine,Palm[2],Twist,Digits[2],Stance,Hair;
        FRandomStream Habits;
        FRandomStream AttentionDice;
        double PassAt=-1.,PassHold=0.,PassWeight=0.,PassReady=0.;
        double ReadAt=-1.,ReadLength=0.,NextRow=0.,RowStart=0.,RowEnd=0.;
        bool Nearby=false;
        double NextPlant=0.,Foot=0.,PointSide=1.;
        double NextHabit=0.,HabitAt=-1.,Duration=1.,Strength=0.,Aside=0.,Dip=0.;
        double ResponseAt=-1.,AnswerPitch=0.,AnswerTilt=0.;
        EMarketHabit Habit=EMarketHabit::Count;
        FVector Contact[2]={FVector::ZeroVector,FVector::ZeroVector};
        double Start=0,Last=-1,Heading=0;
        int Action=-1;
        bool Visible=false;
    } Merchants[5];
    struct FStreetStep
    {
        FVector Prev=FVector::ZeroVector;
        double Last=-1,Phase=0,Angle=0,Pace=0;
    } StreetStep[UE_ARRAY_COUNT(Banks::People)+UE_ARRAY_COUNT(West::Actors)+2*Banks::StreetCount];
    FResidentTurn CounterTurns[5];

#include "MerchantCapture.inl"

    void FindMerchants(UWorld* World)
    {
        ResetMerchantHeads();
        static const TCHAR* const Names[]={TEXT("Root"),TEXT("Body"),TEXT("Head"),
            TEXT("ArmL"),TEXT("ArmR"),TEXT("ForeL"),TEXT("ForeR")};
        TMap<FName,int32> Index;
        for(auto& State:StreetStep)State=FStreetStep{};
        for(int N=0;N<5;++N)
        {
            Merchants[N]=FMerchant{};
            for(int K=0;K<7;++K)
                Index.Add(FName(*FString::Printf(TEXT("MarketNPC%d_%s"),N,Names[K])),7*N+K);
        }
        int32 Pieces=0,Joints=0;
        for(TActorIterator<AStaticMeshActor> It(World);It;++It)
        {
            for(const FName& Tag:It->Tags)
            {
                const int32* ID=Index.Find(Tag);
                if(!ID)continue;
                auto& List=Merchants[*ID/7].Parts[*ID%7];
                if(!List.Num())++Joints;
                ++Pieces;
                List.Add(*It);
                It->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
                It->SetActorHiddenInGame(true);
                break;
            }
        }
        if(Test)UE_LOG(LogTemp,Display,TEXT("MARKET merchants joints=%d/35 sections=%d"),Joints,Pieces);
    }
    FVector MerchantHand(int N,int Side=1)const
    {
        return Merchants[N].Contact[Side];
    }
    static double MarketEase(double T,double From,double To)
    {
        const double U=FMath::Clamp((T-From)/(To-From),0.,1.);
        return U*U*(3.-2.*U);
    }
    // Narrow pulse with a distinct attack, held beat and release.
    static double MarketBeat(double T,double A,double B,double C,double D)
    {
        return MarketEase(T,A,B)*(1.-MarketEase(T,C,D));
    }
    // Choose an action only when the actor is free. A camera cut or a hitch
    // must not replay a greeting. Walking, speech and exchanges take priority.
    void MerchantPause(FMerchant& M,int N,double Sec,bool Occupied,bool NewCue,
                       double Tempo,double Bearing,bool InView)
    {
        if(Occupied || NewCue)
        {
            M.HabitAt=-1.;
            M.NextHabit=FMath::Max(M.NextHabit,Sec+1.25);
            return;
        }
        if(Sec<M.NextHabit)return;
        const int Count=int(EMarketHabit::Count);
        int Pick=M.Habits.RandRange(0,Count-1-int(M.Habit!=EMarketHabit::Count));
        if(Pick>=int(M.Habit))++Pick;
        M.Habit=EMarketHabit(Pick);
        M.HabitAt=Sec;
        M.Strength=M.Habits.FRandRange(.73f,1.f);
        M.Duration=M.Habits.FRandRange(1.9f,3.7f)/Tempo;
        M.NextHabit=Sec+M.Duration+M.Habits.FRandRange(4.7f,13.8f)/Tempo;
        const double Sign=M.Habits.FRand()<.5f?-1.:1.;
        switch(M.Habit)
        {
        case EMarketHabit::Lane:
            M.Aside=InView?Bearing:Sign*M.Habits.FRandRange(19.f,39.f);
            M.Dip=M.Habits.FRandRange(-3.f,4.f);
            break;
        case EMarketHabit::Inspect:
            // The scales sit to Miriam's right and the clerk has a ledger.
            M.Aside=N==0?27.:N==4?-3.:Sign*12.;
            M.Dip=N==4?-28.:-20.;
            break;
        case EMarketHabit::Cuff:
            M.Aside=N==1 || N==4?-12.:12.;
            M.Dip=-24.;
            break;
        default:
            M.Aside=Sign*17.;
            M.Dip=6.;
            break;
        }
    }
    void MerchantPose(int N,bool Show,FVector Feet,double YawDegrees,FVector Viewer,int Gesture,double Sec,float Dt)
    {
#include "MarketJoints.inl"
        // Test switch: run every trader through all the gestures, five seconds each.
        static const bool Rehearse=Test && FParse::Param(FCommandLine::Get(),TEXT("StallGestures"));
        if(Rehearse)Gesture=int(Sec/5.)%7;
        FMerchant& M=Merchants[N];
        const bool Arrived=!M.Visible || Sec<M.Last;
        const bool Snap=Arrived || Sec-M.Last>.35;
        if(Show!=M.Visible)
        {
            for(const auto& List:M.Parts)
                for(const auto& Piece:List)if(Piece.IsValid())Piece->SetActorHiddenInGame(!Show);
            M.Visible=Show;
        }
        if(!Show){HideMerchantHead(N);Traders[N].Show(false);return;}
        static const TCHAR* Roles[]={TEXT("Miriam"),TEXT("Widow"),TEXT("Salter"),TEXT("Cook"),TEXT("Clerk")};
        DriveFace(Portraits[N],N,Roles[N],Sec,Dt,true);
        const auto& Expression=Portraits[N];
        const bool Cue=Arrived || M.Action!=Gesture;
        if(Cue)
        {
            M.Action=Gesture;M.Start=Sec;
            if(Test)UE_LOG(LogTemp,Display,TEXT("MARKET merchant=%d gesture=%d"),N,Gesture);
        }
        M.Last=Sec;
        const double StepDuration=FMath::Clamp(double(Dt),0.,.12);
        const double Radians=UE_DOUBLE_PI/180.;
        const double Desired=YawDegrees*Radians;
        auto& PivotStep=CounterTurns[N];
        if(Snap)PivotStep.Reset(Desired);
        const bool WalkingAway=N<4 && !Snap && Shopping[N].Visit>0 && Shopping[N].Leg>=0;
        if(WalkingAway)PivotStep=Shopping[N].Pivot;
        else PivotStep.Advance(200+N,Desired,Walk.Journal?0.:StepDuration,false);
        M.Heading=PivotStep.Yaw;
        const FQuat Base(FVector::UpVector,M.Heading);
        const FVector* J=MarketJoints[N];
        const bool Seen=Watched(M.Parts[0]);
        auto Apply=[&](int Part,FVector Pivot,const FQuat& Q)
        {
            // The actor origin is always midway between the soles in bind pose.
            const FVector Origin=Pivot-Q.RotateVector(J[Part]);
            for(const auto& Piece:M.Parts[Part])if(Piece.IsValid())
                Settle(Piece.Get(),Origin,Q,Seen);
        };
        // Let the five speakers hold their own rhythms, including when the same
        // question sits onscreen for several minutes. T restarts on a new cue.
        constexpr double Tempo[]={1.04,.81,1.12,.96,1.17};
        const double T=(Sec-M.Start)*Tempo[N],Time=Sec*Tempo[N]+N*2.79;
        const double Breath=FMath::Sin(1.54*Time+.28*FMath::Sin(.56*Time));
        if(Arrived)
        {
            M.Habits.Initialize(7919*N+2153+(Test?0:FMath::RandRange(1,65535)));
            M.AttentionDice.Initialize(1709*N+4537+(Test?0:FMath::RandRange(1,65535)));
            M.Nearby=false;M.PassAt=-1.;M.PassReady=Sec;
            M.ReadAt=-1.;M.NextRow=Sec;
            M.Foot=N%2?.42:-.36;
            M.NextPlant=Sec+M.Habits.FRandRange(1.9f,6.2f);
            M.NextHabit=Sec+M.Habits.FRandRange(1.5f,7.2f);
        }
        const bool Leaving=N<4 && Shopping[N].Leg>=0 && !Shopping[N].Finished;
        const double WalkBlend=N<4?Shopping[N].Blend:0.;
        if(Sec>=M.NextPlant && !Leaving && Expression.Stress<.12f)
        {
            M.Foot=M.Habits.FRand()<.28f?0.:(M.Foot<0.?1.:-1.)*M.Habits.FRandRange(.47f,.96f);
            M.NextPlant=Sec+M.Habits.FRandRange(4.8f,13.4f)/Tempo[N];
        }
        if(Expression.ReleasedAt>=0. && M.ResponseAt!=Expression.ReleasedAt)
        {
            M.ResponseAt=Expression.ReleasedAt;
            M.AnswerPitch=M.Habits.FRandRange(-5.6f,2.1f);
            M.AnswerTilt=M.Habits.FRandRange(-2.8f,2.8f);
        }
        const double Shift=M.Stance.Follow({M.Foot,0.,0.},5.6,StepDuration,Snap).X*(1.-WalkBlend)+.13*Breath;
        const double Nod=Expression.ReleasedAt<0.?0.:MarketBeat((Sec-Expression.ReleasedAt)*Tempo[N],.08,.31,.37,.79);
        const double Size=J[1].Z/95.;
        const FVector EyeLine=Base.UnrotateVector(Viewer-Feet)-MarketEyes[N];
        const double Bearing=FMath::Atan2(EyeLine.Y,EyeLine.X)/Radians;
        // A passerby leaving the viewer's field of view shouldn't twist the
        // neck or flip the gaze straight across the face behind the shoulders.
        const double Attention=1.-MarketEase(FMath::Abs(Bearing),100.,150.);
        const double ToPlayer=FMath::Clamp(Bearing,-55.,55.)*Attention;
        const bool InView=FMath::Abs(Bearing)<77. && EyeLine.Size2D()<315.;
        // Once the opening gesture settles, even a long negotiation allows
        // small looks away. Only a genuinely idle trader can move both hands.
        const bool Occupied=Leaving || WalkBlend>.02 || Expression.Last>=0 ||
            Expression.Attention>.08f || (Gesture!=0 && T<4.65);
        MerchantPause(M,N,Sec,Occupied,Cue,Tempo[N],ToPlayer,InView);
        const double Progress=M.HabitAt<0.?-1.:(Sec-M.HabitAt)/M.Duration;
        const double Glance=MarketBeat(Progress,0.,.17,.61,.91)*M.Strength*(Gesture?.46:1.);
        const double Task=Gesture?0.:MarketBeat(Progress,.09,.34,.69,1.)*M.Strength;
        constexpr double RestYaw[]={9.,-7.,5.,-11.,3.};
        const double Engage=Gesture?1.:InView?double(Expression.Attention):0.;
        // A nearby arrival can draw a quick look. Each person has a different
        // reaction distance and delay. A stationary customer never re-triggers it.
        constexpr double NoticeAt[]={235.,189.,301.,249.,176.};
        if(EyeLine.Size2D()>NoticeAt[N]+115.)M.Nearby=false;
        if(!M.Nearby && EyeLine.Size2D()<NoticeAt[N] && FMath::Abs(Bearing)<86.)
        {
            M.Nearby=true;
            if(!Occupied && !Gesture && Sec>=M.PassReady && Task<.16)
            {
                M.PassAt=Sec+M.AttentionDice.FRandRange(.06f,.32f);
                M.PassHold=M.AttentionDice.FRandRange(.42f,1.04f);
                M.PassWeight=M.AttentionDice.FRandRange(.65f,.96f);
                M.PassReady=Sec+M.AttentionDice.FRandRange(8.f,15.f);
                M.NextHabit=FMath::Max(M.NextHabit,M.PassAt+M.PassHold+1.1);
            }
        }
        if(Occupied || Gesture)M.PassAt=-1.;
        const double Notice=M.PassAt<0.?0.:M.PassWeight*MarketBeat(Sec-M.PassAt,0.,.18,M.PassHold,M.PassHold+.52);
        const double Sight=Leaving?0.:FMath::Lerp(RestYaw[N],ToPlayer,FMath::Max(Engage,Notice));
        if(Cue)M.PointSide=Sight<-8.?-1.:1.;
        const double Elevation=FMath::Clamp(FMath::Atan2(EyeLine.Z,FMath::Max(20.,EyeLine.Size2D()))/Radians,-24.,18.);
        double Look=Sight+1.7*Shift,Pitch=FMath::Lerp(-3.,Elevation*Attention,Engage)-.65*Breath+M.AnswerPitch*Nod;
        Pitch=FMath::Lerp(Pitch,Elevation*Attention,Notice);
        double ChestLean=1.1+.45*Breath,Tilt=.85*Shift,Turn=Sight*.19;
        double RollL=0.,RollR=0.,Focus=0.;
        // Give the body one impulse per phrase. The delayed component
        // settles the shoulders and chin after the hand hits the accent.
        constexpr double Force[]={.83,.62,1.,.81,.69};
        const double Stress=Expression.Stress*Force[N]*(1.-WalkBlend);
        const double SettleBody=Expression.FollowThrough*Force[N]*(1.-WalkBlend);
        const double Inhale=Expression.SpeechAt<0.?0.:MarketBeat(Sec-Expression.SpeechAt,0.,.15,.24,.51);
        Look=FMath::Lerp(Look,M.Aside,Glance);
        Pitch=FMath::Lerp(Pitch,M.Dip,Glance)+2.2*Inhale-4.4*Stress+2.1*SettleBody;
        ChestLean+=1.8*Stress+.9*SettleBody-.68*Inhale;
        Turn+=(N%2?-1.:1.)*(2.1*SettleBody+.84*Shift);
        Tilt+=.76*Shift+M.AnswerTilt*Nod;
        // Spread, close and point are three independent finger poses
        // generated by skinning the same fifteen joints on each hand.
        FVector Fingers[2]={{0.,.13+.04*Breath,0.},{0.,.10-.03*Breath,0.}};
        // All palm targets are in torso space (cm). Keep the resting fingers
        // clear of the fish and board even on the shortest character.
        FVector L=MarketHands[N][0]/Size,R=MarketHands[N][1]/Size;
        L.Z=FMath::Max(104.,L.Z)+.7*Breath;
        R.Z=FMath::Max(104.,R.Z)+.65*FMath::Sin(Time*1.54+.45);
        L.X+=1.2*Shift;R.X-=1.5*Shift;
        switch(Gesture)
        {
        case 0:
        {
            // A loose, asymmetric resting pose. Keep the counter-side wrist
            // clear of the trays and let the other fall beside the belt.
            L=FVector(18.+4.*Shift,-28.+3.*Breath,83.+6.*Nod);
            R=FVector(24.,18.+5.*Shift,94.+Breath);
            RollL=21.;RollR=-25.;Tilt+=1.6*Shift;
            Turn+=(M.Aside-Sight)*.18*Task;
            if(M.Habit==EMarketHabit::Inspect)
            {
                // Follow a price or point out a particular fish. A waiting
                // customer can lean in to inspect it with both hands lowered.
                const double OverBoard=N==0 || N==4?1.:0.;
                const double Trace=MarketBeat(Progress,.19,.48,.54,.78)*Task;
                R=FMath::Lerp(R,FVector(42.,14.-6.*Trace,105.-4.*Trace),Task*OverBoard);
                Fingers[1].Z=.68*Trace*OverBoard;
                RollR+=63.*Task*OverBoard;ChestLean+=(4.4+1.6*OverBoard)*Task;
            }
            if(M.Habit==EMarketHabit::Cuff)
            {
                // One hand gathers the edge of the mantle, then releases.
                R=FMath::Lerp(R,FVector(21.,8.,123.),Task);
                Fingers[1].Y+=.45*MarketBeat(Progress,.32,.43,.61,.76)*M.Strength;
                RollR+=26.*Task;Tilt+=1.3*Task;
            }
            if(M.Habit==EMarketHabit::Stretch)
            {
                L=FMath::Lerp(L,FVector(12.,-30.,91.),Task);
                R=FMath::Lerp(R,FVector(17.,25.,86.),Task);
                ChestLean-=2.35*Task;RollL-=23.*Task;
                Fingers[0].X=.54*Task;
            }
            if(N==1 || N==4)
            {
                Swap(L,R);L.Y*=-1.;R.Y*=-1.;
                Swap(Fingers[0],Fingers[1]);Swap(RollL,RollR);RollL*=-1.;RollR*=-1.;
            }
            if(N==4)
            {
                // Follow a line on the ledger, lifting the hand before he
                // turns to a customer. Let unrelated idle beats interrupt.
                const double Reading=MarketEase(FMath::Sin(M.Heading),.55,.95)*(1.-Glance)*(1.-Notice);
                // Move along an entry, lift, pause to check the total and
                // return to a new line. The eyes advance ahead of the finger.
                if(Reading<.55){M.ReadAt=-1.;M.NextRow=Sec+.35;}
                if(Sec>=M.NextRow)
                {
                    M.ReadAt=Sec;M.ReadLength=M.AttentionDice.FRandRange(1.16f,2.63f);
                    M.RowStart=M.AttentionDice.FRandRange(-5.f,-2.f);
                    M.RowEnd=M.AttentionDice.FRandRange(6.f,13.f);
                    M.NextRow=Sec+M.ReadLength+M.AttentionDice.FRandRange(.55f,2.4f);
                }
                const double Line=M.ReadAt<0.?-1.:(Sec-M.ReadAt)/M.ReadLength;
                const double Trace=MarketBeat(Line,.05,.22,.79,1.);
                const double Column=FMath::Lerp(M.RowStart,M.RowEnd,MarketEase(Line,.20,.82));
                const double Follow=FMath::Lerp(M.RowStart,M.RowEnd,MarketEase(Line,.04,.70));
                R=FMath::Lerp(R,FVector(40.+6.*Trace,FMath::Lerp(11.,Column,Trace),104.-3.5*Trace),Reading);
                L=FMath::Lerp(L,FVector(39.,-21.,102.),Reading);
                Fingers[1].Z=.83*Reading*Trace;
                Pitch=FMath::Lerp(Pitch,-24.-3.*Trace,Reading);
                Look=FMath::Lerp(Look,-6.+.79*Follow,Reading);
                ChestLean+=(11.9+1.6*Trace)*Reading;
                RollR+=42.*Reading;
            }
            else if(N>0 && !Leaving)
            {
                // Waiting at the stall. Keep the weight on one leg and both
                // palms turned in until the buyer actually makes an offer.
                // The foot spring changes target on its own irregular clock.
                const double Resting=(1.-(M.Habit==EMarketHabit::Inspect?0.:Task))*(1.-WalkBlend);
                const double Settle=.5+.5*Shift;
                const FVector AtSide(6.+4.*Settle,30.-1.5*Shift,77.+2.*Breath);
                const FVector Fold(23.,9.+3.*Shift,104.+2.*Breath+3.*Settle);
                const FVector Left=N==2?FVector(Fold.X,-Fold.Y,Fold.Z):
                    FVector(AtSide.X,-AtSide.Y,AtSide.Z+(N==1?4.:0.));
                L=FMath::Lerp(L,Left,Resting);
                R=FMath::Lerp(R,N==1?Fold:AtSide,Resting);
                RollL=FMath::Lerp(RollL,N==2?34.:8.,Resting);
                RollR=FMath::Lerp(RollR,N==1?-34.:-8.,Resting);
                Fingers[0].Y+=(N==2?.31:.12)*Resting;
                Fingers[1].Y+=(N==1?.28:.12)*Resting;
                ChestLean+=(N==1?2.1:N==2?1.25:-.74)*Resting;
                Turn+=(N==3?5.:-3.)*Shift*Resting;
                Pitch-=(N==3?12.:N==1?5.:3.)*Resting;
            }
            break;
        }
        case 1: // One invitation. Shoulder leads, then the fingers draw inward.
        {
            const double U=T; // invite once, then wait for the player's answer
            const double Lift=MarketBeat(U,.04,.44,1.49,2.16);
            const double Curl=MarketBeat(U,.48,.86,.98,1.61);
            Fingers[1]=FVector(.62*Lift*(1.-Curl),Curl*.48+.10,0.);
            R=FMath::Lerp(R,FVector(44.-10.*Curl,19.+6.*Curl,125.+6.*Curl+N),Lift);
            RollR=-44.*Lift+15.*Curl;ChestLean+=2.3*Lift-2.*Curl;Turn-=4.*Lift;
            Pitch-=5.*MarketBeat(U,.25,.49,.59,.85);
            break;
        }
        case 2: // An open palm on the price, a smaller reply from the other side.
        {
            const double U=T;
            const double First=MarketBeat(U,.08,.56,1.25,2.18);
            const double Second=MarketBeat(U,1.06,1.58,2.15,2.95);
            const double Last=MarketBeat(U,3.4,3.75,4.04,4.51);
            Fingers[1].X=First+.65*Last;
            Fingers[0].X=.83*Second;
            R=FMath::Lerp(R,FVector(50.,11.+9.*Second,121.+5.*Second),First+.63*Last);
            L=FMath::Lerp(L,FVector(41.,-27.,117.),Second);
            RollR=-59.*First-30.*Last;RollL=44.*Second;
            ChestLean+=2.7*First+1.5*Last;Turn+=6.*(Second-First);
            Tilt+=1.8*(Second-First);Pitch+=2.6*Second-4.*Last;
            break;
        }
        case 3: // Three uneven taps above the opposite palm, then look up.
        {
            const double U=T;
            const double Hold=MarketBeat(U,.02,.59,2.77,3.49);
            const double Tap=MarketBeat(U,.64,.85,.93,1.13)+MarketBeat(U,1.17,1.38,1.46,1.69)
                +MarketBeat(U,1.87,2.06,2.19,2.52);
            L=FMath::Lerp(L,FVector(37.,-6.,108.),Hold);
            R=FMath::Lerp(R,FVector(37.,-.2-3.8*Tap,123.-8.*Tap),Hold);
            RollL=66.*Hold;RollR=36.*Hold;
            Focus=MarketBeat(U,0.,.33,2.44,2.83);
            Fingers[0].X=Hold;
            Fingers[1].Z=.72*Hold+.28*Tap;
            ChestLean+=5.*Hold;Turn-=3.*Hold;Tilt-=1.9*Hold;
            Pitch-=1.4*Tap;
            break;
        }
        case 4: // Gather, raise, present, hold. The prop stays with this hand.
        {
            const double Gather=MarketBeat(T,0.,.24,.38,.81);
            const double Extend=MarketEase(T,.29,.94)*(1.-.31*MarketEase(T,2.36,3.58));
            const double Settle=MarketBeat(T,.7,.94,1.,1.42);
            const double Reach=FMath::Clamp(Sight*.47,-21.,21.)*Radians;
            Fingers[1].Y=.61*Gather+.31*Extend;
            R=FMath::Lerp(R,FVector(31.,8.,105.),Gather);
            R=FMath::Lerp(R,FVector(57.*FMath::Cos(Reach),12.+46.*FMath::Sin(Reach),
                115.+1.7*Settle+.36*Breath),Extend);
            L=FMath::Lerp(L,FVector(32.,-5.,105.),Gather);
            ChestLean+=1.7*Gather+4.8*Extend+.6*Settle;
            Turn-=5.2*Extend;RollR=-65.*Extend;
            Focus=MarketBeat(T,0.,.21,.54,.98)+.48*Glance*Extend;
            break;
        }
        case 5: // Show where to look, without repeatedly pointing.
        {
            const double Indicate=MarketBeat(T,.21,.69,1.75,2.68);
            const double See=MarketBeat(T,0.,.35,1.21,1.88);
            const double Sign=M.PointSide;
            Fingers[Sign<0.?0:1].Z=Indicate;
            FVector& Hand=Sign<0.?L:R;
            Hand=FMath::Lerp(Hand,FVector(45.,Sign*38.,124.+3.*Stress),Indicate);
            Look+=22.*Sign*See;Pitch-=7.*See;Turn+=11.*Sign*Indicate;
            ChestLean+=2.*Indicate;Tilt-=2.*Sign*Indicate;
            break;
        }
        case 6: // Withdraw the hand halfway and hold the other elbow close.
        {
            const double Hold=MarketBeat(T,.12,.65,2.65,3.42);
            const double Stop=MarketBeat(T,.4,.75,.87,1.65);
            Fingers[1].X=Hold;
            Fingers[0].Y=.58*Hold;
            R=FMath::Lerp(R,FVector(22.+9.*Stop,11.,121.),Hold);
            L=FMath::Lerp(L,FVector(25.,-12.,108.),Hold);
            if(N==4)
            {
                const double CheckStreet=MarketBeat(T,.08,.41,.89,1.34);
                Look+=23.*CheckStreet;Pitch-=4.*Hold;
                Turn+=7.*CheckStreet;ChestLean+=4.*Hold;Tilt-=2.*Hold;
            }
            else
            {
                ChestLean-=3.*Hold;Turn-=6.*Hold;Tilt+=2.4*Hold;
                Look-=10.*Hold;Pitch-=9.*Hold-4.*Stop;
            }
            break;
        }
        default:
            Pitch-=8.*Glance;Look+=(N%2?13.:-11.)*Glance;
            break;
        }
        // Let gestures resolve even if the dialogue prompt remains open.
        // Keep the active hand level while it carries money or a fish.
        if(Gesture>0)
        {
            constexpr double Finish[]={0.,1.75,4.16,3.13,.98,2.18,3.05};
            const double End=Finish[FMath::Clamp(Gesture,0,6)];
            const bool Coins=N==4 && Gesture==3;
            const bool Offer=Gesture==4 || ((Gesture==2 || Gesture==6) && (N==1 || N==2));
            const double Left=Coins?0.:MarketEase(T,End,End+.93);
            const double Right=Offer?0.:MarketEase(T,End+.21,End+1.30);
            const double Side=Shift*(N%2?1.:-1.);
            L=FMath::Lerp(L,FVector(7.+3.*Side,-27.+1.8*Side,79.+.7*Breath),Left);
            R=FMath::Lerp(R,FVector(9.-3.*Side,26.+2.*Side,81.-.6*Breath),Right);
            RollL=FMath::Lerp(RollL,10.,Left);RollR=FMath::Lerp(RollR,-12.,Right);
            Fingers[0]=FMath::Lerp(Fingers[0],FVector(0.,.26,0.),Left);
            Fingers[1]=FMath::Lerp(Fingers[1],FVector(0.,.23,0.),Right);
        }
        // Leave the hand carrying coins or fish alone.
        FVector& FreeHand=N==4?R:L;
        FreeHand.X+=3.2*Stress;
        FreeHand.Z+=4.5*Stress-1.4*SettleBody;
        if(N==4)RollR-=12.*Stress;else RollL+=14.*Stress;
        double WalkLift=0.,WalkSide=0.;
        auto& Capture=MerchantCapture[N];
        const bool Speaking=Expression.Last>=0;
        const bool Listening=Gesture>0 || (InView && Expression.Attention>.24f);
        const bool Sorting=N==0 && !Gesture && !Leaving && (!Shopping[0].Finished || Tale.Open());
        Capture.Advance(N,Sec,StepDuration,M.Heading,N<4?Shopping[N].Speed:0.,WalkBlend,
            Speaking,Listening,Sorting,Arrived);
        const FVector Hip=Capture.Point(StreetClips::Pelvis);
        const FVector Shoulders=Capture.Point(StreetClips::RShoulder)-Capture.Point(StreetClips::LShoulder);
        const FVector Back=Capture.Point(StreetClips::Neck)-Hip;
        const FVector Gaze=Capture.Point(StreetClips::Nose)-Capture.Point(StreetClips::Head);
        const double ReadingBook=N==4 && !Gesture?MarketEase(FMath::Sin(M.Heading),.55,.95):0.;
        const double FreeLook=(1.-ReadingBook)*(1.-Focus)*(1.-Notice)*(1.-Glance)*(1.-Engage*.85);
        Look+=FMath::Clamp(FMath::Atan2(Gaze.Y,Gaze.X)/Radians,-43.,43.)*.47*FreeLook;
        Pitch+=FMath::Clamp(FMath::Atan2(Gaze.Z,Gaze.Size2D())/Radians+12.,-26.,22.)*.46*FreeLook;
        const double Loose=1.-FMath::Max(ReadingBook,Gesture?.73:Task*.82);
        const double BodyShare=(.20+.45*Loose)*(1.-.4*Engage);
        Turn+=BodyShare*FMath::Clamp(FMath::Atan2(-Shoulders.X,Shoulders.Y)/Radians,-19.,19.);
        Tilt-=BodyShare*FMath::Clamp(FMath::Atan2(Shoulders.Z,Shoulders.Size2D())/Radians,-10.,10.);
        ChestLean+=BodyShare*FMath::Clamp(FMath::Atan2(Back.X,Back.Z)/Radians,-9.,13.);
        // The lower body mesh exposes one shared fore-aft offset and a
        // separate lift per sandal. Drive it in phase with the same take.
        const double PivotWeight=MarketEase(FMath::Abs(Capture.Pose.TurnRate),.12,.58);
        const double Plant=1.-WalkBlend;
        const double FootWeight=FMath::Max(double(WalkBlend),PivotWeight*.22);
        const FVector LeftFoot=Capture.Point(StreetClips::LAnkle),RightFoot=Capture.Point(StreetClips::RAnkle);
        const double Support=FMath::Min(LeftFoot.Z,RightFoot.Z);
        float ShoePose[]={0.f,0.f,1.f,0.f,
            float(FMath::Clamp((RightFoot.X-LeftFoot.X)*.5*Size,-33.,33.)*FootWeight+PivotStep.Swing*Plant),
            float(FMath::Max(FMath::Clamp((LeftFoot.Z-Support-1.4)*Size,0.,13.)*FootWeight,PivotStep.Left*Plant)),
            float(FMath::Max(FMath::Clamp((RightFoot.Z-Support-1.4)*Size,0.,13.)*FootWeight,PivotStep.Right*Plant))};
        const float LowSole=FMath::Min(ShoePose[5],ShoePose[6]);
        ShoePose[5]-=LowSole;ShoePose[6]-=LowSole;
        Feet+=Base.RotateVector(FVector(PivotStep.PlantX,PivotStep.PlantY,0.))*Plant;
        for(const auto& Piece:M.Parts[0])if(Piece.IsValid())
            Piece->GetStaticMeshComponent()->SetCustomPrimitiveDataFloatArray(10,MakeArrayView(ShoePose));
        if(WalkBlend>0.)
        {
            WalkLift=WalkBlend*FMath::Clamp((Hip.Z-102.5)*.42,-1.6,1.6);
            RollL=FMath::Lerp(RollL,10.,WalkBlend);
            RollR=FMath::Lerp(RollR,-11.,WalkBlend);
            for(auto& CurlPose:Fingers)CurlPose=FMath::Lerp(CurlPose,FVector(0.,.26,0.),WalkBlend);
            ChestLean+=WalkBlend*1.5;
        }
        WalkSide=FMath::Clamp(Hip.Y*(.10+.17*WalkBlend),-1.25,1.25)*Loose;
        // Counterbalance at the waist. The root stays planted and the neck
        // absorbs a different fraction of the turn from the shoulders.
        Apply(0,Feet,Base);
        Turn+=PivotStep.Ribs/Radians;
        WalkSide+=PivotStep.Shift;
        WalkLift-=PivotStep.Drop;
        const FVector BodyAngles=M.Spine.Follow({-ChestLean,Turn,Tilt},9.,StepDuration,Snap);
        const FQuat Chest=Base*FRotator(BodyAngles.X,BodyAngles.Y,BodyAngles.Z).Quaternion();
        const FVector Waist=Feet+Base.RotateVector(J[1]+FVector(.16*Breath,.99*Shift+WalkSide,.29*Breath+WalkLift));
        auto OnChest=[&](FVector P){return Waist+Chest.RotateVector(P-J[1]);};
        Apply(1,Waist,Chest);
        Focus*=1.-.84*Expression.Attention;
        Pitch+=1.15*Expression.Brow-.87*Expression.Accent;
        // A small settling nod answers the previous speaker. Let the gaze
        // move first and take only a fraction of a saccade into the neck.
        const double Listen=Expression.Thought*(1.-WalkBlend);
        Pitch-=3.9*Listen;
        Look+=4.6*Expression.BrowSide+8.*Expression.YawAim;
        Tilt+=2.1*Expression.Smile+3.8*Expression.BrowSide;
        Pitch+=8.*Expression.PitchAim;
        Look=FMath::Lerp(Look,-4.,Focus);
        Pitch=FMath::Lerp(Pitch,-29.,Focus);
        Look=FMath::Lerp(Look,PivotStep.Head/Radians,MarketEase(FMath::Abs(PivotStep.Head),.06,.48));
        const FVector EyeAngles=M.Eyes.Follow({FMath::Clamp(Pitch,-31.,23.),FMath::Clamp(Look,-68.,68.),
            -.48*Tilt+.8*FMath::Sin(.98*Time)},16.,StepDuration,Snap);
        const FQuat Skull=Base*FRotator(EyeAngles.X,EyeAngles.Y,EyeAngles.Z).Quaternion();
        const FVector Slip=M.Hair.Follow({FMath::Clamp(-M.Eyes.Velocity.Y/116.,-1.,1.),
            FMath::Clamp(M.Eyes.Velocity.X/77.,-1.,1.),0.},22.,StepDuration,Snap);
        const float Locks[]={float(Slip.X),float(Slip.Y)};
        for(const auto& Item:Expression.Grooms)if(Item.IsValid())
            Item->SetCustomPrimitiveDataFloatArray(20,MakeArrayView(Locks));
        // A saccade leads the heavier skull when looking up from the counter.
        Portraits[N].LeadYaw=float(FMath::Clamp((Look-EyeAngles.Y)*Radians,-.103,.103));
        Portraits[N].LeadPitch=float(FMath::Clamp((Pitch-EyeAngles.X)*Radians-.049*Focus,-.102,.081));
        Apply(2,OnChest(J[2]),Skull);
        DriveMerchantHead(N,OnChest(J[2]),Skull,MarketEyes[N]-J[2],Sec);
        const FVector Twist=M.Twist.Follow({RollL,RollR,0.},14.,StepDuration,Snap);
        const FQuat LocalBody=Base.Inverse()*Chest;
        const bool RightOccupied=Gesture==4 || ((Gesture==2 || Gesture==6) && (N==1 || N==2));
        const bool LeftOccupied=N==4 && Gesture==3;
        constexpr double Release[]={0.,1.87,4.13,3.15,1.03,2.29,3.02};
        const double FinishAt=Release[FMath::Clamp(Gesture,0,6)];
        const double ReleaseWeight=Gesture?MarketEase(T,FinishAt,FinishAt+1.1):1.-Task;
        float Reaching[2]={0.f,0.f};
        for(int Side=0;Side<2;++Side)
        {
            const FVector Shoulder=J[3+Side],Elbow=J[5+Side],Hand=MarketHands[N][Side];
            const FVector Upper=Elbow-Shoulder,Lower=Hand-Elbow;
            const double A=Upper.Size(),B=Lower.Size();
            FVector MocapHand,UpperArm;
            Capture.Arm(Side,Shoulder,A,B,LocalBody,MocapHand,UpperArm);
            const bool Supporting=Side?RightOccupied:LeftOccupied;
            const double Influence=Supporting?0.:(1.-ReadingBook)*ReleaseWeight;
            Reaching[Side]=float((1.-Influence)*(1.-WalkBlend));
            // Preserve each performer's authored resting silhouette. Blend in
            // the full reach for work and the alternating arms for travel.
            const double RestShare=N==0?.46:N==1?.58:N==2?.62:N==3?.74:.51;
            double Share=FMath::Lerp(RestShare,.38,Capture.UpperBody);
            Share=FMath::Lerp(Share,.94,FMath::Max(Capture.Handling,double(WalkBlend)))*Influence;
            FVector PalmTarget=FMath::Lerp((Side?R:L)*Size,MocapHand,Share);
            if(N==0 && !Leaving)
                PalmTarget.Z=FMath::Max(PalmTarget.Z,80.*MarketEase(PalmTarget.X,16.,28.));
            const FVector Goal=M.Palm[Side].Follow(PalmTarget,18.+13.*WalkBlend,StepDuration,Snap);
            const FVector Aim=(Goal-Shoulder).GetSafeNormal();
            const double Reach=FMath::Clamp((Goal-Shoulder).Size(),.35*(A+B),.964*(A+B));
            // Preserve limb lengths by intersecting two spheres. Transport
            // the rest bend plane with the reach to keep both elbows outside.
            const double Along=(A*A+Reach*Reach-B*B)/(2.*Reach);
            const double Bend=FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
            const FVector Rest=(Hand-Shoulder).GetSafeNormal();
            const FVector Pole=(Upper-Rest*FVector::DotProduct(Upper,Rest)).GetSafeNormal();
            const FVector Neutral=FQuat::FindBetweenNormals(Rest,Aim).RotateVector(Pole);
            const FVector Projected=UpperArm-Aim*FVector::DotProduct(Aim,UpperArm);
            const FVector MeasuredPole=Projected.GetSafeNormal();
            // Suppress ambiguous bend planes near full extension or opposite
            // the rest pole, where a linear average could flip the elbow.
            const double Agreement=FVector::DotProduct(Neutral,MeasuredPole);
            const double PoleWeight=Share*.76*MarketEase(Projected.Size(),.10,.42)*MarketEase(Agreement,-.85,-.08);
            const FVector Normal=FMath::Lerp(Neutral,MeasuredPole,PoleWeight).GetSafeNormal();
            // Crossing the torso to count change can fold the elbow through
            // the tunic. Swivel the bend plane clear of the ribs without
            // changing the hand target or stretching either segment.
            const FVector Center=Shoulder+Aim*Along;
            const FVector Initial=Center+Normal*Bend;
            const double Sign=Side?1.:-1.;
            const double Depth=(Initial.X-J[1].X)/(25.*Size);
            const double Width=(Sign*Shoulder.Y+5.8*Size)*FMath::Sqrt(FMath::Max(0.,1.-Depth*Depth));
            const double Swivel=Sign*FMath::Clamp((Width-Sign*Initial.Y)/FMath::Max(1.,Bend*.81),0.,.64);
            const FVector BendGuide=Center+FQuat(Aim,Swivel).RotateVector(Normal)*A;
            FVector Joint,Tip;
            Capture.Solve(Shoulder,Elbow,Shoulder+Aim*Reach,BendGuide,A,B,Joint,Tip);
            const FQuat Arm=FQuat::FindBetweenNormals(Upper/A,(Joint-Shoulder).GetSafeNormal());
            const FQuat LowerSwing=FQuat::FindBetweenNormals(Lower/B,(Tip-Joint).GetSafeNormal());
            // Roll about the forearm, not the world X axis. Use the actual
            // transformed palm center for any prop being passed to the player.
            const FVector Axis=LowerSwing.RotateVector((MarketWrists[N][Side]-Elbow).GetSafeNormal());
            const FQuat Forearm=FQuat(Axis,(Side?Twist.Y:Twist.X)*Radians)*LowerSwing;
            M.Contact[Side]=OnChest(Joint+Forearm.RotateVector(Lower));
            Apply(3+Side,OnChest(Shoulder),Chest*Arm);
            Apply(5+Side,OnChest(Joint),Chest*Forearm);
            const FVector Curl=M.Digits[Side].Follow(Fingers[Side],26.,StepDuration,Snap);
            const double Weight=1./FMath::Max(1.,Curl.X+Curl.Y+Curl.Z);
            const float Grips[]={float(Curl.X*Weight),float(Curl.Y*Weight),float(Curl.Z*Weight)};
            for(const auto& Piece:M.Parts[5+Side])if(Piece.IsValid())
                Piece->GetStaticMeshComponent()->SetCustomPrimitiveDataFloatArray(17,MakeArrayView(Grips));
        }
        const bool Dressed=Embody(N,true,Feet,M.Heading,Chest,Skull,Reaching,FVector2D(Twist.X,Twist.Y)*Radians,Sec,Dt);
        for(const auto& List:M.Parts)
            for(const auto& Piece:List)if(Piece.IsValid() && Piece->IsHidden()!=Dressed)Piece->SetActorHiddenInGame(Dressed);
    }

    // Older villagers have a single rigid pose. Base the lean, loading of the
    // planted side and head-height change on distance traveled, excluding cuts.
    void MerchantStride(int I,double Sec,float Dt,FVector& Loc,double& Facing,FQuat& Sway,
                        const FResidentTurn* Route=nullptr)
    {
        auto& S=StreetStep[I];
        const double StepDuration=FMath::Clamp(double(Dt),.0001,.12);
        const FVector Travelled=Loc-S.Prev;
        const double Distance=Travelled.Size2D();
        const bool Cut=S.Last<0 || Sec<S.Last || Sec-S.Last>.3 || Distance>StepDuration*910.+4.;
        S.Prev=Loc;S.Last=Sec;
        auto& PivotStep=FacingTurns[PierCount+I];
        if(Route)PivotStep=*Route;
        else if(Cut)PivotStep.Reset(Facing);
        if(Cut){S.Pace=0.;S.Angle=Facing;S.Phase=I*1.81;return;}
        const double Speed=Distance/StepDuration;
        const double Run=MarketEase(Speed,175.,470.);
        const double Stride=125.+93.*Run;
        S.Phase=FMath::Fmod(S.Phase+2.*UE_DOUBLE_PI*Distance/Stride,2.*UE_DOUBLE_PI);
        S.Pace+=(MarketEase(Speed,4.,93.)-S.Pace)*(1.-FMath::Exp(-13.*StepDuration));
        const double TargetYaw=Speed>21.?FMath::Atan2(Travelled.Y,Travelled.X):Facing;
        if(!Route)PivotStep.Advance(PierCount+I,TargetYaw,Walk.Journal?0.:StepDuration,Speed>21.);
        S.Angle=PivotStep.Yaw;
        const double Weight=FMath::Sin(S.Phase)*S.Pace;
        Facing=S.Angle+.044*Weight;
        if(S.Pace<.001)return;
        const FVector Sideways(-FMath::Sin(S.Angle),FMath::Cos(S.Angle),0.);
        Loc+=Sideways*(Weight*1.38);
        Loc.Z+=(1.2+1.1*Run)*S.Pace*(1.-FMath::Cos(2.*S.Phase));
        const FVector Ahead(FMath::Cos(S.Angle),FMath::Sin(S.Angle),0.);
        Sway=FQuat(Sideways,(.023+.052*Run)*S.Pace)*FQuat(Ahead,.013*Weight)*Sway;
    }
