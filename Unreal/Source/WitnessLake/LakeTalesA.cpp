#include "LakeErrand.h"
#include "LakeStory.h"
#include "BetweenTheLines.h"
#include "DeathAndTaxes.h"
#include "Townsfolk.h"

// The first six side quests. Places are in town metres, and M() takes them from the lake map.
namespace
{
    using V=FVector2D;
    V M(double X,double Y){return ALakeErrand::M(X,Y);}
    const V Home(-21.4,18.6);
    const FVector Belt(-15,9,6);
}

// ---- Judah's night runs ----
void StrictlyBusiness(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("sb_choice")};
    const V Yard(180.4,58.2),By(177.6,56.4),Mine=M(1912.4,2076.6),Buyer=M(1916.3,2076.9),Boat=M(1904.6,2077.6),Path=M(1926,2070);const V Shore=ADeathAndTaxes::Shore();
    const auto Tannery=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"judah",L"Salter",L"Pallu",Yard,By,L"Kneel"}}).Has({{L"DyedCloth",Yard+V(-2.5,5.2),Yard},{L"DyedCloth",Yard+V(3.8,-3.2),Yard},{L"Vat0",Yard+V(3.4,3),Yard,0,1,true},{L"Vat1",Yard+V(4.6,1.2),Yard,0,1,true},{L"Sacks",Yard+V(.9,-.6),Yard}});};
    const auto Cove=[=](FLakePart& P)->FLakePart&{return P.In({1896,2060},{1932,2094}).Night().Has({{L"Skiff",M(1902.4,2078),M(1890,2078),12}});};

    Tannery(E.Part(L"offer",9,L"The tanner's yard, past the east edge of town",By,Yard)).Say(L"sb_offer",L"judah");
    E.Part(L"run1",24,L"After moonset",By,Yard).Night().Alone().Row({M(1760,1960)},M(1892,2071),L"Row the hides to the lamp under the cliffs");
    Cove(E.Part(L"cove1",24.6f,L"A cove under Hippos",Mine,Buyer)).Cast({{L"lemuel",L"Cook",L"Villager",Buyer,Mine}}).Fire(Buyer+V(1,.4),20,4,10)
        .Carry(L"Bundle",Boat+V(1.6,0),Buyer+V(-1.4,.9),3,L"Bring the hides up to the lamp").Say(L"sb_run1",L"lemuel",{L"No trouble? Good"});
    Tannery(E.Part(L"dawn1",6,L"The tannery, at dawn",By,Yard)).On().Do([Q]{Q->Earns(16);}).Wait(1.6f);
    E.Part(L"run2",24,L"The same night, the next week",By,Yard).Night().Alone().Row(M(1740,1930),M(1892,2071),L"Row for the cove, and keep out of the lamp",true,L"sb_run2",{L"Too close"}).On();
    Tannery(E.Part(L"dawn2",6,L"The tannery, at dawn",By,Yard)).Say(L"sb_run2_after",L"judah").Do([Q]{Q->Earns(16);}).Wait(1.6f);
    Cove(E.Part(L"cove3",24.6f,L"The third run. No lamp is waiting",Mine,Buyer)).Cast({{L"lemuel",L"Cook",L"Villager",M(1913.4,2081.4),M(1914.6,2081),L"Lie"},{L"kallias",L"Clerk",L"Phoebus",Path,Mine,L"Hidden",1,true},{L"soldier",L"Salter",L"Soldier",Path+V(1.4,.8),Mine,L"Hidden",1,true},{L"other",L"Clerk",L"Soldier",Path+V(-1.2,1.4),Mine,L"Hidden",1,true}})
        .Go(M(1913.4,2080),L"Somebody is lying at the edge of the water",3).Say(L"sb_run3",L"",{L"Right where we were told"})
        .Do([=]{for(const TCHAR* N:{L"kallias",L"soldier",L"other"})Q->Man(N)->Hide(false);Q->Wears(L"kallias",L"Torch",L"hand_r",{0,5,0});Q->Flame(L"kallias");Q->Face(L"kallias",Mine);})
        .On().Flee({L"soldier",L"other",L"kallias"},Boat+V(1.2,0),L"Get back to the skiff").Do([Q]{Q->Tell1(L"You row until your hands bleed");}).Wait(1);
    Tannery(E.Part(L"after",6.2f,L"The tannery, at dawn",By,Yard)).Cast({{L"eleazar",L"Clerk",nullptr,Shore,Shore+V(2,-9),L"Sit"}}).Has({{L"Boulder1",Shore}}).Say(L"sb_aftermath",L"judah")
        .Which({{By,L"confront",L"Have it out with Judah"},{Shore+V(1.4,1.8),L"tell",L"Tell your brother"},{Home,L"quiet",L"Go in, and say nothing to anyone"}},L"Have it out with Judah, find Eleazar at the old mooring, or go home and say nothing");
    Tannery(E.Part(L"confront",6.6f,L"",By,Yard)).Say(L"sb_confront_judah",L"judah").End(7,L"Every brother has a knife");
    E.Part(L"tell",7,L"",Shore+V(2.2,2.6),Shore).Cast({{L"eleazar",L"Clerk",nullptr,Shore,Shore+V(2,-9),L"Sit"}}).Has({{L"Boulder1",Shore}}).Say(L"sb_tell_eleazar",L"eleazar").End(7.6f,L"Somebody talks");
    E.Part(L"quiet",7,L"",Home,Home+V(0,-6)).Say(L"sb_keep_quiet").End(7.4f,L"You say nothing to anyone");
}

