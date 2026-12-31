#include "LakeErrand.h"
#include "LakeStory.h"
#include "Townsfolk.h"

// Seven side quests for any time, in and around Capernaum. Places are in town metres, and M() takes them from the lake map, as wilds() in capernaum_town.py has them.
namespace
{
    using V=FVector2D;
    V M(double X,double Y){return ALakeErrand::M(X,Y);}
    const V Ring(-47.2,-1);
    /** The ring scratched in the harbor sand, with whoever stands about it. */
    FLakePart& Sand(FLakePart& P,int32 Crowd0){return P.Cast({{L"nahum",L"Cook",L"Zimri",Ring+V(-2.7,1.5),Ring},{L"yoram",L"Salter",L"Gidon",Ring+V(2.3,2.2),Ring,L"",1.12f}}).Has({{L"SandRing",Ring,Ring+V(1,0),1},{L"Torch",Ring+V(-3.4,-.6),Ring,150},{L"Torch",Ring+V(3.4,-.4),Ring,150}}).Fire(Ring+V(-3.4,-.6),215,8,14).Fire(Ring+V(3.4,-.4),215,8,14).Folk(Ring,Crowd0,3.7f,21);}
}

// ---- Old Malluch and his brother ----
void TallTales(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("tt_told_malluch?"),TEXT("tt_gave_coin?")};
    const V Seat(35,-17.6),By(33.2,-15.8),Out=M(950,792),Wreck=M(790,845),Jar=M(790.8,843.6),Arms=M(788.4,846.2),Scrap=M(792.6,846.8);
    const auto Harbor=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"malluch",L"Cook",L"Elder",Seat,By,L"Sit",.94f}}).Has({{L"Stool",Seat},{L"NetHeap",Seat+V(.9,-.9)}});};

    Harbor(E.Part(L"first",14,L"The harbor",By,Seat)).Say(L"tt_story1",L"malluch");
    Harbor(E.Part(L"second",15,L"Another day",By,Seat)).Say(L"tt_story2",L"malluch");
    Harbor(E.Part(L"third",16.5f,L"And another",By,Seat)).Say(L"tt_story3",L"malluch");
    E.Part(L"lake",23,L"That night",V(-66,0),V(-66,-20)).Night().Alone().Has({{L"SealedJar",Jar,Arms,2},{L"OldArms",Arms,Jar,2},{L"LeatherScrap",Scrap,Jar,4,1.6f}}).Search(Out,Wreck,L"Find where Shimon's boat went down")
        .Dive({{Jar,L"!A sealed jar, full of old Herod's coins",L"Lift the jar out of the mud"},{Arms,L"!Swords, and spearheads, in bundles. All rust",L"Pull at the rotten planks"},{Scrap,L"!A name, burned into the leather: Judas son of Hezekiah",L"Pick up a scrap of leather"}},L"Look into the wreck").Say(L"tt_dive",L"").Wait(1.2f);
    Harbor(E.Part(L"back",9,L"The harbor, the next morning",By,Seat)).Set([Q]{Q->Take(L"Coins",true);}).Say(L"tt_return",L"malluch").Do([Q]{Q->Take(L"Coins",false);Q->Earns(Q->Is(L"tt_gave_coin")?60:64,L"What was in the jar buys bread for a month");}).End(10,L"The lake keeps what it wants");E.InHand(L"Coins",FTransform(FRotator(0,20,0),FVector(46,14,-24),FVector(1.2f)));
}

