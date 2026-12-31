#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "../Witness/ResidentTurn.h"
#include "LakeMission.generated.h"
class ULakeStory;class UStaticMesh;class UStaticMeshComponent;class UDynamicMeshComponent;class UMaterialInstanceDynamic;class UAnimSequence;

/** Where a man can walk in the town, found once from the ground itself. */
struct FLakePaths
{
    void Build(UWorld* World,const class ALakeMission& Of,FVector2D From,FVector2D To);
    /** Town metres in and out. Empty when there is no way. */
    TArray<FVector2D> Find(FVector2D From,FVector2D To) const;
    bool Open(FVector2D At) const {const int32 I=Cell(At);return I>=0&&Free[I];}
    /** The ground in cm, evened out between one square and the next where a man could walk across. */
    float Height(FVector2D At) const;
    /** A whole town takes seconds to find, so it is found once and kept. */
    bool Load(const FString& File);
    /** Heights are kept from Base, which is the town's own where it stands high. */
    bool Save(const FString& File,float Base=0) const;
private:
    int32 Cell(FVector2D At) const;
    int32 Beside(FVector2D At) const;
    bool Straight(int32 A,int32 B) const;
    FVector2D Low=FVector2D::ZeroVector;
    int32 Wide=0,Deep=0;
    TArray<float> High;TArray<uint8> Free,Tight;
};

/** One of the people already in the game, standing in for a part until the cast is made. */
struct FLakePerson
{
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<class USkeletalMeshComponent> Body;
    TWeakObjectPtr<class ULakeFacial> Expression;
    FResidentTurn Pivot;
    bool bPlayer=false,bFreeHands=true;
    int32 PersonId=0,Starts=0;
    /** Ink's speaker, which can differ from the model and outfit names. */
    void Speaker(FName Role);
    float TurnTo(float Heading,float Dt,bool bMoving);
    FString Kind;
    FName Doing;
    TMap<FName,TStrongObjectPtr<UAnimSequence>> Moves;
    TArray<FVector2D> Way;
    FVector2D Bound=FVector2D(1e9,1e9);
    /** Something in both his hands: he stands and walks the way one does with that. */
    bool bLaden=false;
    /** How far since his foot was last heard. */
    float Trod=0;
    /** The torch in his hand. Tip holds it upright, however his arm swings, and says where it burns. */
    TWeakObjectPtr<UStaticMeshComponent> Torch;
    FVector Tip() const;
    /** Dress is the name of the cloth, when it is not his own. */
    bool Make(UWorld* World,const FString& Who,const TCHAR* Dress=nullptr,bool bSoldier=false,TArray<const TCHAR*> More={});
    UStaticMeshComponent* Wear(const TCHAR* Piece,const TCHAR* Bone,const FVector& At,const FVector& From=FVector::ZeroVector);
    void Stand(const FVector& Feet,float Yaw,const FQuat& Lean=FQuat::Identity);
    void Lie(const FVector& Middle,const FVector& Head,const FVector& Up);
    /** True once he is there. */
    bool Go(const FVector& To,float Speed,float Dt,float Reach=12,bool bRun=false);
    /** The same by the streets, in town metres. */
    bool Travel(const class ALakeMission& Of,const FLakePaths& Paths,FVector2D To,float Speed,float Dt,bool bRun=false);
    void Face(const FVector& At,float Dt);
    void Step(bool bOn){Act(bOn?TEXT("Walk"):TEXT("Idle"));}
    void Act(FName Move,bool bLoop=true);
    void Hide(bool bHidden);
    bool Shown() const;
    FVector Feet() const;
    float Yaw() const;
};

/** What the sky, the water and the eye are doing. A mission eases from one to the next. */
struct FLakeMood
{
    float SunPitch=-44,SunYaw=-155,Sun=8,Moon=0,Sky=2,Bias=.6f,Stars=0,Rain=0,Swell=.05f,Haze=0;
    FLakeMood Toward(const FLakeMood& To,float A) const;
};
FLakeMood LakeMood(float SunPitch,float SunYaw,float Sun,float Moon,float Sky,float Bias,float Stars,float Rain,float Swell,float Haze);
UStaticMesh* LakeKit(const TCHAR* Name);
/** Where each of a crowd stands. */
TArray<FTransform> LakePlaces(const class UInstancedSkinnedMeshComponent& Of);

struct FLakeSheet
{
    TArray<FVector> P;TArray<FVector2f> UV;TArray<FIntVector> T;
    int32 Add(const FVector& At,float U,float V){UV.Add(FVector2f(U,V));return P.Add(At);}
    void Quad(int32 A,int32 B,int32 C,int32 D){T.Add({A,B,C});T.Add({A,C,D});}
};

/** A boat on the water. */
struct FLakeHull
{
    TWeakObjectPtr<USceneComponent> Root;
    FVector Pos=FVector::ZeroVector;
    float Head=0,Speed=0,Spin=0,Heave=0,Pitch=0,Roll=0;
    /** Beside the family's own boat. */
    float Size=1;
    FTransform At() const {return FTransform(FRotator(Pitch,Head,Roll),FVector(Pos.X,Pos.Y,Heave));}
    FVector Way() const {return FRotator(0,Head,0).Vector();}
};

