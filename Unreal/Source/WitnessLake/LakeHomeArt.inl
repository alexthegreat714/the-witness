// Small scale detail anchored to actual doorways on the lane.
// Frame units are cm: X runs along the wall, +Y points into the street.
// Keep the original doors, collision proxies, bed and interaction sockets.
namespace LakeHomeArt
{
    using Surface = LakeMarketArt::Surface;
    const FVector3f Cedar(.42f,.291f,.184f), Twine(.595f,.467f,.313f);
    struct Yard
    {
        Surface Timber, Cord, Masonry, Plaster;
        FRandomStream R{41897};
        static void Rod(Surface& S,FVector A,FVector B,double Radius,double EndRadius,
                        FVector3f Tint,int Sides=6)
        {
            const FVector Axis=(B-A).GetSafeNormal();
            if(Axis.IsNearlyZero())return;
            FVector U,V;
            Axis.FindBestAxisVectors(U,V);
            V=FVector::CrossProduct(Axis,U);
            FVector P=U;
            for(int I=1;I<=Sides;++I)
            {
                const double T=2.*PI*I/Sides;
                const FVector Q=U*FMath::Cos(T)+V*FMath::Sin(T);
                S.Quad(A+P*Radius,A+Q*Radius,B+Q*EndRadius,B+P*EndRadius,Tint,
                       float(I*Radius*.01),0);
                P=Q;
            }
        }

        void Net()
        {
            // Two sockets support the head rope. Mesh knots share positions
            // even where the sheet sags or bunches around a repair.
            auto Knot=[](int X,int Row)
            {
                const double F=X/36.,Drop=Row/16.,Belly=4.*F*(1.-F);
                return FVector(-423.+224.*F+Drop*(2.+4.*FMath::Sin(F*8.)),
                    51.-Drop*7.+(3.+Drop*3.)*FMath::Sin(F*14.+Drop)*Belly,
                    189.-F*6.-Belly*20.-Drop*(123.-Belly*11.+4.*FMath::Sin(F*11.)));
            };
            for(int X:{0,36})
            {
                const FVector P=Knot(X,0);
                Rod(Timber,P+FVector(0,-29,-6),P+FVector(0,5,1),3.1,2.6,Cedar,9);
                Rod(Timber,P+FVector(0,5,1),P+FVector(0,5.5,1.1),2.6,.04,Cedar*.79f,9);
                Rod(Timber,P+FVector(0,-25,-33),P+FVector(0,-4,-2),2.4,1.7,Cedar*.87f);
                Rod(Cord,P-FVector(0,4,1),P+FVector(0,2,0),3.4,3.2,Twine,9);
            }
            const int Sides=LakeCraft::Quality()>1?5:3;
            for(int J=0;J<16;++J)
            {
                for(int I=J%2;I<=36;I+=2)
                {
                    const FVector A=Knot(I,J);
                    for(int Step:{-1,1})
                    {
                        if(I+Step<0||I+Step>36)continue;
                        const bool Mended=FMath::Square(I-11)+FMath::Square(J-10)<10;
                        Rod(Cord,A,Knot(I+Step,J+1),Mended?.36:.225,.225,
                            Twine*(Mended?1.17f:R.FRandRange(.66f,.92f)),Sides);
                    }
                }
            }
            for(int Row:{0,16})
            {
                for(int I=0;I<36;I+=2)
                {
                    const FVector A=Knot(I,Row),B=Knot(I+2,Row);
                    Rod(Cord,A,B,.83,.86,Twine*.80f);
                    if(I%6!=2)continue;
                    // Bark floats along the top, fired clay weights below.
                    const FVector C=(A+B)*.5,D=(B-A).GetSafeNormal();
                    if(Row==0)
                    {
                        Rod(Timber,C-4.*D,C+4.*D,2.75,2.35,Cedar*1.3f,9);
                        Rod(Timber,C-4.*D,C-5.*D,2.75,.65,Cedar*1.18f,9);
                        Rod(Timber,C+4.*D,C+5.*D,2.35,.65,Cedar*1.12f,9);
                        Rod(Cord,C-.6*D,C+.6*D,2.85,2.8,Twine*1.18f,9);
                    }
                    else
                    {
                        const FVector Mid=C-FVector(0.,0.,4.);
                        Rod(Cord,C,Mid,.45,.41,Twine);
                        const FVector3f Clay(.43f,.267f,.178f);
                        Rod(Masonry,Mid+FVector(0.,0.,1.8),Mid,.37,1.83,Clay);
                        Rod(Masonry,Mid,Mid-FVector(0.,0.,3.8),1.83,.42,Clay*.95f);
                    }
                }
                Rod(Cord,Knot(Row?36:0,0),Knot(Row?36:0,16),.51,.48,Twine*.84f);
            }
        }