// ---- six nets ----
void FindersKeepers(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("fk_ending"),TEXT("fk_knew_mother?")};E.InHand(L"NetArmful",FTransform(FRotator(0,20,8),FVector(50,8,-34),FVector(.8f)));
    const V Yard(-18,84),By(-18.4,81.6),Rack=M(1757,586),Store=M(1738,594.6),Front=M(1739.4,597.4),Flock=M(1777,331),Road=M(1772,322);
    const auto Yards=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"shallum",L"Salter",L"Elder",Yard,By}}).Has({{L"NetRack",Yard+V(3.2,.6),Yard+V(3.2,-4)},{L"NetRack",Yard+V(-3.4,.8),Yard+V(-3.4,-4)}});};
    const auto Shop=[=](FLakePart& P)->FLakePart&{return P.In({1715,570},{1790,625}).Cast({{L"shimshai",L"Cook",L"Zimri",Store,Front},{L"nahor",L"Salter",L"Villager",Front+V(6,2),Store},{L"fisher",L"Clerk",L"Pallu",Front+V(7,-1.4),Store}}).Has({{L"NetHeap",Store+V(1.8,.4),Front},{L"NetHeap",Store+V(-1.8,.2),Front},{L"Sacks",Store+V(-2.9,.6),Front},{L"NetArmful",Store+V(1.4,1.5),Front}});};

    Yards(E.Part(L"yard",8,L"The net-maker's yard",By,Yard)).Say(L"fk_start",L"shallum").If([Q]{return Q->Chose(L"I can't right now");},L"later");
    E.Part(L"road",10.5f,L"The Bethsaida road",Road,Flock).In({1740,295},{1805,365}).Cast({{L"ahiah",L"Clerk",L"Villager",Flock,Road}}).Has({{L"Tent",Flock+V(4,1.6),Flock},{L"Campfire",Flock+V(1.6,1.8),Flock},{L"Waterskin",Flock+V(-1,.8),Flock}}).Set([Q]{Q->Wears(L"ahiah",L"Staff",L"hand_r",{0,6,-62});})
        .Say(L"fk_trail",L"ahiah",{},L"Ask on the road. There is a shepherd by it");
    E.Part(L"boys",14,L"Bethsaida, behind the drying racks",M(1748,601),Rack).In({1715,570},{1790,625}).Cast({{L"hanina",L"Clerk",L"Rags",Rack+V(1.2,1.2),Rack,L"Kneel",.82f},{L"shem",L"Clerk",L"Villager",Rack+V(-.9,1.6),Rack,L"Kneel",.68f}}).Has({{L"NetHeap",Rack+V(.2,.4),Rack+V(1,1)}})
        .Say(L"fk_boys",L"hanina",{L"Let go!",L"Leave him alone"},L"There are two boys at a net, by the racks").Send(L"hanina",M(1781,603),430,true).Chase(L"shem",{M(1766,600),M(1772,610),M(1760,606),M(1770,598),M(1756,602)},L"After them. The little one is slower",345).On().Send(L"hanina",M(1768,604),300,true).Do([Q]{Q->Follow(L"hanina");}).On().Do([Q]{Q->Send0(L"shem",L"hanina");}).Wait(2);
    Shop(E.Part(L"store",15,L"The store by the jetty",Front,Store)).Say(L"fk_fence",L"shimshai",{L"All six! You found",L"All six! Look at",L"Six of these are",L"These are your thieves"})
        .Do([Q]{if(Q->Is(L"fk_ending",L"bought"))Q->Earns(Q->Chose(L"give you an issar")?-12:-96);})
        .If([Q]{return Q->Is(L"fk_ending",L"work");},L"work").If([Q]{return !Q->Is(L"fk_ending",L"exposed");},L"home")
        .Send(L"nahor",Store+V(2.4,1.8)).Send(L"fisher",Store+V(.6,2.6)).Come(L"nahor").On();
    Yards(E.Part(L"home",18,L"Capernaum, before dark",By+V(-2,8.4),Yard+V(-2.4,0))).Set([Q]{Q->Take(L"NetArmful",true,.7f);}).Go(By,L"Take the nets to Shallum",2.8f).Do([Q]{Q->Take(L"NetArmful",false);}).Has({}).If([Q]{return Q->Is(L"fk_ending",L"exposed");},L"thanks").On()
        .Do([Q]{Q->Earns(Q->Is(L"fk_ending",L"bought")?(Q->Chose(L"give you an issar")?44:112):32);Q->GoodName(1);}).Wait(1.5f).End(18.4f,L"Six nets, and a little fish on every float");
    Yards(E.Part(L"thanks",18,L"",By,Yard)).Do([Q]{Q->Earns(32);Q->GoodName(1);}).Wait(2).End(18.4f,L"Six nets, and a little fish on every float");
    Yards(E.Part(L"work",18,L"The net-maker's yard",By,Yard)).Cast({{L"hanina",L"Clerk",L"Rags",By+V(1.5,.2),Yard,L"",.82f},{L"shem",L"Clerk",L"Villager",By+V(2.4,-.4),Yard,L"",.68f}}).On().Do([Q]{Q->GoodName(1);}).End(18.4f,L"Two issar a net");
    E.Part(L"later",8,L"",By,Yard).Do([Q]{Q->Refuses();});
}

