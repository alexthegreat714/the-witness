// Short-lived, local details. Each component belongs to the current town.
// No save state, collisions, hard actor references or polling distant actors.
namespace LakeLife
{
    using FPart=UDynamicMeshComponent;
    using FLightMesh=LakeMarketArt::Surface;
    using FWeak=TWeakObjectPtr<FPart>;
    struct FRoot
    {
        TWeakObjectPtr<UInstancedStaticMeshComponent> Bed;
        int32 Index=0;
        FTransform Original;
        FVector Deflection=FVector::ZeroVector;
    };
    struct FMist
    {
        FWeak Card;
        FVector Foot=FVector::ZeroVector;
        float Age=99,Opacity=0;
    };
    struct FPrint
    {
        FWeak Mark;
        float Life=0;
    };
    struct FWave
    {
        FWeak Mesh;
        float Age=99,Size=0;
    };
    struct FStreet
    {
        TWeakObjectPtr<AActor> Owner;
        TWeakObjectPtr<ATownsfolk> Town;
        TWeakObjectPtr<UMaterialInterface> Earth,Water,Dust,Smoke;
        TArray<FRoot> Roots;
        TMap<FIntPoint,TArray<int32>> Grid;
        TArray<int32> Moving;
        TArray<FVector> Ovens,Barley;
        TArray<FWeak> Flies;
        FMist Puffs[6],Chimney[4],Chaff[2];
        FPrint Prints[38];
        FWave Waves[9];
        int Stamp=0,Beat=0,Puff=0,Wave=0;
        float Brush=0,Air=0,Drip=0,Clock=0,Distance=0,Hours=9;
        FVector Last=FVector::ZeroVector;
        FRandomStream R{17067};
    };
    static FStreet Street;
    static FPart* Part(FLightMesh& S,UMaterialInterface* Material,float Range)
    {
        AActor* Owner=Street.Owner.Get();
        if(!Owner||!Material||!S.Mesh.TriangleCount())return nullptr;
        auto* C=NewObject<FPart>(Owner);
        C->SetMobility(EComponentMobility::Movable);
        C->SetupAttachment(Owner->GetRootComponent());
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
        C->SetCastShadow(false);C->bAffectDistanceFieldLighting=false;
        C->SetMesh(MoveTemp(S.Mesh));C->SetTangentsType(EDynamicMeshComponentTangentsMode::AutoCalculated);
        C->SetMaterial(0,Material);C->SetCullDistance(Range);
        Owner->AddInstanceComponent(C);C->RegisterComponent();
        return C;
    }
    static FIntPoint Cell(FVector P){return FIntPoint(FMath::FloorToInt(P.X/155.),FMath::FloorToInt(P.Y/155.));}
    static void Build(UWorld* World,AActor* Owner)
    {
        Street=FStreet();
        auto& S=Street;
        S.Owner=Owner;
        S.Earth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/LakeRegion/Capernaum/M_TownEarth.M_TownEarth"));
        S.Water=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/LakeRegion/Capernaum/M_TownWater.M_TownWater"));
        S.Dust=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Story/M_Dust.M_Dust"));
        S.Smoke=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Story/M_Smoke.M_Smoke"));
        for(TActorIterator<ALakeTown> It(World);It;++It)
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> Beds(*It);
            for(auto* C:Beds)
            {
                const bool Grass=C->ComponentHasTag(TEXT("LakeSoftGrass"));
                if(!C->GetStaticMesh())continue;
                const auto Label=C->GetStaticMesh()->GetName();
                const bool Oven=Label==TEXT("SM_Oven")||Label==TEXT("SM_GreatOven");
                const bool Barley=Label==TEXT("SM_Barley");
                if(!Grass&&!Oven&&!Barley)continue;
                for(int32 N=0;N<C->GetInstanceCount();++N)
                {
                    FTransform T;
                    if(!C->GetInstanceTransform(N,T,true))continue;
                    const FVector P=T.GetLocation();
                    if(Oven)
                    {
                        const auto Box=C->GetStaticMesh()->GetBoundingBox();
                        const FVector Vent=T.TransformPosition(FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Max.Z-4.));
                        if(!World->LineTraceTestByChannel(Vent+FVector(0,0,16),Vent+FVector(0,0,465),ECC_Visibility))
                            S.Ovens.Add(Vent);
                    }
                    else if(Barley)
                    {
                        if(N%19==0&&!S.Barley.ContainsByPredicate([&](const FVector& Q)
                           {return FVector::DistSquared(P,Q)<730.*730.;}))S.Barley.Add(P);
                    }
                    else
                    {
                        const int K=S.Roots.Add({C,N,T});
                        S.Grid.FindOrAdd(Cell(P)).Add(K);
                    }
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("LAKE local detail roots=%d ovens=%d barley=%d catches=%d"),
            S.Roots.Num(),S.Ovens.Num(),S.Barley.Num(),LakeMarketArt::FishBoards.Num());
    }