// ---- the wrestling ring ----
void HoldYourGround(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("hy_threw?"),TEXT("hy_walked?")};const V By=Ring+V(-1,3),Quiet(-14,-9.6);
    const auto Bout=[=,&E](const TCHAR* Name,const TCHAR* Lost,float Hour,const TCHAR* Card,const TCHAR* Man,const TCHAR* Dress,float Size,float Might,int32 Coins)
    {
        const bool bYoram=FString(Man)==TEXT("yoram");FLakePart& P=Sand(E.Part(Name,Hour,Card,By,Ring),9);if(!bYoram)P.Cast({{Man,L"Salter",Dress,Ring+V(.4,-2.3),Ring,L"",Size}});
        P.Wrestle(Man,Ring,3,L"Three throws win it.",Might,3,Lost).Say(L"hy_bout_win",L"").Do([=]{Q->Earns(Coins);});
    };
    const auto Loses=[=,&E](const TCHAR* Name,const TCHAR* Back,const TCHAR* Man,const TCHAR* Dress){Sand(E.Part(Name,20.4f,L"",By,Ring),9).Say(L"hy_bout_lose",L"").Do([Q]{Q->Tell1(L"The sand will be there tomorrow");}).Wait(1.4f).To(Back);};

    Sand(E.Part(L"start",18.6f,L"The harbor, toward evening",By,Ring),9).Cast({{L"other",L"Salter",L"Villager",Ring+V(-.55,0),Ring+V(1,0),L"Fights"},{L"third",L"Salter",L"Pallu",Ring+V(.55,0),Ring+V(-1,0),L"Fights"}}).Say(L"hy_start",L"nahum").If([Q]{return Q->Chose(L"Maybe another night");},L"later");
    Bout(L"bout1",L"lost1",19,L"",L"fisherman",L"Villager",1,.8f,1);
    Bout(L"bout2",L"lost2",19.2f,L"Two nights later",L"rower",L"Pallu",1.04f,.95f,2);
    Bout(L"bout3",L"lost3",19.4f,L"The end of the week",L"yoram",L"Gidon",1.12f,1.12f,8);
    Sand(E.Part(L"challenge",19.8f,L"",By,Ring),13).Cast({{L"ring_soldier",L"Salter",L"Soldier",Ring+V(4.6,-1),Ring,L"",1.04f,true}}).Send(L"ring_soldier",Ring+V(.6,.4)).Come(L"ring_soldier").Say(L"hy_challenge",L"ring_soldier");
    E.Part(L"offer",22.4f,L"Later that night",Quiet,Quiet+V(-4,3)).Night().Alone().Cast({{L"nahum",L"Cook",L"Zimri",Quiet+V(-5,3.4),Quiet}}).Send(L"nahum",Quiet+V(-1.5,1)).Come(L"nahum").Say(L"hy_offer",L"");
    Sand(E.Part(L"final",20,L"The next night",By,Ring),20).Cast({{L"ring_soldier",L"Salter",L"Soldier",Ring+V(.4,-2.3),Ring,L"",1.04f,true},{L"fisherman",L"Salter",L"Villager",Ring+V(-1.8,2.9),Ring}}).Wrestle(L"ring_soldier",Ring,1,L"The first throw.",1.2f,9).Grip(L"ring_soldier",Ring,L"The second throw. The whole harbor is shouting",1.2f)
        .Say(L"hy_final",L"",{L"He did it! He put",L"No! Get up! Get up",L"What... what's he doing",L"Pleasure doing business"}).Do([Q]{Q->Still(false);if(Q->Is(L"hy_threw")){Q->Shade(.9f);Q->Lower(66);}else if(!Q->Is(L"hy_walked"))Q->Drops(L"ring_soldier");}).On().Do([Q]{Q->Lower(0);}).If([Q]{return Q->Is(L"hy_threw");},L"dark")
        .Do([Q]{if(!Q->Is(L"hy_walked")){Q->Earns(24,L"The crowd throws its coins into the sand");Q->GoodName(1);}}).End(21,L"The sand remembers nothing. The harbor does");
    E.Part(L"dark",22.6f,L"",Quiet,Quiet+V(-4,3)).Night().Cast({{L"nahum",L"Cook",L"Zimri",Quiet+V(-1.5,1),Quiet}}).Folk(Quiet+V(-14,3),5,2.4f,4).On().Do([Q]{Q->Earns(Q->Chose(L"Make it fifteen")?192:160);}).Wait(1.6f).End(23,L"They walk home with empty purses");
    Loses(L"lost1",L"bout1",L"fisherman",L"Villager");Loses(L"lost2",L"bout2",L"rower",L"Pallu");Loses(L"lost3",L"bout3",L"yoram",L"Gidon");
    E.Part(L"later",19,L"",By+V(-3.6,-.6),Ring).Do([Q]{Q->Refuses(L"So will Yoram");});
}

