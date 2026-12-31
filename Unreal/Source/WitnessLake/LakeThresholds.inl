// Included inside LakeHomeArt. Local centimetres from the bottom of the
// courtyard gate. Its long front ends in a return 600 cm to the right.
// Four material batches share one frame, with no new tick, blocking shape or actor.
namespace TrapYard
{
    constexpr double Corner=600.;

    // The wall seat is level, but its front corners straddle a steep crest.
    // Keep the usable top and the existing blocker where actors expect them.
    // Infill only the footprint of the lower 186 x 35 cm course in dress_kit.
    static void SeatFooting(UWorld* World,AActor* Owner,UInstancedStaticMeshComponent* Seats)
    {
        for(int32 I=0;I<Seats->GetInstanceCount();++I)
        {
            FTransform Seat;
            if(!Seats->GetInstanceTransform(I,Seat,true))continue;
            const FVector2D M=ALakeMission::Metres(Seat.GetLocation());
            if(FVector2D::Distance(M,FVector2D(-15.392,29.38))>.24)continue;
            // Sample the exposed face directly on the landscape. A trace here
            // would hit the very seat we are trying to support.
            double Gap=0.;
            for(TActorIterator<ALandscapeProxy> Land(World);Land;++Land)
            {
                if(!FMath::IsNearlyEqual(Land->GetActorScale3D().X,100.,.5))continue;
                for(int32 K=-6;K<=6;++K)
                {
                    const FVector P=Seat.TransformPosition(FVector(15.*K,36.,0.));
                    const auto Z=Land->GetHeightAtLocation(P);
                    if(Z.IsSet())Gap=FMath::Max(Gap,P.Z-Z.GetValue());
                }
                if(Gap>1.)break;
            }
            if(Gap<=1.||Gap>90.)return;
            Surface Facing;
            FRandomStream R(7429);
            const FVector3f Basalt(.30f,.294f,.28f);
            // A recessed core closes the joints. Broken stone arrises stand
            // 2–4 cm proud of it. The lowest course penetrates the bank.
            const double Base=-Gap-9.;
            Facing.Quad({91.,32.,Base},{-91.,32.,Base},{-91.,32.,5.},{91.,32.,5.},Basalt*.59f);
            double Top=4.;
            for(int32 Row=0;Top>Base;++Row)
            {
                const double Low=Top-(Row==0?20.:17.);
                const int32 Blocks=Row%2?6:5;
                double Left=-92.;
                for(int32 K=1;K<=Blocks;++K)
                {
                    const double Right=K==Blocks?92.:-92.+184.*K/Blocks+R.FRandRange(-5.f,5.f);
                    const double Lip=R.FRandRange(34.7f,36.9f);
                    const FVector3f Hue=Basalt*R.FRandRange(.84f,1.08f);
                    const FVector A(Left+1.6,Lip,Low+.7),B(Right-1.3,Lip,Low+.8);
                    const FVector C(Right-1.,Lip,Top-.7),D(Left+1.1,Lip,Top-1.);
                    const FVector E(Left,32.,Low),F(Right,32.,Low);
                    const FVector G(Right,32.,Top),H(Left,32.,Top);
                    Facing.Quad(B,A,D,C,Hue,float(Left*.01),float(Low*.01));
                    Facing.Quad(A,E,H,D,Hue*.85f);
                    Facing.Quad(F,B,C,G,Hue*.85f);
                    Facing.Quad(C,D,H,G,Hue*.92f);
                    Facing.Quad(A,B,F,E,Hue*.66f);
                    Left=Right;
                }
                for(const double End:{-92.,92.})
                {
                    const double U=End<0.?32.:1.,V=33.-U;
                    Facing.Quad({End,U,Low},{End,V,Low},{End,V,Top},{End,U,Top},Basalt*.88f);
                }
                Top=Low;
            }
            Facing.Finish(Owner,Seat,LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/LakeRegion/Capernaum/M_TownStone.M_TownStone")),7000.f,false);
            UE_LOG(LogTemp,Display,TEXT("Lake Home Art: wall seat footing at %.2f %.2f, gap %.1f cm"),M.X,M.Y,Gap);
            return;
        }
    }

    // A frame of bent ribs narrows at the base. Bands pass alternately inside
    // and outside them. The third basket is still on its forming hoop.
    static void Trap(Yard& Y,FVector Hook,double Length,double Width,double Lean,bool Unfinished)
    {
        const int32 Ribs=LakeCraft::Quality()>1?16:12;
        const FVector3f Cane(.494f,.328f,.164f);
        const FVector Axis(0.,FMath::Sin(Lean),-FMath::Cos(Lean));
        const FVector Tangent(0.,FMath::Cos(Lean),FMath::Sin(Lean));
        const FVector Lip=Hook+Axis*(Width*.86);
        auto Point=[&](int32 I,double T,double Over)
        {
            const double A=2.*PI*I/Ribs;
            const double Profile=.88+.17*FMath::Sin(T*PI)-.64*T*T;
            const double Radius=Width*(Profile+.029*FMath::Sin(3.*A+.4*T))+Over;
            return Lip+Axis*(Length*T)+(FVector(FMath::Cos(A),0.,0.)+Tangent*FMath::Sin(A))*Radius;
        };
        auto Band=[&](double T,double Offset,double Gauge,FVector3f Tint,int32 Phase)
        {
            for(int32 I=0;I<Ribs;++I)
            {
                const double Weave=Phase==0?0.:((I%2)?-.64:.64)*Phase;
                Yard::Rod(Y.Cord,Point(I,T,Offset+Weave),Point(I+1,T,Offset-Weave),Gauge,Gauge,Tint,4);
            }
        };
        for(int32 I=0;I<Ribs;++I)
        {
            const FVector3f Colour=Cane*Y.R.FRandRange(.74f,1.17f);
            for(int32 J=0;J<5;++J)
                Yard::Rod(Y.Cord,Point(I,J*.20,0.),Point(I,(J+1)*.20,0.),.58,.55,Colour,4);
            if(!Unfinished)
            {
                const FVector Rim=Point(I,0.,-1.5);
                const FVector Throat=Lip+Axis*(Length*.29)+(Rim-Lip)*.29;
                Yard::Rod(Y.Cord,Rim,Throat,.51,.31,Colour*.68f,3);
                Yard::Rod(Y.Cord,Point(I,1.,0.),Lip+Axis*(Length*1.03),.48,.37,Colour*.76f,3);
            }
        }
        for(const double T:{0.,.47,1.})Band(T,0.,1.08,Cane*.70f,0);
        const int Rows=Ribs==16?20:13;
        for(int32 Row=Unfinished?Rows/2:1;Row<Rows;++Row)
            Band(double(Row)/Rows,0.,.56,Cane*Y.R.FRandRange(.78f,1.2f),(Row%2)?1:-1);
        for(int32 Sign:{-1,1})
            Yard::Rod(Y.Cord,Hook,Point(Sign*Ribs/4,0.,0.),.82,.73,Twine*.81f);
    }

    static void Rack(Yard& Y)
    {
        // Anchor at the solid east wall, well clear of the gate and bench.
        // The existing rug is at y=-96 and the vine is at y=-484.
        for(const double Along:{-169.,-376.})
        {
            const FVector Peg(Corner+57.,Along,161.);
            Yard::Rod(Y.Timber,Peg-FVector(42.,0.,3.),Peg+FVector(6.,0.,1.),4.9,4.1,Cedar,8);
            Yard::Rod(Y.Timber,Peg+FVector(6.,0.,1.),Peg+FVector(6.4,0.,1.04),4.1,.05,Cedar*.67f,8);
            Yard::Rod(Y.Timber,Peg-FVector(38.,0.,48.),Peg-FVector(4.,0.,1.),3.4,2.8,Cedar*.74f);
            for(int32 K=-2;K<=2;++K)
            {
                const double X=Corner+55.+K*1.36;
                Yard::Rod(Y.Cord,FVector(X,Along+3.,157.),FVector(X+.76,Along+4.,167.),.78,.8,Twine);
                Yard::Rod(Y.Cord,FVector(X+.76,Along+4.,167.),FVector(X-.45,Along-4.,168.),.8,.78,Twine);
                Yard::Rod(Y.Cord,FVector(X-.45,Along-4.,168.),FVector(X,Along-3.,157.),.78,.78,Twine);
            }
        }
        const FVector Start(Corner+54.,-152.,165.),End(Corner+54.,-397.,165.);
        Yard::Rod(Y.Timber,Start,End,3.2,2.7,Cedar*.95f,9);
        Yard::Rod(Y.Timber,Start,Start+FVector(0,.6,0),3.2,.03,Cedar*.76f,9);
        Yard::Rod(Y.Timber,End,End-FVector(0,.6,0),2.7,.03,Cedar*.78f,9);
        Trap(Y,{Corner+54.,-207.,165.},88.,21.,.065,false);
        Trap(Y,{Corner+54.,-271.,165.},72.,17.,-.077,false);
        Trap(Y,{Corner+54.,-337.,165.},93.,20.,.083,true);
    }

    // Follow the grade through the turn. Every stone is embedded in the
    // actual floor, including where the exposed footing is nearly 80 cm high.
    static int32 Skirt(Yard& Y,UWorld* World,AActor* Owner,const FTransform& Frame)
    {
        const FCollisionQueryParams Ignore(NAME_None,false,Owner);
        // Dusty fragments at intervals where runoff has collected. A continuous
        // exposed course here makes the door approach look artificially curbed.
        const FVector3f Basalt(.419f,.371f,.296f);
        int32 Count=0;
        auto Course=[&](FVector Start,FVector Along,FVector Outward,double Length)
        {
            double Run=Y.R.FRandRange(2.f,21.f);
            while(Run<Length-12.)
            {
                const double Size=FMath::Min(Length-Run,double(Y.R.FRandRange(8.f,31.f)));
                const FVector Probe=Start+Along*(Run+.5*Size)+Outward*48.;
                Run+=Size+(Y.R.FRand()<.62f?Y.R.FRandRange(28.f,113.f):Y.R.FRandRange(0.f,8.f));
                const FVector At=Frame.TransformPosition(Probe);
                FHitResult Hit;
                if(!World->LineTraceSingleByChannel(Hit,At+FVector(0.,0.,46.),At-FVector(0.,0.,118.),ECC_Pawn,Ignore)
                    ||Hit.ImpactNormal.Z<.84||!Hit.GetComponent()||Hit.GetComponent()->GetMobility()!=EComponentMobility::Static)
                    continue;
                const FVector Normal=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal);
                const FVector Ground=Frame.InverseTransformPosition(Hit.ImpactPoint);
                auto Embed=[&](FVector Offset,double Depth)
                {
                    const double Fall=FVector::DotProduct(Normal,Offset)/Normal.Z;
                    return Ground+Offset-FVector(0.,0.,Fall+Depth);
                };
                const double H=Y.R.FRandRange(3.4f,8.8f);
                const float Value=Y.R.FRandRange(.89f,1.15f);
                Y.Stone(Embed(Outward*Y.R.FRandRange(-19.f,-8.f),H*Y.R.FRandRange(.42f,.71f)),
                    Size*.52,Y.R.FRandRange(4.f,9.f),H,Along.Rotation().Yaw*PI/180.+Y.R.FRandRange(-.61f,.61f),Basalt*Value);
                ++Count;
                const int32 Chips=Y.R.RandRange(1,5);
                for(int32 J=0;J<Chips;++J)
                {
                    const double Radius=Y.R.FRandRange(1.2f,4.1f);
                    const FVector D=Along*Y.R.FRandRange(-14.f,14.f)+Outward*Y.R.FRandRange(-8.f,12.f);
                    Y.Stone(Embed(D,Radius*.45),Radius,Radius*.76,Radius*.84,Y.R.FRand()*PI,Basalt*Y.R.FRandRange(.8f,1.45f));
                }
            }
        };
        // Omit the entrance stairs, wall seat and the cluster of pots.
        Course({-480.,0.,0.},{1.,0.,0.},{0.,1.,0.},370.);
        Course({110.,0.,0.},{1.,0.,0.},{0.,1.,0.},93.);
        Course({426.,0.,0.},{1.,0.,0.},{0.,1.,0.},192.);
        Course({Corner,18.,0.},{0.,-1.,0.},{1.,0.,0.},629.);
        return Count;
    }

