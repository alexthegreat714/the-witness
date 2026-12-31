#include "LakeErrand.h"
#include "LakeStory.h"
#include "Townsfolk.h"

// Eight more side quests. Places are in town metres, and M() takes them from the lake map.
namespace
{
    using V=FVector2D;
    V M(double X,double Y){return ALakeErrand::M(X,Y);}
    const V Home(-21.4,18.6);
}

// ---- Shaphat and Mira ----
void ThickAsThieves(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("tt_lysias_way")};
    const V Market(-79,36),Girl(-76.8,34.8),Seat=M(1041.7,115),By=M(1043.5,114.8),Box=M(1042.5,113.9),Corner=M(1042.6,116.3),Shop=M(1052.6,134.6),ShopBy=M(1054.4,136);
    const auto Room=[=](FLakePart& P,bool bPurse)->FLakePart&{P.In({1030,105},{1072,150}).Cast({{L"shaphat",L"Cook",L"Elder",Seat,By,L"Sit"},{L"mira",L"Miriam",L"Rags",Corner,By,L"Exact",.78f}}).Has({{L"Stool",Seat},{L"Stool",Box},{L"Lamp",Box+V(-.7,.1),By,40}}).Fire(Box+V(-.7,.1),62,5,8);if(bPurse)P.Has({{L"Purse",Box,By,47}});return P;};

    E.Part(L"market",10,L"The market",Market,Girl).Cast({{L"mira",L"Miriam",L"Rags",Girl,Market,L"",.78f}}).Say(L"tht_pickpocket").After(L"mira",{V(-49.6,66),V(-20.6,60.2),V(14,88),V(44.8,112)},L"She has your purse. After her");
    E.Part(L"road",10.6f,L"The road up to Chorazin",M(982,183),M(1010,157)).In({965,100},{1072,195}).Cast({{L"mira",L"Miriam",L"Rags",M(996,170),M(1010,157),L"",.78f}}).After(L"mira",{M(1012,154),M(1036,144),M(1060,141),M(1061,118),M(1053,117.6),M(1043.4,115)},L"She is making for the town").Do([Q]{Q->Vanish(L"mira");}).Go(M(1046.2,115),L"She went into the black house");
    Room(E.Part(L"fence",10.8f,L"",By,Seat),true).Say(L"tht_fence",L"shaphat").Say(L"tht_test",L"").Do([=]{Q->Thing(L"MoneyBox",Box,By,47,.8f);});
    Room(E.Part(L"lock",11,L"",By,Box),false).Has({{L"MoneyBox",Box,By,47,.8f}}).Knack(Box,L"E   Lift the pin",4,L"Open the box without the key",.62f,.17f,4,L"fail").Say(L"tht_test_pass",L"").If([Q]{return Q->Chose(L"Not my trouble");},L"later").To(L"shop");
    Room(E.Part(L"fail",11.2f,L"",By,Box),false).Has({{L"MoneyBox",Box,By,47,.8f}}).Say(L"tht_test_fail",L"").To(L"lock");
    E.Part(L"shop",15,L"The wine shop, below the synagogue",ShopBy+V(1.8,-4.5),Shop).In({1030,105},{1085,160}).Cast({{L"lysias",L"Clerk",L"Soldier",Shop,ShopBy,L"Sit",1,true},{L"other",L"Cook",L"Villager",Shop+V(-3,1),Shop}}).Has({{L"Stool",Shop},{L"Stool",Shop+V(.9,-.7)},{L"Purse",Shop+V(.9,-.7),Shop,47},{L"Amphora",Shop+V(-1.2,.9)},{L"Amphora",Shop+V(-1.6,.5)}})
        .Say(L"tht_lysias",L"lysias").Do([Q]{if(Q->Is(L"tt_lysias_way",L"paid"))Q->Earns(-48);}).If([Q]{return !Q->Is(L"tt_lysias_way",L"stole_tally");},L"teacher")
        .Knack(Shop+V(-.6,-.9),L"E   Ease it off his belt",3,L"Get round behind him, and take the tally while he counts",.8f,.13f,3,L"felt").Do([Q]{Q->Tell1(L"Ten years of names, on one strip of wood");}).Wait(1.2f).To(L"teacher");
    E.Part(L"felt",15.4f,L"",ShopBy,Shop).In({1030,105},{1085,160}).Cast({{L"lysias",L"Clerk",L"Soldier",Shop+V(.4,-.6),ShopBy,L"Fights",1,true}}).Do([Q]{Q->Tell1(L"He has felt it");}).Rout({L"lysias,4"},L"Get the tally from him");
    Room(E.Part(L"teacher",18,L"Shaphat's house",By,Seat),false).Say(L"tht_teacher",L"shaphat").Do([=]{Q->Thing(L"MoneyBox",Box,By,47,.8f);}).Knack(Box,L"E   Lift the pin",6,L"The good box",.78f,.15f,5).End(20,L"A lock is a door that is afraid of you");
    E.Part(L"later",11.4f,L"",M(1062,136),Shop).In({1030,105},{1085,160}).Do([Q]{Q->Refuses(L"The door's open if you change your mind");});
}

