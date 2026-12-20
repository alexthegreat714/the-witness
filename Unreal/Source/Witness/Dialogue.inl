// Dialogue is positioned in the world, including the caller and the nearby
// street exchange. Never hold gameplay for the end of a line.
    TWeakObjectPtr<UAudioComponent> FisherSpeech;
    FString CurrentCue,PendingCue;
    float OfferDelay=0;
    bool MutedCast=FParse::Param(FCommandLine::Get(),TEXT("NoFisherVoice"));
    FVector SpeechAnchor=FVector::ZeroVector;
    TWeakObjectPtr<USoundAttenuation> VoiceFalloff[3];
    UAudioComponent* VoiceAt(USoundWave* Wave,const FVector& Mouth,float Level,float From=0.f,bool Street=false)
    {
        // On the lake the external camera can be 9 m behind the oarsmen.
        // Give them a larger near field without carrying shore voices offshore.
        const int Zone=Street?0:Fisher.Offshore()?2:1;
        auto* Settings=VoiceFalloff[Zone].Get();
        if(!Settings)
        {
            Settings=NewObject<USoundAttenuation>();
            VoiceFalloff[Zone]=Settings;
            auto& A=Settings->Attenuation;
            A.bAttenuate=true;A.bSpatialize=true;
            A.AttenuationShape=EAttenuationShape::Sphere;
            A.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
            A.AttenuationShapeExtents=FVector(Zone==2?920.:Street?185.:310.,0.,0.);
            A.FalloffDistance=Street?1015.f:1340.f;
            // Avoid hard-panning across the listener when passing shoulder to shoulder.
            A.NonSpatializedRadiusStart=115.f;
            A.NonSpatializedRadiusEnd=32.f;
            A.bAttenuateWithLPF=true;
            A.LPFRadiusMin=float(A.AttenuationShapeExtents.X)+100.f;
            A.LPFRadiusMax=A.LPFRadiusMin+A.FalloffDistance*.88f;
            A.LPFFrequencyAtMin=18000.f;A.LPFFrequencyAtMax=3400.f;
        }
        return UGameplayStatics::SpawnSoundAtLocation(Active.Get(),Wave,Mouth,FRotator::ZeroRotator,
            Level,1.f,From,Settings);
    }
#include "StreetSpeech.inl"

    void CallFromRoad(USoundWave* Wave)
    {
        if(MutedCast || !Active.IsValid())return;
        if(auto* Voice=RoadSpeech.Get())Voice->FadeOut(.08f,0.f);
        FVector From=Tale.Bank?Banks::Lane[7].Where:Banks::Lane[0].Where;
        if(FVector::Dist2D(From,Walk.Location)>970.)From=Walk.Location+FVector(-222.,-145.,55.);
        RoadSpeech=VoiceAt(Wave,From,.74f);
    }
    FVector SpeakerPoint(const TCHAR* Actor)const
    {
        auto Is=[Actor](const TCHAR* Name){return FCString::Strcmp(Actor,Name)==0;};
        if(Fisher.Offshore())
        {
            const FQuat Turn=FQuat(FVector::UpVector,Lake.Bearing)*FQuat(FVector::RightVector,-Lake.Pitch.X)*
                FQuat(FVector::ForwardVector,Lake.Roll.X);
            return Lake.Pos+Turn.RotateVector(Is(TEXT("Hanan"))?FVector(-136,-17,158):FVector(102,25,158));
        }
        // Use the actual actor transform, not authored idle positions. The
        // five stall rigs have local origins at their feet; resident meshes
        // were baked in world coordinates and then cloned for each villager.
        FVector Point=SpeechAnchor;
        double Closest=650.*650.;
        auto Try=[&](const FVector& P)
        {
            const double Distance=FVector::DistSquared(P,SpeechAnchor);
            if(Distance<Closest){Closest=Distance;Point=P;}
        };
        static const TCHAR* const Roles[]={TEXT("Miriam"),TEXT("Widow"),TEXT("Salter"),TEXT("Cook"),TEXT("Clerk")};
        for(int I=0;I<UE_ARRAY_COUNT(Merchants);++I)
        {
            if(!Merchants[I].Visible || !Is(Roles[I]))continue;
            for(const auto& Head:Merchants[I].Parts[2])if(Head.IsValid())
            {
                Try(Head->GetActorTransform().TransformPosition(FVector(11,0,I<2?142.:151.)));
                break;
            }
        }
        for(int I=0;I<UE_ARRAY_COUNT(Extras);++I)
        {
            if(!Is(ResidentRole(I)))continue;
            for(const auto& Part:Extras[I])if(Part.IsValid() && !Part->IsHidden())
            {
                const auto Feet=Shore::Bodies[Banks::People[I].Model].Feet;
                Try(Part->GetActorTransform().TransformPosition(Feet+FVector(0,0,151.)));
                break;
            }
        }
        return Point;
    }
    FVector CurrentMouth()const
    {
        if(PlayingTake<0)return SpeechAnchor;
        // Family exchanges share a single file. Follow each speaker at the
        // same phoneme boundary used by the facial performance.
        int Slot=PlayingTake;
        const float Local=Sync.IsValid() && Sync->Position>=0.f?Sync->Position:
            float(Active->GetTimeSeconds()-StartSpeech);
        while(Slot+1<UE_ARRAY_COUNT(Acting::Takes) && CurrentCue==Acting::Takes[Slot+1].Key &&
              Local>=Acting::Takes[Slot+1].Start)++Slot;
        return SpeakerPoint(Acting::Takes[Slot].Actor);
    }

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
            // Keep offscreen lines at the original story mark as the player
            // walks away. A newly selected objective may already be far away.
            SpeechAnchor=FishPanel && KinPage==0?FisherTalkAt.Where:NetMark.Where;
            if(!Fisher.Active() || FVector::DistSquared(SpeechAnchor,Walk.Location)>550.*550.)
                SpeechAnchor=Walk.Location+FVector(98.,-55.,52.);
            const TCHAR* Actor=TEXT("");
            for(const auto& Take:Acting::Takes)if(Key==Take.Key){Actor=Take.Actor;break;}
            const FVector Mouth=SpeakerPoint(Actor);
            FisherSpeech=VoiceAt(Sound,Mouth,.86f);
            BeginTake(Key);
            if(Test)UE_LOG(LogTemp,Display,TEXT("FISHER_VO %s duration=%.2f audio=%d xyz=%.0f,%.0f,%.0f"),*Key,Sound->GetDuration(),int(FisherSpeech.IsValid()),Mouth.X,Mouth.Y,Mouth.Z);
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
        MixStreet();
        if(auto* Line=FisherSpeech.Get())if(Line->IsPlaying())Line->SetWorldLocation(CurrentMouth());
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
