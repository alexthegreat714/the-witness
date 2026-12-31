// Match the exact cooked Ink line. Its shuffle, reputation gates, tags,
// choice destinations and player lines stay with the original story.
#include <string_view>
namespace LakeCounterSpeech
{
using FTextView=std::basic_string_view<TCHAR>;
static const TCHAR* Reply(FTextView Work,FTextView Caption)
{
    static constexpr FTextView Variants[]={
        TEXT("Figs from Gennesaret, sweet as honey! Look, look."),
        TEXT("What do you need? I've got it, or I'll get it."),
        TEXT("For you, a fair price. Mostly fair."),
        TEXT("Gennesaret. The best orchards on the lake."),
        TEXT("Magdala. Salted this week, I swear it."),
        TEXT("A caravan from Damascus. Don't ask me how.")
    };
    struct FStall {FTextView Trade;const TCHAR* Words[6];};
    static constexpr FStall Stalls[]={
        {TEXT("cloth trader"),{
            TEXT("Feel the edge of this cloth. Soft against the cheek."),
            TEXT("A head cloth, or wool for the loom?"),
            TEXT("A little extra wool for you. Mind, I said a little."),
            TEXT("From a loom just up the road. Look how even the edge is."),
            TEXT("A weaver brought it in. I watched her cut it from the loom."),
            TEXT("Straight from the weaver. She'd know her work by that stripe.")}},
        {TEXT("oil seller"),{
            TEXT("Good clear oil! Hold the flask up to the light."),
            TEXT("Oil for your lamp or for your bread?"),
            TEXT("A full flask. I'll even leave you room for the stopper."),
            TEXT("From the press beyond the olive trees. Smell it."),
            TEXT("From the growers. They let it settle before they filled the jars."),
            TEXT("From the press. The man who brought it still had oil on his arms.")}},
        {TEXT("wine seller"),{
            TEXT("Wine! Come smell what I've just opened."),
            TEXT("A skin for the road or a jar for the house?"),
            TEXT("Take the jar. A skin's gone before your friends arrive."),
            TEXT("From the vines on the slope. Small grapes, plenty of taste."),
            TEXT("From a grower who fills the jars himself. That's his seal."),
            TEXT("A cart brought it down from the vineyards. I saved you a taste.")}},
        {TEXT("fishmonger"),{
            TEXT("Dried fish for the road! Salted fish to take home."),
            TEXT("Buying fish today, or have you brought me a basket?"),
            TEXT("You know fish. I'll save my best lies for the next man."),
            TEXT("From the lake. I bought the catch right off the boat."),
            TEXT("Magdala. The salters packed it tight. Look here."),
            TEXT("From a crew down on the shore. You'd know the boat.")}},
        {TEXT("grain dealer"),{
            TEXT("Barley and wheat! Run a handful through your fingers."),
            TEXT("Which shall I measure out, barley or wheat?"),
            TEXT("A full measure. You can count the grains if you like."),
            TEXT("From the fields above the road. See how plump the grain is?"),
            TEXT("From the threshing floor. I watched them fill the sacks."),
            TEXT("The farmers brought it in themselves. Still a little straw in it.")}},
        {TEXT("thread seller"),{
            TEXT("Flax for your nets! Give it a good pull."),
            TEXT("Wool for the loom or line for a torn net?"),
            TEXT("My line will hold. What you tie it to is your affair."),
            TEXT("From the spinners. They twist it twice for strength."),
            TEXT("From a little workshop. They wind every hank by hand."),
            TEXT("A spinner brought it in. Try finding a knot in that length.")}},
        {TEXT("spinner"),{
            TEXT("Fine yarn! Look how thin a thread I can draw."),
            TEXT("A hank of wool or a ball of the finer yarn?"),
            TEXT("I spun this much before breakfast. Go on, try to beat me."),
            TEXT("Off my spindle. Feel how even the twist is."),
            TEXT("I spun it here. The wool came straight from the shepherd."),
            TEXT("From my own hands. Look, there's still wool on my sleeve.")}},
        {TEXT("potter"),{
            TEXT("Tap the rim. Hear that ring? Good sound clay."),
            TEXT("A pot for the fire or a jar for water?"),
            TEXT("I give a fair price. You do the carrying."),
            TEXT("From my kiln. You can see where the flame caught it."),
            TEXT("I made it here. That little mark is my thumb."),
            TEXT("Clay from the bank. Took me half a day to pick out the stones.")}},
        {TEXT("baker"),{
            TEXT("Barley bread! Come break off a piece of the crust."),
            TEXT("One loaf, or enough bread for three days?"),
            TEXT("You can have the biggest loaf if you can find it."),
            TEXT("From my oven. See the flour still on the bottom?"),
            TEXT("I baked it here. The barley came from a farmer up the road."),
            TEXT("From my oven. Mind that dark bit on the edge.")}}
    };
    if(Caption.size()>=2&&Caption.front()=='"'&&Caption.back()=='"')
    {
        Caption.remove_prefix(1);
        Caption.remove_suffix(1);
    }
    unsigned Which=0;
    for(const auto Variant:Variants)
    {
        if(Caption==Variant)
        {
            for(const auto& Stall:Stalls)if(Stall.Trade==Work)return Stall.Words[Which];
            break;
        }
        ++Which;
    }
    return nullptr;
}
}