// ---- the old guard's sword ----
void OldSoldiers(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("os_sword_way")};E.InHand(L"Sword",FTransform(FRotator(58,-14,0),FVector(50,24,-36)));
    const V Sand(-30,-6.4),By(-32.6,-3.4),Hearth=Home+V(-3.4,-3.6),HearthBy=Hearth+V(1.7,.5),Table=M(1059,137.4),TableBy=M(1059,134.6),Gate=M(1073.6,138.6),Chest=M(1078.4,149.6),Shore(-109.4,-1),ShoreBy(-107.4,.6);
    const auto Market=[=](FLakePart& P)->FLakePart&{return P.In({1035,110},{1090,160}).Cast({{L"ishmael",L"Cook",L"Pallu",M(1060.6,137.6),TableBy},{L"guard",L"Salter",L"Igal",M(1062.4,136.4),TableBy}}).Has({{L"Stool",Table,TableBy},{L"MoneyBox",Table,TableBy,47}});};
    const auto Dawn=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"dizas",L"Salter",L"Elder",Shore,ShoreBy}});};

    E.Part(L"sand",18.4f,L"The shore, by the harbor",By,Sand).Cast({{L"jakim",L"Salter",L"Pallu",Sand+V(-.9,.7),Sand,L"Fights"},{L"other",L"Clerk",L"Villager",Sand+V(.9,.9),Sand,L"Fights"},{L"third",L"Salter",L"Villager",Sand+V(.2,-1.1),Sand,L"Fights"},{L"dizas",L"Salter",L"Elder",Sand,Sand+V(1,.2),L"Lie"}}).Say(L"os_brawl",L"",{}).Rout({L"jakim,3",L"other,2",L"third,2"},L"Get them off him").Do([Q]{Q->GoodName(1);}).Wait(1.4f);
    E.Part(L"sober",6.6f,L"The next morning",HearthBy,Hearth).Cast({{L"dizas",L"Salter",L"Elder",Hearth+V(-1.4,-.4),Hearth,L"Sit"}}).Has({{L"Campfire",Hearth},{L"Stool",Hearth+V(-1.4,-.4)}}).Fire(Hearth,30,5,14).Say(L"os_sober",L"dizas").Say(L"os_sword",L"dizas");
    Market(E.Part(L"ishmael",11,L"Market day in Chorazin",M(1056.8,131.6),Table)).Folk(M(1052,133),7,4.6f,5).Say(L"os_ishmael",L"ishmael").If([Q]{return Q->Is(L"os_sword_way",L"dice");},L"bones").If([Q]{return Q->Is(L"os_sword_way",L"stolen");},L"night").Do([Q]{Q->Earns(Q->Chose(L"You paid three")?-144:-176);}).To(L"back");
    Market(E.Part(L"bones",11.4f,L"",TableBy,Table)).Knack(TableBy,L"E   Throw",3,L"Three good throws take the sword",.95f,.17f,3,L"lost").Do([Q]{Q->Tell1(L"He pushes the sword across without a word");}).Wait(1.6f).To(L"back");
    Market(E.Part(L"lost",11.6f,L"",TableBy,Table)).Do([Q]{Q->Earns(-FMath::Min(48,Q->S().Number(TEXT("purse"))));Q->Tell1(L"He sweeps your coins into his box, and smiles");}).Say(L"os_ishmael.os_ishmael_talk",L"").If([Q]{return Q->Is(L"os_sword_way",L"dice");},L"bones").If([Q]{return Q->Is(L"os_sword_way",L"stolen");},L"night").Do([Q]{Q->Earns(Q->Chose(L"You paid three")?-144:-176);}).To(L"back");
    E.Part(L"night",23.4f,L"Ishmael's house, that night",M(1070,130),Gate).In({1035,110},{1095,160}).Night().Cast({{L"guard",L"Salter",L"Igal",M(1078,143),M(1078,140)}}).Has({{L"MoneyBox",Chest,M(1076,146),0,1.5f},{L"Torch",M(1074.8,137.6),Gate,150}}).Fire(M(1074.8,137.9),215,7,14).Set([=]{Q->Rounds(L"guard",{M(1079.4,142),M(1074.6,141),M(1074,146)},90);})
        .Hide(Chest,{L"guard"},L"His strongbox is in the yard, behind the house",10).Knack(Chest,L"E   Lift the pin",4,L"Open the strongbox",.66f,.16f,4).Do([Q]{Q->Take(L"Sword",true);}).Hide(M(1066,128),{L"guard"},L"Out again, with the sword",10);
    Dawn(E.Part(L"back",6,L"The shore, at dawn",ShoreBy,Shore)).Set([Q]{Q->Take(L"Sword",true);}).Say(L"os_training",L"dizas",{},L"Bring Dizas his sword").Knack(Shore,L"E   Cut",4,L"Cut through where he'll be",.6f,.18f,4).Say(L"os_training",L"");
    Dawn(E.Part(L"second",6,L"The next dawn",ShoreBy,Shore)).Set([Q]{Q->Take(L"Sword",true);}).Knack(Shore,L"E   Cut",5,L"Again",.76f,.16f,4).Say(L"os_training",L"");
    Dawn(E.Part(L"third",6,L"And the one after",ShoreBy,Shore)).Set([Q]{Q->Take(L"Sword",true);}).Knack(Shore,L"E   Cut",6,L"Again",.92f,.15f,4).Say(L"os_training",L"");
    Dawn(E.Part(L"gift",6.2f,L"The last morning",ShoreBy,Shore)).Set([Q]{Q->Wears(L"dizas",L"Sword",L"hand_r",{0,8,-6});}).Say(L"os_gift",L"dizas").End(7,L"A sword from Herod's own guard");
}

