#include "Townsfolk.h"
#include "DayJob.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"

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
    // Those with a part of their own in the story, who would not say what anybody says.
    bool Own(const FDweller& D)
    {
        for(const TCHAR* H:{TEXT("S1"),TEXT("S2"),TEXT("S3"),TEXT("H1"),TEXT("W1"),TEXT("W2"),TEXT("W7"),TEXT("X6")})if(D.House==H)return true;
        return D.Size<.85f;
    }
    bool About(const FDweller& D){return !D.bHidden&&D.Now.GetLocation().Z>-50000&&D.Doing!=2;}      // not lying asleep, and not away
    bool Woman(const FDweller& D){return D.Kind==1||D.Kind==2;}
    const FGoods* Sells(const FDweller& D,float Hour){if(Hour<6.6f||Hour>18.2f||D.Way.Num()||D.Doing==1)return nullptr;for(const FGoods& G:Wares)if(D.Work==G.Work)return &G;return nullptr;}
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
    // A new day: everybody may be greeted again, there is work again, and those who want him have one day less of it in mind.
    if(!bAuto&&Story->LastMeal!=Story->Number(TEXT("day")))
    {
        Story->Health=FMath::Clamp(Story->Health-2,15,100);
        Story->Strength=FMath::Clamp(Story->Strength-1,15,100);
    }
    Story->Count(TEXT("day"),Story->Number(TEXT("day"))+1);Greeted.Reset();bWorked=bAttended=false;
    Folk->Turn(Story->Number(TEXT("day")));if(Abroad)Abroad->Turn(Folk->Date);
    Not.Reset();RollDay();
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
    if(Knot){Story->Picked.Reset();Story->Begin(Knot,{});}
}
void ATownDay::Hushes()
{
    if(Around().People.IsValidIndex(Talker))Around().People[Talker].bKept=false;
    if(Speech>=Chats)Me->bSeated=false;
    Speech=Quiet;Talker=Pair=-1;bReading=false;Menu.Reset();Story->Choices.Reset();Story->Words.Reset();Calm=FMath::Max(Calm,9.f);
}
void ATownDay::Wares0()
{
    // What he may do at the stall, or at home with the household's pot.
    Menu.Reset();Story->Choices.Reset();const auto Row=[this](const TCHAR* Key,const FString& Say){Menu.Add(Key);Story->Choices.Add(Say);};const int32 Has=Story->Number(TEXT("purse")),Fish=Story->Number(TEXT("fish"));
    if(Speech==Gives)
    {
        if(Has>=16)Row(TEXT("one"),TEXT("[Put a denarius in the pot.]"));if(Has>0)Row(TEXT("all"),FString::Printf(TEXT("[Put all of it in the pot.   %s]"),*Coins(Has)));Row(TEXT("done"),TEXT("[Keep it.]"));return;
    }
    const FGoods* G=nullptr;for(const FGoods& W:Wares)if(Around().People[Talker].Work==W.Work)G=&W;if(!G){Hushes();return;}
    const auto Cost=[this](int32 C){return Price(C);};
    Row(TEXT("a"),FString::Printf(TEXT("[Buy %s.   %s]"),G->A,*Coins(Cost(G->CostA))));Row(TEXT("b"),FString::Printf(TEXT("[Buy %s.   %s]"),G->B,*Coins(Cost(G->CostB))));
    if(!FCString::Strcmp(G->Work,TEXT("fishmonger"))&&Fish>0)Row(TEXT("sell"),FString::Printf(TEXT("[Sell a basket of fish.   %s, less %d to the booth]"),*Coins(FishPrice+(bMore?2:0)),Booth));
    if(!bHaggled)Row(Menu.Contains(TEXT("sell"))?TEXT("more"):TEXT("less"),Menu.Contains(TEXT("sell"))?TEXT("[Ask for more for the fish.]"):TEXT("[Ask for a better price.]"));
    Row(TEXT("ask"),TEXT("[Ask about the goods.]"));Row(TEXT("done"),TEXT("[That's all.]"));
}
int32 ATownDay::Price(int32 Base) const
{
    const int32 Bargain=bLess?FMath::CeilToInt(Base*.75f):Base;
    const int32 Discount=bAuto?0:FMath::Clamp((Story->Intelligence-55)/3,0,3);
    return FMath::Max(1,Bargain-FMath::Min(Discount,Base/4));
}
void ATownDay::Chose(int32 Pick)
{
    if(!Menu.IsValidIndex(Pick))return;
    const FString Key=Menu[Pick];const int32 Has=Story->Number(TEXT("purse"));Menu.Reset();Story->Choices.Reset();UE_LOG(LogTemp,Display,TEXT("TOWN chooses %s, purse %d"),*Key,Has);
    if(Speech==Gives)
    {
        const int32 Put=Key==TEXT("one")?16:Key==TEXT("all")?Has:0;if(Put){Story->Count(TEXT("purse"),Has-Put);Story->Count(TEXT("pot"),Story->Number(TEXT("pot"))+Put);Me->Notice=FString::Printf(TEXT("The household pot holds %s"),*Coins(Story->Number(TEXT("pot"))));Me->NoticeLeft=5;}
        Hushes();if(Put)Checkpoint();return;
    }
    const FGoods* G=nullptr;for(const FGoods& W:Wares)if(Around().People[Talker].Work==W.Work)G=&W;
    if(Key==TEXT("done")){if(bHaggled&&!bDealt)Story->Begin(TEXT("trade_no_deal"),{}),Told=9;else Hushes();return;}
    if(Key==TEXT("ask")){Story->Begin(TEXT("trade_ask"),{});return;}
    if(Key==TEXT("less")||Key==TEXT("more")){bHaggled=true;Story->Begin(Key==TEXT("less")?TEXT("trade_haggle_down"):TEXT("trade_haggle_up"),{});bAsksLess=Key==TEXT("less");if(!bAsksLess)bMore=true;return;}
    if(Key==TEXT("sell")){bDealt=true;Story->Count(TEXT("fish"),Story->Number(TEXT("fish"))-1);Story->Count(TEXT("purse"),Has+FishPrice+(bMore?2:0)-Booth);Checkpoint();Story->Begin(TEXT("trade_deal"),{});return;}
    if(!G){Hushes();return;}
    const int32 Full=Key==TEXT("a")?G->CostA:G->CostB,Cost=Price(Full);
    if(Cost>Has){Story->Begin(TEXT("trade_no_money"),{});return;}
    bDealt=true;Story->Count(TEXT("purse"),Has-Cost);Story->Count(TEXT("pot"),Story->Number(TEXT("pot"))+Full);
    const FString& Work=Around().People[Talker].Work;
    if(Story->LastMeal!=Folk->Date&&(Work==TEXT("baker")||Work==TEXT("fishmonger")||Work==TEXT("grain dealer")))
    {
        Story->LastMeal=Folk->Date;
        Story->Health=FMath::Clamp(Story->Health+2,15,100);
        Story->Strength=FMath::Clamp(Story->Strength+1,15,100);
        Me->Notice=TEXT("A meal from the market");Me->NoticeLeft=4;
    }
    Checkpoint();Story->Begin(TEXT("trade_deal"),{});
}
bool ATownDay::Talks(float Dt)
{
    // Coins he carries, on the screen while he is free in the town.
    const int32 Has=Story->Number(TEXT("purse")),Fish=Story->Number(TEXT("fish"));Coin=Coins(Has)+(Fish?FString::Printf(TEXT("      %d %s of fish"),Fish,Fish>1?TEXT("baskets"):TEXT("basket")):FString());
    if(Led>=0||Asked>=0||Until>=0){if(Speech!=Quiet)Hushes();return true;}
    const FVector At=Me->GetActorLocation(),Eyes=Me->GetEye()->GetComponentLocation(),Way=Me->GetControlRotation().Vector();FHands H=Read(Dt);if(bAuto){if(!Tours(H,Dt))return true;Tries(H,Dt);}
    if(Speech!=Quiet)
    {
        const bool bHeld=Speech>=Chats;const FDweller* D=Around().People.IsValidIndex(Talker)?&Around().People[Talker]:nullptr;Prompt.Reset();
        if(!bAuto&&bHeld&&(!D||!About(*D)||FVector::Dist(D->Now.GetLocation(),At)>420))
        {
            Hushes();return true;
        }
        if(bAuto&&bHeld&&D)
        {
            Me->bSeated=true;const FVector Face=D->Now.GetLocation()+FVector(0,0,(D->Doing==1?115:142)*D->Size);
            if(AController* C=Me->GetController())C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),(Face-Eyes).Rotation(),Dt,5));
        }
        else if(D&&FVector::Dist2D(D->Now.GetLocation(),At)>(bReading?2000:1300)){bReading=false;Hushes();return true;}
        if(Menu.Num()){if(H.Pick>=0)Chose(H.Pick);return true;}
        if(H.Pick>=0)Story->Pick(H.Pick);
        if(!Story->Words.IsEmpty())Asked0=Story->Words;Story->Tick(Dt,H.bNext);if(!Story->bOver||Story->Choices.Num()||!Story->Words.IsEmpty())return true;
        // What was being said is said.
        if(Speech==Trades){if(Told==9){Hushes();return true;}if(bAsksLess&&bHaggled&&!bLess&&Asked0.Contains(TEXT("halfway")))bLess=true;Wares0();return true;}
        if(Speech==Hires)
        {
            const FHire* J=nullptr;for(const FHire& W:Hiring)if(D&&D->Name==W.Who)J=&W;const FString Said=Story->Picked;
            if(J&&Said.Contains(TEXT("What's in them"))&&!Menu.Num()&&Told==0){Told=1;Story->Begin(TEXT("cargo_after"),{});return true;}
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
        else if(bHome&&Has>0){Prompt=Named+TEXT("     E   Money for the house");if(H.bUse){Opens0(nullptr,Gives,Who0);Wares0();return true;}}
        else if(J){Prompt=Named+TEXT("     E   Ask for work");if(H.bUse){Opens0(J->Knot,Hires,Who0);return true;}}
        else if(G){Prompt=Named+TEXT("     E   Trade");if(H.bUse){bLess=bMore=bHaggled=bDealt=bAsksLess=false;Opens0(TEXT("trade_greet"),Trades,Who0);return true;}}
        else if(!Own(*F)){Prompt=Named+TEXT("     E   Talk");if(H.bUse){Opens0(*Lines0(TEXT("talk")),Chats,Who0);return true;}}
    }
    if(Calm<=0)
    {
        // Somebody he passes says a word to him, once in a day.
        for(int32 I=0;I<Around().People.Num();++I)
        {
            const FDweller& D=Around().People[I];if(Own(D)||!About(D)||Greeted.Contains(D.Name))continue;const FVector To=D.Now.GetLocation()-At;
            if(To.Size2D()>330||FMath::Abs(To.Z)>250||(To.GetSafeNormal2D()|Way.GetSafeNormal2D())<.35f)continue;
            if(!Around().Sees(Eyes,D))continue;
            // On the Sabbath, on its eve, and on market days they have that to speak of.
            const int32* W=Story->Wanted.Find(TEXT("antipas"));const bool bFree=!W||*W<=0;const float H0=Folk->Hour;
            const TCHAR* Day0=!bFree||!D.Rest.Num()?nullptr:bRest?TEXT("greet_sabbath"):FMath::FRand()<.5f?nullptr:Folk->Date%7==6&&H0>13.5f&&H0<18.4f?TEXT("greet_eve"):Folk->Market()&&H0<13?TEXT("greet_market"):nullptr;
            Greeted.Add(D.Name);Calm=26;Opens0(Day0?Day0:*Lines0(TEXT("greet")),Greets,I);return true;
        }
    }
    if(Hum<=0)
    {
        // Two who stand together talk as he comes by.
        Hum=1;TArray<int32> Near0;
        if(Abroad)
        {
            // In the other towns the story says by name who is talking.
            for(int32 I=0;I<Abroad->People.Num();++I){const FDweller& D=Abroad->People[I];const float Off=FVector::Dist2D(D.Now.GetLocation(),At);if(D.bTells&&About(D)&&!D.Way.Num()&&Off<1100&&Off>200)Near0.Add(I);}
            if(Near0.Num()<2)return true;
            Hum=80;Calm=FMath::Max(Calm,16.f);Opens0(*Lines0(TEXT("gossip")),Gossips,Near0[0]);Pair=Near0[1];return true;
        }
        for(int32 I=0;I<Around().People.Num();++I){const FDweller& D=Around().People[I];if(!Own(D)&&About(D)&&!D.Way.Num()&&FVector::Dist2D(D.Now.GetLocation(),At)<950)Near0.Add(I);}
        for(int32 A:Near0)for(int32 B:Near0)
        {
            const FDweller &X=Around().People[A],&Y=Around().People[B];if(Woman(X)||!Woman(Y)||FVector::Dist2D(X.Now.GetLocation(),Y.Now.GetLocation())>430)continue;
            if(FVector::Dist2D((X.Now.GetLocation()+Y.Now.GetLocation())/2,At)<260)continue;
            Hum=80;Calm=FMath::Max(Calm,16.f);Story->Mark(TEXT("salome_near"),Y.Name==TEXT("Salome"));Opens0(TEXT("gossip"),Gossips,A);Pair=B;Story->Voices.Add(TEXT("townsman"),X.Name);Story->Voices.Add(TEXT("townswoman"),Y.Name);return true;
        }
    }
    return true;
}
void ATownDay::Tries(FHands& H,float Dt)
{
    // -LakeTalk: the test goes round the town, and does each of these with somebody.
    static const bool bTalk=Opening()==TEXT("talk");if(!bTalk)return;
    struct FTry{const TCHAR *Who,*Picks;float Hour;};
    static const FTry All[]={{TEXT("Malluch"),TEXT("0 1 2 3"),9.6f},{TEXT("Obed"),TEXT("0 0 4"),9.6f},{TEXT("Nahum"),TEXT("sell more sell a done"),9.8f},{TEXT("Merab"),TEXT("less a ask 0 2 b done"),10},{TEXT("Hilkiah"),TEXT("less done"),10.2f},{TEXT("Shallum"),TEXT("0 1 3"),10.4f},{TEXT("Raddai"),TEXT("1 0 4"),10.6f},{TEXT("Nebat"),TEXT("0 1 3"),10.9f},{TEXT("Asher"),TEXT("0 1 3"),11},{TEXT("Miriam"),TEXT("one all"),13.2f},{TEXT("*"),TEXT(""),10.2f}};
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
