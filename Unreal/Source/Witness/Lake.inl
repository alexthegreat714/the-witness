// Water, oars and skiff share one clock (seconds) and Unreal coordinates (cm).
namespace Kinneret
{
struct FTrain { double Amp, Kx, Ky, Omega, Phase; };
constexpr FTrain Trains[]={
#include "Waves.inl"
};
static double Elevation(const FVector& P, double T, double Gust=0.)
{
    double H=0.;
    for(auto W:Trains)
        H+=W.Amp*FMath::Sin(P.X*W.Kx+P.Y*W.Ky-T*W.Omega+W.Phase);
    H+=Gust*(9.*FMath::Sin(.013*P.X-.007*P.Y-3.81*T)+3.7*FMath::Sin(.004*P.X+.023*P.Y-4.79*T+.62));
    const double Shore=1836.+68.*FMath::Sin(P.Y*.005)+43.*FMath::Sin(P.Y*.012);
    const double S=FMath::Clamp((P.X-Shore+90.)/970.,0.,1.);
    return -32.+H*(.22+.78*S*S*(3.-2.*S));
}

struct FSpring
{
    double X=0.,V=0.;
    void Move(double Target,double Rate,double Dt)
    {
        V+=(Rate*Rate*(Target-X)-1.44*Rate*V)*Dt;
        X+=V*Dt;
    }
};

struct FLake
{
    TWeakObjectPtr<UMaterialInstanceDynamic> Surface;
    TWeakObjectPtr<UMaterialInstanceDynamic> WestSurface;
    TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Shoal;
    void SetSunlight(float Altitude,float Yaw,float Rain)
    {
        const float Rad=FMath::DegreesToRadians(Altitude);
        const float Incident=FMath::Cos(Rad)/1.333f;
        const float Bend=Incident/FMath::Sqrt(FMath::Max(.01f,1.f-Incident*Incident));
        const float Heading=FMath::DegreesToRadians(Yaw);
        const float Intensity=FMath::SmoothStep(0.f,.55f,FMath::Sin(Rad))*(1.-.9f*Rain);
        const FLinearColor Ray(-Bend*FMath::Cos(Heading),-Bend*FMath::Sin(Heading),Intensity,1);
        for(auto& Ref:Shoal)if(auto* Bed=Ref.Get())Bed->SetVectorParameterValue(TEXT("SunWater"),Ray);
    }
    TWeakObjectPtr<ACameraActor> Camera;
    TWeakObjectPtr<APlayerController> Pilot;
    TWeakObjectPtr<AActor> Original;
    TArray<TWeakObjectPtr<AActor>> Hull;
    TWeakObjectPtr<AActor> Oar[2],Upper[2],Lower[2];
    bool Aboard=false, Wet[2]={false,false},LogRun=false;
    int32 Mode=0,Strike=0;
    bool NightRun=false,Storm=false,HoldStation=false;
    bool CloseRescue=false;
    float Wind=0.f;
    FVector Pos{2360,0,-32};
    double Bearing=0,Speed=0,Turn=0,T=0,Stroke=0,Power=0,Interval=0,NextReport=0;
    FSpring Heave{-32.,0.},Pitch,Roll;
    FLinearColor Trail[9],Impacts[4];
    inline static const FName TrailNames[10]={TEXT("Trail0"),TEXT("Trail1"),TEXT("Trail2"),TEXT("Trail3"),TEXT("Trail4"),TEXT("Trail5"),TEXT("Trail6"),TEXT("Trail7"),TEXT("Trail8"),TEXT("Trail9")};
    inline static const FName HitNames[4]={TEXT("Splash0"),TEXT("Splash1"),TEXT("Splash2"),TEXT("Splash3")};

