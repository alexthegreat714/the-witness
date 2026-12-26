#include "LakeLand.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "LandscapeProxy.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/BodySetup.h"
#include "Modules/ModuleManager.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkeletalMeshModel.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "SkeletalMeshAttributes.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"
#include "UObject/Package.h"
IMPLEMENT_MODULE(FDefaultModuleImpl,WitnessLakeEditor);

AActor* ULakeLand::Make(UObject* Context,const FString& Heights,FIntPoint Components,int32 Sections,FVector Place,FVector Scale,UMaterialInterface* Material,bool bWalkable)
{
    UWorld* World=Context?Context->GetWorld():nullptr;
    TArray<uint8> Bytes;
    const int32 Quads=63,X=Components.X*Sections*Quads+1,Y=Components.Y*Sections*Quads+1;
    if(!World||!FFileHelper::LoadFileToArray(Bytes,*Heights)||Bytes.Num()!=X*Y*2)
    {
        UE_LOG(LogTemp,Error,TEXT("LAKE %s: expected %d x %d heights, got %d bytes"),*Heights,X,Y,Bytes.Num());
        return nullptr;
    }
    TArray<uint16> Data;Data.SetNumUninitialized(X*Y);FMemory::Memcpy(Data.GetData(),Bytes.GetData(),Bytes.Num());
    TMap<FGuid,TArray<uint16>> Layers;Layers.Add(FGuid(),MoveTemp(Data));
    TMap<FGuid,TArray<FLandscapeImportLayerInfo>> Paint;Paint.Add(FGuid(),{});
    ALandscape* Land=World->SpawnActor<ALandscape>(Place,FRotator::ZeroRotator);
    Land->LandscapeMaterial=Material;
    Land->SetActorRelativeScale3D(Scale);
    if(!bWalkable)Land->BodyInstance.SetCollisionProfileName(TEXT("NoCollision"));
    Land->Import(FGuid::NewGuid(),0,0,X-1,Y-1,Sections,Quads,Layers,nullptr,Paint,ELandscapeImportAlphamapType::Additive,TArrayView<const FLandscapeLayer>());
    if(ULandscapeInfo* Info=Land->GetLandscapeInfo())Info->UpdateLayerInfoMap(Land);
    return Land;
}

