// One nearby exchange can be heard above the crowd. The director owns its
// story clock even if no audio device is present or a player arrives late.
    struct FStreetCue
    {
        const TCHAR *Key,*Speaker,*Words;
        float Duration;
        int First,Count;
    };
    static const FStreetCue& StreetCue(int Scene,int Line,const int8 (**Frames)[5]=nullptr)
    {
#include "StreetVoice.inl"
        static_assert(UE_ARRAY_COUNT(Lines)==15*5);
        static const FStreetCue Empty={TEXT(""),TEXT(""),TEXT(""),0.f,0,0};
        if(Frames)*Frames=Poses;
        if(Scene<0 || Scene>=15 || Line<0 || Line>=5)return Empty;
        return Lines[5*Scene+Line];
    }
    static float StreetDuration(int Scene,int Line){return StreetCue(Scene,Line).Duration;}
    static const TCHAR* StreetActor(int Scene,int Line){return StreetCue(Scene,Line).Speaker;}
    static const TCHAR* StreetWords(int Scene,int Line){return StreetCue(Scene,Line).Words;}
    static float StreetPose(int Scene,int Line,float TimeSeconds,float* Out)
    {
        const int8 (*Frames)[5]=nullptr;
        const auto& Cue=StreetCue(Scene,Line,&Frames);
        const float At=(TimeSeconds-.03f)*60.f;
        if(!Out || !Cue.Count)return 0.f;
        // Preserve the resident's resting expression in the recorded silence
        // before and after the line. The generic talking jaw stays disabled.
        Out[0]=Out[1]=0.f;
        if(At<0.f || At>=Cue.Count-1)return 0.f;
        const int Frame=Cue.First+int(At);
        auto Value=[&](int Channel,int Offset=0)
        {
            const int A=FMath::Clamp(Frame+Offset,Cue.First,Cue.First+Cue.Count-1);
            const int B=FMath::Min(A+1,Cue.First+Cue.Count-1);
            return FMath::Lerp(float(Frames[A][Channel]),float(Frames[B][Channel]),At-int(At))/120.f;
        };
        // Keep bilabial closures sharp as the jaw eases through nearby vowels.
        // Carry the turn of the lip into the syllable just ahead of the sound.
        const float Open=Value(0);
        const float Seal=1.f-float(MarketEase(Open,.012,.125));
        const float Glide=.44f*Open+.28f*(Value(0,-1)+Value(0,1));
        const float Shape=.5f*Value(1)+.35f*Value(1,1)+.15f*Value(1,-1);
        const float Accent=Value(4);
        const float Side=Line%2?-.81f:.86f;
        Out[0]=FMath::Lerp(Glide,Open,Seal)*.91f;
        Out[1]=Shape*(1.f-.72f*Seal);
        const float Blend=float(MarketEase(At,0.,7.)*MarketEase(Cue.Count-1-At,0.,10.));
        Out[2]=FMath::Lerp(Out[2],Value(2)-.048f*Shape,Blend);
        Out[3]=FMath::Lerp(Out[3],Value(3),Blend);
        Out[11]=FMath::Lerp(Out[11],Side*.12f*Accent,Blend);
        Out[12]=FMath::Lerp(Out[12],.035f+.061f*Accent+.046f*FMath::Max(0.f,Out[2]),Blend);
        Out[13]=FMath::Lerp(Out[13],Side*(.037f*Accent+.052f*(Value(1,-1)-Value(1,1))),Blend);
        // Anticipate the beat by ~100 ms for arm and shoulder motion.
        return .25f*Value(4,4)+.5f*Value(4,6)+.25f*Value(4,8);
    }

    TWeakObjectPtr<UAudioComponent> StreetSpeech,RoadSpeech;
    Banks::FStreetEar StreetEar;
    bool StreetDucked=false,SpeechFocused=false,SpeechMuffled=false;
    void StopStreet()
    {
        if(auto* Audio=StreetSpeech.Get())
        {
            if(Test)UE_LOG(LogTemp,Display,TEXT("STREET_STOP"));
            Audio->FadeOut(.1f,0.f);
        }
        StreetSpeech.Reset();
        StreetDucked=SpeechFocused=SpeechMuffled=false;
    }
    void MixStreet()
    {
        if(auto* Audio=StreetSpeech.Get())
        {
            const bool Busy=(FisherSpeech.IsValid() && FisherSpeech->IsPlaying()) ||
                (RoadSpeech.IsValid() && RoadSpeech->IsPlaying());
            const bool Focus=StreetEar.Focus && !Busy;
            if(Busy!=StreetDucked || Focus!=SpeechFocused || StreetEar.Muffled!=SpeechMuffled)
            {
                if(Test && Busy!=StreetDucked)UE_LOG(LogTemp,Display,TEXT("STREET_DUCK %d"),int(Busy));
                StreetDucked=Busy;SpeechFocused=Focus;SpeechMuffled=StreetEar.Muffled;
                // Let the same voice recede or come into focus in mid-line.
                // Story dialogue always has priority over listening.
                Audio->SetLowPassFilterEnabled(SpeechMuffled);
                if(SpeechMuffled)Audio->SetLowPassFilterFrequency(1150.f);
                Audio->AdjustVolume(Busy?.095f:.22f,(Busy?.2f:Focus?1.34f:1.f)*(SpeechMuffled?.32f:1.f));
            }
        }
    }
    void SpeakStreet(int Scene,int Line,const FVector& Mouth,float Elapsed=0.f)
    {
        StopStreet();
        const auto& Cue=StreetCue(Scene,Line);
        if(MutedCast || !Active.IsValid() || Elapsed>=Cue.Duration || !*Cue.Key)return;
        const FString Path=FString::Printf(TEXT("/Game/FirstCatch/Banks/Voice/Street/%s.%s"),Cue.Key,Cue.Key);
        if(auto* Wave=LoadObject<USoundWave>(nullptr,*Path))
        {
            StreetSpeech=VoiceAt(Wave,Mouth,.75f,FMath::Max(Elapsed,0.f),true);
            if(Test)UE_LOG(LogTemp,Display,TEXT("STREET_VO %s duration=%.2f audio=%d offset=%.3f xyz=%.0f,%.0f,%.0f"),
                Cue.Key,Wave->GetDuration(),int(StreetSpeech.IsValid()),Elapsed,Mouth.X,Mouth.Y,Mouth.Z);
            MixStreet();
        }
        else UE_LOG(LogTemp,Warning,TEXT("Missing street VO %s"),Cue.Key);
    }