/** What every mission shares: the script, the words on the screen, the light, and the keys. */
UCLASS(Abstract)
class WITNESSLAKE_API ALakeMission : public AActor
{
    GENERATED_BODY()
    friend class ATownsfolk;
public:
    ALakeMission();
    /** A mission that follows another is given the same story, so it remembers. */
    UPROPERTY() TObjectPtr<ULakeStory> Story;
    // For the screen
    FString Goal,Prompt,Card,GaugeName=TEXT("Water");
    /** What is in his purse, while he can spend it. */
    FString Coin;
    float CardLeft=0,Dark=1,Bar=-1,BarLow=0,BarHigh=0,Gauge=0;
    static bool Tested();
    const FLakeMood& Mood() const {return Now;}
    /** Where something burns, for those who listen. */
    virtual void Burning(TArray<FVector>& Out) const {}
    /** Where the next parts of the main story wait for him, for his map. */
    virtual void Awaits(TArray<FVector>& Out) const {}
    /** -LakeOpen=: the title, a round of talk in the town, or one of the day jobs, for the tests. */
    static FString Opening(){FString V;FParse::Value(FCommandLine::Get(),TEXT("LakeOpen="),V);return V;}
    static FVector2D Town(float A,float B);
    static FVector2D Town(FVector2D At) {return Town(At.X,At.Y);}
    static FVector2D Metres(const FVector& At);
    FVector Ground(FVector2D At) const;
    FVector Spot(FVector2D Metres) const {return Ground(Town(Metres));}
    /** The height in cm of a ledge that hangs over the slope, where the floor is that and not the land. */
    float Perch=-1e8;
protected:
    struct FHands{bool bUse=false,bHold=false,bLeft=false,bRight=false,bBack=false,bStrike=false,bGuard=false,bNext=false;float Pull=0,Turn=0;int32 Pick=-1;};
    bool SetUp();
    FHands Read(float Dt);
    virtual FHands Auto(float Dt){return FHands();}
    bool Near(const FVector& P,float Reach) const;
    void Look(const FVector& At);
    void Place(FVector2D Metres,const FVector& LookAt);
    void Shine(float Dt);
    /** The moon and the stars, for a mission that goes on into the night. Shine keeps them. */
    void MakeNight();
    /** How plainly someone there would see a man at that place: 0 not at all, 1 at arm's length. */
    float Sees(const FVector& Eyes,float Yaw,const FVector& Man,float Range,float Half) const;
    void Timing();
    /** Writes how the stage that ends here ran, and starts counting again. */
    void Report(const TCHAR* StageName);
    void Shot(const TCHAR* Name);
    UStaticMeshComponent* Piece(const TCHAR* Name,USceneComponent* On,const FTransform& At);
    UDynamicMeshComponent* Card3(const TCHAR* Material,float Size,USceneComponent* On,const FVector& At);
    UDynamicMeshComponent* Sheet(const FLakeSheet& From,const TCHAR* Material,USceneComponent* On);
    /** Holds E for so long. True once it is done. */
    bool Asks(const FHands& H,const TCHAR* Say,float Seconds,float Dt);
    /** Walks the test's own player along the streets, and waits wherever Halt says so. */
    void Drive(FVector2D To,const TFunction<bool(const FVector& Way,const FVector& Next)>& Halt=nullptr);
    // A fight with an oar: he strikes, guards, and is struck.
    bool Strikes(const FHands& H,const FVector& At,float& Gap,bool& bFacing,float Dt);
    void Blows(FLakePerson& Him,const FHands& H,bool bStrikes,float Gap,bool bFacing,float Dt);
    // Water close by that really rises and falls. The flat lake is cut away beneath it, and both from the inside of the boats.
    void MakeWater();
    FVector Wave(const FVector2D& At) const;
    void Float(FLakeHull& B,float Dt);
    void Oar(UStaticMeshComponent* C,const FLakeHull& B,float Hand,float Power,float Stroke);
    void Water(const TArray<const FLakeHull*>& Boats,bool bNear);
    virtual void EndPlay(const EEndPlayReason::Type Why) override;

    UPROPERTY() TObjectPtr<class ALakeWalker> Me;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Cards;
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<class USkyLightComponent> Sky;
    UPROPERTY() TObjectPtr<class APostProcessVolume> Eye;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Swell;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Sea;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Paddle;
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> Moon;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> StarDome;
    /** Said when a blow does not land. */
    FString Parries=TEXT("He takes it on his shield");
    FLakePaths Paths;
    FString Hint;
    FLakeMood Now,Want;
    float Clock=0,In=0,Ease=.4f,Fade=0,Meter=0,HintLeft=0,Swing=0,Beat=0,Stood=0;
    int32 Shots=0,His=3,Phase=0,Landed=0;
    bool bAuto=false,bPictures=false;
    FVector Gaze=FVector::ZeroVector;
    TArray<FVector2D> AutoWay;FVector2D AutoTo=FVector2D(1e9,1e9);FVector AutoWas=FVector::ZeroVector;
private:
    double Sum=0,Worst=0,Gpu=0,Drawn=0;int32 Frames=0;
};

// Call once after registering a tunic and assigning its pose leader.
void LakeDress(USkeletalMeshComponent* Body,USkeletalMeshComponent* Tunic);