UStaticMesh* ULakeLand::MakeMesh(const FString& AssetPath,const FString& File,const TArray<UMaterialInterface*>& Materials,const TArray<FBox>& Blocks,bool bNanite)
{
    // Corner and triangle counts, then per corner: place, direction, texture place, colour; then three corners and a material per triangle.
    struct FCorner{FVector3f P,N;FVector2f T;FVector4f C;};
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.Num()<8)return nullptr;
    const int32 Corners=reinterpret_cast<int32*>(Bytes.GetData())[0],Tris=reinterpret_cast<int32*>(Bytes.GetData())[1];
    if(Bytes.Num()!=8+int64(Corners)*sizeof(FCorner)+int64(Tris)*16)return nullptr;
    const FCorner* From=reinterpret_cast<FCorner*>(Bytes.GetData()+8);
    const int32* Tri=reinterpret_cast<const int32*>(From+Corners);
    UPackage* Package=CreatePackage(*AssetPath);Package->FullyLoad();
    const FName Name(*FPackageName::GetShortName(AssetPath));
    UStaticMesh* Mesh=FindObject<UStaticMesh>(Package,*Name.ToString());
    if(!Mesh)Mesh=NewObject<UStaticMesh>(Package,Name,RF_Public|RF_Standalone);
    Mesh->Modify();Mesh->SetNumSourceModels(1);
    Mesh->GetStaticMaterials().Reset();
    for(int32 I=0;I<Materials.Num();++I)Mesh->GetStaticMaterials().Add(FStaticMaterial(Materials[I],*FString::Printf(TEXT("M%d"),I),*FString::Printf(TEXT("M%d"),I)));
    FMeshDescription D;FStaticMeshAttributes A(D);A.Register();
    auto Place=A.GetVertexPositions();auto Dir=A.GetVertexInstanceNormals();auto Tex=A.GetVertexInstanceUVs();auto Paint=A.GetVertexInstanceColors();
    auto Slot=A.GetPolygonGroupMaterialSlotNames();
    D.ReserveNewVertices(Corners);D.ReserveNewVertexInstances(Corners);D.ReserveNewTriangles(Tris);
    for(int32 I=0;I<Materials.Num();++I)Slot[D.CreatePolygonGroup()]=*FString::Printf(TEXT("M%d"),I);
    for(int32 I=0;I<Corners;++I)
    {
        const FVertexID V=D.CreateVertex();Place[V]=From[I].P;
        const FVertexInstanceID W=D.CreateVertexInstance(V);
        Dir[W]=From[I].N;Tex.Set(W,0,From[I].T);Paint[W]=From[I].C;
    }
    for(int32 I=0;I<Tris;++I)
        D.CreateTriangle(FPolygonGroupID(Tri[I*4+3]),{FVertexInstanceID(Tri[I*4]),FVertexInstanceID(Tri[I*4+1]),FVertexInstanceID(Tri[I*4+2])});
    Mesh->CreateMeshDescription(0,MoveTemp(D));Mesh->CommitMeshDescription(0);
    FMeshBuildSettings& B=Mesh->GetSourceModel(0).BuildSettings;
    B.bRecomputeNormals=false;B.bRecomputeTangents=true;B.bUseMikkTSpace=false;B.bRemoveDegenerates=true;B.bGenerateLightmapUVs=false;B.DistanceFieldResolutionScale=1;
    FMeshNaniteSettings N=Mesh->GetNaniteSettings();N.bEnabled=bNanite;Mesh->SetNaniteSettings(N);
    Mesh->CreateBodySetup();UBodySetup* Body=Mesh->GetBodySetup();
    Body->RemoveSimpleCollision();Body->CollisionTraceFlag=CTF_UseSimpleAsComplex;
    for(const FBox& X:Blocks)
    {
        FKBoxElem E;E.Center=X.GetCenter();E.X=X.GetSize().X;E.Y=X.GetSize().Y;E.Z=X.GetSize().Z;Body->AggGeom.BoxElems.Add(E);
    }
    Body->InvalidatePhysicsData();Body->CreatePhysicsMeshes();
    Mesh->PostEditChange();Mesh->MarkPackageDirty();
    return Mesh;
}