        // Uneven loops resting on a projecting peg. In the sleeping room
        // the smaller hank shares the shelf wall, above the reed mat.
        void Coil(FVector Centre,double Scale)
        {
            const FVector Peg=Centre+FVector(0,0,26.*Scale);
            Rod(Timber,Peg-FVector(0,24,3),Peg+FVector(0,8,2),2.7,2.28,Cedar);
            Rod(Timber,Peg+FVector(0,8,2),Peg+FVector(0,8.4,2.07),2.28,.06,Cedar*.82f);
            FVector A=Peg;
            for(int I=0;I<=24*7;++I)
            {
                const double T=I*PI/12.,L=I/24.;
                const FVector P=Centre+Scale*FVector((12.+L*.75)*FMath::Sin(T)+L*.62,
                    L*1.91-7.+1.4*FMath::Sin(T*2.),(29.+L)*FMath::Cos(T)-L);
                if(I)Rod(Cord,A,P,1.08,1.10,Twine*float(.84+L*.038));
                A=P;
            }
            Rod(Cord,A,Centre+FVector(13.,7.,-35.)*Scale,1.05,1.,Twine);
        }

        // Mortar seeped into the joints, with grit lost where rain splashes.
        // The existing wall recesses start at 24.5 cm and the rubble crests
        // reach 33 cm. Keep the fill down between them. Let the stones cut
        // the actual silhouette, including islands through the repaired area.
        void Repair(double X,double Z,double Width,double Height,double Y=0.)
        {
            const int NX=FMath::CeilToInt(Width*.29);
            const int NZ=FMath::CeilToInt(Height*.31);
            const double Seed=R.FRandRange(12.f,527.f);
            auto Noise=[&](double U,double V)
            {
                return FMath::PerlinNoise2D(FVector2D(U+Seed,V-Seed*2.7));
            };
            auto Sample=[&](int I,int J)
            {
                const double U=double(I)/NX,V=double(J)/NZ;
                const double A=X+U*Width+1.16*Noise(I*4.2,J*6.1);
                const double B=Z+V*Height+1.05*Noise(I*5.1,J*3.7);
                const double Skew=U+.19*Noise(.2,B*.041);
                const double R2=Skew*Skew+V*V;
                const double Coarse=Noise(A*.037,B*.047);
                const double Fine=Noise(A*.156,B*.189);
                const double Lobes=.56+.41*Coarse+.19*Fine-R2;
                const double Mask=FMath::Clamp(.71+Lobes*1.19,0.,1.);
                // Sink the edge behind even the deepest mortar. A broken
                // central split exposes the original stone instead of a
                // painted line suspended in front of it.
                const double Split=FMath::Max(0.,1.-FMath::Abs(Skew)*Width*.18);
                const double Depth=22.1+Mask*(6.4+Coarse*1.5+Fine*1.36-Split*2.7);
                return FVector(A,Y+Depth,B);
            };
            TArray<FVector> Row;
            Row.SetNumUninitialized(NX*2+1);
            for(int J=-NZ;J<=NZ;++J)
            {
                FVector Left=Sample(-NX,J),Prev=Left;
                for(int I=-NX;I<=NX;++I)
                {
                    const int K=I+NX;
                    const FVector P=I==-NX?Left:Sample(I,J);
                    const FVector Q=J==-NZ?P:Row[K];
                    if(I>-NX&&J>-NZ&&FMath::Max(FMath::Max(P.Y,Q.Y),FMath::Max(Left.Y,Prev.Y))>Y+23.4)
                    {
                        const float Dirt=Noise(P.X*.072,P.Z*.048);
                        const float Fade=float(FMath::Clamp((P.Y-Y-23.)*.026,0.,.18));
                        const FVector3f Tint=FVector3f(.418f,.377f,.324f)*(.82f+Fade+.077f*Dirt);
                        Plaster.Quad(Q,Prev,Left,P,Tint,float(-P.X*.01),float(Q.Z*.01));
                    }
                    Prev=Q;Left=P;Row[K]=P;
                }
            }
        }

