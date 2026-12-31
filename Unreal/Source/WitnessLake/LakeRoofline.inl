// Coping stones and summer working shade for the roofs on the quay walk.
// Coordinates are cm in each SM_House_ frame. Use the existing parapets
// as bearing points, never the street, the stairs, or a ladder landing.
namespace LakeRoofline
{
    using Surface=LakeMarketArt::Surface;
    using Yard=LakeHomeArt::Yard;
    const FVector3f WoodTone(.39f,.263f,.162f);
    const FVector3f RopeTone(.61f,.468f,.291f);
    const FVector Up(0.,0.,1.);
    struct Roof
    {
        Surface Rock,Wood,Cloth;
        FRandomStream R;
        int32 Count=0;
        explicit Roof(int32 Seed):R(Seed){}

        // Local axis follows each unbroken stretch of an outside wall.
        // The lower rim is embedded below the uneven 5 cm rolled mud cap.
        void Course(double X,double Y,double XX,double YY,double H,bool UnderHood=false)
        {
            const FVector Origin(X,Y,H),Along(XX-X,YY-Y,0.);
            const FVector U=Along.GetSafeNormal(),V(-U.Y,U.X,0.);
            const double Length=Along.Size(),Phase=R.FRand()*6.;
            double L=0.;
            while(L<Length-.1)
            {
                double End=L+R.FRandRange(41.f,87.f);
                if(Length-End<35.)End=Length;
                const double Crest=11.+7.*FMath::Sin(L*.012+Phase)+R.FRandRange(3.f,13.f);
                const double Half=R.FRandRange(27.f,36.f);
                const double Offset=R.FRandRange(-3.f,3.f);
                const double Slope=R.FRandRange(-2.f,2.f);
                const float Value=R.FRandRange(.82f,1.13f);
                const FVector3f Pigment=(R.FRand()<.24f?FVector3f(.415f,.38f,.32f):
                    FVector3f(.346f,.337f,.312f))*Value;
                const float SX=R.FRand(),SY=R.FRand();
                FVector Base[4],Shoulder[4],Top[4];
                for(int I=0;I<4;++I)
                {
                    const int A=(I==0||I==3)?-1:1,B=I<2?-1:1;
                    const double Cross=Offset+B*(Half+R.FRandRange(-1.8f,1.8f));
                    const double Long=(A<0?L:End)-A*R.FRandRange(.1f,1.4f);
                    double Ht=Crest+Slope*B+R.FRandRange(-1.9f,1.9f);
                    // Recess the coping beneath the woven canopy. Include
                    // whole end stones so no corner punctures a loose fold.
                    if(UnderHood&&X+End>=-6.&&X+L<=243.)Ht=FMath::Min(Ht,7.);
                    const FVector Face=Origin+U*Long+V*Cross;
                    Base[I]=Face-Up*8.;
                    Shoulder[I]=Face+Up*(Ht-R.FRandRange(2.f,5.5f));
                    Top[I]=Face+Up*Ht-U*(A*R.FRandRange(2.f,6.7f))-V*(B*R.FRandRange(1.4f,6.f));
                }
                for(int I=0;I<4;++I)
                {
                    const int J=(I+1)%4;
                    Rock.Quad(Base[I],Base[J],Shoulder[J],Shoulder[I],Pigment*.94f,SX,SY);
                    Rock.Quad(Shoulder[I],Shoulder[J],Top[J],Top[I],Pigment*1.09f,SX,SY+.18f);
                }
                Rock.Quad(Top[0],Top[1],Top[2],Top[3],Pigment,SX,SY);
                ++Count;
                L=End;
            }
        }

        void Log(FVector A,FVector B,double Radius)
        {
            const FVector Dir=(B-A).GetSafeNormal();
            Yard::Rod(Wood,A,B,Radius,Radius*.86,WoodTone*R.FRandRange(.83f,1.15f),8);
            Yard::Rod(Wood,B,B+Dir*.6,Radius*.86,.04,WoodTone*1.22f,8);
            Yard::Rod(Wood,A,A-Dir*.6,Radius,.04,WoodTone*1.03f,8);
        }

