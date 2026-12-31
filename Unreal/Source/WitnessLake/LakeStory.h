#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Inkpot/InkpotValue.h"
#include "LakeStory.generated.h"

/** Speaks the storyboard's Ink script a line at a time. It stops before a line that must wait for the player to do something. */
UCLASS()
class WITNESSLAKE_API ULakeStory : public UObject
{
    GENERATED_BODY()
public:
    /** WaitAt lists the openings of the lines that wait, in the order they come. */
    bool Begin(const FString& Knot,const TArray<FString>& WaitAt);
    /** Opens the script, so that what it remembers can be asked and set before anybody speaks. */
    bool Wake();
    void Tick(float Dt,bool bNext);
    void Pick(int32 Index);
    bool Holding(const TCHAR* Opening) const {return Held==Opening;}
    void Go();
    /** A line spoken outside the script's own order, such as after a bad cast. */
    void Bark(const FString& Who,const FString& Line);
    int32 Number(const TCHAR* Variable) const;
    FString Text(const TCHAR* Variable) const;
    bool Is(const TCHAR* Variable) const;
    void Set(const TCHAR* Variable,const FString& Value);
    void Mark(const TCHAR* Variable,bool bValue);
    void Count(const TCHAR* Variable,int32 Value);
    /** For the tests: true, false, a number or a word. */
    void Give(const TCHAR* Variable,const FString& Value);
    /** What the test says lies behind him: -LakePast=A;B and -LakeVars=name=value;name=value */
    void Suppose();
    /** Everything he has done, written down. At is where it goes on: 2 and 3 for those missions, and 4 for the town. */
    bool Saves(int32 At,float Hour);
    bool Recalls(int32& At,float& Hour);
    static bool Kept();

    FString Speaker,Words,Held,Clue,Picked;
    bool bWhisper=false,bOver=false;
    float Pace=1,ClueLeft=0;
    // Unscaled playback clock for the current caption. Faces can reappear
    // midway through a line, so timing belongs to the speaker's story.
    void HoldRecording(float Seconds){Left=FMath::Max(Left,Seconds+.08f);RecordingSpan=Left;}
    float RecordingSpan=0;
    float SpeechSeconds() const {return RecordingSpan>0?(1.1f+.052f*Words.Len())*FMath::Clamp(1.f-Left/RecordingSpan,0.f,1.f):FMath::Max(0.f,1.1f+.052f*Words.Len()-Left*Pace);}
    TArray<FString> Choices;
    /** What to call those the script has no name for. */
    TMap<FString,FString> Voices;
    TArray<FString> Journal;
    /** An injury sustained later at the olive press cannot change the first lead. */
    FString Informer;
    bool ShiphrahInformed() const;
    void RememberInformer();
    bool BoatHome() const;
    /** The side quests somebody has pointed him to. */
    TArray<FString> Heard;
    /** Personal records survive switching scenes, a night's rest and Continue. */
    TSet<FString> Discovered;
    TSet<FIntPoint> Explored;
    int32 Health=55,Strength=55,Intelligence=55;
    int32 LastMeal=-1,LastRest=-1,LastStudy=-1,LastReading=-1,LastWork=-1;
    // The morning's terms follow the household through a save or a trip across the lake.
    int32 MarketDay=-1;
    TMap<FString,int32> MarketTerms;
    enum class EBasket : uint8 { None, Promised, Ready, Sold, Shared };
    EBasket FirstBasket=EBasket::None;
    int32 BasketDay=-1;
    bool bBasketNeighborHeard=false;
    enum class EShower : uint8 { None, Helped, Ignored };
    EShower MarketShower=EShower::None;
    // Memory survives after today's wet goods clear from the counter.
    int32 ShowerDay=-1,NahumGreetDay=-1,MiriamGreetDay=-1;
    bool bCaughtFish=false,bShowerRemembered=false;
    // Each bit has a distinct witness. A repaired loss is still a missed catch.
    bool bNahumRepaid=false,bNahumMadeWhole=false,bHamutalHeard=false,bNahumMorning=false;
    bool OwesFish() const {return MarketShower==EShower::Helped&&!bNahumRepaid;}
    bool CanReplaceFish(int32 Day) const
    {
        return MarketShower==EShower::Ignored&&!bNahumMadeWhole&&ShowerDay>0&&
            Day>ShowerDay&&Day-ShowerDay<=3;
    }
    bool BasketReady() const { return FirstBasket==EBasket::Ready; }
    void Study();
    void RememberPlace(class APawn* Walker);
    bool RestorePlace(class APawn* Walker) const;
    /** The hour at which he left the town for a mission. If he is back at an earlier one, a night has gone by. */
    float LastHour=-1;
    /** How badly each authority wants him. */
    TMap<FString,int32> Wanted;
    /** The missions behind him. */
    TSet<FString> Past;
    int32 Lines=0;
private:
    FVector WorldPosition=FVector::ZeroVector;
    float WorldYaw=0;
    bool bWorldPosition=false;
    UFUNCTION() FInkpotValue AddClue(const TArray<FInkpotValue>& Values);
    UFUNCTION() FInkpotValue RaiseWanted(const TArray<FInkpotValue>& Values);
    void Say(const FString& Line,const TArray<FString>& Tags);
    TArray<FString> Remembers() const;
    UPROPERTY() TObjectPtr<class UInkpotStory> Ink;
    TArray<FString> Waits;
    TArray<int32> ChoiceIndices;
    bool bInformerSpeech=false,bBoatSpeech=false;
    FString Ready;
    TArray<FString> ReadyTags,NewClues;
    float Left=0;
    bool bReady=false,bBegun=false;
};
