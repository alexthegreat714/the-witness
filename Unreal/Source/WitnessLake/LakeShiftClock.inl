#pragma once

class ALakeMission;
namespace LakeShiftClock
{
    // The journal reads the active scene. Story->LastHour tracks the departure
    // separately so the town knows when an overnight job costs a day.
    void Set(const ALakeMission& Mission, float Hour);
    const TCHAR* BasketNote(const ALakeMission& Mission);
}