// ---- the tutor and the cup ----
void ItsAllGreek(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("ig_greek_lessons?")};
    const V Gate(92.4,143.6),Out(89.2,144.6),Step(90.4,142),Yard(103,139),Cook(112,131.6),Stable(100.6,136.8),Dining(100.6,151),Bunk(97.6,146),Room(104.6,150.6);
    const auto House=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"theodotos",L"Clerk",L"Elder",Yard+V(-1.8,2.4),Yard},{L"phoebus",L"Cook",L"Slave",Cook,Cook+V(-2,1)},{L"syros",L"Clerk",L"Slave",Stable,Stable+V(-1,2),L"",.86f},{L"philon",L"Cook",L"Neighbor",Yard+V(3.4,-1.6),Yard}});};

    E.Part(L"gate",10,L"The centurion's gate",Out+V(-2.6,.4),Gate).Cast({{L"philon",L"Cook",L"Neighbor",Gate+V(-.4,.2),Out},{L"theodotos",L"Clerk",L"Elder",Out,Gate}}).Say(L"ig_gate").Send(L"philon",Gate+V(6,0)).Say(L"ig_tutor",L"theodotos").If([Q]{return Q->Chose(L"I can't go in there");},L"later");
    House(E.Part(L"house",11,L"Inside. You are unclean until evening",Gate+V(3.4,.2),Yard)).Seek({{Dining,L"ig_clue_hair",L"Look at the floor by the table"},{Bunk,L"ig_clue_sandals",L"Look under the bed"},{Cook+V(-1.4,.8),L"ig_cook",L"Ask the cook about the feast"},{Stable+V(1.2,.6),L"ig_stable_boy",L"Talk to the stable boy"},{Yard+V(1.6,.2),L"",L"Tell the steward what you think"}},L"Look round the house while they are busy. When you are sure, go to the steward in the yard");
    House(E.Part(L"reveal",15,L"The courtyard",Yard,Yard+V(3.4,-1.6))).Set([=]{Q->Send0(L"syros",L"theodotos");Q->Send0(L"phoebus",L"philon");}).Say(L"ig_reveal",L"").If([Q]{return Q->Chose(L"The cook")||Q->Chose(L"You were right")||Q->Chose(L"I don't know yet");},L"wrong").Do([Q]{Q->GoodName(1);}).To(L"lesson");
    House(E.Part(L"wrong",15.4f,L"The next day",Gate+V(3.4,.2),Yard)).Seek({{Dining,L"ig_clue_hair",L"Look at the floor by the table"},{Bunk,L"ig_clue_sandals",L"Look under the bed"},{Cook+V(-1.4,.8),L"ig_cook",L"Ask the cook about the feast"},{Stable+V(1.2,.6),L"ig_stable_boy",L"Talk to the stable boy"},{Yard+V(1.6,.2),L"",L"Tell the steward what you think"}},L"Look again. When you are sure, go to the steward in the yard").To(L"reveal");
    E.Part(L"lesson",16.4f,L"Theodotos's room",Room+V(-1.2,-1.6),Room).Cast({{L"theodotos",L"Clerk",L"Elder",Room,Room+V(-1.2,-1.6)}}).Has({{L"BasketScrolls",Room+V(.9,.2)}}).Say(L"ig_lessons",L"theodotos").End(18,L"Alpha. Beta. Gamma");
    E.Part(L"later",10.4f,L"",Out+V(-2,1),Gate).Do([Q]{Q->Refuses(L"Nobody can");});
}

