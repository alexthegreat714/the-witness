namespace LakeCraft
{
    // Spawn only when the town gets rain. The scripted night at sea owns its own curtain.
    static UDynamicMeshComponent* Drops(ALakeWalker* Walker)
    {
        using namespace UE::Geometry;
        auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Story/M_Rain.M_Rain"));
        if(!Material)return nullptr;
        FDynamicMesh3 Mesh;Mesh.EnableAttributes();
        auto* UV=Mesh.Attributes()->PrimaryUV();
        for(int L=0;L<3;++L)for(int K=0;K<=24;++K)
        {
            const float A=2.f*PI*K/24.f,D=134.f+L*189.f;
            for(int V=0;V<2;++V)
            {
                Mesh.AppendVertex(FVector(D*FMath::Cos(A),D*FMath::Sin(A),V?441.:-310.));
                UV->AppendElement(FVector2f(K/24.f*(3+L*4),V?0:1.6f+L*.9f));
            }
            if(K==0)continue;
            const int B=L*50+K*2;
            for(auto T:{FIndex3i(B-2,B-1,B+1),FIndex3i(B-2,B+1,B)})
            {
                const int I=Mesh.AppendTriangle(T.A,T.B,T.C);
                if(I>=0)UV->SetTriangle(I,T);
            }
        }
        FMeshNormals::InitializeOverlayToPerVertexNormals(Mesh.Attributes()->PrimaryNormals(),false);
        auto* C=NewObject<UDynamicMeshComponent>(Walker);
        C->SetMobility(EComponentMobility::Movable);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);C->bAffectDistanceFieldLighting=false;C->SetCanEverAffectNavigation(false);
        C->SetVisibleInRayTracing(false);
        C->SetMaterial(0,UMaterialInstanceDynamic::Create(Material,C));C->SetMesh(MoveTemp(Mesh));
        Walker->AddInstanceComponent(C);C->RegisterComponent();
        Climate.Curtain=C;
        return C;
    }
    static void Patina(float From,float To)
    {
        const float Edge=FMath::SmoothStep(.09f,.82f,To);
        for(auto& Ref:Climate.Pools)if(auto* P=Ref.Get())
        {
            P->SetVisibility(Edge>.06f);
            const double Size=FMath::Max(Edge,.06f);
            P->SetRelativeScale3D(FVector(Size,Size,1));
        }
        if(auto* Owner=Climate.Decor.Get())
        {
            TInlineComponentArray<UDynamicMeshComponent*> Parts(Owner);
            for(auto* C:Parts)
            {
                const bool Soil=C->ComponentHasTag(TEXT("LakeSoil"));
                if(!Soil&&!C->ComponentHasTag(TEXT("LakeTimber")))continue;
                auto* Colors=C->GetMesh()->Attributes()->PrimaryColors();
                if(!Colors)continue;
                // Relative factors permit the surface to dry back to its source pigment.
                for(int I:Colors->ElementIndicesItr())
                {
                    auto V=Colors->GetElement(I);
                    // Soil alpha encodes porous ruts, feathered edges and exposed stones.
                    const float Absorb=Soil?(.022f+.174f*V.W):.192f;
                    const float Gain=(1.f-Absorb*To)/(1.f-Absorb*From);
                    const float Blue=Soil?.014f*V.W:.045f;
                    V.X*=Gain;V.Y*=Gain;V.Z*=Gain*(1.f+Blue*To)/(1.f+Blue*From);
                    Colors->SetElement(I,V);
                }
                C->FastNotifyColorsUpdated();
            }
        }
    }
    static void ForceRain(float Amount){Climate.Forced=Amount;Climate.Timer=0.f;}
    static void Weather(ALakeWalker* Walker,float Dt)
    {
        UWorld* World=Walker->GetWorld();
        if(!Quality()||Climate.World.Get()!=World)return;
        Climate.Timer-=Dt;
        if(Climate.Timer<=0)
        {
            Climate.Timer=.25f;
            float Target=0;
            float Sun=0;
            for(TActorIterator<ATownsfolk> Town(World);Town;++Town)
            {
                const int Day=Town->Date;
                Sun=FMath::SmoothStep(5.7f,11.f,Town->Hour)*(1.f-FMath::SmoothStep(14.f,18.6f,Town->Hour));
                // The first day opens at 9.8 in the separate market story. The
                // old morning-only gate first overlapped a storm on day eight.
                // Keep this tied to the town clock, never a player's proximity.
                const float StartHour=Day==1?9.9f:Day%10==3?13.15f:7.2f;
                const float T=Town->Hour-StartHour;
                if(Day==1||(Day>0&&Day%5==3))
                    Target=.79f*FMath::SmoothStep(0.f,.34f,T)*(1.f-FMath::SmoothStep(1.12f,1.56f,T));
                break;
            }
            float Scripted=0;
            for(TActorIterator<ALakeMission> It(World);It;++It)Scripted=FMath::Max(Scripted,It->Mood().Rain);
            if(Climate.Forced>=0)Target=FMath::Min(Climate.Forced,1.f);
            if(Scripted>.015f)Target=0; // Night Catch already draws local streaks.
            Climate.Rain=FMath::FInterpConstantTo(Climate.Rain,Target,.25f,.12f);
            const float Load=FMath::Max(Climate.Rain,Scripted);
            Climate.Water=FMath::FInterpConstantTo(Climate.Water,Load,.25f,Load>Climate.Water?.035f:.0024f+.0062f*Sun);
            if(Climate.LastPool<0||FMath::Abs(Climate.LastPool-Climate.Water)>.039f||
               (Climate.Water==0&&Climate.LastPool>0))
            {
                if(Climate.LastPool<0||Climate.LastPool==0||Climate.Water==0)
                    UE_LOG(LogTemp,Display,TEXT("LAKE craft weather rain=%.2f wet=%.2f"),Climate.Rain,Climate.Water);
                if(Climate.LastPool>0||Climate.Water>0)Patina(FMath::Max(0.f,Climate.LastPool),Climate.Water);
                Climate.LastPool=Climate.Water;
            }
            if(Climate.Rain>.005f)
            {
                const FVector From=Walker->GetEye()->GetComponentLocation();
                const bool Under=World->LineTraceTestByChannel(From,From+FVector(0,0,1550),ECC_Visibility,
                    FCollisionQueryParams(NAME_None,false,Walker));
                Climate.Outdoor=FMath::FInterpConstantTo(Climate.Outdoor,Under?0.f:1.f,.25f,2.3f);
                if(!Climate.Curtain.IsValid())Drops(Walker);
            }
            if(auto* C=Climate.Curtain.Get())
            {
                const float Amount=Climate.Rain*Climate.Outdoor;
                C->SetVisibility(Amount>.005f);
                if(auto* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))M->SetScalarParameterValue(TEXT("Amount"),Amount);
            }
        }
        if(auto* C=Climate.Curtain.Get();C&&C->IsVisible())
            C->SetWorldLocationAndRotation(Walker->GetEye()->GetComponentLocation(),FRotator(7*Climate.Rain,0,0));
    }
}
void LakeForceRain(float Amount){LakeCraft::ForceRain(Amount);}
float LakeStreetWetness(const UWorld* World)
{
    return LakeCraft::Quality()&&World&&World==LakeCraft::Climate.World.Get()?LakeCraft::Wetness():0.f;
}
