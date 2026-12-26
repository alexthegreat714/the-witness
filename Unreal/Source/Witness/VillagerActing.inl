// Speech, blinking and stall work for the recorded villagers.
    void Express(FVillager& Who,const FExpression& E,double Now)
    {
        if(!Who.Mind.IsValid())return;
        const float Blink=float(MarketBeat((Now-E.BlinkAt)*E.BlinkSpeed,0.,.065,.096,.219));
        const float Across=FMath::Clamp(E.EyeYaw*2.1f,-.34f,.34f);
        const float Up=FMath::Clamp((E.EyePitch-.04f*Blink)*2.2f,-.31f,.27f);
        const float Lip=FMath::Clamp(E.Smile+E.Articulation,-.53f,.66f);
        const float Side=FMath::Clamp(E.LipSide+E.CornerLead,-.17f,.17f);
        const float Purse=.54f*E.Roundness;
        auto& C=Who.Mind->Curves;
        C.Reset();
        auto Put=[&C](const TCHAR* Name,float L,float R)
        {
            C.Emplace(FName(*FString::Printf(TEXT("CTRL_expressions_%sL"),Name)),FMath::Clamp(L,0.f,1.f));
            C.Emplace(FName(*FString::Printf(TEXT("CTRL_expressions_%sR"),Name)),FMath::Clamp(R,0.f,1.f));
        };
        C.Emplace(FName(TEXT("CTRL_expressions_jawOpen")),FMath::Clamp(.62f*E.Jaw,0.f,1.f));
        Put(TEXT("mouthCornerPull"),Lip+Side,Lip-Side);
        Put(TEXT("mouthCornerDepress"),-Lip-Side,-Lip+Side);
        Put(TEXT("mouthLipsPurseU"),Purse,Purse);
        Put(TEXT("mouthLipsPurseD"),Purse*.88f,Purse*.88f);
        Put(TEXT("browRaiseIn"),E.Brow+E.BrowSide,E.Brow-E.BrowSide);
        Put(TEXT("browRaiseOuter"),.73f*E.Brow+E.BrowSide,.73f*E.Brow-E.BrowSide);
        Put(TEXT("browDown"),-E.Brow-E.BrowSide,-E.Brow+E.BrowSide);
        Put(TEXT("eyeBlink"),Blink,Blink);
        Put(TEXT("eyeSquintInner"),E.LidTone,E.LidTone);
        Put(TEXT("eyeLookLeft"),-Across,-Across);
        Put(TEXT("eyeLookRight"),Across,Across);
        Put(TEXT("eyeLookUp"),Up,Up);
        Put(TEXT("eyeLookDown"),-Up,-Up);
    }
    // Follow the stall's own acting: where the chest and head point, and where each palm works.
    bool Embody(int N,bool On,const FVector& Feet,double Heading,const FQuat& Chest,const FQuat& Skull,
               const float (&Reach)[2],const FVector2D& Twist,double Sec,float Dt)
    {
        static const TCHAR* Names[]={TEXT("Miriam"),TEXT("Widow"),TEXT("Salter"),TEXT("Cook"),TEXT("Clerk")};
        static const bool Off=FParse::Param(FCommandLine::Get(),TEXT("NoVillager"));
        static const auto* Use=IConsoleManager::Get().FindConsoleVariable(TEXT("Witness.Villager"));
        auto& T=Traders[N];
        if(Off || !On || (Use && !Use->GetInt())){T.Show(false);return false;}
        if(!T.Tried){T.Who=Names[N];T.Start(Active.Get());}
        if(!T.Actor.IsValid() || !T.Anim.IsValid())return false;
        T.Place(Feet,Heading,Dt);
        const FTransform Here=T.Actor->GetActorTransform();
        const FQuat In=Here.GetRotation().Inverse(),Back=FQuat(FVector::UpVector,Heading).Inverse();
        auto& Act=T.Anim->Act;
        Act.On=true;
        Act.Chest=In*(Chest*Back)*Here.GetRotation();
        Act.Skull=In*(Skull*Back)*Here.GetRotation();
        for(int S=0;S<2;++S)
        {
            Act.Palm[S]=Here.InverseTransformPosition(Merchants[N].Contact[S]);
            Act.Reach[S]=FMath::Clamp(Reach[S],0.f,1.f);
            Act.Twist[S]=float(S?Twist.Y:Twist.X);
        }
        Express(T,Portraits[N],Sec);
        T.Show(true);
        return true;
    }
