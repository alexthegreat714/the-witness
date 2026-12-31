// Worn earth follows the same authored road coordinates as landscape painting.
// Cosmetic relief only. Keep the original collision, footstep and route surfaces.
#include "LandscapeProxy.h"
#include "Components/DynamicMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "LakeWearMasks.inl"
namespace LakeRoad
{
    using namespace UE::Geometry;
    // Centimetres. Noise fields are continuous through section boundaries.
    static float Field(float s,float u,int k)
    {
        return FMath::PerlinNoise2D(FVector2D(s+19.71*k,u+6.83*k));
    }
    static float Ease(float a,float b,float t)
    {
        const float f=FMath::Clamp((t-a)/(b-a),0.f,1.f);
        return f*f*(3-2*f);
    }
    static float Bell(float x,float radius)
    {
        const float q=x/radius;
        return FMath::Exp(-q*q);
    }
    struct Surface {float Rise;FVector4f Paint;FVector2f UV;};
    static Surface Wear(float s,float u,float end,float rain)
    {
        const float drift=Field(s/730,0,2)*61+Field(s/209,0,3)*7;
        const float track=u-drift;
        const float axle=72+Field(s/242,track/110,4)*5;
        const float fleck=Field(s/16,u/11,6);
        const float grit=Field(s/58,u/39,7);
        const float bank=Field(s/145,u/97,8);
        const float broad=Field(s/449,u/303,9);
        const float worn=Ease(-.48f,.44f,bank+.5f*broad);
        const float width=194+bank*73+grit*29+broad*81;
        const float edge=Ease(width-70,width+23,FMath::Abs(u));
        const float d=FMath::Abs(track)-axle;
        const float rut=Bell(d,13+grit*4+worn*7)*(.56f+.44f*worn);
        const float lip=Bell(FMath::Abs(d)-24,11)*(.45f+.55f*worn);
        const float foot=Bell(track*1.08f+bank*18,34);
        const float runoff=Bell(Field(s/210,u/455,5)+grit*.055f,.063f)*edge;
        const float wash=Bell(u-160+27*bank,17)*Ease(-.12f,.52f,broad);
        // Use the scanned roughness band at two different scales. Anchor it to
        // the road, not a mesh section, so joins stay continuous in a downpour.
        const float clay=LakeWear::Sample(LakeWear::Bank,.044f*s+.009f*u+grit*2,.049f*u-.011f*s);
        const float deposit=LakeWear::Sample(LakeWear::Bank,.013f*u+.006f*s,.011f*s+3*bank);
        const float gritPatch=clay*.64f+deposit*.36f;
        const float chipped=grit*.7f+fleck*.45f+gritPatch*.29f;
        const float loose=(1-.43f*foot-.45f*rut);
        const float rise=1.94f+lip*.64f-rut*1.52f+(.63f*chipped+.68f*bank)*loose
            +edge*(.46f+chipped)-wash*.66f-runoff*1.2f;
        // Leave the landscape's own gravel visible between the tracks. Only
        // the two compacted bands and their broken shoulders need relief.
        const float band=1.f-Ease(7.f,32.f+8.f*bank+6.f*grit,FMath::Abs(d));
        const float blend=end*(1-edge)*band;
        const float exposed=Ease(.10f,.41f,Field(s/95,u/118,26)+.47f*grit+.43f*fleck);
        const float z=FMath::Lerp(-1.6f,FMath::Clamp(rise*.46f+.36f*chipped,.18f,1.4f),blend)-exposed*.72f;
        const float water=rain*(.12f+.16f*rut+.07f*worn+.05f*wash+.08f*runoff);
        const float value=.99f+.138f*grit+.075f*broad+.145f*fleck-.142f*rut+.069f*lip
            +.035f*foot-.07f*wash-.13f*runoff-.10f*edge-water
            +gritPatch*(.16f+.05f*edge)-.075f*FMath::Max(-deposit,0.f)*(wash+rut);
        const float silt=edge*(.5f+bank*.6f);
        // M_TownEarth converts painted sRGB to linear and applies a tiled
        // ground scan. Warp the UV frame gradually to break recurrent marks.
        return {z,FVector4f{(.386f-.026f*silt)*value,(.342f-.013f*silt-rut*.014f)*value,
            (.287f-.024f*silt-rut*.021f+.012f*bank)*value,
            blend*(1.f-exposed)*FMath::Clamp(.31f+.64f*rut+.31f*wash+.21f*runoff+.18f*grit,0.f,1.f)},
            {(.86f*s-.33f*u+Field(s/369,u/225,10)*32+7*bank)*.01f,
             (.41f*s+1.14f*u+Field(s/310,u/368,11)*39+6*grit)*.01f}};
    }