        void Wrap(FVector P,FVector Dir,double Radius)
        {
            for(int I=-1;I<=1;++I)
            {
                const FVector Mid=P+Dir*(I*1.32);
                Yard::Rod(Wood,Mid-Dir*.65,Mid+Dir*.65,Radius,Radius*.997,RopeTone,8);
            }
        }

        // Four cedar uprights, paired rails and a weighted woven sheet.
        // Height here means the top of the parapet, not the roof deck.
        void Shade(double X,double Y,double EndX,double EndY,double H,
                   double Rise,double Fall,FVector3f Dye,bool Striped)
        {
            const double Span=EndX-X,Run=EndY-Y;
            const FVector Front(0.,1.,0.),Right(1.,0.,0.);
            auto Beam=[&](double U,double V)
            {
                return FVector(X+U*Span,Y+V*Run,H+Rise-V*Fall+U*7.);
            };
            for(int Side:{0,1})
            {
                const FVector Back=Beam(Side,0.),Out=Beam(Side,1.);
                const FVector Axis=(Out-Back).GetSafeNormal();
                for(int K:{0,1})
                {
                    const FVector End=K?Out:Back;
                    const FVector Seat=FVector(End.X,End.Y,H-12.);
                    Log(Seat,End+Up*9.,4.25);
                    Log(End-Up*43.,End+Right*(Side?-49.:49.),2.9);
                    Wrap(End-Up*7.,Up,4.39);
                }
                Log(Back-Axis*13.,Out+Axis*16.,4.);
                Wrap(Out+Axis*8.,Axis,4.44);
            }
            for(int Edge:{0,1})
                Log(Beam(0.,Edge)-Right*17.,Beam(1.,Edge)+Right*16.,4.);
            const int NX=22,NY=15;
            auto Sheet=[&](int I,int J)
            {
                const double U=double(I)/NX,V=double(J)/NY;
                const double Curve=16.*U*V*(1.-U)*(1.-V);
                const double Fold=FMath::Sin(33.*U+V*2.)*1.7+FMath::Cos(52.*U+V*1.2)*.8;
                return Beam(U,V)+Up*(4.5+Fold-32.*Curve)+
                    Right*((U-.5)*11.*FMath::Cos(V*2.*PI))+Front*((V-.5)*10.);
            };
            for(int I=0;I<NX;++I)
            {
                const float ShadeValue=R.FRandRange(.94f,1.04f);
                const bool Border=I==1||I==NX-2||(Striped&&(I==4||I==NX-5));
                const FVector3f Tone=(Border?FVector3f(.694f,.567f,.412f):Dye)*ShadeValue;
                for(int J=0;J<NY;++J)
                {
                    Cloth.Quad(Sheet(I,J),Sheet(I+1,J),Sheet(I+1,J+1),Sheet(I,J+1),
                        Tone,float(I*Span/NX*.01),float(J*Run/NY*.01));
                }
                const FVector A=Sheet(I,NY),B=Sheet(I+1,NY);
                const double Hem=12.+6.*FMath::Sin(I*.52)+R.FRandRange(-2.f,2.f);
                const FVector D=Front*5.-Up*Hem;
                Cloth.Quad(B,A,A+D,B+D,Tone*.91f);
                if(Striped)
                {
                    for(int F=0;F<3;++F)
                    {
                        const FVector P=A+(B-A)*(.16+.33*F)+D;
                        Cloth.Quad(P,P+Right*1.4,P+Right-Up*4.,P-Up*R.FRandRange(3.f,7.f),Tone*.84f);
                    }
                }
            }
        }