// ---- the birth on the far farmstead ----
void LaborOfLove(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.InHand(L"Lamp",FTransform(FRotator(0,20,0),FVector(48,22,-26)));
    const V Edge(-96.6,52.6),Door(-9.6,40.6),DoorBy(-11.8,39.6),East=M(292,677.5),West=M(266,674),Bed=M(211.8,603.6),BedBy=M(210.4,603.1),Yard=M(212.6,598.6),Rock=M(217.4,611.8);
    const auto Farm=[=](FLakePart& P)->FLakePart&{return P.In({195,580},{235,625});};
    const auto Birth=[=](FLakePart& P)->FLakePart&{return Farm(P).Storm().Cast({{L"huldah",L"Miriam",L"Neighbor",Bed,Bed+V(-1,-.2),L"Lie"},{L"yohana",L"Widow",L"Elder",Bed+V(.6,.9),Bed,L"Kneel"},{L"elkanah",L"Salter",L"Villager",Yard+V(-1.4,.4),Bed}}).Has({{L"MatBlue",Bed},{L"Lamp",Bed+V(-.4,1.4),Bed,30}}).Fire(Bed+V(-.4,1.4),52,7,9);};

    E.Part(L"call",22,L"Rain, and somebody pounding on doors",Edge+V(5,-1.6),Edge).Storm().Alone().Cast({{L"elkanah",L"Salter",L"Villager",Edge,Edge+V(5,-1.6)}}).Say(L"lb_call",L"elkanah").Do([Q]{Q->Follow(L"elkanah");}).Go(DoorBy,L"Take him to Old Yohana, by the well");
    E.Part(L"door",22.2f,L"",DoorBy,Door).Storm().Alone().Cast({{L"yohana",L"Widow",L"Elder",Door,DoorBy},{L"elkanah",L"Salter",L"Villager",DoorBy+V(-1.6,-1),Door}}).Say(L"lb_yohana",L"yohana");
    E.Part(L"wadi",23.6f,L"The wadi below the farmsteads",M(303,679),East).In({250,655},{315,700}).Storm().Cast({{L"yohana",L"Widow",L"Elder",M(302,680),East},{L"elkanah",L"Salter",L"Villager",M(262,674.5),East}}).Has({{L"Brook",M(281.6,667),M(290,667),60,3.4f},{L"Brook",M(280.4,676.5),M(290,676.5),34,3.4f},{L"Brook",M(280.6,686),M(290,686),60,3.4f},{L"Lamp",M(262.6,675.5),East,90}}).Fire(M(262.6,675.5),120,16,12)
        .Set([Q]{Q->Cradle(L"yohana");}).Go(M(286,677),L"Carry Yohana down to the water",2).Say(L"lb_wadi",L"").Wade(M(273.4,675.4),L"Feel with your feet before you lean on them").Do([Q]{Q->Tell1(L"The far bank");}).Go(West,L"Up the bank, to Elkanah's light",2.6f);
    Birth(E.Part(L"birth",24,L"Elkanah's house",BedBy,Bed)).Set([Q]{Q->Take(L"Lamp",true);}).Say(L"lb_birth",L"").Hold(BedBy,L"Hold E   Hold the lamp steady",4,L"Hold the lamp, and don't let it shake").Say(L"lb_birth",L"").Hold(BedBy,L"Hold E   Hold her shoulders",3.4f,L"Gently");
    Birth(E.Part(L"worst",2.6f,L"Deep in the night",BedBy,Bed)).Say(L"lb_worst",L"").Hold(BedBy,L"Hold E   Hold on",4.5f,L"Don't let go of her hand");
    Farm(E.Part(L"dawn",6,L"Dawn. The storm is over",Yard,Bed)).Cast({{L"elkanah",L"Salter",L"Villager",Yard+V(-1.6,.6),Yard},{L"yohana",L"Widow",L"Elder",Yard+V(.4,1.8),Yard}}).Say(L"lb_dawn",L"").Do([Q]{Q->GoodName(1);});
    Farm(E.Part(L"stone",6.4f,L"",Rock+V(-1.8,.6),Rock)).Cast({{L"yohana",L"Widow",L"Elder",Rock,Rock+V(-1.8,.6),L"Sit"}}).Has({{L"Boulder1",Rock}}).Say(L"lb_teach",L"yohana");
    E.Part(L"lesson",9,L"Yohana's house, the next day",DoorBy,Door).Cast({{L"yohana",L"Widow",L"Elder",Door,DoorBy}}).Say(L"lb_lessons",L"yohana").Knack(DoorBy,L"E   Wind the cloth",4,L"Bind it, and not so tight",.55f,.2f,5).Say(L"lb_lessons",L"").End(11,L"Wash it first");
}

