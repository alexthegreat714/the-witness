// Capernaum display carpentry. The existing invisible counter blockers and
// trading sample sockets remain in place. All geometry below is visual only.
namespace LakeMarketArt
{
    using namespace UE::Geometry;
    struct Surface
    {
        FDynamicMesh3 Mesh;
        Surface(){Mesh.EnableAttributes();Mesh.Attributes()->EnablePrimaryColors();}
        void Quad(FVector A,FVector B,FVector C,FVector D,FVector3f Dye,float S=0,float T=0,
                  const FVector3f* Colors=nullptr,const FVector3f* Normals=nullptr)
        {
            const FVector Normal=FVector::CrossProduct(B-A,D-A).GetSafeNormal();
            const FVector Span[]={A,B,C,D};
            const float U=float((B-A).Size()*.01),V=float((D-A).Size()*.01);
            const int32 First=Mesh.VertexCount();
            for(int32 I=0;I<4;++I)
            {
                Mesh.AppendVertex(Span[I]);
                Mesh.Attributes()->PrimaryUV()->AppendElement(FVector2f(S+(I==1||I==2?U:0),T+(I>1?V:0)));
                Mesh.Attributes()->PrimaryNormals()->AppendElement(Normals?Normals[I]:FVector3f(Normal));
                const FVector3f Hue=Colors?Colors[I]:Dye;
                Mesh.Attributes()->PrimaryColors()->AppendElement(FVector4f(Hue.X,Hue.Y,Hue.Z,1));
            }
            for(int32 J=1;J<3;++J)
            {
                FIndex3i Face(First,First+J+1,First+J);
                const int32 ID=Mesh.AppendTriangle(Face);
                if(ID<0)continue;
                Mesh.Attributes()->PrimaryUV()->SetTriangle(ID,Face);
                Mesh.Attributes()->PrimaryNormals()->SetTriangle(ID,Face);
                Mesh.Attributes()->PrimaryColors()->SetTriangle(ID,Face);
            }
        }
        void Finish(AActor* Owner,const FTransform& Frame,UMaterialInterface* Mat,float Range,bool Timber=true)
        {
            if(!Mat||!Mesh.TriangleCount())return;
            auto* C=NewObject<UDynamicMeshComponent>(Owner);
            C->SetMobility(EComponentMobility::Movable);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
            C->SetupAttachment(Owner->GetRootComponent());C->SetWorldTransform(Frame);
            C->SetMesh(MoveTemp(Mesh));
            C->SetTangentsType(EDynamicMeshComponentTangentsMode::AutoCalculated);
            C->SetMaterial(0,Mat);C->SetCastShadow(true);C->SetCullDistance(Range);
            if(Timber)C->ComponentTags.Add(TEXT("LakeTimber"));
            else C->SetMeshDrawPath(EDynamicMeshDrawPath::StaticDraw); // Timber changes colour in rain.
            Owner->AddInstanceComponent(C);C->RegisterComponent();
        }
    };
    constexpr double Top=79.6;
    const FVector3f Oak(.39f,.275f,.18f);
    #include "LakeMarketWear.inl"
    void Counter(Surface& Wood,FRandomStream& R,float Rain,bool Working)
    {
        // Divide the timber at real joints. Lighter worn shoulders, slight
        // variation in board length and pinched shadows along the grain.
        const float Cut[]={-54,-35,-19,-3,17,38,54};
        for(int J=0;J<6;++J)
        {
            double L=-129+R.FRandRange(-1.f,.7f),H=129+R.FRandRange(-.8f,1.f);
            double A=Cut[J],B=Cut[J+1],Z=Top+R.FRandRange(-.09f,.09f);
            FVector3f Tint=Oak*(R.FRandRange(.81f,1.15f)*(1-.13f*Rain));
            float S=R.FRand(),T=R.FRand();
            if(Working)WorkSurface(Wood,L,H,A+.38,B-.38,Z,Tint,S,T,J);
            else Wood.Quad({L,A+.38,Z},{H,A+.38,Z},{H,B-.38,Z},{L,B-.38,Z},Tint,S,T);
            for(int Sign:{-1,1})
            {
                const double Edge=Sign<0?A:B,X=Sign<0?L:H,Y=Sign<0?H:L;
                Wood.Quad({X,Edge,Z-.48},{Y,Edge,Z-.48},{Y,Edge-Sign*.38,Z},{X,Edge-Sign*.38,Z},Tint*1.13f,S,T);
                Wood.Quad({X,Edge,75.7},{Y,Edge,75.7},{Y,Edge,Z-.48},{X,Edge,Z-.48},Tint*.76f,S,T);
                const double V=Sign<0?B:A,W=Sign<0?A:B;
                Wood.Quad({X,V,75.7},{X,W,75.7},{X,W,Z-.47},{X,V,Z-.47},Tint*.79f,T,S);
                // A few checks in the cut ends, tapering to a hairline.
                for(int D=0;D<3;++D)
                {
                    const double U=R.FRandRange(float(A+2),float(B-2)),End=X-Sign*R.FRandRange(6.f,38.f);
                    Wood.Quad({X,U,Z+.027},{End,U+.27,Z+.027},{End,U+.31,Z+.027},{X,U-Sign*.31,Z+.027},Tint*.56f);
                }
            }
        }
        // Irregular woven shade attached to the posts under the front rail.
        for(int I=-4;I<=4;++I)
        {
            double X=I*27.;
            Wood.Quad({X-1.4,-43,8},{X+1.4,-43,8},{X+1.4,-43,75},{X-1.4,-43,75},Oak*.82f);
        }
        for(int I=0;I<20;++I)
        {
            double Z=14+I*3.05;
            auto Point=[&](int K)
            {
                const double X=K*9.;
                return FVector(X,-43.+(I%2==0?1.5:-1.5)*FMath::Cos(K*PI/3.),Z+1.1*FMath::Sin(K*.53+I*.11));
            };
            const FVector3f Tone=FVector3f(.47f,.36f,.225f)*R.FRandRange(.79f,1.08f);
            for(int K=-12;K<12;++K)
            {
                FVector A=Point(K),B=Point(K+1),Up(0,0,2.4);
                Wood.Quad(A,B,B+Up,A+Up,Tone,float(K)*.09f,I*.063f);
            }
        }
    }
    // A rounded clay amphora needs a socket. Seat its tapered foot in an
    // open timber ring instead of balancing its point on the counter.
    void Stand(Surface& Wood,double X,double Y,double Size)
    {
        auto P=[&](int I,double R,double Height)
        {
            const double A=2.*PI*I/12.;
            return FVector(X+R*Size*FMath::Cos(A),Y+R*Size*FMath::Sin(A),Top+Height*Size);
        };
        for(int J=0;J<12;++J)
        {
            Wood.Quad(P(J,10,0),P(J+1,10,0),P(J+1,10,9),P(J,10,9),Oak*.75f);
            Wood.Quad(P(J,10,9),P(J+1,10,9),P(J+1,6,9),P(J,6,9),Oak);
        }
    }
    struct FWare
    {
        UInstancedStaticMeshComponent* Part;
        int32 Index;
        FTransform Transform;
    };
    static TArray<FVector> FishBoards;
    void Build(UWorld* World,AActor* Owner)
    {
        FishBoards.Reset();
        if(!World||!Owner)return;
        auto* WoodMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/LakeRegion/Capernaum/M_TownWood.M_TownWood"));
        if(!WoodMat)return;
        auto* Empty=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/LakeRegion/Capernaum/SM_BasketEmpty.SM_BasketEmpty"));
        auto* ScaleMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/LakeRegion/Capernaum/M_TownClay.M_TownClay"));
        TArray<FTransform> Stalls,Walls,Barrels,Posts;TArray<FWare> Wares;
        for(TActorIterator<ALakeTown> It(World);It;++It)
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(*It);
            for(auto* Part:Parts)
            {
                if(!Part->GetStaticMesh())continue;
                const FString Kind=Part->GetStaticMesh()->GetName();
                const bool Wall=Kind.StartsWith(TEXT("SM_WallCourt"));
                const bool Stall=Kind==TEXT("SM_Stall");
                const bool Pot=Kind==TEXT("SM_Pithos"),Post=Kind==TEXT("SM_Mooring");
                if(!Wall&&!Stall&&!Pot&&!Post&&!Kind.StartsWith(TEXT("SM_Basket"))&&Kind!=TEXT("SM_Bowls")&&
                    Kind!=TEXT("SM_Amphora")&&Kind!=TEXT("SM_Cookpot")&&Kind!=TEXT("SM_Jar"))continue;
                for(int I=0;I<Part->GetInstanceCount();++I)
                {
                    FTransform At;
                    if(!Part->GetInstanceTransform(I,At,true))continue;
                    const FVector2D Local=ALakeMission::Metres(At.GetLocation());
                    if(Post)
                    {
                        if(Local.X> -103&&Local.X< -64&&Local.Y> -12&&Local.Y<17)Posts.Add(At);
                        continue;
                    }
                    if(Local.X< -131||Local.X> -42||Local.Y<8||Local.Y>72)continue;
                    if(Stall)Stalls.Add(At);
                    else if(Wall)Walls.Add(At);
                    else if(Pot){if(Local.Y<28)Barrels.Add(At);}
                    else Wares.Add(FWare{Part,I,At});
                }
            }
        }
        // Keep dry pigment for the live rain/drying pass.
        const float Wet=0.f;
        int32 Moved=0,Replaced=0;
        TMap<FString,TArray<FTransform>> Detail;
        for(const auto& Site:Stalls)
        {
            FRandomStream R(FMath::RoundToInt(Site.GetLocation().X));
            Surface Wood;
            Surface Catch;
            FRandomStream Work(FMath::RoundToInt(Site.GetLocation().Y)+3977);
            TArray<FWare> Goods;
            for(auto& Item:Wares)
            {
                const FVector P=Site.InverseTransformPosition(Item.Transform.GetLocation());
                if(FMath::Abs(P.X)<118&&FMath::Abs(P.Y)<9&&P.Z>72&&P.Z<109)Goods.Add(Item);
            }
            Goods.Sort([&](const FWare& A,const FWare& B){return Site.InverseTransformPosition(A.Transform.GetLocation()).X<Site.InverseTransformPosition(B.Transform.GetLocation()).X;});
            Counter(Wood,R,Wet,Goods.Num()&&Goods[0].Part->GetStaticMesh()->GetName()==TEXT("SM_BasketFish"));
            bool HasFish=false,HasOil=false;
            for(int I=0;I<Goods.Num();++I)
            {
                FWare& Item=Goods[I];
                UStaticMesh* Mesh=Item.Part->GetStaticMesh();
                const FString Name=Mesh->GetName();
                const bool Oil=Name==TEXT("SM_Amphora"),Fish=Name==TEXT("SM_BasketFish");
                HasFish|=Fish;HasOil|=Oil;
                const bool Centre=I==1&&Goods.Num()==3;
                const double X=(I-(Goods.Num()-1)*.5)*64.+R.FRandRange(-5.f,5.f);
                const double Y=(I%2==0?-12.:16.)+R.FRandRange(-4.f,4.f);
                const double Size=Oil?(Centre?.51:I==0?.66:.82):Centre?.62:I%2==0?R.FRandRange(.81f,.96f):.71;
                const double Tall=Size*(Fish?(Centre?.77:I%2==0?1.06:.91):1.);
                const FTransform T(FRotator(0.,R.FRandRange(0.f,360.f),0.),FVector(X,Y,Top-Mesh->GetBoundingBox().Min.Z*Tall-.09),FVector(Size,Size,Tall));
                // Preserve stable ISM indices. Flatten only the baked catch
                // to a hidden point within the replacement woven basket.
                const bool Refresh=Fish&&Empty&&ScaleMat;
                FTransform Old=T;
                if(Refresh)Old.SetScale3D(FVector(.001));
                if(Item.Part->UpdateInstanceTransform(Item.Index,Old*Site,true,true,true))
                {
                    if(Refresh)
                    {
                        Detail.FindOrAdd(TEXT("BasketEmpty")).Add(T*Site);
                        Creel(Catch,Wood,T,Work,I%3);
                        if(!HasFish||I==0||Centre)FishBoards.Add((T*Site).GetLocation());
                        ++Replaced;
                    }
                    if(Oil){Stand(Wood,X,Y,Size);Seal(Wood,T,I,false);}
                    ++Moved;
                }
            }
            auto Display=[&](const TCHAR* Key,double X,double Y,double Turn,double Scale)
            {
                Detail.FindOrAdd(Key).Add(FTransform(FRotator(0.,Turn,0.),FVector(X,Y,Top),FVector(Scale))*Site);
            };
            if(Goods.Num()==3)
            {
                if(HasFish)
                {
                    if(ScaleMat)
                    {
                        CatchFish(Catch,FTransform(FRotator(0,169,0),FVector(-10,-13,Top+2.26)),34.,0,1.03f);
                        CatchFish(Catch,FTransform(FRotator(0,-7,0),FVector(-4,-24,Top+1.39)),21.,1,.92f);
                    }
                    else
                    {
                        Display(TEXT("FishBig"),-10,-13,169,.87);
                        Display(TEXT("FishSmall"),-4,-24,-7,1.15);
                    }
                    Display(TEXT("BowlFull"),92,22,13,.81);
                }
                else if(HasOil)
                {
                    Display(TEXT("Bowl"),-19,-19,-16,.91);
                    Display(TEXT("SealedJar"),91,21,55,.78);
                }
                else Display(TEXT("Bowl"),4,-20,12,.71);
                Display(TEXT("Purse"),-94,26,114,.81);
                Display(TEXT("Lamp"),107,-29,-13,.95);
            }
            Catch.Finish(Owner,Site,ScaleMat,6500.f,false);
            Wood.Finish(Owner,Site,WoodMat,8500.f);
        }
        // Low skirts of exposed mortar and rain-spalled debris, screened by
        // the existing wall face. Under grade at the base, fading into gaps
        // between stones at the top. Keep doorway widths intact.
        const FVector Basis(ALakeMission::Town(-90,39),0.);
        Surface Bindings;
        for(int I=0;I<Barrels.Num();++I)
        {
            FTransform Relative=Barrels[I];
            Relative.AddToTranslation(-Basis);
            Seal(Bindings,Relative,I,true);
        }
        Bindings.Finish(Owner,FTransform(Basis),WoodMat,7500.f);
        Surface Ropes;
        for(int I=0;I<Posts.Num();++I)
        {
            FTransform Relative=Posts[I];
            Relative.AddToTranslation(-Basis);
            Hitch(Ropes,Relative,I);
        }
        Ropes.Finish(Owner,FTransform(Basis),WoodMat,5300.f);
        UE_LOG(LogTemp,Display,TEXT("LAKE wear rebuiltCreels=%d jars=%d posts=%d"),Replaced,Barrels.Num(),Posts.Num());
        Surface Plinth;
        FRandomStream Erode(16007);
        const int Steps=LakeCraft::Quality()>1?12:7;
        const FCollisionQueryParams Filter(NAME_None,false,Owner);
        int32 Skirts=0;
        for(const auto& Wall:Walls)
        {
            for(int Side:{-1,1})
            {
                const FVector Foot=Wall.TransformPosition(FVector(0.,Side*49.,0.));
                FHitResult Hit;
                if(!World->LineTraceSingleByChannel(Hit,Foot+FVector(0,0,42),Foot-FVector(0,0,45),ECC_Pawn,Filter)||
                    Hit.ImpactNormal.Z<.82||FMath::Abs(Hit.ImpactPoint.Z-Foot.Z)>36.)continue;
                const double Height=Hit.ImpactPoint.Z-Foot.Z;
                auto Local=[&](double X,double Y,double Z)
                {return Wall.TransformPosition(FVector(-Side*X,Side*Y,Height+Z))-Basis;};
                double X=-49.;
                FVector A=Local(X,39,-7),B=Local(X,32,9),C=Local(X,26,17);
                for(int I=1;I<=Steps;++I)
                {
                    const double Prev=X; X=-49.+98.*I/Steps;
                    const double H=Erode.FRandRange(5.f,18.f);
                    FVector AA=Local(X,Erode.FRandRange(38.f,46.f),-7);
                    FVector BB=Local(X,Erode.FRandRange(31.7f,35.2f),H*.54);
                    FVector CC=Local(X,27.,H);
                    const FVector3f Tone=FVector3f(.29f,.22f,.15f)*(Erode.FRandRange(.78f,1.16f)*(1-.29f*Wet));
                    Plinth.Quad(A,AA,BB,B,Tone,float(Prev*.01),0);
                    Plinth.Quad(B,BB,CC,C,Tone*1.1f,float(Prev*.01),.15f);
                    A=AA;B=BB;C=CC;
                }
                ++Skirts;
                if(Erode.FRand()<.18f)
                {
                    const float Scale=Erode.FRandRange(.23f,.47f);
                    Detail.FindOrAdd(TEXT("Stones1")).Emplace(FRotator(0.,Erode.FRandRange(0.f,360.f),0.),
                        Hit.ImpactPoint-FVector(0.,0.,.45),FVector(Scale));
                }
            }
        }
        Plinth.Finish(Owner,FTransform(Basis),LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/LakeRegion/Capernaum/M_TownMud.M_TownMud")),8200.f);
        int32 Placed=0;
        for(const auto& Entry:Detail)
        {
            const FString Path=FString::Printf(TEXT("/Game/LakeRegion/Capernaum/SM_%s.SM_%s"),*Entry.Key,*Entry.Key);
            auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path);
            if(!Asset)continue;
            auto* Part=NewObject<UInstancedStaticMeshComponent>(Owner);
            Part->SetMobility(EComponentMobility::Movable);Part->SetStaticMesh(Asset);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);Part->SetCastShadow(true);Part->SetCullDistances(4500,6500);
            Part->SetupAttachment(Owner->GetRootComponent());Owner->AddInstanceComponent(Part);
            // Different props use different modelling origins, including the fish.
            auto SetDown=Entry.Value;
            const double Bottom=Asset->GetBoundingBox().Min.Z;
            for(auto& Piece:SetDown)
                Piece.AddToTranslation(Piece.TransformVector(FVector(0,0,-Bottom-.07)));
            Part->RegisterComponent();Part->AddInstances(SetDown,false,true,false);
            Placed+=Entry.Value.Num();
        }
        UE_LOG(LogTemp,Display,TEXT("LAKE craft stalls=%d seated=%d added=%d wallFeet=%d"),
            Stalls.Num(),Moved,Placed,Skirts);
    }
}