    // At the family door, bulbs dry in bunches beside the jar stand. The
    // wall segment at x=221..408 is solid and ends before the high window.
    // Use the existing household's mesh batches, random stream and culling.
    static void Stores(Yard& Y)
    {
        const FVector3f Flax(.62f,.478f,.265f);
        const FVector3f Husk(.72f,.594f,.412f);
        for(const double X:{225.,376.})
        {
            Yard::Rod(Y.Timber,{X,19.,178.},{X,53.,183.},2.8,2.23,Cedar,7);
            Yard::Rod(Y.Timber,{X,53.,183.},{X,53.4,183.04},2.23,.04,Cedar*.67f,7);
        }
        auto Line=[](double F)
        {
            return FVector(225.+151.*F,45.,184.6-36.*F*(1.-F));
        };
        for(int32 I=0;I<24;++I)
            Yard::Rod(Y.Cord,Line(I/24.),Line((I+1.)/24.),.78,.78,Flax,4);
        for(double F:{.155,.433,.804})
        {
            const FVector A=Line(F);
            const int32 Number=Y.R.RandRange(7,12);
            const double Hang=Y.R.FRandRange(11.f,25.f);
            const FVector Tail=A+FVector(Y.R.FRandRange(-3.f,3.f),.8,-Hang-Number*3.5);
            Yard::Rod(Y.Cord,A,Tail,1.15,.7,Flax,5);
            for(int32 I=0;I<Number;++I)
            {
                const double U=(Hang+I*3.5)/(Hang+Number*3.5);
                const double Angle=I*2.38+F*PI;
                const FVector Stalk=FMath::Lerp(A,Tail,U);
                const FVector Base=Stalk+FVector(4.6*FMath::Cos(Angle),4.6*FMath::Sin(Angle),-6.);
                const double Radius=Y.R.FRandRange(3.4f,4.9f);
                const FVector3f Hue=Husk*Y.R.FRandRange(.81f,1.12f);
                Yard::Rod(Y.Cord,Stalk,Base+FVector(0.,0.,2.),.5,1.15,Flax*.78f,4);
                Yard::Rod(Y.Cord,Base+FVector(0.,0.,2.),Base-FVector(0.,0.,2.),1.15,Radius,Hue,6);
                Yard::Rod(Y.Cord,Base-FVector(0.,0.,2.),Base-FVector(0.,0.,5.),Radius,.38,Hue*.86f,6);
            }
        }
    }
}

static void DressTrapYard(UWorld* World,AActor* Owner,FTransform Frame)
{
    Frame.SetScale3D(FVector::OneVector);
    Yard Y;
    Y.R.Initialize(57373);
    TrapYard::Rack(Y);
    const int32 Embedded=TrapYard::Skirt(Y,World,Owner,Frame);
    Y.Repair(178.,38.,54.,61.);
    Y.Repair(519.,57.,64.,76.);
    Y.Repair(-345.,40.,71.,48.);
    const int32 Tris=Y.Timber.Mesh.TriangleCount()+Y.Cord.Mesh.TriangleCount()+
        Y.Masonry.Mesh.TriangleCount()+Y.Plaster.Mesh.TriangleCount();
    Y.Finish(Owner,Frame);
    UE_LOG(LogTemp,Display,TEXT("Lake Home Art: trap yard, %d embedded stones, %d triangles"),Embedded,Tris);
}
