// A soft hem spans both legs. Follow the advancing knee and let folds
// settle into the lee side. Only this small panel changes topology-space
// positions each frame, leaving leather, woven upper body and hair cached.
    void Hem(FVector Waist,FQuat Chest,const FVector* Knee,const FVector* Ankle,double Beat,double Lower)
    {
        auto* Cloth=Hero.Skirt.Get();
        if(!Cloth)return;
        const auto Hue=TunicDye(Hero.Origin);
        const auto Edge=ShawlDye(Hero.Origin);
        FWeave Robe;
        const double Drop=Hero.Origin==2?15.:Hero.Origin==3?-4.:3.;
        Robe.Sheet(76,19,[&](double U,double V){
            const double A=U*FWeave::Tau,C=FMath::Cos(A),S=FMath::Sin(A);
            const double Curl=2.3*FMath::Cos(12.*A+1.1*V+.85*FMath::Sin(5.*A-5.*V))+
                  .77*FMath::Sin(23.*A-2.1*V)+.35*FMath::Sin(37*A+V*7.);
            const double Breezy=Hero.Stride*FMath::Sin(Beat-.83+1.7*S+V*2.2);
            const double R=Curl*(1.-V*.7)+Breezy*1.17*(1.-V);
            const double Pick=FMath::SmoothStep(-.62,.62,S);
            const FVector K=FMath::Lerp(Knee[0],Knee[1],Pick);
            const FVector Shin=FMath::Lerp(Ankle[0],Ankle[1],Pick);
            const FVector Hip=Waist+Chest.RotateVector({(14.4+R)*C,(18.+R)*S,1.});
            const double Cup=1.-FMath::Pow(V,1.75);
            const double Below=FMath::Clamp((Drop+3.)/42.,0.,.55);
            const FVector Joint=FMath::Lerp(K,Shin,Below*(1.-FMath::SmoothStep(.0,.37,V)));
            const double Back=FMath::SmoothStep(-1.,.46,C);
            const double Under=FMath::Lerp(.91,.57,Lower);
            // Retain volume behind the hips and wrap over the top of a bent knee.
            const double X=FMath::Lerp(FMath::Lerp(Shin.X,Waist.X,.62),Joint.X,Back)+
                       (16.+R+Lower*4.2)*C-3.4*Hero.Stride*FMath::Square(1.-V);
            const double Z=FMath::Lerp(Joint.Z,FMath::Min(Knee[0].Z,Knee[1].Z),Hero.Stride*.57*(1.-Lower))-Drop*(1.-Below)+3.1*FMath::Cos(3.*A-.45)+
                           2.3*Breezy+Lower*(3.2*C-12.);
            FVector P=FMath::Lerp(Hip,FVector(X,Joint.Y*.60+(17.+R+Lower*2.8)*S,Z),Cup);
            P.Z=FMath::Lerp(Hip.Z,Z,1.-V)+Lower*16.*Back*FMath::Sin(V*UE_DOUBLE_PI);
            P.Y+=(1.-V)*(.6*R+2.*Hero.Stride)*S;
            P.X-=Lower*13.*(1.-Back)*FMath::Sin(V*UE_DOUBLE_PI)*Under;
            // Lay the cloth over the forward knee, including the loose side
            // panels that sweep inward during a sideways crouched step.
            if(P.X>Waist.X && Lower>.03)
                for(int I=0;I<2;++I)
                {
                    const double D2=FMath::Square(P.Y-Knee[I].Y)+FMath::Square(P.Z-Knee[I].Z);
                    if(D2<144. && P.X>Knee[I].X-15.)
                        P.X=FMath::Max(P.X,Knee[I].X+FMath::Sqrt(144.-D2)*Lower);
                }
            return P;},[&](double U,double V){
                const int Row=FMath::RoundToInt(19*V);
                const auto Shade=Row==0||Row==2?Edge:Hue;
                return Shade*float(.74+.21*V+.071*FMath::Cos(12*U*FWeave::Tau+V));
            },3.1,1.32);
        if(!Cloth->GetNumSections())Robe.Put(Cloth,0,Cloth->GetMaterial(0));
        else Cloth->UpdateMeshSection_LinearColor(0,Robe.P,Robe.N,Robe.UV,Robe.Dye,Robe.Tangents,false);
    }
    // Cut along the legs, from a gathered lap to the back of the saddle.
    // Keep the walking tunic's mesh topology, so mounting is a vertex update.
    void RiderHem(FVector Waist,FQuat Chest,const FVector* Knees,const FVector* Ankles,double Swing)
    {
        auto* Cloth=Hero.Skirt.Get();
        if(!Cloth)return;
        FWeave Robe;
        const auto Hue=TunicDye(Hero.Origin),Edge=ShawlDye(Hero.Origin);
        const double Drop=Hero.Origin==2?16.:Hero.Origin==3?5.:9.;
        // Rings describe one side at the seat, over the thigh and at the hem.
        // The two halves meet above the saddle rolls. The cuff follows the shin.
        struct FPanel {FVector Seat,Leg,Hem;};
        FPanel Cut[2][11];
        for(int I=0;I<2;++I)
        {
            const double Side=I?1.:-1.;
            const FVector K=Knees[I],A=Ankles[I];
            const double X=K.X,Y=Side*K.Y,Z=K.Z;
            const double FootX=FMath::Lerp(X,A.X,Drop/41.);
            const double FootY=FMath::Lerp(Y,Side*A.Y,Drop/41.);
            Cut[I][0] ={{21.,0.,10.}, {26.,0.,7.}, {30.,0.,4.}};
            Cut[I][1] ={{21.,7.,9.8}, {26.,9.,5.}, {30.,10.,1.}};
            Cut[I][2] ={{19.,14.,9.}, {X+8.,18.,1.}, {X+8.,22.,Z*.48}};
            Cut[I][3] ={{16.,19.,8.}, {X+7.,Y-6.,Z*.35}, {X+8.,Y-4.,Z-Drop*.8}};
            Cut[I][4] ={{10.,22.,7.}, {X+4.,Y+3.,Z*.50}, {FootX+6.,FootY+5.8,Z-Drop}};
            Cut[I][5] ={{4.,22.,6.}, {X-3.,Y+4.8,Z*.49}, {FootX-.5,FootY+7.5,Z-Drop-1.}};
            Cut[I][6] ={{-3.,21.,5.}, {X-10.,Y+2.,Z*.48}, {FootX-8.,FootY+5.8,Z-Drop+1.}};
            Cut[I][7] ={{-9.,18.,4.}, {-2.,27.,-6.5}, {-6.,29.,Z-.38*Drop}};
            Cut[I][8] ={{-13.,13.,4.}, {-11.,21.,-3.}, {-15.,23.,-11.}};
            Cut[I][9] ={{-15.,7.,4.}, {-15.5,11.,1.}, {-18.,12.,-2.}};
            Cut[I][10]={{-16.,0.,4.}, {-16.,0.,1.}, {-18.,0.,-1.}};
        }
        auto Spline=[](FVector A,FVector B,FVector C,FVector D,double T){
            return FMath::CubicInterp(B,(C-A)*.5,C,(D-B)*.5,T);};
        Robe.Sheet(76,19,[&](double U,double V){
            const double A=U*FWeave::Tau,C=FMath::Cos(A),S=FMath::Sin(A);
            const double T=1.-V,Out=FMath::Abs(S);
            const double Arc=20.*FMath::Min(U,1.-U);
            const int N=FMath::Min(9,FMath::FloorToInt(Arc));
            const double Sign=U>.5?-1.:1.;
            auto Ring=[&](int J,FVector FPanel::*Member){
                const bool Mirror=J<0||J>10;
                const int Index=J<0?-J:J>10?20-J:J;
                const double Side=Mirror?-Sign:Sign;
                FVector Q=Cut[Side>0?1:0][Index].*Member;
                Q.Y*=Side;
                return Q;};
            auto Point=[&](FVector FPanel::*Member){
                return Spline(Ring(N-1,Member),Ring(N,Member),Ring(N+1,Member),Ring(N+2,Member),Arc-N);};
            const FVector Belt=Waist+Chest.RotateVector({14.25*C,18.*S,1.});
            const FVector Seat=Point(&FPanel::Seat),Leg=Point(&FPanel::Leg),End=Point(&FPanel::Hem);
            const FVector Mid=FMath::Lerp(Seat,Leg,.5);
            FVector Q=T<.25?Spline(Belt*2.-Seat,Belt,Seat,Mid,T*4.):
                T<.60?Spline(Belt,Seat,Leg,End,(T-.25)/.35):Spline(Seat,Leg,End,End*2.-Leg,(T-.60)/.40);
            // A low ridge across the kneecap eases into long compression
            // folds at the inside of each thigh. The weight of the hem lags.
            const double D2=FMath::Square(Q.X-Knees[U>.5?0:1].X)+FMath::Square(Q.Z-Knees[U>.5?0:1].Z);
            if(Arc>3.2 && Arc<6.9 && D2<73.)
                Q.Y=Sign*FMath::Max(FMath::Abs(Q.Y),FMath::Abs(Knees[U>.5?0:1].Y)+.9*FMath::Sqrt(73.-D2));
            const double Drift=.63*Swing*T*T;
            const double Fold=(.72*FMath::Sin(A*13.+1.4*T+.72*FMath::Cos(A*5.-4.*T)+Drift)
                      +.39*FMath::Cos(22.*A-2.6*T)+.23*FMath::Cos(31.*A+3.*T))*(.27+.73*T);
            Q.X+=C*Fold+Drift*S;
            Q.Y+=S*Fold+.62*Drift*Out;
            Q.Z+=Fold*(1.-.42*Out)+.82*T*FMath::Sin(5.*A+1.5*T)+Drift*S;
            return Q;
        },[&](double U,double V){
            const int Row=FMath::RoundToInt(19.*V);
            return (Row==0 || Row==2?Edge:Hue)*float(.73+.22*V+.07*FMath::Cos(12.*U*FWeave::Tau+V));
        },3.1,1.32);
        if(!Cloth->GetNumSections())Robe.Put(Cloth,0,Cloth->GetMaterial(0));
        else Cloth->UpdateMeshSection_LinearColor(0,Robe.P,Robe.N,Robe.UV,Robe.Dye,Robe.Tangents,false);
    }
    void AnimateRider(FRotator Aim,double Dt,const FVector* J,const FVector* Grips)
    {
        const FVector Seat=DonkeySeat();
        const FQuat Face=SaddleFrame;
        const double Angle=FWeave::Tau*DonkeyPhase,W=DonkeyWeight;
        const double Time=Hero.Clock;
        const double Sway=W*FMath::Sin(Angle-.38);
        const double Rise=W*FMath::Cos(2.*Angle-.56);
        const double Breath=FMath::Sin(Time*1.54+.22*FMath::Sin(Time*.68));
        const double Look=FMath::UnwindDegrees(Aim.Yaw-RideYaw);
        const double Bend=FMath::Clamp(DonkeyTurn*DonkeyPace,-1.,1.)*W;
        const double Twist=FMath::Clamp(.17*Look,-13.,13.)*(1.-FMath::SmoothStep(90.,147.,FMath::Abs(Look)))+
                           1.36*Sway+3.2*Bend+.63*Breath;
        const double Lean=3.3+2.5*W+3.6*DonkeyTrot+(1.22+.41*DonkeyTrot)*Rise+.5*Breath;
        const FQuat Chest=FRotator(-Lean,Twist,-1.8*Sway+1.9*Bend+.4*Breath).Quaternion();
        // Keep the seat on the pad. A small counter-motion at the waist
        // absorbs the vertical beat and lets the chest follow the turn.
        const FVector Waist(-.65-.56*Rise,.36*Sway+.5*Bend,15.7-(.37+.91*DonkeyTrot)*Rise+.16*Breath);
        auto OnChest=[&](FVector V){return Waist+Chest.RotateVector(V-J[1]);};
        Hero.Yaw=RideYaw;
        Hero.Stride=Hero.Speed=Hero.SideStep=Hero.Turn=0.;
        Hero.Body->SetActorLocationAndRotation(Seat,Face,false,nullptr,ETeleportType::TeleportPhysics);
        Hero.Torso->SetRelativeLocationAndRotation(OnChest(FVector::ZeroVector),Chest);
        Hero.CoatPanel->SetVisibility(Coat);
        Hero.Pack->SetRelativeLocationAndRotation(Waist+FVector(-11.6,20.5,2.1+.61*Rise),
            FRotator(5.+2.*Rise,25.+Twist,9.+3.*Sway));
        const FQuat Level=FRotator(-Lean*.17,RideYaw+Twist,.55*Sway).Quaternion();
        PoseHeroHead(FTransform(Level,Seat+Face.RotateVector(OnChest(J[2]))),Time,float(Dt),Look-Twist,Aim.Pitch+Lean*.17);
        FVector Knees[2],Ankles[2];
        for(int I=0;I<2;++I)
        {
            const int Sign=I?1:-1;
            const double Swing=Sign*W*FMath::Sin(Angle-.85);
            // Knees wrap around the barrel and bare ankles hang back, without
            // a planted stride or foot IK seeking the ground below the donkey.
            const FVector Hip=Waist+FVector(-.58*Swing,8.8*Sign,-6.+.21*Swing);
            const double Forward=19.5+1.25*Swing+.7*DonkeyTrot+.45*Sign;
            // 26 cm of girth and 6 cm of knee. Drop the thigh along the
            // ribcage, then tuck the heel under the narrowing belly.
            const double Out=32.25+.23*Swing+.30*Sign*Bend-Sign*Hip.Y;
            const FVector Knee=Hip+FVector(Forward,Sign*Out,-FMath::Sqrt(42.*42.-Forward*Forward-Out*Out));
            Knees[I]=Knee;
            const double Back=14.5+2.*Sign*W*FMath::Sin(Angle-1.14)+.47*Breath-.62*Sign;
            const double Inset=6.85+.57*Swing;
            const FVector Ankle=Knee-FVector(Back,Sign*Inset,FMath::Sqrt(41.*41.-Back*Back-Inset*Inset));
            Ankles[I]=Ankle;
            const FQuat Sole=FRotator(-9.-3.1*Swing+1.4*Rise,Sign*(10.+1.7*Swing),Sign*3.).Quaternion();
            Hero.Feet[I]->SetRelativeLocationAndRotation(Ankle-Sole.RotateVector({0.,0.,8.8}),Sole);
            Hero.Thighs[I]->SetRelativeTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector,(Hip-Knee).GetSafeNormal()),Knee));
            Hero.Shins[I]->SetRelativeTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector,(Knee-Ankle).GetSafeNormal()),Ankle));

            // A two-link arm solve places the centre of each palm on the
            // corresponding rein. Twist around the forearm to preserve contact.
            const FVector Shoulder=OnChest(J[3+I]);
            const FVector Upper=J[5+I]-J[3+I],Fore=Grips[I]-J[5+I];
            const FVector Target=Face.UnrotateVector(DonkeyRein(Sign)-Seat)-Shoulder;
            const double A=Upper.Size(),B=Fore.Size();
            const double Reach=FMath::Clamp(Target.Size(),FMath::Abs(A-B)+.01,A+B-.01);
            const FVector Axis=Target.GetSafeNormal(),Guide(-.95,Sign*.47,-.88);
            const double Along=(A*A-B*B+Reach*Reach)/(2.*Reach);
            const FVector Elbow=Shoulder+Along*Axis+(Guide-Axis*Guide.Dot(Axis)).GetSafeNormal()*
                FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
            const FVector Sleeve=(Shoulder+Axis*Reach-Elbow).GetSafeNormal();
            const FQuat QArm=FQuat::FindBetweenNormals(Upper.GetSafeNormal(),(Elbow-Shoulder).GetSafeNormal());
            const FQuat QHand=FQuat(Sleeve,Sign*.43)*FQuat::FindBetweenNormals(Fore.GetSafeNormal(),Sleeve);
            Hero.Arms[I]->SetRelativeLocationAndRotation(Shoulder-QArm.RotateVector(J[3+I]),QArm);
            Hero.Hands[I]->SetRelativeLocationAndRotation(Elbow-QHand.RotateVector(J[5+I]),QHand);
        }
        RiderHem(Waist,Chest,Knees,Ankles,W*FMath::Sin(Angle-1.16));
    }
    void AnimateHero(APlayerController* PC,FVector Base,FRotator Aim,double Dt,bool Read,bool Snap)
    {
#include "MarketJoints.inl"
        const FVector* J=MarketJoints[4];
        auto* Body=Hero.Body.Get();
        if(!Body || !Hero.Torso.IsValid())return;
        if(Riding!=Hero.InSaddle)
        {
            // The seated tunic covers every part of the thigh above the
            // kneecap. Cull that buried cylinder even at full leg extension.
            for(int I=0;I<2;++I)
            {
                Hero.Thighs[I]->SetVisibility(!Riding);
                auto* Arm=Hero.Forearms[I].Get();
                if(Arm)
                {
                    auto* Shape=Riding?Hero.ReinHands[I].Get():Hero.OpenHands[I].Get();
                    if(Shape)Arm->SetStaticMesh(Shape);
                }
            }
            Hero.InSaddle=Riding;
        }
        if(Riding){AnimateRider(Aim,Read?0.:Dt,J,MarketHands[4]);return;}
        const double Step=Read?0.:Dt,Time=Hero.Clock;
        const FVector Velocity=(Base-Hero.Last).GetSafeNormal2D();
        const double Distance=FVector::Dist2D(Base,Hero.Last);
        const double Speed=FMath::Min(680.,Distance/Dt);
        const double Lower=Hero.Crouch,Wall=Hero.Brace;
        const double Motion=FMath::Clamp((Speed-2.)/73.,0.,1.);
        const double Breath=FMath::Sin(1.54*Time+.22*FMath::Sin(.68*Time));
        const bool Carry=Delivery || (!Valley.Area && Fisher.Mode==2 && Fisher.Scene==1 && !Counter.Working);
        Hero.Speed=EaseView(Hero.Speed,Speed,12.,Step);
        Hero.Stride=EaseView(Hero.Stride,Motion,Motion>.2?17.:10.,Step);
        const double Blend=Hero.Stride,Fast=FMath::SmoothStep(176.,377.,Hero.Speed);
        const double Facing=Hero.Normal.Rotation().Yaw;
        const double Angle=FMath::Clamp(FMath::UnwindDegrees(Aim.Yaw-Facing),-103.,103.);
        double Want=Speed>5?Velocity.Rotation().Yaw:Hero.Yaw;
        if(AtCover())Want=Facing+Angle*.32;
        const double Gap=FMath::UnwindDegrees(Want-Hero.Yaw);
        const double Rate=AtCover()?383.:FMath::Lerp(535.,348.,Lower);
        const double YawStep=FMath::Clamp(Gap*(1.-FMath::Exp(-17.*Step)),-Rate*Step,Rate*Step);
        Hero.Yaw=FMath::UnwindDegrees(Hero.Yaw+YawStep);
        Hero.Turn=EaseView(Hero.Turn,YawStep/(Dt*600.),6.,Step);
        const FQuat Face=FRotator(0,Hero.Yaw,0).Quaternion();
        Body->SetActorLocationAndRotation(Base,Face,false,nullptr,ETeleportType::TeleportPhysics);
        const FVector Along=Face.UnrotateVector(Velocity);
        if(Motion>.05)Hero.SideStep=EaseView(Hero.SideStep,Along.Y,16.,Step);
        const double Span=FMath::Lerp(FMath::Lerp(126.,218.,Fast),86.,Lower)*(1.-.18*Wall);
        Hero.StepSpan=EaseView(Hero.StepSpan,Span,14.,Step);
        // One stride per two footfalls. Grounded half of the cycle translates
        // backwards by the actual travelled distance, even on a side step.
        if(!Read)Hero.Phase=FMath::Fmod(Hero.Phase+(Distance+FMath::Abs(YawStep)*.087)/Hero.StepSpan,1.);
        const double Phase=Hero.Phase*FWeave::Tau,Wave=FMath::Cos(Phase);
        const double Rock=Blend*FMath::Sin(Phase);
        const double Settle=FMath::Sin(Time*.77)*.84*(1.-Blend);
        const double Bob=Blend*(-FMath::Cos(2.*Phase)*FMath::Lerp(1.5,3.35,Fast)-2.6*Fast);
        const bool Air=Hero.Pawn->GetCharacterMovement()->IsFalling();
        const FVector Waist(-10.9*Lower-3.*Wall+.55*Breath,1.8*Rock+Settle,
            94.5-40.*Lower-2.5*Wall+.41*Breath+Bob-(Air?6.:0.));
        const double Lean=1.65+19.9*Lower+Blend*(2.1+Fast*9.8)-3.3*Wall+Breath*.65+(Carry?4.:0.);
        const double Twist=Blend*Wave*FMath::Lerp(5.,8.,Fast)+1.3*Settle+FMath::Clamp(Angle*.14,-14.,14.)*Wall;
        const FQuat Chest=FRotator(-Lean,Twist,-2.8*Rock-5.8*Hero.Turn+.62*Breath).Quaternion();
        auto OnChest=[&](FVector V){return Waist+Chest.RotateVector(V-J[1]);};
        Hero.Torso->SetRelativeLocationAndRotation(OnChest(FVector::ZeroVector),Chest);
        Hero.CoatPanel->SetVisibility(Coat);
        Hero.Pack->SetRelativeLocationAndRotation(Waist+FVector(-8.6+Blend*Wave*2.,19.35,.75+1.2*Blend*FMath::Sin(Phase-.76)),
            FRotator(4.+8.*Blend*Wave,24.+Twist,6.+2.*Rock));
        const FVector Neck=OnChest(J[2]);
        const FQuat Level=Face*FRotator(-Lean*.19,Twist,.58*Rock).Quaternion();
        PoseHeroHead(FTransform(Level,Base+Face.RotateVector(Neck)),Time,float(Step),
            Aim.Yaw-Hero.Yaw-Twist,Aim.Pitch+Lean*.17);
        FVector Knees[2],Ankles[2];
        for(int I=0;I<2;++I)
        {
            const double S=I?1.:-1.;
            const double U=FMath::Frac(Hero.Phase+.5*I);
            const double Plant=.51-.17*Fast;
            const double Lift=FMath::Clamp((U-Plant)/(1.-Plant),0.,1.);
            const double Sweep=U<Plant?.5-U/Plant:FMath::SmoothStep(0.,1.,Lift)-.5;
            const double Raise=FMath::Square(FMath::Sin(UE_DOUBLE_PI*Lift));
            const double Swing=Blend*Sweep*Plant*Hero.StepSpan;
            const double Cross=Hero.SideStep;
            const double Float=Air?1.:0.;
            const double FootX=Swing*FMath::Sqrt(FMath::Max(0.,1.-Cross*Cross))+S*(3.+Lower*9.)+S*Float*13.;
            const double FootY=S*(10.+Lower*4.+Wall*2.)+Swing*Cross;
            FVector Toe(FootX,FootY,0);
            const FVector Ground=Base+Face.RotateVector(Toe);
            FCollisionQueryParams Q(SCENE_QUERY_STAT(WitnessSole),true,Hero.Pawn.Get());
            FHitResult Hit;
            const bool Floor=!Air && Active->LineTraceSingleByChannel(Hit,Ground+FVector(0,0,28),Ground-FVector(0,0,33),ECC_Visibility,Q)
                         && Hit.ImpactNormal.Z>.63;
            const double High=Floor?FMath::Clamp(Hit.ImpactPoint.Z-Base.Z,-22.,21.):-2.;
            const double Pitch=Floor?FMath::Clamp(-Face.UnrotateVector(Hit.ImpactNormal).X*57.,-15.,15.):0.;
            Hero.Floor[I]=Snap?High:EaseView(Hero.Floor[I],High,29.,Step);
            Hero.Slope[I]=EaseView(Hero.Slope[I],Pitch,21.,Step);
            Toe.Z=Hero.Floor[I]+.48+Raise*Blend*(9.+Fast*15.)+Float*(11.+5.*S);
            const double Push=FMath::Sin(2.*UE_DOUBLE_PI*Lift);
            const FQuat Sole=FRotator(Hero.Slope[I]-17.*Push*Blend-14.*Float,S*(6.+Lower*9.),0).Quaternion();
            // Keep the toes above ground as the heel lifts.
            Toe.Z+=FMath::Max(0.,-Sole.RotateVector({17.,0,0}).Z-.4)*Blend;
            Hero.Feet[I]->SetRelativeLocationAndRotation(Toe,Sole);
            const FVector Ankle=Toe+Sole.RotateVector(FVector(0,0,8.8));
            const FVector Hip=Waist+FVector(0,9.*S,-6.);
            const FVector D=(Ankle-Hip).GetSafeNormal();
            const FVector Guide(1.,S*(Lower*.37+.085),0.);
            const FVector Pole=(Guide-Guide.Dot(D)*D).GetSafeNormal();
            const double Half=FMath::Min(41.85,(Ankle-Hip).Size()*.5);
            const FVector K=(Ankle+Hip)*.5+Pole*FMath::Sqrt(FMath::Max(0.,42.*42.-Half*Half));
            Knees[I]=K;Ankles[I]=Ankle;
            const FQuat Femur=FQuat::FindBetweenNormals(FVector::UpVector,(Hip-K).GetSafeNormal());
            Hero.Thighs[I]->SetRelativeTransform(FTransform(Femur,K,FVector(1.,1.,(Hip-K).Size()/42.)));
            const FQuat Tibia=FQuat::FindBetweenNormals(FVector::UpVector,(K-Ankle).GetSafeNormal());
            Hero.Shins[I]->SetRelativeTransform(FTransform(Tibia,Ankle,FVector(1.,1.,(K-Ankle).Size()/41.)));
            const double Pump=Blend*Wave*S*(1.-Wall*.74);
            const FVector Shoulder=OnChest(J[3+I]);
            const FVector Upper=J[5+I]-J[3+I],Fore=MarketHands[4][I]-J[5+I];
            const double A=Upper.Size(),B=Fore.Size();
            const double Rest=FMath::Sin(.99*Time+S*.74);
            FVector Palm=Waist+FVector(7.6+Rest+Pump*(20.+Fast*18.),S*(26.1+.58*Breath+2.*Fast),
                -18.8+Pump*Pump*(6.+Fast*9.)+12.*Fast+Lower*18.);
            Palm.X+=Lower*20.+Fast*7.;
            if(Carry)Palm=Waist+FVector(39.,23.5*S,3.5+1.3*FMath::Sin(Time*8.));
            if(Supporting() && I==1)Palm=Waist+FVector(34.,39.,31.-(1.-Grip)*6.);
            const FVector EdgeHand=Waist+FVector(16.+S*5.+Lower*14.,S*25.,-8.+Lower*18.+S*4.);
            Palm=FMath::Lerp(Palm,EdgeHand,Wall);
            const FVector Line=(Palm-Shoulder).GetSafeNormal();
            const double Reach=FMath::Clamp((Palm-Shoulder).Size(),24.,(A+B)*.985);
            const double AlongArm=(A*A-B*B+Reach*Reach)/(2.*Reach);
            const FVector ArmGuide(-1.,S*.45,-.7);
            const FVector Elbow=Shoulder+Line*AlongArm+(ArmGuide-Line*Line.Dot(ArmGuide)).GetSafeNormal()*
                FMath::Sqrt(FMath::Max(0.,A*A-AlongArm*AlongArm));
            const FQuat QArm=FQuat::FindBetweenNormals(Upper.GetSafeNormal(),(Elbow-Shoulder).GetSafeNormal());
            const FQuat QHand=FQuat(Line,S*(Carry?-.85:-.2))*FQuat::FindBetweenNormals(Fore.GetSafeNormal(),
                (Shoulder+Line*Reach-Elbow).GetSafeNormal());
            Hero.Arms[I]->SetRelativeLocationAndRotation(Shoulder-QArm.RotateVector(J[3+I]),QArm);
            Hero.Hands[I]->SetRelativeLocationAndRotation(Elbow-QHand.RotateVector(J[5+I]),QHand);
        }
        Hem(Waist,Chest,Knees,Ankles,Phase,Lower);
    }
