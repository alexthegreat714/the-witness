// Included in LakeRoad. Positions are cm. Cosmetic only: do not change the
// terrain sampled by the controller, mounts, quest blockers or path planning.
struct FBanks
{
    struct FBatch
    {
        FDynamicMesh3 Mesh;
        FVector Origin;
        explicit FBatch(FVector P):Origin(P)
        {
            Mesh.EnableAttributes();
            Mesh.Attributes()->EnablePrimaryColors();
        }
        int Vertex(FVector P,FVector N,FVector3f Tone,float Porosity)
        {
            const FVector Local=P-Origin;
            const int Id=Mesh.AppendVertex(Local);
            auto* A=Mesh.Attributes();
            A->PrimaryNormals()->AppendElement(FVector3f(N));
            A->PrimaryUV()->AppendElement(FVector2f(float(Local.X*.01),float(Local.Y*.01)));
            A->PrimaryColors()->AppendElement(FVector4f(Tone.X,Tone.Y,Tone.Z,Porosity));
            return Id;
        }
        void Face(int A,int B,int C)
        {
            const FIndex3i Tri(A,B,C);
            const int Id=Mesh.AppendTriangle(Tri);
            if(Id<0)return;
            auto* Attr=Mesh.Attributes();
            Attr->PrimaryNormals()->SetTriangle(Id,Tri);
            Attr->PrimaryColors()->SetTriangle(Id,Tri);
            Attr->PrimaryUV()->SetTriangle(Id,Tri);
        }
    };
    Ground& Soil;
    const bool Fine;
    FRandomStream Rand{60191};
    TMap<int,TUniquePtr<FBatch>> Batches;
    int Drifts=0,Chips=0,Gates=0,Stalls=0;
    FBanks(Ground& SurfaceGrid,bool Detailed):Soil(SurfaceGrid),Fine(Detailed){}
    FBatch& Batch(FVector2D P)
    {
        // One colour/texture batch per strip of town, rather than a component
        // per stone, gate, or stall. Only the nearby strips need to draw.
        const int Id=FMath::FloorToInt(ALakeMission::Metres(FVector(P,0.)).X/24.);
        auto& B=Batches.FindOrAdd(Id);
        if(!B)B=MakeUnique<FBatch>(FVector(P,0.));
        return *B;
    }

    // Each chip breaks ground at its actual XY. Bury the entire perimeter,
    // including at slope changes. In the rut, seat the cap on the drawn mesh.
    void Chip(FBatch& B,FVector2D P,float Radius,int Line=-1)
    {
        const float Z=Soil.Height(P);
        if(Z<45.f)return;
        const float Size=Radius*Rand.FRandRange(.56f,.92f);
        const float Angle=Rand.FRandRange(0,2*UE_PI);
        const FVector2D Axis(FMath::Cos(Angle),FMath::Sin(Angle)),Across(-Axis.Y,Axis.X);
        const float Mineral=Rand.FRand();
        const FVector3f Dye=(Mineral<.60f?FVector3f(.316f,.29f,.261f):
            Mineral<.85f?FVector3f(.495f,.425f,.347f):FVector3f(.595f,.54f,.452f))
            *Rand.FRandRange(.77f,1.15f);
        const FVector2D Crown=P+Axis*(Radius*Rand.FRandRange(-.24f,.24f));
        const double Under=Soil.Height(Crown);
        const double Bed=Line>=0?Imprint.Height(Crown,Line,Under):Under;
        const float Rise=Radius*Rand.FRandRange(.29f,.64f);
        const int Cap=B.Vertex(FVector(Crown,Bed+Rise),FVector::UpVector,Dye,.24f);
        const int N=Radius>3.f?7:5;
        for(int I=0;I<N;++I)
        {
            const float A=2*UE_PI*(I+Rand.FRandRange(-.13f,.13f))/N;
            const FVector2D D=(Axis*(FMath::Cos(A)*Radius)+Across*(FMath::Sin(A)*Size))*Rand.FRandRange(.79f,1.18f);
            const FVector2D Rim=P+D;
            const FVector Normal=FVector(D,Radius*.47f).GetSafeNormal();
            B.Vertex(FVector(Rim,Soil.Height(Rim)-Radius*.14f),Normal,Dye*Rand.FRandRange(.61f,.93f),.58f);
        }
        for(int I=0;I<N;++I)B.Face(Cap,Cap+1+(I+1)%N,Cap+1+I);
        ++Chips;
    }
    void Drift(FVector2D P,float U,float Scale,int Line)
    {
        const float Verge=Ease(90,230,FMath::Abs(U));
        // A loaded cart or sandal sweeps fines aside. Leave only the
        // occasional half-buried flake in its path.
        if(Rand.FRand()>.29f+.71f*Verge)return;
        auto& B=Batch(P);
        const int N=Rand.RandRange(3,Fine?11:7);
        const FVector2D Along(Imprint.Lines[Line].Left.Y,-Imprint.Lines[Line].Left.X);
        for(int I=0;I<N;++I)
        {
            const FVector2D At=P+Along*(Scale*Rand.FRandRange(-41,41))+Imprint.Lines[Line].Left*(Scale*Rand.FRandRange(-24,24));
            const float R=I==0?Scale*(3.4f+4.5f*Verge):Rand.FRandRange(.56f,2.12f);
            Chip(B,At,R,Line);
        }
        ++Drifts;
    }

