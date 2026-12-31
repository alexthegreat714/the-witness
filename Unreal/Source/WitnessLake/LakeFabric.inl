// Live sewn tunics for the lake campaign. Each pattern contains its bind pose,
// weighted surface and a coarser fabric mesh derived from the same sewn panels.
// See Tools/lake_livecloth.py. Neither cooked LOD buffers nor GPU readback
// are required. Only the shared pattern is cached, never an actor or a pose.
#include "LakeFabricSolve.inl"
#include "LakeSaddle.inl"
#include "LakeContact.h"
#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "Components/MeshRenderDecomposition.h"
#include "Camera/PlayerCameraManager.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
namespace LakeFabric
{
    using namespace UE::Geometry;
    struct Bone { char name[48];float p[3],q[4]; };
    struct Vertex
    {
        Vec p;
        float uv[2],dye[3];
        int bone[4];float w[4];
        int node[3];float mix[3];
    };
    struct Tri { int a,b,c; };
    struct SkinSite { Vec p,normal;int bone[4];float w[4];int part; };
    static_assert(sizeof(SkinSite)==60);
    static_assert(sizeof(Vertex)==88&&sizeof(Bone)==76&&sizeof(Tri)==12&&sizeof(Pin)==12&&sizeof(Link)==16);
    static FVector3f ToUE(Vec p){return FVector3f(p.x,p.y,p.z);}
    template<class T> static Vec FromUE(const T& a){return {float(a.X),float(a.Y),float(a.Z)};}
    struct Pattern
    {
        std::vector<Bone> skeleton;
        std::vector<Vertex> vertices;
        std::vector<Tri> faces;
        std::vector<Pin> pins;
        std::vector<Link> links;
        std::vector<Panel> panels;
        std::vector<Bone> surfaceBones;
        std::vector<SkinSite> skin;
        bool Read(const FString& kind)
        {
            TArray<uint8> data;
            if(!FFileHelper::LoadFileToArray(data,*(FPaths::ProjectContentDir()/TEXT("Town/Linen")/(kind+TEXT(".bin"))))||data.Num()<24)return false;
            int32 h[6];
            FMemory::Memcpy(h,data.GetData(),24);
            if(h[0]!=7801)return false;
            for(int j=1;j<6;++j)if(h[j]<=0||h[j]>64000)return false;
            if(data.Num()!=24+76*h[1]+88*h[2]+12*h[3]+12*h[4]+16*h[5])return false;
            const uint8* cursor=data.GetData()+24;
            auto take=[&cursor](auto& v,int n){
                v.resize(n);const size_t bytes=sizeof(v[0])*n;
                FMemory::Memcpy(v.data(),cursor,bytes);cursor+=bytes;
            };
            take(skeleton,h[1]);take(vertices,h[2]);take(faces,h[3]);take(pins,h[4]);take(links,h[5]);
            for(const auto& b:skeleton)if(b.name[47])return false;
            for(const auto& v:vertices)
            {
                for(int i:v.node)if(i<0||i>=h[4])return false;
                for(int i:v.bone)if(i<0||i>=h[1])return false;
            }
            for(Tri f:faces)if(f.a<0||f.b<0||f.c<0||f.a>=h[2]||f.b>=h[2]||f.c>=h[2])return false;
            for(Pin p:pins)if(p.vertex<0||p.vertex>=h[2])return false;
            for(Link l:links)if(l.i<0||l.j<0||l.i>=h[4]||l.j>=h[4])return false;
            if(!FFileHelper::LoadFileToArray(data,*(FPaths::ProjectContentDir()/TEXT("Town/Linen")/(kind+TEXT(".skin"))))||data.Num()<12)return false;
            FMemory::Memcpy(h,data.GetData(),12);
            if(h[0]!=7802||h[1]<1||h[1]>512||h[2]<1||h[2]>30000||data.Num()!=12+76*h[1]+60*h[2])return false;
            cursor=data.GetData()+12;
            take(surfaceBones,h[1]);take(skin,h[2]);
            for(const auto& b:surfaceBones)if(b.name[47])return false;
            for(auto& sample:skin)for(int& i:sample.bone)
            {
                if(i<0||i>=h[1])return false;
                i+=int(skeleton.size());
            }
            skeleton.insert(skeleton.end(),surfaceBones.begin(),surfaceBones.end());
            static_assert(sizeof(Panel)==12);
            if(!FFileHelper::LoadFileToArray(data,*(FPaths::ProjectContentDir()/TEXT("Town/Linen")/(kind+TEXT(".fold"))))||data.Num()<12)return false;
            FMemory::Memcpy(h,data.GetData(),12);
            if(h[0]!=7803||h[1]!=int(pins.size())||h[1]>4096||h[2]<1||h[2]>3*h[1]||data.Num()!=12+12*h[2])return false;
            cursor=data.GetData()+12;take(panels,h[2]);
            for(const auto& f:panels)if(f.a<0||f.a>=h[1]||f.b<0||f.b>=h[1]||f.c<0||f.c>=h[1])return false;
            return true;
        }
    };
    struct Binding
    {
        int id;
        FTransform3f inverse;
        FMatrix44f matrix;
    };
    struct Limb { int a,b;float r,s; };
    #include "LakeStitches.inl"
    struct Garment
    {
        Needlework thread;
        TSharedPtr<Pattern> cut;
        TWeakObjectPtr<ULakeFabricSurface> cloth;
        // Fixed topology for this garment. Thread, edging and aprons use
        // the same two material slots until the component is replaced.
        TArray<int32> fabricTriangles,fabricGroups;
        TFuture<bool> fabricReady;
        FAxisAlignedBox3d fabricBounds=FAxisAlignedBox3d::Empty();
        void PrepareUpload(ULakeFabricSurface& component)
        {
            fabricTriangles.Reset();fabricGroups.Reset();fabricReady=TFuture<bool>();
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION == 9
            if(FParse::Param(FCommandLine::Get(),TEXT("LakeLegacyCloth")))return;
            FDynamicMesh3* surface=component.GetMesh();
            if(!surface || !surface->IsCompactV() || surface->VertexCount()!=int(pt.size()+thread.tacks.size()))return;
            // Partition material 0 across 8 balanced groups so DynamicMeshProxy_FastUpdateVertices
            // runs ParallelFor across 8 worker threads instead of serializing 98% of tris on 1 thread.
            constexpr int32 ClothBuckets=8;
            constexpr int32 TotalGroups=ClothBuckets+1;
            auto layout=MakeUnique<FMeshRenderDecomposition>();
            layout->Initialize(TotalGroups);
            for(int i=0;i<ClothBuckets;++i)layout->GetGroup(i).Material=component.GetMaterial(0);
            layout->GetGroup(ClothBuckets).Material=component.GetMaterial(1);
            layout->TriangleToGroupMap.Init(INDEX_NONE,surface->MaxTriangleID());
            fabricTriangles.Reserve(surface->TriangleCount());
            int32 Mat0Idx=0;
            for(int id:surface->TriangleIndicesItr())
            {
                const int slot=surface->Attributes()->GetMaterialID()->GetValue(id);
                if(slot<0||slot>=2)return;
                const int grp=(slot==0)?(Mat0Idx++%ClothBuckets):ClothBuckets;
                layout->TriangleToGroupMap[id]=grp;
                layout->GetGroup(grp).Triangles.Add(id);
                fabricTriangles.Add(id);
            }
            for(int i=0;i<TotalGroups;++i)if(!layout->GetGroup(i).Triangles.IsEmpty())fabricGroups.Add(i);
            if(fabricGroups.IsEmpty())return;
            component.SetExternalDecomposition(MoveTemp(layout));
            // UE 5.9's precompute result consists of a success flag, set IDs
            // and bounds. We built the exact IDs while partitioning ALL faces.
            // Bounds are folded into the position pass on every frame. There
            // is no background task to wait on or proxy needed at registration.
            TPromise<bool> prepared;
            fabricReady=prepared.GetFuture();
            prepared.SetValue(true);
#endif
        }
        std::vector<Binding> bind;
        std::vector<Limb> limbs;
        std::vector<Capsule> collision;
        std::vector<Vec> pt,guide,offset;
        std::vector<FVector3f> normals;
        struct Contact { Vec location,normal;int next; };
        std::vector<Contact> skin;
        std::vector<int> bins;
        std::vector<Vec> push,sum;
        std::vector<float> inverseCount;
        std::vector<int> lastContact;
        // The worker owns no actors, mesh buffers or component references.
        // One job per coat, bounded backlog even on a busy machine.
        TSharedPtr<Solver,ESPMode::ThreadSafe> sim=MakeShared<Solver,ESPMode::ThreadSafe>();
        TFuture<void> step;
        bool stale=false;
        unsigned submitted=0,received=0,skipped=0;
        float lastRate=0;
        unsigned panelHits=0,pairHits=0,throughHits=0;
        float maxDepth=0;
        float last=-1,seen=-1,reportAt=0;
        float lastBehindUpload=-1.f;
        bool wasBehindCamera=false;
        FTransform previous;
        FVector velocity=FVector::ZeroVector;
        bool live=false,failed=false;
        bool strideLinen=false,seatedLinen=false;
        float benchBlend=0.f;
        float moisture=0,appliedMoisture=0,shelterTime=-1;
        bool sheltered=false;
        FString kind;
        bool Init(USkeletalMeshComponent* body,const USkeletalMesh* shirt)
        {
            if(!IsInGameThread()||FParse::Param(FCommandLine::Get(),TEXT("LakeBakedLinen")))return false;
            kind=shirt->GetName();
            if(!kind.RemoveFromStart(TEXT("SKM_"))||!kind.RemoveFromEnd(TEXT("_Tunic")))return false;
            static TMap<FString,TSharedPtr<Pattern>> patterns;
            auto& shared=patterns.FindOrAdd(kind);
            if(!shared)
            {
                shared=MakeShared<Pattern>();
                if(!shared->Read(kind)){shared.Reset();UE_LOG(LogTemp,Warning,TEXT("LAKE fabric data missing or invalid %s"),*kind);return false;}
            }
            cut=shared;
            strideLinen=body->ComponentHasTag(TEXT("LakeStrideLinen"));
            seatedLinen=body->ComponentHasTag(TEXT("LakeSeatedResident"));
            if(!strideLinen)sim->self.Enable(int(cut->pins.size()),cut->links,cut->panels);
            for(const Bone& b:cut->skeleton)
            {
                int i=body->GetBoneIndex(FName(UTF8_TO_TCHAR(b.name)));
                if(i<0){UE_LOG(LogTemp,Warning,TEXT("LAKE fabric %s missing bone %hs"),*kind,b.name);return false;}
                FQuat4f q(b.q[0],b.q[1],b.q[2],b.q[3]);q.Normalize();
                bind.push_back({i,FTransform3f(q,FVector3f(b.p[0],b.p[1],b.p[2])).Inverse(),FMatrix44f::Identity});
            }
            auto add=[this,body](const TCHAR* a,const TCHAR* b,float r,float s)
            {
                const int i=body->GetBoneIndex(a),j=body->GetBoneIndex(b);
                if(i>=0&&j>=0)limbs.push_back({i,j,r,s});
            };
            add(TEXT("pelvis"),TEXT("spine_04"),11.4f,11.f);
            add(TEXT("spine_04"),TEXT("spine_05"),11.f,11.6f);
            for(const TCHAR* side:{TEXT("_l"),TEXT("_r")})
            {
                auto bone=[side](const TCHAR* id){return FString(id)+side;};
                add(*bone(TEXT("thigh")),*bone(TEXT("calf")),9.4f,6.3f);
                add(*bone(TEXT("calf")),*bone(TEXT("foot")),6.f,4.1f);
                add(*bone(TEXT("upperarm")),*bone(TEXT("lowerarm")),5.8f,4.5f);
                add(*bone(TEXT("lowerarm")),*bone(TEXT("hand")),4.4f,3.1f);
            }
            AllocateSurface();
            return true;
        }
        void AllocateSurface()
        {
            collision.resize(limbs.size());guide.resize(cut->pins.size());offset.resize(guide.size());
            pt.resize(cut->vertices.size());normals.resize(pt.size());
            bins.resize(32*32*64);skin.resize(cut->skin.size());
            push.resize(pt.size());sum.resize(pt.size());lastContact.assign(pt.size(),-1);
            inverseCount.assign(pt.size(),0.f);
            for(const Tri& t:cut->faces)
                for(int i:{t.a,t.b,t.c})inverseCount[i]+=3.f;
            for(float& weight:inverseCount)weight=1.f/FMath::Max(1.f,weight);
        }
        // The sewn UVs never change. Cache the most stable local warp
        // direction per vertex once, then rotate it with the actual panel.
        struct Warp { int b=0,c=0;float dv2=0,dv1=0,det=0; };
        std::vector<Warp> warp;
        void Weave(FDynamicMesh3& mesh,bool init)
        {
            if(init)
            {
                mesh.Attributes()->EnableTangents();
                warp.resize(pt.size());
                auto consider=[&](int a,int b,int c)
                {
                    const float* u=cut->vertices[a].uv;
                    const float* v=cut->vertices[b].uv;
                    const float* w=cut->vertices[c].uv;
                    float d=(v[0]-u[0])*(w[1]-u[1])-(w[0]-u[0])*(v[1]-u[1]);
                    if(FMath::Abs(d)>FMath::Abs(warp[a].det))
                        warp[a]={b,c,w[1]-u[1],v[1]-u[1],d};
                };
                for(Tri t:cut->faces)
                {
                    consider(t.a,t.b,t.c);consider(t.b,t.c,t.a);consider(t.c,t.a,t.b);
                }
            }
            auto* t=mesh.Attributes()->PrimaryTangents();
            auto* b=mesh.Attributes()->PrimaryBiTangents();
            auto basis=[&](int index,int anchor,FVector3f n)
            {
                const auto& w=warp[anchor];
                const float s=w.det<0?-1.f:1.f;
                FVector3f x=ToUE((pt[w.b]-pt[anchor])*w.dv2-(pt[w.c]-pt[anchor])*w.dv1)*s;
                x-=n*FVector3f::DotProduct(x,n);
                if(!x.Normalize())x=FVector3f::CrossProduct(n,FMath::Abs(n.Z)<.9f?FVector3f(0,0,1):FVector3f(1,0,0)).GetSafeNormal();
                const FVector3f y=FVector3f::CrossProduct(n,x)*s;
                if(init){t->AppendElement(x);b->AppendElement(y);}
                else {t->SetElement(index,x);b->SetElement(index,y);}
            };
            int i=0;
            for(;i<int(pt.size());++i)basis(i,i,normals[i]);
            const auto* stitched=mesh.Attributes()->PrimaryNormals();
            for(const auto& tack:thread.tacks)
            {
                basis(i,tack.face.a,stitched->GetElement(i));
                ++i;
            }
            if(init)for(int id:mesh.TriangleIndicesItr())
            {
                const auto f=mesh.GetTriangle(id);
                t->SetTriangle(id,f);b->SetTriangle(id,f);
            }
        }
        bool Create(USkeletalMeshComponent* body,USkeletalMeshComponent* original,bool fixedLayout=true)
        {
            const bool hero=body->GetOwner()->ActorHasTag(TEXT("LakePlayer"));
            auto* mainCloth=original->GetMaterial(0);
            const auto* idle=Cast<ULakeIdle>(body->GetAnimInstance());
            unsigned seed=hero?853u:(idle?unsigned(idle->Person):GetTypeHash(GetNameSafe(mainCloth)));
            // A consistent repair on the fishmonger's work shirt.
            if(GetNameSafe(mainCloth)==TEXT("M_RebelLinen"))seed&=~1u;
            using Apron=Needlework::Apron;
            Apron guard=Apron::None;
            if(!hero&&body->ComponentHasTag(TEXT("LakeFishGuard"))&&kind==TEXT("Clerk"))
                guard=Apron::Fish;
            if(!hero&&body->ComponentHasTag(TEXT("LakeClayGuard")))
            {
                if(kind==TEXT("Cook"))guard=Apron::Pottery;
                else if(kind==TEXT("Miriam"))guard=Apron::PotteryShort;
            }
            thread.Sew(*cut,seed,hero,guard);
            if(guard!=Apron::None&&FParse::Param(FCommandLine::Get(),TEXT("CraftCheck")))
                UE_LOG(LogTemp,Display,TEXT("LAKE workwear %s cut=%d sewn=%d"),*kind,int(guard),int(thread.pieces.size()));
            FDynamicMesh3 mesh;
            mesh.EnableAttributes();mesh.Attributes()->EnablePrimaryColors();
            mesh.Attributes()->EnableMaterialID();
            auto* uv=mesh.Attributes()->PrimaryUV();
            auto* color=mesh.Attributes()->PrimaryColors();
            auto* normal=mesh.Attributes()->PrimaryNormals();
            for(size_t j=0;j<pt.size();++j)
            {
                const Vertex& v=cut->vertices[j];
                mesh.AppendVertex(FVector(ToUE(pt[j])));
                uv->AppendElement(FVector2f(v.uv[0],v.uv[1]));
                color->AppendElement(Shade(j));
                normal->AppendElement(normals[j]);
            }
            for(Tri tri:cut->faces)
            {
                // The panel UV triangulation has the opposite front face to
                // Unreal. Match the outward normals for two-sided lighting.
                FIndex3i f(tri.a,tri.c,tri.b);
                int id=mesh.AppendTriangle(f);
                if(id<0)return false;
                uv->SetTriangle(id,f);color->SetTriangle(id,f);normal->SetTriangle(id,f);
            }
            for(const auto& t:thread.tacks)
            {
                const FVector3f n=TackNormal(t);
                mesh.AppendVertex(TackPoint(t,n));
                uv->AppendElement(FVector2f(t.u,t.v));
                color->AppendElement(FVector4f(t.dye,t.dust,0,1));
                normal->AppendElement(n);
            }
            for(const auto& part:thread.pieces)
            {
                int base=int(pt.size());
                FIndex3i f(base+part.face.a,base+part.face.b,base+part.face.c);
                int id=mesh.AppendTriangle(f);
                if(id<0)return false;
                uv->SetTriangle(id,f);color->SetTriangle(id,f);normal->SetTriangle(id,f);
                mesh.Attributes()->GetMaterialID()->SetValue(id,part.slot);
            }
            Weave(mesh,true);
            auto* c=NewObject<ULakeFabricSurface>(body->GetOwner());
            c->SetMobility(EComponentMobility::Movable);
            c->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            c->SetGenerateOverlapEvents(false);c->SetCanEverAffectNavigation(false);
            c->SetCastShadow(true);c->bAffectDistanceFieldLighting=false;c->bAffectDynamicIndirectLighting=false;
            c->SetupAttachment(body);c->SetMesh(MoveTemp(mesh));
            c->SetTangentsType(EDynamicMeshComponentTangentsMode::ExternallyProvided);
            c->SetMaterial(0,mainCloth);
            auto* yarn=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FirstCatch/Villagers/M_AvnerLinen.M_AvnerLinen"));
            c->SetMaterial(1,yarn?yarn:mainCloth);
            if(fixedLayout)PrepareUpload(*c);
            c->RegisterComponent();
            if(FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest")))
                UE_LOG(LogTemp,Display,TEXT("LAKE seams kind=%s player=%d pieces=%d thread=%s"),*kind,int(hero),int(thread.pieces.size()),*GetNameSafe(yarn));
            cloth=c;
            return true;
        }
        FVector4f Shade(size_t i)const
        {
            const auto& w=thread.wear[i];
            // The existing material uses red for the stripe dye and green for
            // road dust. Rain deepens the woven band and washes loose soil away.
            const float damp=Needlework::sat(appliedMoisture*(.4f+w.heat*.50f)+w.heat*thread.shownSweat);
            return FVector4f(Needlework::sat(w.stripe+damp*.58f),w.dust*(1.f-.81f*damp),0,1);
        }
        FVector3f TackNormal(const Needlework::Tack& t)const
        {
            return (normals[t.face.a]*t.a+normals[t.face.b]*t.b+normals[t.face.c]*t.c).GetSafeNormal();
        }
        FVector TackPoint(const Needlework::Tack& t,FVector3f n)const
        {
            return FVector(ToUE(pt[t.face.a]*t.a+pt[t.face.b]*t.b+pt[t.face.c]*t.c)+n*t.h);
        }
        void Skin(const TArray<FTransform>& pose)
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(LakeFabric_Skin);
            for(auto& b:bind)b.matrix=(b.inverse*FTransform3f(pose[b.id])).ToMatrixWithScale();
            for(size_t i=0;i<limbs.size();++i)
            {
                const auto& c=limbs[i];
                collision[i]={FromUE(pose[c.a].GetTranslation()),FromUE(pose[c.b].GetTranslation()),c.r,c.s};
            }
            for(size_t i=0;i<pt.size();++i)
            {
                const Vertex& v=cut->vertices[i];const FVector3f p=ToUE(v.p);
                FVector3f out=FVector3f::ZeroVector;
                for(int j=0;j<4&&v.w[j]>0;++j)
                    out+=FVector3f(bind[v.bone[j]].matrix.TransformPosition(p))*v.w[j];
                pt[i]=FromUE(out);
            }
            for(size_t i=0;i<guide.size();++i)guide[i]=pt[cut->pins[i].vertex];
        }
        // Fine contact uses the moving skin, including the shoulder cap and
        // collarbone. The coarse tapered segment shapes alone miss these.
        // Use a 4 cm grid. Empty buckets dominate away from the body.
        static int Cell(int i,int j,int k){return (i&31)+((j&31)<<5)+((k&63)<<10);}
        void FitSkin(bool fitPlayer)
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(LakeFabric_FitSkin);
            std::fill(bins.begin(),bins.end(),-1);
            for(size_t j=0;j<skin.size();++j)
            {
                const SkinSite& v=cut->skin[j];
                const auto p=ToUE(v.p),n=ToUE(v.normal);
                FVector3f out=FVector3f::ZeroVector,axis=FVector3f::ZeroVector;
                for(int k=0;k<4&&v.w[k]>0;++k)
                {
                    const auto& m=bind[v.bone[k]].matrix;
                    out+=FVector3f(m.TransformPosition(p))*v.w[k];
                    axis+=FVector3f(m.TransformVector(n))*v.w[k];
                }
                const int cell=Cell(FMath::FloorToInt(out.X*.25f),FMath::FloorToInt(out.Y*.25f),FMath::FloorToInt(out.Z*.25f));
                skin[j]={FromUE(out),FromUE(axis.GetSafeNormal()),bins[cell]};
                bins[cell]=int(j);
            }
            // Keep the grid read-only while workers process disjoint vertices.
            // Join before summing triangle contacts in the original order.
            const auto& vertices=cut->vertices;
            const auto& sites=cut->skin;
            ParallelForTemplate(TEXT("LakeFabric_Contact"),int32(pt.size()),768,[this,&vertices,&sites,fitPlayer](int32 i)
            {
                const Vec p=pt[i],rest=vertices[i].p;
                const int x=FMath::FloorToInt(p.x*.25f),y=FMath::FloorToInt(p.y*.25f),z=FMath::FloorToInt(p.z*.25f);
                float nearest=16.f;
                int at=-1;
                // Re-evaluate last frame's candidate in the current skinned pose.
                // It only tightens the search radius. Still test every closer cell.
                const int prior=lastContact[i];
                if(prior>=0)
                {
                    const float d=(skin[prior].location-p).sq();
                    if(d<nearest){nearest=d;at=prior;}
                }
                // Check the home cell first. Cull by squared distance to
                // each adjacent cell, keeping the full four cm skin test.
                const float dx=p.x-4*x,dy=p.y-4*y,dz=p.z-4*z;
                const float X[]={0,dx*dx,(4-dx)*(4-dx)},Y[]={0,dy*dy,(4-dy)*(4-dy)},Z[]={0,dz*dz,(4-dz)*(4-dz)};
                constexpr int cellOffsets[]={0,-1,1};
                for(int a=0;a<3;++a)if(X[a]<nearest)
                for(int b=0;b<3;++b)if(X[a]+Y[b]<nearest)
                for(int c=0;c<3;++c)
                {
                    if(X[a]+Y[b]+Z[c]>=nearest)continue;
                    const int u=x+cellOffsets[a],v=y+cellOffsets[b],w=z+cellOffsets[c];
                    for(int j=bins[Cell(u,v,w)];j>=0;j=skin[j].next)
                    {
                        float d=(skin[j].location-p).sq();
                        if(d>=nearest)continue;
                        if(sites[j].part&&FMath::Abs(rest.x)<12.f)continue;
                        at=j;nearest=d;
                    }
                }
                lastContact[i]=at;
                push[i]={0,0,0};sum[i]={0,0,0};
                if(at>=0)
                {
                    const auto& s=skin[at];
                    const float side=(p-s.location).dot(s.normal);
                    const float clearance=rest.z>101.f?1.08f:.76f;
                    float lift=FMath::Clamp(clearance-side,0.f,3.9f);
                    // The sampled skin stops at the neck. Across that opening
                    // a distant tangent plane used to pull individual collar
                    // vertices up by over 1 cm. Keep true contacts at full
                    // strength. Fade tangential extrapolation near the seam.
                    if(fitPlayer&&vertices[i].uv[1]<1.f&&lift>0.f)
                    {
                        const float u=12.f*FMath::Abs(vertices[i].uv[0]);
                        const float v=12.f*vertices[i].uv[1];
                        const float shoulder=Needlework::sat((u-7.f)/4.f)*Needlework::sat((29.f-u)/9.f)*Needlework::sat((12.f-v)/8.f);
                        const float offsetSq=FMath::Max(0.f,nearest-side*side);
                        lift*=1.f-.92f*shoulder*FMath::SmoothStep(1.15f,3.10f,FMath::Sqrt(offsetSq));
                    }
                    push[i]=s.normal*lift;
                }
            });
            // Spread contacts over triangles to avoid the skin touching through
            // the gaps between simulated nodes or faceting at the shoulder.
            for(Tri t:cut->faces)
            {
                const Vec total=push[t.a]+push[t.b]+push[t.c];
                for(int i:{t.a,t.b,t.c})sum[i]=sum[i]+total;
            }
            for(size_t j=0;j<pt.size();++j)
            {
                const Vec avg=sum[j]*inverseCount[j];
                pt[j]=pt[j]+push[j]*.67f+avg*.48f;
            }
        }
        // A merged town walker has no per-vertex muscle post-process, so
        // the original recorded morph and the live shin can diverge. Support
        // the sewn skirt around BOTH posed legs at each panel height. A
        // rest-space outward direction keeps the front panel in front even
        // if a fast step has put the entire knee through its starting plane.
        void FitStride(float low=-1.f,float contact=1.f)
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(LakeFabric_Stride);
            const bool walker=low>=0.f;
            const float strength=contact*(walker?1.f-FMath::SmoothStep(.44f,.70f,low):1.f);
            if(strength<=0.f)return;
            const Vec hip=(collision[2].a+collision[6].a)*.5f;
            float drag=0.f,rise=0.f,swing=0.f;
            const bool longBack=walker||kind==TEXT("Clerk");
            if(longBack)
            {
                // The rear hem rides on the trailing calf and lets the heel
                // pass below it. A section at fixed height becomes singular
                // as the calf approaches horizontal. Instead travel a fraction
                // of its *length*, shortening to the upper calf on a high kick.
                for(int side:{3,7})
                {
                    const Capsule& shin=collision[side];
                    const Vec axis=shin.b-shin.a;
                    const float length=std::sqrt(FMath::Max(1.f,axis.sq()));
                    const float kick=FMath::SmoothStep(.11f,.93f,1.f+axis.z/length);
                    const float trail=FMath::SmoothStep(5.f,21.f,hip.y-shin.b.y);
                    const Vec at=shin.a+axis*(.78f-.48f*kick);
                    const float away=FMath::Clamp(hip.y-at.y+9.f*FMath::Max(0.f,-axis.z/length),14.f,46.f);
                    const float high=FMath::Clamp(at.z-11.f-9.f*axis.y/length,0.f,47.f);
                    drag=FMath::Max(drag,trail*(away-14.f));
                    rise=FMath::Max(rise,trail*high);
                    swing=FMath::Max(swing,trail);
                }
            }
            for(size_t i=0;i<pt.size();++i)
            {
                Vec& p=pt[i];
                const Vec rest=cut->vertices[i].p;
                if(rest.z>=81.f)continue;
                // The longest cuts brush through the sandals during a long
                // step. Gather the bottom panel into the existing folds,
                // preserving differences in length and the gait's rise.
                // Work before collision so the new hem samples the shin.
                // The player's Clerk cut sweeps backwards at the ankle.
                // Centre each ring separately so the trailing calf pushes
                // the rear panel back without pulling the side seams open.
                const float sweep=longBack?.146f*(91.f-rest.z)-2.f:2.5f;
                const Vec n={rest.x*.78f,rest.y+sweep,0.f};
                const float length=std::sqrt(n.sq());
                if(length<.01f)continue;
                const Vec outward=n*(1.f/length);
                const float gather=walker?4.8f+3.6f*FMath::Max(0.f,-outward.y):8.4f;
                p.z+=gather*strength*(1.f-FMath::SmoothStep(5.f,31.f,rest.z));
                float lift=0.f;
                for(int side:{2,6})
                {
                    const Capsule& leg=collision[side+(p.z<collision[side].b.z?1:0)];
                    const Vec axis=leg.b-leg.a;
                    const float t=Needlework::sat((leg.a.z-p.z)/FMath::Max(1.f,-axis.z));
                    const Vec at=leg.a+axis*t;
                    const float alignment=outward.dot(axis)/FMath::Max(walker?29.f:12.f,-axis.z);
                    // Cover the bulge of the trailing calf during toe-off.
                    const float calf=(p.z<collision[side].b.z)?4.f*t*(1.f-t):0.f;
                    const float margin=walker?1.28f:1.5f+1.45f*(1.f-FMath::SmoothStep(0.f,24.f,FMath::Abs(p.z-collision[side].b.z)));
                    const float radius=(leg.r+(leg.s-leg.r)*t+margin+(longBack?2.5f:1.12f)*calf)*std::sqrt(1.f+alignment*alignment);
                    const Vec delta=at-p;
                    // A tangent plane acting all the way across the panel
                    // inflated the entire back when just one ankle swung out.
                    // Keep the full plane over and just beyond the shin, then
                    // progressively release the excess on the free fabric.
                    const float across=FMath::Abs(delta.x*outward.y-delta.y*outward.x);
                    const float edge=FMath::SmoothStep(radius+2.f,radius+19.f,across);
                    const float free=1.f-FMath::SmoothStep(30.f,61.f,p.z);
                    const float demand=delta.dot(outward)+radius;
                    lift=FMath::Max(lift,demand-edge*free*FMath::Min(8.f,demand*.40f));
                }
                const float panel=strength*(1.f-FMath::SmoothStep(66.f,81.f,rest.z));
                if(longBack)
                {
                    const float tail=swing*FMath::SmoothStep(-.08f,.54f,-outward.y);
                    // Only bend the portion between the waistband and the
                    // moving hem. Retain local weave and the free front edge.
                    const float u=Needlework::sat((78.f-rest.z)/67.f);
                    const float side=FMath::SmoothStep(.50f,.98f,FMath::Abs(outward.x));
                    const float limit=hip.y-14.f-drag*u+side*8.f;
                    const float height=FMath::Lerp(hip.z-13.f,11.f+rise,u);
                    const float back=tail*panel;
                    p.y-=back*FMath::Clamp(p.y-limit,0.f,36.f);
                    p.z+=back*FMath::Clamp(height-p.z,0.f,42.f);
                    lift=FMath::Min(lift,FMath::Lerp(16.f,8.f,side))*(1.f-tail);
                }
                p=p+outward*(lift*panel);
            }
        }
        // This tunic's lower panel is weighted to the pelvis and thighs, not
        // the calves. Once seated the knee can be on the wrong side of a whole
        // strip, beyond the skin search. Lay the front panel over both thighs,
        // turn it round the knees and let the original folds hang down again.
        void FitBench(float amount)
        {
            const Vec hip=(collision[2].a+collision[6].a)*.5f;
            const Vec knee=(collision[2].b+collision[6].b)*.5f;
            const float span=.5f*FMath::Abs(collision[2].b.x-collision[6].b.x);
            for(size_t i=0;i<pt.size();++i)
            {
                const Vec rest=cut->vertices[i].p;
                Vec& p=pt[i];
                if(rest.z>110.f&&FMath::Abs(rest.x)>16.f)
                {
                    const Capsule& sleeve=collision[rest.x>0.f?4:8];
                    const Vec axis=sleeve.b-sleeve.a,delta=p-sleeve.a;
                    const float t=Needlework::sat(delta.dot(axis)/FMath::Max(1.f,axis.sq()));
                    const Vec radial=delta-axis*t;
                    const float len=std::sqrt(radial.sq());
                    const float excess=FMath::Clamp(9.4f-1.9f*t-len,0.f,4.f);
                    if(len>.1f)p=p+radial*(amount*excess*FMath::SmoothStep(16.f,23.f,FMath::Abs(rest.x))/len);
                    continue;
                }
                if(rest.z>=90.f)continue;
                const float depth=90.f-rest.z;
                const float across=FMath::Clamp(rest.x/21.f,-1.f,1.f);
                const float face=rest.y+2.f+.125f*depth;
                const float blend=amount*FMath::SmoothStep(0.f,14.f,depth)*FMath::SmoothStep(-9.f,3.f,face);
                if(blend<=0.f)continue;
                const float lap=Needlework::sat((depth-5.f)/30.f);
                const float angle=Needlework::sat((depth-35.f)/13.f)*1.5707963f;
                const float fall=FMath::Max(0.f,depth-48.f);
                const float edge=FMath::SmoothStep(.71f,1.f,FMath::Abs(across));
                const float fold=FMath::Clamp((face-18.f)*.10f+offset[cut->vertices[i].node[0]].y*.08f,-.9f,1.2f);
                const float radius=10.6f-1.6f*lap+fold;
                const float width=20.f+(span+11.f-20.f)*lap;
                const Vec drape={
                    hip.x+(knee.x-hip.x)*lap+across*width,
                    hip.y+13.f+(knee.y-hip.y-13.f)*lap+std::sin(angle)*radius-.06f*fall-5.f*edge,
                    hip.z+(knee.z-hip.z)*lap+std::cos(angle)*radius-fall-3.f*edge};
                p=p+(drape-p)*blend;
            }
        }
        // A walking cut hangs under gravity. In the saddle the fabric is
        // gathered at the hip and supported by two nearly horizontal thighs.
        // Project the sewn rings onto that changing envelope, retaining their
        // pleats. A nearest-skin push alone can trap a shin outside the cloth.
        void GatherAtSeat(float blend)
        {
            const auto& left=collision[2];
            const auto& right=collision[6];
            const Vec hip=(left.a+right.a)*.5f;
            const Vec knee=(left.b+right.b)*.5f;
            const float halfKnee=.5f*FMath::Abs(left.b.x-right.b.x);
            for(size_t i=0;i<pt.size();++i)
            {
                const Vec rest=cut->vertices[i].p;
                if(rest.z>=94.f)continue;
                const float u=Needlework::sat((85.f-rest.z)/75.f);
                const float support=FMath::SmoothStep(0.f,.54f,u);
                const float centre=-1.f-8.f*u*u;
                const Vec radial={rest.x,(rest.y-centre)*1.07f,0.f};
                const float len=std::sqrt(radial.sq());
                if(len<.01f)continue;
                const Vec n=radial*(1.f/len);
                // Smooth superellipse over the two kneecaps. The front panel
                // rides higher while the hanging rear panel ends on the rump.
                const float box=1.f+.74f*n.x*n.x*n.y*n.y*support;
                const float taper=FMath::SmoothStep(.68f,1.f,u);
                const float width=20.f+(halfKnee+9.f-20.f)*support-1.5f*taper;
                const float front=hip.y+14.f+(knee.y-hip.y-4.f)*support;
                const float back=hip.y-16.f+12.f*u*u;
                const float fold=FMath::Clamp((len-18.f)*.38f+offset[cut->vertices[i].node[0]].y*.10f,-1.4f,2.f);
                Vec drape={hip.x+n.x*(width*box+fold),
                    .5f*(front+back)+n.y*((front-back)*.5f*box+fold),
                    hip.z+(knee.z-hip.z-11.f)*u+4.f*u*n.y+FMath::Clamp(pt[i].z-rest.z,-4.f,4.f)*.32f};
                drape=SaddleFold(drape,n,u,fold,left,right);
                // Keep the panel on the outside of the *sloping* thigh,
                // even when a turn drives the leading knee above the hem.
                const float dx=FMath::Abs(drape.x-hip.x);
                const float above=FMath::SmoothStep(-.2f,.38f,n.y)*FMath::SmoothStep(.02f,.48f,FMath::Abs(n.x));
                const float weight=FMath::SmoothStep(0.f,.21f,u);
                const float t=Needlework::sat((hip.z-drape.z+7.f)/FMath::Max(10.f,hip.z-knee.z));
                const float shin=hip.y+(knee.y-hip.y)*t+10.6f;
                drape.y+=FMath::Max(0.f,shin-drape.y)*weight*above;
                const float along=Needlework::sat((drape.y-hip.y)/FMath::Max(10.f,knee.y-hip.y));
                const float span=10.f+(halfKnee-10.f)*along+10.6f+1.65f*(1.f-along);
                const float outer=FMath::SmoothStep(.32f,.75f,FMath::Abs(n.x));
                drape.x+=FMath::Sign(n.x)*FMath::Max(0.f,span-dx)*outer*weight;
                // Retain clearance under the waistband during the turn.
                drape.z+=2.4f*above*FMath::SmoothStep(.48f,.82f,FMath::Abs(n.x))*(1.f-support);
                pt[i]=pt[i]+(drape-pt[i])*(blend*(1.f-FMath::SmoothStep(82.f,94.f,rest.z)));
            }
        }
        // In the low stance the hem is still continuous. Skin weights alone
        // pull its front inside the bent leg. Fit the sewn rings to the two
        // live leg axes and allow the back to hang clear of the heels.
        void FitLowStance(float low)
        {
            const float amount=FMath::SmoothStep(.03f,.70f,low);
            const Vec pelvis=(collision[2].a+collision[6].a)*.5f;
            for(size_t i=0;i<pt.size();++i)
            {
                const Vec rest=cut->vertices[i].p;
                if(rest.z>93.f)continue;
                const float run=FMath::Clamp(91.f-rest.z,0.f,84.f);
                const Vec radial={rest.x,(rest.y-2.f+run*.146f)*1.14f,0.f};
                const float len=std::sqrt(radial.sq());
                if(len<.01f)continue;
                const Vec n=radial*(1.f/len);
                const float blend=amount*FMath::SmoothStep(0.f,16.f,run);
                const float side=FMath::SmoothStep(-.55f,.55f,n.x);
                const float front=FMath::SmoothStep(-.45f,.50f,n.y);
                const float bend=FMath::SmoothStep(32.f,56.f,run);
                const float top=Needlework::sat((run-4.f)/36.f);
                const float bottom=Needlework::sat((run-44.f)/42.f);
                const Vec lap=collision[2].a*side+collision[6].a*(1.f-side);
                const Vec knee=collision[2].b*side+collision[6].b*(1.f-side);
                const Vec ankle=collision[3].b*side+collision[7].b*(1.f-side);
                const Vec axis=(knee-lap)*(1.f-bend)+(ankle-knee)*bend;
                const float inv=1.f/std::sqrt(FMath::Max(1.f,axis.y*axis.y+axis.z*axis.z));
                const Vec leg=lap+(knee-lap)*top+(ankle-knee)*bottom;
                const float slack=FMath::Clamp((len-19.f)*.20f+offset[cut->vertices[i].node[0]].y*.08f,-1.2f,1.6f);
                const float radius=12.8f-2.f*top-2.f*bottom+slack;
                const float flank=FMath::Abs(n.x);
                const float spread=FMath::Abs(leg.x-pelvis.x)+radius;
                const float box=1.f+.86f*n.x*n.x*n.y*n.y;
                const float forward=FMath::Max(.0f,n.y)*box*radius;
                Vec drape={pelvis.x+n.x*spread*box,
                    leg.y-forward*axis.z*inv,
                    leg.z+forward*axis.y*inv};
                const float backY=FMath::Min(pelvis.y-14.f,leg.y-radius)+flank*flank*radius;
                drape.y=FMath::Lerp(backY,drape.y,front);
                drape.z=FMath::Lerp(FMath::Max(ankle.z+3.f,pelvis.z-run*.72f),drape.z,front);
                pt[i]=pt[i]+(drape-pt[i])*blend;
            }
        }
        // The two shins pull on opposite hems when a foot steps up to the
        // counter. Give the leading knee cloth from below, allow the side
        // seam to fall between the calves and limit stretch on the cut mesh.
        void FitSplitStep(float stepIn)
        {
            const Vec separation=collision[3].b-collision[7].b;
            const float load=FMath::SmoothStep(.03f,.83f,stepIn)*
                FMath::SmoothStep(9.f,30.f,FMath::Abs(separation.y));
            if(load<.001f)return;
            const float lead=separation.y>0.f?1.f:-1.f;
            const Capsule& thigh=collision[lead>0.f?2:6];
            const float bend=FMath::SmoothStep(7.f,31.f,thigh.b.y-thigh.a.y);
            for(size_t i=0;i<pt.size();++i)
            {
                const Vec rest=cut->vertices[i].p;
                if(rest.z>=87.f)continue;
                const float run=91.f-rest.z;
                const Vec radial={rest.x*.78f,rest.y+.146f*run-2.f,0.f};
                const Vec n=radial*(1.f/std::sqrt(FMath::Max(1.f,radial.sq())));
                const float flank=n.x*n.x;
                const float front=FMath::SmoothStep(-.78f,.78f,n.y);
                const float free=FMath::SmoothStep(13.f,64.f,run);
                const float hem=FMath::SmoothStep(39.f,83.f,run);
                const float side=lead*n.x;
                const float strength=load*FMath::SmoothStep(4.f,23.f,run);
                // A long stride borrows material from the bottom edge. The
                // unsupported middle hangs lower than the two contact areas.
                Vec& q=pt[i];
                q.z+=strength*(hem*(5.f+6.f*front+2.f*side)-
                    free*flank*(3.f+2.f*bend));
                // Diagonal folds start on the raised knee and fan back to
                // the trailing side. Anchor to the cut, never to world time.
                const float bias=run+(12.f+9.f*bend)*n.y+5.f*side;
                auto crease=[bias](float at,float width)
                {
                    return 1.f-FMath::SmoothStep(0.f,width,FMath::Abs(bias-at));
                };
                const float ripple=1.7f*crease(34.f,7.f)-1.45f*crease(41.f,6.f)
                    +1.05f*crease(48.f,5.f)-1.25f*crease(56.f,9.f);
                const float gather=flank*(bend*ripple-2.55f*free);
                const float slack=FMath::Clamp(offset[cut->vertices[i].node[0]].dot(n),-2.f,2.f);
                q=q+n*(strength*(gather+.22f*slack));
            }
            // Relax over-extended edges only. The base solver runs on
            // guide nodes before the stride projection and cannot see an
            // overstretched triangle introduced by that final projection.
            for(int pass=0;pass<3;++pass)
            {
                for(const Tri& t:cut->faces)
                {
                    if(cut->vertices[t.a].p.z>=87.f)continue;
                    auto relax=[&](int a,int b)
                    {
                        const Vec pa=cut->vertices[a].p,pb=cut->vertices[b].p;
                        const float limitSq=1.1236f*(pb-pa).sq(); // 6% ease
                        const Vec line=pt[b]-pt[a];
                        const float lengthSq=line.sq();
                        if(lengthSq<=limitSq||lengthSq<.0001f)return;
                        const Vec correction=line*(load*.34f*(1.f-std::sqrt(limitSq/lengthSq)));
                        pt[a]=pt[a]+correction*FMath::SmoothStep(0.f,14.f,87.f-pa.z);
                        pt[b]=pt[b]-correction*FMath::SmoothStep(0.f,14.f,87.f-pb.z);
                    };
                    relax(t.a,t.b);relax(t.b,t.c);relax(t.c,t.a);
                }
                for(size_t i=0;i<pt.size();++i)
                {
                    const float depth=87.f-cut->vertices[i].p.z;
                    if(depth<=0.f)continue;
                    const float strength=load*FMath::SmoothStep(0.f,14.f,depth);
                    for(int leg:{2,3,6,7})SaddleClearance(pt[i],collision[leg],strength);
                }
            }
            // Redistribute the remaining side-panel slack *after* relaxing
            // the guide surface. The biased strips converge at the loaded
            // knee and separate towards the opposite hip and ankle. Use the
            // actual posed distances so a short reach makes shallower folds.
            const Vec centre=(collision[2].a+collision[6].a)*.5f;
            const Capsule& shin=collision[lead>0.f?3:7];
            const Vec leg=shin.b-shin.a;
            const float tuck=load*(.4f+.6f*bend);
            for(size_t i=0;i<pt.size();++i)
            {
                const Vec rest=cut->vertices[i].p;
                if(rest.z>=83.f)continue;
                Vec& q=pt[i];
                const float depth=centre.z-q.z;
                const float draw=thigh.b.y-q.y;
                const float under=thigh.b.z-q.z;
                const float side=FMath::SmoothStep(4.f,16.f,FMath::Abs(rest.x));
                const float panel=tuck*FMath::SmoothStep(0.f,17.f,83.f-rest.z);
                const float hem=1.f-FMath::SmoothStep(10.f,43.f,rest.z);
                // Hanging fabric should return towards the shin below the
                // kneecap rather than retaining the width of the upper leg.
                const float along=Needlework::sat(under/FMath::Max(1.f,-leg.z));
                const float front=shin.a.y+along*leg.y+8.4f;
                const float take=FMath::Clamp(q.y-front,0.f,8.f);
                q.y-=panel*FMath::SmoothStep(3.f,18.f,under)*take;
                auto ridge=[](float d,float width)
                {
                    const float s=FMath::Max(0.f,1.f-d*d/(width*width));
                    return s*s;
                };
                const float fan=FMath::Clamp(draw*.08f,0.f,4.5f);
                const float bias=under-.51f*draw+lead*rest.x*.13f;
                const float folds=2.55f*ridge(bias+4.f,5.f+fan)
                    -2.2f*ridge(bias-2.f,4.f+fan)
                    +1.75f*ridge(bias-7.f-fan,4.f+fan)
                    -1.55f*ridge(bias-12.f-fan,4.f+fan);
                const float pleat=q.y-centre.y-.27f*depth;
                const float flutes=1.8f*ridge(pleat+3.f,5.7f)
                    -1.55f*ridge(pleat-2.f,4.3f)+1.4f*ridge(pleat-8.f,5.8f);
                const float run=FMath::SmoothStep(-6.f,9.f,draw);
                const float waist=1.f-FMath::SmoothStep(15.f,44.f,depth);
                const float shape=FMath::Lerp(folds*run,flutes,waist);
                // The fabric is mostly in tension at the knee. Break that
                // tension underneath and behind it where the cloth buckles.
                const float pinch=ridge(under-.38f*draw-6.f,6.f+fan)
                    - .82f*ridge(under-.41f*draw-13.f,5.f+fan);
                q.z+=panel*side*(1.f-hem)*run*(1.9f*pinch);
                q.y-=panel*side*run*FMath::SmoothStep(6.f,29.f,draw)*pinch;
                q.x+=FMath::Sign(rest.x)*panel*side*(shape-1.5f*run);
                q.z+=panel*hem*side*(.36f*shape+2.9f*ridge(pleat+20.f,15.f));
                for(int bone:{2,3,6,7})SaddleClearance(q,collision[bone],panel);
            }
        }
        // A two-handed reach turns the sleeve horizontally and takes up
        // slack across the back. Protect the exposed shoulder cap and ribs
        // even when cloth particles have passed the nearest-skin search.
        void FitReach(float grip)
        {
            const float weight=FMath::SmoothStep(.02f,.74f,grip);
            const Vec base=collision[0].a,spine=collision[1].b-base;
            const float inv=1.f/FMath::Max(1.f,spine.sq());
            const Vec back=Vec{0.f,-spine.z,spine.y}*(1.f/std::sqrt(FMath::Max(1.f,spine.y*spine.y+spine.z*spine.z)));
            for(size_t i=0;i<pt.size();++i)
            {
                const Vec rest=cut->vertices[i].p;
                const float x=FMath::Abs(rest.x);
                if(rest.z<87.f||x<4.f)continue;
                Vec& p=pt[i];
                const float along=Needlework::sat((p-base).dot(spine)*inv);
                const Vec rib=p-(base+spine*along);
                // The back panel can cut through the rib cage even with
                // lateral clearance. Project along the bind panel's normal
                // in a chest section that tilts with the reaching spine.
                const float torso=FMath::SmoothStep(87.f,100.f,rest.z)*(1.f-FMath::SmoothStep(130.f,142.f,rest.z));
                const float flank=FMath::SmoothStep(4.f,11.f,x)*(1.f-FMath::SmoothStep(22.f,31.f,x));
                const float rx=17.4f+2.7f*along,ry=13.9f+3.1f*along;
                const float nx=rest.x/rx,ny=(2.8f-rest.y)/ry;
                const Vec outward=(Vec{nx,0.f,0.f}+back*ny)*(1.f/std::sqrt(nx*nx+ny*ny));
                const float shell=std::sqrt(rx*rx*outward.x*outward.x+ry*ry*(1.f-outward.x*outward.x));
                const float pad=FMath::Clamp(shell+1.25f-rib.dot(outward),0.f,9.f);
                p=p+outward*(weight*torso*flank*pad);
                if(rest.z<109.f||x<11.f)continue;
                const Capsule& sleeve=collision[rest.x>0.f?4:8];
                const Vec axis=sleeve.b-sleeve.a,delta=p-sleeve.a;
                const float t=Needlework::sat(delta.dot(axis)/FMath::Max(1.f,axis.sq()));
                const Vec radius=delta-axis*t;
                const float len=std::sqrt(radius.sq());
                const float cap=FMath::SmoothStep(109.f,118.f,rest.z)*FMath::SmoothStep(11.f,17.f,x);
                const float lift=FMath::Clamp(9.6f-3.1f*t-len,0.f,4.9f);
                if(len>.05f)p=p+radius*(lift*weight*cap/len);
            }
        }
        void Deform(bool fitPlayer=false,float seat=0.f,float low=-1.f,const FLakeContact* reach=nullptr)
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(LakeFabric_Deform);
            const bool braced=fitPlayer&&reach&&!reach->bSeat&&(!reach->bRest||reach->bCounter||reach->bGuided)&&reach->Grip>.001f;
            if(braced&&!reach->bGuided)low=FMath::Clamp(reach->Grip*(1.f-reach->Lift),0.f,1.f);

            // Preserve the fine weave and resting folds within each simulated triangle.
            for(size_t i=0;i<pt.size();++i)
            {
                const Vertex& v=cut->vertices[i];
                for(int k=0;k<3;++k)pt[i]=pt[i]+offset[v.node[k]]*v.mix[k];
                // On the close player's 44 cm half-pattern the outer cuff
                // fans away from the arm. Gather only excess radial slack
                // around the moving upper arm, leaving the weave and folds
                // intact and the final skin projection in charge of contact.
                if(fitPlayer&&v.uv[1]<=22.f/12.f&&FMath::Abs(v.uv[0])>2.f)
                {
                    // Init appends two spine segments, then thigh, calf,
                    // upper and lower arm per side. Only use a complete rig.
                    const Capsule& arm=collision[v.uv[0]>0.f?4:8];
                    const Vec axis=arm.b-arm.a,delta=pt[i]-arm.a;
                    const float along=Needlework::sat(delta.dot(axis)/FMath::Max(1.f,axis.sq()));
                    const Vec radial=delta-axis*along;
                    const float radius=FMath::Sqrt(radial.sq());
                    const float excess=radius-(7.2f-1.35f*along);
                    if(excess>0.f)
                    {
                        const float cuff=FMath::SmoothStep(24.f,44.f,12.f*FMath::Abs(v.uv[0]));
                        pt[i]=pt[i]-radial*(cuff*FMath::Min(3.4f,.80f*excess)/radius);
                    }
                }
                normals[i]=FVector3f::ZeroVector;
            }
            if(strideLinen&&collision.size()==10)FitStride();
            else FitSkin(fitPlayer&&!braced);
            if(braced)
            {
                FitReach(reach->Grip);
                // The collar lies in the gap between the neck and upper-arm
                // contact samples. Keep its seam over the moving clavicle,
                // with a gradual falloff across both panels. At high reach
                // the upper back also travels towards the camera.
                const Vec top=collision[1].b-collision[0].a;
                const Vec along=top*(1.f/FMath::Sqrt(FMath::Max(1.f,top.sq())));
                const Vec lift=along*2.15f+Vec{0.f,-along.z,along.y}*1.05f;
                const float load=FMath::SmoothStep(.06f,.75f,reach->Grip);
                for(size_t i=0;i<pt.size();++i)
                {
                    const auto& uv=cut->vertices[i].uv;
                    const float u=12.f*FMath::Abs(uv[0]);
                    const float cap=FMath::SmoothStep(3.f,9.f,u)*(1.f-FMath::SmoothStep(15.f,25.f,u))*
                        (1.f-FMath::SmoothStep(.1f,1.04f,uv[1]));
                    pt[i]=pt[i]+lift*(cap*load);
                }
            }
            if(benchBlend>.001f&&collision.size()==10)FitBench(benchBlend);
            if(fitPlayer&&reach&&reach->bSeat)
            {
                // The knee travels through a much wider path while mounting
                // than at either end of the blend. Re-check the mixed pose.
                GatherAtSeat(FMath::SmoothStep(.2f,.91f,seat));
                if(seat<.95f)FitStride(0.f,1.f-FMath::SmoothStep(.54f,.95f,seat));
                const float coverage=FMath::SmoothStep(.025f,.23f,seat);
                // A long skirt has to be gathered before the calf can come
                // through. Route the near half over the moving thigh. This
                // happens before projecting the remaining contact points,
                // otherwise a knee that has crossed a panel stays outside.
                const float tuck=FMath::SmoothStep(.16f,.49f,seat)*(1.f-FMath::SmoothStep(.78f,.97f,seat));
                const int leg=(collision[2].a.x*reach->Flank>0)?2:6;
                const Capsule& thigh=collision[leg];
                const float sign=reach->Flank>0?1.f:-1.f;
                const Vec axis=thigh.b-thigh.a;
                const float gather=tuck*FMath::SmoothStep(9.f,32.f,sign*axis.x+8.f);
                const float inv=1.f/std::sqrt(FMath::Max(1.f,axis.x*axis.x+axis.z*axis.z));
                const Vec normal={-sign*axis.z*inv,0,sign*axis.x*inv};
                for(size_t i=0;i<pt.size();++i)
                {
                    const Vec rest=cut->vertices[i].p;
                    if(rest.z>=87.f)continue;
                    if(gather>0.f)
                    {
                        const float u=Needlework::sat((86.f-rest.z)/74.f);
                        const Vec radial={rest.x,rest.y+1.f+8.f*u*u,0};
                        const Vec n=radial*(1.f/std::sqrt(FMath::Max(.01f,radial.sq())));
                        const float out=sign*n.x;
                        const float flank=FMath::SmoothStep(-.34f,.43f,out);
                        const float pleat=FMath::SmoothStep(.02f,.42f,u);
                        const float run=FMath::SmoothStep(0.f,.94f,u);
                        const float bend=FMath::SmoothStep(.71f,1.f,u);
                        const Vec point=thigh.a+axis*run;
                        const float arc=FMath::Max(0.f,out);
                        const float length=10.8f-1.4f*run+1.2f*FMath::Sin(23.f*u+n.y*2.f);
                        // Wrap over the kneecap, leaving a short hem at the
                        // outside of the flexed joint. Keep the far leg free.
                        Vec raised=point+normal*(length*arc*(1.f-bend));
                        raised.y+=n.y*(14.5f-4.4f*run);
                        raised.x+=sign*arc*9.5f*bend;
                        raised.z-=bend*5.6f;
                        raised.z+=FMath::Min(0.f,out)*12.f*run;
                        pt[i]=pt[i]+(raised-pt[i])*(flank*gather*pleat);
                    }
                    for(int side:{2,6})
                    {
                        SaddleClearance(pt[i],collision[side],coverage);
                        SaddleClearance(pt[i],collision[side+1],coverage);
                    }
                }
            }
            else if(fitPlayer&&low>=0.f)
            {
                if(low>.03f)FitLowStance(low);
                // Constrain the blended panel too. During a rise, neither
                // endpoint alone accounts for the knee's current position.
                // A counter lean is a split stance, with one calf
                // trailing the other. Keep that panel over the shin.
                FitStride(braced&&reach->bCounter?FMath::Min(low,.33f):low);
                if(braced&&reach->bCounter)FitSplitStep(reach->StepIn);
                if(braced&&reach->bGuided)
                {
                    // The carrying gait has a long toe-off. Correct the
                    // trailing panel after the height adjustment above,
                    // against the tilted calf rather than a vertical slice.
                    const float hold=FMath::SmoothStep(.1f,.86f,reach->Grip);
                    for(int leg:{3,7})
                    {
                        Capsule shin=collision[leg];
                        const float trail=FMath::SmoothStep(3.f,19.f,shin.a.y-shin.b.y)*hold;
                        if(trail<=.001f)continue;
                        shin.r+=1.8f;shin.s+=1.15f;
                        const Vec axis=shin.b-shin.a;
                        const float inv=1.f/FMath::Max(1.f,axis.sq());
                        for(size_t i=0;i<pt.size();++i)
                        {
                            const Vec rest=cut->vertices[i].p;
                            if(rest.z>=65.f)continue;
                            Vec& point=pt[i];
                            const float t=Needlework::sat((point-shin.a).dot(axis)*inv);
                            const Vec off=point-(shin.a+axis*t);
                            const float wide=shin.r+(shin.s-shin.r)*t+1.6f;
                            if(off.sq()>=wide*wide)continue;
                            const Vec side={rest.x*.78f,rest.y+.146f*(91.f-rest.z)-2.f,0.f};
                            const Vec n=side*(1.f/std::sqrt(FMath::Max(.01f,side.sq())));
                            const float along=off.dot(n);
                            const float excess=std::sqrt(FMath::Max(0.f,wide*wide-off.sq()+along*along))-along;
                            point=point+n*(trail*FMath::Min(6.f,excess)*FMath::SmoothStep(0.f,14.f,65.f-rest.z));
                        }
                    }
                }
            }
            for(Tri t:cut->faces)
            {
                const FVector3f n=FVector3f::CrossProduct(ToUE(pt[t.b]-pt[t.a]),ToUE(pt[t.c]-pt[t.a]));
                normals[t.a]+=n;normals[t.b]+=n;normals[t.c]+=n;
            }
            for(auto& n:normals)n.Normalize();
            if(thread.wear.size()==pt.size())
            {
                for(size_t i=0;i<pt.size();++i)
                {
                    const auto& w=thread.wear[i];
                    const auto& v=cut->vertices[i];
                    float tension=satTension(v);
                    pt[i]=pt[i]+FromUE(normals[i])*(w.raise*(1.f-.38f*tension));
                    normals[i]=(normals[i]+FVector3f(w.curl*(1.f-.7f*tension),.024f*(w.grain-.5f),.05f*(w.grain-.5f))).GetSafeNormal();
                }
            }
        }
        float satTension(const Vertex& v)const
        {
            const Vec d0=offset[v.node[1]]-offset[v.node[0]],d1=offset[v.node[2]]-offset[v.node[0]];
            return Needlework::sat((d0.sq()+d1.sq())*.045f);
        }
        void Present(USkeletalMeshComponent* original,bool on)
        {
            if(auto* c=cloth.Get())
            {
                if(c->IsVisible()!=on)c->SetVisibility(on);
                if(original->IsVisible()==on)original->SetVisibility(!on);
            }
            live=on;
        }
        bool Publish(bool probe)
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(LakeFabric_Surface);
            auto* c=cloth.Get();auto* mesh=c->GetMesh();
            auto* n=mesh->Attributes()->PrimaryNormals();
            const bool reuse=fabricReady.IsValid() && fabricReady.IsReady() &&
                c->ClothLayout() && fabricTriangles.Num()==mesh->TriangleCount() && !fabricGroups.IsEmpty();
            if(reuse)fabricBounds=FAxisAlignedBox3d::Empty();
            for(int i=0;i<int(pt.size());++i)
            {
                const FVector here(ToUE(pt[i]));
                mesh->SetVertex(i,here,false);
                if(reuse)fabricBounds.Contain(here);
                n->SetElement(i,normals[i]);
            }
            int tail=int(pt.size());
            for(const auto& t:thread.tacks)
            {
                const FVector3f axis=TackNormal(t);
                const FVector here=TackPoint(t,axis);
                mesh->SetVertex(tail,here,false);
                if(reuse)fabricBounds.Contain(here);
                n->SetElement(tail++,axis);
            }
            Weave(*mesh,false);
            bool changedColors=false;
            if(FMath::Abs(moisture-appliedMoisture)>.022f||(moisture<.004f&&appliedMoisture>0)||
               FMath::Abs(thread.sweat-thread.shownSweat)>.036f)
            {
                appliedMoisture=moisture<.004f?0:moisture;
                thread.shownSweat=thread.sweat;
                auto* shades=mesh->Attributes()->PrimaryColors();
                for(int i=0;i<int(pt.size());++i)
                {
                    shades->SetElement(i,Shade(i));
                }
                changedColors=true;
            }
            TRACE_CPUPROFILER_EVENT_SCOPE(LakeFabric_Publish);
            if(reuse)
            {
                TRACE_CPUPROFILER_EVENT_SCOPE(LakeFabric_PublishFixed);
                // No triangle or material membership changes after creation.
                // UE 5.9 reads (and does not consume) the completed future.
                auto flags=EMeshRenderAttributeFlags::Positions|EMeshRenderAttributeFlags::VertexNormals;
                if(changedColors)flags|=EMeshRenderAttributeFlags::VertexColors;
                if(probe)
                {
                    const FAxisAlignedBox3d reference=mesh->GetBounds(false);
                    ensureAlwaysMsgf(reference.Min.Equals(fabricBounds.Min,.0001) && reference.Max.Equals(fabricBounds.Max,.0001),
                        TEXT("LAKE cloth bounds missed part of %s"),*kind);
                }
                c->ReplaceClothBounds(fabricBounds);
                c->FastNotifyTriangleVerticesUpdated_ApplyPrecompute(fabricTriangles,flags,fabricReady,fabricGroups,fabricBounds);
            }
            else
            {
                TRACE_CPUPROFILER_EVENT_SCOPE(LakeFabric_PublishLegacy);
                c->FastNotifyPositionsUpdated(true,changedColors,false);
            }
            return reuse;
        }
        void Retarget(USkeletalMeshComponent* body,bool probe)
        {
            if(!live||failed||!cloth.IsValid()||!IsInGameThread()||!body->IsRegistered())return;
            const auto& pose=body->GetComponentSpaceTransforms();
            if(pose.IsEmpty())return;
            Skin(pose);
            std::fill(offset.begin(),offset.end(),Vec{0,0,0});
            stale=true;
            const auto* contact=Cast<ULakeContact>(body->GetAnimInstance());
            Deform(collision.size()==10&&kind==TEXT("Clerk"),
                contact&&contact->Target.bSeat?contact->Target.SeatBlend:0.f,
                contact&&contact->Target.Stride.Grounded?contact->Target.Stride.Low:-1.f,
                contact?&contact->Target:nullptr);
            Publish(probe);
            if(probe)UE_LOG(LogTemp,Display,TEXT("LAKE linen resync %.3f"),body->GetWorld()->GetTimeSeconds());
        }
        bool Update(USkeletalMeshComponent* body,USkeletalMeshComponent* original,float now,float dt,bool probe)
        {
            if(failed||!IsInGameThread()||!body->IsRegistered()||!body->IsVisible())return false;
            const auto& pose=body->GetComponentSpaceTransforms();
            if(pose.IsEmpty())return false;
            const FTransform xf=body->GetComponentTransform();
            const FVector pos=xf.GetLocation();
            const bool player=body->GetOwner()->ActorHasTag(TEXT("LakePlayer"));
            benchBlend=seatedLinen?1.f:0.f;
            if(!player&&body->ComponentHasTag(TEXT("LakeStoryBench")))
            {
                // During the family scene the recovering actor eases from
                // the seated clip into idle before the Sit tag is removed.
                const auto* sitting=Cast<ULakeIdle>(body->GetAnimInstance());
                benchBlend=sitting&&sitting->TradeWalk?FMath::Clamp(sitting->ClothStride,0.f,1.f):1.f;
            }
            if(strideLinen)
            {
                // The street roster owns distance, visibility and the limit
                // on simultaneous walkers. No async solver or skin grid here.
                if(cloth.IsValid()&&live&&!probe)
                {
                    const bool bShown=body->WasRecentlyRendered(.16f)||cloth->WasRecentlyRendered(.16f);
                    if(!bShown)return true;
                    if(auto* pc=body->GetWorld()->GetFirstPlayerController())
                        if(pc->PlayerCameraManager&&FVector::DistSquared(pc->PlayerCameraManager->GetCameraLocation(),pos)>550.*550.)
                            if(((GFrameCounter+body->GetUniqueID())&1u)!=0u)return true;
                }
                Skin(pose);
                Deform();
                if(!cloth.IsValid())
                {
                    if(!Create(body,original)){failed=true;return false;}
                    if(probe)UE_LOG(LogTemp,Display,TEXT("TOWN stride surface %s limbs=%d vertexCount=%d"),
                        *kind,int(collision.size()),int(pt.size()));
                }
                else Publish(probe);
                Present(original,true);
                return true;
            }
            bool behindCamera=false;
            if(!player)
            {
                auto* pc=body->GetWorld()->GetFirstPlayerController();
                if(pc&&pc->PlayerCameraManager)
                {
                    // The seated elder's bent legs need the solved silhouette
                    // through the camera's third-person follow distance.
                    const double range=seatedLinen?(live?1900.:1680.):(live?875.:710.);
                    if(FVector::DistSquared(pc->PlayerCameraManager->GetCameraLocation(),pos)>range*range)
                    {
                        if(live)Present(original,false);
                        return false;
                    }
                    // Keep the cloth solver and the camera-facing silhouette at full rate.
                    // Only throttle uploads when even an outstretched sleeve is behind
                    // the eye plane. The lower cadence keeps offscreen shadows moving.
                    const auto* camera=pc->PlayerCameraManager.Get();
                    const bool bNotRendered=live&&cloth.IsValid()&&!body->WasRecentlyRendered(.16f)&&!cloth->WasRecentlyRendered(.16f);
                    behindCamera=bNotRendered||FVector::DotProduct(pos-camera->GetCameraLocation(),
                        camera->GetCameraRotation().Vector()) < -225.;
                }
            }
            bool reset=!live||last<0||now<last||now-seen>.16f||dt<=0||
                FVector::DistSquared(pos,previous.GetLocation())>65.*65.||
                previous.GetRotation().AngularDistance(xf.GetRotation())>1.25;
            seen=now;
            Skin(pose);
            // Publish deltas, not last tick's world-space vertices. Belt and
            // shoulder pins always follow this frame's actual skeleton.
            if(reset)stale=true;
            if(step.IsValid()&&step.IsReady())
            {
                step.Get();step=TFuture<void>();
                if(!stale)
                {
                    ++received;
                    lastRate=0;
                    for(size_t i=0;i<guide.size();++i)
                    {
                        offset[i]=sim->x[i]-sim->prior[i];
                        if(probe)lastRate+=sim->speed[i].sq();
                    }
                    if(probe)
                    {
                        panelHits+=sim->self.contacts;pairHits+=sim->self.pointPairs;
                        throughHits+=sim->self.crossings;maxDepth=FMath::Max(maxDepth,sim->self.deepest);
                    }
                }
            }
            if(stale)
            {
                reset=true;
                std::fill(offset.begin(),offset.end(),Vec{0,0,0});
                lastRate=0;
            }
            const float elapsed=reset?dt:FMath::Clamp(now-last,.0001f,.12f);
            const FVector vel=reset?FVector::ZeroVector:(pos-previous.GetLocation())/elapsed;
            const FVector accel=reset?FVector::ZeroVector:((vel-velocity)/elapsed).GetClampedToMaxSize(1700.);
            const float breeze=41.f+32.f*FMath::Sin(now*1.47f+float(pos.X*.002))+20.f*FMath::Sin(now*2.73f+float(pos.Y*.005));
            const float front=LakeCraft::Rain(body->GetWorld());
            if(front>.001f&&now>=shelterTime)
            {
                shelterTime=now+.43f;
                const FVector above=body->GetComponentLocation()+FVector(0,0,164);
                sheltered=body->GetWorld()->LineTraceTestByChannel(above,above+FVector(0,0,1200),ECC_Visibility,
                    FCollisionQueryParams(NAME_None,false,body->GetOwner()));
            }
            const float saturation=sheltered?0.f:front;
            moisture=FMath::FInterpTo(moisture,saturation,dt,saturation>moisture?.55f:.038f);
            const float exertion=reset?thread.sweat:FMath::Clamp(float(vel.Size2D())/360.f,0.f,1.f);
            thread.sweat=FMath::FInterpTo(thread.sweat,exertion,dt,exertion>thread.sweat?.22f:.026f);
            const FVector air=(FVector(.63*breeze,.8*breeze,0)-vel*1.05)*(1.-moisture*.30);
            auto local=[&xf](FVector v){return FromUE(xf.InverseTransformVectorNoScale(v));};
            if(!step.IsValid()&&(reset||now>last))
            {
                const FQuat4f rot(reset?FQuat::Identity:xf.GetRotation().Inverse()*previous.GetRotation());
                const Vec gravity=local(FVector(0,0,-980)-accel*.73),wind=local(air);
                step=Async(EAsyncExecution::ThreadPool,
                    [state=sim,pattern=cut,targets=guide,caps=collision,rot,gravity,wind,elapsed,reset]()
                {
                    auto& d=*state;
                    if(!reset)
                    {
                        for(size_t i=0;i<targets.size();++i)
                        {
                            d.x[i]=FromUE(rot.RotateVector(ToUE(d.x[i])));
                            d.speed[i]=FromUE(rot.RotateVector(ToUE(d.speed[i])));
                            d.prior[i]=FromUE(rot.RotateVector(ToUE(d.prior[i])));
                        }
                        for(auto& c:d.prevCaps)
                        {
                            c.a=FromUE(rot.RotateVector(ToUE(c.a)));c.b=FromUE(rot.RotateVector(ToUE(c.b)));
                        }
                    }
                    d.Step(pattern->pins,pattern->links,targets,caps,gravity,wind,elapsed,reset);
                });
                stale=false;++submitted;
                previous=xf;velocity=vel;last=now;
            }
            else ++skipped;
            if(behindCamera && wasBehindCamera && !reset && !probe && live && cloth.IsValid() &&
               now>=lastBehindUpload && now-lastBehindUpload<.08333f)
                return true;
            wasBehindCamera=behindCamera;
            lastBehindUpload=now;
            const auto* contact=Cast<ULakeContact>(body->GetAnimInstance());
            if(!player&&contact&&contact->Target.bGuided)benchBlend=FMath::Max(benchBlend,
                FMath::SmoothStep(.23f,.71f,contact->Target.Stride.Low));
            Deform(player&&collision.size()==10&&kind==TEXT("Clerk"),
                contact&&contact->Target.bSeat?contact->Target.SeatBlend:0.f,
                contact&&contact->Target.Stride.Grounded?contact->Target.Stride.Low:-1.f,
                contact?&contact->Target:nullptr);
            if(!cloth.IsValid())
            {
                if(!Create(body,original)){failed=true;UE_LOG(LogTemp,Warning,TEXT("LAKE fabric topology rejected %s"),*kind);return false;}
            }
            else Publish(probe);
            Present(original,true);
            if(probe&&now>=reportAt)
            {
                reportAt=now+.46f;
                UE_LOG(LogTemp,Display,TEXT("LAKE folds id=%u kind=%s player=%d panels=%d projected=%u pairs=%u crosses=%u maxDepth=%.4f"),
                    body->GetUniqueID(),*kind,int(player),int(cut->panels.size()),panelHits,pairHits,throughHits,maxDepth);
                panelHits=pairHits=throughHits=0;maxDepth=0;
                float maximum=0,drift=0,rms=0,rate=lastRate;
                for(size_t i=0;i<offset.size();++i)
                {
                    const float q=offset[i].sq();
                    maximum=FMath::Max(maximum,q);rms+=q;
                    if(cut->pins[i].move==0)drift=FMath::Max(drift,q);
                }
                UE_LOG(LogTemp,Display,TEXT("LAKE fabric id=%u kind=%s player=%d time=%.3f nodes=%d rms=%.4f peak=%.4f pinned=%.6f speed=%.3f reset=%d jobs=%u done=%u held=%u"),
                    body->GetUniqueID(),*kind,int(player),now,int(guide.size()),FMath::Sqrt(rms/guide.size()),FMath::Sqrt(maximum),FMath::Sqrt(drift),FMath::Sqrt(rate/guide.size()),int(reset),submitted,received,skipped);
            }
            return true;
        }
    };
}
