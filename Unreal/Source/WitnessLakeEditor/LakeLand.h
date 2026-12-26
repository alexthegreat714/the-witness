#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LakeLand.generated.h"

/** One layer of a person: his body, his face, a garment, or hair that hangs from his head. */
USTRUCT(BlueprintType)
struct FLakePiece
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadWrite,Category="Lake") TObjectPtr<class USkeletalMesh> Skin;
    UPROPERTY(BlueprintReadWrite,Category="Lake") TObjectPtr<class UStaticMesh> Still;
    UPROPERTY(BlueprintReadWrite,Category="Lake") int32 Level=0;
    /** Which of the person's materials each of the layer's own takes. Below zero leaves that part out. */
    UPROPERTY(BlueprintReadWrite,Category="Lake") TArray<int32> Slots;
    /** Skin that moves with bones named like these is under cloth, and left out. */
    UPROPERTY(BlueprintReadWrite,Category="Lake") TArray<FString> Covered;
};

UCLASS()
class ULakeLand : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    /** Make a landscape from raw 16-bit heights. Unreal's own import only runs from its editor window. */
    UFUNCTION(BlueprintCallable,Category="Lake")
    static AActor* Make(UObject* World,const FString& Heights,FIntPoint Components,int32 Sections,FVector Place,FVector Scale,
        class UMaterialInterface* Material,bool bWalkable);

    /** Make a static mesh from a file of points, and give it plain boxes to stand on and bump into. */
    UFUNCTION(BlueprintCallable,Category="Lake")
    static class UStaticMesh* MakeMesh(const FString& AssetPath,const FString& File,const TArray<class UMaterialInterface*>& Materials,
        const TArray<FBox>& Blocks,bool bNanite);

    /** Have the graphics card shade this cloth from its folds as they are, not from stored directions. */
    UFUNCTION(BlueprintCallable,Category="Lake")
    static bool ShadeFolds(class USkeletalMesh* Mesh);

    /** Put all of a person's layers into one mesh, which a crowd can share. Mesh is a copy of his body. */
    UFUNCTION(BlueprintCallable,Category="Lake")
    static int32 JoinPerson(class USkeletalMesh* Mesh,const TArray<FLakePiece>& Pieces,const TArray<class UMaterialInterface*>& Materials);
};