        void Stone(FVector P,double X,double Y,double H,double Turn,FVector3f Dye)
        {
            const FVector U(FMath::Cos(Turn),FMath::Sin(Turn),0.);
            const FVector V(-U.Y,U.X,0.);
            FVector A=P+U*X,B=P+U*X*.64+FVector(0,0,H);
            for(int I=1;I<=8;++I)
            {
                const double T=PI*I*.25;
                const FVector Offset=(U*X*FMath::Cos(T)+V*Y*FMath::Sin(T))*
                    (I==8?1.:R.FRandRange(.85f,1.10f));
                const FVector C=P+Offset,D=P+Offset*.64+FVector(0,0,H);
                Masonry.Quad(A,C,D,B,Dye*.82f);
                Masonry.Quad(B,D,P+Offset*.06+FVector(0,0,H+.15),
                    P+(B-P-FVector(0,0,H))*.09+FVector(0,0,H+.15),Dye);
                A=C;B=D;
            }
            Masonry.Quad(P+FVector(-X*.1,-Y*.1,H+.1),P+FVector(X*.1,-Y*.1,H+.1),
                P+FVector(X*.1,Y*.1,H+.1),P+FVector(-X*.1,Y*.1,H+.1),Dye);
        }

        void Sill(UWorld* World,AActor* Owner,const FTransform& Frame)
        {
            // Pressed stones in the passage. Scattered aggregate is tested
            // against the live sloping landscape on either side of the entry.
            const FVector3f Basalt(.352f,.329f,.296f);
            for(int J=0;J<3;++J)
                for(int I=-1;I<=1;++I)
                    Stone(FVector(I*29.+R.FRandRange(-5.f,5.f),-15.-J*25.+R.FRandRange(-4.f,4.f),-.8),
                        R.FRandRange(14.f,21.f),R.FRandRange(13.f,18.f),R.FRandRange(5.1f,6.7f),R.FRandRange(-.29f,.29f),
                        Basalt*R.FRandRange(.85f,1.08f));
            const FCollisionQueryParams Skip(NAME_None,false,Owner);
            for(int I=0;I<63;++I)
            {
                const double X=R.FRandRange(-383.f,365.f);
                const double Y=43.+R.FRand()*R.FRand()*(FMath::Abs(X)<65.?95.:38.);
                const FVector A=Frame.TransformPosition(FVector(X,Y,0.));
                FHitResult Hit;
                if(!World->LineTraceSingleByChannel(Hit,A+FVector(0,0,74),A-FVector(0,0,64),ECC_Pawn,Skip)
                    ||Hit.ImpactNormal.Z<.82||FMath::Abs(Hit.ImpactPoint.Z-A.Z)>54.)continue;
                const FVector Point=Frame.InverseTransformPosition(Hit.ImpactPoint);
                for(int J=0;J<4;++J)
                {
                    const double Size=R.FRandRange(1.4f,6.6f)*(FMath::Abs(X)<65.?.52:1.);
                    const FVector D(R.FRandRange(-7.f,7.f),R.FRandRange(-5.f,5.f),0.);
                    const double DZ=-FVector::DotProduct(Frame.TransformVector(D),Hit.ImpactNormal)/Hit.ImpactNormal.Z;
                    Stone(Point+D+FVector(0,0,DZ-Size*.4),Size,Size*.71,Size*.82,
                          R.FRand()*PI,Basalt*R.FRandRange(.71f,1.33f));
                }
            }
        }