// ---- Elisheba's walk ----
void TheLongWayRound(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("lw_checkpoint"),TEXT("lw_asa_freed?")};E.InHand(L"Bundle",FTransform(FRotator(0,20,8),FVector(50,8,-32),FVector(.62f)));
    const V Door(82,107),By(79.6,106.2),Stone=M(611,900),Bar=M(545,1060),Vats=M(490.5,1322),Boss=M(488.6,1317);
    const auto Her=[=](FLakePart& P,V At,V Faces)->FLakePart&{return P.Cast({{L"elisheba",L"Widow",L"Neighbor",At,Faces}}).Set([Q]{Q->Wears(L"elisheba",L"Staff",L"hand_r",{0,6,-62});});};
    const auto Works=[=](FLakePart& P)->FLakePart&{return P.In({462,1290},{516,1350}).Cast({{L"zabud",L"Salter",L"Igal",Boss,Vats},{L"asa",L"Clerk",L"Villager",Vats+V(1.6,.4),Vats+V(3,3),L"",.86f},{L"boy",L"Clerk",L"Rags",Vats+V(5,1.2),Vats+V(7,1.4),L"",.8f},{L"boy2",L"Clerk",L"Yair",Vats+V(-4.4,1.6),Vats+V(-7,2),L"",.78f}});};

    Her(E.Part(L"door",7.5f,L"Elisheba's door",By,Door),Door,By).Say(L"lw_start",L"elisheba").If([Q]{return Q->Chose(L"Not today");},L"later");
    Her(E.Part(L"road",9.5f,L"The shore road, past the warm springs",M(752,703),M(740,715)),M(750,705),M(730,730)).In({655,690},{765,860}).Set([Q]{Q->Wears(L"elisheba",L"Staff",L"hand_r",{0,6,-62});Q->Take(L"Bundle",true,.9f);}).Beside(L"elisheba",M(703,768),L"Walk with Elisheba",125,L"lw_road");
    Her(E.Part(L"stone",11,L"Halfway",Stone+V(2.4,1.8),Stone),Stone,Stone+V(4,2)).In({580,870},{640,930}).Cast({{L"elisheba",L"Widow",L"Neighbor",Stone,Stone+V(4,2),L"Sit"}}).Has({{L"Boulder1",Stone}}).Say(L"lw_truth",L"elisheba");
    Her(E.Part(L"toll",12.5f,L"The road to Magdala",M(561,1018),Bar),M(559.5,1020),Bar).In({500,1005},{590,1095}).Cast({{L"eshban",L"Cook",L"Zakkai",Bar,M(561,1018)},{L"soldier",L"Salter",L"Soldier",Bar+V(1.8,-.6),M(561,1018),L"",1,true},{L"other",L"Clerk",L"Soldier",Bar+V(-2,.4),M(561,1018),L"",1,true}}).Has({{L"Table",Bar+V(3,-1.6),Bar},{L"MoneyBox",Bar+V(3,-1.6),Bar,76}})
        .Do([Q]{Q->Follow(L"elisheba");}).Say(L"lw_checkpoint_scene",L"eshban",{},L"There is a toll on the road ahead").Do([Q]{if(Q->Is(L"lw_checkpoint",L"paid"))Q->Earns(-32);}).If([Q]{return !Q->Is(L"lw_checkpoint",L"around");},L"salt")
        .Do([Q]{Q->Leave(L"elisheba");}).Beside(L"elisheba",M(521,1040),L"Take her round through the barley, above the road",90).Beside(L"elisheba",M(516,1076),L"Go slow",90);
    Works(Her(E.Part(L"salt",15,L"The salt works at Magdala",M(482,1313),Vats),M(483,1314.4),Vats)).Do([Q]{Q->Follow(L"elisheba");}).Say(L"lw_salt_works",L"asa",{L"The new year. He'll be",L"Eight denarii. I'll pay"},L"The boys are at the vats").If([Q]{return Q->Is(L"lw_asa_freed");},L"freed").On().End(18,L"Till the new year");
    E.Part(L"freed",17,L"The shore road, going home",M(703,768),M(720,740)).In({655,690},{765,860}).Cast({{L"elisheba",L"Widow",L"Neighbor",M(705,766),M(730,730)},{L"asa",L"Clerk",L"Villager",M(703.6,764.6),M(730,730),L"",.86f}}).Do([Q]{Q->Earns(-128);Q->Follow(L"asa");Q->GoodName(1);}).Beside(L"elisheba",M(745,708),L"Walk them home",125,L"go").End(18.6f,L"Barley, with fennel seed");
    E.Part(L"later",7.5f,L"",By,Door).Do([Q]{Q->Refuses();});
}