    // Only inspect the neighbouring cells. Once touched, a tuft springs back
    // to its exact authored rotation, including when leaving the area at speed.
    static void Bend(FVector At,FVector Forward,bool Riding,float Dt)
    {
        auto& S=Street;
        const FIntPoint Centre=Cell(At);
        const float Reach=Riding?66.f:44.f;
        for(int I=-1;I<=1;++I)for(int J=-1;J<=1;++J)
        if(const auto* Neighbours=S.Grid.Find(Centre+FIntPoint(I,J)))
            for(int K:*Neighbours)if(FVector::DistSquared(At,S.Roots[K].Original.GetLocation())<Reach*Reach)S.Moving.AddUnique(K);
        TArray<UInstancedStaticMeshComponent*,TInlineAllocator<12>> Dirty;
        for(int I=S.Moving.Num()-1;I>=0;--I)
        {
            auto& R=S.Roots[S.Moving[I]];
            auto* C=R.Bed.Get();
            if(!C){S.Moving.RemoveAtSwap(I);continue;}
            const FVector V=R.Original.GetLocation()-At;
            const float Press=1.f-FMath::SmoothStep(4.f,Reach,float(V.Size()));
            const FVector Aim=(V.GetSafeNormal2D()+Forward*.47).GetSafeNormal2D()*double(Press)*(Riding?1.16:.91);
            const FVector Old=R.Deflection;
            R.Deflection=FMath::Lerp(Old,Aim,1.-FMath::Exp(-Dt*(Press>.05f?17.:4.8)));
            if(Press<=0&&R.Deflection.SizeSquared()<.00009)
            {
                R.Deflection=FVector::ZeroVector;S.Moving.RemoveAtSwap(I);
            }
            else if((R.Deflection-Old).SizeSquared()<.000001)continue;
            FTransform T=R.Original;
            const FQuat Rot=FQuat::FindBetweenNormals(FVector::UpVector,(FVector::UpVector+R.Deflection).GetSafeNormal());
            T.SetRotation(Rot*T.GetRotation());
            C->UpdateInstanceTransform(R.Index,T,true,false,true);Dirty.AddUnique(C);
        }
        for(auto* C:Dirty)C->MarkRenderInstancesDirty();
    }

