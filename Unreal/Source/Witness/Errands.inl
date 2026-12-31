// Local streets are authored in cm. Use the open aisle between the shop fronts.
// Never move the actual interaction targets or use a global modulo-time patrol.
    struct FVisit
    {
        FVector Position=FVector::ZeroVector,Home=FVector::ZeroVector;
        double Wait=0,Speed=0,Travel=0,Heading=0,Blend=0,Blocked=0,Offset=0;
        int Leg=-1,Visit=0,Choice=0;
        bool Started=false,Returning=false,Finished=false,Dwelling=false;
        FRandomStream Dice;
        FResidentTurn Pivot;
        // The sandal bearing weight, and how far ahead of the hips it is, in
        // bind centimetres. The other one mirrors it. Both rest 7 cm out.
        bool Right=true;
        double Reach=7.,From=7.,Air=0.,Size=1.,Aside=0.;
        double HalfStep()const{return 26.*FMath::Clamp(Blend,.36,1.);}
        double Carry()const{return FMath::Clamp((From-Reach)/(From+HalfStep()),0.,1.);}
        double Cycle()const{return (Right?0.:.5)+.5*Carry();}
        // Move the planted sandal back by exactly the distance walked. Slow
        // steps are shorter, so nothing slides while setting off or stopping.
        // Rounding a corner, the inside step shortens, the outside one lengthens
        // and the hips swing wide of the route until the next few steps.
        void Gait(double Distance,double Across,double Turned,double Dt)
        {
            const double Moving=FMath::Clamp(Blend,0.,1.);
            const double TurnLock=FMath::Clamp(Blend*2.5,0.,1.);
            Aside-=(Across/Size)*Moving + Reach*Turned*TurnLock;
            Aside=FMath::Clamp(Aside*(1.-FMath::Min(1.,0.45*Dt)),-14.,14.);
            Reach+=(Right?12.:-12.)*Turned*TurnLock;
            if(Distance>0.)
            {
                if(Air<=0.)
                {
                    if(Reach<0.){Right=!Right;Reach=-Reach;}
                    From=Reach;
                }
                Reach-=Distance/Size;
                if(Reach<=-HalfStep()){Right=!Right;Reach=-Reach;From=Reach;}
            }
            Air=FMath::Clamp(Air+(Distance>0.?7.:-7.)*Dt,0.,1.);
        }
        void Soles(double Bias,double& Swing,double& Left,double& RightLift)const
        {
            const double Plant=1.-FMath::Clamp(Blend,0.,1.);
            const double Rise=FMath::Sin(Carry()*3.141592653589793);
            const double Lift=7.*Rise*Rise*Air*FMath::Min(1.,.45+Blend);
            Swing=(Right?Reach:-Reach)-Bias+Pivot.Swing*Plant;
            Left=(Right?Lift:0.)+Plant*Pivot.Left;
            RightLift=(Right?0.:Lift)+Plant*Pivot.Right;
            const double Low=FMath::Min(Left,RightLift);
            Left-=Low;RightLift-=Low;
        }
    };
    FVisit Pier[UE_ARRAY_COUNT(Shore::Bodies)],LaneWalk[UE_ARRAY_COUNT(Banks::People)],WestWalk[UE_ARRAY_COUNT(West::Actors)],Shopping[4];

    void ResetErrands()
    {
        ResetStreet();
        for(auto& T:FacingTurns)T=FResidentTurn{};
        for(auto& T:CounterTurns)T=FResidentTurn{};
        for(auto& V:Pier)V=FVisit{};
        for(auto& V:LaneWalk)V=FVisit{};
        for(auto& V:WestWalk)V=FVisit{};
        for(auto& V:Shopping)V=FVisit{};
    }
    // Only the lower garment and sandals need footfall offsets. Keep face and
    // voice blendshapes on their own materials. Slots 0..9 belong to the face.
    template<class List>
    void FitSteps(const List& Parts)
    {
        for(const auto& Piece:Parts)if(Piece.IsValid())
        {
            auto* C=CastChecked<AStaticMeshActor>(Piece.Get())->GetStaticMeshComponent();
            if(!C->GetStaticMesh())continue;
            FString Name=C->GetStaticMesh()->GetName();
            if(!Name.Contains(TEXT("_Root_")) && !Name.Contains(TEXT("_Residents_")) && !Name.Contains(TEXT("_Retouched_")))continue;
            const TCHAR* Kind=Name.Contains(TEXT("_Cloth"))?TEXT("Cloth"):TEXT("Skin");
            FString Path=FString::Printf(TEXT("/Game/FirstCatch/Banks/Footfall/Surfaces/M_%s.M_%s"),Kind,Kind);
            if(auto* Mat=LoadObject<UMaterialInterface>(nullptr,*Path))
            {
                C->SetMaterial(0,Mat);
                C->SetBoundsScale(1.4f);
            }
        }
    }
    // Irises and brows are separate meshes, under a pixel across a street away.
    static bool TrimDetail(UStaticMeshComponent* C)
    {
        const FString Name=C->GetStaticMesh()?C->GetStaticMesh()->GetName():FString();
        if(!Name.Contains(TEXT("_Iris")) && !Name.Contains(TEXT("_Brow")))return false;
        C->SetCastShadow(false);
        C->SetCullDistance(2800.f);
        return true;
    }
    static FVector PlantOffset(const FVisit& V,double Yaw)
    {
        const auto& P=V.Pivot;
        const double C=FMath::Cos(Yaw),S=FMath::Sin(Yaw);
        return FVector(C*P.PlantX-S*P.PlantY,S*P.PlantX+C*P.PlantY,0.)*(1.-FMath::Clamp(V.Blend,0.,1.))+
            FVector(-S*V.Aside,C*V.Aside,0.);
    }
    // Which pose slots a body section reads. Mesh names never change, so look
    // each one up once instead of building strings for every part each frame.
    enum { StepPart=1,GripPart=2,FacePart=4,SkinPart=8 };
    static int PartKind(const UStaticMesh* Mesh)
    {
        static TMap<TObjectKey<UStaticMesh>,int> Known;
        if(!Mesh)return 0;
        if(const int* Found=Known.Find(Mesh))return *Found;
        const FString Name=Mesh->GetName();
        int Kind=0;
        if(Name.Contains(TEXT("_Root_")) || Name.Contains(TEXT("_Residents_")) || Name.Contains(TEXT("_Retouched_")))Kind|=StepPart;
        if(Name.Contains(TEXT("_Hands_")) || Name.EndsWith(TEXT("_Retouched_Cloth")))Kind|=GripPart;
        if(Name.StartsWith(TEXT("SM_Resident")) || Name.EndsWith(TEXT("_Face_Iris")))Kind|=FacePart;
        else if(Name.Contains(TEXT("_Residents_Skin")))Kind|=SkinPart;
        return Known.Add(Mesh,Kind);
    }
    // Pose a body that is on screen, or near enough to throw a shadow into view.
    template<class List>
    bool Watched(const List& Parts)const
    {
        if(!FApp::CanEverRender())return true;
        for(auto& Piece:Parts)if(Piece.IsValid())
        {
            if(Piece->WasRecentlyRendered(.4f))return true;
            const auto* C=CastChecked<AStaticMeshActor>(Piece.Get())->GetStaticMeshComponent();
            if(FVector::DistSquared2D(C->Bounds.Origin,Walk.Location)<FMath::Square(900.))return true;
        }
        return false;
    }
    // Every move is sent to the renderer. Skip those under a fifth of a pixel,
    // or a few centimetres for a body that nobody can see.
    void Settle(AActor* Part,const FVector& Place,const FQuat& Turn,bool Seen)const
    {
        const auto* Viewer=Active->GetFirstPlayerController();
        const double Slack=!Seen?5.:Viewer && Viewer->PlayerCameraManager?
            FVector::Dist(Place,Viewer->PlayerCameraManager->GetCameraLocation())*.00015:0.;
        if(FVector::Dist(Part->GetActorLocation(),Place)+200.*Turn.AngularDistance(Part->GetActorQuat())<Slack)return;
        Part->SetActorLocationAndRotation(Place,Turn,false,nullptr,Leap(Part,Place));
    }
    template<class List>
    void Footfall(const List& Parts,const FVisit& V,int Model)
    {
        if(!Watched(Parts))return;
        const bool Shop=Model<0;
        const auto& Body=Shore::Bodies[Shop?0:Model];
        double Angle=Shop?0.:Body.Heading;
        double Swing,AirLeft,AirRight;
        V.Soles(Shop?3.:7.,Swing,AirLeft,AirRight);
        float Values[]={Shop?0.f:float(Body.Feet.X),Shop?0.f:float(Body.Feet.Y),
            float(FMath::Cos(Angle)),float(FMath::Sin(Angle)),float(Swing),
            float(AirLeft),float(AirRight)};
        for(auto& Piece:Parts)if(Piece.IsValid())
        {
            auto* C=CastChecked<AStaticMeshActor>(Piece.Get())->GetStaticMeshComponent();
            // The expression rig uses slots 10 through 13 on faces. Only
            // hems, sandals and skin sections consume this step cycle.
            if(PartKind(C->GetStaticMesh())&StepPart)
                C->SetCustomPrimitiveDataFloatArray(10,MakeArrayView(Values));
        }
    }
    static double StreetHeight(double X,double Y)
    {
        return 2.9*FMath::Sin(.009*X+.002*Y)+2.*FMath::Cos(.017*Y-.004*X)+
            1.3*FMath::Sin(.039*X+.013*Y)+.66*FMath::Sin(.053*Y)+FMath::Max(0.,-X-3100.)*.018;
    }
    // Match the actual street triangles in galilee_model.py, not the height
    // function between vertices. The original shore models have baked soles.
    static double LaneFloor(double X,double Y)
    {
        constexpr double DX=9300./160.,DY=10400./174.;
        const double U=(X+6540.)/DX,V=(Y+5200.)/DY;
        const int A=FMath::FloorToInt(U),B=FMath::FloorToInt(V);
        const double S=U-A,T=V-B,X0=A*DX-6540.,Y0=B*DY-5200.;
        const double Right=StreetHeight(X0+DX,Y0),Top=StreetHeight(X0,Y0+DY);
        return S+T<=1.?S*Right+T*Top+(1.-S-T)*StreetHeight(X0,Y0):
            (1.-T)*Right+(1.-S)*Top+(S+T-1.)*StreetHeight(X0+DX,Y0+DY);
    }
    static double BakedGround(const FVector& Sole)
    {
        const double Edge=1900.+68.*FMath::Sin(.005*Sole.Y)+43.*FMath::Sin(.012*Sole.Y);
        return StreetHeight(Sole.X,Sole.Y)-.108*FMath::Max(0.,Sole.X-Edge+360.);
    }
    bool InConversation()const
    {
        return FishPanel || Counter.Working || Walk.Weaving || Walk.Remaining>0 || Job>=0 ||
            Panel!=EPanel::Outside || (FisherSpeech.IsValid() && FisherSpeech->IsPlaying());
    }
    struct FWay { double X,Y; };
    // A stop has two possible destinations, a visit of its own, and a separate
    // cooldown back home. Shorter outings can end one stop early.
    template<int Count>
    void Visit(FVisit& V,int Id,float Dt,FVector& Feet,double& Facing,const FWay (&Path)[Count],
               double Look,double First,double Speed,bool Held,bool Once=false,bool Flat=false)
    {
        if(!V.Started)
        {
            V.Started=true;V.Position=V.Home=Feet;V.Heading=Facing;
            V.Pivot.Reset(Facing);
            V.Dice.Initialize(11177+Id*731+(Test?0:FMath::RandRange(1,65535)));
            V.Wait=First+V.Dice.FRandRange(0.f,(Once || Id==11)?1.35f:6.f);
        }
        const double Step=FMath::Clamp(double(Dt),0.,.1);
        const bool Pause=Walk.Journal || Panel==EPanel::Map || Panel==EPanel::Again;
        const bool AtHome=V.Leg==-1;
        const bool AtStop=V.Dwelling;
        const bool Busy=Held || (!Once && InConversation() && FVector::Dist2D(V.Position,Walk.Location)<440.);
        if(!Pause && !V.Finished && (AtHome || AtStop))
        {
            if(Busy)V.Wait=FMath::Max(V.Wait,1.6);
            else V.Wait-=Step;
            if(V.Wait<=0.)
            {
                if(AtStop)
                {
                    V.Returning=true;
                    V.Dwelling=false;
                    V.Leg=V.Leg==0?-2:V.Leg-1;
                }
                else
                {
                    ++V.Visit;
                    if(!Once && Count>=4)V.Choice=V.Visit==1?0:V.Visit==2?1:V.Dice.RandRange(0,1);
                    V.Leg=0;
                    V.Returning=false;
                    if(Test)UE_LOG(LogTemp,Display,TEXT("ERRAND depart id=%d visit=%d"),Id,V.Visit);
                }
                V.Speed=0;
            }
        }
        const bool Moving=V.Leg>=0 && !V.Finished && !V.Dwelling;
        double Walked=0.,Sideways=0.;
        const double Before=V.Heading;
        // The return to home uses a sentinel index so it cannot be mistaken for
        // the dwell at home. A waypoint is consumed only after physical arrival.
        if((Moving || V.Leg==-2) && !Pause)
        {
            const FVector Goal=V.Leg==-2?V.Home:FVector(Path[V.Leg].X,Path[V.Leg].Y,V.Position.Z);
            FVector Gap=Goal-V.Position;Gap.Z=0;
            const double Remaining=Gap.Size2D();
            const FVector Dir=Gap.GetSafeNormal();
            const FVector Side(-Dir.Y,Dir.X,0.);
            const FVector Player=Walk.Location-V.Position;
            const double Along=Player.Dot(Dir),Across=Player.Dot(Side);
            const bool Yield=Along>0 && Along<117 && FMath::Abs(Across)<68 && FMath::Abs(Player.Z)<230;
            const bool Occupied=FVector::Dist2D(Goal,Walk.Location)<62 && Remaining<96;
            const bool End=V.Leg==-2 || (!V.Returning && V.Leg==Count-1-V.Choice);
            V.Blocked=Yield?V.Blocked+Step:0.;
            if(Yield && V.Blocked>.65 && V.Offset==0.)
                V.Offset=Across>=0.?-1.:1.;
            if(!Yield && Player.Size2D()>145.)V.Offset=0.;
            FVector Aim=Dir;
            if(Yield && V.Offset!=0.)
                Aim=(Dir*.43+Side*V.Offset).GetSafeNormal();
            const bool Stop=Busy || (Occupied && End) || (Yield && V.Offset==0.);
            const double GoalYaw=Remaining>.01?FMath::Atan2(Aim.Y,Aim.X):V.Heading;
            V.Pivot.Advance(Id,GoalYaw,Step,true);
            V.Heading=V.Pivot.Yaw;
            const double Turn=FMath::UnwindRadians(GoalYaw-V.Heading);
            double Pace=Stop?0.:Speed*(.94+.06*FMath::Cos(.007*V.Travel+Id))*FMath::Clamp(1.-FMath::Abs(Turn)*.72,0.,1.);
            if(End)Pace=FMath::Min(Pace,FMath::Sqrt(420.*Remaining));
            V.Speed+=FMath::Clamp(Pace-V.Speed,-Step*335.,Step*205.);
            const double Stride=FMath::Min(V.Speed*Step,Remaining)*FMath::Clamp((1.33-FMath::Abs(Turn))/.65,0.,1.);
            V.Position+=Aim*Stride;V.Travel+=Stride;
            Walked=Stride*FMath::Cos(Turn);Sideways=Stride*FMath::Sin(Turn);
            // Don't spend several frames' worth of travel in a single frame
            // when changing direction at a waypoint on a fast display.
            const bool Reached=Remaining<=Stride+.001 && !(Yield && V.Offset!=0.);
            if((Reached || (!End && Occupied && V.Blocked>.65)) && !Stop)
            {
                if(Reached)V.Position=Goal;
                if(End)
                {
                    V.Speed=0;V.Offset=0;
                    if(V.Leg==-2)
                    {
                        V.Leg=-1;V.Returning=false;
                        V.Wait=V.Dice.FRandRange(78.f,164.f);
                    }
                    else
                    {
                        V.Finished=Once;V.Dwelling=true;
                        V.Wait=V.Dice.FRandRange(32.f,81.f);
                    }
                    if(Test)UE_LOG(LogTemp,Display,TEXT("ERRAND arrival id=%d leg=%d wait=%.1f"),Id,V.Leg,V.Wait);
                }
                else V.Leg=V.Returning?(V.Leg==0?-2:V.Leg-1):V.Leg+1;
            }
        }
        else if(!Pause)
        {
            const double Target=AtHome?Facing:Look;
            V.Pivot.Advance(Id,Target,Step,false);
            V.Heading=V.Pivot.Yaw;
        }
        if(!Pause)
        {
            V.Blend+=FMath::Clamp(V.Speed/Speed-V.Blend,-Step*5.,Step*5.);
            V.Gait(Walked,Sideways,FMath::UnwindRadians(V.Heading-Before),Step);
        }
        Feet=V.Position;
        if(!Flat && V.Leg!=-1)
        {
            double Blend=FMath::Min(1.,FVector::Dist2D(Feet,V.Home)/80.);
            Feet.Z=FMath::Lerp(V.Home.Z,StreetHeight(Feet.X,Feet.Y),Blend);
        }
        Facing=V.Heading;
    }
    static bool LaneCarrier(int I){return I==8 || I==11 || I==12 || I==13;}
    void LocalErrand(int I,float Dt,FVector& P,double& Yaw)
    {
        // The carriers are background roles. The clerk, driver, named companions,
        // injured man, and every other interactive target stay on their marks.
        auto& V=LaneWalk[I];
        V.Size=Banks::People[I].Scale;
        if(I==8) // from the cart to the salt tables, sometimes only as far as the scribe
        {
            const FWay Road[]={{-5025,56},{-4350,71},{-3930,74},{-3330,116}};
            Visit(V,I,Dt,P,Yaw,Road,1.57,18.,105.,false);
        }
        if(I==11) // leave the tax queue, cut across to the bakery
        {
            const FWay Road[]={{-1593,58},{-1330,-42},{-916,-101},{-590,-104},{-398,-179}};
            Visit(V,I,Dt,P,Yaw,Road,-2.,.15,104.,false);
        }
        if(I==12) // from the far edge of the market to the caravan
        {
            const FWay Road[]={{-3705,-90},{-4180,-52},{-4510,-12},{-4691,141}};
            Visit(V,I,Dt,P,Yaw,Road,2.70,4.3,112.,false);
        }
        if(I==13) // evening sentry checks the open road and the gate
        {
            const FWay Road[]={{-5740,60},{-5480,47},{-5270,53},{-4910,90}};
            Visit(V,I,Dt,P,Yaw,Road,-.6,29.,92.,false);
        }
    }
    void TownErrand(int I,float Dt,FVector& P,double& Yaw)
    {
        auto& V=WestWalk[I];
        V.Size=.89+.026*((I*7)%6);
        // Stay on the two broad axes through the town squares.
        const double S=West::South;
        // The Tiberias arrival at index 19 is a story contact. Use the
        // bystander across the gate instead, even before the player arrives.
        if(I==13 || I==20 || I==30)
        {
            const double Axis=I==30?-19500.:0.;
            const double Y=S+(I==20?19000.:0.);
            const double Sign=I==30?-1.:1.;
            const FWay Road[]={{Axis-91.*Sign,P.Y},{Axis-98.*Sign,Y-534.*Sign},
                {Axis-152.*Sign,Y+266.*Sign},{Axis-149.*Sign,Y+1120.*Sign}};
            Visit(V,100+I,Dt,P,Yaw,Road,Sign>0?3.1:0.,I==13?12.:19.,108.,false,false,true);
        }
        if(I==15 || I==24 || I==28)
        {
            const double X=I==28?-19500.:0.;
            const double Y=S+(I==24?19000.:0.);
            const double Sign=I==28?-1.:1.;
            const FWay Road[]={{P.X,Y-90.*Sign},{X+350.*Sign,Y-95.*Sign},
                {X-455.*Sign,Y-99.*Sign},{X-1120.*Sign,Y-137.*Sign}};
            Visit(V,100+I,Dt,P,Yaw,Road,-1.45,42.,97.,false,false,true);
        }
    }
    void AfterSale(int M,int Scene,float Dt,FVector& P,double& Yaw)
    {
        auto& V=Shopping[M];
        // Miriam can leave once the boy takes charge and posts the price.
        int EndScene=M==0?1:M+1;
        const bool Speaking=(LastSale==EndScene && (AnswerTime>0 || Walk.Remaining>0 ||
            (FisherSpeech.IsValid() && FisherSpeech->IsPlaying())));
        const bool Hold=Scene<=EndScene || Speaking || (M==0 && Scene>=6 &&
            ((Counter.Working && Scene==6) || (CurrentCue==TEXT("Bread") && FisherSpeech.IsValid() && FisherSpeech->IsPlaying())));
        // On resuming after a completed purchase, start at the destination.
        const bool Resume=!V.Started && Scene>EndScene;
        const FWay Widow[]={{-2930,-288},{-3125,-283},{-3305,-213},{-3340,-48},{-3590,99}};
        const FWay Agent[]={{-2640,-65},{-2460,60},{-1725,68},{-1130,81},{-108,72},{800,122}};
        const FWay Cook[]={{-3170,-69},{-3470,-49},{-4220,-78},{-5110,-69},{-5660,-35}};
        const FWay Mother[]={{-2780,-93},{-2500,-80},{-1710,-76},{-914,-81},{-567,-224}};
        const FWay (&Road)[5]=M==0?Mother:M==1?Widow:Cook;
        double Angle=FMath::DegreesToRadians(Yaw);
        if(M==2)Visit(V,202,Dt,P,Angle,Agent,0.,2.4,127.,Hold,true);
        else Visit(V,200+M,Dt,P,Angle,Road,M==0?1.13:M==1?1.5:3.,M==0?3.:2.,M==1?83.:M==0?137.:106.,Hold,true);
        if(Resume)
        {
            const auto End=M==2?Agent[5]:Road[4];
            V.Position=P=FVector(End.X,End.Y,StreetHeight(End.X,End.Y));
            V.Leg=M==2?5:4;V.Dwelling=V.Finished=true;
        }
        Yaw=FMath::RadiansToDegrees(Angle);
    }