// ---- the boar ----
void HogWild(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("hw_sold_to_garrison?")};E.InHand(L"Tusk",FTransform(FRotator(0,40,0),FVector(48,16,-24),FVector(1.2f)));
    const V Torn(-34,174),Edge(-34,164.6),By(-32.4,162.6),Bed(1,92),BedBy(-.6,93.4),Reeds=M(921,698),In0=M(914,686),Prints[]={M(913,690.5),M(916.5,694.5)};
    const auto Field=[=](FLakePart& P)->FLakePart&{return P.Mown(Torn,9,L"TornField").Has({{L"Tracks",Torn+V(2,-6),Torn+V(-4,-4)},{L"Tracks",Torn+V(-1,-5),Torn+V(-7,-3)},{L"Tracks",Torn+V(5,-7),Torn}});};
    const auto Marsh=[=](FLakePart& P)->FLakePart&{return P.In({878,676},{962,724}).Night();};
    const auto Hunt=[=,&E](const TCHAR* Name,const TCHAR* Card,V A,V B,V Runs)
    {
        Marsh(E.Part(Name,23,Card,In0,Reeds)).Cast({{L"rapha",L"Clerk",L"Villager",In0+V(-1.8,.6),Reeds},{L"mibhar",L"Salter",L"Villager",In0+V(1.6,-1),Reeds}}).Has({{L"Tracks",A,B},{L"Tracks",B,Reeds}}).Wild({{L"boar",L"Boar",Reeds+V(-9,2),Reeds,L"Hidden",1.12f}}).Set([Q]{Q->Take(L"Spear",true);Q->Follow(L"rapha");})
            .Hold(A,L"Hold E   Feel the edges of the print",1.4f,L"Follow the tracks into the reeds").Hold(B,L"Hold E   Feel the edges of the print",1.4f,L"Follow the tracks into the reeds").Say(L"hw_hunt",L"").Do([=]{if(FLakeCreature* C=Q->Beast(L"boar")){C->bGone=false;C->bLeaves=true;C->Horse.Root->SetVisibility(true,true);Q->Drives(L"boar",{Reeds,Runs},520);}}).Wait(3.4f).Do([Q]{Q->Tell1(L"Gone. It knows you are here");}).Wait(2);
    };

    Field(E.Part(L"feud",8,L"The fields above the town",By,Edge)).Cast({{L"yehiel",L"Salter",L"Gidon",Edge+V(-.9,0),Edge+V(1,.2)},{L"gera",L"Cook",L"Elder",Edge+V(.8,.3),Edge+V(-1,0)}}).Say(L"hw_feud",L"yehiel");
    Field(E.Part(L"night",23.4f,L"That night",Edge+V(-4,-1),Torn)).Night().Alone().Wild({{L"boar",L"Boar",Torn+V(17,5),Torn,L"Hidden",1.12f}}).Go(Edge+V(-1.4,1.6),L"Lie up at the edge of the barley, and watch",1.6f).Do([Q]{Q->Lower(60);}).Wait(3.5f).Do([=]{Q->Tell1(L"Something big is coming through the barley");if(FLakeCreature* C=Q->Beast(L"boar")){C->bGone=false;C->bLeaves=true;C->Horse.Root->SetVisibility(true,true);Q->Drives(L"boar",{Torn+V(6,1),Torn+V(1,-3),Torn+V(-6,-2),Torn+V(-26,-9)},230);}}).Wait(4.5f).Say(L"hw_night",L"").Do([Q]{Q->Lower(0);}).Wait(1.4f);
    E.Part(L"child",7.4f,L"The next morning",BedBy+V(-1.4,1.4),Bed).Cast({{L"ozni",L"Clerk",L"Rags",Bed,Bed+V(1,.3),L"Lie",.56f},{L"naamah",L"Widow",L"Neighbor",Bed+V(.2,1.2),Bed,L"Kneel"},{L"yehiel",L"Salter",L"Gidon",Bed+V(1.8,1.4),Bed}}).Has({{L"MatReed",Bed,Bed+V(1,.3)}}).Say(L"hw_child",L"naamah");
    Hunt(L"hunt1",L"The first night, in the reeds",Prints[0],Prints[1],Reeds+V(16,-6));Hunt(L"hunt2",L"The second night",Prints[1],Prints[0]+V(3,-2),Reeds+V(-22,-2));
    Marsh(E.Part(L"kill",23.6f,L"The last night",Reeds+V(-3,1),Reeds+V(6,-1))).Has({{L"Tracks",Reeds+V(-1,1),Reeds+V(5,0)}}).Wild({{L"boar",L"Boar",Reeds+V(8.5,-1),Reeds,L"",1.12f}}).Say(L"hw_kill",L"",{L"It's done. It's"}).Charge(L"boar",3,L"Put the spear in as it comes, and keep out of its way").On().Wait(1);
    E.Part(L"after",6.2f,L"Dawn",Reeds+V(-3,1.4),Reeds).In({878,676},{962,724}).Wild({{L"boar",L"Boar",Reeds,Reeds+V(1,.4),L"Dead",1.12f}}).Cast({{L"gera",L"Cook",L"Elder",Reeds+V(-.6,2),Reeds},{L"yehiel",L"Salter",L"Gidon",Reeds+V(.8,1.9),Reeds},{L"naamah",L"Widow",L"Neighbor",Reeds+V(2,1.2),Reeds},{L"bassus",L"Clerk",L"Soldier",Reeds+V(-1.7,-1.9),Reeds,L"",1,true},{L"townsfolk",L"Miriam",L"Neighbor",Reeds+V(2.7,-.6),Reeds}}).Folk(Reeds,8,3.6f,13)
        .Say(L"hw_after",L"").Do([Q]{if(Q->Is(L"hw_sold_to_garrison")){Q->Earns(Q->Chose(L"Four.")?64:48);Q->GoodName(-1);}else Q->GoodName(1);if(Q->Chose(L"Cut a tusk"))Q->Take(L"Tusk",true);}).Wait(2).End(7.5f,L"Say it louder, so the goats can hear");
}