// ---- the great beam ----
void ManyHands(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("mh_choice"),TEXT("natan_hurt?")};
    const V Press(-1.6,155.9),By(-4,152.2),Boss(-2.4,153.6),Mate(-5.2,153.8),Old(-9.4,151.2),Pile(-12,158.6),Door(62.8,112),Sun(60.4,111.4),HisGate(-6.4,149.4);
    const auto Yard=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"benjamin",L"Cook",L"Elder",Boss,By},{L"natan",L"Salter",L"Villager",Mate,By}});};

    Yard(E.Part(L"press",8,L"Benjamin's olive press",By,Boss)).Has({{L"FallenTree",Old,Old+V(1,3),0,.42f}}).Say(L"mh_start",L"benjamin").If([Q]{return Q->Chose(L"Not this week");},L"later");
    Yard(E.Part(L"work",14,L"The third day",By,Press)).Has({{L"CarryStone",Pile+V(1,1),By}}).Send(L"natan",Press+V(-2.6,-.6)).Carry(L"CarryStone",Pile,Press+V(-2.2,-2.6),4,L"Set the footing for the new beam",.55f).Hold(Press+V(-1.8,-1.4),L"Hold E   Haul on the rope",3,L"Haul the old beam clear")
        .Send(L"benjamin",Boss).Say(L"mh_crack",L"benjamin",{L"Lower! Lower!",L"She holds! Listen",L"The beam at Benjamin's",L"Natan! NATAN"}).If([Q]{return Q->Is(L"mh_choice",L"walked_off");},L"walked").If([Q]{return Q->Is(L"mh_choice",L"swapped");},L"night");
    Yard(E.Part(L"test",16,L"The test",By+V(-.6,.8),Press)).Cast({{L"natan",L"Salter",L"Villager",Press+V(-.9,-1.4),Press,L"Kneel"}}).Hold(Press+V(-2.6,-1.6),L"Hold E   Let the stones down",3.4f,L"Let the stones down onto the beam, slowly").On().If([Q]{return !Q->Is(L"mh_choice",L"cut_corners");},L"sound")
        .Do([=]{Q->Shade(.75f);Q->Lies(L"natan",Press+V(-1.6,-2),Press+V(-3.4,-3),6);Q->Thing(L"FallenTree",Press+V(-1.2,-1.2),Press+V(-3,2),26,.34f);}).On().Do([Q]{Q->Tell1(L"They get him out before dark");}).Wait(2.4f).To(L"mother");
    E.Part(L"night",23.4f,L"The press, in the night",V(-14,148.4),Press).Night().Cast({{L"benjamin",L"Cook",L"Elder",V(-1.4,149.4),V(4,149.4)}}).Fire(V(-1,148.8),30,5,11).Set([=]{Q->Rounds(L"benjamin",{V(-1.4,149),V(-8.4,149.2),V(-1.4,149),V(6,149)},85);})
        .Hide(Old+V(-.6,1.4),{L"benjamin"},L"The good timber is by the wall. Benjamin has not gone to bed",12).Hold(Old+V(-.6,1.4),L"Hold E   Get the new beam onto the rollers",3.2f,L"Take the new beam").Hide(Press+V(-2.4,-1.4),{L"benjamin"},L"Bring it to the press",12).Hold(Press+V(-2.4,-1.4),L"Hold E   Change them over",3.6f,L"Put it up in place of the old one").To(L"test");
    Yard(E.Part(L"sound",16.2f,L"",By,Press)).Do([Q]{Q->Earns(Q->Is(L"mh_choice",L"replaced")?16:48);Q->GoodName(1);}).Wait(1.8f).To(L"well");
    E.Part(L"walked",10,L"A week later",V(-20,60),V(-17.6,56)).Cast({{L"townsfolk",L"Salter",L"Neighbor",V(-17.4,56.6),V(-20,60)}}).Say(L"",L"townsfolk",{},L"Somebody is calling you").On().To(L"well");
    E.Part(L"mother",10,L"Natan's door, four days later",Door+V(-3.4,-2.4),Door).Cast({{L"shiphrah",L"Widow",L"Neighbor",Door,Door+V(-3,-2)}}).Do([Q]{Q->GoodName(-1);}).Say(L"mh_mother",L"shiphrah").Do([Q]{Q->Vanish(L"shiphrah");});
    E.Part(L"well",15,L"Natan's door",Sun+V(-2.2,-2.6),Sun).Cast({{L"natan",L"Salter",L"Villager",Sun,Sun+V(-2,-3),L"Sit"}}).Has({{L"Stool",Sun}}).Say(L"mh_natan_after",L"natan").End(16,L"Everything splits in the end");
    E.Part(L"later",8,L"",By,Boss).Do([Q]{Q->Refuses(L"The olives won't wait forever");});
}

