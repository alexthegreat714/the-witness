#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "LakeErrand.generated.h"
class ALakeErrand;

/** One of the side quests: who has it for him, and where. Each is written as a list of parts in one of the LakeTales files. */
struct FLakeTale{FLakeOffer Offer;void (*Write)(ALakeErrand& E);};
const TArray<FLakeTale>& LakeTales();
/** What happens on the roads and in the towns on some days. */
const TArray<FLakeTale>& LakeChances();

/** Somebody in a part: whose body and cloth, where he is, what he looks at, and how he holds himself. */
struct FLakeCast{const TCHAR *Name,*Body,*Dress;FVector2D At,Faces;const TCHAR* Pose=TEXT("");float Size=1;bool bSoldier=false;};
/** An animal in a part. Pose is Feeds, Dead or Hidden. */
struct FLakeWild{const TCHAR *Name,*Kind;FVector2D At,Faces;const TCHAR* Pose=TEXT("");float Size=1;};
struct FLakeCreature
{
    FLakeHorse Horse;FString Kind;TArray<TWeakObjectPtr<UDynamicMeshComponent>> Eyes;
    float Tall=.5f,Half=10,Size=1,Yaw=0,Pace=0,Rest=0,Beat=0,Round=0;
    FVector2D At=FVector2D::ZeroVector,Home=FVector2D::ZeroVector;
    TArray<FVector2D> Way;
    int32 Next=0,Phase=0;uint64 Frame=0;float Cry=4;
    bool bLoop=false,bDead=false,bGone=false,bFeeds=false,bLow=false,bLeaves=false;
};
struct FLakeThing{const TCHAR* Name;FVector2D At,Faces=FVector2D(1e9,1e9);float Up=0,Size=1;bool bSolid=false;};

/** One of the ways he can go from here: a place, the part it leads to, and what he reads there. */
struct FLakeWay{FVector2D At;const TCHAR *Part,*Prompt;};

struct FLakeStep
{
    enum EDo{Say,Until,Go,Send,Come,Beside,Chase,Hide,Flee,Hold,Carry,Fight,Row,Which,Do,If,To,Wait,End,Knack,Seek,Climb,Race,Wade,Charge,Sling,Wrestle,Dive};
    EDo What=Do;
    FVector2D A=FVector2D::ZeroVector,B=FVector2D::ZeroVector;
    float Reach=2.2f,Secs=0,Pace=150;
    int32 N=0;
    bool bRun=false,bPatrol=false;
    FString Who,Knot,Goal,Other;
    TArray<FString> Names;
    TArray<FVector2D> Way;
    TArray<FLakeWay> Ways;
    TFunction<bool()> Is;
    TFunction<void()> Then;
};

/** One place and hour, who is there, and what happens in it, in order. Places are in town metres. */
struct FLakePart
{
    FString Name,Card;
    float Hour=9;
    FVector2D Low=FVector2D::ZeroVector,High=FVector2D::ZeroVector,At,Look;
    bool bAlone=false,bSky=false;
    /** The height in metres of a ledge that hangs over the slope, for a part that goes on there. */
    float Shelf=-1e6;
    FLakeMood Sky;
    TArray<FLakeCast> Men;
    TArray<FLakeThing> Things;
    struct FFire{FVector2D At;float Up,Candelas,Size;};
    TArray<FFire> Fires;
    struct FRing{FVector2D At;int32 Count;float Wide;int32 Seed;};
    TArray<FRing> Rings;
    TArray<FLakeStep> Steps;
    TArray<FLakeWild> Beasts;
    /** Where the barley is down, and what lies there instead. */
    struct FBare{FVector2D At;float Wide;const TCHAR* Piece;};
    TArray<FBare> Bare;
    TFunction<void()> Sets;
    TFunction<void(float)> Meanwhile;

