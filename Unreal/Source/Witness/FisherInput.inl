double PatrolX()const{return -1380.+915.*FMath::Sin(Attempt*.77);}
    void WalkToNet(APlayerController* PC,float Dt)
    {
        FVector Dest(NetMark.Where.X,0,Walk.Location.Z);
        if(Fisher.Mode==2 && Fisher.Scene==0)Dest.X-=147.;
        if(AtArbel())
        {
            Dest.Y=NetMark.Where.Y;
            if(Fisher.Scene==14 && Ascent)
            {
                const FVector A=PathPoint(Ascent-1),B=PathPoint(Ascent);
                const double U=FMath::Clamp((Walk.Location.X-109-A.X)/(B.X-A.X),0.,1.);
                Dest.X=FMath::Lerp(A.X,B.X,U);
                Dest.Y=FMath::Lerp(A.Y,B.Y,U*(.55+.45*U*(3-2*U)));
            }
            if(Fisher.Scene>=15)Dest.X=-5050;
        }
        if(Fisher.InCity())
        {
            const bool InSquare=Fisher.Scene>=19;
            Dest.Y=InSquare?West::South+19000:NetMark.Where.Y;
            if(!InSquare || Walk.Location.Y<West::South+18860)Dest.X=0;
        }
        const auto Direction=(Dest-Walk.Location).GetSafeNormal();
        const bool Here=CloseTo(NetMark)&&FVector::Dist2D(Dest,Walk.Location)<(AtArbel()?48.:92.);
        const double Angle=(Here?NetMark.Where-Walk.Location:Direction).Rotation().Yaw;
        PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),FRotator(Here?-11:-4,Angle,0),Dt,8.f));
        if(Here){if(++Signal>=7)Driving=false;}
        else PC->GetPawn()->AddMovementInput(Direction,AtArbel()?.83f:1.f);
        if(Test && ++TravelLog%24==0)UE_LOG(LogTemp,Display,TEXT("FEET %d/%d %.0f %.0f %.0f"),Fisher.Scene,Ascent,Walk.Location.X,Walk.Location.Y,Walk.Location.Z);
    }
    // A reply can already have advanced the quest to another place. Keep the
    // conversation attached to the person here until their reply is dismissed.
    Shore::FStop FisherTalkAt{};
    void OpenFisherTalk()
    {
        FisherTalkAt=NetMark;
        FishPanel=true;
    }
    void CloseFisherReply(APlayerController* PC,bool ContinueHere,bool WalkedAway=false)
    {
        const int Last=ReadBeat;ReadBeat=-1;FishPanel=false;Attempt=0;Noticed=false;
        if(Last==16){Travel(PC,{0,West::South+16350,155},90);ArrivalCover=1.3f;}
        if(Last==20)Travel(PC,{-4930,0,158},0);
        if(Last==28){ReturnToLand(PC);Walk.Say(TEXT("AT THE FORD"),Fisher.Company(),7);return;}
        SetGoal();
        if(Last==26 && !WalkedAway){KinPage=-1;FishPanel=true;}
        else if(ContinueHere && Last!=27 && CloseTo(NetMark) && !Dealing() && Fisher.Scene!=13 && InTime())
        {
            // The player pressed E to continue with another speaker here.
            InkMission(16+Fisher.Scene);
            OpenFisherTalk();
        }
    }
    void FishInput(APlayerController* PC,float Dt,int N,bool Confirm,bool Cancel)
    {
        auto Key=[&](const FKey& K){return PC->WasInputKeyJustPressed(K);};
        if(Fisher.Offshore()){Skiff(PC,Dt,N,Confirm);return;}
        UpHill(PC);
        if(FishPanel)
        {
            Grace=FMath::Max(0.f,Grace-Dt);
            if(ReadBeat>=0)
            {
                if(Confirm || Cancel)CloseFisherReply(PC,!Cancel);
                return;
            }
            if(Cancel){ResetCast();FishPanel=false;KinPage=0;return;}
            if(KinPage==-1)
            {
                if(N>=1 && N<=8){Errand=N==8?0:N;KinPage=0;FishPanel=false;SetGoal();}
                return;
            }
            if(KinPage)
            {
                if(Confirm && Fisher.Kin.Page(Tale,KinPage).Count==1)N=1;
                if(!N)return;
                const int Next=Fisher.Kin.Resolve(Tale,KinPage,N);
                if(Next<0){Grace=2;return;}
                KinPage=Next;Grace=0;
                if(!Next){Errand=0;SetGoal();FishPanel=false;}
                SaveCamp();return;
            }
            if(Confirm && Fisher.Count()==1)N=1;
            if(!N || N>Fisher.Count())return;
            const int Was=Fisher.Scene;
            if(!Fisher.Choose(Tale,N)){Grace=2;return;}
            if(Was==11 && Coat){Tale.Reputation(3,1);Tale.Reputation(0,-1);Coat=false;}
            ReadBeat=Was;Grace=0;
            if(Was==28)
            {
                FishPanel=false;ReadBeat=-1;
                ReturnToLand(PC);CallByName();
                Walk.Say(TEXT("THREE DAYS LATER   /   THE JORDAN"),Fisher.Company(),7);
            }
            else SetGoal();
            SaveCamp();return;
        }
        Grace=FMath::Max(0.f,Grace-Dt);
        if(Fisher.Mode==3)
        {
            if(Key(EKeys::K)){KinPage=-1;FishPanel=true;Walk.Remaining=0;return;}
            if(Key(EKeys::B) && (Lake.Aboard || Lake.AtBeach(Walk.Location)))
            {
                if(Lake.Aboard)Lake.Leave();else if(Fisher.Kin.Boat)Lake.Board(PC);
                else {SpeakCue(TEXT("BoatLost"));Walk.Say(TEXT("HANAN"),TEXT("They took her. Ask the clerk what we still owe."));}
                return;
            }
            if(Lake.Aboard){if(Key(EKeys::V))Lake.Mode=1-Lake.Mode;return;}
        }
        if(Fisher.Mode==2 && (Fisher.Scene==8 || Fisher.Scene==11 || Fisher.Scene==20))
        {
            Attempt+=Dt;
            if(Key(EKeys::C) && Fisher.Scene!=20)Coat=!Coat;
            const bool Chase=Fisher.Scene==20;
            if(!Noticed && (Chase?Attempt>8.:!Coat && PatrolSeesPlayer()))
            {
                Noticed=true;
                if(Chase){Tale.Wanted++;Fisher.Seen=FMath::Min(Fisher.Seen+1,10);}
                else Fisher.Seen=FMath::Min(Fisher.Seen+1,10);
                Walk.Say(TEXT("THE WATCH"),Chase?TEXT("A guard catches your sleeve. The men at the gate know your face."):TEXT("The man at the corner has seen you."),3);
                SaveCamp();
            }
        }
        if(Survey && Key(EKeys::P)){Driving=true;Signal=0;}
        if(Survey && Driving && !(Supporting() && Grip<=0))WalkToNet(PC,Dt);
        if(!Confirm && !(Fisher.Mode==1 && Fisher.Watch==FNet::Launch && Key(EKeys::B)))return;
        if(!CloseTo(NetMark))return;
        Driving=false;Walk.Remaining=0;
        // Choosing a family lead only sets a goal. Even at a closed stall,
        // approaching and pressing the action key discovers the place.
        InkMission(Fisher.Mode==1?Fisher.Watch:Errand?48+Errand:16+Fisher.Scene);
        if(!CheckAppointment())return;
        if(Fisher.Mode!=1)
        {
            if(StreetAction(PC))return;
            KinPage=Errand;OpenFisherTalk();
            return;
        }
        switch(Fisher.Watch)
        {
        case FNet::Family:StepNight(FNet::Nets,TEXT("HANAN"),TEXT("Seventeen years old and you still leave the heavy end to your brother. Get the net."));break;
        case FNet::Nets:StepNight(FNet::Oars,TEXT("ELEAZAR"),TEXT("I'll take that. Get the oars. Father mended the split one."));break;
        case FNet::Oars:StepNight(FNet::Lamp,TEXT("HANAN"),TEXT("Your mother will ask me if you took the lamp."));break;
        case FNet::Lamp:StepNight(FNet::Launch,TEXT("ELEAZAR"),TEXT("Smell the oil? She used the good kind."));break;
        case FNet::Launch:
            Lake.Board(PC);
            if(Lake.Aboard)StepNight(FNet::Row,TEXT("HANAN"),TEXT("Pull past the breakwater. The water's warm by the springs."));
            break;
        case FNet::Carry:
            Fisher.FinishNight(Tale);
            SpeakCue(TEXT("Dawn"));
            Walk.Say(TEXT("DAWN   /   MIRIAM"),TEXT("I'll stay with him. Your sister's down at the shore trying to sort the catch."),6);
            SetGoal();SaveCamp();break;
        default:break;
        }
    }
