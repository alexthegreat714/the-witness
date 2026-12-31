#pragma once
// The Lake passes the same ULakeStory from scene to scene. The short start
// belongs to that run and cannot change a different world's campaign slot.
namespace LakeBasketSlot
{
    bool Available();
    bool Saved();
    void Select(ULakeStory* Story,bool bBasket);
    bool Active(const ULakeStory* Story);
}