// ---- the gleaners ----
void WhatRemains(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("wr_choice")};
    const V Strip(-74,170),Edge(-74,158.6),By(-72,156.6),Mid(-74,167),Door(81.8,107),DoorBy(79.4,106.2),Road(-66,154);
    const auto Field=[=](FLakePart& P)->FLakePart&{return P.Mown(Strip,14,L"Stubble").Has({{L"Sheaf",Strip+V(3,-3)},{L"Sheaf",Strip+V(4,-1.6)},{L"Sheaf",Strip+V(-4,-2)},{L"Sheaf",Strip+V(-5,1)},{L"Sheaf",Strip+V(1,3)}});};
    const auto Widows=[=](FLakePart& P,V At,V Faces)->FLakePart&{return P.Cast({{L"elisheba",L"Widow",L"Neighbor",At,Faces},{L"jerusha",L"Miriam",L"Rags",At+V(1.2,.5),Faces},{L"rachel",L"Widow",L"Slave",At+V(-1.2,.7),Faces}}).Has({{L"BasketEmpty",At+V(.6,.7)},{L"BasketEmpty",At+V(-.6,.9)}});};
    const auto Reapers=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"gershom",L"Salter",L"Igal",Edge+V(0,2.6),Edge},{L"ahiam",L"Clerk",L"Villager",Strip+V(2.4,-1),Mid},{L"reaper",L"Salter",L"Pallu",Strip+V(-2.6,-.4),Mid}});};

    Widows(Reapers(Field(E.Part(L"start",8,L"A reaped field above the town",By,Edge))),Edge,Edge+V(0,2.6)).Say(L"wr_start",L"elisheba",{L"When you reap your field",L"For a denarius, I'm blind",L"Quicker, Rachel",L"From the corners. I told"}).If([Q]{return Q->Is(L"wr_choice",L"pay");},L"pay").If([Q]{return Q->Is(L"wr_choice",L"night");},L"night");
    Widows(Reapers(Field(E.Part(L"shame",8.2f,L"",By,Edge))),Edge,Edge+V(0,2.6)).Go(Mid,L"Walk into the field, in front of the reapers",1.6f).Send(L"gershom",Mid+V(-1.6,-.9)).On().Do([=]{Q->GoodName(1);Q->Send0(L"elisheba",L"ahiam");Q->Send0(L"rachel",L"reaper");}).Wait(3).To(L"door");
    Widows(Reapers(Field(E.Part(L"pay",8.2f,L"",By,Edge))),Edge,Edge+V(0,2.6)).Go(Edge+V(0,1.4),L"Put the coin in the foreman's hand",1.7f).Do([Q]{Q->Earns(-16);}).On().Do([=]{Q->Send0(L"elisheba",L"ahiam");Q->Send0(L"rachel",L"reaper");}).Wait(3);
    E.Part(L"again",10,L"After the Sabbath",V(-79,36),V(-76.8,34.8)).Cast({{L"elisheba",L"Widow",L"Neighbor",V(-76.8,34.8),V(-79,36)}}).Say(L"wr_pay_again",L"elisheba",{L"From the corners. I told"}).To(L"door");
    Field(E.Part(L"night",23.6f,L"That night",Road,Mid)).Night().Alone().Cast({{L"elisheba",L"Widow",L"Neighbor",Mid,Mid+V(1,.4),L"Kneel"},{L"jerusha",L"Miriam",L"Rags",Mid+V(2.4,1.2),Mid+V(4,2),L"Kneel"},{L"rachel",L"Widow",L"Slave",Mid+V(-2.6,.6),Mid+V(-4,1),L"Kneel"}}).Has({{L"BasketGrain",Mid+V(.8,.6)},{L"BasketGrain",Mid+V(3.2,1.8)},{L"BasketEmpty",Mid+V(-1.8,1.2)}}).Go(Mid+V(0,-1.8),L"Go in among the widows",1.8f).On().Go(Road,L"Watch the road for them",1.6f).Wait(3).Do([Q]{Q->Tell1(L"Nothing on the road but a fox");}).Wait(3);
    Field(E.Part(L"dawn",5.5f,L"Dawn",Mid+V(0,-3),Mid)).Cast({{L"elisheba",L"Widow",L"Neighbor",Mid,Edge},{L"jerusha",L"Miriam",L"Rags",Mid+V(1.4,.8),Edge},{L"rachel",L"Widow",L"Slave",Mid+V(-1.4,.7),Edge},{L"gershom",L"Salter",L"Igal",Edge+V(1,-2),Mid}}).Has({{L"BasketGrain",Mid+V(.7,.5)},{L"BasketGrain",Mid+V(2,1.4)},{L"BasketGrain",Mid+V(-.8,1)}}).Send(L"gershom",Mid+V(1.6,-2.6)).Come(L"gershom").Say(L"wr_dawn",L"",{L"From the corners. I told"}).Do([Q]{Q->GoodName(1);}).Wait(1);
    E.Part(L"door",17.2f,L"Elisheba's door",DoorBy,Door).Cast({{L"elisheba",L"Widow",L"Neighbor",Door,DoorBy}}).On().Do([Q]{Q->Take(L"BasketBread",true);}).Wait(2.6f).End(18,L"Good bread, from the corners");E.InHand(L"BasketBread",FTransform(FRotator(0,20,8),FVector(50,6,-34),FVector(.7f)));
}