// ---- Amram, up in the hills ----
void SetInStone(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("ss_way")};
    const V Yard=M(1002.4,193.6),By=M(1000.4,191.6),Track=M(957,89),Smoke=M(927,69),Camp=M(914.6,54.4),CampBy=M(918,58.4),Stone=M(922.6,56.4);
    const auto Up=[=](FLakePart& P)->FLakePart&{return P.In({890,25},{975,105});};
    const auto Men=[=](FLakePart& P,bool bNight)->FLakePart&{return Up(P).Cast({{L"hezron",L"Cook",L"Rebel",bNight?M(912.4,48.6):Camp,CampBy,bNight?L"Lie":L""},{L"bandit",L"Salter",L"Igal",M(922.6,51.6),M(918,56),L"Fights"},{L"other",L"Clerk",L"Rags",M(912.4,57),CampBy,L"Fights"},{L"amram",L"Salter",L"Villager",Stone,Stone+V(.8,.6),L"Fights",1.12f}}).Has({{L"Campfire",M(915.4,51.4)}}).Fire(M(915.4,51.4),40,bNight?9:4,18).Set([Q]{Q->Wears(L"amram",L"Club",L"hand_r",{0,8,-6});});};

    E.Part(L"yard",9,L"The stonecutter's yard, Chorazin",By,Yard).In({985,180},{1020,210}).Cast({{L"bezalel",L"Salter",L"Elder",Yard,By,L"Sit"}}).Has({{L"Stool",Yard}}).Say(L"ss_start",L"bezalel").If([Q]{return Q->Chose(L"I'm sorry");},L"later");
    Up(E.Part(L"track",12,L"The hills above Chorazin",Track,Smoke)).Go(M(934,74),L"Follow the goat track up past the ridge",3).Say(L"ss_track",L"");
    Men(E.Part(L"camp",12.6f,L"",M(925,64),Camp),false).Say(L"ss_camp",L"hezron").If([Q]{return Q->Is(L"ss_way",L"trick");},L"night").If([Q]{return Q->Is(L"ss_way",L"bargain");},L"paid").Rout({L"other,3",L"bandit,4"},L"Take him home by force",{L"amram"}).Do([Q]{Q->Tell1(L"Hezron spits, and lets you go");}).Wait(1.4f).To(L"down");
    Men(E.Part(L"paid",13,L"",CampBy,Camp),false).Do([Q]{Q->Earns(-120);Q->Tell1(L"Seven and a half denarii, and the rest by the new moon");Q->Send0(L"amram",L"hezron");}).Wait(2.6f).To(L"down");
    Men(E.Part(L"night",1.4f,L"They sleep. One of them does not",M(927,68),Camp),true).Night().Set([=]{Q->Rounds(L"other",{M(912.4,57),M(918.6,58.6),M(913,52.4)},80);Q->Rounds(L"bandit",{M(922.6,51.6),M(923,47),M(917.6,46.6)},75);Q->Wears(L"amram",L"Club",L"hand_r",{0,8,-6});})
        .Hide(Stone+V(1.2,.7),{L"other",L"bandit"},L"Amram sleeps by the stones. Get to him",9).Hold(Stone,L"Hold E   Wake him, with a hand on his mouth",1.6f,L"Quietly").Do([Q]{Q->Follow(L"amram");}).Hide(M(935,75),{L"other",L"bandit"},L"Down to the track, the two of you",9);
    Up(E.Part(L"down",15,L"The track down",M(934,74),Track)).Cast({{L"amram",L"Salter",L"Villager",M(936,75.4),Track,L"",1.12f}}).Set([Q]{Q->Wears(L"amram",L"Club",L"hand_r",{0,8,-6});}).Beside(L"amram",Track,L"Walk him home",140,L"ss_escape");
    E.Part(L"home",17,L"The stonecutter's yard",By+V(-3,1.4),Yard).In({985,180},{1020,210}).Cast({{L"bezalel",L"Salter",L"Elder",Yard,By},{L"amram",L"Salter",L"Villager",By+V(-1.4,-.6),Yard,L"",1.12f}}).Send(L"amram",Yard+V(-1.1,-.5)).Send(L"bezalel",Yard+V(-.3,-.1)).Say(L"ss_home",L"").Do([Q]{Q->GoodName(1);}).Wait(1.2f);
    E.Part(L"joins",9,L"Capernaum, some days later",Home+V(0,-1.4),Home+V(.8,1.4)).Cast({{L"amram",L"Salter",L"Villager",Home+V(.8,1.4),Home+V(0,-1.4),L"",1.12f}}).Say(L"ss_joins",L"amram").End(9.6f,L"Amram goes where you go");
    E.Part(L"later",9.4f,L"",By+V(-4,1),Yard).In({985,180},{1020,210}).Do([Q]{Q->Refuses(L"He doesn't look up from his hands");});
}

