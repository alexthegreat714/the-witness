#pragma once
#include "LakeFabricSolve.inl"

namespace LakeFabric
{
    // The live thigh and shin capsules already include the current mounting
    // step, bank and gait. Each side of the panel hangs from its own knee.
    // Preserve continuity at the front seam and allow the central fold to
    // settle between the legs. Distances are centimetres in garment space.
    inline Vec SaddleFold(Vec drape,Vec radial,float u,float slack,
                          const Capsule& left,const Capsule& right)
    {
        const auto smooth=[](float a,float b,float x)
        {
            const float t=std::clamp((x-a)/(b-a),0.f,1.f);
            return t*t*(3.f-2.f*t);
        };
        const float side=smooth(-.42f,.42f,radial.x);
        const float outer=smooth(.54f,.92f,std::abs(radial.x));
        const float front=smooth(-.32f,.58f,radial.y);
        const float panel=smooth(.05f,.53f,u);
        const float hem=smooth(.52f,1.f,u);
        const Vec knee=right.b+(left.b-right.b)*side;
        const Vec shift=knee-(right.b+left.b)*.5f;
        // Vary the hanging length along each bias, with a longer rear
        // skirt and a leading edge gathered away from the shin.
        drape.z+=panel*(shift.z*.82f-outer*2.2f+front*1.4f)
                +hem*(6.f*radial.y-3.2f+1.85f*radial.x+slack*.45f);
        drape.y+=panel*shift.y*.77f;
        const float seam=1.f-smooth(.02f,.46f,std::abs(radial.x));
        drape.y-=seam*front*panel*(3.6f+hem);
        drape.z-=seam*front*panel*2.8f;
        // Gather diagonal compression folds where the knee bends. These
        // travel with the fabric, with no independent animation timer.
        const float crease=u+.24f*radial.y-.058f*radial.x;
        const float ridge=1.f-smooth(.0f,.085f,std::abs(crease-.42f));
        const float trough=1.f-smooth(.0f,.075f,std::abs(crease-.53f));
        const float roll=(1.35f*ridge-1.12f*trough)*outer*panel;
        drape.x+=radial.x*(roll+hem*slack*.48f);
        drape.y+=radial.y*roll;
        return drape;
    }
    // Last projection after blending into/out of a walking stance. Resolve
    // only the nearby leg surface rather than inflating the whole panel.
    inline void SaddleClearance(Vec& p,const Capsule& bone,float strength)
    {
        const Vec axis=bone.b-bone.a;
        const float t=std::clamp((p-bone.a).dot(axis)/std::max(1.f,axis.sq()),0.f,1.f);
        const Vec delta=p-(bone.a+axis*t);
        const float r=bone.r+(bone.s-bone.r)*t+1.45f;
        const float q=delta.sq();
        if(q<r*r&&q>.0001f)p=p+delta*((r/std::sqrt(q)-1.f)*strength);
    }
}
