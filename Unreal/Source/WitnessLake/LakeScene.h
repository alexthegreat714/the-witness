#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "MarketMorning.h"
#include "SceneTypes.h"
#include "LakeScene.generated.h"
class UPointLightComponent;class ATownsfolk;class ALakeThrong;class ALakeScene;

/** One mission that somebody in the town has for him: who waits, where, between which hours, and what must lie behind him first. */
struct FLakeOffer
{
    struct FOther{const TCHAR *Body,*Dress;FVector2D By=FVector2D::ZeroVector;float Size=1;bool bSits=false;};
    /** Key is what the tests call it, and Goal what the player reads. */
    const TCHAR *Mission,*Key,*Goal;
    int32 Act;
    float From,To,Start;
    /** In town metres. The first of those there is the one who speaks. */
    FVector2D At,Faces;
    TArray<FOther> There;
    /** What his donkey carries, if he has one. */
    const TCHAR* Donkey;
    /** Where the donkey stands, from At. */
    FVector2D Beast;
    /** Their doubles, who are not also about their day. */
    TArray<const TCHAR*> Gone;
    bool (*Open)(const ULakeStory& Story);
    UClass* (*Kind)();
    /** Who is no longer in the town once it is over. */
    void (*Loses)(const ULakeStory& Story,TSet<FString>& Gone)=nullptr;
    /** One of those that can be left alone. He hears of it only by coming near. */
    bool bSide=false;
    /** Something that happens on some days, and is over by the next. Ask is what he may do about it, and Bits what lies about. */
    bool bChance=false;
    const TCHAR* Ask=nullptr;
    struct FBit{const TCHAR* Piece;FVector2D By,Faces;float Up=0,Size=1;};
    TArray<FBit> Bits;
};
const TArray<FLakeOffer>& LakeOffers();
/** Which act the story is in. */
int32 LakeAct(const ULakeStory& Story);

/** Puts a horse or a donkey together under one root. */
void LakeSteed(FLakeHorse& H,AActor* Of,bool bDonkey);

/** A crowd on the move along a road, or standing about. Everybody who shares a body is drawn together. */
UCLASS()
class ALakeThrong : public AActor
{
    GENERATED_BODY()
public:
    ALakeThrong();
    bool Open();
    void Clear();
    /** Fills a road from one end to the other. Line has a point to every metre. Pace says how fast they go at a place, 1 for a walk. */
    void Stream(const TArray<FVector>& Line,int32 Count,float Wide,TFunction<float(float)> Pace,int32 Seed);
    /** One who stays where he is. Do is 0 for standing and 2 for sitting. */
    void Keep(const FVector& At,float Yaw,int32 Do,int32 Seed);
    virtual void Tick(float Dt) override;
    /** Those they walk round. */
    TArray<FVector> Shun;
    /** 1 goes the way of the road, and -1 back. */
    float Way=1;
private:
    struct FOne{int32 Kind=0,Track=-1,Doing=-1,Line=-1;float Size=1,Pace=1,S=0,Side=0,Lane=0,Waits=0;bool bStaff=false,bPack=false;FPrimitiveInstanceId Id;FTransform Now=FTransform::Identity;};
    FOne& Make(int32 Seed);
    void Act(FOne& P,int32 Move,float Rate);
    void Show(FOne& P,const FTransform& At);
    struct FLine{TArray<FVector> P;TFunction<float(float)> Pace;};
    struct FLook{int32 Kind;float Size;TArray<float> Dye;};
    TArray<FLook> Looks;
    TArray<FLine> Lines;
    TArray<FOne> People;
    TArray<float> Hips;
    UPROPERTY() TArray<TObjectPtr<class UInstancedSkinnedMeshComponent>> Bodies;
    UPROPERTY() TArray<TObjectPtr<class UAnimSequenceTransformProviderDataInstance>> Limbs;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Staffs;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Packs;
};

/** A donkey that goes after whoever leads it. */
struct FLakeBeast
{
    FLakeHorse Horse;
    TWeakObjectPtr<UStaticMeshComponent> Pack,Rope;
    TArray<FVector2D> Trail;
    float Shy=0;
};

/** A boat, with what keeps it moving. */
struct FLakeBoat
{
    FLakeHull Hull;
    TWeakObjectPtr<UStaticMeshComponent> Oars[2];
    float Stroke=0,Power=0;
    /** Oars lying in the boat. */
    bool bShipped=false;
    bool bOut=false;
};