    // Sample the current cooked map's one-metre terrain lattice, including
    // the baked earthworks. Reuse cell corners for every detailed vertex.
    struct Ground
    {
        ALandscapeProxy* Land;
        TMap<FIntPoint,float> Heights;
        float At(int x,int y)
        {
            const FIntPoint key(x,y);
            if(const float* known=Heights.Find(key))return *known;
            const auto h=Land->GetHeightAtLocation(FVector(100*x,100*y,0));
            const float z=h.Get(-1.e5f);
            Heights.Add(key,z);
            return z;
        }
        float Height(FVector2D p)
        {
            const float x=float(p.X*.01),y=float(p.Y*.01);
            const int i=FMath::FloorToInt(x),j=FMath::FloorToInt(y);
            const float u=x-i,v=y-j;
            const float a=At(i,j),b=At(i+1,j),c=At(i,j+1),d=At(i+1,j+1);
            // Match the baked landscape triangle used by lake_terraces.sample.
            // Choosing the higher diagonal creates sharp wedges beside steps.
            return a+(b-a)*u+(c-a)*v+(d-b-c+a)*FMath::Min(u,v);
        }
    };
    struct Station
    {
        FVector2D Pos,Left;
        float Run;
    };
    // Keep the drawn grid for sandal impressions. Physics uses the smoother
    // landscape. Project each mark onto the same triangles as the renderer.
    struct FPressGrid
    {
        TWeakObjectPtr<UWorld> World;
        TArray<Station> Lines;
        TArray<FVector> V;
        int Cols=0;
        double Height(const FVector2D& P,int Near,double Floor) const
        {
            if(Near<0||V.Num()!=Cols*Lines.Num())return Floor;
            for(int J=FMath::Max(0,Near-3);J<=FMath::Min(Lines.Num()-2,Near+3);++J)
            {
                const auto& L=Lines[J];
                const FVector2D D=P-L.Pos;
                if(FMath::Abs(D.X*L.Left.Y-D.Y*L.Left.X)>45.)continue;
                const double U=D|L.Left;
                const int Row=J*Cols;
                int I=FMath::Clamp(int((U/330.+1.)*(Cols/2)),0,Cols-2);
                while(I>0&&((P-FVector2D(V[Row+I]))|L.Left)<0)--I;
                while(I<Cols-2&&((P-FVector2D(V[Row+I+1]))|L.Left)>0)++I;
                for(int K=FMath::Max(0,I-1);K<=FMath::Min(Cols-2,I+1);++K)
                for(int Half:{1,Cols})
                {
                    const int A=Row+K;
                    const FVector O=V[A],B=V[A+Half]-O,C=V[A+Cols+1]-O;
                    const FVector2D R=P-FVector2D(O);
                    const double Det=B.X*C.Y-B.Y*C.X;
                    if(FMath::Abs(Det)<.001)continue;
                    const double X=(R.X*C.Y-R.Y*C.X)/Det,Y=(B.X*R.Y-B.Y*R.X)/Det;
                    if(X>=-.001&&Y>=-.001&&X+Y<=1.001)return FMath::Max(Floor,O.Z+B.Z*X+C.Z*Y);
                }
            }
            return Floor;
        }
    };
    static FPressGrid Imprint;
    #include "LakeBanks.inl"
    static void Build(UWorld* World,AActor* Owner)
    {
        Imprint=FPressGrid();
        if(!World||!Owner||World->GetNetMode()==NM_DedicatedServer)return;
        ALakeRoad* way=nullptr;
        for(TActorIterator<ALakeRoad> it(World);it;++it)
            if(it->RoadName==TEXT("Shore road")){way=*it;break;}
        if(!way)return;
        ALandscapeProxy* land=nullptr;
        for(TActorIterator<ALandscapeProxy> it(World);it;++it)
            if(FMath::IsNearlyEqual(it->GetActorScale3D().X,100.,.5)){land=*it;break;}
        if(!land)return;
        // World-space pigment and gravel must continue across the raised tracks.
        // Match the landscape XY tangent basis as well as its material.
        auto* mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/LakeRegion/M_LakeLand.M_LakeLand"));
        if(!mat)return;

        TArray<FVector2D> spine;
        for(const FVector& v:way->Points)
        {
            const FVector2D at=ALakeMission::Metres(v);
            if(at.X < -138 || at.X>40 || at.Y<0||at.Y>52)continue;
            const FVector2D xy(v.X,v.Y);
            if(spine.Num()==0||(spine.Last()-xy).Size()>150)spine.Add(xy);
        }
        if(spine.Num()<4)return;
        const bool fine=LakeCraft::Quality()>=2;
        const int half=fine?39:31,cols=2*half+1;
        const float rain=FMath::Clamp(float(LakeCraft::Wetness()),0.f,1.f);
        TArray<Station> row;
        double run=0;
        for(int j=0;j+1<spine.Num();++j)
        {
            const auto a=spine[j],b=spine[j+1];
            const auto t=(b-spine[FMath::Max(j-1,0)])*.5;
            const auto u=(spine[FMath::Min(j+2,spine.Num()-1)]-a)*.5;
            const int steps=FMath::Max(1,FMath::RoundToInt((b-a).Size()/(fine?13.:18.)));
            for(int i=0;i<steps;++i)
            {
                const double f=double(i)/steps;
                const FVector2D p=FMath::CubicInterp(a,t,b,u,f);
                const FVector2D d=FMath::CubicInterpDerivative(a,t,b,u,f).GetSafeNormal();
                if(row.Num())run+=(p-row.Last().Pos).Size();
                row.Add({p,{-d.Y,d.X},float(run)});
            }
        }
        if(row.Num()<5)return;
        Imprint.World=World;Imprint.Cols=cols;Imprint.Lines=row;Imprint.V.Reserve(row.Num()*cols);
        Ground soil{land,{}};
        int total=0;
        TArray<FTransform> weeds;
        FBanks banks(soil,fine);
        const int section=fine?180:130;
        for(int first=0;first<row.Num()-1;first+=section)
        {
            const int last=FMath::Min(row.Num()-1,first+section);
            const FVector origin(row[(first+last)/2].Pos,0);
            FDynamicMesh3 mesh;
            TArray<uint8> visible;
            visible.Reserve((last-first+1)*cols);
            mesh.EnableAttributes();mesh.Attributes()->EnablePrimaryColors();
            auto* uv=mesh.Attributes()->PrimaryUV();
            auto* rgb=mesh.Attributes()->PrimaryColors();
            auto* norm=mesh.Attributes()->PrimaryNormals();
            for(int j=first;j<=last;++j)
            {
                const auto& line=row[j];
                const float end=Ease(0,540,FMath::Min(line.Run,row.Last().Run-line.Run));
                for(int i=-half;i<=half;++i)
                {
                    const double r=double(i)/half;
                    const float u=float(r*(236+94*r*r));
                    const auto xy=line.Pos+line.Left*u;
                    const auto detail=Wear(line.Run,u,end,0.f);
                    const float z=soil.Height(xy);
                    if(z < -200.f)return;
                    mesh.AppendVertex(FVector(xy,z+detail.Rise)-origin);
                    visible.Add(detail.Rise>-.25f);
                    if(first==0||j>first)Imprint.V.Emplace(xy,z+detail.Rise);
                    uv->AppendElement(FVector2f(float((xy.X-origin.X)*.01),float((xy.Y-origin.Y)*.01)));
                    rgb->AppendElement(detail.Paint);
                }
            }
            for(int j=0;j<=last-first;++j)
            for(int i=0;i<cols;++i)
            {
                const int v=j*cols+i;
                const auto across=mesh.GetVertex(i<cols-1?v+1:v)-mesh.GetVertex(i?v-1:v);
                const auto along=mesh.GetVertex(j+first<last?v+cols:v)-mesh.GetVertex(j?v-cols:v);
                norm->AppendElement(FVector3f(FVector::CrossProduct(along,across).GetSafeNormal()));
                if(!i||!j)continue;
                // Omit buried quads on the shoulders and in the centre.
                if(!visible[v]&&!visible[v-1]&&!visible[v-cols]&&!visible[v-cols-1])continue;
                const auto add=[&](FIndex3i t){
                    const int id=mesh.AppendTriangle(t);
                    if(id>=0){uv->SetTriangle(id,t);rgb->SetTriangle(id,t);norm->SetTriangle(id,t);}
                };
                add({v-cols-1,v-cols,v});add({v-cols-1,v,v-1});
            }
            total+=mesh.TriangleCount();
            auto* part=NewObject<UDynamicMeshComponent>(Owner);
            part->SetupAttachment(Owner->GetRootComponent());
            part->SetMobility(EComponentMobility::Movable);
            part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            part->SetGenerateOverlapEvents(false);part->SetCanEverAffectNavigation(false);
            part->SetWorldLocation(origin);
            part->SetMesh(MoveTemp(mesh));
            part->SetTangentsType(EDynamicMeshComponentTangentsMode::AutoCalculated);
            part->SetMaterial(0,mat);part->SetCastShadow(false);part->bAffectDistanceFieldLighting=false;
            // M_LakeLand samples world position. It has no vertex-colour input.
            // Skip per-shower colour uploads for this static ~110k vertex grid.
            part->SetMeshDrawPath(EDynamicMeshDrawPath::StaticDraw);
            part->SetCullDistance(11800);
            Owner->AddInstanceComponent(part);part->RegisterComponent();
        }
        // Broken drift lines along the verges collect pea gravel and straw.
        // Reject steep ground. A downslope clump sinks into the bank rather
        // than hovering above it. Leave central tracks and gates open.
        FRandomStream rng(26751);
        for(int j=8;j+8<row.Num();j+=rng.RandRange(1,4))
        {
            const auto& line=row[j];
            const float side=rng.GetFraction()>.5f?1.f:-1.f;
            const float near=Field(line.Run/345,side,48);
            if(near<-.18f)continue;
            const float drift=rng.FRandRange(13,292);
            const int pieces=rng.RandRange(1,fine?5:3);
            for(int k=0;k<pieces;++k)
            {
                const auto& next=row[j+rng.RandRange(-6,6)];
                const float u=side*(drift+rng.FRandRange(-35,35));
                const auto xy=next.Pos+next.Left*u;
                const float z=soil.Height(xy);
                const float dx=(soil.Height(xy+FVector2D(16,0))-soil.Height(xy-FVector2D(16,0)))/32;
                const float dy=(soil.Height(xy+FVector2D(0,16))-soil.Height(xy-FVector2D(0,16)))/32;
                if(dx*dx+dy*dy>.145f||z<70)continue;
                const int kind=FMath::Abs(u)>253&&near>.05f&&k!=0?3:rng.RandRange(0,2);
                const float size=rng.FRandRange(.23f,.69f)*(kind==3?1.36f:FMath::Abs(u)<112?.61f:1.f);
                const auto face=FQuat::FindBetweenNormals(FVector::UpVector,FVector(-dx,-dy,1).GetSafeNormal());
                const auto rot=face*FQuat(FVector::UpVector,rng.FRandRange(0,6.283185f));
                const float width=size*rng.FRandRange(.64f,1.f);
                if(kind==3)
                    weeds.Emplace(rot,FVector(xy,z-.48f),FVector(size,width,size));
                else
                    banks.Drift(xy,u,size,int(&next-row.GetData()));
            }
        }
        banks.Fronts(World);
        banks.Finish(Owner);
        int clusters=banks.Drifts;
        if(weeds.Num())
        {
            if(auto* plant=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/LakeRegion/Capernaum/SM_Weeds.SM_Weeds")))
            {
            auto* c=NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner);
            c->SetMobility(EComponentMobility::Static);c->SetupAttachment(Owner->GetRootComponent());
            c->SetStaticMesh(plant);c->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            c->SetCanEverAffectNavigation(false);c->SetCastShadow(true);c->SetCullDistances(2500,4100);
            Owner->AddInstanceComponent(c);c->RegisterComponent();
            c->AddInstances(weeds,false,true,false);clusters+=weeds.Num();
            }
        }
        // Damp sheens collect first in the wheel beds. Each thin, irregular
        // lens has its pivot at the bed and its local XY on the road tangent,
        // so shrinking its footprint with the weather keeps the centre seated.
        int pools=0;
        // Thin saturated earth in the wheel beds. Deep-water sky reflection
        // rendered as solid white discs here. Keep the grain of the same soil.
        if(auto* water=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/LakeRegion/Capernaum/M_TownEarth.M_TownEarth")))
        {
            FRandomStream wetRng(3921);
            for(int j=45;j+45<row.Num();j+=wetRng.RandRange(fine?14:11,fine?40:29))
            {
                const Station& at=row[j];
                const float side=wetRng.GetFraction()>.5f?1.f:-1.f;
                const float u=Field(at.Run/730,0,2)*61+Field(at.Run/209,0,3)*7+side*72;
                const FVector2D xy=at.Pos+at.Left*u,axis(at.Left.Y,-at.Left.X);
                const float z=soil.Height(xy);
                const float dz=(soil.Height(xy+axis*20.)-soil.Height(xy-axis*20.))/40;
                const float du=(soil.Height(xy+at.Left*20.)-soil.Height(xy-at.Left*20.))/40;
                if(FMath::Abs(dz)>.092f||FMath::Abs(du)>.12f)continue;
                const float a=wetRng.FRandRange(25,68)*(1.f-5.f*FMath::Abs(dz));
                const float b=wetRng.FRandRange(8,16);
                const float seat=FMath::Max(0.f,Wear(at.Run,u,1,rain).Rise)+.46f;
                const FQuat incline=FRotationMatrix::MakeFromXY(FVector(axis,dz),FVector(at.Left,du)).ToQuat();
                FDynamicMesh3 pool;
                pool.EnableAttributes();pool.Attributes()->EnablePrimaryColors();
                auto* uv=pool.Attributes()->PrimaryUV();
                auto* rgb=pool.Attributes()->PrimaryColors();
                auto* normal=pool.Attributes()->PrimaryNormals();
                const auto vertex=[&](float x,float y,float level){
                    pool.AppendVertex(FVector(x,y,level));
                    const float t=FMath::Clamp((x*x)/(a*a)+(y*y)/(b*b),0.f,1.f);
                    uv->AppendElement(FVector2f(.01f*x,.01f*y));
                    rgb->AppendElement(FVector4f(.21f+.095f*t,.18f+.10f*t,.15f+.09f*t,.96f-.35f*t));
                    normal->AppendElement(FVector3f(0,0,1));
                };
                vertex(0,0,0);
                constexpr int rim=24;
                for(int i=0;i<rim;++i)
                {
                    const float theta=2*UE_PI*i/rim;
                    const float q=wetRng.FRandRange(.84f,1.16f);
                    vertex(a*FMath::Cos(theta)*q,b*FMath::Sin(theta)*q,-seat-.28f);
                }
                for(int i=0;i<rim;++i)
                {
                    FIndex3i tri(0,(i+1)%rim+1,i+1);
                    const int id=pool.AppendTriangle(tri);
                    if(id>=0){uv->SetTriangle(id,tri);rgb->SetTriangle(id,tri);normal->SetTriangle(id,tri);}
                }
                auto* lens=NewObject<UDynamicMeshComponent>(Owner);
                lens->SetupAttachment(Owner->GetRootComponent());
                lens->SetMobility(EComponentMobility::Movable);
                lens->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                lens->SetGenerateOverlapEvents(false);lens->SetCanEverAffectNavigation(false);
                lens->SetWorldLocationAndRotation(FVector(xy,z+seat),incline);
                const float size=FMath::Max(rain,.06f);
                lens->SetRelativeScale3D(FVector(size,size,1));lens->SetVisibility(rain>.06f);
                lens->SetMesh(MoveTemp(pool));
                lens->SetTangentsType(EDynamicMeshComponentTangentsMode::AutoCalculated);
                lens->SetMaterial(0,water);lens->SetCastShadow(false);lens->bAffectDistanceFieldLighting=false;
                lens->SetCullDistance(3800);lens->ComponentTags.Add(FName(TEXT("LakePool")));
                Owner->AddInstanceComponent(lens);lens->RegisterComponent();++pools;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("LAKE road relief %.1fm %d triangles %d drifts %d pools rain=%.2f"),run*.01,total,clusters,pools,rain);
    }
}
