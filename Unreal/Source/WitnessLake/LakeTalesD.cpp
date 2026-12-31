#include "LakeErrand.h"
#include "LakeStory.h"
#include "Townsfolk.h"

// Nine side quests of the dry summer and of the shores round the lake. Places are in town metres, and M() takes them from the lake map.
namespace
{
    using V=FVector2D;
    V M(double X,double Y){return ALakeErrand::M(X,Y);}
}

// ---- Hilkiah's sacks ----
void SellersMarket(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("smk_choice")};E.InHand(L"Sacks",FTransform(FRotator(0,70,4),FVector(52,4,-34),FVector(.7f)));
    const V Stall(-74,25),By(-73,28),Gate(-118.6,72.2),CartAt(-122.6,70.6),Yard(-116.4,82.6),Store(-110.2,82.2),Latch(-113.6,83),Doors[]={{-97.4,53.4},{-82.4,45.4},{-80,72.4}};
    const auto Full=[=](FLakePart& P,int32 High)->FLakePart&{for(int32 I=0;I<5;++I)for(int32 K=0;K<High;++K)P.Has({{L"Sacks",V(-109.3,79.9+1.25*I),V(-109.3+.4*FMath::Sin(I*3.1f+K),90),49.f*K,1}});return P;};
    const auto Market=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"hilkiah",L"Cook",L"Zakkai",Stall,By},{L"townswoman",L"Widow",L"Neighbor",By+V(1.9,-.4),Stall},{L"townsman",L"Salter",L"Villager",By+V(-1.9,-.6),Stall}}).Folk(By+V(0,.6),8,3,12);};

    Market(E.Part(L"start",10,L"The market",By,Stall)).Has({{L"Sacks",Stall+V(-1.4,.5)},{L"Sacks",Stall+V(-1.5,-.3)},{L"Sacks",Stall+V(1.4,.4)}}).Say(L"smk_start",L"hilkiah").If([Q]{return Q->Chose(L"Not my kind of work");},L"later");
    Full(E.Part(L"carry",22.6f,L"That night, at Hilkiah's gate",Gate+V(1,-1.2),CartAt),3).Night().Alone().Cast({{L"hanun",L"Salter",L"Pallu",CartAt+V(1.7,-.6),Gate},{L"hilkiah",L"Cook",L"Zakkai",Yard+V(1.2,-1.6),Gate}}).Has({{L"Cart",CartAt,CartAt+V(4,1)},{L"Lamp",Yard+V(2.2,-2),Yard,2}}).Fire(Yard+V(2.2,-2),12,6,10).Fire(Store+V(-1,-2.6),150,4,8).Say(L"smk_carry",L"").Carry(L"Sacks",CartAt+V(1.9,.6),Store,4,L"Carry the sacks through the yard, into the storehouse",.62f).Do([Q]{Q->Tell1(L"It is packed to the roof beams, and has been for weeks");}).Wait(2.4f);
    E.Part(L"pay",5.6f,L"Dawn",Yard,Yard+V(1.2,-1.6)).Cast({{L"hilkiah",L"Cook",L"Zakkai",Yard+V(1.2,-1.6),Yard}}).Say(L"smk_pay",L"hilkiah").Do([Q]{Q->Earns(32);}).Wait(1);
    E.Part(L"what",8,L"The next morning",V(-80,40),V(-60,42)).Which({{V(-44,45),L"expose",L"Tell Yoezer what you carried, and where"},{Gate,L"steal",L"Come back after dark, for the hungry doors"},{By,L"work",L"Say nothing, and go on carrying for him"}},L"Go to Yoezer, or back to Hilkiah's gate after dark, or to his stall for more work");
    Full(E.Part(L"expose",9.6f,L"Hilkiah's storehouse",Yard+V(-.8,.4),Latch),4).Cast({{L"hilkiah",L"Cook",L"Zakkai",Latch,Yard},{L"yoezer",L"Clerk",L"Yoezer",Yard+V(1,-1.2),Latch},{L"townswoman",L"Widow",L"Neighbor",Yard+V(-1.2,-1),Latch},{L"townsman",L"Salter",L"Villager",Yard+V(-2,1.2),Latch}}).Folk(Yard+V(-1,0),12,3,31).Say(L"smk_expose",L"").Do([Q]{Q->GoodName(1);}).Wait(1).End(11,L"The spring price. Today");
    Full(E.Part(L"steal",23.6f,L"That night",Gate+V(3,-3),Gate),4).Night().Alone().Cast({{L"watch",L"Salter",L"Pallu",Yard+V(-1.6,-5),Gate}}).Set([=]{Q->Rounds(L"watch",{V(-118,76.6),V(-118,89),V(-121,80)},80);Q->Wears(L"watch",L"Torch",L"hand_r",{0,5,0});Q->Flame(L"watch");})
        .Hide(Latch,{L"watch"},L"Get across the yard behind the watchman's back",6.5f).Hold(Latch,L"Hold E   Lift the latch with your knife",2,L"The storehouse door").Go(Store,L"Take a sack",1.8f).Do([Q]{Q->Take(L"Sacks",true,.62f);}).Hide(Gate,{L"watch"},L"Out again with the sack, and quietly",6.5f);
    E.Part(L"doors",0.4f,L"",V(-112,62),Doors[0]).Night().Alone().Cast({{L"townswoman",L"Widow",L"Neighbor",Doors[2]+V(.2,1.3),Doors[2],L"Hidden"}}).Set([Q]{Q->Take(L"Sacks",true,.62f);})
        .Hold(Doors[0],L"Hold E   Set it down against the door",1.4f,L"Leave it at a door where there is no bread").Do([=]{Q->Thing(L"Sacks",Doors[0]+V(.4,.7),Doors[0]);Q->Tell1(L"Back for another, and another");}).Hold(Doors[1],L"Hold E   Set it down against the door",1.4f,L"The next door").Do([=]{Q->Thing(L"Sacks",Doors[1]+V(.4,.7),Doors[1]);}).Hold(Doors[2],L"Hold E   Set it down against the door",1.4f,L"One more")
        .Do([=]{Q->Take(L"Sacks",false);Q->Thing(L"Sacks",Doors[2]+V(-.8,.6),Doors[2]);if(FLakePerson* P=Q->Man(L"townswoman"))P->Hide(false);}).Say(L"smk_steal",L"").Wait(1);
    Market(E.Part(L"robbed",8,L"The market, the next morning",By+V(-.6,1.6),Stall)).Say(L"smk_robbed",L"").End(9,L"Robbed? Of what?");
    Market(E.Part(L"work",10,L"After the Feast of Booths",By,Stall)).Has({{L"Sacks",Stall+V(-1.4,.5)},{L"Sacks",Stall+V(-1.4,.5),{1e9,1e9},49},{L"Sacks",Stall+V(1.4,.4)},{L"Sacks",Stall+V(1.4,.4),{1e9,1e9},49}}).Do([Q]{Q->Earns(96,L"Three more nights, at two denarii");}).Say(L"smk_work",L"hilkiah").Do([Q]{if(Q->Chose(L"Take it.")){Q->Earns(48);Q->GoodName(-1);}else if(Q->Chose(L"hand it straight"))Q->GoodName(1);}).Wait(1.4f).End(11,L"Four times the spring price");
    E.Part(L"later",10.4f,L"",V(-80,40),Stall).Do([Q]{Q->Refuses(L"He finds another strong back");});
}