// ---- the ledge on Arbel ----
void BetweenARock(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.InHand(L"Sword",FTransform(FRotator(58,-14,0),FVector(50,24,-36)));
    const V Brow=M(202.5,1414.6),Baruch=M(201.1,1416.2),Back=M(204.5,1418),Ledge=M(199.5,1409.7),Boy=M(201.3,1408.8),Cave=M(198.1,1413.3),Deep=M(198.9,1414.4);
    const auto Top=[=](FLakePart& P)->FLakePart&{return P.In({194,1408},{218,1430}).Ledge(58).Cast({{L"baruch",L"Cook",L"Villager",Baruch,Brow}}).Has({{L"Boulder0",Back+V(2.4,0),Brow,-10,.6f}});};

    Top(E.Part(L"brow",11,L"The top of the Arbel cliffs",Back,Baruch)).Say(L"br_start",L"baruch").Climb(Brow,Ledge,50.7f,L"Go over the edge, down to the boy",L"br_climb");
    E.Part(L"ledge",11.4f,L"",Ledge,Boy).In({190,1402},{210,1422}).Ledge(50.6f).Cast({{L"eli",L"Clerk",L"Rags",Boy,Ledge,L"Sit",.62f}}).Say(L"br_ledge",L"").Has({{L"Knife",Deep,Cave,8,1.6f}}).Fire(Cave+V(.3,.4),130,2.5f,1).Go(Cave,L"Look into the cave behind him",1.6f).Say(L"br_cave",L"").Hold(Deep,L"Hold E   Wipe the soot off the blade",2,L"One of them still shines").Do([Q]{Q->Tell1(L"Good iron, and older than you are");})
        .Go(Ledge,L"Back to the boy",1.6f).Hold(Boy,L"Hold E   Take him on your back, goat and all",1.8f,L"Get him onto your back").Do([Q]{Q->Vanish(L"eli");}).Climb(Ledge,Brow,58,L"Up again, with Eli on your back");
    Top(E.Part(L"up",12,L"",Brow+V(.4,1.2),Baruch)).Cast({{L"eli",L"Clerk",L"Rags",Baruch+V(.9,.6),Baruch,L"",.62f}}).Say(L"br_up",L"").Do([Q]{Q->GoodName(1);}).End(13,L"One blade, still bright under the soot");
}