    /** Corners on the lake map in metres, for anywhere but Capernaum. */
    FLakePart& In(FVector2D L,FVector2D H){Low=L;High=H;return *this;}
    FLakePart& Alone(){bAlone=true;return *this;}
    FLakePart& Night();
    /** Rain, wind, and hardly any light. */
    FLakePart& Storm();
    FLakePart& Ledge(float Metres0){Shelf=Metres0;return *this;}
    FLakePart& Cast(TArray<FLakeCast> C){Men.Append(C);return *this;}
    FLakePart& Has(TArray<FLakeThing> C){Things.Append(C);return *this;}
    FLakePart& Fire(FVector2D P,float Up=45,float Candelas=8,float Size=14){Fires.Add({P,Up,Candelas,Size});return *this;}
    FLakePart& Wild(TArray<FLakeWild> W){Beasts.Append(W);return *this;}
    FLakePart& Mown(FVector2D P,float Wide,const TCHAR* Piece){Bare.Add({P,Wide,Piece});return *this;}
    /** Those who stand about. */
    FLakePart& Folk(FVector2D P,int32 Count,float Wide,int32 Seed=7){Rings.Add({P,Count,Wide,Seed});return *this;}
    FLakePart& Set(TFunction<void()> F){Sets=MoveTemp(F);return *this;}
    FLakePart& While(TFunction<void(float)> F){Meanwhile=MoveTemp(F);return *this;}

