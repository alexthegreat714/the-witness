#include "Townsfolk.h"
#include "LakeVoices.h"
#include "DayJob.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "LakeFacial.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "LakeBasketQA.inl"
#include "LakeShiftClock.inl"

// What passes between him and the town when no mission is running: a word in passing, talk, gossip overheard, trade, and work for pay.
namespace
{
    enum{Quiet,Greets,Gossips,Chats,Trades,Hires,Gives};
    struct FGoods{const TCHAR *Work,*A;int32 CostA;const TCHAR* B;int32 CostB;};
    // Prices in issar. What he buys goes to the house.
    const FGoods Wares[]={{TEXT("cloth trader"),TEXT("a head cloth for your mother"),6,TEXT("a length of wool for her loom"),24},{TEXT("oil seller"),TEXT("a flask of lamp oil"),3,TEXT("a jar of olive oil"),10},
        {TEXT("wine seller"),TEXT("a small skin of wine"),3,TEXT("a jar of wine"),9},{TEXT("fishmonger"),TEXT("dried fish for a day"),1,TEXT("salted fish for the week"),6},{TEXT("grain dealer"),TEXT("a measure of barley"),8,TEXT("a measure of wheat"),16},
        {TEXT("thread seller"),TEXT("a hank of wool thread"),2,TEXT("flax line for the nets"),3},{TEXT("spinner"),TEXT("a hank of wool thread"),2,TEXT("a ball of fine yarn"),4},{TEXT("potter"),TEXT("a cooking pot"),4,TEXT("a water jar"),6},{TEXT("baker"),TEXT("a barley loaf"),1,TEXT("bread for three days"),5}};
    constexpr int32 FishPrice=8,Booth=2;
    using EBasket=ULakeStory::EBasket;
    constexpr int32 FirstPrice=10;
    enum EQuote { AskedBuy=1, MetBuy=2, AskedSell=4, MetSell=8 };
    enum ECounterPage { Stock=0, BargainPage=4, OfferPage=5, ClosePage=9 };
    bool IsNahum(const FDweller& D)
    {
        return D.Name==TEXT("Nahum")&&D.House==TEXT("W3")&&D.Work==TEXT("fishmonger");
    }
    bool IsMother(const FDweller& D){return D.House==TEXT("S1")&&D.Name==TEXT("Miriam");}
    FString CounterKey(int32 Town,const FDweller& D)
    {
        return FString::Printf(TEXT("%d/%s/%s/%s"),Town,*D.House,*D.Name,*D.Work);
    }
    int32 FreeFish(const ULakeStory& S)
    {
        return FMath::Max(0,S.Number(TEXT("fish"))-(S.BasketReady()?1:0));
    }
    int32 Quote(ULakeStory& S,int32 Date,const FString& Key)
    {
        if(S.MarketDay!=Date){S.MarketTerms.Reset();S.MarketDay=Date;}
        return S.MarketTerms.FindRef(Key);
    }
    void FeedFamily(ULakeStory& S,int32 Date)
    {
        if(S.LastMeal==Date)return;
        S.LastMeal=Date;
        S.Health=FMath::Clamp(S.Health+2,15,100);
        S.Strength=FMath::Clamp(S.Strength+1,15,100);
    }
    // Those with a part of their own in the story, who would not say what anybody says.
    bool Own(const FDweller& D)
    {
        for(const TCHAR* H:{TEXT("S1"),TEXT("S2"),TEXT("S3"),TEXT("H1"),TEXT("W1"),TEXT("W2"),TEXT("W7"),TEXT("X6")})if(D.House==H)return true;
        return D.Size<.85f;
    }
    bool About(const FDweller& D){return !D.bHidden&&D.Now.GetLocation().Z>-50000&&D.Doing!=2;}      // not lying asleep, and not away
    bool Woman(const FDweller& D){return D.Kind==1||D.Kind==2;}
    // The aliases used by Ink ("trader", "townsfolk", etc.) are shared.
    // Only the selected dweller gets that role, for this line alone.
    // Recheck while talking in case a face finished loading mid-sentence.
    void AddressCounter(ATownDay* Town,const FDweller& D)
    {
        auto* Body=D.CounterBody.Get();
        auto* Idle=Body?Cast<ULakeIdle>(Body->GetAnimInstance()):nullptr;
        auto* Face=Idle?Idle->Face.Get():nullptr;
        if(!Face)return;
        const auto* Lines=Town?Town->Story.Get():nullptr;
        const FString* Assigned=Lines&&!Lines->Words.IsEmpty()&&Lines->Choices.IsEmpty()?
            Lines->Voices.Find(Lines->Speaker):nullptr;
        const FName Voice=Assigned&&*Assigned==D.Name?FName(*Lines->Speaker):NAME_None;
        static const bool Trace=FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"));
        if(Trace&&Face->Role!=Voice)
            UE_LOG(LogTemp,Display,TEXT("TOWN voice %s id=%d role=%s"),*D.Name,Idle->Person,*Voice.ToString());
        Face->Role=Voice;
        Face->Mission=Town;
    }
    const FGoods* Sells(const FDweller& D,float Hour)
    {
        const bool bAtGoods=D.bCounter&&D.Errand!=FDweller::EErrand::Home;
        if(D.bLostAfternoon&&Hour>=12.f)return nullptr;
        if(Hour<6.6f||Hour>=18.2f||(D.Way.Num()&&!bAtGoods)||D.Doing==1)return nullptr;
        for(const FGoods& G:Wares)if(D.Work==G.Work)return &G;
        return nullptr;
    }
    struct FHire{const TCHAR *Who,*Knot,*Job,*Yes;float From,To;};
    const FHire Hiring[]={{TEXT("Asher"),TEXT("job_synagogue"),TEXT("haul"),TEXT("I'll haul"),5,13},{TEXT("Shallum"),TEXT("job_nets"),TEXT("nets"),TEXT("Show me the pile"),6,15},{TEXT("Nebat"),TEXT("job_crew"),TEXT("crew"),TEXT("I'll pull my weight"),6,20},{TEXT("Raddai"),TEXT("job_cargo"),TEXT("cargo"),TEXT("I don't ask"),6,21}};
    FString Coins(int32 Issar){const int32 D=Issar/16,I=Issar%16;return D&&I?FString::Printf(TEXT("X %d   I %d"),D,I):D?FString::Printf(TEXT("X %d"),D):FString::Printf(TEXT("I %d"),I);}
}
void ATownDay::Food(TArray<FVector>& Out) const
{
    if(!Folk)return;
    for(const FDweller& D:Around().People)
        if((D.Work==TEXT("fishmonger")||D.Work==TEXT("grain dealer")||D.Work==TEXT("baker"))&&
           About(D)&&!Own(D)&&!(Around().Sabbath()&&D.Rest.Num())&&Sells(D,Folk->Hour))Out.Add(D.Now.GetLocation());
}
int32 ATownDay::Standing() const
{
    // What the town thinks of him, from what it has seen: -2 to 2.
    const ULakeStory& S=*Story;int32 N=0;
    if(S.Is(TEXT("eleazar_marked")))--N;if(S.Is(TEXT("natan_hurt")))--N;if(S.Text(TEXT("on_informer_choice"))==TEXT("killed"))--N;if(S.Is(TEXT("tw_vouched")))++N;
    if(S.Past.Contains(TEXT("Heavy Lifting")))++N;if(S.Number(TEXT("days_worked"))>=2)++N;if(S.Number(TEXT("days_worked"))>=5)++N;N+=S.Number(TEXT("good_name"));
    return FMath::Clamp(N,-2,2);
}
void ATownDay::Rises()
{
    AbandonedStall.Reset();
    // A new day: everybody may be greeted again, there is work again, and those who want him have one day less of it in mind.
    if(!bAuto&&Story->LastMeal!=Story->Number(TEXT("day")))
    {
        Story->Health=FMath::Clamp(Story->Health-2,15,100);
        Story->Strength=FMath::Clamp(Story->Strength-1,15,100);
    }
    Story->Count(TEXT("day"),Story->Number(TEXT("day"))+1);Greeted.Reset();bWorked=bAttended=false;
    Story->MarketTerms.Reset();Story->MarketDay=Story->Number(TEXT("day"));
    Folk->Turn(Story->Number(TEXT("day")));if(Abroad)Abroad->Turn(Folk->Date);
    Not.Reset();RollDay();
    if(BasketProps.Num()||ShBasket.IsValid()){SyncBasketProps();SyncShowerProps();}
    for(auto& W:Story->Wanted)if(W.Value>0&&Story->Number(TEXT("day"))%2==0)--W.Value;
    UE_LOG(LogTemp,Display,TEXT("TOWN day %d, standing %d"),Story->Number(TEXT("day")),Standing());
}
FString ATownDay::Named(const FString& Part) const
{
    // The days have no names but their numbers, and the eve of the Sabbath, and the Sabbath.
    const TCHAR* Days[]={TEXT("the Sabbath"),TEXT("the first day"),TEXT("the second day. Market day"),TEXT("the third day"),TEXT("the fourth day"),TEXT("the fifth day. Market day"),TEXT("the eve of the Sabbath")};
    return Part+TEXT(", ")+(Folk->Sabbath()?Days[0]:Days[Folk->Date%7?Folk->Date%7:0]);
}
void ATownDay::Opens0(const TCHAR* Knot,int32 How,int32 Who0)
{
    const int32* W=Story->Wanted.Find(TEXT("antipas"));Story->Mark(TEXT("is_wanted"),W&&*W>0&&!Beyond());Story->Count(TEXT("town_rep"),Abroad?Standing()/2:Standing());
    Speech=How;Talker=Who0;Told=0;Story->Voices.Reset();if(Around().People.IsValidIndex(Who0)){const FString& N=Around().People[Who0].Name;Story->Voices.Add(TEXT("townsfolk"),N);Story->Voices.Add(TEXT("trader"),N);if(How>=Chats)Around().People[Who0].bKept=true;}
    if(How==Trades&&Around().People.IsValidIndex(Who0))
        Story->Voices.Add(TEXT("counter_wares"),Around().People[Who0].Work);
    if(Knot){Story->Picked.Reset();Story->Begin(Knot,{});}
    if(Around().People.IsValidIndex(Who0))AddressCounter(this,Around().People[Who0]);
}
void ATownDay::Hushes()
{
    for(int32 I:{Talker,Pair})if(Around().People.IsValidIndex(I))
    {
        FDweller& D=Around().People[I];
        AddressCounter(nullptr,D);
        if(D.bKept)D.Linger=D.Rhythm.FRandRange(.42f,1.72f);
        D.bKept=false;D.Partner=-1;
    }
    if(Speech>=Chats)Me->bSeated=false;
    Story->Voices.Remove(TEXT("counter_personal"));Story->Voices.Remove(TEXT("counter_wares"));Story->Voices.Remove(TEXT("counter_tone"));
    Speech=Quiet;Talker=Pair=-1;bReading=false;Menu.Reset();Story->Choices.Reset();Story->Words.Reset();Calm=FMath::Max(Calm,9.f);
}
void ATownDay::Wares0()
{
    Menu.Reset();
    Story->Choices.Reset();
    if(!Around().People.IsValidIndex(Talker)){Hushes();return;}
    const FDweller& D=Around().People[Talker];
    const auto Row=[this](const TCHAR* Key,const FString& Say){Menu.Add(Key);Story->Choices.Add(Say);};
    const int32 Has=Story->Number(TEXT("purse"));
    if(Speech==Gives)
    {
        if(IsMother(D)&&Story->BasketReady())Row(TEXT("share"),TEXT("[Give Mother the first basket instead of selling it.]"));
        if(Has>=16)Row(TEXT("one"),TEXT("[Put a denarius in the pot.]"));
        if(Has>0)Row(TEXT("all"),FString::Printf(TEXT("[Put all of it in the pot.   %s]"),*Coins(Has)));
        Row(TEXT("done"),TEXT("[Keep it.]"));return;
    }
    const FGoods* G=Sells(D,Folk->Hour);
    if(!G){Hushes();return;}
    const bool Nahum=!Abroad&&IsNahum(D);
    const bool CanSell=D.Work==TEXT("fishmonger")&&FreeFish(*Story)>0;
    const int32 Terms=Quote(*Story,Folk->Date,CounterKey(Town0,D));
    bLess=(Terms&MetBuy)!=0;bMore=(Terms&MetSell)!=0;
    const bool Buy=!(Terms&AskedBuy),Sell=CanSell&&!(Terms&AskedSell);
    if(Told==OfferPage)
    {
        Row(TEXT("promise"),TEXT("[I'll crew for Nebat. You get the first basket.]"));
        Row(TEXT("back"),TEXT("[I can't promise that.]"));
        return;
    }
    if(Told==BargainPage)
    {
        if(Buy)Row(TEXT("less"),TEXT("[Take a little off your prices?]"));
        if(Sell)Row(TEXT("more"),TEXT("[Pay more for my catch?]"));
        if(Nahum&&CanSell&&Story->CanReplaceFish(Folk->Date))
            Row(TEXT("replace"),TEXT("[Give a spare basket to cover the spill.]"));
        Row(TEXT("ask"),TEXT("[Ask about the goods.]"));
        Row(TEXT("back"),TEXT("[Back to the stall.]"));return;
    }
    Row(TEXT("a"),FString::Printf(TEXT("[Buy %s.   %s]"),G->A,*Coins(Price(G->CostA))));
    const int32 Week=Price(G->CostB);
    const bool Owed=Nahum&&Story->OwesFish()&&Week>G->CostB-2;
    Row(TEXT("b"),FString::Printf(TEXT("[Buy %s.   %s%s]"),G->B,*Coins(Owed?G->CostB-2:Week),
        Owed?TEXT("   Nahum's favour"):TEXT("")));
    if(CanSell)Row(TEXT("sell"),FString::Printf(TEXT("[Sell a %sbasket.   %d issar after toll]"),
        Story->BasketReady()?TEXT("spare "):TEXT(""),FishPrice+(bMore?2:0)-Booth));
    if(Nahum&&Story->FirstBasket==EBasket::None)Row(TEXT("work"),TEXT("[Ask Nahum about work.]"));
    if(Nahum&&Story->FirstBasket==EBasket::Promised)Row(TEXT("remind"),TEXT("[Where do I find Nebat?]"));
    if(Nahum&&Story->BasketReady())Row(TEXT("deliver"),TEXT("[Give Nahum the first basket.   10 issar after toll]"));
    if(Nahum||CanSell)
        Row(TEXT("bargain"),Nahum&&CanSell&&Story->CanReplaceFish(Folk->Date)?TEXT("[Bargain or offer to cover the loss.]"):
            (Buy||Sell)?TEXT("[Bargain or ask about the goods.]"):TEXT("[Ask about the goods.]"));
    else
    {
        if(Buy)Row(TEXT("less"),TEXT("[Ask for a better price.]"));
        Row(TEXT("ask"),TEXT("[Ask about the goods.]"));
    }
    Row(TEXT("done"),TEXT("[That's all.]"));
}
int32 ATownDay::Price(int32 Base) const
{
    const int32 Bargain=bLess?Base-FMath::Max(1,Base/4):Base;
    const int32 Discount=bAuto?0:FMath::Clamp((Story->Intelligence-55)/3,0,3);
    return FMath::Max(1,Bargain-FMath::Min(Discount,Base/4));
}
void ATownDay::Chose(int32 Pick)
{
    if(!Menu.IsValidIndex(Pick)||!Around().People.IsValidIndex(Talker))return;
    const FDweller& D=Around().People[Talker];
    const FString Key=Menu[Pick];
    const int32 Has=Story->Number(TEXT("purse"));
    Menu.Reset();Story->Choices.Reset();
    UE_LOG(LogTemp,Display,TEXT("TOWN chooses %s, purse %d"),*Key,Has);
    Story->Voices.Remove(TEXT("counter_tone"));
    if(!About(D)||(!bAuto&&FVector::Dist(D.Now.GetLocation(),Me->GetActorLocation())>420)){Hushes();return;}
    if(Speech==Gives)
    {
        if(Key==TEXT("share")&&!Abroad&&IsMother(D)&&Story->BasketReady()&&Story->Number(TEXT("fish"))>0)
        {
            Story->FirstBasket=EBasket::Shared;
            Story->BasketDay=Folk->Date;
            SyncBasketProps();
            Story->Count(TEXT("fish"),Story->Number(TEXT("fish"))-1);
            Story->Count(TEXT("pot"),Story->Number(TEXT("pot"))+FishPrice);
            Story->Count(TEXT("good_name"),FMath::Min(2,Story->Number(TEXT("good_name"))+1));
            FeedFamily(*Story,Folk->Date);
            Story->Journal.AddUnique(TEXT("First basket. Enough for all of us."));
            Checkpoint();
            Story->Voices.Add(TEXT("counter_tone"),TEXT("warm"));
            Story->Bark(TEXT("townsfolk"),TEXT("\"Tamar! Put another bowl out. Your brother's eating with us.\""));
            Me->Notice=TEXT("Fish for home. Eight issar in provisions.");Me->NoticeLeft=5;
            Hold0=0;Told=ClosePage;return;
        }
        const int32 Put=Key==TEXT("one")?16:Key==TEXT("all")?Has:0;
        if(Put>0&&Has>=Put)
        {
            Story->Count(TEXT("purse"),Has-Put);Story->Count(TEXT("pot"),Story->Number(TEXT("pot"))+Put);
            Me->Notice=FString::Printf(TEXT("The household pot holds %s"),*Coins(Story->Number(TEXT("pot"))));Me->NoticeLeft=5;
            Checkpoint();
        }
        Hushes();return;
    }
    const FGoods* G=Sells(D,Folk->Hour);
    if(!G||Own(D)||(Around().Sabbath()&&D.Rest.Num())){Hushes();return;}
    Told=Stock;
    if(Key==TEXT("done")){if(bHaggled&&!bDealt)Story->Begin(TEXT("trade_no_deal"),{}),Told=ClosePage;else Hushes();return;}
    if(Key==TEXT("ask")){Story->Begin(TEXT("trade_ask"),{});return;}
    if(Key==TEXT("back")){Wares0();return;}
    if(Key==TEXT("bargain")){Told=BargainPage;Wares0();return;}
    if(!Abroad&&IsNahum(D))
    {
        if(Key==TEXT("replace"))
        {
            // The fish reserved for the household or the first-basket job cannot pay this debt.
            if(FreeFish(*Story)<1||!Story->CanReplaceFish(Folk->Date)){Wares0();return;}
            Story->Count(TEXT("fish"),Story->Number(TEXT("fish"))-1);
            Story->bNahumMadeWhole=true;
            Story->Journal.AddUnique(TEXT("One basket for Nahum. His salt debt is paid."));
            bDealt=true;Checkpoint();
            Story->Voices.Add(TEXT("counter_tone"),TEXT("warm"));
            Story->Bark(TEXT("trader"),TEXT("I'll take these to the salter. He'll let us keep our jars."));
            UE_LOG(LogTemp,Display,TEXT("SQUALL spare day=%d fish=%d"),Folk->Date,Story->Number(TEXT("fish")));
            return;
        }
        if(Key==TEXT("work")&&Story->FirstBasket==EBasket::None)
        {
            Told=OfferPage;
            Story->Voices.Add(TEXT("counter_tone"),TEXT("concern"));
            Story->Bark(TEXT("trader"),TEXT("\"My salt's going to waste. Go out with Nebat. Ten issar for your first basket, and I pay the toll.\""));
            return;
        }
        if(Key==TEXT("promise")&&Story->FirstBasket==EBasket::None)
        {
            bDealt=true;
            Story->FirstBasket=EBasket::Promised;
            Story->Journal.AddUnique(TEXT("First basket. Ten issar from Nahum."));
            Me->Notice=TEXT("First basket    /    Ask Nebat for work at the harbor");Me->NoticeLeft=6;
            Checkpoint();
        }
        if(Key==TEXT("promise")||Key==TEXT("remind"))
        {
            if(Story->Is(TEXT("eleazar_marked"))&&Standing()<=-1)
                Story->Bark(TEXT("trader"),TEXT("\"Nebat still blames your brother. Mend a few nets for Shallum. Let people see you working.\""));
            else if(bWorked||Folk->Sabbath())
                Story->Bark(TEXT("trader"),TEXT("\"Try the harbor on the next working day. I'll keep the salt dry.\""));
            else Story->Bark(TEXT("trader"),TEXT("\"Down at the harbor. Look for him in the morning, before he goes home to sleep.\""));
            return;
        }
        if(Key==TEXT("deliver")&&Story->BasketReady()&&Story->Number(TEXT("fish"))>0)
        {
            Story->FirstBasket=EBasket::Sold;
            Story->BasketDay=Folk->Date;
            SyncBasketProps();
            Story->Count(TEXT("fish"),Story->Number(TEXT("fish"))-1);
            Story->Count(TEXT("purse"),Has+FirstPrice);
            Story->Journal.AddUnique(TEXT("First basket. Nahum paid in full."));
            bDealt=true;Checkpoint();
            Story->Voices.Add(TEXT("counter_tone"),TEXT("warm"));
            Story->Bark(TEXT("trader"),TEXT("\"Still bright at the gills. There's your ten. Leave the booth to me.\""));
            return;
        }
    }
    const bool CanSell=D.Work==TEXT("fishmonger")&&FreeFish(*Story)>0;
    const FString Stall=CounterKey(Town0,D);
    const int32 Terms=Quote(*Story,Folk->Date,Stall);
    if(Key==TEXT("less")||Key==TEXT("more"))
    {
        const bool Buying=Key==TEXT("less");
        if((Terms&(Buying?AskedBuy:AskedSell))||(!Buying&&!CanSell)){Wares0();return;}
        bHaggled=true;
        const int32 Rep=Abroad?Standing()/2:Standing();
        const bool Accept=Rep>0||(Rep==0&&(Buying?(Around().Market()||Story->Intelligence>55):Folk->Hour<12));
        const int32 Agreed=Terms|(Buying?AskedBuy:AskedSell)|(Accept?(Buying?MetBuy:MetSell):0);
        Story->MarketTerms.Add(Stall,Agreed);
        Checkpoint();
        Story->Voices.Add(TEXT("counter_tone"),Accept?TEXT("warm"):TEXT("firm"));
        if(Buying)Story->Bark(TEXT("trader"),Accept?
            TEXT("\"I'll come down a little. Just for today.\""):TEXT("\"I have mouths to feed too. Try me on market day.\""));
        else Story->Bark(TEXT("trader"),Accept?
            TEXT("\"Two more for each basket. The toll stays the same.\""):TEXT("\"I won't pay extra for those. Bring them earlier next time.\""));
        return;
    }
    if(Key==TEXT("sell")&&CanSell)
    {
        bDealt=true;Story->Count(TEXT("fish"),Story->Number(TEXT("fish"))-1);
        Story->Count(TEXT("purse"),Has+FishPrice+((Terms&MetSell)?2:0)-Booth);
        Checkpoint();Story->Begin(TEXT("trade_deal"),{});return;
    }
    if(Key!=TEXT("a")&&Key!=TEXT("b")){Hushes();return;}
    const int32 Full=Key==TEXT("a")?G->CostA:G->CostB,Normal=Price(Full);
    // A single lower quote, never two discounts added together. Don't spend a
    // favour when an ordinary quote would already be as cheap.
    const bool Redeem=Key==TEXT("b")&&!Abroad&&IsNahum(D)&&Story->OwesFish()&&Normal>Full-2;
    const int32 Cost=Redeem?Full-2:Normal;
    if(Cost>Has){Story->Begin(TEXT("trade_no_money"),{});return;}
    bDealt=true;Story->Count(TEXT("purse"),Has-Cost);Story->Count(TEXT("pot"),Story->Number(TEXT("pot"))+Full);
    if(Story->LastMeal!=Folk->Date&&(D.Work==TEXT("baker")||D.Work==TEXT("fishmonger")||D.Work==TEXT("grain dealer")))
    {
        FeedFamily(*Story,Folk->Date);
        Me->Notice=TEXT("A meal from the market");Me->NoticeLeft=4;
    }
    if(Redeem)
    {
        Story->bNahumRepaid=true;
        Story->Journal.AddUnique(TEXT("Nahum settled up. A week's fish for four."));
        Story->Voices.Add(TEXT("counter_tone"),TEXT("warm"));
        Story->Bark(TEXT("trader"),TEXT("Four will do. We both know who saved that catch."));
        UE_LOG(LogTemp,Display,TEXT("SQUALL favour day=%d paid=%d"),Folk->Date,Cost);
    }
    else Story->Begin(TEXT("trade_deal"),{});
    Checkpoint();
}
bool ATownDay::Talks(float Dt)
{
    // Coins he carries, on the screen while he is free in the town.
    const int32 Has=Story->Number(TEXT("purse")),Fish=Story->Number(TEXT("fish"));Coin=Coins(Has)+(Fish?FString::Printf(TEXT("      %d %s of fish"),Fish,Fish>1?TEXT("baskets"):TEXT("basket")):FString());
    if(Speech==Trades||Speech==Gives)
    {
        if(Menu.IsEmpty()&&Story->Choices.IsEmpty())Coin.Reset();
        else Coin+=TEXT("      Home   ")+Coins(Story->Number(TEXT("pot")));
    }
    if(Led>=0||Asked>=0||Until>=0){if(Speech!=Quiet)Hushes();return true;}
    const FVector At=Me->GetActorLocation(),Eyes=Me->GetEye()->GetComponentLocation(),Way=Me->GetControlRotation().Vector();FHands H=Read(Dt);if(bAuto){if(!Tours(H,Dt))return true;Tries(H,Dt);}
    const bool AtSpill=TickMarketShower(Dt,H);
#if !UE_BUILD_SHIPPING
    // End a disposable QA session inside the live decision window. The second
    // process loads this very same file through the normal Continue option.
    if(!FirstBasketQA::Route().IsEmpty()&&FParse::Param(FCommandLine::Get(),TEXT("LakeShowerInterrupt")))
    {
        if(In>=3.f)
        {
            UE_LOG(LogTemp,Display,TEXT("SHOWER interrupted test active=%d outcome=%d"),int(bShowerActive),int(Story->MarketShower));
            FPlatformMisc::RequestExit(false);
        }
        return true;
    }
    if(!FirstBasketQA::Route().IsEmpty()&&FParse::Param(FCommandLine::Get(),TEXT("LakeMarketShower"))&&
       Story->MarketShower==ULakeStory::EShower::None&&In<10)return true;
#endif
    if(AtSpill)return true;
#if !UE_BUILD_SHIPPING
    if(FirstBasketQA::Route()==TEXT("paid")&&FParse::Param(FCommandLine::Get(),TEXT("LakeShowerReturnTrip")))
    {
        // Isolated null-RHI save only. Walk out of earshot on the bargain page, then
        // re-enter through E and the normal distance/visibility/stock gates.
        Calm=Hum=120;
        H.bNext=true;
        if(!bPlaced)
        {
            bPlaced=true;
            Folk->Jump(9.8f);Last=Folk->Hour;
            return true;
        }
        if(In>32.f)
        {
            UE_LOG(LogTemp,Error,TEXT("SQUALL route stuck step=%d prompt=%s menu=%s"),Step0,*Prompt,*FString::Join(Menu,TEXT(",")));
            FPlatformMisc::RequestExit(false);return true;
        }
        const FDweller* Seller=Folk->People.FindByPredicate(IsNahum);
        if(!Seller||In<.8f)return true;
        const FVector Foot=Seller->Now.GetLocation(),Aim=Foot+FVector(0,0,132);
        const FVector Front=Seller->Now.GetRotation().RotateVector(FVector(0,1,0));
        if(Speech==Quiet)
        {
            if(Step0==5)
            {
                Checkpoint();UE_LOG(LogTemp,Display,TEXT("BASKET complete paid return trip"));
                FPlatformMisc::RequestExit(false);return true;
            }
            if(Folk->Facing(Eyes,Way)!=Seller||bOffered)
            {
                Place(Metres(Foot+Front.RotateAngleAxis(double(FMath::FloorToInt(In*2)%8)*45.,FVector::UpVector)*185.),Aim);
                return true;
            }
            H.bUse=true;
        }
        else if(Menu.Num())
        {
            if(Step0==1){Place(Metres(Foot+Front*585.),Aim);++Step0;return true;}
            if(Step0!=2||FVector::Dist(At,Foot)<=420.)
            {
                const TCHAR* Key=Step0==0?TEXT("bargain"):Step0==2?
                    (Story->CanReplaceFish(Folk->Date)?TEXT("replace"):TEXT("back")):Step0==3?TEXT("b"):TEXT("done");
                H.Pick=Menu.IndexOfByKey(Key);
                if(H.Pick>=0)++Step0;
            }
        }
    }
    else
    {
#include "LakeBasketInput.inl"
    }
    // Exercise the normal trade input and the first purchase with a disposable
    // profile while recording. Never modify real saves or an interactive run.
    static const bool CounterProbe=FParse::Param(FCommandLine::Get(),TEXT("LakeCounterProbe"))&&
        FParse::Param(FCommandLine::Get(),TEXT("unattended"))&&FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"))&&
        FParse::Param(FCommandLine::Get(),TEXT("LakeStill"))&&FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
    if(CounterProbe&&!bAuto)
    {
        Calm=Hum=60;
        if(Speech==Quiet&&In>1.25f&&In<3.f&&!bDealt)
        {
            const FDweller* Target=Around().Facing(Eyes,Way);
            H.bUse=Target&&Target->Name==TEXT("Nahum");
        }
        if(Speech==Trades&&Menu.Num())
        {
            Hold0+=Dt;
            if(Hold0>.6f){H.Pick=Menu.IndexOfByKey(bDealt?TEXT("done"):TEXT("a"));Hold0=0;}
        }
    }
#endif
    if(Speech!=Quiet)
    {
        const bool bHeld=Speech>=Chats;const FDweller* D=Around().People.IsValidIndex(Talker)?&Around().People[Talker]:nullptr;Prompt.Reset();
        if(Speech==Trades&&(!D||Own(*D)||!Sells(*D,Folk->Hour)||(Around().Sabbath()&&D->Rest.Num())))
        {
            Hushes();Me->Notice=TEXT("The stall has closed");Me->NoticeLeft=4;return true;
        }
        if(!bAuto&&bHeld&&(!D||!About(*D)||FVector::Dist(D->Now.GetLocation(),At)>420))
        {
            if(D&&Speech==Trades&&!bDealt&&About(*D)&&Menu.Num()&&(Told==Stock||Told==BargainPage))
            {
                AbandonedStall=CounterKey(Town0,*D);AbandonedDay=Folk->Date;
                AbandonedPage=Told;AbandonedUntil=Clock+60.f;
            }
            Hushes();return true;
        }
        if(bAuto&&bHeld&&D)
        {
            Me->bSeated=true;const FVector Face=D->Now.GetLocation()+FVector(0,0,(D->Doing==1?115:142)*D->Size);
            if(AController* C=Me->GetController())C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),(Face-Eyes).Rotation(),Dt,5));
        }
        else if(D&&FVector::Dist2D(D->Now.GetLocation(),At)>(bReading?2000:1300)){bReading=false;Hushes();return true;}
        if(D)AddressCounter(this,*D);
        if(Speech==Gives&&Told==ClosePage)
        {
            // A home visit can be the first conversation after Continue. No Ink knot runs here.
            Story->Tick(Dt,H.bNext);
            if(H.bNext||Story->Words.IsEmpty()||(Hold0+=Dt)>1.1f+.052f*Story->Words.Len())Hushes();
            return true;
        }
        if(Around().People.IsValidIndex(Pair))AddressCounter(this,Around().People[Pair]);
        if(Menu.Num()){if(H.Pick>=0)Chose(H.Pick);return true;}
        if(H.Pick>=0)Story->Pick(H.Pick);
        Story->Tick(Dt,H.bNext);
        if(D&&Speech==Trades&&FApp::CanEverRender()&&Story->Speaker==TEXT("trader")&&Story->RecordingSpan==0&&
           !Story->Words.IsEmpty()&&IsNahum(*D)&&!Abroad)
        {
            // A trade line may start in Begin, Pick or Tick. Bind once when
            // it is actually spoken. Its duration keeps the choices in sync.
            LakeVoices::Say(this,*D,Story->Words);

        }
        if(!Story->bOver||Story->Choices.Num()||!Story->Words.IsEmpty())return true;
        // What was being said is said.
        if(Speech==Trades){if(Told==ClosePage){Hushes();return true;}Wares0();return true;}
        if(Speech==Hires)
        {
            const FHire* J=nullptr;for(const FHire& W:Hiring)if(D&&D->Name==W.Who)J=&W;const FString Said=Story->Picked;
            if(J&&Said.Contains(TEXT("What's in them"))&&!Menu.Num()&&Told==0){Told=1;Story->Begin(TEXT("cargo_after"),{});return true;}
            if(J&&D&&D->Name==TEXT("Nebat")&&Story->FirstBasket==EBasket::Promised&&Story->Is(TEXT("eleazar_marked"))&&Standing()<0)
            {
                Me->Notice=TEXT("Earn trust. Ask Shallum for work or attend the Sabbath reading.");
                Me->NoticeLeft=7;
            }
            const bool bYes=J&&(Said.Contains(J->Yes)||Said.Contains(TEXT("Take them across")));Hushes();
            if(bYes){Story->Set(TEXT("job"),J->Job);bWorked=true;Leaves=ADayJob::StaticClass();}
            return true;
        }
        if(bReading)
        {
            // He stood with the town and heard it out. The first time, that is noticed.
            bReading=false;bAttended=true;const int32 N=Story->Number(TEXT("readings"));Story->Count(TEXT("readings"),N+1);if(!N){Story->Count(TEXT("good_name"),FMath::Min(2,Story->Number(TEXT("good_name"))+1));Me->Notice=TEXT("The town saw that you kept the Sabbath");Me->NoticeLeft=6;}
            Story->LastReading=Folk->Date;Story->Study();Checkpoint();
            UE_LOG(LogTemp,Display,TEXT("TOWN the reading is heard, %d so far, standing %d"),N+1,Standing());
        }
        Hushes();return true;
    }
    if(bOffered)return true;
    Calm-=Dt;Hum-=Dt;const bool bRest=Around().Sabbath();
    if(bRest&&!bAttended&&Calm<22&&Around().Hour<10.2f)for(int32 I=0;I<Around().People.Num();++I)
        if(const FDweller& D=Around().People[I];D.bReads&&D.Load&&!D.bHidden&&FVector::Dist2D(D.Now.GetLocation(),At)<1500){bReading=true;Opens0(TEXT("reading"),Greets,I);return true;}
    const FDweller* F=Around().Facing(Eyes,Way);const int32 Who0=F?int32(F-Around().People.GetData()):-1;
    if(F&&!Prompt.StartsWith(TEXT("Start")))
    {
        const FHire* J=nullptr;if(!bWorked&&!Abroad&&!bRest)for(const FHire& W:Hiring)if(F->Name==W.Who&&Folk->Hour>W.From&&Folk->Hour<W.To)J=&W;
        const bool bHome=!Abroad&&F->House==TEXT("S1")&&(F->Name==TEXT("Miriam")||F->Name==TEXT("Hanan"));const FGoods* G=Own(*F)||bRest&&F->Rest.Num()?nullptr:Sells(*F,Folk->Hour);
        const FString Named=F->Work.IsEmpty()?F->Name:F->Name+TEXT(", ")+F->Work;
        if(!About(*F)){}
        else if(bHome&&(Has>0||(IsMother(*F)&&(Story->BasketReady()||(Story->FirstBasket==EBasket::Shared&&Story->MiriamGreetDay!=Folk->Date&&Folk->Date<=Story->BasketDay+1)))))
        {
            const bool Remember=IsMother(*F)&&Story->FirstBasket==EBasket::Shared&&Story->MiriamGreetDay!=Folk->Date&&Folk->Date<=Story->BasketDay+1;
            Prompt=Named+(IsMother(*F)&&Story->BasketReady()?TEXT("     E   Bring fish home"):Remember?TEXT("     E   Talk"):TEXT("     E   Money for the house"));
            if(H.bUse)
            {
                Opens0(nullptr,Gives,Who0);
                if(Remember)
                {
                    Story->MiriamGreetDay=Folk->Date;
                    Story->Voices.Add(TEXT("counter_tone"),TEXT("warm"));
                    Story->Bark(TEXT("townsfolk"),Folk->Date==Story->BasketDay?
                        TEXT("Tamar kept the fattest one for you."):TEXT("Tamar still asks when you'll bring another basket."));
                    Hold0=0;Told=ClosePage;Checkpoint();
                    UE_LOG(LogTemp,Display,TEXT("BASKET consequence shared_miriam day=%d"),Folk->Date);
                }
                else Wares0();
                return true;
            }
        }
        else if(J){Prompt=Named+TEXT("     E   Ask for work");if(H.bUse){Opens0(J->Knot,Hires,Who0);return true;}}
        else if(G)
        {
            Prompt=Named+TEXT("     E   Trade");
            if(H.bUse)
            {
                bLess=bMore=bHaggled=bDealt=false;
                const bool Resume=AbandonedDay==Folk->Date&&Clock<AbandonedUntil&&
                    !AbandonedStall.IsEmpty()&&AbandonedStall==CounterKey(Town0,*F);
                AbandonedStall.Reset();
                if(Resume)
                {
                    Opens0(nullptr,Trades,Who0);
                    Told=AbandonedPage;Wares0();
                    UE_LOG(LogTemp,Display,TEXT("SQUALL resume stall=%s page=%d"),*F->Name,Told);
                    return true;
                }
                // A personal acknowledgment replaces the sales pitch. Do not
                // queue both lines on the same visit.
                Opens0(nullptr,Trades,Who0);
                Story->Picked.Reset();Coin.Reset();
                if(!Abroad&&IsNahum(*F))
                {
                    const TCHAR* Reply=nullptr;
                    if(Story->MarketShower!=ULakeStory::EShower::None&&!Story->bShowerRemembered)
                    {
                        const bool Helped=Story->MarketShower==ULakeStory::EShower::Helped;
                        Reply=Helped?(Story->bCaughtFish?TEXT("I've seen herons miss a catch like that."):TEXT("You saved me a morning of picking grit out of my fish.")):
                            TEXT("No more baskets near the edge. That one cost me half my salt.");
                        Story->Voices.Add(TEXT("counter_tone"),Helped?TEXT("warm"):TEXT("concern"));
                        Story->bShowerRemembered=true;
                        UE_LOG(LogTemp,Display,TEXT("SHOWER remember %s"),Helped?TEXT("helped"):TEXT("ignored"));
                    }
                    else if(Folk->Date>Story->ShowerDay&&Story->MarketShower!=ULakeStory::EShower::None&&
                        !Story->bNahumMorning&&Story->BasketDay!=Folk->Date-1&&
                        (Story->OwesFish()||Story->CanReplaceFish(Folk->Date)))
                    {
                        Reply=Story->OwesFish()?TEXT("I've set some aside. A week's fish for four, for steadying that basket."):
                            TEXT("The salter wants his money. Have you a basket to spare?");
                        Story->bNahumMorning=true;
                        Story->Voices.Add(TEXT("counter_tone"),Story->OwesFish()?TEXT("warm"):TEXT("concern"));
                        UE_LOG(LogTemp,Display,TEXT("SQUALL morning day=%d"),Folk->Date);
                    }
                    else if(Story->NahumGreetDay!=Folk->Date&&Story->BasketDay>=1&&Folk->Date<=Story->BasketDay+1)
                    {
                        const bool Next=Folk->Date>Story->BasketDay;
                        if(Story->FirstBasket==EBasket::Sold)
                        {
                            Reply=Next?TEXT("Your fish took the salt well. Have you brought more?"):TEXT("I had a buyer for your catch before you turned around.");
                            UE_LOG(LogTemp,Display,TEXT("BASKET consequence %s day=%d"),Next?TEXT("sold_standing"):TEXT("sold_greet"),Folk->Date);
                        }
                        else if(Story->FirstBasket==EBasket::Shared)
                            Reply=TEXT("I waited for your basket. Next time tell me if your mother needs it.");
                        Story->NahumGreetDay=Folk->Date;
                    }
                    if(Reply)
                    {
                        Story->Bark(TEXT("trader"),Reply);
                        LakeVoices::Say(this,*F,Reply);Checkpoint();return true;
                    }
                }
                Story->Begin(TEXT("trade_greet"),{});
                return true;
            }
        }
        else if(!Own(*F))
        {
            Prompt=Named+TEXT("     E   Talk");
            if(H.bUse)
            {
                Opens0(*Lines0(TEXT("talk")),Chats,Who0);
                // Hamutal hears it at home that night. Preserve the normal talk knot after her line.
                if(!Abroad&&F->House==TEXT("W3")&&F->Name==TEXT("Hamutal")&&!Story->bHamutalHeard&&
                   Story->MarketShower!=ULakeStory::EShower::None&&Folk->Date>Story->ShowerDay)
                {
                    Story->bHamutalHeard=true;
                    Story->Bark(TEXT("townsfolk"),Story->MarketShower==ULakeStory::EShower::Helped?
                        TEXT("Nahum came home laughing. He says you fish better on dry land."):
                        Story->bNahumMadeWhole?TEXT("The salter took your fish. We've still got the jars."):
                        TEXT("We picked sand out of the salt till the lamp went out."));
                    Checkpoint();
                }
                return true;
            }
        }
    }
    if(Calm<=0)
    {
        // Somebody he passes says a word to him, once in a day.
        for(int32 I=0;I<Around().People.Num();++I)
        {
            const FDweller& D=Around().People[I];if(Own(D)||!About(D)||Greeted.Contains(D.Name))continue;const FVector To=D.Now.GetLocation()-At;
            if(D.bCounter&&(D.TradeTask||D.Way.Num()||D.bPivoting||D.Linger>0))continue;
            if(To.Size2D()>330||FMath::Abs(To.Z)>250||(To.GetSafeNormal2D()|Way.GetSafeNormal2D())<.35f)continue;
            if(!Around().Sees(Eyes,D))continue;
            // On the Sabbath, on its eve, and on market days they have that to speak of.
            const int32* W=Story->Wanted.Find(TEXT("antipas"));const bool bFree=!W||*W<=0;const float H0=Folk->Hour;
            const TCHAR* Day0=!bFree||!D.Rest.Num()?nullptr:bRest?TEXT("greet_sabbath"):FMath::FRand()<.5f?nullptr:Folk->Date%7==6&&H0>13.5f&&H0<18.4f?TEXT("greet_eve"):Folk->Market()&&H0<13?TEXT("greet_market"):nullptr;
            if(!Abroad&&Story->FirstBasket==EBasket::Shared&&Folk->Date==Story->BasketDay+1&&!Story->bBasketNeighborHeard&&!IsMother(D)&&!IsNahum(D)){Story->bBasketNeighborHeard=true;Me->Notice=FString::Printf(TEXT("%s: Smelled fish cooking at Miriam's - good on you for bringing it home."),*D.Name);Me->NoticeLeft=7;Checkpoint();UE_LOG(LogTemp,Display,TEXT("BASKET consequence shared_neighbor who=%s day=%d"),*D.Name,Folk->Date);}Greeted.Add(D.Name);Calm=26;Opens0(Day0?Day0:*Lines0(TEXT("greet")),Greets,I);return true;
        }
    }
    if(Hum<=0)
    {
        // Two who stand together talk as he comes by.
        Hum=1;TArray<int32> Near0;
        const auto Attend=[&](int32 A,int32 B)
        {
            Pair=B;
            FDweller &X=Around().People[A],&Y=Around().People[B];
            X.Partner=B;Y.Partner=A;
            X.bKept=Y.bKept=true;
            LastExchange=X.Name+TEXT("/")+Y.Name;
        };
        if(Abroad)
        {
            // In the other towns the story says by name who is talking.
            for(int32 I=0;I<Abroad->People.Num();++I){const FDweller& D=Abroad->People[I];const float Off=FVector::Dist2D(D.Now.GetLocation(),At);if(D.bTells&&About(D)&&!D.Way.Num()&&Off<1100&&Off>200)Near0.Add(I);}
            if(Near0.Num()<2)return true;
            Hum=80;Calm=FMath::Max(Calm,16.f);Opens0(*Lines0(TEXT("gossip")),Gossips,Near0[0]);Attend(Near0[0],Near0[1]);return true;
        }
        for(int32 I=0;I<Around().People.Num();++I)
        {
            const FDweller& D=Around().People[I];
            if(D.bCounter&&(D.TradeTask||D.Visitor.Remaining>0.||D.bPivoting||D.Linger>0))continue;
            if(!Own(D)&&About(D)&&!D.Way.Num()&&FVector::Dist2D(D.Now.GetLocation(),At)<950)Near0.Add(I);
        }
        int32 First=-1,Second=-1;float Best=5000;
        for(int32 A:Near0)for(int32 B:Near0)
        {
            const FDweller &X=Around().People[A],&Y=Around().People[B];if(Woman(X)||!Woman(Y)||FVector::Dist2D(X.Now.GetLocation(),Y.Now.GetLocation())>430)continue;
            if(FVector::Dist2D((X.Now.GetLocation()+Y.Now.GetLocation())/2,At)<260)continue;
            const float Gap=FVector::Dist2D(X.Now.GetLocation(),Y.Now.GetLocation());
            const float Cost=FMath::Abs(Gap-160.f)+(LastExchange==X.Name+TEXT("/")+Y.Name?600.f:0.f);
            if(Cost>=Best||(!bAuto&&(Gap<60||X.bAsked||Y.bAsked||!Around().Sees(X.Now.GetLocation()+FVector(0,0,130*X.Size),Y))))continue;
            First=A;Second=B;Best=Cost;
        }
        if(First>=0)
        {
            const FDweller &X=Around().People[First],&Y=Around().People[Second];
            Hum=80;Calm=FMath::Max(Calm,16.f);Story->Mark(TEXT("salome_near"),Y.Name==TEXT("Salome"));Opens0(TEXT("gossip"),Gossips,First);Attend(First,Second);Story->Voices.Add(TEXT("townsman"),X.Name);Story->Voices.Add(TEXT("townswoman"),Y.Name);return true;
        }
    }
    return true;
}
void ATownDay::Tries(FHands& H,float Dt)
{
    // -LakeTalk: the test goes round the town, and does each of these with somebody.
    static const bool bTalk=Opening()==TEXT("talk");if(!bTalk)return;
    struct FTry{const TCHAR *Who,*Picks;float Hour;};
    static const FTry All[]={{TEXT("Malluch"),TEXT("0 1 2 3"),9.6f},{TEXT("Obed"),TEXT("0 0 4"),9.6f},{TEXT("Nahum"),TEXT("sell bargain more sell a done"),9.8f},{TEXT("Merab"),TEXT("less a ask 0 2 b done"),10},{TEXT("Hilkiah"),TEXT("less done"),10.2f},{TEXT("Shallum"),TEXT("0 1 3"),10.4f},{TEXT("Raddai"),TEXT("1 0 4"),10.6f},{TEXT("Nebat"),TEXT("0 1 3"),10.9f},{TEXT("Asher"),TEXT("0 1 3"),11},{TEXT("Miriam"),TEXT("one all"),13.2f},{TEXT("*"),TEXT(""),10.2f}};
    // On the Sabbath: the reading, then a conversation with the oil seller, who sells nothing.
    static const FTry Holy[]={{TEXT("Yoezer"),TEXT(""),8.9f},{TEXT("Merab"),TEXT("0"),12.9f}};
    const bool bHolds=Folk->Date%7==0;const int32 Many=bHolds?UE_ARRAY_COUNT(Holy):UE_ARRAY_COUNT(All);if(Trial>=Many)return;
    const FTry& T=bHolds?Holy[Trial]:All[Trial];TArray<FString> Picks;FString(T.Picks).ParseIntoArray(Picks,TEXT(" "));Since+=Dt;
    int32 Who0=-1;const bool bPair=T.Who[0]=='*';for(int32 I=0;I<Folk->People.Num();++I)if(Folk->People[I].Name==T.Who)Who0=I;
    const auto Next=[&](const TCHAR* How){UE_LOG(LogTemp,Display,TEXT("TOWN try %s: %s"),T.Who,How);++Trial;Since=0;Step0=0;bPlaced=false;if(Trial>=Many){UE_LOG(LogTemp,Display,TEXT("TOWN talk finished, purse %d, pot %d, fish %d, lines %d"),Story->Number(TEXT("purse")),Story->Number(TEXT("pot")),Story->Number(TEXT("fish")),Story->Lines);FPlatformMisc::RequestExit(false);}};
    if(!bPlaced)
    {
        bPlaced=true;Since=0;Step0=0;if(Speech!=Quiet)Hushes();Folk->Jump(T.Hour);Now=TownSky(Folk->Hour);Calm=bPair?99:0;Hum=bPair?0:99;Greeted.Reset();
        if(bPair){for(int32 A=0;A<Folk->People.Num();++A)for(int32 B=0;B<Folk->People.Num();++B){const FDweller &X=Folk->People[A],&Y=Folk->People[B];if(Who0<0&&!Own(X)&&!Own(Y)&&About(X)&&About(Y)&&!Woman(X)&&Woman(Y)&&!X.Way.Num()&&!Y.Way.Num()&&FVector::Dist2D(X.Now.GetLocation(),Y.Now.GetLocation())<430)Who0=A;}}
        if(Who0<0||!About(Folk->People[Who0])){UE_LOG(LogTemp,Error,TEXT("TOWN %s is not about at %.1f"),T.Who,T.Hour);Next(TEXT("not there"));return;}
        const FDweller& Target=Folk->People[Who0];
        const FTransform& P=Target.Now;Me->bSeated=true;Me->SetActorEnableCollision(false);
        const FVector Ahead=P.GetRotation().RotateVector(FVector(0,1,0));
        FVector From=P.GetLocation()+Ahead*(bPair?430:195)+FVector(0,0,88);
        if(bHolds&&!bPair)
        {
            // People gather closely at the synagogue. Do not start on the
            // opposite side of a wall or with another worshipper in the way.
            const FVector Aim=P.GetLocation()+FVector(0,0,(Target.Doing==1?115:130)*Target.Size);
            for(float Angle:{0.f,45.f,-45.f,90.f,-90.f,135.f,-135.f,180.f})
            {
                const FVector Candidate=P.GetLocation()+Ahead.RotateAngleAxis(Angle,FVector::UpVector)*140+FVector(0,0,88);
                const FVector Eye0=Candidate+FVector(0,0,72);
                if(Folk->Facing(Eye0,(Aim-Eye0).GetSafeNormal())==&Target){From=Candidate;break;}
            }
        }
        Me->SetActorLocation(From);Look(P.GetLocation()+FVector(0,0,130));return;
    }
    if(Speech==Quiet&&Who0>=0&&(!Step0||bHolds))Look(Folk->People[Who0].Now.GetLocation()+FVector(0,0,(Folk->People[Who0].Doing==1?115:130)*Folk->People[Who0].Size));
    if(bPair){if(Speech==Gossips)Step0=1;if(Step0&&Speech==Quiet)Next(TEXT("overheard"));else if(Since>60){UE_LOG(LogTemp,Error,TEXT("TOWN nobody gossips"));Next(TEXT("silence"));}return;}
    if(bHolds&&Trial==0){if(bAttended)Next(TEXT("heard the reading"));else if(Since>90){UE_LOG(LogTemp,Error,TEXT("TOWN nobody reads"));Next(TEXT("silence"));}else if(Speech==Greets&&Shots<3&&Since>4+9*Shots)Shot(TEXT("reading"));return;}
    if(bHolds&&Speech==Trades){UE_LOG(LogTemp,Error,TEXT("TOWN %s sells on the Sabbath"),T.Who);Next(TEXT("trade"));return;}
    if(bHolds&&Speech==Chats&&Talker!=Who0){UE_LOG(LogTemp,Error,TEXT("TOWN spoke to the wrong person instead of %s"),T.Who);Next(TEXT("wrong speaker"));return;}
    // The word in passing first, then E, then each choice in its turn.
    if(Speech==Greets){Step0=FMath::Max(Step0,1);if(Shots<3&&Since>1.2f)Shot(*FString::Printf(TEXT("greet_%s"),T.Who));return;}
    if(Speech==Quiet)
    {
        if(Step0>=2){Next(TEXT("talked"));return;}
        if(Since>2.5f)H.bUse=int32(Since*4)%2==0;if(Since>40){UE_LOG(LogTemp,Error,TEXT("TOWN cannot speak to %s: %s"),T.Who,*Prompt);Next(TEXT("nothing"));}return;
    }
    if(Step0<2)Step0=2;
    if(!Story->Choices.Num()){Hold0=0;return;}
    if((Hold0+=Dt)<.9f)return;Hold0=0;const int32 K=Step0-2;++Step0;if(Trial<4&&K==0)Shot(*FString::Printf(TEXT("talk_%s"),T.Who));
    if(K>=Picks.Num()){H.Pick=Story->Choices.Num()-1;return;}
    if(Menu.Num()){const int32 M=Menu.IndexOfByKey(Picks[K]);if(M<0)UE_LOG(LogTemp,Error,TEXT("TOWN %s has no '%s'"),T.Who,*Picks[K]);H.Pick=M<0?Menu.Num()-1:M;}else H.Pick=FMath::Min(FCString::Atoi(*Picks[K]),Story->Choices.Num()-1);
}