    static FLinearColor Point(const FVector& P,double Z)
    {
        return FLinearColor(float(P.X),float(P.Y),float(Z),1.f);
    }
    void Setup(UWorld* World,bool Test)
    {
        LogRun=Test;
        for(TActorIterator<AStaticMeshActor> It(World);It;++It)
        {
            auto* C=It->GetStaticMeshComponent();
            if(!C->GetStaticMesh())continue;
            const FString Name=C->GetStaticMesh()->GetName();
            if(Name==TEXT("SM_Kinneret"))Surface=C->CreateDynamicMaterialInstance(0);
            if(Name==TEXT("SM_Bed_Botanical") || Name==TEXT("SM_Bed_Shore") || Name==TEXT("SM_Bed_Rock"))
                Shoal.Add(C->CreateDynamicMaterialInstance(0));
            if(Name.StartsWith(TEXT("SM_Valley_Galilee_")))WestSurface=C->CreateDynamicMaterialInstance(0);
            if(Name.StartsWith(TEXT("SM_Skiff_"))||Name.StartsWith(TEXT("SM_Rower_"))) Hull.Add(*It);
            for(int I=0;I<2;I++)
            {
                if(Name==(I?TEXT("SM_OarR_Wood"):TEXT("SM_OarL_Wood")))Oar[I]=*It;
                if(Name==(I?TEXT("SM_UpperR_Botanical"):TEXT("SM_UpperL_Botanical")))Upper[I]=*It;
                if(Name==(I?TEXT("SM_LowerR_Botanical"):TEXT("SM_LowerL_Botanical")))Lower[I]=*It;
            }
        }
        if(!Surface.IsValid())return;
        if(Hull.Num()!=5||!Oar[0].IsValid()||!Oar[1].IsValid())
        {
            UE_LOG(LogTemp,Error,TEXT("WITNESS skiff incomplete"));return;
        }
        for(auto& P:Trail)P=Point(Pos,0);
        for(auto& P:Impacts)P=Point(Pos,-100.);
        Camera=World->SpawnActor<ACameraActor>();
        UE_LOG(LogTemp,Display,TEXT("WITNESS lake active hull=%d"),Hull.Num());
    }
    bool AtBeach(const FVector& Player) const
    {
        return Camera.IsValid() && Player.X>1240. && Player.X<2670. && FMath::Abs(Player.Y)<420.;
    }
    void Leave()
    {
        if(Aboard && Pilot.IsValid())
        {
            Pilot->SetViewTarget(Original.IsValid()?Original.Get():Pilot->GetPawn());
            Pilot->SetIgnoreMoveInput(false);
            Pilot->SetIgnoreLookInput(false);
        }
        Aboard=false;
        Speed=Turn=Power=Bearing=0.;
        Pos=FVector(2360,0,-32);
        Interval=0.;
        for(auto& P:Trail)P=Point(Pos,0);
        for(auto& P:Impacts)P=Point(Pos,-100.);
    }
    void Board(APlayerController* PC)
    {
        if(!Camera.IsValid())return;
        Pilot=PC;
        Original=PC->GetViewTarget();
        PC->SetIgnoreMoveInput(true);
        PC->SetIgnoreLookInput(true);
        Mode=0;
        Aboard=true;
        PC->SetViewTarget(Camera.Get());
        UE_LOG(LogTemp,Display,TEXT("WITNESS boarding"));
    }
    static void Place(TWeakObjectPtr<AActor>& Part,const FVector& Location,const FQuat& Q)
    {
        if(Part.IsValid())Part->SetActorLocationAndRotation(Location,Q,false,nullptr,ETeleportType::TeleportPhysics);
    }
    void Row(int I,const FQuat& Body)
    {
        const double S=I?1.:-1.;
        const FVector Lock(-38.,S*76.,47.);
        // The blade sweeps aft during the submerged half of the stroke.
        const double Dip=6.+Power*(6.+7.5*FMath::Cos(Stroke));
        const FQuat Blade=FQuat(FVector::UpVector,S*.341*Power*FMath::Sin(Stroke))*
            FQuat(FVector::ForwardVector,-S*FMath::DegreesToRadians(Dip));
        Place(Oar[I],Pos+Body.RotateVector(Lock),Body*Blade);
        const FVector Tip=Pos+Body.RotateVector(Lock+Blade.RotateVector(FVector(0,S*198.,0)));
        const bool Now=Power>.23 && Tip.Z<Elevation(Tip,T,Wind);
        if(Now && !Wet[I])
        {
            Impacts[(Strike++)%4]=Point(Tip,T);
        }
        Wet[I]=Now;
        // Two rigid links, hand fixed on the shaft, elbow directed down and outward.
        const FVector A(-6.,18.*S,77.),B(-5.,27.*S,49.),C(-38.,19.*S,47.);
        const FVector Hand=Lock+Blade.RotateVector(C-Lock);
        const FVector Axis=(Hand-A).GetSafeNormal();
        const double D=(Hand-A).Size();
        const double Along=((B-A).SizeSquared()-(C-B).SizeSquared()+D*D)/(2.*D);
        const FVector Perp=FVector::VectorPlaneProject(FVector(.62,.49*S,-1.),Axis).GetSafeNormal();
        const FVector Elbow=A+Axis*Along+Perp*FMath::Sqrt(FMath::Max(0.,(B-A).SizeSquared()-Along*Along));
        const FQuat Q1=FQuat::FindBetweenVectors(B-A,Elbow-A);
        const FQuat Q2=FQuat::FindBetweenVectors(C-B,Hand-Elbow);
        Place(Upper[I],Pos+Body.RotateVector(A-Q1.RotateVector(A)),Body*Q1);
        Place(Lower[I],Pos+Body.RotateVector(Elbow-Q2.RotateVector(B)),Body*Q2);
    }
    void Advance(double Dt,double Gas,double Helm)
    {
        Wind+=(float(Storm)-Wind)*(1.f-FMath::Exp(-1.8f*float(Dt)));
        T+=Dt*(1.+Wind*.4);
        Power+=(Gas-Power)*(1.-FMath::Exp(-4.8*Dt));
        Stroke=FMath::Fmod(Stroke+Dt*(2.2+1.7*Power),2.*UE_PI);
        const double Thrust=Power*(131.+111.*FMath::Cos(Stroke));
        Speed+=Dt*(Thrust-.145*Speed-.00078*Speed*FMath::Abs(Speed));
        Turn+=Dt*(Helm*(.49+.0012*Speed)-Turn)*3.55;
        Bearing=FMath::UnwindRadians(Bearing+Turn*Dt);
        const FVector Front(FMath::Cos(Bearing),FMath::Sin(Bearing),0),Right(-Front.Y,Front.X,0);
        FVector Next=Pos+Front*Speed*Dt;
        // A short lane between moorings opens into the bay. Stop before the anchored sailboats.
        bool Clear=Next.X>=2350 && Next.X<11200 && FMath::Abs(Next.Y)<5250 &&
            (Next.X>3000 || FMath::Abs(Next.Y)<90.+(Next.X-2350)*.48);
        for(const FVector& Mooring : {FVector(6150,500,0),FVector(9900,-3240,0)})
            if(FVector::Dist2D(Next,Mooring)<665.)Clear=false;
        if(Clear)Pos=Next; else Speed=0;
        // Four waterline samples, damped heave, pitch and roll. Do not include the boat's own wake.
        const double Bow=Elevation(Pos+Front*154.,T,Wind),Stern=Elevation(Pos-Front*154.,T,Wind);
        const double Port=Elevation(Pos-Right*60.,T,Wind),Starboard=Elevation(Pos+Right*60.,T,Wind);
        Heave.Move((Bow+Stern+Port+Starboard)*.25+Wind*9.*FMath::Sin(2.5*T),9.4,Dt);
        Pitch.Move(FMath::Atan2(Bow-Stern,308.)+.009*Power*FMath::Cos(Stroke)+Wind*.085*FMath::Cos(2.5*T),8.3,Dt);
        Roll.Move(FMath::Atan2(Starboard-Port,120.)-.000135*Speed*Turn+Wind*(.11+.17*FMath::Abs(FMath::Sin(Bearing)))*FMath::Sin(3.2*T),7.3,Dt);
        Pos.Z=Heave.X;
        Interval+=Dt;
        if(Interval>=.48)
        {
            Interval-=.48;
            for(int I=8;I>0;--I)Trail[I]=Trail[I-1];
            Trail[0]=Point(Pos,FMath::Clamp(Speed/310.,0.,1.));
        }
    }
    void View()
    {
        if(!Aboard || !Camera.IsValid())return;
        const FVector Fwd(FMath::Cos(Bearing),FMath::Sin(Bearing),0),Side(-Fwd.Y,Fwd.X,0);
        FVector Eye,Look;
        if(Mode==2)
        {
            Eye=Pos-Fwd*192.+Side*230.;
            Eye.Z=-FMath::Clamp(60.+(Eye.X-2750.)*.15,39.,142.);
            Look=Pos+Fwd*75.;Look.Z=-9.;
        }
        else if(CloseRescue && Mode==0)
        {
            Eye=Pos-Fwd*361.-Side*355.;Eye.Z=294.;
            Look=Pos+Fwd*70.-Side*113.;Look.Z=33.;
        }
        else if(Mode==1)
        {
            Eye=Pos-Fwd*317.+Side*495.;Eye.Z=645.;
            Look=Pos-Fwd*54.;
        }
        else
        {
            Eye=Pos-Fwd*645.+Side*126.;
            Eye.Z=231.+7.*FMath::Sin(T*1.2);
            Look=Pos+Fwd*170.;Look.Z=19.;
        }
        Camera->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
        auto* Lens=Camera->GetCameraComponent();
        Lens->SetFieldOfView(Mode==2?92.f:74.f);
        Lens->bConstrainAspectRatio=false;
        // Above water the skiff shares the shore's sky, exposure and storm.
        // Only a submerged lens needs a different grade.
        Lens->PostProcessBlendWeight=Mode==2?1.f:0.f;
        auto& Fog=Lens->PostProcessSettings;
        Fog.bOverride_SceneColorTint=true;
        Fog.SceneColorTint=FLinearColor(.36f,.86f,.71f,1);
        Fog.bOverride_AutoExposureBias=true;
        Fog.AutoExposureBias=.55f;
    }
    void Tick(APlayerController* PC,float Delta)
    {
        if(!Surface.IsValid()||!Camera.IsValid())return;
        const double Step=FMath::Clamp(double(Delta),0.,.15);
        const double Gas=Aboard && !HoldStation && PC->IsInputKeyDown(EKeys::W)?1.:0.;
        const double Helm=Aboard && !HoldStation?double(PC->IsInputKeyDown(EKeys::D))-double(PC->IsInputKeyDown(EKeys::A)):0.;
        if(HoldStation){Speed=0;Power=0;Turn=0;}
        const int32 N=FMath::Max(1,FMath::CeilToInt(Step*100.));
        for(int32 I=0;I<N;++I)
        {
            Advance(Step/N,Gas,Helm);
            if(Aboard && PC->IsInputKeyDown(EKeys::S))Speed*=FMath::Exp(-2.25*Step/N);
        }
        const FQuat Body=FQuat(FVector::UpVector,Bearing)*FQuat(FVector::RightVector,-Pitch.X)*FQuat(FVector::ForwardVector,Roll.X);
        for(auto& Part:Hull)Place(Part,Pos,Body);
        Row(0,Body);Row(1,Body);
        Surface->SetScalarParameterValue(TEXT("LakeTime"),float(T));
        for(auto& Ref:Shoal)if(auto* Bed=Ref.Get())Bed->SetScalarParameterValue(TEXT("LakeTime"),float(T));
        if(WestSurface.IsValid())WestSurface->SetScalarParameterValue(TEXT("LakeTime"),float(T));
        Surface->SetVectorParameterValue(TEXT("Hull"),Point(Pos,Bearing));
        const double Amount=FMath::Clamp(Speed/310.,0.,1.);
        Surface->SetVectorParameterValue(TEXT("Flow"),FLinearColor(float(Amount),float(Interval),Wind,1));
        Surface->SetVectorParameterValue(TrailNames[0],Point(Pos,Amount));
        for(int I=0;I<9;I++)Surface->SetVectorParameterValue(TrailNames[I+1],Trail[I]);
        for(int I=0;I<4;I++)Surface->SetVectorParameterValue(HitNames[I],Impacts[I]);
        if(Mode==2 && Pos.X<3020.)Mode=0;
        View();
        if(LogRun && T>=NextReport)
        {
            NextReport=T+.25;
            UE_LOG(LogTemp,Display,TEXT("WITNESS boat t=%.2f aboard=%d mode=%d xy=%.1f,%.1f z=%.2f roll=%.4f speed=%.2f strikes=%d"),
                T,int(Aboard),Mode,Pos.X,Pos.Y,Pos.Z,Roll.X,Speed,Strike);
        }
    }
};
}
