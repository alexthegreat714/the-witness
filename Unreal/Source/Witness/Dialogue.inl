// One foreground dialogue channel. Never hold gameplay for the end of a line.
    TWeakObjectPtr<UAudioComponent> FisherSpeech;
    FString CurrentCue,PendingCue;
    float OfferDelay=0;
    bool MutedCast=FParse::Param(FCommandLine::Get(),TEXT("NoFisherVoice"));

    void StopCast()
    {
        PlayingTake=-1;Sync.Reset();
        if(auto* Sound=FisherSpeech.Get())Sound->FadeOut(.075f,0.f);
        FisherSpeech.Reset();
    }
    void SpeakCue(const FString& Key,bool Repeat=false)
    {
        if(MutedCast || !Active.IsValid())return;
        if(!Repeat && CurrentCue==Key && FisherSpeech.IsValid() && FisherSpeech->IsPlaying())return;
        StopCast();
        CurrentCue=Key;
        if(Key.IsEmpty())return;
        const FString Path=TEXT("/Game/FirstCatch/Banks/Voice/Fisher/")+Key+TEXT(".")+Key;
        if(auto* Sound=LoadObject<USoundWave>(nullptr,*Path))
        {
            FisherSpeech=UGameplayStatics::SpawnSound2D(Active.Get(),Sound,.86f);
            BeginTake(Key);
            if(Test)UE_LOG(LogTemp,Display,TEXT("FISHER_VO %s duration=%.2f audio=%d"),*Key,Sound->GetDuration(),int(FisherSpeech.IsValid()));
        }
        else UE_LOG(LogTemp,Warning,TEXT("Missing Fisher VO %s"),*Key);
    }
    void ResetCast()
    {
        StopCast();CurrentCue.Reset();PendingCue.Reset();OfferDelay=0;
    }
    void NightVoice(int To,const TCHAR* Speaker)
    {
        const TCHAR* Keys[]={TEXT(""),TEXT("Nets"),TEXT("Oars"),TEXT("Lamp"),TEXT("Launch"),
            TEXT("Row"),TEXT("CastNet"),TEXT("Haul"),TEXT("Gale"),TEXT("Rescue"),
            TEXT("Secret"),TEXT("Elders"),TEXT("Clear"),TEXT("Carry")};
        static_assert(UE_ARRAY_COUNT(Keys)==FNet::Carry+1);
        if(To==FNet::Gale && FCString::Strcmp(Speaker,TEXT("THE SQUALL"))==0){ResetCast();return;}
        SpeakCue(To==FNet::CastNet && Fisher.Catch?TEXT("SecondCast"):
            To==FNet::Patrol && Fisher.Side==2?TEXT("Brother"):
            To==FNet::Land && Fisher.Spotted?TEXT("Spotted"):Keys[To]);
    }
    FString OfferCue()const
    {
        const int U=Counter.Units;
        switch(Fisher.Scene)
        {
        case 0:return Counter.Error?TEXT("SortError"):Counter.Sorted==0?TEXT("Sort0"):Counter.Sorted==1?TEXT("Sort1"):TEXT("Sort2");
        case 1:return Counter.Error?TEXT("WeightError"):Counter.Phase?TEXT("Price"):TEXT("Weight");
        case 2:return U==0?TEXT("Widow0"):U==1?TEXT("Widow1"):TEXT("Widow2");
        case 3:return U==1?TEXT("Salt1"):U==2?TEXT("Salt2"):TEXT("Salt3");
        case 4:return Fisher.Record[0]==2?TEXT("Catfish"):TEXT("Mullet");
        case 5:return Counter.Phase==0?TEXT("Toll"):Counter.Phase==2?TEXT("Clerk"):TEXT("Compare");
        case 6:return U==3?TEXT("Oven"):TEXT("Bread");
        case 16:return TEXT("Moon");
        default:return {};
        }
    }
    FString PanelCue()const
    {
        if(!FishPanel || KinPage!=0)return {};
        if(ReadBeat>=0)return ReplyCue(ReadBeat,Fisher.Record[ReadBeat]);
        switch(Fisher.Scene)
        {
        case 7:case 8:case 9:case 10:case 12:case 15:case 17:case 18:case 19:
        case 20:case 21:case 22:case 25:case 27:return FString::Printf(TEXT("Scene%d"),Fisher.Scene);
        default:return {};
        }
    }
    static FString ReplyCue(int Scene,int Answer)
    {
        // Only voiced outcomes have an asset. Keep action descriptions silent.
        switch(Scene*10+Answer)
        {
        case 2:case 12:case 23:case 31:case 32:case 42:case 43:case 52:
        case 71:case 82:case 83:case 91:case 92:case 121:case 151:case 152:
        case 163:case 192:case 193:case 221:case 222:case 241:case 251:
            return FString::Printf(TEXT("Reply%d_%d"),Scene,Answer);
        default:return {};
        }
    }
    void CastTick(APlayerController* PC,float Dt)
    {
        if(MutedCast || Walk.Journal)return;
        if(!Counter.Working && !FishPanel){PendingCue.Reset();OfferDelay=0;return;}
        const FString Cue=Counter.Working?OfferCue():PanelCue();
        if(PC->WasInputKeyJustPressed(EKeys::V) && !Cue.IsEmpty())
        {
            PendingCue=Cue;OfferDelay=0;SpeakCue(Cue,true);return;
        }
        if(PendingCue!=Cue)
        {
            const bool Changing=Counter.Working && !PendingCue.IsEmpty();
            PendingCue=Cue;
            OfferDelay=Changing?.20f:0.f;
            if(!Changing){SpeakCue(Cue,true);return;}
        }
        if(OfferDelay>0 && (OfferDelay-=Dt)<=0)SpeakCue(Cue);
    }