// ---- the weighted measure ----
void EveryMansDue(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("emd_way")};
    const V Floor=M(1137,357),By=M(1137.6,364.6),Men=M(1137,361.6),Stall(-71,33),StallBy(-70.4,35.4);
    const auto Threshing=[=](FLakePart& P)->FLakePart&{return P.In({1105,335},{1165,385}).Cast({{L"eutychos",L"Clerk",L"Phoebus",Men+V(1.2,.2),By},{L"scribe",L"Cook",L"Villager",Men+V(2.6,.5),Men,L"Sit"},{L"soldier",L"Salter",L"Soldier",Men+V(3.4,-.8),By,L"",1,true},{L"amos",L"Cook",L"Gidon",Men+V(-1.1,.3),Men}}).Has({{L"Measure",Men+V(0,-.2),By},{L"Stool",Men+V(2.6,.5)},{L"BasketScrolls",Men+V(3.2,.9)},{L"BasketGrain",Men+V(-1.9,-.4)},{L"BasketGrain",Men+V(-2.4,.3)},{L"Sacks",Men+V(4.6,.4)},{L"Sheaf",Floor+V(-4.6,-3)},{L"Sheaf",Floor+V(-5.2,-2)},{L"Sheaf",Floor+V(-3.9,-4)}});};

    Threshing(E.Part(L"floor",10,L"The threshing floor over the town",By,Men)).Say(L"emd_floor",L"eutychos");
    E.Part(L"market",11.4f,L"The market",StallBy,Stall).Cast({{L"elnathan",L"Cook",L"Elder",Stall,StallBy}}).Has({{L"Table",Stall+V(.3,1.1),StallBy},{L"TrueMeasure",Stall+V(.1,1.1),StallBy,76}}).Say(L"emd_elnathan",L"elnathan").Do([Q]{Q->GoodName(1);Q->Tell1(L"He carries it himself, all the way, in both arms");}).Wait(2.4f);
    Threshing(E.Part(L"test",15,L"The threshing floor again",By+V(-1.4,.6),Men)).Cast({{L"elnathan",L"Cook",L"Elder",Men+V(-.6,-1.2),Men}}).Folk(Men+V(0,1.6),12,4.8f,8).Set([=]{Q->Thing(L"TrueMeasure",Men+V(-.7,-.4),By);}).Hold(Men,L"Hold E   Hold the wooden measure level",2.6f,L"Hold the collectors' measure while he pours").Say(L"emd_test",L"").End(16,L"A fifth more, every time");
}