    // A narrow skin of run-off sediment. Split the gate run around the actual
    // steps. Front is the outward limit of masonry or the projecting bench.
    // The outer rim vanishes below the terrain, leaving no perimeter seam.
    void Bed(const FTransform& Site,float From,float To,float Depth,bool Seat,bool Shop,bool Fish)
    {
        auto& B=Batch(FVector2D(Site.GetLocation()));
        const int Along=FMath::CeilToInt((To-From)/(Fine?8.f:11.f));
        const int Rows=Seat?(Fine?26:18):(Fine?10:7);
        const int Cols=Rows+1;
        const int Start=B.Mesh.VertexCount();
        const float Phase=FMath::Fmod(float(Site.GetLocation().X),1371.f);
        const auto At=[&](float X,float Y)
        {
            return FVector2D(Site.TransformPosition(FVector(X,Y,0.)));
        };
        for(int I=0;I<=Along;++I)
        {
            const float X=FMath::Lerp(From,To,float(I)/Along);
            const float Fade=Ease(0.f,31.f,FMath::Min(X-From,To-X));
            const float Front=Shop?38.f:Seat?28.f+36.f*(1.f-Ease(86,120,FMath::Abs(X-308))):27.f;
            const float Width=Depth*(.84f+.36f*Field((X+Phase)/104,0,15)+.17f*Field(X/34,Phase,32));
            const float Channel=Field((X+Phase)/155,0,16);
            for(int J=0;J<=Rows;++J)
            {
                const float T=float(J)/Rows;
                const float Y=Front+Width*T;
                const FVector2D P=At(X,Y);
                const float Z=Soil.Height(P);
                const float Grain=LakeWear::Sample(LakeWear::Bank,float(P.X*.084),float(P.Y*.056));
                const float Patch=Field((X+Phase)*.029f,Y*.03f,31);
                const float Runoff=Bell(Channel+.17f*Patch+.12f*T,.085f);
                const float Pressure=Shop?Bell(X,70)*Bell(Y-91,48):0.f;
                const float Drip=Shop?Bell(Y-126+Patch*13,19):Runoff;
                const float Slip=Fish?Bell(X-42,55)*Bell(Y-67,38):0.f;
                const float Blend=Fade*(1-Ease(.52f,1.f,T));
                float Fill;
                if(Shop)
                {
                    Fill=.64f*Drip+.72f*Slip+.29f*Pressure+.56f*Patch+.23f*Grain;
                }
                else
                {
                    // Rounded deposition in concavities, chiefly where the
                    // metre-grid bank used to break into facets below the seat.
                    const float Gap=Seat?.25f*(Soil.Height(P+FVector2D(23,0))+Soil.Height(P-FVector2D(23,0))+
                        Soil.Height(P+FVector2D(0,23))+Soil.Height(P-FVector2D(0,23)))-Z:0.f;
                    Fill=(1-T)*(2.65f+3.f*Patch+1.6f*Grain-2.2f*Runoff)+FMath::Clamp(Gap,0.f,3.2f);
                    Fill=FMath::Min(Fill,Seat?5.4f:3.6f);
                }
                const float Lift=FMath::Lerp(-1.85f,Fill,Blend);
                const float Tint=FMath::Clamp(1.f+.14f*Grain+.11f*Patch-.11f*Drip-.18f*Slip-.14f*(1-T)*(Shop?.35f:1.f),.64f,1.16f);
                const float Pores=FMath::Clamp((Shop?.065f:.27f)+.74f*Drip+.20f*Slip+.15f*Grain,0.f,1.f);
                const FVector3f Dry=Shop?FVector3f(.426f,.366f,.305f):FVector3f(.449f,.378f,.292f);
                B.Vertex(FVector(P,Z+Lift),FVector::UpVector,Dry*Tint,Pores);
            }
        }
        for(int I=0;I<=Along;++I)for(int J=0;J<=Rows;++J)
        {
            const int V=Start+I*Cols+J;
            const auto DX=B.Mesh.GetVertex(I<Along?V+Cols:V)-B.Mesh.GetVertex(I?V-Cols:V);
            const auto DY=B.Mesh.GetVertex(J<Rows?V+1:V)-B.Mesh.GetVertex(J?V-1:V);
            B.Mesh.Attributes()->PrimaryNormals()->SetElement(V,FVector3f(FVector::CrossProduct(DX,DY).GetSafeNormal()));
            if(!I||!J)continue;
            B.Face(V-Cols-1,V-Cols,V);
            B.Face(V-Cols-1,V,V-1);
        }
        for(float X=From+17;X<To-14;X+=Rand.FRandRange(17,55))
        {
            if(Shop&&FMath::Abs(X)<92)continue;
            const float Front=Shop?58.f:Seat&&FMath::Abs(X-308)<116?77.f:39.f;
            const float Y=Front+Rand.FRandRange(4.f,Depth*.53f);
            const int N=Rand.RandRange(3,Fine?10:6);
            for(int I=0;I<N;++I)
            {
                const float R=I==0&&!Shop?Rand.FRandRange(4.f,Seat?12.f:7.f):Rand.FRandRange(.77f,3.03f);
                Chip(B,At(X+Rand.FRandRange(-13,13),Y+Rand.FRandRange(-8,15)),R);
            }
        }
    }
    void Fronts(UWorld* World)
    {
        for(TActorIterator<ALakeTown> It(World);It;++It)
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(*It);
            for(auto* Part:Parts)
            {
                if(!Part->GetStaticMesh())continue;
                const FString Name=Part->GetStaticMesh()->GetName();
                const bool Shop=Name==TEXT("SM_Stall");
                if(!Shop&&Name!=TEXT("SM_Gate")&&Name!=TEXT("SM_GateM")&&Name!=TEXT("SM_GateL"))continue;
                for(int I=0;I<Part->GetInstanceCount();++I)
                {
                    FTransform Site;
                    if(!Part->GetInstanceTransform(I,Site,true))continue;
                    const FVector2D M=ALakeMission::Metres(Site.GetLocation());
                    if(M.X< -132||M.X>28||M.Y<3||M.Y>55)continue;
                    Site.SetScale3D(FVector::OneVector);
                    if(Shop)
                    {
                        // The fish tables have a mineral tide mark where rinse
                        // water falls. The awning shelters the inner handoff.
                        const bool Fish=FVector2D::Distance(M,FVector2D(-78.21,27.70))<.35||
                            FVector2D::Distance(M,FVector2D(-106.21,22.55))<.35;
                        Bed(Site,-159,159,155,false,true,Fish);
                        ++Stalls;
                    }
                    else
                    {
                        const bool Seat=FVector2D::Distance(M,FVector2D(-18.48,29.19))<.31;
                        Bed(Site,-363,-116,75,false,false,false);
                        Bed(Site,116,Seat?636:363,Seat?194:75,Seat,false,false);
                        ++Gates;
                    }
                }
            }
        }
    }
    void Finish(AActor* Owner)
    {
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/LakeRegion/Capernaum/M_TownEarth.M_TownEarth"));
        if(!Mat)return;
        int Tris=0;
        for(auto& Entry:Batches)
        {
            auto& B=*Entry.Value;
            Tris+=B.Mesh.TriangleCount();
            auto* Part=NewObject<UDynamicMeshComponent>(Owner);
            Part->SetupAttachment(Owner->GetRootComponent());
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);
            Part->SetWorldLocation(B.Origin);
            Part->SetMesh(MoveTemp(B.Mesh));Part->SetTangentsType(EDynamicMeshComponentTangentsMode::AutoCalculated);
            Part->SetMaterial(0,Mat);Part->SetCastShadow(false);Part->bAffectDistanceFieldLighting=false;
            Part->SetVisibleInRayTracing(false);
            Part->ComponentTags.Add(TEXT("LakeSoil"));
            Part->SetCullDistance(3800);
            Owner->AddInstanceComponent(Part);Part->RegisterComponent();
        }
        UE_LOG(LogTemp,Display,TEXT("LAKE banks gates=%d stalls=%d chips=%d batches=%d triangles=%d"),
            Gates,Stalls,Chips,Batches.Num(),Tris);
    }
};
