#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "LakeMission.h"
#include "LakePerformance.h"
#include "MarketMorning.h"
#include "NoQuestionsAsked.h"
#include "SceneTypes.h"
#include "Townsfolk.generated.h"

/** The light over the town at an hour of the day. */
FLakeMood TownSky(float Hour);

/** One of the five joined bodies, ready to be drawn many times over, and what moves its limbs: standing, walking, sitting. */
bool LakeBody(AActor* On,int32 Kind,class UInstancedSkinnedMeshComponent*& Body,class UAnimSequenceTransformProviderDataInstance*& Limbs,float& Hips);

/** One of the people who live in the town, and where he is in his day. */
struct FDweller
{
    struct FStop{float From=0;int32 Spot=0;};
    FString Name,Work,House;
    /** Standing still to speak with the player. */
    bool bKept=false;
    /** One of those whose talk is overheard. */
    bool bTells=false;
    /** Waiting for the player with a mission of his own just now, so not also about his day. */
    bool bHidden=false;
    /** Reads to the town on the Sabbath. */
    bool bReads=false;
    /** Place is the spot he is at, or on his way to. Load is what he has in his hands: a jar, a basket, the night's fish, or a scroll. Boat is the one he fishes from, and Bench his seat in it. */
    int32 Kind=0,Track=-1,Place=-1,Doing=-1,Step=0,Load=0,Boat=-1,Bench=0;
    float Size=1,Pace=120,Side=0,Settle=1,Waits=0;
    float ToNextSandal=0;
    // Local support during a transition between the walking and waiting grips.
    FVector JarSeat=FVector::ZeroVector;
    // Personal timing is independent of body type and track allocation.
    FRandomStream Rhythm;
    int32 Partner=-1,Beat=-1,Prior=-1,Clip=-1;
    float Linger=0,Elapsed=0,Duration=0,Look=0,Lean=0,Speed=0,Rate=0,YieldFor=0;
    bool bOffer=false,bAtStall=false,bOnWatch=false;
    // Brief errands use the walk controller but never replace the day's stop.
    enum class EErrand : uint8 { Home, Outbound, Attending, Returning };
    EErrand Errand=EErrand::Home;
    float Due=0,StudyYaw=0,StudyFor=0,LastBearing=-720;
    FVector2D Visit=FVector2D::ZeroVector;
    int32 LastNeighbor=-1;
    // 1 sort, 2 inspect, 3 present, 4 count, 5 wipe. Zero releases both hands.
    int32 TradeTask=0,PreviousTask=0,OlderTask=0;
    float TradePhase=0,TradeSide=1,TradeDuration=0,TradeDelay=0;
    bool bCounter=false;
    bool bLostAfternoon=false;
    FResidentTurn CounterTurn;
    LakePerformance::FVisitor Visitor;
    bool bPivoting=false;
    FVector3f TradeDye=FVector3f(.56f,.455f,.305f);
    TWeakObjectPtr<class USkeletalMeshComponent> CounterBody;
    // Foreground walkers still use the crowd's timeline and scheduled route.
    TWeakObjectPtr<class USkeletalMeshComponent> StrideBody;
    float StrideBlendLeft=0;
    /** The day he is having, and the kinds there are: a working day, the eve of the Sabbath, the Sabbath, and a market day. Those with no days of their own for these have only the first. */
    TArray<FStop> Day,Week,Eve,Rest,Fair;
    FPrimitiveInstanceId Id;
    FTransform Now=FTransform::Identity,From=FTransform::Identity;
    TArray<FVector2D> Way;
    TFuture<TArray<FVector2D>> Finding;
    bool bAsked=false,bMoved=false;
};