/** One of the men in a fight. */
struct FLakeFoe
{
    FLakeFoe(const TCHAR* Who=TEXT(""),int32 Strength=3):Name(Who),His(Strength),Whole(Strength){}
    FString Name;
    int32 His,Whole,Phase=1,Foe=-1;
    float Beat=.8f,Gone=0;
    bool bOnMe=false,bOut=false;
    /** Where he runs when he has had enough. Without it he goes down where he is. */
    FVector2D Runs=FVector2D(1e9,1e9);
};

/** What the later missions are built from: places set out one after another while the screen is dark, the people in them, and what the player does there. A mission gives its stages, and says what happens in each. */
UCLASS(Abstract)
class WITNESSLAKE_API ALakeScene : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
protected:
    // ---- what a mission fills in ----
    virtual const TCHAR* Title() const {return TEXT("");}
    /** The stages, in the order of the mission's own list. The first is where it opens. */
    virtual TArray<const TCHAR*> Names() const {return {};}
    /** Once, before the first stage. */
    virtual void Begins(){}
    /** Sets out the stage while the screen is dark. */
    virtual void Arrange(){}
    virtual void Play(const FHands& H,float Dt){}
    /** The test's own player. */
    virtual void Plays(FHands& H,float Dt){}
    /** One line for the log at the end. */
    virtual FString Outcome() const {return FString();}

    // ---- the order of things ----
    /** Fades out, sets out the next stage, and fades in. */
    void Enter(int32 To);
    /** The next stage in the same place, with no break. */
    void Goes(int32 To);
    void Says(const TCHAR* Words,const TCHAR* Todo=nullptr){if(Words){Card=Words;CardLeft=4;}Goal=Todo?Todo:TEXT("");}
    /** Begins a part of the script once, so long into a stage. True when it has all been said. */
    bool Tells(const TCHAR* Knot,float At=.8f,TArray<FString> Waits={});
    /** The story has nothing more to say, and that for so long. */
    bool Rested(float Seconds);
    /** The mission is over, and the town opens again at this hour. */
    void Ends(float Hour=7.5f,const TCHAR* Last=nullptr,const TCHAR* Then=nullptr);
    /** The town's own people who are not about, since they are in this. */
    TArray<FString> Away;

    // ---- places ----
    /** From metres on the lake map to town metres. */
    static FVector2D Map(double X,double Y) {return Metres(FVector(X*100,Y*100,0));}
    static float YawTo(FVector2D From,FVector2D To) {return (FVector(Town(To),0)-FVector(Town(From),0)).Rotation().Yaw;}
    FVector2D Stands() const;
    float Gap(FVector2D P) const {return FVector2D::Distance(Stands(),P);}
    /** Finds where a man can walk between these corners, on the lake map. Without it the town's own is used. */
    void Chart(FVector2D Low,FVector2D High);
    void Put(FVector2D At,const FVector& LookAt);
    /** A road from the map between two places on it, evened out, with a point to every metre. */
    TArray<FVector> Road(const TCHAR* Name,FVector2D From,FVector2D To) const;
    static TArray<FVector2D> Curve(TArray<FVector2D> Line);

    // ---- people ----
    FLakePerson* Who(const TCHAR* Name) {return People.Find(Name);}
    FLakePerson& Bring(const TCHAR* Name,const TCHAR* Body,const TCHAR* Dress,FVector2D At,FVector2D Faces,TArray<const TCHAR*> More={},float Size=1,bool bSoldier=false);
    void Stands(FLakePerson& P,FVector2D At,FVector2D Faces);
    void Sits(FLakePerson& P,FVector2D At,FVector2D Faces,float Up=0);
    /** By the walking map, at a pace that suits his legs. True once he is there. */
    bool Walks(FLakePerson& P,FVector2D To,float Speed,float Dt,bool bRun=false);
    /** The town's own people at that hour, or none. */
    void Crowd(bool bOn,float Hour=12);
    ALakeThrong* Throng();

    // ---- things ----
    UStaticMeshComponent* Set(const TCHAR* Name,FVector2D At,FVector2D Faces,float Up=0,bool bSolid=false,float Size=1);
    /** Something he holds, out of sight until Shows. */
    void Holds(const TCHAR* Name,const FTransform& At);
    void Shows(const TCHAR* Name,bool bOn,float Slow=1);
    void LiftFrom(const TCHAR* Name,const FTransform& Start,float Slow=1);
    void LowerTo(const TCHAR* Name,const FTransform& End,UStaticMeshComponent* Match=nullptr);
    bool Has(const TCHAR* Name) const {const TObjectPtr<UStaticMeshComponent>* C=Held.Find(Name);return C&&(*C)->IsVisible()&&!(bLoweringProp&&MovingProp==Name);}
    void Glow(const FVector& At,float Candelas,float Size,bool bShadow);
    /** Lights the torch he carries, and has the light go where he goes. */
    void Brand(const TCHAR* Name,float Candelas,bool bShadow);
    void Lamp(FVector2D At,FVector2D Faces,float Candelas,bool bShadow);
    void Street(std::initializer_list<FVector2D> Places);
    UDynamicMeshComponent* Plume(const TCHAR* Material,float Wide,float High,const FVector& Foot,float Amount);
    void MakeBeast(FLakeBeast& B,const TCHAR* Load=nullptr);
    void SetBeast(FLakeBeast& B,FVector2D At,FVector2D Faces);
    /** Without anybody it stands. With bMe it goes after the player. */
    void Leads(FLakeBeast& B,const FLakePerson* By,float Dt,bool bMe=false);

    // ---- on the water ----
    void MakeBoat(FLakeBoat& B,const TCHAR* Name,float Size,bool bOars=true);
    void SetBoat(FLakeBoat& B,FVector2D At,FVector2D Faces);
    /** The player in a boat, at a place in it. */
    void Embark(FLakeBoat& B,const FVector& Bench);
    void Disembark();
    /** Rowed by hand. Heavy is 1 for an empty boat. */
    void Rows(FLakeBoat& B,float Pull,float Turn,float Dt,float Heavy=1);
    /** Rowed by somebody else. True once it is there. */
    bool Steers(FLakeBoat& B,FVector2D To,float Pace,float Dt);
    void Aboard(FLakePerson& P,const FLakeBoat& B,const FVector& At,float Yaw,bool bSits=true);
    /** Every frame, after the boats have moved. */
    void Sails(float Dt);
    /** A fight across the rail with one man. True once he is beaten. */
    bool AtRail(const FHands& H,FLakeFoe& G,float Dt);
    FLakeBoat* Ship=nullptr;
    FVector Seat=FVector::ZeroVector;

    // ---- fighting, and not being seen ----
    /** What he fights with. */
    void Arm(const TCHAR* Name);
    void Disarm();
    /** Everybody against everybody. True once none of the foes is left. */
    bool Brawl(const FHands& H,TArray<FLakeFoe>& Foes,float Dt,TArray<FLakeFoe>* Friends=nullptr,int32 AtOnce=1);
    /** Fills while any of them has him in sight, sooner when he runs, and drains again. True once he is found out. */
    bool Noticed(const TArray<FLakePerson*>& By,float Range,float Half,float Dt,float Slow=1.4f);
    /** The test's own part in a brawl. */
    void Boxes(FHands& H,const TArray<FLakeFoe>& Foes);
    float Strength=1,Floored=0,Notice=0;
    int32 Blows0=0,Downs=0;
    FString Armed;

    // ---- the test's own player ----
    /** Looks at someone, or whoever is speaking. */
    void Eyes(const TCHAR* Name,float Up=148);
    bool Beats() const {return bBeat;}
    static bool Flag(const TCHAR* Name);
    static FString Plan(const TCHAR* Name,const TCHAR* Usual);

    /** How far down a man's feet are when he kneels. */
    static constexpr float Knees=43;
    int32 Stage=-1;
    bool bSet=false,bQuiet=false,bPicked=false,bBeat=false,bEnds=false;
    /** He said no, and may be asked again. */
    bool bRefused=false;
    float After=0,ShotAt=-1,Down=0,Tock=0;
    /** Raises his eyes, in deep water. */
    float Lift=0;
    FVector Here=FVector::ZeroVector;
    FLakeMood Light=LakeMood(-44,205,8,0,2,.6f,0,0,.05f,0);
    TMap<FString,FLakePerson> People;
    UPROPERTY() TObjectPtr<ATownsfolk> Folk;
    UPROPERTY() TObjectPtr<ALakeThrong> Host;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Props;
    UPROPERTY() TMap<FString,TObjectPtr<UStaticMeshComponent>> Held;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Flames;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Plumes;
    virtual void Burning(TArray<FVector>& Out) const override;
    TArray<float> Burn;
    TMap<FString,int32> Brands;
private:
    virtual FHands Auto(float Dt) override;
    void Clears();
    void FollowHands(float Dt);
    FString MovingProp;
    FTransform PropStart=FTransform::Identity,PropEnd=FTransform::Identity;
    TWeakObjectPtr<UStaticMeshComponent> PropMatch;
    float PropAge=0;
    bool bLoweringProp=false;
    void Lights();
    TArray<FLakeBeast*> Beasts;
    TArray<FLakeBoat*> Fleet;
    float Head0=0;
    FString Was,Last0,Then0;
    float Low0=0,Opens=7.5f;
    bool bTown=false,bFolk=false;
};
