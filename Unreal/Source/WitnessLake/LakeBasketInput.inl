// Called only from ATownDay::Talks, in isolated non-rendering Development runs.
// Change position and send the player's actions. Never set money, the job or the catch.
if(!FirstBasketQA::Route().IsEmpty())
{
    const FString& Run=FirstBasketQA::Route();
    const bool Earn=Run==TEXT("earn"),Home=Run==TEXT("home"),Check=Run==TEXT("check");
    const bool Early=Earn&&FParse::Param(FCommandLine::Get(),TEXT("LakeStray"));
    const auto Abort=[&](const TCHAR* Why){
        UE_LOG(LogTemp,Error,TEXT("BASKET %s step=%d speech=%d menu=%s prompt=%s"),Why,Step0,Speech,*FString::Join(Menu,TEXT(",")),*Prompt);
        FPlatformMisc::RequestExit(false);
    };
    const auto Passed=[&](){
        Checkpoint();
        UE_LOG(LogTemp,Display,TEXT("BASKET done note [%s]"),LakeShiftClock::BasketNote(*this));
        UE_LOG(LogTemp,Display,TEXT("BASKET complete %s day=%d state=%d purse=%d pot=%d fish=%d"),*Run,Folk->Date,
            int32(Story->FirstBasket),Has,Story->Number(TEXT("pot")),Fish);
        FPlatformMisc::RequestExit(false);
    };
    if(In>75){Abort(TEXT("stalled"));return true;}
    Calm=Hum=120;
    if(In<.7f)return true;
    if(Earn&&Story->BasketReady()){Passed();return true;}
    if(!bPlaced)
    {
        bPlaced=true;
        // Observe the real checkpoint before the test driver moves to market time.
        UE_LOG(LogTemp,Display,TEXT("BASKET loaded note [%s]"),LakeShiftClock::BasketNote(*this));
        if(Early||!Earn||!FParse::Param(FCommandLine::Get(),TEXT("LakeTestQuick")))
        {
            Folk->Jump(Early?6.15f:9.8f);Last=Folk->Hour;
        }
        UE_LOG(LogTemp,Display,TEXT("BASKET town note [%s]"),LakeShiftClock::BasketNote(*this));
        Since=0;Step0=Early?10:0;
        return true;
    }
    Since+=Dt;
    if(Since<.4f)return true;
    H.bNext=true;
    if(Speech==Quiet)
    {
        if((Home&&Step0==2)||(!Earn&&!Home&&!Check&&Step0==10)||(Check&&Step0==3)){Passed();return true;}
        const bool Hire=Earn&&Step0>=9;
        if(Earn&&Step0==3)Step0=4;
        if(Earn&&Step0==9)Step0=10;
        if(Home&&Step0==0)Step0=1;
        const FDweller* Target=Folk->People.FindByPredicate([&](const FDweller& D){
            return Home?IsMother(D):Hire?(D.House==TEXT("H2")&&D.Name==TEXT("Nebat")):IsNahum(D);
        });
        if(!Target||!About(*Target))
        {
            if(Since>5.f)Abort(TEXT("missing resident"));
            return true;
        }
        if(Folk->Facing(Eyes,Way)!=Target||bOffered)
        {
            if(Earn&&Step0==0&&FParse::Param(FCommandLine::Get(),TEXT("LakeTestQuick")))
            {Abort(TEXT("needs reposition at first stall"));return true;}
            const FVector Aim=Target->Now.GetLocation()+FVector(0,0,(Target->Doing==1?115:130)*Target->Size);
            const FVector Front=Target->Now.GetRotation().RotateVector(FVector(0,1,0));
            const float Angle=FMath::Fmod(FMath::FloorToInt(Since*2)*45.f,360.f);
            Place(Metres(Target->Now.GetLocation()+Front.RotateAngleAxis(Angle,FVector::UpVector)*175),Aim);
            return true;
        }
        H.bUse=true;
    }
    else if(Speech==Hires&&Story->Choices.Num())
    {
        H.Pick=Story->Choices.IndexOfByPredicate([](const FString& V){return V.Contains(TEXT("I'll pull my weight"));});
        if(!Earn||H.Pick<0){Abort(TEXT("could not get a berth"));return true;}
        if(Early)
        {
            if(Folk->Hour>=6.8f){Abort(TEXT("missed early departure"));return true;}
            UE_LOG(LogTemp,Display,TEXT("BASKET dawn hire %.3f"),Folk->Hour);
        }
    }
    else if(Menu.Num())
    {
        if(Menu.Num()>6){Abort(TEXT("unreachable trade row"));return true;}
        const TCHAR* Key=TEXT("");
        if(Earn)
        {
            switch(Step0)
            {
                case 0:Key=TEXT("bargain");break;
                case 1:Key=TEXT("less");break;
                case 2:Key=TEXT("done");break;
                case 4:Key=TEXT("bargain");break;
                case 5:Key=TEXT("back");break;
                case 6:Key=TEXT("work");break;
                case 7:Key=TEXT("promise");break;
                case 8:Key=TEXT("done");break;
            }
            if((Step0==4&&(!Story->MarketTerms.Num()||bLess||Menu.Contains(TEXT("deliver"))))||
               (Step0==5&&Menu.Contains(TEXT("less"))))
            {Abort(TEXT("refusal or pre-existing catch"));return true;}
        }
        else if(Home)Key=TEXT("share");
        else if(Check)
        {
            if(Menu.Contains(TEXT("work"))||Menu.Contains(TEXT("deliver"))||Menu.Contains(TEXT("sell")))
            {Abort(TEXT("repeated delivery"));return true;}
            if(Step0==2){Folk->Hour=18.3f;Key=TEXT("a");}
            else if(Step0==0)Key=TEXT("bargain");
            else
            {
                if(Menu.Contains(TEXT("less"))||Menu.Contains(TEXT("more"))||!bMore||!bLess)
                {Abort(TEXT("lost quotes on Continue"));return true;}
                Key=TEXT("back");
                // Exercise a stale purchase on the next frame.
            }
        }
        else
        {
            const TCHAR* Path[]={TEXT("bargain"),TEXT("less"),TEXT("bargain"),TEXT("more"),TEXT("sell"),TEXT("deliver"),TEXT("b"),TEXT("bargain"),TEXT("back")};
            if(Step0==5&&(Menu.Contains(TEXT("sell"))||Fish!=1||!bMore||!bLess)){Abort(TEXT("reserved catch"));return true;}
            if(Step0==6&&(Menu.Contains(TEXT("deliver"))||Fish!=0)){Abort(TEXT("double payment"));return true;}
            Key=Step0<9?Path[Step0]:TEXT("done");
        }
        H.Pick=Menu.IndexOfByKey(Key);
        if(H.Pick<0){Abort(Key);return true;}
        ++Step0;
    }
}