        // Small street-facing shelter at Zebedee's gate. No posts in the
        // path, only raking braces anchored in the stone on either jamb.
        void GateHood()
        {
            // The sheet hangs from two cross rails, supported at the jambs.
            // Let it belly freely between rails, with no rods crossing it.
            auto Top=[](double U,double V)
            {return FVector(3.+234.*U,804.+V*(141.-8.*U),290.-48.*V-6.*U-5.*U*V);};
            for(int Side:{0,1})
            {
                const FVector Root=Top(Side,0.),Edge=Top(Side,1.);
                const FVector Rail=(Top(1.,1.)-Top(0.,1.)).GetSafeNormal();
                Log(Root-Up*49.,Root+Up*3.,4.8);
                Log(Root,Edge,4.5);
                Log(Top(Side,.84),Root+FVector(0,7.,-93.),4.);
                Wrap(Root-Up*8.,Up,5.2);
                const FVector Knot=Edge+Rail*(Side?6.:-6.);
                Wrap(Knot,Rail,5.35);
                const FVector Cleat=Root+FVector(0.,60.,-73.);
                Log(Cleat-FVector(0.,34.,0.),Cleat,2.3);
                Yard::Rod(Wood,Knot,Cleat,.78,.84,RopeTone);
                Yard::Rod(Wood,Cleat,Cleat+FVector(-4.,1.,Side?-28.:-16.),.72,.59,RopeTone);
                Wrap(Cleat-FVector(0.,4.,0.),FVector(0.,1.,0.),2.9);
            }
            Log(Top(0.,1.)-FVector(18.,0.,0.),Top(1.,1.)+FVector(13.,0.,0.),4.9);
            Log(Top(0.,0.)-FVector(10.,0.,0.),Top(1.,0.)+FVector(11.,0.,0.),4.6);
            const int NX=52,NY=18;
            auto Linen=[&](int I,int J)
            {
                const double U=double(I)/NX,V=double(J)/NY;
                const double Tension=FMath::Sin(PI*U)*FMath::Sin(PI*V);
                const double Ripple=1.3*FMath::Sin(28.*U+3.*V)+.73*FMath::Cos(49.*U-5.*V);
                return Top(U,V)+FVector(1.6*FMath::Sin(V*PI*2.),0.,
                    5.8-Tension*(15.+3.*FMath::Sin(5.*U)-Ripple*1.25));
            };
            auto Fold=[&](int I,int J)
            {
                const double U=double(I)/NX,F=J*.2;
                const double Wrinkle=2.4*FMath::Sin(26.*U+F)+1.6*FMath::Sin(47.*U-F);
                const double Hang=14.+7.*FMath::Sin(9.*U)+4.2*FMath::Cos(22.*U)+2.*FMath::Cos(65.*U);
                return Linen(I,NY)+FVector(F*1.4*FMath::Sin(17.*U),
                    7.2*FMath::Sin(F*PI*.69)+F*(3.+Wrinkle),
                    -6.*(1.-FMath::Cos(F*PI*.5))-F*F*Hang);
            };
            const FVector3f Flax(.413f,.355f,.265f),Trim(.294f,.246f,.176f);
            for(int I=0;I<NX;++I)
            {
                const FVector3f Tint=(I==2||I==NX-3?Trim:Flax)*
                    float(.93+.056*FMath::Cos(I*.37)+R.FRandRange(-.024f,.034f));
                for(int J=0;J<NY;++J)
                    Cloth.Quad(Linen(I,J),Linen(I+1,J),Linen(I+1,J+1),Linen(I,J+1),
                               Tint,I*.045f,J*.083f);
                for(int J=0;J<5;++J)
                    Cloth.Quad(Fold(I,J),Fold(I+1,J),Fold(I+1,J+1),Fold(I,J+1),
                        Tint*(1.f-.035f*J),I*.045f,1.5f+J*.043f);
                const FVector A=Fold(I,5),B=Fold(I+1,5);
                for(int K=0;K<2;++K)
                {
                    if(R.FRand()<.19f)continue;
                    const FVector P=A+(B-A)*(.18+.54*K);
                    const FVector Q=P+FVector(R.FRandRange(-.8f,.8f),.65,-R.FRandRange(1.8f,6.3f));
                    Cloth.Quad(P,P+FVector(.62,0.,0.),Q+FVector(.34,0.,0.),Q,Tint*.86f);
                }
            }
        }
        void Finish(AActor* Owner,const FTransform& Frame)
        {
            Rock.Finish(Owner,Frame,LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/LakeRegion/Capernaum/M_TownStone.M_TownStone")),12600.f);
            Wood.Finish(Owner,Frame,LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/LakeRegion/Capernaum/M_TownWood.M_TownWood")),12600.f);
            Cloth.Finish(Owner,Frame,LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/LakeRegion/Capernaum/M_TownCloth.M_TownCloth")),12600.f);
        }
    };

    static void Build(UWorld* World,AActor* Owner)
    {
        if(!World||!Owner)return;
        int32 Buildings=0,Blocks=0;
        for(TActorIterator<ALakeTown> It(World);It;++It)
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(*It);
            for(auto* Part:Parts)
            {
                if(!Part->GetStaticMesh())continue;
                const FString Name=Part->GetStaticMesh()->GetName();
                if(!Name.StartsWith(TEXT("SM_House_")))continue;
                for(int32 I=0;I<Part->GetInstanceCount();++I)
                {
                    FTransform Frame;
                    if(!Part->GetInstanceTransform(I,Frame,true))continue;
                    const FVector2D Location=ALakeMission::Metres(Frame.GetLocation());
                    if(Location.X< -220.||Location.X> 160.||Location.Y< -160.||Location.Y> 120.)continue;
                    auto At=[&](double X,double Y)
                    {return FVector2D::Distance(Location,FVector2D(X,Y))<.31;};
                    Roof R(FMath::RoundToInt(Frame.GetLocation().X*1.8));
                    if(Name==TEXT("SM_House_family")&&At(-21.,7.19))
                    {
                        R.Course(-870,1020,-140,1020,390);
                        R.Course(-140,1020,-140,571,390);
                        R.Course(-108,1020,127,1020,240);
                        R.Course(160,1020,870,1020,390);
                        R.Course(160,995,160,555,390);
                        R.Course(870,995,870,-640,390);
                        R.Shade(-666,550,-267,1020,390,204,48,{.462f,.49f,.466f},true);
                    }
                    else if(Name==TEXT("SM_House_DM")&&At(-42.5,10.55))
                    {
                        R.Course(-720,820,720,820,240,true);
                        R.Course(-720,795,-720,-337,240);
                        R.Course(720,795,720,-337,240);
                        R.Course(-563,-370,720,-370,390);
                        R.GateHood();
                        R.Shade(135,-820,466,-370,390,200,37,{.674f,.585f,.456f},false);
                    }
                    else if(Name==TEXT("SM_House_D")&&At(-80.26,55.15))
                    {
                        R.Course(-720,820,720,820,240);
                        R.Course(720,795,720,-337,240);
                        R.Course(-720,795,-720,-337,240);
                        R.Course(-720,-370,555,-370,390);
                    }
                    else if(Name==TEXT("SM_House_A")&&At(-61.14,54.93))
                    {
                        R.Course(-970,-1070,-970,1070,390);
                        R.Course(-945,1070,-530,1070,390);
                        R.Course(-530,1047,-530,-610,390);
                        R.Course(-505,1070,970,1070,240);
                        R.Course(970,1040,970,-585,240);
                        R.Shade(-970,-24,-530,380,390,192,30,{.615f,.489f,.313f},false);
                    }
                    else if(Name==TEXT("SM_House_AM")&&At(-41.02,46.29))
                    {
                        R.Course(-970,1070,505,1070,240);
                        R.Course(-970,1040,-970,-585,240);
                        R.Course(530,1070,970,1070,390);
                        R.Course(970,1045,970,-1070,390);
                    }
                    else if(Name==TEXT("SM_House_C")&&At(-121.88,56.))
                    {
                        R.Course(-970,1220,-540,1220,390);
                        R.Course(-516,1220,970,1220,240);
                        R.Course(970,1196,970,443,240);
                        R.Course(970,410,970,-60,390);
                        R.Course(970,-84,970,-737,240);
                        R.Shade(508,-60,884,410,390,202,39,{.543f,.382f,.288f},true);
                    }
                    else if(Name==TEXT("SM_House_storeM")&&At(-95.,62.))
                    {
                        R.Course(-570,720,570,720,240);
                        R.Course(-570,695,-570,-237,240);
                        R.Course(570,695,570,-237,240);
                        R.Course(-570,-260,570,-260,390);
                    }
                    else if(Name==TEXT("SM_House_DM")&&At(-20.99,37.09))
                    {
                        R.Course(-720,820,720,820,240);
                        R.Course(-720,795,-720,-337,240);
                        R.Course(-558,-370,720,-370,390);
                    }
                    else
                    {
                        // Phase 2: extend Galilean basalt coping, gate hoods & summer roof shades across Capernaum
                        const FVector3f Tints[4]={
                            {.615f,.489f,.313f},{.543f,.382f,.288f},
                            {.674f,.585f,.456f},{.462f,.490f,.466f}};
                        const FVector3f ShadeTint=Tints[FMath::Abs(FMath::RoundToInt(Location.X*7.+Location.Y*13.))%4];
                    const bool HasShade=(R.R.FRand()<.52f);
                        if(Name==TEXT("SM_House_D"))
                        {
                            R.Course(-720,820,720,820,240);
                            R.Course(720,795,720,-337,240);
                            R.Course(-720,795,-720,-337,240);
                            R.Course(-720,-370,555,-370,390);
                            if(HasShade)R.Shade(-466,-820,-135,-370,390,198,35,ShadeTint,false);
                        }
                        else if(Name==TEXT("SM_House_DM"))
                        {
                            // One choice governs both the stone recess and the hood.
                            // Otherwise high stones can break through the cloth.
                            const bool Hood=R.R.FRand()<.42f;
                            R.Course(-720,820,720,820,240,Hood);
                            R.Course(-720,795,-720,-337,240);
                            R.Course(720,795,720,-337,240);
                            R.Course(-563,-370,720,-370,390);
                            if(Hood)R.GateHood();
                            if(HasShade)R.Shade(135,-820,466,-370,390,200,37,ShadeTint,false);
                        }
                        else if(Name==TEXT("SM_House_A"))
                        {
                            R.Course(-970,-1070,-970,1070,390);
                            R.Course(-945,1070,-530,1070,390);
                            R.Course(-505,1070,970,1070,240);
                            R.Course(970,1040,970,-585,240);
                            if(HasShade)R.Shade(-970,-24,-530,380,390,192,30,ShadeTint,false);
                        }
                        else if(Name==TEXT("SM_House_AM"))
                        {
                            R.Course(-970,1070,505,1070,240);
                            R.Course(-970,1040,-970,-585,240);
                            R.Course(530,1070,970,1070,390);
                            R.Course(970,1045,970,-1070,390);
                            if(HasShade)R.Shade(530,-24,970,380,390,194,32,ShadeTint,false);
                        }
                        else if(Name==TEXT("SM_House_C"))
                        {
                            R.Course(-970,1220,-540,1220,390);
                            R.Course(-516,1220,970,1220,240);
                            R.Course(970,1196,970,443,240);
                            R.Course(970,410,970,-60,390);
                            if(HasShade)R.Shade(508,-60,884,410,390,202,39,ShadeTint,true);
                        }
                        else if(Name==TEXT("SM_House_CM"))
                        {
                            R.Course(540,1220,970,1220,390);
                            R.Course(-970,1220,516,1220,240);
                            R.Course(-970,1196,-970,443,240);
                            R.Course(-970,410,-970,-60,390);
                            if(HasShade)R.Shade(-884,-60,-508,410,390,202,39,ShadeTint,true);
                        }
                        else continue;
                    }
                    ++Buildings;Blocks+=R.Count;
                    R.Finish(Owner,Frame);
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Lake Roofline: %d houses, %d coping stones"),Buildings,Blocks);
    }
}