// ---- Yose, by the road ----
void OldFriends(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("yose_trust#"),TEXT("yose_request"),TEXT("touched_yose?")};E.InHand(L"BasketBread",FTransform(FRotator(0,20,8),FVector(50,6,-34),FVector(.7f)));
    const V Rock(360.8,-26.3),Road(357.9,-20.6),Flat(356.4,-24.2),Edge(196,31),Door(38.8,33.2),Mat(35.4,37.4);
    const auto Rocks=[=](FLakePart& P)->FLakePart&{return P.In({1425,400},{1475,455}).Cast({{L"yose",L"Clerk",L"Yose",Rock,Road}}).Set([Q]{Q->Wears(L"yose",L"RagHood",L"head",{0,1.5,6.5});});};
    const auto Trust=[Q](int32 By){Q->S().Count(TEXT("yose_trust"),Q->S().Number(TEXT("yose_trust"))+By);};

    Rocks(E.Part(L"first",16,L"The Bethsaida road",Road,Rock)).Say(L"of_first",L"",{})
        // The refusal happens on this road. A separate "later" setup
        // placed him 30 m away on a different navigation chart.
        .Do([Q]{if(Q->Chose(L"Walk on"))Q->Refuses(L"He stops calling out");});
    Rocks(E.Part(L"visit",17,L"Three days later",Road+V(-3,3),Rock)).Carry(L"BasketBread",Road+V(-3.4,2.2),Flat,1,L"Leave the bread on the flat rock",.9f).Do([Trust]{Trust(1);}).Say(L"of_visit",L"yose",{},L"Sit with Yose a while");
    Rocks(E.Part(L"again",17.5f,L"The week after",Road+V(-3,3),Rock)).Carry(L"BasketBread",Road+V(-3.4,2.2),Flat,1,L"Leave the bread on the flat rock",.9f).Do([Trust]{Trust(1);}).Say(L"of_visit",L"yose",{},L"Sit with Yose a while");
    Rocks(E.Part(L"asks",18,L"Another evening",Road,Rock)).Do([Trust]{Trust(1);}).Say(L"of_request",L"yose").If([Q]{return !Q->Is(L"yose_request",L"");},L"ways");
    Rocks(E.Part(L"warns",12,L"Some days later",Road,Rock)).Say(L"of_warning",L"yose").Say(L"of_request.of_request_talk",L"yose").If([Q]{return Q->Is(L"yose_request",L"");},L"late");
    E.Part(L"ways",18.4f,L"",Road,Rock).In({1425,400},{1475,455}).If([Q]{return Q->Is(L"yose_request",L"sneak_in");},L"lanes").If([Q]{return Q->Is(L"yose_request",L"bring_out");},L"fetch").To(L"late");
    // By the shore into the town, past the watch at the harbor.
    E.Part(L"lanes",22.8f,L"The next night, after dark",V(95.4,-10.4),V(84,-11)).Night().Cast({{L"yose",L"Clerk",L"Yose",V(97,-11),V(84,-11)},{L"watch",L"Salter",L"Soldier",V(62,4),V(50,4),L"",1,true},{L"watch2",L"Clerk",L"Soldier",V(44,20),V(44,30),L"",1,true}}).Set([=]{Q->Wears(L"yose",L"RagHood",L"head",{0,1.5,6.5});Q->Follow(L"yose");Q->Rounds(L"watch",{V(62,4),V(50,2),V(76,2)},100);Q->Rounds(L"watch2",{V(50,20),V(50,33),V(48,14)},100);Q->Wears(L"watch",L"Torch",L"hand_r",{0,5,0});Q->Flame(L"watch");})
        .Hide(Door,{L"watch",L"watch2"},L"Bring him to his mother's door, by the shore, without being seen",12).To(L"mother");
    E.Part(L"mother",23.2f,L"Hannah's house",V(37.6,35.9),Mat).Night().Cast({{L"hannah",L"Widow",L"Elder",Mat,Mat+V(1.6,.4),L"Lie"},{L"yose",L"Clerk",L"Yose",Mat+V(.4,-1.3),Mat,L"Kneel"}}).Has({{L"MatRed",Mat,Mat+V(1,0)},{L"Lamp",Mat+V(-.9,-1.4),Mat,6}}).Fire(Mat+V(-.9,-1.4),12,4,9).Set([Q]{Q->Wears(L"yose",L"RagHood",L"head",{0,1.5,6.5});})
        .Say(L"of_sneak_in",L"").Do([Q]{Q->Tell1(L"You have him back among the rocks before the first light");}).Wait(1.6f).End(6,L"He saw her face");
    E.Part(L"fetch",22.8f,L"The next night, after dark",Door+V(2,-3.8),Door).Night().Cast({{L"hannah",L"Widow",L"Elder",Mat,Mat+V(1.6,.4),L"Lie"},{L"watch",L"Salter",L"Soldier",V(62,4),V(50,4),L"",1,true}}).Has({{L"MatRed",Mat,Mat+V(1,0)}}).Fire(Mat+V(-.9,-1.4),12,4,9).Set([=]{Q->Rounds(L"watch",{V(66,4),V(54,2),V(84,2)},100);Q->Wears(L"watch",L"Torch",L"hand_r",{0,5,0});Q->Flame(L"watch");})
        .Hold(Mat,L"Hold E   Wrap her in the blanket, and lift her",2.4f,L"Go in to Hannah").Do([Q]{Q->Cradle(L"hannah");}).Hide(V(95.4,-10.4),{L"watch"},L"Carry her out past the last houses, by the shore",12);
    E.Part(L"dawn",4.6f,L"The rocks by the road",Road,Rock).In({1425,400},{1475,455}).Night().Cast({{L"yose",L"Clerk",L"Yose",Rock,Flat,L"Kneel"},{L"hannah",L"Widow",L"Elder",Flat,Rock,L"Sit"}}).Has({{L"Boulder1",Flat}}).Set([Q]{Q->Wears(L"yose",L"RagHood",L"head",{0,1.5,6.5});}).Say(L"of_bring_out",L"").Do([Q]{Q->Tell1(L"They talk until the sky begins to lighten, and you carry her home");}).Wait(2).End(6,L"Before the town wakes");
    Rocks(E.Part(L"late",11,L"Before the month was out",Road,Rock)).Say(L"of_too_late",L"yose").End(18.6f,L"She asked about him, to the end");
}