    FLakeStep& Add(FLakeStep::EDo What){FLakeStep& S=Steps.AddDefaulted_GetRef();S.What=What;return S;}
    /** A part of the script, begun once he has come up to somebody, or at once. It gives way at any of the lines in Waits. */
    FLakePart& Say(const TCHAR* Knot,const TCHAR* Who=TEXT(""),TArray<FString> Waits={},const TCHAR* Goal=TEXT("")){FLakeStep& S=Add(FLakeStep::Say);S.Knot=Knot;S.Who=Who;S.Names=MoveTemp(Waits);S.Goal=Goal;S.Reach=3.1f;return *this;}
    /** The line that waited is said, and what follows it. */
    FLakePart& On(){Add(FLakeStep::Until);return *this;}
    FLakePart& Go(FVector2D To,const TCHAR* Goal,float Reach=2.4f){FLakeStep& S=Add(FLakeStep::Go);S.A=To;S.Goal=Goal;S.Reach=Reach;return *this;}
    /** Somebody sets off, and nobody waits for him. */
    FLakePart& Send(const TCHAR* Who,FVector2D To,float Pace=150,bool bRun=false){FLakeStep& S=Add(FLakeStep::Send);S.Who=Who;S.A=To;S.Pace=Pace;S.bRun=bRun;return *this;}
    FLakePart& Come(const TCHAR* Who){Add(FLakeStep::Come).Who=Who;return *this;}
    /** Side by side with somebody who knows the way. Knot begins as they set off, and "go" lets a line that waits be said. */
    FLakePart& Beside(const TCHAR* Who,FVector2D To,const TCHAR* Goal,float Pace=130,const TCHAR* Knot=TEXT("")){FLakeStep& S=Add(FLakeStep::Beside);S.Who=Who;S.A=To;S.Goal=Goal;S.Pace=Pace;S.Knot=Knot;return *this;}
    /** After somebody who runs from place to place. */
    FLakePart& Chase(const TCHAR* Who,TArray<FVector2D> Way,const TCHAR* Goal,float Pace=400){FLakeStep& S=Add(FLakeStep::Chase);S.Who=Who;S.Way=MoveTemp(Way);S.Goal=Goal;S.Pace=Pace;return *this;}
    /** To a place, past those who must not see him. */
    FLakePart& Hide(FVector2D To,TArray<FString> From,const TCHAR* Goal,float Range=11){FLakeStep& S=Add(FLakeStep::Hide);S.A=To;S.Names=MoveTemp(From);S.Goal=Goal;S.Reach=Range;return *this;}
    /** Runs for it, with these behind him. Whoever comes up with him has to be fought off. */
    FLakePart& Flee(TArray<FString> From,FVector2D To,const TCHAR* Goal,float Pace=430){FLakeStep& S=Add(FLakeStep::Flee);S.A=To;S.Names=MoveTemp(From);S.Goal=Goal;S.Pace=Pace;return *this;}
    /** After somebody he will not catch, who waits when he falls behind. */
    FLakePart& After(const TCHAR* Who,TArray<FVector2D> Way,const TCHAR* Goal,float Pace=440){Chase(Who,MoveTemp(Way),Goal,Pace);Steps.Last().bPatrol=true;return *this;}
    /** Strikes when a mark that runs to and fro is in its place, as often as it takes: a lock, a throw, a cut. Too many misses lead to Fails, or it begins again. */
    FLakePart& Knack(FVector2D At0,const TCHAR* Prompt,int32 Count,const TCHAR* Goal,float Fast=.62f,float Wide=.17f,int32 Misses=3,const TCHAR* Fails=TEXT("")){FLakeStep& S=Add(FLakeStep::Knack);S.A=At0;S.Other=Prompt;S.N=Count;S.Goal=Goal;S.Secs=Fast;S.Pace=Wide;S.Reach=Misses;S.Names={Fails};return *this;}
    /** Looks about for himself. Each place begins its part of the script, once, and one without any is the way out. */
    FLakePart& Seek(TArray<FLakeWay> W,const TCHAR* Goal){FLakeStep& S=Add(FLakeStep::Seek);S.Ways=MoveTemp(W);S.Goal=Goal;return *this;}
    /** On a rope from one place to another above or below it, whose floor is so many metres up. */
    FLakePart& Climb(FVector2D From,FVector2D To0,float Metres0,const TCHAR* Goal,const TCHAR* Knot=TEXT("")){FLakeStep& S=Add(FLakeStep::Climb);S.A=From;S.B=To0;S.Secs=Metres0;S.Goal=Goal;S.Knot=Knot;return *this;}
    /** Rows a leg of a race, on the lake map, until so many metres are left. The boats stay where they are for the next. */
    FLakePart& Race(FVector2D From,FVector2D To0,const TCHAR* Goal,float Theirs=300,float Left=14,const TCHAR* Knot=TEXT(""),TArray<FString> Waits={}){FLakeStep& S=Add(FLakeStep::Race);S.A=From;S.B=To0;S.Goal=Goal;S.Pace=Theirs;S.Reach=Left;S.Knot=Knot;S.Names=MoveTemp(Waits);return *this;}
    /** A boat comes after them out of the reeds, and must not catch up. */
    FLakePart& Outrow(FVector2D From,FVector2D To0,const TCHAR* Goal,float Theirs=300,const TCHAR* Knot=TEXT(""),TArray<FString> Waits={}){Race(From,To0,Goal,Theirs,14,Knot,MoveTemp(Waits));Steps.Last().bRun=true;return *this;}
    /** Rows to a place that nothing marks, and goes over the side there. */
    FLakePart& Search(FVector2D From,FVector2D To0,const TCHAR* Goal){FLakeStep& S=Add(FLakeStep::Row);S.A=From;S.B=To0;S.Goal=Goal;S.N=1;return *this;}
    /** Down to the lake bed from the boat. A place whose part begins with ! only says something. */
    FLakePart& Dive(TArray<FLakeWay> W,const TCHAR* Goal){FLakeStep& S=Add(FLakeStep::Dive);S.Ways=MoveTemp(W);S.Goal=Goal;return *this;}
    /** With a spear, against a beast that comes at him head down. */
    FLakePart& Charge(const TCHAR* Beast,int32 Hits,const TCHAR* Goal){FLakeStep& S=Add(FLakeStep::Charge);S.Other=Beast;S.Who=Beast;S.N=Hits;S.Goal=Goal;return *this;}
    /** With a sling, against those that come for the fold, and may get in Lost times. The one called torn ends it. */
    FLakePart& Sling(TArray<FString> At0,FVector2D Fold,const TCHAR* Goal,int32 Lost=4){FLakeStep& S=Add(FLakeStep::Sling);S.Names=MoveTemp(At0);S.A=Fold;S.Goal=Goal;S.N=Lost;return *this;}
    /** The same, at jars set up so high. */
    FLakePart& Aims(TArray<FVector2D> Jars,float Up,const TCHAR* Goal){FLakeStep& S=Add(FLakeStep::Sling);S.Way=MoveTemp(Jars);S.Secs=Up;S.Goal=Goal;return *this;}
    /** Chest to chest in a ring, for so many throws. If he is thrown so often himself it leads to Fails. */
    FLakePart& Wrestle(const TCHAR* Who,FVector2D Ring,int32 Throws,const TCHAR* Goal,float Might=1,int32 Lost=3,const TCHAR* Fails=TEXT("")){FLakeStep& S=Add(FLakeStep::Wrestle);S.Who=Who;S.A=Ring;S.N=Throws;S.Goal=Goal;S.Pace=Might;S.Reach=Lost;S.Names={Fails};return *this;}
    /** Until he has the other off balance, and no further. */
    FLakePart& Grip(const TCHAR* Who,FVector2D Ring,const TCHAR* Goal,float Might=1){Wrestle(Who,Ring,1,Goal,Might,99);Steps.Last().bPatrol=true;return *this;}
    /** Through running water that comes in surges. */
    FLakePart& Wade(FVector2D To0,const TCHAR* Goal){FLakeStep& S=Add(FLakeStep::Wade);S.A=To0;S.Goal=Goal;return *this;}
    FLakePart& Hold(FVector2D At0,const TCHAR* Prompt,float Seconds,const TCHAR* Goal=TEXT("")){FLakeStep& S=Add(FLakeStep::Hold);S.A=At0;S.Other=Prompt;S.Secs=Seconds;S.Goal=Goal;return *this;}
    FLakePart& Carry(const TCHAR* Piece,FVector2D From,FVector2D To,int32 Count,const TCHAR* Goal,float Slow=.6f){FLakeStep& S=Add(FLakeStep::Carry);S.Who=Piece;S.A=From;S.B=To;S.N=Count;S.Goal=Goal;S.Pace=Slow;return *this;}
    /** Those against him, with a comma and how much each can take, such as "guard,3". */
    FLakePart& Rout(TArray<FString> Foes,const TCHAR* Goal,TArray<FString> Friends={}){Fight(MoveTemp(Foes),Goal,MoveTemp(Friends));Steps.Last().bRun=true;return *this;}
    FLakePart& Fight(TArray<FString> Foes,const TCHAR* Goal,TArray<FString> Friends={}){FLakeStep& S=Add(FLakeStep::Fight);S.Names=MoveTemp(Foes);S.Way.Reset();S.Goal=Goal;S.Other=FString::Join(Friends,TEXT(";"));return *this;}
    /** Rows from one place on the lake map to a light on another, with Herod's boat between them or not. */
    FLakePart& Row(FVector2D From,FVector2D To,const TCHAR* Goal,bool bPatrol=false,const TCHAR* Knot=TEXT(""),TArray<FString> Waits={}){FLakeStep& S=Add(FLakeStep::Row);S.A=From;S.B=To;S.Goal=Goal;S.bPatrol=bPatrol;S.Knot=Knot;S.Names=MoveTemp(Waits);return *this;}
    FLakePart& Which(TArray<FLakeWay> W,const TCHAR* Goal){FLakeStep& S=Add(FLakeStep::Which);S.Ways=MoveTemp(W);S.Goal=Goal;return *this;}
    FLakePart& Do(TFunction<void()> F){Add(FLakeStep::Do).Then=MoveTemp(F);return *this;}
    FLakePart& If(TFunction<bool()> F,const TCHAR* Part){FLakeStep& S=Add(FLakeStep::If);S.Is=MoveTemp(F);S.Other=Part;return *this;}
    FLakePart& To(const TCHAR* Part){Add(FLakeStep::To).Other=Part;return *this;}
    FLakePart& Wait(float Seconds){Add(FLakeStep::Wait).Secs=Seconds;return *this;}
    FLakePart& End(float At0=-1,const TCHAR* Words=TEXT("")){FLakeStep& S=Add(FLakeStep::End);S.Secs=At0;S.Goal=Words;return *this;}
};

