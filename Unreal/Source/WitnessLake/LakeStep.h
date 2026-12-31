#pragma once
#include "../Witness/ResidentTurn.h"

// Finish the supporting step before moving across the new heading.
inline double LakeStepScale(double RelativeYaw)
{
    const double Off=std::abs(FResidentTurn::Wrap(RelativeYaw));
    return 1.-FResidentTurn::Ramp((Off-.22)/.84);
}
