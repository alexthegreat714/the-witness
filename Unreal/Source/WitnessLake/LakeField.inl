// A prompt and its associated shortcut share one line. Conversations never
// acquire the camera, lock movement or choose a reply on the player's behalf.
void ALakeHUD::Context(const ALakeMission& M,APlayerController* PC)
{
    using namespace LakeUI;
    const auto& S=*M.Story;
    const float W=Canvas->ClipX,H=Canvas->ClipY,U=H/720.f;
    const float Right=.964f*W;
    const bool Choice=!S.Choices.IsEmpty();
    const bool Chat=!S.Words.IsEmpty();
    const double Seconds=GetWorld()->GetTimeSeconds();
    if(LastPrice!=M.Coin){if(!LastPrice.IsEmpty())TradeAt=Seconds;LastPrice=M.Coin;}
    if(!bPicking&&!M.Coin.IsEmpty()&&(Seconds-TradeAt<4||Choice||Shows()==2||!M.IsA<ATownDay>()||M.Prompt.Contains(TEXT("Trade"))))
    {
        const float Size=14;
        const float Width=W*.38f;
        const float Depth=Write(M.Coin,0,0,Size,FLinearColor::Transparent,false,Width);
        const float Top=Chat?H*.265f:H*.946f-Depth;
        DrawRect(Soot,W*.03f,Top-6*U,FMath::Min(Width,M.Coin.Len()*Size*.68f*U)+24*U,Depth+11*U);
        Write(M.Coin,W*.03f+12*U,Top,Size,Brass,false,Width);
    }
    if(bPicking)return;
    float Bottom=H*.93f;
    if(Chat)
    {
        const FString* Known=S.Voices.Find(S.Speaker);
        FString Who=Known?*Known:S.Speaker.IsEmpty()||S.Speaker==TEXT("player")?FString(TEXT("You")):S.Speaker==TEXT("ezra")&&!S.Journal.Num()&&M.IsA<ANightCatch>()?FString(TEXT("The man")):S.Speaker.Left(1).ToUpper()+S.Speaker.Mid(1);
        const float Size=S.bWhisper?14:16;
        const float Mid=Choice?.294f*W:.5f*W;
        const float Max=Choice?W*.47f:W*.62f;
        const float Span=FMath::Min(Max,S.Words.Len()*Size*.68f*U)+22*U;
        float Height=Write(S.Words,0,0,Size,FLinearColor::Transparent,false,Max);
        DrawRect(Soot,Mid-Span*.5f,H*.941f-Height,Span,Height+.021f*H);
        Write(S.Words,Mid,H*.95f,Size,Bone,true,Max,true);
        Write(Who,Mid,H*.95f-Height-H*.041f,12,Brass,true);
        if(!Choice)Bottom=H*.95f-Height-H*.075f;
    }
    if(Choice)
    {
        // Put longer decisions on two or more lines without abbreviating the stakes.
        static const TCHAR* Keys[]={TEXT("E"),TEXT("Q"),TEXT("F"),TEXT("C"),TEXT("G"),TEXT("X")};
        const float Width=W*.387f;
        const float X=Right-Width;
        const int32 Count=S.Choices.Num();
        const int32 First=0;
        const float Font=Count>4?13.5f:15.f;
        for(int32 I=FMath::Min(Count,First+6)-1;I>=First;--I)
        {
            FString Row=S.Choices[I];Row.RemoveFromStart(TEXT("["));Row.RemoveFromEnd(TEXT("]"));
            const float Span=Width-U*66;
            const float Height=Write(Row,0,0,Font,FLinearColor::Transparent,false,Span)+U*13;
            Bottom-=Height;
            DrawRect(Soot,X,Bottom,Width,Height);
            DrawRect(Brass,X,Bottom+U*5,1.6f*U,Height-U*10);
            Write(Keys[I-First],X+22*U,Bottom+6*U,Font,Brass,true);
            Write(Row,X+42*U,Bottom+6*U,Font,Bone,false,Span);
            Bottom-=3*U;
        }
        return;
    }
    if(M.Prompt.IsEmpty())return;
    FString Action=M.Prompt,Key,Subject;
    // A resident's name alone is a look hint. Keep it in Guided only.
    if(M.IsA<ATownDay>()&&Shows()!=2&&!Action.Contains(TEXT("  "))&&Action.Contains(TEXT(", ")))return;
    const bool Start=Action.StartsWith(TEXT("Start \""))&&Action.EndsWith(TEXT("Yes"));
    if(Start)
    {
        int32 Last;
        if(Action.FindLastChar('"',Last)&&Last>7){Key=TEXT("E");Action=TEXT("Begin  /  ")+Action.Mid(7,Last-7);}
    }
    if(Key.IsEmpty())
    {
        if(Action.StartsWith(TEXT("Hold E   "))){Key=TEXT("Hold E");Action.RightChopInline(9);}
        else if(Action.StartsWith(TEXT("E   "))){Key=TEXT("E");Action.RightChopInline(4);}
        else if(Action.Contains(TEXT("     E   ")))
        {
            FString A,B;Action.Split(TEXT("     E   "),&A,&B);
            if(!A.IsEmpty()&&!B.IsEmpty()){Key=TEXT("E");Subject=A;Action=B;}
        }
    }
    if(!Subject.IsEmpty()){int32 End;if(Subject.FindChar(',',End))Subject.LeftInline(End);}
    const float Font=14.f;
    const float Lead=Key.IsEmpty()?0.f:Key.Len()>1?72*U:32*U;
    const float Width=FMath::Min(W*.54f,Lead+U*(34+FMath::Max(Action.Len(),Subject.Len())*Font*.645f));
    const float Span=Width-Lead-U*24;
    const float NameHeight=Subject.IsEmpty()?0:21*U;
    const float Height=Write(Action,0,0,Font,FLinearColor::Transparent,false,Span)+NameHeight+14*U;
    const float X=Right-Width,Y=Bottom-Height;
    DrawRect(Soot,X,Y,Width,Height);
    if(!Key.IsEmpty())Write(Key,X+13*U,Y+7*U+NameHeight,Font,Brass,false);
    if(!Subject.IsEmpty())Write(Subject,X+13*U+Lead,Y+5*U,12,Brass,false,Span);
    Write(Action,X+13*U+Lead,Y+7*U+NameHeight,Font,Bone,false,Span);
}
void ALakeWalker::LampTick(float Dt)
{
    // A clay travel lamp carried from the sash. The oil surface stays level.
    if(bRiding||bSwims||bSeated)bHandLight=false;
    if(!bHandLight&&!TravelLight.IsValid())return;
    if(!TravelLight.IsValid())
    {
        auto* Model=LakeKit(TEXT("Lamp"));
        if(!Model){bHandLight=false;return;}
        auto* Lamp=NewObject<UStaticMeshComponent>(this);
        Lamp->SetMobility(EComponentMobility::Movable);Lamp->SetStaticMesh(Model);Lamp->SetCastShadow(false);
        Lamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);Lamp->SetCanEverAffectNavigation(false);
        Lamp->RegisterComponent();TravelLamp=Lamp;
        auto* Light=NewObject<UPointLightComponent>(this);
        Light->SetMobility(EComponentMobility::Movable);Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetIntensity(0);Light->SetAttenuationRadius(480);Light->SetSourceRadius(4);
        Light->SetLightColor(FLinearColor(1.f,.42f,.13f));Light->SetCastShadows(true);
        Light->RegisterComponent();TravelLight=Light;
    }
    PocketBlend=FMath::FInterpConstantTo(PocketBlend,bHandLight?1.f:0.f,Dt,4.5f);
    auto* Light=TravelLight.Get();
    const bool Body=Traveller&&Traveller->Body.IsValid()&&bShoulder&&Reach>.31f;
    if(auto* Lamp=TravelLamp.Get())Lamp->SetVisibility(Body&&PocketBlend>.02f);
    Light->SetVisibility(PocketBlend>.02f);
    if(PocketBlend<.02f)return;
    const double T=GetWorld()->GetTimeSeconds();
    const FRotator Dir(0,Body?BodyYaw:GetControlRotation().Yaw,0);
    FVector Centre=GetActorLocation()+FVector(0,0,13-31*LowPose);
    if(Body&&Traveller->Body->DoesSocketExist(TEXT("pelvis")))Centre=Traveller->Body->GetSocketLocation(TEXT("pelvis"));
    const FVector To=Centre+Dir.RotateVector(FVector(21,-12.-1.1*FMath::Sin(T*3),-11+9*PocketBlend));
    if(auto* Lamp=TravelLamp.Get())Lamp->SetWorldLocationAndRotation(To,Dir);
    Light->SetWorldLocation(To+Dir.RotateVector(FVector(6,0,10)));
    float Daylight=1.f;
    for(TActorIterator<ALakeMission> It(GetWorld());It;++It)
    {
        Daylight=FMath::SmoothStep(0.f,11.f,-float(It->Mood().SunPitch));
        break;
    }
    Light->SetIntensity(FMath::Lerp(1.f,.055f,Daylight)*PocketBlend*(3.6f+.18f*FMath::Sin(17.1*T)+.09f*FMath::Cos(24.3*T)));
}
void ALakeHUD::Kit(const ATownDay* Day,APlayerController* PC)
{
    using namespace LakeUI;
    auto* Me=Cast<ALakeWalker>(PC->GetPawn());
    if(!Me||!Day||!Day->bAfter||Me->bSwims||Me->bSeated||Day->Occupied()||Day->bShowerActive||!Day->Story->Choices.IsEmpty())
    {bPicking=false;return;}
    const bool Held=PC->IsInputKeyDown(EKeys::Tab);
    if(!Held&&!bPicking)return;
    if(!bPicking){PickTool=-1;bPicking=true;}
    if(Hit(PC,EKeys::Up))PickTool=0;
    if(Hit(PC,EKeys::Right))PickTool=1;
    if(Hit(PC,EKeys::Down))PickTool=2;
    if(Hit(PC,EKeys::Left))PickTool=3;
    if(Hit(PC,EKeys::MouseScrollDown)||Hit(PC,EKeys::MouseScrollUp))
        PickTool=(PickTool<0?(Hit(PC,EKeys::MouseScrollDown)?0:3):(PickTool+4+(Hit(PC,EKeys::MouseScrollDown)?1:-1))%4);
    if(!Held)
    {
        bPicking=false;
        if(PickTool==0&&!Me->bRiding)Me->bHandLight=!Me->bHandLight;
        if(PickTool==1&&!Me->bRiding)Me->bCallFromKit=true;
        if(PickTool==2||PickTool==3)
        {
            Page=0;Pan=-1;bMap=PickTool==3;bFromPause=bPause=false;
            UGameplayStatics::SetGamePaused(this,true);
        }
        UE_LOG(LogTemp,Display,TEXT("LAKE kit choice=%d lamp=%d"),PickTool,int(Me->bHandLight));
        return;
    }
    const float W=Canvas->ClipX,H=Canvas->ClipY,U=H/720.f,CX=W*.5f,CY=H*.50f;
    const TCHAR* Names[]={Me->bHandLight?TEXT("Put out lamp"):TEXT("Oil lamp"),TEXT("Whistle"),TEXT("Journal"),TEXT("Map")};
    DrawRect(FLinearColor(.002f,.012f,.015f,.24f),0,0,W,H);
    // Continuous coverage at both rims. A single draw includes all wedges.
    TArray<FCanvasUVTri> Wedges;Wedges.Reserve(4*40*4);
    const auto Point=[&](float A,float Radius){return FVector2D(CX+U*Radius*FMath::Cos(A),CY+U*Radius*FMath::Sin(A));};
    for(int I=0;I<4;++I)
    {
        const bool Selected=PickTool==I&&!(Me->bRiding&&I<2);
        const float A=(I-1)*PI/2;
        for(int K=0;K<40;++K)
        {
            const float T=A-.756f+1.512f*K/40,End=T+1.512f/40;
            auto Arc=[&](float Inner,float Outer,FLinearColor Shade)
            {
                FCanvasUVTri Q{};
                Q.V0_Color=Q.V1_Color=Q.V2_Color=Shade;
                Q.V0_Pos=Point(T,Inner);Q.V1_Pos=Point(T,Outer);Q.V2_Pos=Point(End,Outer);
                Wedges.Add(Q);Q.V1_Pos=Q.V2_Pos;Q.V2_Pos=Point(End,Inner);Wedges.Add(Q);
            };
            Arc(101,187,Selected?FLinearColor(.13f,.075f,.025f,.94f):FLinearColor(.004f,.011f,.015f,.87f));
            Arc(187,Selected?191:188,Selected?Brass:Mist);
        }
    }
    FCanvasTriangleItem Ring(Wedges,GWhiteTexture);Ring.BlendMode=SE_BLEND_Translucent;Canvas->DrawItem(Ring);
    for(int I=0;I<4;++I)
    {
        const float A=(I-1)*PI/2;
        const bool Locked=Me->bRiding&&I<2;
        Write(Names[I],CX+U*144*FMath::Cos(A),CY+U*(144*FMath::Sin(A)-12),14,Locked?Mist*.5f:PickTool==I?Brass:Bone,true);
    }
    DrawRect(Soot,CX-U*101,CY-21*U,202*U,42*U);
    Write(PickTool<0?TEXT("Travel kit"):Me->bRiding&&PickTool<2?TEXT("Dismount first"):TEXT("Release to use"),CX,CY-13*U,14,Bone,true);
    Write(TEXT("Arrows or wheel    /    Hold Tab"),CX,H*.823f,14,Bone,true);
}