/** Everyone in the town. All who share a body are drawn together, and the graphics card moves their limbs. */
UCLASS()
class ATownsfolk : public AActor
{
    GENERATED_BODY()
public:
    ATownsfolk();
    /** False when the town has no people in this build. */
    bool Open(const ALakeMission& Of,const TCHAR* Town=TEXT("capernaum"));
    /** Finds the walking map of one of the other towns, or of all of them, and keeps it. */
    static void Charts(const ALakeMission& Of,const FString& Town);
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Why) override;
    /** Goes straight to an hour, with everyone as far along his way as he would be. */
    void Jump(float To);
    /** Hides or shows one of them, by house and name. */
    void Veil(const TCHAR* Name,bool bOn);
    /** The one the player is looking at, close by. */
    const FDweller* Facing(const FVector& Eye,const FVector& Way) const;
    /** Sees whether everyone can get to everywhere his day takes him. */
    void TryAll();
    float Hour=6;
    /** Which day it is, by the story's count. The first is the first day of the week, and every seventh is the Sabbath. */
    int32 Date=1;
    void Turn(int32 To);
    /** Trouble in the street: everyone goes home and stays there. */
    void Indoors();
    /** Nobody whose day brings him this near to a place, in metres. */
    void Clear(FVector2D Of,float Far);
    /** From the sunset before it to its own. */
    bool Sabbath() const {return Date%7==6&&Hour>=18.4f||Date%7==0&&Hour<18.4f;}
    bool Market() const {return Date%7==2||Date%7==5;}
    /** Its boats go out at night, with those who fish from them. */
    bool bBoats=false;
    /** Whether no wall stands between. */
    bool Sees(const FVector& Eye,const FDweller& D) const;
    /** Game hours to a second. A day is 48 minutes. */
    static constexpr float Pace=1/120.f;
    TArray<FDweller> People;
    /** Those the story has taken out of the town. */
    TSet<FString> Gone;
    /** Takes out those who are dead, or away, by now. */
    void Without(const ULakeStory& Story);
    struct FSpot{FVector2D At=FVector2D::ZeroVector;float Z=0,Yaw=0;int32 Do=0;bool bSeat=false,bCounter=false;float Across=0;};
    TArray<FSpot> Spots;
    struct FView{FString Name;float Hour=0;FVector Eye=FVector::ZeroVector,At=FVector::ZeroVector;};
    TArray<FView> Views;
    TArray<FVector> Lamps;
    FLakePaths Paths;
    int32 Walking=0,Out=0;
private:
    int32 StopAt(const FDweller& D,float At) const;
    struct FSmack{TWeakObjectPtr<USceneComponent> Root;TWeakObjectPtr<class UPointLightComponent> Lamp;TWeakObjectPtr<UDynamicMeshComponent> Flame;FVector Moored=FVector::ZeroVector,Out=FVector::ZeroVector;FTransform At;int32 Crew=0;};
    TArray<FSmack> Smacks;
    /** Puts the boats where they are at this hour. */
    void Fishes();
    /** What he carries from one place to the next. */
    int32 Bears(const FDweller& D,int32 From,int32 To) const;
    /** What he has by him when he is there. */
    int32 Holds(const FDweller& D) const;
    void Settles(FDweller& D,const FSpot& S,float Blend);
    bool VisitNearby(FDweller& D,const FSpot& S,const FVector& Player);
    void TradeAtCounter(FDweller& D,float Dt,const FVector& Player);
    void FindCounters();
    void UpdateTraders(float Dt,const FVector& Player);
    void UpdateStrideLinen(const FVector& Player);
    TSet<int32> Wells,Buys,Catch,Pitches;      // Pitches: where somebody sits by his goods on a market day
    /** What he has laid out in front of him there. */
    void Wares(const FDweller& D,TArray<FTransform>* Lay) const;
    TWeakObjectPtr<const ALakeMission> Over;
    float Rock=0;
    UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Goods;
    FTransform Pose(const FDweller& D,const FSpot& S) const;
    TArray<FVector2D> Route(const FDweller& D,FVector2D From,const FSpot& To) const;
    void Play(FDweller& D,int32 Move,float Blend);
    void Show(FDweller& D,const FTransform& At);
    UPROPERTY() TArray<TObjectPtr<class UInstancedSkinnedMeshComponent>> Bodies;
    UPROPERTY() TArray<TObjectPtr<class UAnimSequenceTransformProviderDataInstance>> Limbs;
    TArray<float> Hips;
    TMap<int32,TArray<FVector>> JarCradles;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Seats;
};

/** The town with no mission running: its day goes round, and he is free in it. */
UCLASS()
class ATownDay : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    /** After the third mission, with his sister gone and the roads open to him. */
    bool bAfter=false;
    void Checkpoint();
    void SyncBasketProps();
    TArray<TWeakObjectPtr<UStaticMeshComponent>> BasketProps;
    bool TickMarketShower(float Dt,const FHands& H);
    bool FindFishStall();
    FTransform FishStall=FTransform::Identity;
    int32 FishSeller=INDEX_NONE;
    FVector ShowerSound=FVector::ZeroVector;
    // The flock and the approaching donkey hear the same local spill.
    double ShowerSplashAt=-100.;
    void SyncShowerProps();
    bool bShowerActive=false,bShowerBirds=false,bShowerDonkey=false;
    float ShowerTime=0.f,ShowerWarm=0.f;
    bool bPackedShower=false;
    TWeakObjectPtr<UStaticMeshComponent> ShAwning,ShBasket,ShFishA,ShFishB;
    TWeakObjectPtr<UDynamicMeshComponent> ShSpill;
    void SaveAfterLanding(){SaveIn=FMath::Min(SaveIn,.78f);}
    static FVector2D Bed(){return Town(-27.45,16.04);}
    void Food(TArray<FVector>& Out) const;
    float TimeOfDay() const {return Folk?Folk->Hour:Opens;}
    bool Occupied() const {return Speech!=0||Asked>=0||Led>=0||Leaves||bBed||Lesson>=0||Until>=0;}
    virtual void Awaits(TArray<FVector>& Out) const override;
    /** The hour it opens at, when a mission before it says so. */
    float Opens=-1;
    /** Written over the town as it opens. */
    FString Heading;
