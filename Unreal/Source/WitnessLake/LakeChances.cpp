#include "LakeErrand.h"
#include "LakeStory.h"

// What happens on the roads, in the towns and on the shore. Each day some of these are there and some are not, and none is there twice.
namespace
{
    using V=FVector2D;
    V M(double X,double Y){return ALakeErrand::M(X,Y);}
    bool Did(const ALakeErrand* Q,const TCHAR* What){return Q->Is(L"hp_way",What);}
    /** He goes by, and that is all. */
    TFunction<void()> By(ALakeErrand* Q,const TCHAR* Words){return [Q,Words]{if(Did(Q,L"no"))Q->Over(Words);};}
    const V Cart0=M(654,834),Bag=M(511,1142),Down0=M(562,1012),Pack=M(1503,395),Mile=M(1567,374),Second=M(1629,351),Ass0=M(470,922),Fork=M(737,701),Mother=M(681,762),Trough0=M(818,694),Bite=M(678,485),Scales=M(1786,84),Lane(18,46),Feast(19.4,67),
        Straw(13.2,61),Bier=M(1080,440),Grave=M(1080.5,418),Washed=M(996,675.4),Robbed=M(500,1247),Fortune=M(752,1885),Tipsy=M(744,1900);

    void Mud(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;const V Ahead=M(644,851),F=(Ahead-Cart0).GetSafeNormal(),S(-F.Y,F.X),Back=Cart0-F*2.7;
        const auto Out=[=](float By0,float Sunk){return [=]{Q->Lose(L"Cart");Q->Thing(L"Cart",Cart0+F*By0,Ahead,Sunk);};};
        E.Part(L"mud",E.Came(9),L"The shore road, after rain",Back-F*1.4,Cart0).In({610,795},{695,875}).Cast({{L"pilgrim",L"Salter",L"Villager",Cart0-F*2.2+S*1.5,Cart0},{L"wife",L"Miriam",L"Neighbor",Cart0-F*2.2-S*1.5,Cart0},{L"boy",L"Clerk",L"Rags",Cart0+F*.6+S*2.2,Cart0,L"",.66f}})
            .Has({{L"Cart",Cart0,Ahead,-24},{L"Sacks",Cart0-S*2.6,Cart0}}).Say(L"hp_mud",L"pilgrim").Do(By(Q,L"You leave them to the mud"))
            .Hold(Back,L"Put your shoulder to it",2.2f,L"Push the cart out of the mud").Do(Out(.5f,-17)).Hold(Back+F*.5,L"Again",2.2f,L"Push the cart out of the mud").Do(Out(1.1f,-8)).Hold(Back+F*1.1,L"Once more",2.4f,L"Push the cart out of the mud").Do(Out(2.2f,0))
            .Say(L"hp_mud_out",L"wife").End(-1,L"Three people, and luggage for nine");
    }
    void Loads(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;
        E.Part(L"loads",E.Came(10),L"The road to Magdala",Bag+V(2.6,1.4),Bag).In({465,1070},{560,1185}).Cast({{L"soldier",L"Salter",L"Soldier",Bag,Bag+V(3,1.6),L"",1,true},{L"other",L"Clerk",L"Phoebus",Bag+V(-1.6,1.8),Bag+V(3,1.6),L"",1,true},{L"trader",L"Cook",L"Zimri",Bag+V(-3.4,3.4),Bag+V(-1.6,1.8)}})
            .Has({{L"Sacks",Bag+V(-2.2,3.6),Bag},{L"Bundle",Bag+V(-2.9,2.4),Bag}}).Do([Q]{Q->S().Mark(TEXT("hp_wanted"),Q->S().Wanted.FindRef(TEXT("antipas"))>0);}).Say(L"hp_loads",L"soldier")
            .Do([Q]{if(Did(Q,L"ran"))return;if(Did(Q,L"fee"))Q->Earns(-1);if(Did(Q,L"paid"))Q->Earns(-16);Q->Over(Did(Q,L"argued")?L"A man's dinner":Did(Q,L"paid")?L"A different nose":L"One stone, no duty");})
            .Flee({L"soldier",L"other"},M(530.6,1077),L"Get away up the road").End(-1,L"You don't stop until the road is empty behind you");
    }
    void Robbers(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;const float H=E.Came(17);const V Off=Down0+V(4,1.6);
        E.Part(L"robbers",H,L"The plain of Gennesaret",Off,Down0).In({515,965},{610,1060}).Cast({{L"trader",L"Cook",L"Zimri",Down0,Off,L"Kneel"},{L"robber",L"Salter",L"Rags",Down0+V(1.5,-1.1),Off},{L"other",L"Clerk",L"Pallu",Down0+V(-1.2,-1.4),Down0}}).Has({{L"Bundle",Down0+V(-1.6,.7),Down0},{L"Sacks",Down0+V(.4,1.8),Down0}})
            .Say(L"hp_robbers",L"robber").Do(By(Q,L"You hear him for a long way")).Do([Q]{if(Did(Q,L"paid"))Q->Earns(-8);}).If([Q]{return Did(Q,L"paid");},L"after").Fight({L"robber,3",L"other,2"},L"Drive them off").Wait(.8f);
        E.Part(L"after",H+.1f,L"",Down0+V(2.4,.6),Down0).In({515,965},{610,1060}).Cast({{L"trader",L"Cook",L"Zimri",Down0,Down0+V(2.4,.6)}}).Has({{L"Bundle",Down0+V(-1.6,.7),Down0},{L"Sacks",Down0+V(.4,1.8),Down0}}).Say(L"hp_robbers_after",L"trader").Do([Q]{Q->Earns(Did(Q,L"paid")?14:12);}).Wait(1.4f).End(-1,L"He is singing by the time you lose sight of him");
    }
    void Miles(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;E.InHand(L"Bundle",FTransform(FRotator(0,20,8),FVector(46,6,-34),FVector(.9f)));
        E.Part(L"mile",E.Came(10),L"The Bethsaida road",Pack+V(-2.8,.8),Pack).In({1465,325},{1660,425}).Cast({{L"soldier",L"Salter",L"Soldier",Pack+V(.9,-.9),Pack,L"",1,true},{L"oldman",L"Cook",L"Elder",Pack,Pack+V(.9,-.9),L"",.94f}}).Has({{L"Bundle",Pack+V(.2,.9),Pack},{L"WhiteStone",Mile+V(1.8,2.2),Mile},{L"WhiteStone",Second+V(1.8,2.2),Second}})
            .Say(L"hp_mile",L"soldier").Do(By(Q,L"He only mentions it")).Do([Q]{Q->Lose(L"Bundle");Q->Take(L"Bundle",true,.8f);}).Send(L"oldman",Pack+V(-16,2),80).Beside(L"soldier",Mile,L"Carry the pack as far as the white stone",140,L"hp_mile_walk").Say(L"hp_mile_end",L"soldier")
            .Do([Q]{if(Did(Q,L"one")){Q->Take(L"Bundle",false);Q->Over(L"One mile");}}).Beside(L"soldier",Second,L"And the next one",140).Do([Q]{Q->Take(L"Bundle",false);}).Say(L"hp_mile_two",L"soldier").End(-1,L"Two miles");
    }
    void Unpaid(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;
        E.Part(L"unpaid",E.Came(11),L"The farm road",Ass0+V(-3,1),Ass0).In({425,880},{515,965}).Cast({{L"farmer",L"Salter",L"Gidon",Ass0+V(-.6,-1.2),Ass0+V(1.6,-.4)},{L"collector",L"Cook",L"Zakkai",Ass0+V(1.6,-.6),Ass0},{L"guard",L"Clerk",L"Phoebus",Ass0+V(2.4,1.2),Ass0,L"",1,true}}).Wild({{L"donkey",L"Donkey",Ass0+V(.6,1.4),Ass0+V(-4,1.6)}})
            .Say(L"hp_unpaid",L"farmer").Do([Q]{if(Did(Q,L"paid"))Q->Earns(-16);if(!Did(Q,L"no")){Q->Over(Did(Q,L"paid")?L"Somebody with a denarius":L"Two issar a hoof");return;}Q->Drives(L"donkey",{Ass0+V(12,4),Ass0+V(26,10)},120);}).Send(L"collector",Ass0+V(24,9),120).Send(L"guard",Ass0+V(25,11),120).Wait(4).End(-1,L"He remembers who stood there");
    }
    void Lost(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;
        E.Part(L"lost",E.Came(10),L"Where the hill track leaves the road",Fork+V(2.8,1),Fork).In({645,665},{775,795}).Cast({{L"boy",L"Clerk",L"Rags",Fork,Fork+V(2.8,1),L"",.6f},{L"mother",L"Miriam",L"Neighbor",Mother,Fork}}).Say(L"hp_lost",L"boy").Do(By(Q,L"You came")).Do([Q]{Q->Follow(L"boy");})
            .Go(Mother+(Fork-Mother).GetSafeNormal()*3,L"Take him down the road. A woman is calling somebody",3).Do([Q]{Q->Leave(L"boy");Q->Send0(L"boy",L"mother");}).Say(L"hp_lost_mother",L"mother").End(-1,L"A hoopoe, and a different road");
    }
    void Turn(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;
        E.Part(L"turn",E.Came(8),L"The springs",Trough0+V(.4,-3),Trough0).In({780,660},{860,725}).Cast({{L"shepherd",L"Salter",L"Elder",Trough0+V(-1.6,-.6),Trough0+V(1.6,-.5)},{L"goatherd",L"Cook",L"Gidon",Trough0+V(1.6,-.5),Trough0+V(-1.6,-.6)}}).Has({{L"Trough",Trough0,Trough0+V(0,3)},{L"Jar",Trough0+V(.2,-1),Trough0}})
            .Wild({{L"a",L"Sheep",Trough0+V(-3,1.4),Trough0,L"Feeds"},{L"b",L"Sheep",Trough0+V(-4.4,.2),Trough0},{L"c",L"Sheep",Trough0+V(-4,2.8),Trough0,L"Feeds"},{L"d",L"Goat",Trough0+V(3,1.2),Trough0},{L"e",L"Goat",Trough0+V(4.2,2.4),Trough0,L"Feeds"}})
            .Say(L"hp_turn",L"shepherd").Do([Q]{if(!Did(Q,L"both"))Q->Over(L"They are still shouting when you can't see them any more");}).Hold(Trough0+V(.2,-1),L"Fill the sheep's side",2.6f,L"Water for both").Hold(Trough0+V(.8,-1),L"Fill the goats' side",2.6f,L"Water for both")
            .Do([Q]{Q->Drives(L"a",{Trough0+V(-1,.8)},60);Q->Drives(L"d",{Trough0+V(1,.8)},60);}).Say(L"hp_turn_after",L"shepherd").End(-1,L"The water won");
    }
    void Snake(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;
        E.Part(L"snake",E.Came(12),L"The shepherds' track",Bite+V(2.6,1),Bite).In({640,445},{716,525}).Cast({{L"man",L"Cook",L"Villager",Bite,Bite+V(2.6,1),L"Kneel"},{L"brother",L"Clerk",L"Natan",Bite+V(-1.3,-1),Bite}}).Has({{L"Staff",Bite+V(-1,1.2),Bite+V(0,2.6)},{L"Waterskin",Bite+V(.9,1.2),Bite}})
            .Say(L"hp_snake",L"man").Do(By(Q,L"It is very quiet behind you")).Hold(Bite,L"See to the bite",3,L"See to the bite").Say(L"hp_snake_after",L"man").End(-1,L"It ran before he did");
    }
    void Short(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;const V Front=Scales+V(0,2.6);
        E.Part(L"short",E.Came(10),L"Bethsaida, in the market",Front+V(.5,.6),Scales).In({1762,64},{1808,106}).Cast({{L"merchant",L"Cook",L"Zimri",Scales+V(0,-1.1),Front},{L"buyer",L"Salter",L"Gidon",Front+V(-1.4,-.7),Scales},{L"woman",L"Widow",L"Neighbor",Front+V(1.7,-.6),Scales}}).Has({{L"Stall",Scales,Front},{L"Sacks",Scales+V(-1.8,-.8),Front},{L"TrueMeasure",Scales+V(1.7,.1),Front}}).Folk(Front+V(0,2.4),6,3.4f,11)
            .Say(L"hp_short",L"merchant").Do(By(Q,L"It's only flour")).Hold(Front,L"Turn the weight over, and scratch at it",3,L"Look at the merchant's weight").Say(L"hp_short_weigh",L"merchant").Do([Q]{if(Did(Q,L"bribed"))Q->Earns(16);Q->Over(Did(Q,L"bribed")?L"A good heavy stone":L"Bread like a button");});
    }
    void Wedding(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;const float H=E.Came(19);
        E.Part(L"wedding",H,L"By the well, after sunset",Lane+V(-3.4,-.6),Lane).Cast({{L"friend",L"Salter",L"Gidon",Lane,Lane+V(-3.4,-.6)},{L"sister",L"Miriam",L"Tamar",Lane+V(1.7,.9),Lane},{L"groom",L"Clerk",L"Yair",Lane+V(-1.6,1),Lane},{L"uncle",L"Cook",L"Zakkai",Lane+V(.2,2.3),Lane},{L"aunt",L"Widow",L"Neighbor",Feast+V(2.6,1.4),Feast}})
            .Has({{L"Table",Feast+V(0,2.6),Feast},{L"BasketBread",Feast+V(-1.6,2.8),Feast},{L"BasketFigs",Feast+V(1.6,3),Feast},{L"Jar",Feast+V(-2.4,2),Feast},{L"MatRed",Feast+V(-1,.4),Feast+V(0,3)},{L"MatBlue",Feast+V(1.4,.2),Feast+V(0,3)}}).Fire(Feast+V(-.5,2.6),92,7,9).Fire(Feast+V(.6,2.7),92,7,9).Folk(Feast+V(0,5.4),9,4.2f,5)
            .Set([Q]{Q->Wears(L"friend",L"Torch",L"hand_r",{0,5,0});Q->Flame(L"friend",12);Q->Wears(L"uncle",L"Torch",L"hand_r",{0,5,0});Q->Flame(L"uncle",10);}).Say(L"hp_wedding",L"friend").Do(By(Q,L"You hear the drum all the way home"))
            .Send(L"groom",Feast+V(-1.2,.8),105).Send(L"sister",Feast+V(1,1),105).Send(L"uncle",Feast+V(-2.8,-.6),105).Beside(L"friend",Feast+V(.4,-1),L"Go along with them",112,L"hp_wedding_walk").Say(L"hp_wedding_feast",L"groom").End(H+2.4f,L"They were still singing at midnight");
    }
    void Fire(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;const float H=E.Came(20);const V Near=Straw+V(3.4,-.8);
        const auto Yard=[=](FLakePart& P)->FLakePart&{return P.Cast({{L"woman",L"Miriam",L"Neighbor",Straw+V(4.6,1.4),Straw},{L"neighbor",L"Salter",L"Villager",Straw+V(4.2,-2.8),Straw}});};
        Yard(E.Part(L"fire",H,L"",Near+V(2.4,-.2),Straw)).Has({{L"StrawHeap",Straw,Near},{L"StrawHeap",Straw+V(.4,1.7),Near},{L"StrawHeap",Straw+V(.2,-1.8),Near},{L"BrokenLamp",Straw+V(1.8,.6),Near},{L"JarShelf",V(23.4,49.6),Lane}}).Fire(Straw,58,34,52).Fire(Straw+V(.6,1.5),42,16,36).Fire(Straw+V(.4,-1.6),40,16,34)
            .Say(L"hp_fire",L"woman").Do(By(Q,L"Others ran")).Carry(L"Jar",V(23.2,48.6),Straw+V(2,-.4),3,L"Water from the well, onto the straw",.85f).To(L"out");
        Yard(E.Part(L"out",H+.3f,L"",Near+V(1,0),Straw+V(4.6,1.4))).Has({{L"Stubble",Straw,Near,2},{L"BrokenLamp",Straw+V(1.8,.6),Near},{L"Jar",Straw+V(2.3,-.6),Near}}).Fire(Straw+V(.2,.4),8,2,8).Fire(Straw+V(.5,-1.1),6,1.6f,6).Say(L"hp_fire_out",L"neighbor").Do([Q]{Q->GoodName(1);}).End(-1,L"One lamp");
    }
    void Bearers(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;const float H=E.Came(16);const V At(2.6,-.6);
        const auto Four=[=](FLakePart& P,V C)->FLakePart&{return P.In({1045,385},{1118,470}).Cast({{L"mourner",L"Salter",L"Elder",C+V(-1.1,1.5),C},{L"son",L"Clerk",L"Villager",C+V(1.1,1.4),C},{L"brother",L"Cook",L"Natan",C+V(-1.2,-1.4),C},{L"yiskah",L"Widow",L"Neighbor",C,C+V(0,1),L"Lie"},{L"niece",L"Miriam",L"Neighbor",C+V(3,2.8),C}}).Has({{L"Bed",C,C+V(0,1)}});};
        Four(E.Part(L"bier",H,L"The track to the tombs",Bier+At,Bier),Bier).Cast({{L"uncle",L"Cook",L"Elder",Bier+V(-3.6,.6),Bier,L"Kneel",.95f}}).Say(L"hp_bier",L"mourner").Do(By(Q,L"Somebody will come")).To(L"tomb");
        Four(E.Part(L"tomb",H+.6f,L"Before the sun goes down",Grave+At,Grave),Grave).Hold(Grave+V(1.2,-1.2),L"Let her down gently",2.6f,L"Let her down gently").Say(L"hp_bier_tomb",L"son").Do([Q]{Q->GoodName(1);}).End(-1,L"All nine");
    }
    void Drowned(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;const float H=E.Came(6);const V Up=M(996.6,672.6),Boy=M(993.4,673);
        E.Part(L"drowned",H,L"The shore west of the town",M(990.6,671.6),Washed).In({960,640},{1032,690}).Cast({{L"man",L"Cook",L"Pallu",Washed,Washed+V(1,.2),L"Lie"},{L"boy",L"Clerk",L"Rags",Boy,Washed,L"",.72f}}).Say(L"hp_drowned",L"boy")
            .Do([Q]{if(Did(Q,L"purse")){Q->Earns(9);Q->GoodName(-1);Q->Over(L"Nine issar, still wet");}}).Send(L"boy",M(983,664),320,true).Hold(Washed,L"Draw him up out of the water",3.4f,L"Draw him up out of the water").Do([Q,Up]{Q->Lies(L"man",Up,Up+V(1,.2));Q->Thing(L"LapWool",Up,Up+V(1,.2),20);}).Wait(1.4f);
        E.Part(L"after",H+.7f,L"",Up+V(-2.6,1.8),Up).In({960,640},{1032,690}).Cast({{L"man",L"Cook",L"Pallu",Up,Up+V(1,.2),L"Lie"},{L"elder",L"Salter",L"Yoezer",Up+V(-.4,2.4),Up},{L"boy",L"Clerk",L"Rags",Up+V(1.8,3),Up,L"",.72f}}).Has({{L"LapWool",Up,Up+V(1,.2),20}}).Say(L"hp_drowned_after",L"elder").End(-1,L"She can stop asking");
    }
    void Fingers(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;
        E.Part(L"fingers",E.Came(10),L"The market in Magdala",Robbed+V(-2.4,1),Robbed).In({474,1222},{524,1284}).Cast({{L"woman",L"Miriam",L"Neighbor",Robbed,Robbed+V(-2.4,1)},{L"thief",L"Clerk",L"Rags",M(499,1251),M(498,1262),L"",.8f}}).Say(L"hp_fingers",L"woman")
            .Chase(L"thief",{M(498.4,1262),M(494,1270),M(498,1258),M(500,1243),M(498,1255),M(493,1270),M(499,1246)},L"After him!",365).Say(L"hp_fingers_caught",L"thief").Do([Q]{if(Did(Q,L"let"))Q->Send0(L"thief",L"");else Q->Follow(L"thief");})
            .Go(Robbed+V(-1.6,.6),L"Take the purse back to her",2.6f).Say(L"hp_fingers_woman",L"woman").Do([Q]{Q->Leave(L"thief");}).End(-1,L"One button and a fishhook");
    }
    void Image(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;const V Stop=Fortune+V(-3.4,-1.6);
        E.Part(L"image",E.Came(17),L"Tiberias, toward evening",Stop,Fortune).In({722,1866},{782,1908}).Cast({{L"priest",L"Cook",L"Zimri",Fortune+V(-1.4,1.4),Stop},{L"steward",L"Clerk",L"Phoebus",Fortune+V(-2.2,-.2),Stop},{L"bearer",L"Salter",L"Slave",Fortune+V(2,.2),Fortune},{L"woman",L"Widow",L"Neighbor",Stop+V(-1.6,-.9),Fortune}})
            .Has({{L"Cart",Fortune,Fortune+V(-3,.4)},{L"Statue0",Fortune,Stop,92,.62f},{L"BasketFigs",Fortune+V(.7,.4),Stop,92,.7f}}).Folk(Fortune+V(1,5),8,3.6f,3).Folk(Fortune+V(2,-5),7,3.2f,9).Say(L"hp_image",L"priest").Do([Q]{Q->Over(Did(Q,L"back")?L"His feet hurt":Did(Q,L"bowed")?L"It did, though":L"A good pillar");});
    }
    void Drunk(ALakeErrand& E)
    {
        ALakeErrand* Q=&E;const V Off=Tipsy+V(-3,.6);
        E.Part(L"drunk",E.Came(21),L"Tiberias, after dark",Off,Tipsy).In({722,1880},{768,1920}).Cast({{L"soldier",L"Salter",L"Soldier",Tipsy,Off,L"",1,true},{L"other",L"Clerk",L"Phoebus",Tipsy+V(.9,1.5),Off,L"",1,true}}).Has({{L"JarDark",Tipsy+V(1.6,.4),Off},{L"Bowls",Tipsy+V(1.9,1),Off}}).Fire(Tipsy+V(2.4,2.4),150,12,12).Has({{L"Torch",Tipsy+V(2.4,2.4),Off,120}})
            .Say(L"hp_drunk",L"soldier").Do([Q]{if(Did(Q,L"fight"))return;if(Did(Q,L"paid"))Q->Earns(-2);Q->Over(Did(Q,L"paid")?L"The best man in Galilee":L"Pass, fish");}).Fight({L"soldier,2",L"other,2"},L"They aren't as drunk as they were").Wait(.6f).Say(L"hp_drunk_after").End(-1,L"He noticed that");
    }
    /** Ishmael, for as long as he is owed money. */
    void Reminds(ALakeErrand& E,int32 Line,V At,V On)
    {
        ALakeErrand* Q=&E;const V Side(-On.Y,On.X),Mine=At+On*2.4+Side*1.1;
        E.Part(L"ishmael",E.Came(10),L"",Mine,At).Cast({{L"ishmael",L"Cook",L"Pallu",At,Mine}}).Do([Q,Line]{Q->S().Count(TEXT("bt_line"),Line);}).Say(L"bt_reminder",L"ishmael").Send(L"ishmael",At+On*15,120).Wait(3.5f).End(-1,L"He nods to you, and goes on along the street");
    }
    const V Early(4,24),Later(-44,28);
    void Days(ALakeErrand& E){Reminds(E,0,Early,V(-1,0));}
    void Weather(ALakeErrand& E){Reminds(E,1,Later,V(1,-.06));}
    FLakeTale Chance(const TCHAR* Mission,const TCHAR* Key,const TCHAR* Goal,const TCHAR* Ask,float From,float To,V At,V Faces,TArray<FLakeOffer::FOther> There,TArray<FLakeOffer::FBit> Bits,void (*Write)(ALakeErrand&),bool (*Open)(const ULakeStory&)=[](const ULakeStory&){return true;})
    {
        FLakeTale T{{Mission,Key,Goal,0,From,To,(From+To)/2,At,Faces,MoveTemp(There),nullptr,{},{},Open,nullptr},Write};T.Offer.bChance=true;T.Offer.Ask=Ask;T.Offer.Bits=MoveTemp(Bits);return T;
    }
}
float ALakeErrand::Hour0=-1;
void ALakeErrand::Over(const TCHAR* Words){Ends(Parts[Stage]->Hour+.2f,Words);}
const TArray<FLakeTale>& LakeChances()
{
    static const TArray<FLakeTale> All=[]
    {
        const auto First=[](const ULakeStory& S){return LakeAct(S)<2;};TArray<FLakeTale> A;
        const V Ahead=(M(644,851)-Cart0).GetSafeNormal(),Side(-Ahead.Y,Ahead.X);
        A.Add(Chance(L"Stuck in the Mud",L"mud",L"A cart is stuck in the road, up to the axle.",L"Lend them a shoulder",7,17,Cart0-Ahead*3.4,Cart0,{{L"Salter",L"Villager",Ahead*1.2+Side*1.5},{L"Miriam",L"Neighbor",Ahead*1.2-Side*1.5}},{{L"Cart",Ahead*3.4,Ahead*17,-24},{L"Sacks",Ahead*3.4-Side*2.6,Ahead*3.4}},Mud,First));
        A.Add(Chance(L"A Man's Dinner",L"loads",L"Soldiers are looking into everybody's bags on the road.",L"Stop, and show them your bag",7,18,Bag,Bag+V(3,1.6),{{L"Salter",L"Soldier",{0,0}},{L"Clerk",L"Phoebus",{-1.6,1.8}},{L"Cook",L"Zimri",{-3.4,3.4}}},{{L"Sacks",{-2.2,3.6},{0,0}}},Loads));
        A.Add(Chance(L"Drop Your Purse",L"robbers",L"Two men have somebody down on the road ahead.",L"Go up to them",15.5f,20,Down0,Down0+V(4,1.6),{{L"Salter",L"Rags",{1.5,-1.1}},{L"Clerk",L"Pallu",{-1.2,-1.4}},{L"Cook",L"Zimri",{0,0},1,true}},{{L"Sacks",{.4,1.8},{0,0}}},Robbers));
        A.Add(Chance(L"The Second Mile",L"mile",L"A soldier is making an old man carry his pack.",L"Stop by them",7,17.5f,Pack,Pack+V(-3,.8),{{L"Salter",L"Soldier",{.9,-.9}},{L"Cook",L"Elder",{0,0},.94f}},{{L"Bundle",{.2,.9},{0,0}}},Miles));
        A.Add(Chance(L"A Man's Plow",L"unpaid",L"The tax farmer's men have somebody's donkey by the rope.",L"Ask what is going on",8,17,Ass0,Ass0+V(-3,1),{{L"Salter",L"Gidon",{-.6,-1.2}},{L"Cook",L"Zakkai",{1.6,-.6}},{L"Clerk",L"Phoebus",{2.4,1.2}}},{},Unpaid));
        A.Add(Chance(L"A Different Road",L"lost",L"A small boy stands by himself where the hill track leaves the road.",L"Speak to him",8,17,Fork,Fork+V(2.8,1),{{L"Clerk",L"Rags",{0,0},.6f}},{},Lost));
        A.Add(Chance(L"Whose Turn",L"turn",L"Two herdsmen are shouting at each other over the water at the springs.",L"Step between them",6,17,Trough0,Trough0+V(0,-3),{{L"Salter",L"Elder",{-1.6,-.6}},{L"Cook",L"Gidon",{1.6,-.5}}},{{L"Trough",{0,0},{0,3}}},Turn));
        A.Add(Chance(L"Bitten",L"snake",L"A man is down on the shepherds' track, and another is running in circles around him.",L"Kneel down by him",8,18,Bite,Bite+V(2.6,1),{{L"Cook",L"Villager",{0,0},1,true},{L"Clerk",L"Natan",{-1.3,-1}}},{{L"Waterskin",{.9,1.2},{0,0}}},Snake));
        A.Add(Chance(L"Short Weight",L"short",L"There is shouting at a stall in the market.",L"Push through to the front",8,15,Scales+V(0,1.6),Scales+V(0,4),{{L"Salter",L"Gidon",{-1.4,.3}},{L"Widow",L"Neighbor",{1.7,.4}},{L"Cook",L"Zimri",{0,-2.7}}},{{L"Stall",{0,-1.6},{0,2}},{L"Sacks",{-1.8,-2.4},{0,2}}},Short));
        A.Add(Chance(L"Joy to the House",L"wedding",L"Lamps and a drum by the well. Somebody is getting married.",L"See who it is",18.2f,20.5f,Lane,Lane+V(-3.4,-.6),{{L"Salter",L"Gidon",{0,0}},{L"Miriam",L"Tamar",{1.7,.9}},{L"Clerk",L"Yair",{-1.6,1}},{L"Cook",L"Zakkai",{.2,2.3}}},{},Wedding));
        A.Add(Chance(L"One Lamp",L"fire",L"Fire, in the lane south of the well!",L"Run to help",19,22.5f,Straw+V(4.6,1.4),Straw,{{L"Miriam",L"Neighbor",{0,0}},{L"Salter",L"Villager",{-.4,-4.2}}},{{L"StrawHeap",{-4.6,-1.4},{0,0}},{L"StrawHeap",{-4.2,.3},{0,0}}},Fire));
        A.Add(Chance(L"Before Sundown",L"bier",L"A bier stands on the track to the tombs, and nobody is carrying it.",L"Speak to them",14,17.5f,Bier+V(1.1,1.4),Bier,{{L"Clerk",L"Villager",{0,0}},{L"Salter",L"Elder",{-2.2,.1}},{L"Cook",L"Natan",{-2.3,-2.8}},{L"Miriam",L"Neighbor",{1.9,1.4}}},{{L"Bed",{-1.1,-1.4},{-1.1,0}}},Bearers));
        A.Add(Chance(L"Nobody's Asleep",L"drowned",L"A boy stands very still at the edge of the water.",L"Go to him",5.2f,9,M(993.4,673),Washed,{{L"Clerk",L"Rags",{0,0},.72f}},{},Drowned));
        A.Add(Chance(L"Quick Fingers",L"fingers",L"A woman in the market is feeling for her purse.",L"Ask what's wrong",8,16,Robbed,Robbed+V(-2.4,1),{{L"Miriam",L"Neighbor",{0,0}}},{},Fingers));
        A.Add(Chance(L"The Fortune of the City",L"image",L"They are bringing a painted goddess through the market.",L"Stop where you are",16.2f,18.6f,Fortune+V(-2.2,-.2),Fortune+V(-3.4,-1.6),{{L"Clerk",L"Phoebus",{0,0}},{L"Cook",L"Zimri",{.8,1.6}},{L"Salter",L"Slave",{4.2,.4}}},{{L"Cart",{2.2,.2},{-1,.6}},{L"Statue0",{2.2,.2},{-1.2,-1.4},92,.62f}},Image));
        A.Add(Chance(L"Pass, Fish",L"drunk",L"Two soldiers are holding each other up in the marketplace.",L"Walk past them",19.5f,23.5f,Tipsy,Tipsy+V(-3,.6),{{L"Salter",L"Soldier",{0,0}},{L"Clerk",L"Phoebus",{.9,1.5}}},{{L"JarDark",{1.6,.4},{0,0}}},Drunk));
        const auto Owes=[](const ULakeStory& S){return S.Number(TEXT("bt_borrowed"))>0&&!S.Past.Contains(TEXT("The Harvest Is Past"));};
        A.Add(Chance(L"Counting the Days",L"days",L"Ishmael of Chorazin is coming along the street, straight toward you.",L"Wait for him",8,17,Early,Early+V(-3,0),{{L"Cook",L"Pallu",{0,0}}},{},Days,Owes));
        A.Add(Chance(L"Lovely Weather",L"weather",L"Ishmael of Chorazin is in the street, and he has seen you.",L"Wait for him",8,17,Later,Later+V(3,-.2),{{L"Cook",L"Pallu",{0,0}}},{},Weather,Owes));
        return A;
    }();
    return All;
}