// ---- the burned field ----
void WheresSmoke(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("wts_truth"),TEXT("wts_found_path?")};
    const V Burnt(-98,176),Stand(-98,158),By(-96.2,155.8),Lamp(-85.6,171),Path(-86,181.4),Gad(-105.6,107.4),GadBy(-107.6,109),Gate(-83,108),GateBy(-86,105.8);
    const auto Field=[=](FLakePart& P)->FLakePart&{return P.Mown(Burnt,17,L"BurntField").Fire(Burnt+V(-6,-7),6,2,7).Fire(Burnt+V(4,3),6,2,8).Fire(Burnt+V(-2,8),6,2,6);};
    const auto Two=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"uzziel",L"Salter",L"Elder",Stand+V(-.5,0),Stand+V(1,0)},{L"ira",L"Cook",L"Villager",Stand+V(.45,.1),Stand+V(-1,0)}});};
    const TArray<FString> Ends0={L"I owe you an apology",L"My son? My own son",L"It's not over, Ira"};

    Two(Field(E.Part(L"field",6,L"Dawn, in the fields above the town",By,Stand))).Cast({{L"gad",L"Clerk",L"Rags",Stand+V(4.2,2),Stand,L"",.86f}}).Folk(Stand,8,4,17).Say(L"wts_field",L"uzziel");
    Two(Field(E.Part(L"search",7,L"",By,Burnt))).Has({{L"BrokenLamp",Lamp,Burnt,1,1.4f},{L"Tracks",Path,Path+V(3,2),1},{L"Tracks",Path+V(2.6,1.9),Path+V(6,4),1}}).Seek({{Lamp,L"wts_clue_lamp",L"Something in the ash"},{Path,L"wts_clue_path",L"Look at the trampled barley"},{Stand+V(4.6,-1.6),L"",L"Go and find the boy who would not look at you"}},L"Look round the field, where it began and where it stops");
    E.Part(L"gad",9,L"Behind Uzziel's house",GadBy,Gad).Cast({{L"gad",L"Clerk",L"Rags",Gad,GadBy,L"Sit",.86f}}).Has({{L"CutBlocks",Gad,GadBy}}).Say(L"wts_gad",L"gad",Ends0).If([Q]{return Q->Is(L"wts_truth",L"");},L"again").To(L"gate");
    Two(Field(E.Part(L"again",9.6f,L"The field again",By,Burnt))).Has({{L"BrokenLamp",Lamp,Burnt,1,1.4f},{L"Tracks",Path,Path+V(3,2),1},{L"Tracks",Path+V(2.6,1.9),Path+V(6,4),1}}).Seek({{Path,L"wts_clue_path",L"Look at the trampled barley"},{Stand+V(4.6,-1.6),L"",L"Go back to the boy"}},L"There is something you have not seen. Look where the fire stops").To(L"gad");
    E.Part(L"gate",10.6f,L"Ira's gate",GateBy,Gate).Cast({{L"uzziel",L"Salter",L"Elder",Gate+V(-.9,-.2),Gate+V(1,0)},{L"ira",L"Cook",L"Villager",Gate+V(.8,.3),Gate+V(-1,0)},{L"gad",L"Clerk",L"Rags",Gate+V(-2,-1.2),Gate,L"",.86f}}).On().Do([Q]{if(Q->Is(L"wts_truth",L"confessed"))Q->GoodName(1);}).Wait(1).End(11.4f,L"It went up so fast");
}

