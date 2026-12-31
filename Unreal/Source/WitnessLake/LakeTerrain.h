#pragma once

#include "LandscapeProxy.h"

// The one-metre height grid and the coarse, non-playable backdrop overlap.
// Both return a height even when the backdrop has no collision. Package load
// order changes after a bake, so never use the first landscape as the floor.
inline bool IsLakePlaySurface(const ALandscapeProxy& Land)
{
    const FVector Scale=Land.GetActorScale3D();
    return FMath::IsNearlyEqual(Scale.X,100.,.5) && FMath::IsNearlyEqual(Scale.Y,100.,.5);
}