        void Finish(AActor* Owner,const FTransform& Frame)
        {
            Timber.Finish(Owner,Frame,LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/LakeRegion/Capernaum/M_TownWood.M_TownWood")),4700.f);
            Cord.Finish(Owner,Frame,LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/LakeRegion/Capernaum/M_TownReed.M_TownReed")),3900.f);
            Masonry.Finish(Owner,Frame,LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/LakeRegion/Capernaum/M_TownStone.M_TownStone")),4000.f);
            Plaster.Finish(Owner,Frame,LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/LakeRegion/Capernaum/M_TownMud.M_TownMud")),5200.f);
        }
    };

    #include "LakeThresholds.inl"

    // On the trap-yard approach the red and cream weft disappeared at the
    // Nanite cluster transition. Keep the original blue rug's dimensions and
    // dye sequence (dress_kit.py), with real cut lines for every colour change.
    // Only this one hanging needs a fixed mesh. No global LOD or streaming edits.
    static void TrapYardWeave(AActor* Owner,UInstancedStaticMeshComponent* Part)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("LakeOriginalWeave")))return;
        for(int32 Index=0;Index<Part->GetInstanceCount();++Index)
        {
            FTransform At;
            if(!Part->GetInstanceTransform(Index,At,true))continue;
            const FVector2D M=ALakeMission::Metres(At.GetLocation());
            if(FVector2D::Distance(M,FVector2D(-12.39,31.17))>.30)continue;
            UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/LakeRegion/Capernaum/M_TownCloth.M_TownCloth"));
            if(!Mat)return;
            At.SetScale3D(FVector::OneVector);
            Surface Weave;
            constexpr int32 Warp=40;
            const FVector3f Indigo(.211f,.274f,.391f),Madder(.443f,.217f,.192f);
            const FVector3f Wool(.613f,.572f,.499f),Ochre(.493f,.392f,.243f);
            // Centimetres along the turned cloth. Centre the return over the
            // 66 cm parapet and keep the folds tight where stone supports them.
            struct FRow { double Y,Z; FVector3f Dye; };
            const FRow Rows[]={
                {-67.,-40.,Indigo},{-67.,-22.,Wool},{-67.,-15.,Indigo},{-66.,-12.,Madder},
                {-66.,-10.,Indigo},{-65.,-1.,Indigo},{-62.,5.,Indigo},{-55.,8.5,Indigo},
                {-32.,9.,Indigo},{-10.,8.,Wool},{-3.,7.,Indigo},{2.,5.,Indigo},
                {5.6,0.,Indigo},{6.3,-10.,Wool},{6.4,-12.,Indigo},{6.5,-14.,Madder},
                {6.5,-28.,Indigo},{6.5,-30.,Wool},{6.5,-32.,Indigo},{6.5,-43.,Indigo},
                {6.5,-55.,Wool},{6.5,-62.,Indigo},{6.5,-71.,Indigo},{6.5,-82.,Ochre},
                {6.5,-96.,Indigo},{6.5,-98.,Wool},{6.5,-100.,Indigo},{6.5,-110.,Indigo}};
            const auto Point=[&](int32 I,int32 J)
            {
                const FRow& Row=Rows[J];
                const double U=double(I)/Warp,H=FMath::Clamp(-Row.Z/110.,0.,1.);
                const double Fold=.5+.5*FMath::Cos(44.*U+1.9*H+FMath::Sin(13.*U));
                const double Drop=Row.Y>0.?H:0.;
                return FVector((U-.5)*(95.-2.2*Drop)+1.3*Drop*FMath::Sin(6.*U),
                    Row.Y+Drop*(.5+4.6*Fold),Row.Z+.40*FMath::Sin(10.*U)+
                    Drop*(1.41*FMath::Sin(14.*U)+.54*FMath::Cos(37.*U)-1.2*U));
            };
            FRandomStream Yarn(4421);
            for(int32 I=0;I<Warp;++I)
            {
                const float Fade=Yarn.FRandRange(.955f,1.055f);
                double Run=0.;
                for(int32 J=0;J+1<int32(UE_ARRAY_COUNT(Rows));++J)
                {
                    const FVector A=Point(I,J),B=Point(I+1,J),C=Point(I+1,J+1),D=Point(I,J+1);
                    const float Tint=Fade*Yarn.FRandRange(.971f,1.027f)*((I==0||I==Warp-1)?.82f:1.f);
                    Weave.Quad(A,B,C,D,Rows[J].Dye*Tint,I*.02375f,float(Run*.01));
                    Run+=(D-A).Size();
                }
                const int32 Last=UE_ARRAY_COUNT(Rows)-1;
                const FVector Knot=(Point(I,Last)+Point(I+1,Last))*.5;
                const FVector End=Knot+FVector(Yarn.FRandRange(-.9f,.9f),.6,-Yarn.FRandRange(3.7f,7.7f));
                const FVector Across(.38,0.,0.);
                Weave.Quad(Knot-Across,Knot+Across,End+Across*.42,End-Across*.42,Wool*Fade);
            }
            // Keep all other instanced hangings and indices untouched.
            FTransform Stowed=At;
            Stowed.SetScale3D(FVector(.001));
            if(!Part->UpdateInstanceTransform(Index,Stowed,true,true,true))return;
            const int32 Tris=Weave.Mesh.TriangleCount();
            Weave.Finish(Owner,At,Mat,9000.f);
            UE_LOG(LogTemp,Display,TEXT("Lake Home Art: trap yard weave at %.2f %.2f, %d triangles"),M.X,M.Y,Tris);
            return;
        }
    }