// ---- Zadok's seed ----
void TomorrowsBread(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("tb_saved?")};E.InHand(L"BasketGrain",FTransform(FRotator(0,20,8),FVector(50,6,-34),FVector(.7f)));
    const V Yard=M(151,590.6),By=M(152.4,593),Gate=M(153,598.4),Floor=M(201,641),FloorBy=M(203.6,644.4),Heap=M(196.4,644.6),Down=M(166,607);
    const auto Farm=[=](FLakePart& P)->FLakePart&{return P.In({122,566},{232,668}).Cast({{L"zadok",L"Salter",L"Villager",Yard,By},{L"peninnah",L"Miriam",L"Neighbor",M(148.8,590.2),Yard,L"Kneel"},{L"micah",L"Clerk",L"Rags",M(147.6,591.6),Yard,L"Sit",.58f},{L"girl",L"Miriam",L"Rags",M(148,592.8),Yard,L"Sit",.5f}}).Has({{L"Stool",M(147.6,591.6),Yard,-9,.8f},{L"Stool",M(148,592.8),Yard,-11,.76f},{L"Bowl",M(148.3,591.9),Yard,2}});};
    const auto Floors=[=](FLakePart& P)->FLakePart&{return P.In({122,566},{232,668}).Cast({{L"shamma",L"Cook",L"Gidon",FloorBy+V(.9,-1.4),FloorBy},{L"thresher",L"Salter",L"Villager",Floor+V(-2.4,1.2),Floor},{L"thresher2",L"Clerk",L"Villager",Floor+V(1.2,2.6),Floor}});};

    Farm(E.Part(L"start",9,L"Zadok's farm, in the hills over the town",By,Yard)).Has({{L"SealedJar",M(149.4,589.6),Yard,2,1.5f}}).Cast({{L"nadab",L"Clerk",L"Phoebus",Gate,Yard}}).Say(L"tb_start",L"zadok").If([Q]{return Q->Chose(L"I'm sorry, Zadok");},L"no");
    Farm(E.Part(L"ways",10,L"",Gate,Down)).Which({{Heap+V(1.4,1.4),L"thresh",L"Ask at the threshing floor for work, and for seed instead of coin"},{Down,L"buy",L"Go down to Hilkiah, who has grain at a price"}},L"Find seed wheat. There is a threshing floor below, and there is Hilkiah in the market");
    Floors(E.Part(L"thresh",7,L"The threshing floor",FloorBy,FloorBy+V(.9,-1.4))).Say(L"tb_thresher",L"shamma").Carry(L"Sheaf",Heap,Floor,4,L"The first day. Bring in the sheaves",.7f);
    Floors(E.Part(L"thresh2",16,L"The second day",Floor+V(2.4,-1),Floor)).Has({{L"StrawHeap",Floor+V(.4,.2),Floor,-20,.7f}}).Knack(Floor,L"E   Throw it up into the wind",6,L"The second day. Toss the wheat when the wind gets up",.7f,.2f,5);
    Floors(E.Part(L"thresh3",15,L"The third day",Floor+V(2.4,-1),Floor)).Carry(L"Sacks",Floor+V(1.4,.6),M(207.6,648),3,L"The third day. Sacks to the cart",.6f).Has({{L"Cart",M(209.6,649),M(214,650)}}).Do([Q]{Q->Tell1(L"A measure of seed wheat, and your back will know it for a week");}).Wait(2.4f).To(L"seed");
    E.Part(L"buy",11,L"The market",V(-73,28),V(-74,25)).Cast({{L"hilkiah",L"Cook",L"Zakkai",V(-74,25),V(-73,28)}}).If([Q]{return Q->S().Number(TEXT("purse"))<(Q->Is(L"smk_choice",L"expose")?16:64);},L"short").Hold(V(-73,27.4),L"Hold E   Count it out for him",1.6f,L"Buy a measure of seed from Hilkiah").Do([Q]{const bool bFair=Q->Is(L"smk_choice",L"expose");Q->Earns(bFair?-16:-64);Q->Tell1(bFair?L"A denarius, at the spring price. He weighs it with his jaw set":L"Four denarii, for what was one in the spring");}).Wait(3).To(L"seed");
    E.Part(L"short",11.2f,L"",V(-73,28),V(-74,25)).Cast({{L"hilkiah",L"Cook",L"Zakkai",V(-74,25),V(-73,28)}}).Do([Q]{Q->Tell1(L"He wants more than you have. The threshing floor pays in seed");}).Wait(3.4f).To(L"ways");
    Farm(E.Part(L"seed",17,L"Zadok's farm",Gate,Yard)).Set([Q]{Q->Take(L"BasketGrain",true);}).Go(By,L"Bring it in to them").Do([=]{Q->Take(L"BasketGrain",false);Q->Thing(L"BasketGrain",Yard+V(.5,-.5),By);Q->GoodName(1);}).Say(L"tb_seed",L"zadok").End(18,L"Deep enough to reach the other side of the world");
    E.Part(L"no",10,L"",Down,Gate).In({122,566},{232,668}).End(11,L"Not one of them asks you to stay");
}

