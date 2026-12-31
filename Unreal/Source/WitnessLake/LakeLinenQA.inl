// Development only. Exercise both component paths on the same post-solver
// surface in a disposable headless game. No player components are modified.
#include "Misc/ScopeExit.h"
namespace LakeFabric
{
    static bool CheckCut(AActor* owner,const TCHAR* name,bool guarded)
    {
        USkeletalMeshComponent* anchor=NewObject<USkeletalMeshComponent>(owner);
        anchor->SetCanEverAffectNavigation(false);
        anchor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        anchor->RegisterComponent();
        if(guarded)anchor->ComponentTags.Add(FName(FCString::Strcmp(name,TEXT("Clerk"))==0?TEXT("LakeFishGuard"):TEXT("LakeClayGuard")));
        Garment trial,stock;
        ON_SCOPE_EXIT
        {
            if(trial.cloth.IsValid())trial.cloth->DestroyComponent();
            if(stock.cloth.IsValid())stock.cloth->DestroyComponent();
            anchor->DestroyComponent();
        };
        trial.kind=stock.kind=name;
        trial.cut=stock.cut=MakeShared<Pattern>();
        if(!trial.cut->Read(name))return false;
        auto& cut=*trial.cut;
        trial.sim->self.Enable(int(cut.pins.size()),cut.links,cut.panels);
        trial.bind.resize(cut.skeleton.size());
        for(auto& b:trial.bind)b.matrix=FMatrix44f::Identity;
        trial.AllocateSurface();
        auto rest=[&]()
        {
            for(size_t i=0;i<cut.vertices.size();++i)trial.pt[i]=cut.vertices[i].p;
            for(size_t i=0;i<cut.pins.size();++i)trial.guide[i]=trial.pt[cut.pins[i].vertex];
        };
        rest();
        trial.Deform();
        stock.pt=trial.pt;stock.normals=trial.normals;
        if(!trial.Create(anchor,anchor)||!stock.Create(anchor,anchor,false))return false;
        auto* fast=trial.cloth.Get();
        auto* slow=stock.cloth.Get();
        const auto* layout=fast->ClothLayout();
        if(!layout||slow->ClothLayout()||layout->Num()<2||trial.fabricGroups.IsEmpty())return false;
        auto* a=fast->GetMesh();
        auto* b=slow->GetMesh();
        if(a->TriangleCount()!=b->TriangleCount()||a->VertexCount()!=b->VertexCount())return false;
        auto* x=a->Attributes();
        auto* y=b->Attributes();
        int faces=0;
        for(int slot=0;slot<layout->Num();++slot)
        {
            const auto& portion=layout->GetGroup(slot);
            if(trial.fabricGroups.Contains(slot)!=!portion.Triangles.IsEmpty())return false;
            for(int id:portion.Triangles)
            {
                const int matId=x->GetMaterialID()->GetValue(id);
                if(layout->GetGroupForTriangle(id)!=slot||portion.Material!=fast->GetMaterial(matId)||
                   matId!=y->GetMaterialID()->GetValue(id)||a->GetTriangle(id)!=b->GetTriangle(id))return false;
                ++faces;
            }
        }
        if(faces!=a->TriangleCount())return false;
        const int count=a->VertexCount();
        int wet=0,shrunk=0;
        constexpr int frames=12;
        double previousMin=0.;
        for(int frame=0;frame<frames;++frame)
        {
            rest();
            trial.sim->Step(cut.pins,cut.links,trial.guide,trial.collision,{0,0,-980},
                {float(55*frame),60,0},1.f/30,frame==0);
            for(size_t j=0;j<trial.offset.size();++j)trial.offset[j]=trial.sim->x[j]-trial.sim->prior[j];
            trial.Deform();
            // Stretch and release in local space to expose stale or cumulative bounds.
            if(frame%2==0)for(auto& p:trial.pt)p.x*=1.25f;
            stock.pt=trial.pt;stock.normals=trial.normals;
            stock.moisture=trial.moisture=frame>=3&&frame<9?.85f:0.f;
            if(!trial.Publish(true)||stock.Publish(false))return false;
            const auto box=b->GetBounds(false);
            const auto& local=fast->ClothBounds();
            if(!box.Min.Equals(trial.fabricBounds.Min,.00001)||!box.Max.Equals(trial.fabricBounds.Max,.00001)||
               !box.Min.Equals(local.Min,.00001)||!box.Max.Equals(local.Max,.00001))return false;
            if(frame%2&&box.Min.X>previousMin+1)++shrunk;
            previousMin=box.Min.X;
            for(int i=0;i<count;++i)
            {
                if(a->GetVertex(i).ContainsNaN()||a->GetVertex(i)!=b->GetVertex(i)||
                   x->PrimaryNormals()->GetElement(i)!=y->PrimaryNormals()->GetElement(i)||
                   x->PrimaryTangents()->GetElement(i)!=y->PrimaryTangents()->GetElement(i)||
                   x->PrimaryBiTangents()->GetElement(i)!=y->PrimaryBiTangents()->GetElement(i)||
                   x->PrimaryColors()->GetElement(i)!=y->PrimaryColors()->GetElement(i)||
                   x->PrimaryUV()->GetElement(i)!=y->PrimaryUV()->GetElement(i))return false;
                if(i>=int(trial.pt.size()))
                {
                    const auto& tack=trial.thread.tacks[i-trial.pt.size()];
                    if(!trial.TackNormal(tack).Equals(x->PrimaryNormals()->GetElement(i),.00001f))return false;
                }
                else if(frame==3&&x->PrimaryColors()->GetElement(i).X>trial.thread.wear[i].stripe+.001f)++wet;
            }
        }
        if(!wet||shrunk!=frames/2||trial.appliedMoisture!=0)return false;
        UE_LOG(LogTemp,Display,TEXT("LINEN pass %s apron=%d vertices=%d faces=%d groups=%d frames=%d wet=%d release=%d"),
            name,int(guarded),count,faces,trial.fabricGroups.Num(),frames,wet,shrunk);
        return true;
    }

    static void CheckLinen(UWorld* world)
    {
        static bool done=false;
        if(done||FApp::CanEverRender())return;
        done=true;
        auto* owner=world->SpawnActor<AActor>();
        if(!owner){UE_LOG(LogTemp,Error,TEXT("LINEN no test actor"));return;}
        for(const auto* name:{TEXT("Clerk"),TEXT("Cook"),TEXT("Miriam"),TEXT("Salter"),TEXT("Widow")})
        {
            const bool apron=FCString::Strcmp(name,TEXT("Salter"))&&FCString::Strcmp(name,TEXT("Widow"));
            if(!CheckCut(owner,name,false)||(apron&&!CheckCut(owner,name,true)))
                UE_LOG(LogTemp,Error,TEXT("LINEN mismatch %s"),name);
        }
        owner->Destroy();
    }
}
