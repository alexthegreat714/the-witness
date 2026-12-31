#pragma once
#include <vector>

// Per-face state, updated on the game thread. Only the resulting curves
// cross to FLakeFaceProxy. Keep capacity between successive lines.
struct FLakeSpeechPose
{
    float Open=0,Round=0,Press=0,Stretch=0,Bite=0;
};

struct FLakeSpeechCue
{
    float Center;
    FLakeSpeechPose Pose;
};

struct FLakeSpeechTrack
{
    std::vector<FLakeSpeechCue> Cues;
    int Line=-1,Take=-1;
    bool Question=false;
};