// ---- somebody better for Hanan ----
void ABitterPill(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("bp_choice")};E.InHand(L"MoneyBox",FTransform(FRotator(0,90,0),FVector(50,4,-30),FVector(1.1f)));
    const V Bed(-27.45,16.04),Head=Bed+V(-.05,-1),Yoh(-26.5,15.6),By(-26.2,13.9),Table0(-25.9,14.9),HanSits(-24.5,14.9),Mouth=M(220.6,1397),Fire0=M(222.3,1398),Foot=M(434,1352),Boat0=M(482,1351),Hall=M(747,1867),HallBy=M(745,1863.4),Quay(-51,-.4),Door0(-20.6,19);
    const auto Sick=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"hanan",L"Salter",nullptr,Bed,Head,L"Lie"}}).Fire(Bed+V(1.3,-.4),10,4,9).Has({{L"Lamp",Bed+V(1.3,-.4),Bed,1}});};
    const auto Valley=[=](FLakePart& P,V F1,V F2)->FLakePart&{return P.In({418,1322},{494,1392}).Night().Cast({{L"nakdimon",L"Cook",L"Elder",Foot+V(-1.6,.8),Boat0},{L"watch",L"Salter",L"Soldier",F1+V(1,2),Foot,L"",1,true},{L"watch2",L"Clerk",L"Soldier",F2+V(1,-2),Foot,L"",1,true},{L"sits",L"Salter",L"Soldier",F1+V(-1.3,.2),F1,L"Sit",1,true}}).Has({{L"Campfire",F1},{L"Campfire",F2},{L"Stool",F1+V(-1.3,.2)},{L"BoatMoored",M(487.6,1351.4),M(500,1352)}}).Fire(F1,40,14,20).Fire(F2,40,14,20);};

    Sick(E.Part(L"start",9,L"Home",By,Bed)).Cast({{L"yohana",L"Widow",L"Elder",Yoh,Bed,L"Kneel"}}).Say(L"bp_yohana",L"").If([Q]{return Q->Is(L"bp_choice",L"physician");},L"greek").If([Q]{return Q->Is(L"bp_choice",L"yohana");},L"tea");
    E.Part(L"cave",18.4f,L"The caves of Arbel",Mouth,Fire0).In({204,1382},{236,1408}).Ledge(51.9f).Cast({{L"eleazar",L"Clerk",nullptr,M(219.4,1395.4),Mouth},{L"nakdimon",L"Cook",L"Elder",M(222.2,1399.6),Mouth}}).Has({{L"JarShelf",M(224.4,1400),Mouth}}).Fire(Fire0,40,9,18).Set([Q]{Q->Wears(L"eleazar",L"Knife",L"pelvis",{-15,9,6});}).Say(L"bp_arbel",L"");
    Valley(E.Part(L"valley",23,L"The valley road, that night",Foot,Boat0),M(449,1351),M(468,1362)).Set([=]{Q->Follow(L"nakdimon");Q->Rounds(L"watch",{M(451,1344),M(451,1362)},95);Q->Rounds(L"watch2",{M(470,1366),M(470,1346)},95);for(const TCHAR* N:{L"watch",L"watch2"}){Q->Wears(N,L"Torch",L"hand_r",{0,5,0});Q->Flame(N);}}).Say(L"bp_sneak",L"").Hide(M(460,1377),{L"watch",L"watch2",L"sits"},L"Bring the old man down to the shore, past the patrols",10).Say(L"bp_sneak",L"").Hide(Boat0,{L"watch",L"watch2",L"sits"},L"There is a boat waiting. On, while their backs are turned",10).Say(L"bp_sneak",L"").To(L"after");
    E.Part(L"greek",11,L"A fine house in Tiberias",HallBy,Hall).In({725,1840},{805,1906}).Cast({{L"asklepiades",L"Clerk",L"Elder",Hall,HallBy},{L"slave",L"Clerk",L"Slave",Hall+V(-2.6,1.2),Hall,L"",.86f}}).Has({{L"WritingTable",Hall+V(.9,1),HallBy},{L"JarShelf",Hall+V(1.6,2),HallBy}}).Say(L"bp_physician",L"asklepiades").Do([Q]{Q->Earns(-FMath::Min(Q->Chose(L"Eight. And")?144:160,Q->S().Number(TEXT("purse"))));}).Wait(1);
    E.Part(L"case",16,L"Capernaum, that afternoon",Quay,V(-54,14)).Cast({{L"asklepiades",L"Clerk",L"Elder",Quay+V(-1.6,2.2),V(-54,14)}}).Set([Q]{Q->Take(L"MoneyBox",true,.7f);Q->Follow(L"asklepiades");}).Go(Door0,L"Carry his case up to the house, and carefully",2.6f).Do([Q]{Q->Tell1(L"He looks at the door, and ducks");}).Wait(1.6f).To(L"after");
    Sick(E.Part(L"tea",6,L"The mornings after",By,Bed)).Cast({{L"yohana",L"Widow",L"Elder",Yoh+V(1.2,-.4),Bed}}).Hold(Bed+V(.8,-.5),L"Hold E   Lift his head, and get the tea into him",2.4f,L"Yohana's tea, every morning").Do([Q]{Q->Tell1(L"The second morning, he swears at you. She says that is a good sign");}).Wait(3.6f);
    E.Part(L"after",8,L"Some days later",V(-26,13.7),HanSits).Cast({{L"hanan",L"Salter",nullptr,HanSits,Table0,L"Sit"},{L"miriam",L"Miriam",nullptr,V(-25.5,16.2),HanSits},{L"yohana",L"Widow",L"Elder",V(-27.4,14.4),HanSits}}).Has({{L"Stool",HanSits,Table0},{L"Bowls",HanSits+V(-.9,.4),HanSits,6}}).Say(L"bp_after",L"").Do([Q]{if(Q->Is(L"bp_choice",L"physician"))Q->GoodName(-1);}).End(9,L"Weak, and grumbling, and alive");
}