private:
    /** Those who wait for him with one of the missions in LakeOffers, and whatever they have with them. */
    struct FParty{int32 Offer=0;bool bMade=false,bToday=true,bVeils=false;TArray<FLakePerson> Who;FLakeHorse Donkey;TArray<TWeakObjectPtr<UStaticMeshComponent>> Things;};
    void RollDay();
    void Dismiss();
    bool RestOrStudy(float Dt);
    FVector MatLocation=FVector::ZeroVector;
    bool bBed=false,bOffered=false;
    int32 Lesson=-1;
    float SaveIn=20.f;
    void Gathers();
    /** Those of one party, once he is near enough to see them. */
    void Makes(FParty& P);
    void Lets(FParty& P);
    /** False once one of them has led him away. */
    bool Called(float Dt);
    TArray<FParty> Parties;
    int32 Led=-1,Sought=-1;
    // ---- in TownTalk.cpp: a word in passing, talk, gossip overheard, trade, and work ----
    bool Talks(float Dt);
    void Tries(FHands& H,float Dt);
    /** What the town thinks of him, -2 to 2. */
    int32 Standing() const;
    void Rises();
    /** Writes over the town what kind of day it is. */
    FString Named(const FString& Part) const;
    void Opens0(const TCHAR* Knot,int32 How,int32 Who0);
    void Hushes();
    void Wares0();
    int32 Price(int32 Base) const;
    void Chose(int32 Pick);
    // ---- in OtherTowns.cpp: the five other towns, whose people are there while he is near ----
    void Travels();
    /** Goes to each of the other towns and speaks with somebody there. False once it is done. */
    bool Tours(FHands& H,float Dt);
    /** Those about him: Capernaum's people, or those of the town he is in. */
    ATownsfolk& Around() const {return Abroad?*Abroad:*Folk;}
    UPROPERTY() TObjectPtr<ATownsfolk> Abroad;
    int32 Town0=-1;
    /** Those that have no people in this build. */
    TSet<int32> Lacks;
    /** Past the border, where Antipas's men cannot follow. */
    bool Beyond() const;
    /** The start of the names of a town's lines. */
    FString Lines0(const TCHAR* Knot) const;
    int32 Speech=0,Talker=-1,Pair=-1,Told=0,Trial=0,Step0=0;
    FString LastExchange;
    // A returning buyer resumes a page, never a selection, transaction or Ink choice.
    FString AbandonedStall;
    int32 AbandonedDay=-1,AbandonedPage=0;
    float AbandonedUntil=0;
    float Calm=6,Hum=12,Since=0,Hold0=0,Last=-1;
    /** The scroll is being read to the town, he has heard it to the end today, and whether it is the Sabbath. */
    bool bReading=false,bAttended=false,bHoly=false;
    bool bLess=false,bMore=false,bHaggled=false,bAsksLess=false,bDealt=false,bWorked=false,bPlaced=false;
    TSet<FString> Greeted;
    TArray<FString> Menu;
    FString Asked0;
    /** Where he goes once the screen is dark. */
    UPROPERTY() TObjectPtr<UClass> Leaves;
    /** Everybody here gives way to the next thing. */
    void Into(UClass* Kind);
    void Lights(float Dt);
    /** Those who wait for him with a mission of their own, each at his own hours. False once one of them has led him away. */
    bool Meet(float Dt);
    UPROPERTY() TObjectPtr<ATownsfolk> Folk;
    UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> Lit;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Flames;
    virtual void Burning(TArray<FVector>& Out) const override;
    /** Says who waits for him, and where. */
    void Tasks();
    /** Whether he still has the tablet. */
    bool Keeps() const;
    TArray<FLakePerson> Leads;
    // Only standing leads can step away. Keep the original meeting locations
    // and prompt reach independent of ambient movement.
    struct FWatch
    {
        FVector Home=FVector::ZeroVector,Lookout=FVector::ZeroVector;
        float Due=0,Speed=0;
        int32 Visits=0;
        enum EPhase { Waiting, Walking, Surveying, Returning } Phase=Waiting;
    };
    FWatch Watch[6];
    bool WatchRoad(int32 Index,FLakePerson& Person,const FVector& Player,float Dt);
    FReedLanding Landing;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Tablet;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Copy;
    /** Who has been turned down today, who is speaking to him now, and whom the test goes to. */
    TSet<int32> Not;
    int32 Asked=-1,Tried=-1;
    TArray<int32> Which;
    float Until=-1,Search=0;
    int32 View=-1;
};
