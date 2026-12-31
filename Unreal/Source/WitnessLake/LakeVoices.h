#pragma once
#include "CoreMinimal.h"
class ATownDay;
struct FDweller;
class USkeletalMeshComponent;
namespace LakeVoices
{
    void Say(ATownDay* Scene,const FDweller& Seller,const FString& Caption);
    float JawAt(USkeletalMeshComponent* Body);
}