// ---- Gaddi and the toll men ----
void BuryTheHatchet(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("bh_way")};
    const V By(-4,-5),Boy(-2.2,-6.4),Seat=M(1696.3,537),SeatBy=M(1692.4,535.6),PenIn=M(1699.2,528.5),PenBy=M(1697,528.4),Boat0=M(1688.6,558),From=M(1716,522),Beach(99.6,-8.2);
    const auto Post=[=](FLakePart& P)->FLakePart&{return P.In({1666,502},{1727,580}).Cast({{L"gaddi",L"Salter",L"Gidon",PenIn,PenBy,L"Sit"}}).Has({{L"CutBlocks",PenIn,PenBy,-4,.8f},{L"BasketGrain",M(1697.6,533.6)},{L"BasketGrain",M(1698,532.8)}});};
    const auto Rowed=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"gaddi",L"Salter",L"Gidon",M(1672,572),M(1475,478)},{L"officer",L"Cook",L"Soldier",M(1690,560),M(1475,478),L"Theirs"},{L"guard",L"Salter",L"Soldier",M(1690,560),M(1475,478),L"Theirs"}});};

    E.Part(L"start",8,L"The harbor",By,Boy).Cast({{L"pinhas",L"Clerk",L"Rags",Boy,By,L"",.68f}}).Say(L"bh_pinhas",L"pinhas");
    Post(E.Part(L"post",11,L"The toll post, across the inlet",SeatBy+V(-1.4,-1.6),Seat)).Cast({{L"philotas",L"Cook",L"Soldier",Seat,SeatBy,L"Sit",1,true},{L"guard",L"Salter",L"Soldier",M(1698.4,540.4),SeatBy,L"",1,true},{L"pinhas",L"Clerk",L"Rags",M(1690.6,531.4),Seat,L"",.68f}}).Say(L"bh_post",L"philotas",{},L"Speak with the toll officer").If([Q]{return Q->Is(L"bh_way",L"sprung");},L"night").Do([Q]{if(Q->Is(L"bh_way",L"paid"))Q->Earns(-96);}).Wait(1).If([Q]{return Q->Is(L"bh_way",L"paid");},L"shore");
    Rowed(E.Part(L"lied",12,L"It does not take him long to ask",M(1672,572),M(1475,478))).Outrow(M(1672,572),M(1475,478),L"Row for the Capernaum side",262,L"bh_chase").To(L"shore");
    Post(E.Part(L"night",23.8f,L"That night",From,PenIn)).Night().Cast({{L"philotas",L"Cook",L"Soldier",M(1701.6,536.4),M(1702.6,536.5),L"Lie",1,true},{L"guard",L"Salter",L"Soldier",M(1696.4,540),PenIn,L"",1,true}}).Fire(M(1696.8,539),60,8,14).Set([=]{Q->Rounds(L"guard",{M(1694.6,541),M(1694.2,530),M(1705.6,531),M(1705.8,541)},90);Q->Wears(L"guard",L"Torch",L"hand_r",{0,5,0});Q->Flame(L"guard");})
        .Hide(PenBy,{L"guard"},L"Get to the pen, behind the watchman's back",9).Hold(PenBy,L"Hold E   Cut the cords",2.2f,L"Cut him loose").Do([=]{Q->Rise(L"gaddi",PenBy+V(.5,.9),PenBy);Q->Follow(L"gaddi");}).Say(L"bh_night",L"",{L"The smuggler! The",L"Pull! Together"})
        .Do([=]{Q->Vanish(L"philotas");Q->Tell1(L"A lamp, in the hut");}).Wait(.8f).On().Go(Boat0,L"Run for the boat",3);
    Rowed(E.Part(L"chase",0.2f,L"",M(1672,572),M(1475,478))).Night().Outrow(M(1672,572),M(1475,478),L"Row for the Capernaum side",268,L"go");
    E.Part(L"shore",13,L"The Capernaum side",Beach+V(-2.6,-1),Beach).Cast({{L"gaddi",L"Salter",L"Gidon",Beach+V(.4,-.2),Beach+V(-2.6,-1),L"Sit"},{L"pinhas",L"Clerk",L"Rags",Beach+V(1.8,1),Beach,L"",.68f}}).Has({{L"NetHeap",Beach+V(.4,-.2)},{L"BoatOld",Beach+V(3.4,-2.6),Beach+V(4,-9)}}).Say(L"bh_shore",L"").End(14,L"Two towns, two tetrarchs");
}