bool ULakeLand::ShadeFolds(USkeletalMesh* Mesh)
{
    if(!Mesh || !Mesh->GetImportedModel())return false;
    Mesh->Modify();
    for(FSkeletalMeshLODModel& LOD:Mesh->GetImportedModel()->LODModels)
        for(FSkelMeshSection& Part:LOD.Sections)
        {
            Part.bRecomputeTangent=true;
            LOD.UserSectionsData.FindOrAdd(Part.OriginalDataSectionIndex).bRecomputeTangent=true;
        }
    Mesh->PostEditChange();
    Mesh->MarkPackageDirty();
    for(const FSkeletalMeshLODModel& LOD:Mesh->GetImportedModel()->LODModels)
        for(const FSkelMeshSection& Part:LOD.Sections)if(!Part.bRecomputeTangent)return false;
    return true;
}
int32 ULakeLand::JoinPerson(USkeletalMesh* Mesh,const TArray<FLakePiece>& Pieces,const TArray<UMaterialInterface*>& Materials)
{
    if(!Mesh)return 0;
    const FReferenceSkeleton& Bones=Mesh->GetRefSkeleton();
    FMeshDescription Whole;FSkeletalMeshAttributes Out(Whole);Out.Register();
    TVertexAttributesRef<FVector3f> Points=Out.GetVertexPositions();
    TVertexInstanceAttributesRef<FVector3f> Normals=Out.GetVertexInstanceNormals(),Tangents=Out.GetVertexInstanceTangents();
    TVertexInstanceAttributesRef<float> Signs=Out.GetVertexInstanceBinormalSigns();
    TVertexInstanceAttributesRef<FVector2f> UVs=Out.GetVertexInstanceUVs();
    UVs.SetNumChannels(2); // The second carries the wear and dust: a crowd mesh loses its painted colours when built
    FSkinWeightsVertexAttributesRef Weights=Out.GetVertexSkinWeights();
    TArray<FPolygonGroupID> Groups;
    for(int32 I=0;I<Materials.Num();++I){Groups.Add(Whole.CreatePolygonGroup());Out.GetPolygonGroupMaterialSlotNames()[Groups[I]]=*FString::Printf(TEXT("Part%d"),I);}
    const int32 Head=Bones.FindBoneIndex(TEXT("head"));
    for(const FLakePiece& Piece:Pieces)
    {
        const FSkeletalMeshLODRenderData* Soft=Piece.Skin&&Piece.Skin->GetResourceForRendering()?&Piece.Skin->GetResourceForRendering()->LODRenderData[Piece.Level]:nullptr;
        const FStaticMeshLODResources* Hard=Piece.Still&&Piece.Still->GetRenderData()?&Piece.Still->GetRenderData()->LODResources[0]:nullptr;
        if(!Soft&&!Hard){UE_LOG(LogTemp,Error,TEXT("LAKE a layer of %s has nothing in it"),*Mesh->GetName());return 0;}
        const FStaticMeshVertexBuffers& Data=Soft?Soft->StaticVertexBuffers:Hard->VertexBuffers;
        const int32 Count=Data.PositionVertexBuffer.GetNumVertices();
        TArray<uint32> Index;if(Soft)Soft->MultiSizeIndexContainer.GetIndexBuffer(Index);else Hard->IndexBuffer.GetCopy(Index);
        TArray<int32> Lead;Lead.Init(Head,Count);
        TArray<TArray<UE::AnimationCore::FBoneWeight>> Held;Held.SetNum(Count);
        if(Soft)
        {
            // A face has bones of its own. Each goes with the nearest one above it that the body has too.
            const FReferenceSkeleton& Theirs=Piece.Skin->GetRefSkeleton();TArray<int32> Ours;
            for(int32 B=0;B<Theirs.GetRawBoneNum();++B)
            {
                int32 Up=B,Found=INDEX_NONE;
                while(Up!=INDEX_NONE&&(Found=Bones.FindBoneIndex(Theirs.GetBoneName(Up)))==INDEX_NONE)Up=Theirs.GetParentIndex(Up);
                Ours.Add(FMath::Max(Found,0));
            }
            const FSkinWeightVertexBuffer& Skin=Soft->SkinWeightVertexBuffer;
            for(const FSkelMeshRenderSection& Part:Soft->RenderSections)for(uint32 V=Part.BaseVertexIndex;V<Part.BaseVertexIndex+Part.NumVertices;++V)
            {
                TMap<int32,float> Sum;
                for(uint32 K=0;K<Skin.GetMaxBoneInfluences();++K)if(const uint16 W=Skin.GetBoneWeight(V,K))Sum.FindOrAdd(Ours[Part.BoneMap[Skin.GetBoneIndex(V,K)]])+=W/65535.f;
                float Most=0;for(const TPair<int32,float>& P:Sum){Held[V].Emplace(FBoneIndexType(P.Key),P.Value);if(P.Value>Most){Most=P.Value;Lead[V]=P.Key;}}
            }
        }
        else for(TArray<UE::AnimationCore::FBoneWeight>& W:Held)W.Emplace(FBoneIndexType(Head),1.f);
        TArray<bool> Under;for(int32 V=0;V<Count;++V){const FString Bone=Bones.GetBoneName(Lead[V]).ToString();Under.Add(Piece.Covered.ContainsByPredicate([&](const FString& C){return Bone.StartsWith(C);}));}
        TMap<uint32,FVertexID> Made;int32 Laid=0;
        const auto Part=[&](int32 First,int32 Triangles,int32 Material)
        {
            const int32 Slot=Piece.Slots.IsValidIndex(Material)?Piece.Slots[Material]:-1;if(!Groups.IsValidIndex(Slot))return;
            for(int32 T=0;T<Triangles;++T)
            {
                const uint32 Corner[3]={Index[First+T*3],Index[First+T*3+1],Index[First+T*3+2]};
                if(Under[Corner[0]]&&Under[Corner[1]]&&Under[Corner[2]])continue;
                TArray<FVertexInstanceID> Ends;FVertexID Same[3];
                for(int32 K=0;K<3;++K)
                {
                    const uint32 V=Corner[K];FVertexID* Have=Made.Find(V);
                    if(!Have){const FVertexID N=Whole.CreateVertex();Points[N]=Data.PositionVertexBuffer.VertexPosition(V);Weights.Set(N,Held[V]);Have=&Made.Add(V,N);}
                    Same[K]=*Have;
                }
                if(Same[0]==Same[1]||Same[1]==Same[2]||Same[0]==Same[2])continue;
                for(int32 K=0;K<3;++K)
                {
                    const uint32 V=Corner[K];const FVertexInstanceID N=Whole.CreateVertexInstance(Same[K]);Ends.Add(N);
                    const FVector4f Z=Data.StaticMeshVertexBuffer.VertexTangentZ(V);Normals[N]=FVector3f(Z);Tangents[N]=FVector3f(Data.StaticMeshVertexBuffer.VertexTangentX(V));Signs[N]=Z.W;
                    UVs.Set(N,0,Data.StaticMeshVertexBuffer.GetVertexUV(V,0));
                    const FColor Worn=Data.ColorVertexBuffer.GetNumVertices()>V?Data.ColorVertexBuffer.VertexColor(V):FColor::Black;UVs.Set(N,1,FVector2f(Worn.R/255.f,Worn.G/255.f));
                }
                Whole.CreatePolygon(Groups[Slot],Ends);++Laid;
            }
        };
        if(Soft)for(int32 S=0;S<Soft->RenderSections.Num();++S)
        {
            const FSkelMeshRenderSection& P=Soft->RenderSections[S];const TArray<int32>& Map=Piece.Skin->GetLODInfo(Piece.Level)->LODMaterialMap;
            Part(P.BaseIndex,P.NumTriangles,Map.IsValidIndex(S)&&Map[S]!=INDEX_NONE?Map[S]:P.MaterialIndex);
        }
        else for(const FStaticMeshSection& P:Hard->Sections)Part(P.FirstIndex,P.NumTriangles,P.MaterialIndex);
        UE_LOG(LogTemp,Display,TEXT("LAKE %s takes %d triangles from %s"),*Mesh->GetName(),Laid,Soft?*Piece.Skin->GetName():*Piece.Still->GetName());
    }
    Mesh->PreEditChange(nullptr);
    TArray<FSkeletalMaterial> Look;for(int32 I=0;I<Materials.Num();++I){FSkeletalMaterial& M=Look.Emplace_GetRef(Materials[I]);M.MaterialSlotName=M.ImportedMaterialSlotName=*FString::Printf(TEXT("Part%d"),I);}
    Mesh->SetMaterials(Look);
    while(Mesh->GetLODNum()>1){Mesh->RemoveLODInfo(Mesh->GetLODNum()-1);Mesh->GetImportedModel()->LODModels.RemoveAt(Mesh->GetImportedModel()->LODModels.Num()-1);}
    FSkeletalMeshLODInfo* Level=Mesh->GetLODInfo(0);Level->LODMaterialMap.Reset();Level->BuildSettings.bRecomputeNormals=Level->BuildSettings.bRecomputeTangents=false;Level->BuildSettings.bOptimizeForInstancing=true;
    Level->BonesToRemove.Reset();Mesh->UnregisterAllMorphTarget();
    const int32 All=Whole.Triangles().Num();
    Mesh->CreateMeshDescription(0,MoveTemp(Whole));Mesh->CommitMeshDescription(0);
    FMeshNaniteSettings Fine=Mesh->GetNaniteSettings();Fine.bEnabled=true;Mesh->SetNaniteSettings(Fine);
    Mesh->PostEditChange();Mesh->MarkPackageDirty();
    return All;
}