// ---- Hyrcanus and the newcomer ----
void APinchOfSalt(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("ps_way")};
    const V Stall=M(500.4,1259.2),By=M(502.6,1257.6),Far=M(505.4,1246.8),FarBy=M(507.2,1248.2),Boat=M(508.6,1250.6);
    const auto Quay=[=](FLakePart& P)->FLakePart&{return P.In({480,1225},{522,1285}).Cast({{L"hyrcanus",L"Cook",L"Zimri",Stall,By}});};
    const auto Down=[=](FLakePart& P)->FLakePart&{return Quay(P).Cast({{L"dan",L"Salter",L"Villager",Far,FarBy},{L"fisher",L"Clerk",L"Pallu",FarBy+V(1.6,1.2),Far}}).Has({{L"BasketFish",Far+V(1,.2)},{L"BasketFish",Far+V(1.4,-.5)},{L"BasketEmpty",Far+V(-.9,.6)}});};

    Quay(E.Part(L"stall",8,L"The waterfront at Magdala",By,Stall)).Say(L"ps_start",L"hyrcanus").If([Q]{return Q->Chose(L"Not my fight");},L"later");
    Down(E.Part(L"rival",8.6f,L"",M(503.4,1253.4),Far)).Say(L"ps_rival",L"dan",{},L"There is a young man buying, down the quay").If([Q]{return Q->Is(L"ps_way",L"partner");},L"partner").If([Q]{return Q->Is(L"ps_way",L"run_off");},L"gone")
        .Knack(FarBy,L"E   A quadrans less",5,L"Beat him down, basket by basket",.85f,.15f,4).To(L"gone");
    Quay(E.Part(L"partner",9.4f,L"",By,Stall)).Cast({{L"dan",L"Salter",L"Villager",By+V(1.5,.9),Stall}}).Say(L"ps_partner",L"hyrcanus").Do([Q]{Q->GoodName(1);}).To(L"end");
    Quay(E.Part(L"gone",10,L"",FarBy,Far)).Cast({{L"dan",L"Salter",L"Villager",Far,M(500,1236)}}).Send(L"dan",M(498,1236),130).Wait(4);
    Quay(E.Part(L"end",16,L"Some days later",By,Stall)).Has({{L"BasketFish",Stall+V(1.4,-.9)},{L"BasketFish",Stall+V(1.9,-.3)},{L"BasketFish",Stall+V(-1.5,-.7)},{L"BasketFish",Stall+V(-1.2,-1.3)}}).Say(L"ps_end",L"hyrcanus").End(16.6f,L"The best price on the waterfront");
    E.Part(L"later",8.4f,L"",By+V(4,3),Stall).In({480,1225},{522,1285}).Do([Q]{Q->Refuses();});
}