// ---- Hosea's figs ----
void LowHanging(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("lh_way")};
    const V Gap0=M(616.4,919),In0=M(622.6,919.4),By=M(620.8,918.8),Hos=M(624,920.6),Bas=M(625,918.6),Tree=M(632,920.6),Under[]={M(629.2,920.4),M(630,922.2),M(628.6,918.6),M(630.6,917.4),M(627.4,921.8)};
    const auto Orchard=[=](FLakePart& P)->FLakePart&{return P.In({606,896},{658,946});};
    const V Out[]={Gap0+V(-.8,0),Gap0+V(-1.6,.7),Gap0+V(-2.4,-.1),Gap0+V(-3.2,.8),Gap0+V(-4,.2)},Lanes[]={{-96.2,53.8},{-97.2,54.9},{-97.6,52.6},{-98.4,53.8},{-98.6,55}};
    const auto Kids=[=](FLakePart& P,const V* At,V Faces)->FLakePart&
    {
        const struct{const TCHAR *Name,*Body,*Dress;float Size;} K[]={{L"keturah",L"Miriam",L"Rags",.74f},{L"tola",L"Miriam",L"Tamar",.55f},{L"boy",L"Clerk",L"Rags",.66f},{L"boy2",L"Clerk",L"Villager",.58f},{L"girl",L"Miriam",L"Slave",.62f}};
        for(int32 I=0;I<5;++I)P.Cast({{K[I].Name,K[I].Body,K[I].Dress,At[I],Faces,L"",K[I].Size}});return P;
    };
    const TArray<FString> Waits={L"It was me. They just",L"Children. Of course it",L"You won't tell"};

    Orchard(E.Part(L"start",9,L"Hosea's orchard, in the plain of Gennesaret",By,Hos)).Cast({{L"hosea",L"Cook",L"Elder",Hos,By},{L"basemath",L"Miriam",L"Neighbor",Bas,By}}).Has({{L"BasketEmpty",Hos+V(.8,.6)}}).Say(L"lh_start",L"hosea");
    Kids(Orchard(E.Part(L"watch",23.6f,L"That night",Tree,Gap0)),Out,In0).Night().Set([Q]{Q->Still(true);Q->Raise(170);for(const TCHAR* N:{L"keturah",L"tola",L"boy",L"boy2",L"girl"})Q->Man(N)->Hide(true);}).Wait(5).Do([=]{for(const TCHAR* N:{L"keturah",L"tola",L"boy",L"boy2",L"girl"})Q->Man(N)->Hide(false);Q->Tell1(L"Something is coming in at the gap");})
        .Send(L"keturah",Under[0],150).Send(L"tola",Under[1],125).Send(L"boy",Under[2],140).Send(L"boy2",Under[3],130).Send(L"girl",Under[4],120).Come(L"tola").Say(L"lh_watch",L"",Waits).If([Q]{return Q->Chose(L"Wait, and follow");},L"home");
    Kids(Orchard(E.Part(L"caught",23.8f,L"",M(631.6,920.2),Under[0])),Under,M(631.6,920.2)).Night().On().If([Q]{return !Q->Is(L"lh_way",L"sent_off");},L"morning").On().Do([=]{for(const TCHAR* N:{L"keturah",L"tola",L"boy",L"boy2",L"girl"})Q->Send0(N,L"");}).Wait(3).End(6,L"The orchard still loses a few, now and then");
    Kids(E.Part(L"home",1.2f,L"All the way to Capernaum",V(-93,54),V(-97.4,53.4)),Lanes,V(-93,54)).Night().Alone().On().If([Q]{return !Q->Is(L"lh_way",L"sent_off");},L"morning").On().Wait(1).End(6,L"The orchard still loses a few, now and then");
    Kids(Orchard(E.Part(L"morning",7,L"Morning, in the orchard",M(626.4,917.6),Hos)),Under,Hos).Cast({{L"hosea",L"Cook",L"Elder",Hos,Under[0]},{L"basemath",L"Miriam",L"Neighbor",Bas,Under[2]}}).Has({{L"BasketFigs",Hos+V(1,.7)},{L"BasketEmpty",Hos+V(1.7,.5)}}).On().Do([Q]{Q->GoodName(1);}).End(8,L"A basket of figs a day, if you pick well");
}

