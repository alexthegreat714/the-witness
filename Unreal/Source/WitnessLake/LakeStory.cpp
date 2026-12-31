#include "LakeStory.h"
#include "LakeRegion.h"
#include "MarketMorning.h"
#include "Components/SceneComponent.h"
#include "Asset/InkpotStoryAsset.h"
#include "Engine/Engine.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "Inkpot/Inkpot.h"
#include "Inkpot/InkpotChoice.h"
#include "Inkpot/InkpotStory.h"
#include "Inkpot/InkpotValueLibrary.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Internationalization/Regex.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "LakeCounterSpeech.inl"
#include "UObject/UObjectAnnotation.h"
#include "LakeBasketSlot.inl"

namespace
{
    FString Bare(FString Line){Line.TrimStartAndEndInline();Line.RemoveFromStart(TEXT("\""));return Line;}
}
bool ULakeStory::Wake()
{
    if(Ink)return true;
    UInkpot* Teller=GEngine->GetEngineSubsystem<UInkpot>();
    UInkpotStoryAsset* Script=LoadObject<UInkpotStoryAsset>(nullptr,TEXT("/Game/Story/story.story"));
    if(!Teller||!Script){UE_LOG(LogTemp,Error,TEXT("NIGHT no story in this build"));return false;}
    // A mission that follows another goes on in the same story.
    Ink=Teller->BeginStory(Script);
    FInkpotExternalFunction Note,Want;
    Note.BindDynamic(this,&ULakeStory::AddClue);Want.BindDynamic(this,&ULakeStory::RaiseWanted);
    // Not while Ink is only looking ahead, or a clue would arrive twice.
    Ink->BindExternalFunction(TEXT("add_clue"),Note,false);
    Ink->BindExternalFunction(TEXT("raise_wanted"),Want,false);
    bOver=true;return true;
}
bool ULakeStory::ShiphrahInformed() const
{
    if(!Informer.IsEmpty())return Informer==TEXT("shiphrah");
    // Saves from before the identity was recorded still have the oil seller's clue.
    for(const FString& Entry:Journal)
    {
        if(Entry.StartsWith(TEXT("Judah the tanner has a new donkey")))return false;
        if(Entry.StartsWith(TEXT("Shiphrah, Natan's mother, paid")))return true;
    }
    return Is(TEXT("natan_hurt"));
}
void ULakeStory::RememberInformer()
{
    if(Informer.IsEmpty())Informer=ShiphrahInformed()?TEXT("shiphrah"):TEXT("judah");
}
bool ULakeStory::BoatHome() const
{
    return Is(TEXT("on_boat_taken"))||Text(TEXT("tf_choice"))==TEXT("blackmail");
}
bool ULakeStory::Begin(const FString& Knot,const TArray<FString>& WaitAt)
{
    if(!Wake())return false;
    const UInkpotStoryAsset* Script=LoadObject<UInkpotStoryAsset>(nullptr,TEXT("/Game/Story/story.story"));
    for(const FString& W:WaitAt)
        if(!Script->GetSource().Contains(W)&&!Script->GetCompiledJSON().Contains(W))UE_LOG(LogTemp,Error,TEXT("NIGHT the script has no line that opens '%s'"),*W);
    Voices.Remove(TEXT("counter_personal"));
    bBegun=true;Waits=WaitAt;bOver=bReady=false;Held.Reset();Choices.Reset();Words.Reset();Left=0;
    ChoiceIndices.Reset();
    bInformerSpeech=Knot.StartsWith(TEXT("sd_"))||Knot==TEXT("kd_zebulun")||Knot==TEXT("on_informer");
    bBoatSpeech=(Knot==TEXT("on_evening")||Knot==TEXT("dt_evening")||Knot.StartsWith(TEXT("hl_")))&&BoatHome();
    Ink->ChoosePath(Knot);
    return true;
}
FInkpotValue ULakeStory::AddClue(const TArray<FInkpotValue>& Values)
{
    NewClues.Add(UInkpotValueLibrary::InkpotArrayValueAsString(Values,1));
    return UInkpotValueLibrary::MakeBoolInkpotValue(true);
}
FInkpotValue ULakeStory::RaiseWanted(const TArray<FInkpotValue>& Values){++Wanted.FindOrAdd(UInkpotValueLibrary::InkpotArrayValueAsString(Values,0));return UInkpotValueLibrary::MakeBoolInkpotValue(true);}
int32 ULakeStory::Number(const TCHAR* Variable) const
{
    int32 Value=0;bool bFound=false;
    if(Ink)Ink->GetInt(Variable,Value,bFound);
    return Value;
}
FString ULakeStory::Text(const TCHAR* Variable) const
{
    FString Value;bool bFound=false;
    if(Ink)Ink->GetString(Variable,Value,bFound);
    return Value;
}
bool ULakeStory::Is(const TCHAR* Variable) const
{
    bool Value=false,bFound=false;
    if(Ink)Ink->GetBool(Variable,Value,bFound);
    return Value;
}
void ULakeStory::Set(const TCHAR* Variable,const FString& Value){bool bFound=false;if(Ink)Ink->SetString(Variable,Value,bFound);}
void ULakeStory::Mark(const TCHAR* Variable,bool bValue){bool bFound=false;if(Ink)Ink->SetBool(Variable,bValue,bFound);}
void ULakeStory::Count(const TCHAR* Variable,int32 Value){bool bFound=false;if(Ink)Ink->SetInt(Variable,Value,bFound);}
void ULakeStory::Give(const TCHAR* Variable,const FString& Value)
{
    if(Value==TEXT("true")||Value==TEXT("false"))Mark(Variable,Value==TEXT("true"));else if(Value.IsNumeric())Count(Variable,FCString::Atoi(*Value));else Set(Variable,Value);
}
void ULakeStory::Suppose()
{
    if(!Wake())return;
    const auto List=[](const TCHAR* Name){FString V;TArray<FString> All;FParse::Value(FCommandLine::Get(),Name,V,false);V.TrimQuotes().ParseIntoArray(All,TEXT(";"));return All;};
    for(const FString& P:List(TEXT("LakePast=")))Past.Add(P);
    for(const FString& V:List(TEXT("LakeVars="))){FString N,To;if(V.Split(TEXT("="),&N,&To))Give(*N,To);}
}
void ULakeStory::Say(const FString& Line,const TArray<FString>& Tags)
{
    RecordingSpan=0;Words=Line;Speaker.Reset();bWhisper=false;++Lines;
    for(FString Tag:Tags)
    {
        Tag.TrimStartAndEndInline();
        if(Tag.RemoveFromStart(TEXT("speaker:")))Speaker=Tag;
        else if(Tag==TEXT("whisper"))bWhisper=true;
    }
    if(Speaker==TEXT("trader"))
    {
        if(const FString* Work=Voices.Find(TEXT("counter_wares")))
            if(const TCHAR* Reply=LakeCounterSpeech::Reply(**Work,*Line))
                Words=Line.StartsWith(TEXT("\""))?FString::Printf(TEXT("\"%s\""),Reply):FString(Reply);
    }
    Left=(1.1f+.052f*Words.Len())/Pace;
    UE_LOG(LogTemp,Display,TEXT("NIGHT says %s: %s"),*Speaker,*Words);
}
void ULakeStory::Bark(const FString& Who,const FString& Line)
{
    // A greeting, counter-offer or agreed price can each be a complete
    // line without an Ink knot, including immediately after Continue.
    if(Who==TEXT("trader")&&Voices.Contains(TEXT("counter_wares")))
        Voices.Add(TEXT("counter_personal"),TEXT("yes"));
    Say(Line,{TEXT("speaker:")+Who});
}
void ULakeStory::Go(){if(Waits.Num())Waits.RemoveAt(0);Held.Reset();}
void ULakeStory::Pick(int32 Index)
{
    if(!Choices.IsValidIndex(Index)||!ChoiceIndices.IsValidIndex(Index))return;
    UE_LOG(LogTemp,Display,TEXT("NIGHT picks %s"),*Choices[Index]);
    Picked=Choices[Index];
    if(bInformerSpeech&&Picked.Contains(TEXT("Who knew you carried water?")))RememberInformer();
    Ink->ChooseChoiceIndex(ChoiceIndices[Index]);Choices.Reset();ChoiceIndices.Reset();Words.Reset();Left=0;
}
void ULakeStory::Tick(float Dt,bool bNext)
{
    ClueLeft-=Dt;Left-=Dt;
    if(bNext&&Left>0)Left=0;
    if(Left>0)return;
    // End a standalone line on its own clock. The trading menu
    // takes over, even if no story knot has ever been started.
    if(Voices.Remove(TEXT("counter_personal"))){Words.Reset();bOver=true;bBegun=false;return;}
    if(!Ink||!bBegun)return;
    while(!bReady&&!Choices.Num()&&Ink->CanContinue())
    {
        // These three conversations in the shipped Ink asset use natan_hurt as an identity
        // switch. Scope it to this line, so a later injury still matters in all other scenes.
        const bool bInjured=bInformerSpeech&&Is(TEXT("natan_hurt"));
        const bool bOverride=bInformerSpeech&&!Informer.IsEmpty()&&bInjured!=ShiphrahInformed();
        if(bOverride)Mark(TEXT("natan_hurt"),!bInjured);
        Ready=Ink->Continue().TrimStartAndEnd();ReadyTags=Ink->GetCurrentTags();bReady=!Ready.IsEmpty();
        if(bOverride)Mark(TEXT("natan_hurt"),bInjured);
        if(bInformerSpeech&&Informer==TEXT("shiphrah")&&Text(TEXT("mh_choice"))==TEXT("walked_off"))
        {
            Ready.ReplaceInline(TEXT("You did this to him. You and your extra denarius."),TEXT("You saw the crack. You walked away. He stayed."));
            Ready.ReplaceInline(TEXT("Who can't walk. Because of you."),TEXT("Who hasn't walked since that day at the press."));
        }
        // Table for One can end before the convoy or the year of day labour.
        // Keep the opening cue used to release the first stone in Heavy Lifting.
        if(bBoatSpeech)
        {
            Ready.ReplaceInline(TEXT("Watch strangers fish from Abba's boat?"),TEXT("Wait for them to take Abba's boat again?"));
            Ready.ReplaceInline(TEXT("A year of carrying other men's stones while other men fish my boat."),TEXT("I thought once we had the boat back I'd be done hauling stone."));
        }
    }
    if(NewClues.Num()&&ClueLeft<=0)
    {
        Clue=NewClues[0];NewClues.RemoveAt(0);Journal.Add(Clue);ClueLeft=7/Pace;
        UE_LOG(LogTemp,Display,TEXT("NIGHT clue %s"),*Clue);
    }
    if(bReady)
    {
        // A branch may pass over some of them.
        for(int32 I=0;I<Waits.Num();++I)if(Bare(Ready).Contains(Waits[I])){Waits.RemoveAt(0,I);Held=Waits[0];Words.Reset();return;}
        bReady=false;Say(Ready,ReadyTags);return;
    }
    if(Choices.Num())return;
    // Keep Ink's original indices when the boat is home and the harbor question is omitted.
    int32 InkIndex=0;
    for(UInkpotChoice* C:Ink->GetCurrentChoices())
    {
        const FString Option=C->GetString();
        const int32 OriginalIndex=InkIndex++;
        if(bBoatSpeech&&(Option.Contains(TEXT("The boat will be at the harbor"))
            ||Option.Contains(TEXT("Did you see the boat go out this morning?"))
            ||Option.Contains(TEXT("I'll get the boat back, Abba."))))continue;
        ChoiceIndices.Add(OriginalIndex);
        Choices.Add(Option);
    }
    if(!Choices.Num()){bOver=!Ink->CanContinue();Words.Reset();}
}

