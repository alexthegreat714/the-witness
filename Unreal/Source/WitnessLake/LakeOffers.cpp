#include "LakeScene.h"
#include "LakeStory.h"
#include "HalfwayThere.h"
#include "HeavyLifting.h"
#include "BehindClosedDoors.h"
#include "OldAcquaintance.h"
#include "DrinksAreOnMe.h"
#include "SleepingDogs.h"
#include "CleanHouse.h"
#include "FairShare.h"
#include "DryRun.h"
#include "TwoOrThreeWitnesses.h"
#include "NobodyHome.h"
#include "BorrowedTime.h"
#include "KnockAtTheDoor.h"
#include "OneNightOnly.h"
#include "HarvestIsPast.h"
#include "LakeErrand.h"

const TArray<FLakeOffer>& LakeOffers()
{
    static const TArray<FLakeOffer> All=[]
    {
    TArray<FLakeOffer> A={
        {TEXT("Halfway There"),TEXT("halfway"),TEXT("A potter waits with his family and a donkey on the road west of town in the mornings; they want company as far as the Jordan. A year goes by after that."),1,5.4f,11.5f,6.6f,{-155.5,58.2},{-150,56},
            {{TEXT("Cook"),nullptr,{-1.2,3.8}},{TEXT("Miriam"),nullptr,{.4,4.6}},{TEXT("Clerk"),TEXT("Villager"),{1.5,3.9},.68f}},TEXT("DonkeyPots"),{-3.2,4.9},{TEXT("U8 Shemaiah"),TEXT("U8 Rivkah"),TEXT("U8 Avi")},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("Death and Taxes"));},[]()->UClass*{return AHalfwayThere::StaticClass();}},
        {TEXT("Heavy Lifting"),TEXT("heavy"),TEXT("Your father hauls stone at the synagogue in the mornings."),2,7.4f,12.5f,9.5f,{11.9,35.9},{11.9,35.9},{{TEXT("Salter"),nullptr,{-2.65,-2.0}}},nullptr,{},{TEXT("S1 Hanan")},
            [](const ULakeStory& S){return true;},[]()->UClass*{return AHeavyLifting::StaticClass();},[](const ULakeStory& S,TSet<FString>& Gone){Gone.Add(TEXT("S1 Hanan"));}},
        {TEXT("Behind Closed Doors"),TEXT("closed"),TEXT("Shelamzion, the tax farmer's housekeeper, may let you in to see Tamar. Go to his gate in the daytime."),2,8,17.5f,14.4f,{-58.3,74.7},{-58.1,77},{{TEXT("Widow"),TEXT("Slave"),{.3,1.5}}},nullptr,{},{TEXT("W1 Shelamzion")},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("Heavy Lifting"));},[]()->UClass*{return ABehindClosedDoors::StaticClass();},
            [](const ULakeStory& S,TSet<FString>& Gone){if(!S.Is(TEXT("tw_vouched")))Gone.Add(TEXT("E2 Abiud"));}},
        {TEXT("Old Acquaintance"),TEXT("old"),TEXT("The same man in a brown cloak is always near. He buys figs in the market in the forenoon."),2,8.5f,15,11,{-81.4,32.4},{-79.4,31},{{TEXT("Salter"),TEXT("Rags"),{2,-1.4}}},nullptr,{},{},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("Behind Closed Doors"))&&!S.Past.Contains(TEXT("One Night Only"));},[]()->UClass*{return AOldAcquaintance::StaticClass();}},
        {TEXT("Drinks Are on Me"),TEXT("drinks"),TEXT("A stranger buys wine for everyone at the harbor in the afternoons, and asks questions."),2,14,19.2f,17,{-86.6,20.6},{-90.6,17.2},{{TEXT("Clerk"),TEXT("Phoebus"),{-4.8,-2.0},1,true}},nullptr,{},{},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("Behind Closed Doors"))&&!S.Past.Contains(TEXT("One Night Only"));},[]()->UClass*{return ADrinksAreOnMe::StaticClass();}},
        {TEXT("Sleeping Dogs"),TEXT("sleeping"),TEXT("Somebody in town has been paid. The oil seller in the market sees who has silver, in the forenoon."),2,7.5f,12.5f,10,{-86.8,28.6},{-89.0,24.2},{{TEXT("Widow"),TEXT("Elder"),{-2.2,-4.4}}},nullptr,{},{TEXT("W5 Merab")},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("Old Acquaintance"))&&S.Past.Contains(TEXT("Drinks Are on Me"))&&!S.Past.Contains(TEXT("One Night Only"));},[]()->UClass*{return ASleepingDogs::StaticClass();}},
        {TEXT("Clean House"),TEXT("clean"),TEXT("The soldiers at the customs booth have something to say to each other at midday."),2,11,14.5f,12.1f,{-148,61},{-166.9,58.8},{},nullptr,{},{},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("Behind Closed Doors"))&&!S.Past.Contains(TEXT("One Night Only"));},[]()->UClass*{return ACleanHouse::StaticClass();}},
        {TEXT("Fair Share"),TEXT("fair"),TEXT("Yair wants a word with you on the shore, toward evening."),2,16.5f,20,18.5f,{-20.6,-8.9},{-16,-6},{{TEXT("Clerk"),TEXT("Yair"),{2.2,1.3}}},nullptr,{},{TEXT("W1 Yair")},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("Behind Closed Doors"))&&!S.Past.Contains(TEXT("One Night Only"))&&!S.BoatHome();},[]()->UClass*{return AFairShare::StaticClass();}},
        {TEXT("Dry Run"),TEXT("dry"),TEXT("Gidon the smuggler loads grain in the reeds east of the river mouth, once it is dark."),2,18.8f,23.6f,20.5f,{497.7,-225.7},{500.8,-231.3},{{TEXT("Salter"),TEXT("Gidon"),{3.1,-5.6}}},nullptr,{},{},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("No Questions Asked"))&&S.Past.Contains(TEXT("Heavy Lifting"));},[]()->UClass*{return ADryRun::StaticClass();}},
        {TEXT("Two or Three Witnesses"),TEXT("two"),TEXT("Yoezer the elder wants somebody who can say where Abiud the rope-maker was. He is in his courtyard in the forenoon."),2,7.5f,16,9.4f,{-43.8,40.1},{-48.2,42.3},{{TEXT("Clerk"),TEXT("Yoezer"),{-4.4,2.2},1,true}},nullptr,{},{TEXT("S3 Yoezer")},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("Behind Closed Doors"))&&!S.Past.Contains(TEXT("One Night Only"));},[]()->UClass*{return ATwoOrThreeWitnesses::StaticClass();}},
        {TEXT("Nobody Home"),TEXT("nobody"),TEXT("Yose waits at the lepers' rocks on the Bethsaida road at nightfall. He has heard something from the soldiers."),2,17.5f,22.5f,18.9f,{357.9,-20.6},{360.8,-26.3},{{TEXT("Clerk"),TEXT("Yose"),{2.9,-5.7}}},nullptr,{},{},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("Behind Closed Doors"))&&S.Past.Contains(TEXT("Out of Sight"))&&!S.Past.Contains(TEXT("One Night Only"));},[]()->UClass*{return ANobodyHome::StaticClass();},
            [](const ULakeStory& S,TSet<FString>& Gone){for(const TCHAR* N:{TEXT("E2 Hodiah"),TEXT("E2 Ittai"),TEXT("E2 Tirzah")})Gone.Add(N);}},
        {TEXT("Borrowed Time"),TEXT("borrowed"),TEXT("Ishmael of Chorazin lends silver at his table by the well there, in the daytime."),2,7,18,10.5f,{159.3,421.2},{161.2,418.7},{{TEXT("Cook"),TEXT("Pallu"),{1.9,-2.5},1,true}},nullptr,{},{},
            [](const ULakeStory& S){return true;},[]()->UClass*{return ABorrowedTime::StaticClass();}},
        {TEXT("A Knock at the Door"),TEXT("knock"),TEXT("You have hardly slept. Go home when it is late, and lie down."),2,19.5f,24,23.5f,{-21.4,18.6},{10,23},{},nullptr,{},{TEXT("W8 Zebulun"),TEXT("W8 Atarah")},
            [](const ULakeStory& S){int32 N=0;for(const TCHAR* K:{TEXT("Old Acquaintance"),TEXT("Drinks Are on Me"),TEXT("Sleeping Dogs"),TEXT("Clean House"),TEXT("Fair Share"),TEXT("Dry Run"),TEXT("Two or Three Witnesses"),TEXT("Nobody Home")})N+=S.Past.Contains(K);return N>=4;},[]()->UClass*{return AKnockAtTheDoor::StaticClass();},
            [](const ULakeStory& S,TSet<FString>& Gone){const FString C=S.Text(TEXT("kd_choice"));if(C!=TEXT("hid"))Gone.Add(TEXT("W8 Zebulun"));}},
        {TEXT("One Night Only"),TEXT("night"),TEXT("Eleazar is on the shore below the house toward evening. It is time, he says."),2,17,20.5f,18.6f,{-45.6,-8.2},{-42,-10.4},{{TEXT("Clerk"),nullptr,{3.4,-2}}},nullptr,{},{TEXT("S1 Eleazar")},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("A Knock at the Door"))&&S.Past.Contains(TEXT("Sleeping Dogs"));},[]()->UClass*{return AOneNightOnly::StaticClass();},
            [](const ULakeStory& S,TSet<FString>& Gone){const FString C=S.Text(TEXT("on_informer_choice"));if(C==TEXT("exiled")||C==TEXT("killed")||C==TEXT("eleazar"))Gone.Add(S.ShiphrahInformed()?TEXT("E1 Shiphrah"):TEXT("X3 Judah"));}},
        {TEXT("The Harvest Is Past"),TEXT("harvest"),TEXT("The others are at the table at home."),2,5,14,7.2f,{-21.4,17.9},{-22.6,13.4},{},nullptr,{},{TEXT("S1 Hanan"),TEXT("S1 Miriam"),TEXT("S1 Eleazar")},
            [](const ULakeStory& S){return S.Past.Contains(TEXT("One Night Only"));},[]()->UClass*{return AHarvestIsPast::StaticClass();},
            [](const ULakeStory& S,TSet<FString>& Gone){Gone.Add(TEXT("S1 Eleazar"));if(S.Is(TEXT("tamar_home")))Gone.Remove(TEXT("S1 Tamar"));if(S.Is(TEXT("hanan_recovered")))Gone.Remove(TEXT("S1 Hanan"));}},
    };
    for(const TArray<FLakeTale>* L:{&LakeTales(),&LakeChances()})for(const FLakeTale& T:*L){FLakeOffer& Q=A.Add_GetRef(T.Offer);Q.bSide=true;Q.Kind=[]()->UClass*{return ALakeErrand::StaticClass();};}
    return A;
    }();
    return All;
}