/** A side quest, played from its list. */
UCLASS()
class WITNESSLAKE_API ALakeErrand : public ALakeScene
{
    GENERATED_BODY()
    TWeakObjectPtr<class UStaticMeshComponent> WaterJar;
public:
    /** A new part. The first is where it begins, and the rest follow in the order they are asked for. */
    FLakePart& Part(const TCHAR* Name,float Hour,const TCHAR* Card,FVector2D At,FVector2D Look);
    static FVector2D M(double X,double Y) {return Map(X,Y);}
    FLakePerson* Man(const TCHAR* Name){return Who(Name);}
    ULakeStory& S() const {return *Story;}
    bool Chose(const TCHAR* Words) const;
    bool Is(const TCHAR* Var) const;
    bool Is(const TCHAR* Var,const TCHAR* Value) const;
    /** He said no, and may be asked again another day. */
    void Refuses(const TCHAR* Words=TEXT("Another day, then"));
    /** It ends here, and is behind him. */
    void Over(const TCHAR* Words);
    /** The hour he came by, for what is only there on some days. */
    static float Hour0;
    static float Came(float Else) {return Hour0>=0?Hour0:Else;}
    void Earns(int32 Issar,const TCHAR* Say=nullptr);
    void GoodName(int32 By);
    void Tell1(const TCHAR* Words){Hint=Words;HintLeft=4;}
    void Follow(const TCHAR* Who){Trails.AddUnique(Who);}
    void Leave(const TCHAR* Who){Trails.Remove(Who);}
    /** Goes to and fro between places until the part ends. */
    void Rounds(const TCHAR* Who,TArray<FVector2D> Way,float Pace=105);
    void Lies(const TCHAR* Who,FVector2D At,FVector2D Head,float Up=13);
    void Drops(const TCHAR* Who);
    void Vanish(const TCHAR* Who){if(FLakePerson* P=this->Who(Who))P->Hide(true);}
    void Take(const TCHAR* Piece,bool bOn,float Slow=1){Shows(Piece,bOn,Slow);}
    /** Somebody lies in his arms. */
    void Cradle(const TCHAR* Who){Cradled=Who;}
    /** Something on somebody, put on once. */
    void Wears(const TCHAR* Who,const TCHAR* Piece,const TCHAR* Bone,const FVector& At,float Size=1);
    void Face(const TCHAR* Who,FVector2D At){if(FLakePerson* P=this->Who(Who))P->Stand(P->Feet()-FVector(0,0,1.3f),YawTo(Metres(P->Feet()),At));}
    /** On his feet at a place, whatever he did before. */
    void Rise(const TCHAR* Who,FVector2D At,FVector2D Faces){if(FLakePerson* P=this->Who(Who)){P->Hide(false);P->Doing=NAME_None;ALakeScene::Stands(*P,At,Faces);}}
    FVector2D Mine() const {return Stands();}
    /** One goes to where another is, or away out of sight if there is no other. */
    void Send0(const TCHAR* Who,const TCHAR* Whom);
    /** The light of the torch or lamp somebody carries. */
    void Flame(const TCHAR* Who,float Candelas=9);
    void Thing(const TCHAR* Piece,FVector2D At,FVector2D Faces,float Up=0,float Size=1){Set(Piece,At,Faces,Up,false,Size);}
    /** Takes away the last of these that was set down. */
    void Lose(const TCHAR* Piece);
    void Shade(float Dim){Dark=FMath::Max(Dark,Dim);}
    void Lower(float By){Down=By;}
    void Still(bool bOn);
    /** Wind and rain come over the hills by day. */
    void Gale(){Want=Light=LakeMood(-30,200,3.2f,0,1.3f,.2f,0,1,.8f,.5f);}
    void Sound(const TCHAR* Who,const TCHAR* Line);
    FLakeCreature* Beast(const TCHAR* Name){return Herd.Find(Name);}
    /** Sends an animal along a way, over open ground. */
    void Drives(const TCHAR* Name,TArray<FVector2D> Way,float Pace,bool bLoop=false);
    /** His eyes so far above where he stands, as up a tree. */
    void Raise(float By){Lift=By;}
    /** What the log says of it at the end. A name with ? after it is a yes or no, and one with # a number. */
    TArray<FString> Marks;
    /** What he may have in his hands. */
    void InHand(const TCHAR* Piece,const FTransform& At){Hands.Add(Piece,At);}
    int32 Failed=0;
    /** Whether he was in front when the last leg of a race ended. */
    bool bAhead=false;
protected:
    virtual const TCHAR* Title() const override {return Tale?Tale->Offer.Mission:TEXT("An errand");}
    virtual TArray<const TCHAR*> Names() const override;
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
    virtual void EndPlay(const EEndPlayReason::Type Why) override;
private:
    bool Runs(FLakeStep& S,const FHands& H,float Dt);
    bool Rows0(FLakeStep& S,const FHands& H,float Dt);
    bool Races(FLakeStep& S,const FHands& H,float Dt);
    bool Climbs(FLakeStep& S,const FHands& H,float Dt);
    bool Charges(FLakeStep& S,const FHands& H,float Dt);
    bool Slings(FLakeStep& S,const FHands& H,float Dt);
    bool Wrestles(FLakeStep& S,const FHands& H,float Dt);
    bool Dives(FLakeStep& S,const FHands& H,float Dt);
    // Animals, and the fields they stand in.
    FLakeCreature& Tame(const FLakeWild& W);
    void Stances(FLakeCreature& C,float Pace,float Dt);
    bool Trots(FLakeCreature& C,FVector2D To,float Pace,float Dt);
    void Fells(FLakeCreature& C);
    void Beasts0(float Dt);
    void Mows(FVector2D At,float Wide,const TCHAR* Piece);
    void Regrows();
    TMap<FString,FLakeCreature> Herd;
    struct FReaped{TWeakObjectPtr<class UInstancedStaticMeshComponent> Of;int32 I;FTransform At;};
    TArray<FReaped> Reaped;
    TWeakObjectPtr<UStaticMeshComponent> Pebble;
    FVector PebbleAt=FVector::ZeroVector,Fling=FVector::ZeroVector;
    float Flies=-1;
    /** Whoever rows with him, and those in the other boat. */
    void Crews();
    void Moves(float Dt);
    int32 Find(const FString& Name) const;
    /** Where the next step leads, before it has begun. */
    void Primes();
    /** The nearest place to it where a man can stand. */
    FVector2D Free(FVector2D P,float Within=5) const;
    void Slips(const TCHAR* Why);
    const FLakeTale* Tale=nullptr;
    TArray<TSharedPtr<FLakePart>> Parts;
    struct FMove{FVector2D To;float Pace=150;bool bRun=false,bThere=false;};
    TMap<FString,FMove> Goers;
    struct FRound{TArray<FVector2D> Way;int32 Next=0;float Pace=105,Rest=0;};
    TMap<FString,FRound> Beats0;
    TArray<FString> Trails;
    TSet<FString> Worn;
    struct FFlame{FString Who;int32 At;};
    TArray<FFlame> Torches;
    FString Cradled;
    TSet<FString> Erred;
    TMap<FString,FTransform> Hands;
    TArray<FLakeFoe> Foes,Mates;
    FLakeBoat Boat,Watch,Rival;
    FVector2D Mark0=FVector2D::ZeroVector;
    uint32 Found=0;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Stock;
    TWeakObjectPtr<UPointLightComponent> Lit;
    TWeakObjectPtr<UDynamicMeshComponent> Flare;
    FVector Beacon=FVector::ZeroVector,Post=FVector::ZeroVector;
    FVector2D Goal2=FVector2D::ZeroVector,Back2=FVector2D::ZeroVector;
    int32 Step=0,Borne=0,Leg=0,Next0=-1;
    float Since=0,Beam=1,Knelt=0;
    bool bBegun=false,bBears=false,bLow=false,bStill=false;
};