    // Staged dust/smoke shaders use a UV sheet. Keep the foot of the plume
    // anchored at its actual source even as the camera turns.
    static void Veil(FMist& Mist,FVector Base,FVector Eye,float Width,float Height,float Amount,float Wind,bool Smoke=false)
    {
        FPart* C=Mist.Card.Get();
        if(Amount<.003f){if(C&&C->IsVisible())C->SetVisibility(false);return;}
        if(!C)
        {
            FLightMesh S;
            const double L=Smoke?-26.:-50.;
            S.Quad({0,L,0},{0,L+100,0},{0,L+100,100},{0,L,100},FVector3f(1,1,1));
            auto* UV=S.Mesh.Attributes()->PrimaryUV();
            UV->SetElement(0,FVector2f(0,1));UV->SetElement(1,FVector2f(1,1));
            UV->SetElement(2,FVector2f(1,0));UV->SetElement(3,FVector2f(0,0));
            C=Part(S,Smoke?Street.Smoke.Get():Street.Dust.Get(),Smoke?7600:6600);
            if(!C)return;
            C->CreateDynamicMaterialInstance(0);Mist.Card=C;
        }
        if(!C->IsVisible())C->SetVisibility(true);
        if(auto* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))M->SetScalarParameterValue(TEXT("Amount"),Amount);
        const float Yaw=(Eye-Base).Rotation().Yaw;
        C->SetWorldTransform(FTransform(FRotator(0,Yaw,Wind),Base,FVector(1,Width*.01,Height*.01)));
    }
    static void Mark(FVector Foot,FVector Dir,FVector Normal,bool Ride,int Side,float Wet)
    {
        auto& S=Street;
        auto& Slot=S.Prints[S.Stamp++%UE_ARRAY_COUNT(S.Prints)];
        auto& R=LakeRoad::Imprint;
        int Near=-1;
        double Range=340.*340.;
        if(R.World.Get()==S.Owner->GetWorld())
        {
            for(int I=0;I<R.Lines.Num();++I)
            {
                const double D=(R.Lines[I].Pos-FVector2D(Foot)).SizeSquared();
                if(D<Range){Near=I;Range=D;}
            }
        }
        const FVector Right(-Dir.Y,Dir.X,0);
        FLightMesh Shape;
        const auto Point=[&](float X,float Y)
        {
            FVector P=Foot+Dir*double(X)+Right*double(Y*Side);
            P.Z-=((P-Foot)|Normal)/Normal.Z;
            if(Near>=0)P.Z=R.Height(FVector2D(P),Near,P.Z);
            return P-Foot+FVector(0,0,.165);
        };
        const auto Dye=FVector3f(.353f,.305f,.253f)*(1.f-.24f*Wet);
        auto Stroke=[&](float A,float B,float C,float D,float E,float F,float G,float H,float K)
        {
            const auto P=Point(A,B),Q=Point(C,D),U=Point(E,F),V=Point(G,H);
            if(Side>0)Shape.Quad(P,Q,U,V,Dye*K);
            else Shape.Quad(V,U,Q,P,Dye*K);
        };
        if(Ride)
        {
            for(int I=-6;I<6;++I)
            {
                const float A=I*.36f,B=A+.33f;
                Stroke(5.7f*cosf(A),4.7f*sinf(A),5.64f*cosf(B),4.7f*sinf(B),
                    3.72f*cosf(B),3.2f*sinf(B),3.9f*cosf(A),3.3f*sinf(A),S.R.FRandRange(.83f,1.06f));
            }
        }
        else
        {
            constexpr float W[]={1.4f,3.45f,3.65f,2.84f,3.78f,4.46f,4.28f,3.05f,1.05f};
            for(int I=0;I<8;++I)
            {
                const float A=-11+I*3.f,B=A+S.R.FRandRange(2.56f,3.f);
                const float K=S.R.FRandRange(.9f,1.16f)+(I==3?.11f:0.f);
                for(int H=-1;H<1;++H)
                    Stroke(A,W[I]*H,B,W[I+1]*H,B,W[I+1]*(H+1),A,W[I]*(H+1),K+.02f*H);
            }
        }
        auto* C=Slot.Mark.Get();
        if(!C){C=Part(Shape,S.Earth.Get(),1470);Slot.Mark=C;}
        else C->SetMesh(MoveTemp(Shape.Mesh));
        if(C){C->SetWorldLocation(Foot);C->SetVisibility(true);Slot.Life=S.R.FRandRange(9.f,13.f)*(1.f-.51f*LakeCraft::Climate.Rain);}
    }
    static void Ripple(FVector Center,FQuat Frame,float Radius)
    {
        auto& S=Street;
        auto& Ring=S.Waves[S.Wave++%UE_ARRAY_COUNT(S.Waves)];
        auto* C=Ring.Mesh.Get();
        if(!C)
        {
            FLightMesh M;
            for(int I=0;I<22;++I)
            {
                const double A=I*2.*PI/22,B=(I+1)*2.*PI/22;
                const FVector P(cos(A),sin(A),0),Q(cos(B),sin(B),0);
                M.Quad(P*10.,Q*10.,Q*9.32+FVector(0,0,.24),P*9.32+FVector(0,0,.24),FVector3f(.46f,.46f,.43f));
            }
            C=Part(M,S.Water.Get(),1700);Ring.Mesh=C;
        }
        if(!C)return;
        C->SetWorldLocationAndRotation(Center,Frame);C->SetVisibility(true);
        Ring.Age=0;Ring.Size=Radius;
    }

    static void Air(ALakeWalker* Walker,FVector Feet,FVector Eye,float Time,float Rain,float Wind)
    {
        auto& S=Street;
        const float Hour=S.Hours;
        const float Sunny=FMath::SmoothStep(5.7f,8.f,Hour)*(1.f-FMath::SmoothStep(16.f,18.f,Hour))*(1.f-Rain);
        const bool Rest=S.Town.IsValid()&&S.Town->Sabbath();
        const float Meals=Rest?0.f:FMath::Max3(1.f-FMath::Abs(Hour-7.8f)*.36f,1.f-FMath::Abs(Hour-12.f)*.72f,1.f-FMath::Abs(Hour-17.3f)*.45f);
        int N=0;
        for(const FVector& Vent:S.Ovens)
        {
            if(N>=UE_ARRAY_COUNT(S.Chimney))break;
            const float Fade=1.f-FMath::SmoothStep(4400.f,6800.f,float(FVector::Dist(Eye,Vent)));
            if(Fade<=0)continue;
            const float Flicker=.84f+.16f*FMath::Sin(Time*.82f+float(Vent.X));
            Veil(S.Chimney[N++],Vent,Eye,151,212+Flicker*39,Flicker*Fade*FMath::Max(0.f,Meals)*.23f*(1.f-Rain*.63f),Wind*6.f,true);
        }
        for(;N<UE_ARRAY_COUNT(S.Chimney);++N)if(auto* C=S.Chimney[N].Card.Get())C->SetVisibility(false);
        // Winnowing chaff over barley beds. Sparse strokes between work bouts.
        N=0;
        for(const auto& Field:S.Barley)
        {
            if(Rest||N>=UE_ARRAY_COUNT(S.Chaff))break;
            const double D=FVector::DistSquared(Field,Eye);
            if(D<1100.*1100.||D>5700.*5700.)continue;
            const float Cycle=Time+float(Field.Y)*.023f;
            const float Burst=FMath::Max(0.f,FMath::Sin(.69f*Cycle)+.27f*FMath::Sin(1.3f*Cycle)-.48f);
            Veil(S.Chaff[N++],Field+FVector(Wind*75,28,63),Eye,190,114,Burst*Sunny*.17f,Wind*12.f);
        }
        for(;N<UE_ARRAY_COUNT(S.Chaff);++N)if(auto* C=S.Chaff[N].Card.Get())C->SetVisibility(false);
        int K=0;
        for(const auto& Base:LakeMarketArt::FishBoards)
        {
            for(int J=0;J<2;++J,++K)
            {
                if(!S.Flies.IsValidIndex(K))S.Flies.AddDefaulted();
                auto* C=S.Flies[K].Get();
                const float T=Time*(1.35f+.11f*K)+K*46.314f;
                if(Rest||Sunny<.39f||FVector::DistSquared(Eye,Base)>470.*470.)
                {if(C)C->SetVisibility(false);continue;}
                if(!C)
                {
                    FLightMesh Fly;
                    for(int A:{-1,1})
                    {
                        const FVector U(.41*A,0,0),V(0,.155,.11),W(0,.1,-.13);
                        Fly.Quad(-U,-V,U,V,FVector3f(.132f,.119f,.098f));
                        Fly.Quad(-U,-W,U,W,FVector3f(.13f,.107f,.075f));
                    }
                    C=Part(Fly,S.Earth.Get(),490);S.Flies[K]=C;
                }
                if(!C)continue;
                const float Range=FMath::SmoothStep(-.6f,.5f,FMath::Cos(T*.6f));
                const float Flee=1.f-FMath::SmoothStep(22.f,110.f,float(FVector::Dist2D(Feet,Base)));
                const FVector Drift(16.*cos(T*2.7)+7.*sin(T*7.7),15.*sin(T*1.35),14.+6.*cos(T*3.16));
                const FVector P=Base+FVector(0,0,27)+Drift*(.45+Range+Flee)+FVector(0,0,22*Flee);
                C->SetVisibility(true);C->SetWorldLocationAndRotation(P,FRotator(0,T*90.,24.*sin(T*3.42)));
            }
        }
    }
    static void Tick(ALakeWalker* Walker,float Dt)
    {
        auto& S=Street;
        if(!S.Owner.IsValid()||Walker->GetWorld()!=S.Owner->GetWorld()||Dt<=0||!LakeCraft::Quality())return;
        const FVector Feet=Walker->GetActorLocation()-FVector(0,0,Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        const FVector Eye=Walker->GetEye()->GetComponentLocation();
        const bool Ride=Walker->bRiding;
        const float Wet=LakeCraft::Wetness(),Rain=LakeCraft::Rain(Walker->GetWorld());
        S.Clock+=Dt;S.Air-=Dt;S.Brush-=Dt;S.Drip-=Dt;
        const float Wind=.52f+.41f*FMath::Sin(.58f*S.Clock)+.33f*FMath::Sin(.19f*S.Clock)+.69f*Rain;
        const FVector Shift=Feet-S.Last;
        const FVector Dir=Shift.GetSafeNormal2D();
        const float Moved=Shift.Size2D();
        S.Last=Feet;
        if(S.Brush<=0)
        {
            Bend(Feet,Walker->GetVelocity().GetSafeNormal2D(),Ride,.052f-S.Brush);
            S.Brush=.052f;
        }
        if(S.Air<=0)
        {
            if(!S.Town.IsValid())for(TActorIterator<ATownsfolk> It(Walker->GetWorld());It;++It){S.Town=*It;break;}
            if(S.Town.IsValid())S.Hours=S.Town->Hour;
            Air(Walker,Feet,Eye,S.Clock,Rain,Wind);
            S.Air=.045f;
        }
        if(Moved>125||Walker->bSeated||(!Walker->bSwims&&!Walker->GetCharacterMovement()->IsMovingOnGround()))S.Distance=0;
        else S.Distance+=Moved;
        const float Pace=Ride?41.f:Walker->StepLength(Walker->GetVelocity().Size2D());
        if(S.Distance>Pace&&Moved>.1f)
        {
            S.Distance=FMath::Fmod(S.Distance,Pace);
            const int Side=(S.Beat++&1)?1:-1;
            const FVector P=Feet+FVector(-Dir.Y,Dir.X,0)*(Side*(Ride?15.:8.))+Dir*(Ride?((S.Beat%4<2)?42.:-39.):5.);
            FHitResult Hit;
            if(Feet.Z<1.f||Walker->bSwims)
                Ripple(FVector(P.X,P.Y,1.),FQuat::Identity,Ride?35.f:24.f);
            else if(Walker->GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,27),P-FVector(0,0,39),ECC_WorldStatic,
                FCollisionQueryParams(NAME_None,false,Walker))&&Hit.ImpactNormal.Z>.81&&Cast<ALandscapeProxy>(Hit.GetActor()))
            {
                Mark(Hit.ImpactPoint,Dir,Hit.ImpactNormal,Ride,Side,Wet);
                if(Wet<.62f&&Rain<.35f)
                {
                    auto& H=S.Puffs[S.Puff++%UE_ARRAY_COUNT(S.Puffs)];
                    H.Foot=Hit.ImpactPoint;H.Age=0;
                    H.Opacity=(Ride?.45f:.19f)*(1.f-Wet*1.5f)*FMath::Clamp(Moved/(Dt*220.f),.38f,1.24f);
                }
            }
        }
        if(Rain>.12f&&S.Drip<=0)
        {
            const auto& Pools=LakeCraft::Climate.Pools;
            const int Start=S.R.RandRange(0,FMath::Max(0,Pools.Num()-1));
            for(int I=0;I<Pools.Num();++I)
            {
                auto* L=Pools[(I+Start)%Pools.Num()].Get();
                if(!L||!L->IsVisible()||FVector::DistSquared(Eye,L->GetComponentLocation())>1320.*1320.)continue;
                const auto& T=L->GetComponentTransform();
                Ripple(T.TransformPosition({S.R.FRandRange(-8.f,8.f),S.R.FRandRange(-4.f,4.f),.08}),T.GetRotation(),float(T.GetScale3D().X)*6.2f);
                break;
            }
            S.Drip=.064f/(Rain+.1f);
        }
        for(auto& W:S.Waves)if(W.Age<1)
        {
            W.Age+=Dt*(W.Size<9?2.7f:1.5f);
            if(auto* C=W.Mesh.Get())
            {
                const float Radius=W.Size*.1f*(.19f+.81f*W.Age);
                C->SetWorldScale3D(FVector(Radius,Radius,FMath::Max(.03f,1.f-W.Age)));
                if(W.Age>=1)C->SetVisibility(false);
            }
        }
        for(auto& P:S.Prints)if(P.Life>0)
        {
            P.Life-=Dt*(1.f+Rain);
            if(P.Life<=0)if(auto* C=P.Mark.Get())C->SetVisibility(false);
        }
        for(auto& H:S.Puffs)if(H.Age<1)
        {
            H.Age+=Dt*1.38f;
            const float T=H.Age;
            const FVector P=H.Foot+FVector(23*Wind*T,12*T,T*7-3);
            Veil(H,P,Eye,29+46*T,15+23*T,H.Opacity*FMath::Max(0.f,1-T)*FMath::SmoothStep(0.f,.18f,T),Wind*9);
        }
        static const bool Test=FParse::Param(FCommandLine::Get(),TEXT("LakeFilm"))||
            FParse::Param(FCommandLine::Get(),TEXT("CraftTiming"))||FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"))||
            FParse::Param(FCommandLine::Get(),TEXT("CraftCheck"));
        if(Test&&(int(S.Clock)!=int(S.Clock-Dt)||S.Moving.Num()))
            UE_LOG(LogTemp,Display,TEXT("LAKE local travel prints=%d puffs=%d rings=%d brushed=%d flies=%d"),S.Stamp,S.Puff,S.Wave,S.Moving.Num(),S.Flies.Num());
    }
}