// ---- the tax farmer's son ----
void TableForOne(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("yair_talks#"),TEXT("tf_choice")};
    const V Seat=ABetweenTheLines::Meeting(),By=Seat+V(-2.2,2),Market(-79,36),Crate(-76.6,37.4),Booth(-165.6,58),BoothBy(-163,56.4),Hall(-58,86.4),HallBy(-58.3,82.8);
    // The storehouse, as Between the Lines has it.
    const V Desk(-91.4,66.6),RoomBy(-93.4,66.2),Watch0(-96,60);
    const auto Shore=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"yair",L"Clerk",L"Yair",Seat,Seat+V(2,-9),L"Sit"}}).Has({{L"BasketEmpty",Seat,Seat+V(1,0),0,1.3f}});};
    const auto Room=[=](FLakePart& P)->FLakePart&{return P.Night().Cast({{L"yair",L"Clerk",L"Yair",Desk,RoomBy,L"Sit"},{L"guard",L"Salter",L"Gedaliah",Watch0,Watch0+V(3,0)}}).Has({{L"Stool",Desk},{L"BasketScrolls",Desk+V(-.2,1.2),Desk},{L"ScrollRack",V(-94.85,67.6),Desk,5},{L"ShutterLamp",Desk+V(.8,.6),Desk,30}}).Fire(Desk+V(.8,.6),36,4,9);};

    Shore(E.Part(L"first",18.6f,L"The beach west of the jetties",By,Seat)).Say(L"tf_first",L"yair").If([Q]{return Q->S().Number(TEXT("yair_talks"))==0;},L"later");
    Shore(E.Part(L"second",18.8f,L"Another evening",By,Seat)).Say(L"tf_talk",L"yair");
    Shore(E.Part(L"third",19,L"And another",By,Seat)).Say(L"tf_talk",L"yair");
    Shore(E.Part(L"slip",19.2f,L"The end of the month",By,Seat)).Say(L"tf_talk",L"yair",{L"Avtalion writes twenty",L"Twenty, not thirty",L"Footsteps. Lamp",L"Do you know, this"}).If([Q]{return Q->Is(L"tf_choice",L"expose");},L"market").If([Q]{return Q->Is(L"tf_choice",L"blackmail");},L"hall").If([Q]{return Q->Is(L"tf_choice",L"fix");},L"room").End(20,L"He looks back at his bread");
    E.Part(L"market",10,L"The market, the next day",Market,Crate).Cast({{L"yair",L"Clerk",L"Yair",Market+V(-4.6,-3),Market},{L"townsman",L"Salter",L"Villager",Market+V(1.4,-2.6),Market},{L"woman",L"Widow",L"Neighbor",Market+V(-1.6,-2.8),Market}}).Folk(Market,9,4.4f,11).Has({{L"Table",Crate,Market,0,1,true}})
        .Go(Crate+V(-1.2,-.6),L"Get up where they can all hear you").Do([Q]{Q->Lower(-46);}).On().Do([Q]{Q->Lower(0);if(Q->Chose(L"Go after"))Q->Send0(L"yair",L"");Q->GoodName(1);}).Wait(1.6f).End(12,L"The whole town has heard it");
    E.Part(L"hall",20,L"Avtalion's house",HallBy,Hall).Cast({{L"avtalion",L"Salter",L"Yair",Hall,HallBy}}).Say(L"tf_blackmail",L"avtalion",{L"You only ever sat"});
    E.Part(L"booth",10,L"The customs booth, some days later",BoothBy,Booth).Cast({{L"yair",L"Clerk",L"Yair",Booth,Booth+V(-3,2)}}).Go(BoothBy,L"").On()
        .Do([Q]{Q->S().Mark(TEXT("on_boat_taken"),true);}).End(11,L"The boat is at the shore again");
    Room(E.Part(L"room",22.6f,L"The records room, that night",RoomBy,Desk)).On().Hold(RoomBy+V(0,-.6),L"Hold E   Listen at the door",3,L"Keep watch at the door while he writes");
    Room(E.Part(L"room2",22.9f,L"The next night",RoomBy,Desk)).Say(L"tf_fix",L"").Set([=]{Q->Rounds(L"guard",{V(-96,60),V(-91.6,62.6),V(-88,59)},95);}).Hold(RoomBy+V(0,-.6),L"Hold E   Listen at the door",3,L"Keep watch at the door while he writes");
    Room(E.Part(L"room3",23,L"Three weeks later",RoomBy,Desk)).Say(L"tf_fix_done",L"yair").End(23.6f,L"The true numbers");
    E.Part(L"later",18.6f,L"",By+V(-6,4),By).Do([Q]{Q->Refuses(L"He eats alone");});
}