// ---- Ehud's sling ----
void SticksAndStones(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("sst_lessons?")};
    static const TCHAR* Sheep[]={TEXT("sheep0"),TEXT("sheep1"),TEXT("sheep2"),TEXT("sheep3"),TEXT("sheep4"),TEXT("sheep5")};
    const V Fold=M(676,345),Ehud0=M(674.4,342.8),By=M(676.6,342.4),Mid=M(675.4,346);
    const auto Hill=[=](FLakePart& P)->FLakePart&{P.In({640,312},{712,380}).Cast({{L"ehud",L"Salter",L"Elder",Ehud0,By}});for(int32 I=0;I<6;++I)P.Wild({{Sheep[I],L"Sheep",Fold+V(-2.6+1.5*(I%3)+.4*(I/3),2+1.3*(I/3)),Fold+V(FMath::Cos(I*2.4f)*9,FMath::Sin(I*2.4f)*9),L"Feeds",I==4?.7f:.92f}});return P;};
    const auto Pack=[=](FLakePart& P,bool bLast)->FLakePart&{P.Night().Fire(Fold+V(-3.4,-2.4),40,10,16).Has({{L"Campfire",Fold+V(-3.4,-2.4)}});P.Wild({{L"one",L"Jackal",Fold+V(17,4),Fold},{L"two",L"Jackal",Fold+V(-8,16),Fold}});if(bLast)P.Wild({{L"torn",L"Jackal",Fold+V(-15,-9),Fold,L"",1.14f}});return P;};

    Hill(E.Part(L"start",16,L"A fold in the hills over Capernaum",By,Ehud0)).Wild({{L"lamb",L"Sheep",Ehud0+V(.8,.9),By,L"Dead",.5f}}).Say(L"sst_start",L"ehud");
    Pack(Hill(E.Part(L"hunt1",23,L"The first night",Mid,Fold+V(9,3))),false).Say(L"sst_hunt",L"").Sling({L"one",L"two"},Fold,L"Keep them out of the fold");
    Hill(E.Part(L"lesson",10,L"The next day",Mid,M(682.2,345))).Say(L"sst_lesson",L"ehud").Aims({M(682.2,343.6),M(682.2,346.4)},118,L"Knock the jars off the wall").Say(L"sst_lesson",L"").Aims({M(680.9,348.9),M(678.7,350.7),M(676,351.3)},118,L"And those, over there");
    Pack(Hill(E.Part(L"hunt2",23.2f,L"The second night",Mid,Fold+V(-9,-3))),false).Say(L"sst_hunt",L"").Sling({L"one",L"two"},Fold,L"Keep them out of the fold");
    Hill(E.Part(L"lesson2",11,L"The day after",Mid,M(682.2,345))).Say(L"sst_lesson",L"ehud").Aims({M(682.2,346.4),M(680.9,341.1),M(676,338.7)},118,L"Once more, and mind the sheep").Say(L"sst_lesson",L"");
    Pack(Hill(E.Part(L"hunt3",23.4f,L"The last night",Mid,Fold+V(9,3))),true).Say(L"sst_hunt",L"").Sling({L"one",L"two",L"torn"},Fold,L"The big one with the torn ear. Bring him down and the rest will go",5).Wait(1);
    Hill(E.Part(L"dawn",5.8f,L"Dawn",By,Ehud0)).Wild({{L"torn",L"Jackal",Ehud0+V(1.1,1),By,L"Dead",1.14f}}).Say(L"sst_end",L"ehud").Do([Q]{Q->Take(L"Sling",true);}).Wait(2).End(7,L"Seven hundred and a half");E.InHand(L"Sling",FTransform(FVector(44,24,-14)));
}

