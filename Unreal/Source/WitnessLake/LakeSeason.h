#pragma once
#include "CoreMinimal.h"

/** Spring in Act 1 and the dry summer in Act 2: how the hills, the grass and the weeds look. The trees, the reeds and the water's edge stay green. */
class FLakeSeason
{
public:
    void Tick(UWorld& World,float Dt);
    bool Summer() const {return Set>0;}
private:
    float Look=0,Set=0;
};
