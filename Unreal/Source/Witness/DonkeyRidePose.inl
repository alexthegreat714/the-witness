// Riding tack shares the barrel's bind space. Arbel's bundled panniers and
// blanket are a single load, so hide that entire joint when fitting this pad.
TWeakObjectPtr<UProceduralMeshComponent> DonkeyBlanket,DonkeyLines;
FVector DonkeySaddleTop=FVector::ZeroVector;
FQuat SaddleFrame=FQuat::Identity;
FVector DonkeyGrips[2]={FVector::ZeroVector,FVector::ZeroVector};
FVector DonkeySeat()const{return DonkeySaddleTop;}
FVector DonkeyRein(int Side)const{return DonkeyGrips[Side>0?1:0];}

void FitDonkeyPad()
{
    if(DonkeyBlanket.IsValid() || DonkeyParts[0].IsEmpty())return;
    auto* Owner=DonkeyParts[0][0].Get();
    if(!Owner)return;
    auto* Wool=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FirstCatch/Finish/People/Surfaces/M_Cloth.M_Cloth"));
    auto* Hide=Owner->GetStaticMeshComponent()->GetMaterial(0);
    if(!Wool)Wool=Hide;
    auto* Pad=Needle(Owner,Owner->GetRootComponent());
    auto* Lines=Needle(Owner,Owner->GetRootComponent());
    DonkeyBlanket=Pad; DonkeyLines=Lines;
    Lines->SetMaterial(0,Hide);
    Lines->SetVisibility(false);
    const FLinearColor Ocher(.56f,.31f,.115f),Flax(.68f,.52f,.34f),Madder(.245f,.056f,.029f);
    const FLinearColor Chestnut(.156f,.065f,.029f),EdgeDye(.062f,.023f,.011f);
    FWeave Rug,Leather;
    // Fit the actual barrel, which tapers behind the girth. Bring the wool
    // under the ribs at the edge so the lower leg can hang against the flank.
    auto Drape=[](double U,double V)
    {
        const double X=-36.+65.*U,A=(V-.5)*4.21;
        const double Fold=.44*FMath::Sin(42.*U+3.*A)+.28*FMath::Cos(19.*A+11.*U);
        const double Taper=FMath::SmoothStep(7.,36.,-X);
        return FVector(X,(25.05+Fold-3.8*Taper)*FMath::Sin(A),
            88.+(28.+Fold-2.4*Taper)*FMath::Cos(A)+.024*X);
    };
    Rug.Sheet(64,80,Drape,[&](double U,double V){
        const int Band=FMath::RoundToInt(FMath::Min(FMath::Min(U,1.-U)*64.,FMath::Min(V,1.-V)*80.));
        return Band==1||Band==5?Ocher:Band==3?Flax:Madder;
    },2.1,3.6,false);
    for(double Edge:{0.,1.})
    {
        Rug.Cord([&](double T){return Drape(Edge,T);},.87,Flax,48);
        Rug.Cord([&](double T){return Drape(T,Edge);},.86,Ocher,32);
        for(int I=1;I<24;++I)
        {
            const FVector Start=Drape(I/24.,Edge);
            Rug.Cord([&](double T){return Start+T*FVector(.61*FMath::Sin(I+3.*T),0.,-3.-.72*FMath::Sin(I*13.));},
                .39,I%3?Ocher:Flax,4,5);
        }
    }
    // Belly band passes under the soft seat. Raised ends support the rider
    // without protruding through either thigh or the donkey's neck.
    for(double X:{-19.,16.})
    {
        auto Strap=[&](double U,double V){
            const double A=(V-.5)*FWeave::Tau;
            const double C=FMath::Cos(A),Under=FMath::SmoothStep(.28,.87,-C);
            // Draw the band into the wool, then fit it to the belly contour.
            const double W=FMath::Lerp(X<0?24.9:26.1,X<0?21.45:23.55,Under);
            const double Depth=FMath::Lerp(28.85,X<0?25.35:25.95,Under);
            return FVector(X+4.6*(U-.5),W*FMath::Sin(A),87.6+Depth*C);};
        Leather.Sheet(4,64,Strap,[&](double,double){return Chestnut;},.16,3.,false);
        for(double Edge:{0.,1.})Leather.Cord([&](double T){return Strap(Edge,T);},.38,EdgeDye,48);
    }
    Leather.Oval({-4.,0.,114.3},{26.,18.2,4.7},Chestnut,42);
    for(double End:{-1.,1.})
    {
        const auto Roll=[&](double T){
            const double Y=(T-.5)*32.;
            return FVector(-4.+End*(22.-.020*Y*Y),Y,118.4-.047*Y*Y);};
        Leather.Cord(Roll,3.5,Chestnut,32,12);
        Rug.Cord([&](double T){return Roll(T)+FVector(End*3.3,0.,1.);},.30,Ocher,32);
    }
    Rug.Put(Pad,0,Wool);
    Leather.Put(Pad,1,Hide);
}

void FitDonkeyReins(const FVector& Origin,const FQuat& Forward,const FVector& BodyOrigin,
                    const FQuat& Barrel,const FVector& Skull,const FQuat& Face,double Angle)
{
    // Invert just the barrel pose. Both the animated bit rings and the hands
    // are then expressed in the same frame as the procedural rein section.
    auto WorldPoint=[&](FVector P){return Origin+Forward.RotateVector(BodyOrigin+Barrel.RotateVector(P));};
    DonkeySaddleTop=WorldPoint({-4.,0.,119.});
    SaddleFrame=Forward*Barrel;
    auto* Lines=DonkeyLines.Get();
    if(Lines)Lines->SetVisibility(Riding);
    FWeave Cords;
    Cords.Posed=Lines && Lines->GetNumSections()>0;
    for(int I=0;I<2;++I)
    {
        const double Side=I?1.:-1.;
        // Leading hand takes up the inside rein, resting hands stay staggered.
        const double Bend=FMath::Clamp(DonkeyTurn*DonkeyPace,-1.,1.)*DonkeyWeight;
        const FVector PalmPoint(29.2+Side*1.55-2.6*Side*Bend+.64*DonkeyWeight*FMath::Sin(2.*Angle),
            Side*9.4+2.7*Bend,144.+.65*Side-.82*DonkeyWeight*FMath::Cos(2.*Angle-.56));
        DonkeyGrips[I]=WorldPoint(PalmPoint);
        if(!Lines || !Riding)continue;
        const FVector Ring=Barrel.UnrotateVector(Skull+Face.RotateVector({26.,Side*9.6,-25.})-BodyOrigin);
        const double Slack=8.2-3.1*DonkeyWeight+.68*DonkeyWeight*FMath::Sin(Angle*2.-.8);
        const FVector GripPoint=PalmPoint+FVector(-1.7,-Side*1.9,-.9);
        Cords.Cord([&](double T){
            const double Arc=4.*T*(1.-T);
            return FMath::Lerp(GripPoint,Ring,T)+FVector(0.,Side*(13.+1.8*T)*Arc,-Slack*Arc);
        },.74,FLinearColor(.105f,.047f,.016f),28);
        Cords.Cord([&](double T){
            return GripPoint+FVector(-2.7+8.*T,Side*1.4,2.6-4.6*T);
        },.85,FLinearColor(.18f,.079f,.036f),6);
    }
    if(!Lines || !Riding)return;
    if(!Lines->GetNumSections())Cords.Put(Lines,0,Lines->GetMaterial(0));
    else Lines->UpdateMeshSection_LinearColor(0,Cords.P,Cords.N,Cords.UV,Cords.Dye,Cords.Tangents,false);
}