    static void Build(UWorld* World,AActor* Owner)
    {
        if(!Owner||!World)return;
        for(TActorIterator<ALakeTown> It(World);It;++It)
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(*It);
            for(auto* Part:Parts)
            {
                if(!Part->GetStaticMesh())continue;
                const FString MeshName=Part->GetStaticMesh()->GetName();
                if(MeshName==TEXT("SM_WallBench"))TrapYard::SeatFooting(World,Owner,Part);
                if(MeshName==TEXT("SM_RugBlue"))TrapYardWeave(Owner,Part);
                if(!MeshName.StartsWith(TEXT("SM_Gate")))continue;
                for(int32 I=0;I<Part->GetInstanceCount();++I)
                {
                    FTransform Frame;
                    if(!Part->GetInstanceTransform(I,Frame,true))continue;
                    const FVector2D M=ALakeMission::Metres(Frame.GetLocation());
                    if(FVector2D::Distance(M,FVector2D(-18.48,29.19))<.24)
                    {
                        if(!FParse::Param(FCommandLine::Get(),TEXT("LakeSkipTrapYard")))
                            DressTrapYard(World,Owner,Frame);
                        continue;
                    }
                    const bool Family=FVector2D::Distance(M,FVector2D(-21.1,17.39))<.35;
                    const bool Lane=FVector2D::Distance(M,FVector2D(-41.47,18.77))<.35;
                    const bool InTown=(!Family&&!Lane&&M.X>=-165.&&M.X<=110.&&M.Y>=-110.&&M.Y<=95.);
                    if(!Family&&!Lane&&!InTown)continue;
                    Frame.SetScale3D(FVector::OneVector);
                    Yard Y;
                    if(InTown)
                    {
                        // Phase 2: ground Capernaum courtyard gates with worn basalt sills & lime repairs
                        Y.R.Initialize(FMath::RoundToInt(M.X*31. + M.Y*97.) ^ 0x4A2F);
                        if(Y.R.FRand()<.65f)Y.Repair(Y.R.FRandRange(-280.f,-95.f),118.,Y.R.FRandRange(36.f,68.f),Y.R.FRandRange(55.f,82.f));
                        if(Y.R.FRand()<.55f)Y.Repair(Y.R.FRandRange(105.f,275.f),110.,Y.R.FRandRange(34.f,62.f),Y.R.FRandRange(52.f,76.f));
                        if(Y.R.FRand()<.30f)Y.Coil(FVector(Y.R.FRandRange(92.f,145.f),45.,120.),Y.R.FRandRange(.82f,1.12f));
                        Y.Sill(World,Owner,Frame);
                        Y.Finish(Owner,Frame);
                        continue;
                    }
                    if(Family)
                    {
                        Y.Net();
                        Y.Coil(FVector(104.,45.,115.),1.);
                        Y.Coil(FVector(635.,-426.,130.),.78);
                        Y.Repair(268.,136.,73.,80.);
                        Y.Repair(-106.,123.,34.,59.);
                        Y.Repair(353.,103.,47.,56.,-470.);
                    }
                    else
                    {
                        Y.R.Initialize(31771);
                        Y.Repair(-247.,123.,62.,78.);
                        Y.Repair(149.,103.,52.,68.);
                        Y.Coil(FVector(-121.,46.,133.),1.16);
                    }
                    Y.Sill(World,Owner,Frame);
                    if(Family&&!FParse::Param(FCommandLine::Get(),TEXT("LakeSkipTrapYard")))
                        TrapYard::Stores(Y);
                    Y.Finish(Owner,Frame);
                    UE_LOG(LogTemp,Display,TEXT("Lake Home Art: dressed %s gate at %.2f %.2f"),
                        Family?TEXT("family"):TEXT("lane"),M.X,M.Y);
                }
            }
        }
    }
}