// ---- the dam ----
void UnderTheBridge(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("wub_way")};
    const V Pool=M(1319.4,420),PoolBy=M(1315.8,418),Dam=M(1299,382),Across=M(1300,381.3)-M(1299,382),Watch=M(1294.6,386),WatchBy=M(1296.2,388.6),Seat(-48.2,42.3),SeatBy(-43.8,40.1);
    const auto Stream=[=](FLakePart& P,bool bDam,bool bFull)->FLakePart&
    {
        P.In({1272,350},{1348,460});if(bDam){for(int32 K=-1;K<2;++K)P.Has({{L"Dam",Dam+Across*(K*1.1),Dam+Across*(K*1.1+1),0,1,true}});P.Has({{L"Spring",M(1294.8,374.6),M(1299,382),-14,.62f}});}
        if(bFull)for(const FVector2D& W:{V(1301.4,385.3),V(1306,392.6),V(1309.6,399.3),V(1313.4,406.8),V(1317.6,415.6),V(1320.8,424.8),V(1322.8,434),V(1325.2,444.4)})P.Has({{L"Brook",M(W.X,W.Y),M(W.X+2.4,W.Y-1.2),12,1.35f}});return P;
    };
    const auto Women=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"salome",L"Widow",nullptr,Pool+V(-1.9,-.9),Pool},{L"townswoman",L"Miriam",L"Neighbor",Pool+V(-1.2,1.3),Pool},{L"boy",L"Clerk",L"Rags",Pool+V(-3.4,1.4),Pool,L"",.62f}}).Has({{L"Jar",Pool+V(-1.7,.2)},{L"Jar",Pool+V(-2.8,.7)},{L"JarDark",Pool+V(-1.1,-1.9)}});};

    Women(Stream(E.Part(L"dawn",5.7f,L"Dawn, at the stream below the town",PoolBy,Pool),true,false)).Cast({{L"gaal",L"Salter",L"Rags",Watch,Dam,L"Sit"}}).Has({{L"Stool",Watch},{L"AwningReed",Watch,Dam}}).Say(L"wub_dawn",L"salome").Go(WatchBy,L"Walk upstream, past the mill",3).Say(L"wub_dam",L"gaal",{L"Phineas eats at the tetrarch"}).If([Q]{return Q->Is(L"wub_way",L"broke");},L"night").If([Q]{return Q->Is(L"wub_way",L"elders");},L"elders").End(8,L"Everybody knows, and nobody does anything");
    Stream(E.Part(L"night",23.6f,L"That night",M(1306,379),Dam),true,false).Night().Hold(Dam+Across*1.1,L"Hold E   Work a stone loose",2.4f,L"Break the dam, stone by stone").Do([Q]{Q->Lose(L"Dam");}).Hold(Dam+Across*1.1,L"Hold E   And the next",2.2f,L"Break the dam, stone by stone").Say(L"wub_night",L"").Hold(Dam+Across*1.1,L"Hold E   Lean on it",1.8f,L"It is starting to give")
        .Do([=]{Q->Lose(L"Dam");Q->Lose(L"Dam");Q->Shade(.35f);Q->Tell1(L"It goes all at once, with a roar");for(int32 K=0;K<4;++K)Q->Thing(L"Brook",M(1297+3.6*K,379+4.6*K),M(1297+3.6*K+2.4,379+4.6*K-1.2),14,1.4f);}).Wait(4.5f).To(L"morning");
    Women(Stream(E.Part(L"morning",5.8f,L"Dawn, at the stream below the town",PoolBy,Pool),false,true)).Say(L"wub_morning",L"").End(7,L"Full, and running");
    E.Part(L"elders",9,L"Yoezer's courtyard",SeatBy,Seat).Cast({{L"yoezer",L"Clerk",L"Yoezer",Seat,SeatBy,L"Sit"}}).Has({{L"Stool",Seat}}).On();
    Stream(E.Part(L"stand",5.8f,L"The next dawn, at the dam",WatchBy+V(2,1.4),Dam),true,false).Cast({{L"yoezer",L"Clerk",L"Yoezer",WatchBy+V(-1,.4),Dam},{L"elder",L"Cook",L"Elder",WatchBy+V(-2.2,-.2),Dam},{L"elder2",L"Salter",L"Elder",WatchBy+V(-1.6,1.6),Dam},{L"salome",L"Widow",nullptr,WatchBy+V(3.4,.6),Dam},{L"gaal",L"Salter",L"Rags",Dam+Across*2.3,Dam,L"Kneel"}}).Folk(WatchBy+V(1,2),14,4.4f,6).Wait(3).Do([Q]{Q->Lose(L"Dam");Q->Tell1(L"Phineas's own man takes it down, stone by stone");}).Wait(4).Do([Q]{Q->Lose(L"Dam");Q->Lose(L"Dam");Q->GoodName(1);}).Wait(3).End(7,L"Slowly, and in public");
}