// ---- the races ----
void NeckAndNeck(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("ns_threw_race?"),TEXT("ns_shared_springs?")};
    const V Beach(8,-17),By(6.4,-14.2),Start(1064,640),Springs(842,768),Nets(-14,-6.4),NetsBy(-19,-9),Hull(-3,-17),HullBy(-4.6,-14.2),Elders(-46,34),Shore2(-13,-11);
    const auto Sand=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"gaddi",L"Salter",L"Gidon",Beach,By},{L"natan",L"Salter",L"Villager",By+V(-2,.4),Beach},{L"rower",L"Clerk",L"Pallu",Beach+V(1.7,-.5),By},{L"rower2",L"Cook",L"Villager",Beach+V(-1.6,-.7),By}}).Has({{L"BoatMoored",Beach+V(2,-6),Beach+V(2,0),4}});};
    const auto Two=[=](FLakePart& P)->FLakePart&{return P.Alone().Cast({{L"natan",L"Salter",L"Villager",Beach,By},{L"gaddi",L"Salter",L"Gidon",Beach,By,L"Theirs"},{L"rower",L"Clerk",L"Pallu",Beach,By,L"Theirs"},{L"rower2",L"Cook",L"Villager",Beach,By,L"Theirs"}});};

    Sand(E.Part(L"challenge",8,L"The harbor",By,Beach)).Say(L"ns_challenge",L"gaddi").If([Q]{return Q->Chose(L"Not today");},L"later");
    Two(E.Part(L"race1",9,L"To the warm springs and back",V(-66,0),V(-66,-20))).Race(Start,Springs,L"To the springs",300).Race(Springs,Start,L"Home",290,130).Say(L"ns_race1_break",L"").Do([Q]{Q->Tell1(L"One oar, and a race is over");}).Wait(1.4f);
    Sand(E.Part(L"after",10,L"Back on the shore",By,Beach)).Say(L"ns_race1_after",L"gaddi");
    E.Part(L"crew",9,L"The next day",HullBy,Hull).Cast({{L"natan",L"Salter",L"Villager",Hull+V(-.6,1.6),HullBy}}).Has({{L"BoatOld",Hull+V(0,-1.6),Hull+V(4,-1.6),8,.86f}}).Say(L"ns_crew",L"natan");
    E.Part(L"ask",10,L"By the drying nets",NetsBy+V(2,1.4),Nets).Cast({{L"ezer",L"Clerk",L"Villager",Nets,NetsBy},{L"other",L"Salter",L"Pallu",Nets+V(-1.6,.8),Nets}}).Has({{L"NetHeap",Nets+V(.6,-1)}}).Say(L"ns_crew_ask",L"ezer").Wait(.8f);
    E.Part(L"stakes",18,L"The night before the race",Elders+V(2,-2),Elders).Cast({{L"elder",L"Cook",L"Elder",Elders,Elders+V(2,-2)},{L"elder2",L"Salter",L"Elder",Elders+V(-1.2,-.8),Elders+V(2,-2)},{L"natan",L"Salter",L"Villager",Elders+V(3.4,-1.2),Elders}}).Folk(Elders+V(1,-1),8,3.8f,9).Say(L"ns_stakes",L"elder");
    E.Part(L"brother",22,L"Later that night",HullBy,Hull).Night().Alone().Cast({{L"pinhas",L"Clerk",L"Rags",HullBy+V(-3.6,2.6),HullBy,L"",.68f}}).Has({{L"BoatOld",Hull+V(0,-1.6),Hull+V(4,-1.6),8,.86f},{L"Lamp",Hull+V(-1.4,-.2),HullBy,4}}).Fire(Hull+V(-1.4,-.2),24,6,9).Hold(Hull,L"Hold E   Drive the new pin home",2.4f,L"Mend the boat").Send(L"pinhas",HullBy+V(-1.4,.9)).Say(L"ns_brother",L"pinhas").Do([Q]{Q->Send0(L"pinhas",L"");}).Wait(2);
    Two(E.Part(L"final",9,L"The race",V(-66,0),V(-66,-20))).Cast({{L"ezer",L"Clerk",L"Villager",Beach,By},{L"other",L"Salter",L"Pallu",Beach,By}}).Set([Q]{Q->Tell1(L"Four years, or five. Not this one");}).Race(Start,Springs,L"To the springs",335).Do([Q]{Q->Gale();}).Race(Springs,Start,L"Home, into the wind",325,70,L"ns_final",{L"We've got them",L"Capernaum! Capernaum!",L"We had them! We had",L"Come to gloat"}).If([Q]{return !Q->bAhead;},L"lost").On().If([Q]{return Q->Chose(L"Ease off");},L"thrown").To(L"won");
    Sand(E.Part(L"won",11,L"The harbor",By,Beach)).Cast({{L"ezer",L"Clerk",L"Villager",By+V(1.6,.8),Beach},{L"pinhas",L"Clerk",L"Rags",Beach+V(3,1.4),Beach,L"",.68f},{L"townsfolk",L"Salter",L"Neighbor",By+V(-4,1.6),Beach}}).Folk(By+V(0,4),12,4.6f,3).On().Do([Q]{Q->GoodName(1);}).If([Q]{return Q->Chose(L"Go after Gaddi");},L"share").End(13,L"The springs are yours till the rains");
    E.Part(L"share",13,L"",Shore2+V(-2,2),Shore2).Cast({{L"gaddi",L"Salter",L"Gidon",Shore2,Shore2+V(-2,2),L"Sit"},{L"pinhas",L"Clerk",L"Rags",Shore2+V(1,.3),Shore2+V(-2,2),L"",.68f}}).Has({{L"Boulder1",Shore2}}).On().End(14,L"The elders don't row");
    Sand(E.Part(L"thrown",11,L"The harbor",By,Beach)).Cast({{L"ezer",L"Clerk",L"Villager",By+V(1.6,.8),Beach}}).On().End(13,L"You had them, and you stopped");
    Sand(E.Part(L"lost",11,L"The harbor",By,Beach)).Cast({{L"townsfolk",L"Salter",L"Neighbor",By+V(-4,1.6),Beach}}).Folk(By+V(0,4),12,4.6f,3).Say(L"ns_end_lost",L"").End(13,L"They were just better today");
    E.Part(L"later",8.4f,L"",By+V(3,5),Beach).Do([Q]{Q->Refuses(L"All Bethsaida will hear of it");});
}