// ---- what is kept between one evening and the next ----
namespace LakeBasketSlot
{
    static FUObjectAnnotationSparseBool Runs;
    bool Available(){return !FParse::Param(FCommandLine::Get(),TEXT("WitnessStream"));}
    static FString File(){return FPaths::ProjectSavedDir()/TEXT("SaveGames/FirstBasket/witness.json");}
    bool Saved(){return Available()&&FPaths::FileExists(File());}
    void Select(ULakeStory* Story,bool bBasket)
    {
        if(bBasket&&Available())Runs.Set(Story);
        else Runs.Clear(Story);
    }
    bool Active(const ULakeStory* Story){return Story&&Runs.Get(Story);}
}
static FString KeptFile(const ULakeStory* Story=nullptr)
{
    if(LakeBasketSlot::Active(Story))return LakeBasketSlot::File();
    const FString Saves=FPaths::ProjectSavedDir()/TEXT("SaveGames");
    if(!FParse::Param(FCommandLine::Get(),TEXT("WitnessStream")))
        return Saves/TEXT("witness.json");
    // A streaming player must never see the desktop save or another guest.
    FString Slot;
    FParse::Value(FCommandLine::Get(),TEXT("WitnessSlot="),Slot);
    const FRegexPattern ValidSlot(TEXT("^[0-9a-f]{64}$"));
    FRegexMatcher Match(ValidSlot,Slot);
    if(Slot.Len()!=64 || !Match.FindNext())
    {
        static const FString Guest=FGuid::NewGuid().ToString();
        Slot=Guest;
    }
    return Saves/TEXT("LakeStream")/Slot/TEXT("witness.json");
}
bool ULakeStory::Kept(){return FPaths::FileExists(KeptFile());}
TArray<FString> ULakeStory::Remembers() const
{
    // Everything the script declares, by name.
    TArray<FString> Names;const UInkpotStoryAsset* Script=LoadObject<UInkpotStoryAsset>(nullptr,TEXT("/Game/Story/story.story"));if(!Script)return Names;
    FRegexMatcher Find(FRegexPattern(TEXT("\"VAR=\":\"(\\w+)\"")),Script->GetCompiledJSON());while(Find.FindNext())Names.AddUnique(Find.GetCaptureGroup(1));
    return Names;
}
void ULakeStory::Study()
{
    const int32 Date=Number(TEXT("day"));
    if(Date!=LastStudy){LastStudy=Date;Intelligence=FMath::Clamp(Intelligence+1,15,100);}
}
// Keep the animal with the same story through a mission and a save.
// No mount object, path, or transient riding pose crosses a world boundary.
namespace LakeTether
{
    struct FPlace
    {
        FVector Foot=FVector::ZeroVector;
        float Facing=0;
        bool Used=false;
        bool IsDefault() const { return !Used; }
    };
    static FUObjectAnnotationSparse<FPlace,true> Positions;
    bool Read(const ULakeStory* Story,FVector& Foot,float& Facing)
    {
        if(!Story)return false;
        const auto P=Positions.GetAnnotation(Story);
        if(!P.Used)return false;
        Foot=P.Foot;Facing=P.Facing;
        return true;
    }
}
void ULakeStory::RememberPlace(APawn* Walker)
{
    if(!Walker || Walker->GetActorLocation().ContainsNaN())return;
    WorldPosition=Walker->GetActorLocation();
    WorldYaw=Walker->GetControlRotation().Yaw;
    bWorldPosition=true;
    const auto* Me=Cast<ALakeWalker>(Walker);
    if(Me&&Me->Mount&&Me->Mount->Root.IsValid())
    {
        const auto* Root=Me->Mount->Root.Get();
        const FVector Feet=Root->GetComponentLocation();
        const float Heading=float(Root->GetComponentRotation().Yaw);
        if(!Feet.ContainsNaN()&&Feet.Z>=-18.&&FMath::IsFinite(Heading))
            LakeTether::Positions.AddAnnotation(this,LakeTether::FPlace{Feet,Heading,true});
    }
}
bool ULakeStory::RestorePlace(APawn* Walker) const
{
    if(!Walker||!bWorldPosition)return false;
    // Returning on the same patch of ground is a continuation. Preserve
    // the actual view pitch, free-look and body yaw across the handoff.
    if(Walker->GetActorLocation().Equals(WorldPosition,1.)&&
        FMath::Abs(FMath::FindDeltaAngleDegrees(double(Walker->GetControlRotation().Yaw),double(WorldYaw)))<.5)return true;
    if(!Walker->TeleportTo(WorldPosition,FRotator(0,WorldYaw,0)))return false;
    if(AController* C=Walker->GetController())C->SetControlRotation(FRotator(0,WorldYaw,0));
    return true;
}
bool ULakeStory::Saves(int32 At,float Hour)
{
    if(!Wake())return false;
    const TSharedRef<FJsonObject> O=MakeShared<FJsonObject>(),V=MakeShared<FJsonObject>(),W=MakeShared<FJsonObject>();O->SetNumberField(TEXT("version"),1);O->SetNumberField(TEXT("at"),At);O->SetNumberField(TEXT("hour"),Hour);
    for(const FString& N:Remembers())
    {
        FInkpotValue X;bool bHas=false;Ink->GetValue(N,X,bHas);if(!bHas||!X.IsValid())continue;
        if(UInkpotValueLibrary::IsInkpotValueBool(X))V->SetBoolField(N,UInkpotValueLibrary::InkpotValueAsBool(X));
        else if(UInkpotValueLibrary::IsInkpotValueInt(X))V->SetNumberField(N,UInkpotValueLibrary::InkpotValueAsInt(X));
        else if(UInkpotValueLibrary::IsInkpotValueString(X))V->SetStringField(N,UInkpotValueLibrary::InkpotValueAsString(X));
    }
    TArray<TSharedPtr<FJsonValue>> P,J,K;for(const FString& S:Heard)K.Add(MakeShared<FJsonValueString>(S));O->SetArrayField(TEXT("heard"),K);for(const FString& S:Past)P.Add(MakeShared<FJsonValueString>(S));for(const FString& S:Journal)J.Add(MakeShared<FJsonValueString>(S));for(const auto& A:Wanted)W->SetNumberField(A.Key,A.Value);
    O->SetArrayField(TEXT("past"),P);O->SetArrayField(TEXT("journal"),J);O->SetObjectField(TEXT("wanted"),W);O->SetObjectField(TEXT("remembers"),V);
    O->SetStringField(TEXT("informer"),Informer);
    O->SetNumberField(TEXT("health"),Health);O->SetNumberField(TEXT("strength"),Strength);O->SetNumberField(TEXT("intelligence"),Intelligence);
    O->SetNumberField(TEXT("mealDay"),LastMeal);O->SetNumberField(TEXT("restDay"),LastRest);O->SetNumberField(TEXT("workDay"),LastWork);
    O->SetNumberField(TEXT("studyDay"),LastStudy);O->SetNumberField(TEXT("readingDay"),LastReading);
    O->SetNumberField(TEXT("firstBasket"),static_cast<int32>(FirstBasket));
    O->SetNumberField(TEXT("basketDay"),BasketDay);
    O->SetBoolField(TEXT("basketNeighborHeard"),bBasketNeighborHeard);
    O->SetNumberField(TEXT("marketShower"),static_cast<int32>(MarketShower));
    O->SetNumberField(TEXT("showerDay"),ShowerDay);
    // An open window is still playable. Only an actual reload should leave
    // the fish for Nahum to pick up. Other saves during the gust keep this.
    if(MarketShower==EShower::None&&ShowerDay>0)O->SetBoolField(TEXT("showerPending"),true);
    O->SetNumberField(TEXT("nahumGreetDay"),NahumGreetDay);
    O->SetNumberField(TEXT("miriamGreetDay"),MiriamGreetDay);
    O->SetBoolField(TEXT("caughtFish"),bCaughtFish);
    O->SetBoolField(TEXT("showerRemembered"),bShowerRemembered);
    O->SetBoolField(TEXT("nahumRepaid"),bNahumRepaid);
    O->SetBoolField(TEXT("nahumMadeWhole"),bNahumMadeWhole);
    O->SetBoolField(TEXT("hamutalHeard"),bHamutalHeard);
    O->SetBoolField(TEXT("nahumMorning"),bNahumMorning);
    O->SetNumberField(TEXT("marketDay"),MarketDay);
    TSharedPtr<FJsonObject> Prices=MakeShared<FJsonObject>();
    for(const auto& Pair:MarketTerms)Prices->SetNumberField(Pair.Key,Pair.Value);
    O->SetObjectField(TEXT("marketTerms"),Prices);
    TArray<TSharedPtr<FJsonValue>> Sites,Cells;
    for(const FString& Site:Discovered)Sites.Add(MakeShared<FJsonValueString>(Site));
    for(const FIntPoint& Cell:Explored)Cells.Add(MakeShared<FJsonValueString>(FString::Printf(TEXT("%d,%d"),Cell.X,Cell.Y)));
    O->SetArrayField(TEXT("discovered"),Sites);O->SetArrayField(TEXT("explored"),Cells);
    if(At==4&&bWorldPosition)
    {
        O->SetNumberField(TEXT("x"),WorldPosition.X);O->SetNumberField(TEXT("y"),WorldPosition.Y);
        O->SetNumberField(TEXT("z"),WorldPosition.Z);O->SetNumberField(TEXT("yaw"),WorldYaw);
        FVector Feet;float Heading;
        if(LakeTether::Read(this,Feet,Heading))
        {
            O->SetNumberField(TEXT("mountX"),Feet.X);O->SetNumberField(TEXT("mountY"),Feet.Y);
            O->SetNumberField(TEXT("mountZ"),Feet.Z);O->SetNumberField(TEXT("mountYaw"),Heading);
        }
    }
    // Written beside the old one first, so that a crash in the middle leaves the old one whole.
    FString Out;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&Out));const FString To=KeptFile(this),New=To+TEXT(".new");
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(To),true);
    const bool bDone=FFileHelper::SaveStringToFile(Out,*New,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&IFileManager::Get().Move(*To,*New,true,true);
    UE_LOG(LogTemp,Display,TEXT("NIGHT kept at %d, %.1f: %d, %d remembered, %d behind him"),At,Hour,bDone,V->Values.Num(),Past.Num());return bDone;
}
bool ULakeStory::Recalls(int32& At,float& Hour)
{
    FString Text0;TSharedPtr<FJsonObject> O;if(!Wake()||!FFileHelper::LoadFileToString(Text0,*KeptFile(this))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text0),O)||!O.IsValid()){UE_LOG(LogTemp,Error,TEXT("NIGHT nothing kept that can be read"));return false;}
    if(!O->TryGetNumberField(TEXT("at"),At)||At<2||At>4||!O->TryGetNumberField(TEXT("hour"),Hour)||
        !O->HasTypedField<EJson::Array>(TEXT("past"))||!O->HasTypedField<EJson::Array>(TEXT("journal"))||
        !O->HasTypedField<EJson::Object>(TEXT("wanted"))||!O->HasTypedField<EJson::Object>(TEXT("remembers")))return false;
    Past.Reset();Journal.Reset();Wanted.Reset();Heard.Reset();if(const TArray<TSharedPtr<FJsonValue>>* K=nullptr;O->TryGetArrayField(TEXT("heard"),K))for(const auto& V:*K)Heard.Add(V->AsString());
    Informer.Reset();O->TryGetStringField(TEXT("informer"),Informer);
    const auto Value=[&O](const TCHAR* Key,int32 Fallback=-1){int32 N;return O->TryGetNumberField(Key,N)?N:Fallback;};
    Health=FMath::Clamp(Value(TEXT("health"),55),15,100);Strength=FMath::Clamp(Value(TEXT("strength"),55),15,100);
    Intelligence=FMath::Clamp(Value(TEXT("intelligence"),55),15,100);
    LastMeal=Value(TEXT("mealDay"));LastRest=Value(TEXT("restDay"));LastWork=Value(TEXT("workDay"));
    LastStudy=Value(TEXT("studyDay"));LastReading=Value(TEXT("readingDay"));
    const int32 Stage=Value(TEXT("firstBasket"),0);
    FirstBasket=Stage>=0&&Stage<=static_cast<int32>(EBasket::Shared)?static_cast<EBasket>(Stage):EBasket::None;
    BasketDay=Value(TEXT("basketDay"),-1);
    bBasketNeighborHeard=false;O->TryGetBoolField(TEXT("basketNeighborHeard"),bBasketNeighborHeard);
    const int32 ShStage=Value(TEXT("marketShower"),0);
    MarketShower=ShStage>=0&&ShStage<=static_cast<int32>(EShower::Ignored)?static_cast<EShower>(ShStage):EShower::None;
    ShowerDay=Value(TEXT("showerDay"));
    NahumGreetDay=Value(TEXT("nahumGreetDay"));
    MiriamGreetDay=Value(TEXT("miriamGreetDay"));
    bCaughtFish=false;bShowerRemembered=false;
    O->TryGetBoolField(TEXT("caughtFish"),bCaughtFish);
    O->TryGetBoolField(TEXT("showerRemembered"),bShowerRemembered);
    MarketDay=Value(TEXT("marketDay"));
    MarketTerms.Reset();
    if(const TSharedPtr<FJsonObject>* Prices=nullptr;O->TryGetObjectField(TEXT("marketTerms"),Prices))
        for(const auto& Pair:(*Prices)->Values)
        {
            int32 Flags=0;
            if(Pair.Value.IsValid()&&Pair.Value->TryGetNumber(Flags)&&Flags>0&&Flags<=15)
            {
                // Each direction needs an actual attempt before an agreed price is valid.
                if(!(Flags&1))Flags&=~2;
                if(!(Flags&4))Flags&=~8;
                if(Flags)MarketTerms.Add(FString(Pair.Key),Flags);
            }
        }
    Discovered.Reset();Explored.Reset();
    const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
    if(O->TryGetArrayField(TEXT("discovered"),Items))for(const auto& V:*Items)Discovered.Add(V->AsString());
    if(O->TryGetArrayField(TEXT("explored"),Items))for(const auto& V:*Items)
    {
        FString X,Y;int32 I=0,J=0;
        if(V->AsString().Split(TEXT(","),&X,&Y)&&LexTryParseString(I,*X)&&LexTryParseString(J,*Y))Explored.Add(FIntPoint(I,J));
    }
    bWorldPosition=At==4&&O->TryGetNumberField(TEXT("x"),WorldPosition.X)&&O->TryGetNumberField(TEXT("y"),WorldPosition.Y)&&
        O->TryGetNumberField(TEXT("z"),WorldPosition.Z)&&O->TryGetNumberField(TEXT("yaw"),WorldYaw)&&
        !WorldPosition.ContainsNaN()&&FMath::IsFinite(WorldYaw);
    LakeTether::Positions.RemoveAnnotation(this);
    LakeTether::FPlace P;
    if(bWorldPosition&&O->TryGetNumberField(TEXT("mountX"),P.Foot.X)&&O->TryGetNumberField(TEXT("mountY"),P.Foot.Y)&&
       O->TryGetNumberField(TEXT("mountZ"),P.Foot.Z)&&O->TryGetNumberField(TEXT("mountYaw"),P.Facing)&&
       !P.Foot.ContainsNaN()&&P.Foot.GetAbsMax()<1000000.&&P.Foot.Z>=-18.&&FMath::IsFinite(P.Facing))
    {
        P.Used=true;P.Facing=FRotator::NormalizeAxis(P.Facing);
        LakeTether::Positions.AddAnnotation(this,P);
    }
    for(const auto& V:O->GetArrayField(TEXT("past")))Past.Add(V->AsString());for(const auto& V:O->GetArrayField(TEXT("journal")))Journal.Add(V->AsString());for(const auto& V:O->GetObjectField(TEXT("wanted"))->Values)Wanted.Add(FString(V.Key),int32(V.Value->AsNumber()));
    int32 Known=0;const TArray<FString> Names=Remembers();
    for(const auto& V:O->GetObjectField(TEXT("remembers"))->Values)
    {
        const FString N(V.Key);if(!Names.Contains(N))continue;++Known;
        if(V.Value->Type==EJson::Boolean)Mark(*N,V.Value->AsBool());else if(V.Value->Type==EJson::Number)Count(*N,int32(V.Value->AsNumber()));else Set(*N,V.Value->AsString());
    }
    const int32 SavedDate=FMath::Max(1,Number(TEXT("day")));
    bool Pending=false;
    if(MarketShower==EShower::None&&ShowerDay>0&&ShowerDay<=SavedDate&&
       O->TryGetBoolField(TEXT("showerPending"),Pending)&&Pending)
    {
        MarketShower=EShower::Ignored;
        bShowerRemembered=false;
        UE_LOG(LogTemp,Display,TEXT("SHOWER recovered interrupted spill day=%d"),ShowerDay);
    }
    if(FirstBasket!=EBasket::Sold&&FirstBasket!=EBasket::Shared)BasketDay=-1;
    else if(BasketDay<1||BasketDay>SavedDate)BasketDay=SavedDate;
    if(MarketShower==EShower::None){ShowerDay=-1;bCaughtFish=bShowerRemembered=false;}
    else if(ShowerDay<1||ShowerDay>SavedDate)ShowerDay=SavedDate;
    if(MarketShower!=EShower::Helped)bCaughtFish=false;
    // Old saves carry only the spill. Never infer a spent favour from a greeting.
    const auto HasFlag=[&O](const TCHAR* Key){bool Flag=false;return O->TryGetBoolField(Key,Flag)&&Flag;};
    bNahumRepaid=MarketShower==EShower::Helped&&HasFlag(TEXT("nahumRepaid"));
    bNahumMadeWhole=MarketShower==EShower::Ignored&&HasFlag(TEXT("nahumMadeWhole"));
    bHamutalHeard=MarketShower!=EShower::None&&HasFlag(TEXT("hamutalHeard"));
    bNahumMorning=MarketShower!=EShower::None&&HasFlag(TEXT("nahumMorning"));
    if(BasketReady()&&Number(TEXT("fish"))<1)FirstBasket=EBasket::Promised;
    Lines=FMath::Max(Lines,1);UE_LOG(LogTemp,Display,TEXT("NIGHT recalls %d of %d"),Known,Names.Num());return true;
}