// ---- the ring again, a year on ----
void SecondWind(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("sw_warned?")};const V By=Ring+V(-1,3);
    const auto Men=[=](FLakePart& P,bool bSoldier)->FLakePart&{Sand(P,12).Cast({{L"straton",L"Salter",L"Soldier",Ring+V(4.2,1.2),Ring,L"",1,true},{L"other",L"Clerk",L"Soldier",Ring+V(4.7,.2),Ring,L"",1,true},{L"third",L"Cook",L"Soldier",Ring+V(3.7,2.4),Ring,L"",1,true}}).Has({{L"Amphora",Ring+V(4.9,1.4)},{L"Bowls",Ring+V(4.6,1.9)}});if(bSoldier)P.Cast({{L"ring_soldier",L"Salter",L"Soldier",Ring+V(-3.6,-.6),Ring,L"",1.04f,true}});return P;};
    const auto Loses=[=,&E](const TCHAR* Name,const TCHAR* Back){Men(E.Part(Name,20.4f,L"",By,Ring),true).Do([Q]{Q->Earns(-FMath::Min(8,Q->S().Number(TEXT("purse"))));Q->Tell1(L"Face down in the sand, and half a denarius poorer");}).Wait(3).To(Back);};

    Men(E.Part(L"start",18.8f,L"The harbor, toward evening",By,Ring),false).Cast({{L"ring_soldier",L"Salter",L"Soldier",Ring+V(.4,.6),By,L"",1.04f,true}}).Say(L"sw_return",L"ring_soldier");
    Men(E.Part(L"bout1",19.2f,L"",By,Ring),true).Cast({{L"rower",L"Salter",L"Pallu",Ring+V(.4,-2.3),Ring}}).Wrestle(L"rower",Ring,3,L"Three throws win it.",1.05f,3,L"lost1").Do([Q]{Q->Earns(16);}).Say(L"sw_bout_talk",L"straton",{},L"Get your breath back, near the soldiers");
    Men(E.Part(L"bout2",19.4f,L"The night after",By,Ring),true).Cast({{L"carter",L"Salter",L"Gidon",Ring+V(.4,-2.3),Ring,L"",1.08f}}).Wrestle(L"carter",Ring,3,L"Three throws win it.",1.18f,3,L"lost2").Do([Q]{Q->Earns(16);}).Say(L"sw_bout_talk",L"straton",{},L"Get your breath back, near the soldiers");
    Men(E.Part(L"final",20,L"The last night",By,Ring),false).Folk(Ring+V(0,1),14,5.4f,9).Cast({{L"ring_soldier",L"Salter",L"Soldier",Ring+V(.4,-2.3),Ring,L"",1.04f,true},{L"fisherman",L"Salter",L"Villager",Ring+V(-1.8,2.9),Ring}}).Wrestle(L"ring_soldier",Ring,1,L"The first throw.",1.3f,9).Grip(L"ring_soldier",Ring,L"The second. He knows your hold this time",1.3f)
        .Say(L"sw_final",L"",{L"On my back. In front",L"You let me have that"}).Do([Q]{Q->Still(false);if(Q->Is(L"sw_warned")){Q->Shade(.8f);Q->Lower(66);}else if(!Q->Chose(L"Let go"))Q->Drops(L"ring_soldier");}).Wait(1.6f).On()
        .Do([Q]{Q->Lower(0);if(!Q->Is(L"sw_warned")&&!Q->Chose(L"Let go")){Q->Earns(32,L"The harbor pays up, and Dositheos's men pay double");Q->GoodName(1);}}).Wait(2).End(21,L"Drunk men talk, and think nobody is listening");
    Loses(L"lost1",L"bout1");Loses(L"lost2",L"bout2");
}
