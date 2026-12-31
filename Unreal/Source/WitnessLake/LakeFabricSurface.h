#pragma once

#include "CoreMinimal.h"
#include "Components/DynamicMeshComponent.h"
#include "LakeFabricSurface.generated.h"

// Every update replaces ALL vertices, including seams. ApplyPrecompute normally
// expands the previous box for a partial update. Reset it to this frame's exact
// extent so a stretched sleeve cannot enlarge the resident's shadow indefinitely.
UCLASS(Transient)
class ULakeFabricSurface final : public UDynamicMeshComponent
{
    GENERATED_BODY()
public:
    explicit ULakeFabricSurface(const FObjectInitializer& Init) : Super(Init) {}
    void ReplaceClothBounds(const UE::Geometry::FAxisAlignedBox3d& Box) { LocalBounds=Box; }
    const FMeshRenderDecomposition* ClothLayout() const { return Decomposition.Get(); }
#if !UE_BUILD_SHIPPING
    const UE::Geometry::FAxisAlignedBox3d& ClothBounds() const { return LocalBounds; }
#endif
};