// ---- Bani, in Hippos ----
void WhenInRome(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("wir_way")};
    const V Shop(43,82),By(41.5,80),Bench0=M(2146.4,2005.2),Square=M(2150.4,1998.6),Gate=M(2197.2,2007.8),Kle=M(2195.4,2019.8),Gla=M(2196.8,2020.8),Court=M(2193.4,2018.4),Ban=M(2190.8,2023.6),Slope=M(2003,1996),Lower=M(1998,1997.6);
    const auto Yard=[=](FLakePart& P)->FLakePart&
    {
        return P.In({2140,1980},{2215,2036}).Cast({{L"kleon",L"Salter",L"Phoebus",Kle,Court},{L"glaukos",L"Clerk",L"Phoebus",Gla,Court},{L"athlete",L"Salter",L"Zimri",M(2196.4,2025.4),M(2194.8,2025.4),L"Fights",1.05f},{L"athlete2",L"Salter",L"Phoebus",M(2195.2,2025.4),M(2197,2025.4),L"Fights"},{L"bani",L"Clerk",L"Villager",Ban,Court,L"Sit",.9f},{L"zabdas",L"Salter",L"Igal",Court+V(-1.7,.9),Kle}})
            .Has({{L"SandRing",M(2195.8,2025.4)},{L"CutBlocks",Ban,Court,-4,.8f},{L"Bench",Kle+V(-1.6,1.4),Court},{L"Amphora",Gla+V(1.1,.5)},{L"Bowls",Kle+V(-1.6,1.4),Court,48}});
    };
    const TArray<FString> Waits={L"Elbows, fisherman",L"Your father's eaten"};

    E.Part(L"start",9,L"Matthan's yard",By,Shop).Cast({{L"matthan",L"Cook",L"Zimri",Shop,By}}).Has({{L"Table",Shop+V(-1.6,.8),By},{L"DyedCloth",Shop+V(-1.6,.8),By,40,.7f}}).Say(L"wir_start",L"matthan");
    E.Part(L"hippos",13,L"Hippos, across the lake",Square,M(2162,1978)).In({2136,1976},{2215,2036}).Cast({{L"zabdas",L"Salter",L"Igal",Bench0+V(1.4,-1.2),Square},{L"other",L"Cook",L"Phoebus",M(2157.4,2009.8),M(2160.6,2011)},{L"third",L"Clerk",L"Zimri",M(2163.6,2008.8),M(2165.3,2006.7)},{L"fourth",L"Widow",L"Neighbor",M(2150,2003.6),M(2150,2002)}}).Folk(M(2163,1995.4),6,3.4f,3)
        .Wait(2.4f).Say(L"wir_hippos",L"zabdas").Beside(L"zabdas",Gate,L"Follow the noise, and the smell of oil",150);
    Yard(E.Part(L"gym",13.6f,L"The gymnasium",Court,Kle)).Say(L"wir_gym",L"",Waits).If([Q]{return Q->Is(L"wir_way",L"walked");},L"fight").If([Q]{return Q->Is(L"wir_way",L"paid");},L"road")
        .Knack(Kle+V(-1.2,-.4),L"E   Throw the bones",3,L"Three good throws, and he goes free",.95f,.17f,3,L"lost").Do([Q]{Q->Tell1(L"Kleon laughs, and then he stops laughing");}).Wait(2.2f).To(L"won");
    Yard(E.Part(L"lost",13.8f,L"",Court,Kle)).Do([Q]{Q->Tell1(L"Twenty-four, he says. And you haven't got twelve");}).Wait(2.6f).Say(L"wir_fight",L"",{L"Your father's eaten"}).To(L"brawl");
    Yard(E.Part(L"fight",13.8f,L"",Court,Kle)).On();
    Yard(E.Part(L"brawl",13.9f,L"",Court,Kle)).Rout({L"kleon,4",L"athlete,3",L"glaukos,2"},L"Fight your way out, with Bani",{L"zabdas"}).Do([Q]{Q->Tell1(L"Out, while they are still counting their teeth");}).Wait(1.4f).To(L"road");
    const auto Road=[=](FLakePart& P)->FLakePart&{return P.In({1970,1975},{2040,2018}).Cast({{L"bani",L"Clerk",L"Villager",Slope+V(-1.2,.9),Lower,L"",.9f},{L"zabdas",L"Salter",L"Igal",Slope+V(1.4,.3),Lower}}).Set([Q]{Q->Follow(L"bani");Q->Follow(L"zabdas");});};
    Road(E.Part(L"road",15,L"The road down from Hippos",Slope,Lower)).On().To(L"end");
    Road(E.Part(L"won",15,L"The road down from Hippos",Slope,Lower)).Say(L"wir_leave",L"");
    E.Part(L"end",18,L"Matthan's yard",By,Shop).Cast({{L"matthan",L"Cook",L"Zimri",Shop,By},{L"bani",L"Clerk",L"Villager",By+V(.6,1.6),Shop,L"",.9f}}).Send(L"bani",Shop+V(-.8,-.3)).Do([Q]{if(!Q->Is(L"wir_way",L"paid")){Q->Earns(32,L"He makes you keep two of the eight");}Q->GoodName(1);}).Wait(3.2f).End(19,L"His father says nothing at all, and holds on to him");
}

// ---- Noa, and the painted lions ----
void GildedCage(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("gc_girl_out?")};E.InHand(L"EagleDagger",FTransform(FRotator(12,-70,20),FVector(46,14,-22),FVector(1.2f)));
    const V By=M(747,1889.4),Girl=M(748.8,1888.2),Street=M(693.4,2197),Inside=M(690.2,2204),Slab=M(684.4,2208.6),Court=M(685.6,2211.6),Room=M(691.6,2218.4),RoomDoor=M(689.4,2216.8),Chest=M(694.2,2218.4),Desk=M(692.8,2216.4),Hills0=M(702,1868),Away0=M(676,1866);
    const auto House=[=](FLakePart& P)->FLakePart&
    {
        return P.In({664,2184},{716,2236}).Cast({{L"kallisto",L"Widow",L"Slave",M(685.4,2207.6),Slab},{L"cook",L"Cook",L"Slave",M(681.6,2211.6),M(682.4,2212),L"Lie"},{L"cook2",L"Miriam",L"Slave",M(683.2,2215.4),M(684,2215.8),L"Lie"}})
            .Has({{L"Sacks",M(682.3,2212)},{L"Sacks",M(683.9,2215.8)},{L"Table",Slab,Court},{L"AnimalFresco",M(693.3,2210.3),M(688,2207.4)},{L"AnimalFresco",M(692.1,2212.9),M(687,2210)},{L"RecordChest",Chest,Room},{L"WritingTable",Desk,Room},{L"Ledger",Desk,Room,52,.7f},{L"SilverCups",M(694.6,2219.6),Room,2}});
    };

    E.Part(L"start",9,L"The fish market of Tiberias",By,Girl).In({720,1862},{775,1912}).Cast({{L"noa",L"Miriam",L"Slave",Girl,By,L"",.84f},{L"other",L"Salter",L"Villager",M(741.2,1887.6),M(740,1886)},{L"third",L"Cook",L"Neighbor",M(740.6,1898.4),M(739,1900)}}).Folk(M(741,1893),7,4.4f,8).Say(L"gc_start",L"noa");
    House(E.Part(L"kitchens",13.2f,L"The palace of Antipas, after the noon meal",Street,Inside)).Cast({{L"guard",L"Salter",L"Soldier",M(694.8,2199.6),Street,L"",1,true},{L"noa",L"Miriam",L"Slave",Court+V(2,-1),Slab,L"",.84f}}).Carry(L"BasketFish",Street+V(-.9,.9),Slab,1,L"Take the fish in, to the kitchens",.8f).Say(L"gc_kitchens",L"").Beside(L"noa",RoomDoor,L"Past the lions, after Noa",135);
    House(E.Part(L"steward",13.5f,L"",Room,Chest)).Cast({{L"noa",L"Miriam",L"Slave",RoomDoor+V(.5,.3),Room,L"",.84f}}).Say(L"gc_steward",L"",{L"Cana is that way"}).Do([Q]{if(Q->Chose(L"Take the dagger"))Q->Take(L"EagleDagger",true);else if(Q->Chose(L"Leave his ledger"))Q->Tell1(L"Open at the silver cups that never reached his master's table");}).Wait(2.4f);
    House(E.Part(L"out",13.7f,L"",RoomDoor,Inside)).Cast({{L"glaphyros",L"Cook",L"Zimri",M(681,2214),Court},{L"noa",L"Miriam",L"Slave",RoomDoor+V(.2,1),Inside,L"",.84f}}).Set([=]{Q->Follow(L"noa");Q->Rounds(L"glaphyros",{M(680.4,2210.6),M(684,2205.4),M(679.4,2213.4)},85);}).Do([Q]{Q->Tell1(L"The steward is awake, and walking in his court");}).Hide(Inside,{L"glaphyros"},L"Back to the gate with Noa, while his back is turned",7.5f).Go(Street+V(4,-5),L"Out, and don't run",3);
    E.Part(L"road",14.4f,L"The road over the hill",Hills0,Away0).In({660,1840},{728,1896}).Cast({{L"noa",L"Miriam",L"Slave",Hills0+V(1.2,.7),Away0,L"",.84f}}).On().Send(L"noa",Away0,330,true).Do([Q]{Q->GoodName(1);}).Wait(3.6f).End(17,L"She looks back once, at the top");
}

// ---- the secret spring ----
void TakeTheWaters(ALakeErrand& E)
{
    ALakeErrand* Q=&E;E.Marks={TEXT("tkw_told")};
    const V Seat(35,-17.6),By(33.2,-15.8),Seller=M(861.8,2153.4),SellBy=M(864.8,2155),Mal=M(870.2,2145.4),MalBy=M(871.8,2147.8),Pool=M(867,2150.5),Pool2=M(860,2147);
    const auto Springs=[=](FLakePart& P)->FLakePart&
    {
        return P.In({838,2122},{896,2178}).Cast({{L"menekrates",L"Cook",L"Phoebus",Seller,SellBy},{L"malluch",L"Cook",L"Elder",Mal,Pool,L"Sit",.94f},{L"sick",L"Salter",L"Rags",M(863.8,2144.2),Pool2,L"Kneel"},{L"sick2",L"Widow",L"Neighbor",M(866.6,2155.4),Pool,L"Kneel"},{L"lame",L"Clerk",L"Rags",M(873.2,2151.6),M(874,2152.4),L"Lie"},{L"sick3",L"Widow",L"Elder",M(860.6,2148.8),Pool2,L"Sit"}})
            .Has({{L"MatReed",M(873.2,2151.6),M(874,2152.4),2},{L"SealedJar",Mal+V(.9,.2),Pool},{L"SealedJar",Mal+V(1.2,.5),Pool},{L"SealedJar",Mal+V(1.3,.05),Pool},{L"SealedJar",M(862.4,2155.6),SellBy,40},{L"SealedJar",M(862,2155.4),SellBy,40},{L"SealedJar",M(862.8,2155.9),SellBy,40}}).Folk(SellBy+V(.4,1.2),6,2.6f,14);
    };
    const auto Told=[=](FLakePart& P)->FLakePart&{return P.While([Q](float){if(Q->Chose(L"Watch where he fills"))Q->Tell1(L"Toward evening he fills them from the public cistern, and stirs in a little salt");});};

    E.Part(L"start",9,L"The harbor",By,Seat).Cast({{L"amariah",L"Salter",L"Villager",V(37.2,-15.4),By,L""}}).Has({{L"Stool",Seat},{L"NetHeap",Seat+V(.9,-.9)}}).Say(L"tkw_start",L"amariah");
    Told(Springs(E.Part(L"springs",15,L"The hot springs, south of Tiberias",SellBy,Seller))).Say(L"tkw_springs",L"menekrates",{L"Hanan's boy! Come",L"Did I ever tell you",L"You shamed him in",L"My knees are no better"}).Go(MalBy,L"Find Malluch, among the pools",2.2f).On().Do([=]{if(Q->Is(L"tkw_told",L"public")){Q->Send0(L"menekrates",L"");Q->Tell1(L"The seller leaves his cart, and his jars, and runs");}}).Wait(3.4f);
    E.Part(L"home",10,L"The harbor, some days later",By,Seat).Cast({{L"malluch",L"Cook",L"Elder",Seat,By,L"Sit",.94f}}).Has({{L"Stool",Seat},{L"NetHeap",Seat+V(.9,-.9)}}).Wait(1.2f).On().Do([Q]{if(Q->Is(L"tkw_told",L"truth"))Q->GoodName(1);}).End(11,L"The walk home did them good");
}
