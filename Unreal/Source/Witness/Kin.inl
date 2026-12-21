// Included in Banks after FStory. Leave a job at any prompt and the next
// conversation starts at the last committed step. Only the household's copy
// remembers these scenes. Their earnings and standing use the campaign.
struct FKinPage
{
    const TCHAR *Speaker,*Title,*Body;
    const TCHAR* Pick[4];
    int Count;
};
struct FKin
{
    // The four final answers use the original 1..4 order. A night attempt
    // at the lamb can fail without ending the search.
    int Roof=0,Leper=0,Lamb=0,Ledger=0,Boat=0,Clerk=0,Tamar=0;
    int Beam=0,Layer=0,Search=0,Visits=0,Corrections=0;
    int Unclean=0,ClearDay=0,Gossip=0,Clue=0;
    int WorkedDay=-1,JobsDone=0,Hauled=0,Crewing=0;
    template<class F> void Values(F V)
    {
        V(Roof); V(Leper); V(Lamb); V(Ledger); V(Boat); V(Clerk); V(Tamar);
        V(Beam); V(Layer); V(Search); V(Visits); V(Corrections);
        V(Unclean); V(ClearDay); V(Gossip); V(Clue); V(WorkedDay); V(JobsDone); V(Hauled); V(Crewing);
    }
    bool Valid() const
    {
        if(Roof<0||Roof>4||Leper<0||Leper>4||Lamb<0||Lamb>4||Ledger<0||Ledger>4||
           Boat<0||Boat>1||Clerk<0||Clerk>1||Tamar< -100||Tamar>100||
           Beam<0||Beam>3||Layer<0||Layer>3||Search<0||Search>2||Visits<0||Visits>3||
           Corrections<0||Corrections>3||Unclean<0||Unclean>1||ClearDay<0||ClearDay>100002||
           Gossip<0||Gossip>1||Clue<0||Clue>1||WorkedDay< -1||WorkedDay>100001||
           JobsDone<0||JobsDone>63||Hauled<0||Hauled>1||Crewing<0||Crewing>1)return false;
        if(!Beam&&Layer)return false;
        if(Roof&&Roof<4&&(Roof!=Beam||Layer!=3))return false;
        if(Roof==4&&Beam)return false;
        if(Beam&&Layer==3&&!Roof)return false;
        if(Lamb&&!Search)return false;
        if((Ledger||Corrections)&&Visits<3)return false;
        if(Corrections&&Ledger&&Ledger!=3)return false;
        if((Ledger==3)!=(Corrections==3))return false;
        if(Unclean&&(Leper!=4||!ClearDay))return false;
        if(Clue&&Leper<3)return false;
        return true;
    }
    bool Friend() const {return Ledger==3;}
    bool Network() const {return Leper>=3;}
    bool OwnLamb() const {return Lamb>=1&&Lamb<=3;}
    bool SoundRoof() const {return Roof==2||Roof==3;}
    bool IsUnclean(const FStory& S) const {return Unclean&&S.DayAtSunset()<ClearDay;}
    bool CanPay(const FStory& S) const {return !Boat&&S.Debt>=0&&S.Coins>=S.Debt;}
    static FKinPage Note(const TCHAR* Who,const TCHAR* Title,const TCHAR* Body)
    {
        return {Who,Title,Body,{TEXT("Return to the lane.")},1};
    }
    static int JobBit(int Scene){return Scene>=51&&Scene<=56?1<<(Scene-51):0;}
    bool DoneToday(const FStory& S,int Scene) const {return WorkedDay==S.DayAtSunset()&&(JobsDone&JobBit(Scene));}
    bool Barred(const FStory& S,int Scene) const
    {
        return IsUnclean(S)&&(Scene==53||Scene==54||Scene==56);
    }
    FKinPage Page(const FStory& S,int Scene) const
    {
        const bool Tainted=IsUnclean(S);
        const TCHAR* const LaneText=TEXT("Return to the lane.");
        switch(Scene)
        {
        case 1:
            if(Roof)
                return Note(TEXT("NATAN'S MOTHER"),TEXT("After the rain"),
                    Roof==1?TEXT("The old beam gave way. Natan cannot move his legs. 'He says you did what the owner asked. I remember who set that beam.'"):
                    Roof==4?TEXT("The man who took the job kept the rotten beam. Natan fell. His mother drags his bed to the doorway so he can see the boats."):
                    Roof==2?TEXT("Rain drums on the new beam. The room stays dry. Natan knocks on the wood and grins. 'Another house wants us tomorrow.'"):
                    TEXT("The owner counts out the full wage and never asks where the old beam went. Natan has found us another roof."));
            if(Tainted&&!Beam)return Note(TEXT("THE HOUSEHOLDER"),TEXT("The closed door"),TEXT("Miriam has heard the same talk in three markets. The owner sends you away until you have washed and waited. See to it or return tomorrow."));
            if(!S.Open())return Note(TEXT("NATAN"),TEXT("The roof"),S.Sabbath()?TEXT("After the Sabbath, in daylight."):TEXT("Come back at dawn."));
            if(!Beam)return {TEXT("NATAN   /   ABOVE THE SYNAGOGUE"),TEXT("The soft end"),
                TEXT("Natan presses his thumb into the end of the old beam. The wood crumbles. 'The owner says it has another winter in it.' He holds the other end and waits."),
                {TEXT("Set the old beam. Take the early finish bonus."),
                 TEXT("Ask for sound timber. Give up two coppers of the wage."),
                 S.Wanted>=2?TEXT("Try a quiet swap. The owner knows your face."):
                 TEXT("Check the timber and swap it quietly. Lose an hour."),
                 TEXT("Walk off the roof and give up the wage.")},4};
            if(Layer==0)return {TEXT("NATAN"),TEXT("Reed matting"),
                Beam==1?TEXT("The old timber groans under Natan. He rolls the mat across the beams. A strip of sky shows at the seam."):
                Beam==2?TEXT("The owner watches the new beam settle. 'The timber comes out of your wage.' Natan unrolls the mat. A strip of sky shows at the seam."):
                TEXT("The new timber settles into place. Natan unrolls the mat beside the first one. A strip of sky shows at the seam."),
                {TEXT("Overlap the dry edges."),TEXT("Leave a gap for the wind.")},2};
            if(Layer==1)return {TEXT("NATAN"),TEXT("Clay and straw"),
                TEXT("The last reeds lie flat. Natan counts the baskets with his finger. 'One is for the final coat. Where do we start?'"),
                {TEXT("Empty every basket at the center."),TEXT("Press the first layer into the mat, keeping one back.")},2};
            return {TEXT("NATAN"),TEXT("The roller"),
                TEXT("Your friend has dragged the stone roller up the steps. The clouds over the lake have turned the color of lead."),
                {TEXT("Roll the clay flat before the rain."),TEXT("Wait for the clay to harden first.")},2};
        case 2:
            if(!Leper)return {TEXT("THE BETHSAIDA ROAD"),TEXT("A boy you grew up with"),
                TEXT("Behind the milestone someone whistles the tune you used to sing while stealing figs. He pulls his shawl over his fingers. 'Does your father still think it was the birds?'"),
                {TEXT("Walk on."),TEXT("Leave a loaf or a copper on the stone."),
                 TEXT("Sit on the other side of the milestone and talk."),TEXT("Take his hand.")},4};
            if(Network()&&!Clue)return {TEXT("YOUR OLD FRIEND"),TEXT("The fig tree"),
                Leper==4?TEXT("He tries to laugh about the figs. Then he looks at your hands and weeps. A girl carrying empty jars waits until he can speak again."):
                TEXT("You are still comparing the height of the wall when a girl with two empty jars sits beside you. 'The people on this road know one another.'"),
                {TEXT("Stay to hear what the travelers have seen."),LaneText},2};
            return Note(TEXT("THE BETHSAIDA ROAD"),TEXT("The milestone"),
                Leper==1?TEXT("You pass the stone again. This time he does not whistle."):
                Leper==2?TEXT("The stone is bare when you return. 'Thank you,' he calls from the shade beyond the ditch."):
                Lamb?TEXT("The girl with the jars tells you about a man at the Jordan. Your friend knows three families who have left to hear him."):
                TEXT("A girl from the road has seen a lamb with one dark ear at the cooks' fire. Other travelers are talking about a man at the Jordan. One of them makes room beside her."));
        case 3:
            if(Lamb)return Note(TEXT("TAMAR"),TEXT("The rope at the door"),
                Lamb==4?TEXT("Tamar feeds the new lamb and strokes both white ears. 'She can sleep here. She cannot have the other one's name.'"):
                Lamb==1?TEXT("'You came for her!' Tamar winds the torn rope around her wrist. At the booth, a soldier is asking for your name."):
                Lamb==2?TEXT("Tamar falls asleep against the lamb. Hanan touches the light purse at his belt and sits down beside them."):
                TEXT("The lamb nudges the door just before morning. Tamar wraps both arms around her. Eleazar slips you a piece of bread without a word."));
            if(!Search)return {TEXT("TAMAR"),TEXT("One dark ear"),
                Clue?TEXT("The girl with the jars has seen Tamar's lamb. 'She's at the soldiers' camp. The cook asked if I wanted to buy the fleece.'"):
                TEXT("The rope is still tied to the door. Tamar kneels by two little hoofprints and brushes them clean with her finger. They turn south onto the Tiberias road."),
                {Clue?TEXT("Follow the girl's news to the cook."):TEXT("Walk the road with Tamar until you find the tracks."),LaneText},2};
            return {TEXT("THE COOK   /   TIBERIAS ROAD"),TEXT("Already promised"),
                Search==2?TEXT("A shout raised the whole camp. The cook has the lamb again. 'They know your face,' Tamar whispers. 'What about the girl on the Bethsaida road?'"):
                TEXT("The cook has tied a lamb beside his pot. One ear is black. Tamar calls her name and the rope goes taut. He says he paid for her yesterday."),
                {S.Young?TEXT("Demand her back in front of the camp. Risk being named."):TEXT("Fight for the lamb. Risk injury and a warrant."),
                 Tainted?TEXT("Buy her back. The cook wants nine coppers."):TEXT("Buy her back for eight coppers."),
                 TEXT("Wait for night and risk bringing her out."),
                 Tainted?TEXT("Buy Tamar another lamb for four coppers."):TEXT("Buy Tamar another lamb for three coppers.")},4};
        case 4:
            if(Ledger)return Note(TEXT("AVTALION'S SON"),TEXT("The last column"),
                Ledger==1?TEXT("Six fathers call out the correct amounts before the elders. Avtalion shuts the booth when he sees you. His son takes his bread to the far end of the quay."):
                Ledger==2?TEXT("Avtalion signs away every claim on the boat. His son stares at the folded receipt. 'All those evenings. Was this what you came for?'"):
                Ledger==3?TEXT("The false entries are gone. He unfolds a second sheet. 'There is a journey coming. If we speak to both families, no one has to die.' A fourth choice is open at the convoy."):
                TEXT("He puts the books away. Another father comes to the desk with his cap in his hands."));
            if(Visits<3)return {TEXT("AVTALION'S SON"),TEXT("The empty seat"),
                Visits==0?(Clerk?TEXT("'You were kind to me at the booth.' He moves his tablet to make room for your bowl."):TEXT("Nobody has taken the place beside him. 'You had little to say to me at the booth. Why sit here today?'")):
                Visits==1?TEXT("At dusk he has two figs on a leaf. 'I learned to count on those stone steps. Do you remember racing boats from the end of the jetty?'"):
                TEXT("He brings two scraps of papyrus. Each bears Hanan's mark. 'I copied the toll on both of them. My father charged it twice.'"),
                {Visits==0?TEXT("Eat beside him. Ask his name."):Visits==1?TEXT("Bring him supper the following evening."):TEXT("Read the two receipts together."),LaneText},2};
            if(Corrections)return {TEXT("AVTALION'S SON"),TEXT("The second copy"),
                Corrections==1?TEXT("On the second evening you compare the families' clay receipts with the ink. Miriam hears who has been sharing your table."):
                TEXT("On the third evening he brings a clean sheet. 'Father will know whose hand this is. Will you put your name beside mine?'"),
                {Corrections==1?TEXT("Spend a second evening checking the entries."):TEXT("Stay the third evening and sign together."),LaneText},2};
            return {TEXT("AVTALION'S SON"),TEXT("An extra line"),
                TEXT("'It is the same on six accounts.' Through the shutters you can see Hanan sitting at the end of the quay. The clerk slides the sheet into your hands."),
                {TEXT("Read the figures to the town elders."),Boat?TEXT("Demand a permanent release in exchange for silence."):TEXT("Demand the boat in exchange for silence."),
                 TEXT("Spend three evenings correcting the books together."),TEXT("Give the sheet back. Leave the debt alone.")},4};
        case 5:
            return {TEXT("THE QUAY"),TEXT("Work by the day"),
                Tainted?TEXT("The salters and the synagogue steward turn you away. A ferry master and the fishermen still have work."):
                S.Sabbath()?TEXT("The market stands empty. Simon has gone home. A night tide will be running after the Sabbath."):
                TEXT("Simon and Andrew have a berth. Miriam has a net on her knee and a salter from Magdala wants another pair of hands. Each crew pays once per day."),
                {TEXT("Crew for Simon and Andrew. Three coppers."),TEXT("Mend a net. Two coppers."),S.Traits.Learned()?TEXT("Check and pack fish in Magdala. Four coppers."):TEXT("Salt and pack fish in Magdala. Three coppers."),TEXT("Ask the builders and the ferry master.")},4};
        case 50:
            return {TEXT("THE LANDING"),TEXT("Beyond the market"),
                SoundRoof()?TEXT("The householder has given your name to another family. The centurion is still paying for stone and a boat across the lake needs a hand."):
                TEXT("The centurion needs stone for the synagogue. The ferry is loading. Roof work goes to builders with a sound roof to their name."),
                {TEXT("Carry basalt for the centurion. Five coppers."),TEXT("Take cargo across the lake. Three or five coppers."),
                 TEXT("Lay another roof with Natan. Four coppers."),TEXT("Go back to the fishermen.")},4};
        case 6:
            if(Boat)return Note(TEXT("HANAN"),TEXT("Our boat"),TEXT("Your father is already in the shallows with a brush. He runs a hand along the gunwale, feeling for cracks."));
            if(!CanPay(S))return Note(TEXT("THE CLERK"),TEXT("The boat fund"),TEXT("The clerk counts the purse and pushes it back. 'The full amount, or I cannot release the boat.' The quay has work. Avtalion's son is alone at supper."));
            return {TEXT("THE CLERK"),TEXT("A clean receipt"),
                TEXT("You have enough. The clerk holds up the release and waits for you to count the whole debt onto his table."),
                {TEXT("Pay the debt and take the boat home."),TEXT("Keep the money for now.")},2};
        case 7:
            if(!Tainted)return Note(TEXT("MIRIAM"),TEXT("The threshold"),TEXT("Miriam lifts the curtain. You can work in the market and at the synagogue again."));
            return {TEXT("MIRIAM"),TEXT("The threshold"),
                TEXT("'I heard who you sat with.' She sets a basin by the door. 'The market women have been here twice already.'"),
                {TEXT("Wash and wait until the next morning."),TEXT("Keep quiet and risk the gossip."),LaneText},3};
        default:break;
        }
        if(!JobBit(Scene))return {};
        if(DoneToday(S,Scene))return Note(TEXT("WAGES"),TEXT("The day's mark"),TEXT("The day's wage is in your purse. This crew will hire again tomorrow."));
        if(S.Sabbath())return Note(TEXT("THE QUAY"),TEXT("The Sabbath"),TEXT("The workers are at home. Come back after the Sabbath."));
        if(Barred(S,Scene))return Note(TEXT("THE STEWARD"),TEXT("A place at the gate"),TEXT("The steward asks you to wait until tomorrow before you come back."));
        if(Scene==56&&!SoundRoof())return Note(TEXT("THE BUILDER"),TEXT("No reference"),TEXT("The owner wants to see a roof you and Natan finished together. The house by the synagogue is the first one he asks about."));
        if((Scene==54 || Scene==56) && !S.Traits.Ready())
            return Note(TEXT("THE FOREMAN"),TEXT("A heavy load"),TEXT("Sit and eat first. Come back with at least 25 health and strength."));
        if(!S.Open()&&(Scene==53||Scene==54||Scene==56))return Note(TEXT("THE LANE"),TEXT("After hours"),TEXT("The shutters have gone up. Return during daylight."));
        switch(Scene)
        {
        case 51:return {TEXT("ANDREW"),TEXT("The far end"),TEXT("'Simon says the torn place is mended. Take the other end and we shall see if he's right.'"),{TEXT("Take a watch on the brothers' boat."),LaneText},2};
        case 52:return {TEXT("MIRIAM"),TEXT("A hole by the float"),TEXT("Miriam pulls the split ends apart. 'Pass me the twine. You can have the wage if you finish the other side.'"),{TEXT("Draw the two edges together and mend the tear."),LaneText},2};
        case 53:return {TEXT("THE SALTER"),TEXT("A cart to Magdala"),TEXT("The jars are ready. The salter marks the first with your thumbprint so he will know which batch to pay for."),{TEXT("Pack the fish and seal the jars."),LaneText},2};
        case 54:return {TEXT("THE MASON"),TEXT("Stone for the synagogue"),TEXT("'He is paying out of his own purse,' the mason says. A neighbor gives you a long look when the centurion nods to you."),{TEXT("Carry the stone and take the centurion's pay."),LaneText},2};
        case 55:return {TEXT("THE FERRY MASTER"),TEXT("One space left"),TEXT("Two merchants wait by the boat. One has wool and a receipt. The other offers you more and gives no name."),{TEXT("Carry the wool. Three coppers."),TEXT("Take the unnamed parcel. Five coppers and a warrant."),LaneText},3};
        default:return {TEXT("NATAN"),TEXT("Another winter"),TEXT("'Word travels.' He has already stacked the good timber. The householder offers you both a place at supper."),{TEXT("Lay the reeds and roll out the clay."),LaneText},2};
        }
    }

    int Resolve(FStory& S,int Scene,int N)
    {
        const int Count=Page(S,Scene).Count;
        if(N<1||N>Count)return -1;
        if(Count==1)return 0; // Result or unavailable activity. No transaction.
        switch(Scene)
        {
        case 1:
            if(!Beam)
            {
                if(N==4){Roof=4; S.Reputation(6,-1);}
                // If the owner recognizes you, he insists on inspecting
                // the swap. Natan is safe, but you lose the timber money.
                else Beam=N==3&&S.Wanted>=2?2:N;
                S.Advance(N==3?80:20);
            }
            else
            {
                const int Right[]={1,2,1};
                S.Advance(20);
                if(N!=Right[Layer])return 1;
                S.Practice.Gain(FExperience::Craft);
                if(++Layer==3)
                {
                    Roof=Beam;
                    S.Coins+=Beam==1?6:Beam==2?2:4;
                    S.Reputation(6,SoundRoof()?1:-1);
                }
            }
            return 1;
        case 2:
            if(Leper)
            {
                if(N==2)return 0;
                Clue=1; S.News|=1; S.Advance(20);S.Practice.Gain(FExperience::Insight);
                return 2;
            }
            if(N==2)
            {
                if(S.Bread>0)--S.Bread;
                else if(S.Coins>0)--S.Coins;
                else return -1;
            }
            Leper=N;
            if(N!=1)S.Practice.Gain(FExperience::Fellowship);
            if(Network()){S.Reputation(6,-1); S.Advance(45);}
            if(Leper==4){Unclean=1;ClearDay=S.DayAtSunset()+1;}
            return 2;
        case 3:
            if(!Search)
            {
                if(N==2)return 0;
                Search=1; S.Advance(Clue?15:60); S.Practice.Gain(FExperience::Insight); return 3;
            }
            if(N==2||N==4)
            {
                const int Price=(N==2?8:3)+int(IsUnclean(S));
                if(S.Coins<Price)return -1;
                S.Coins-=Price;
            }
            if(N==1)
            {
                if(!S.Young)S.Traits.Exert(S.Wanted?12:7,5);
                S.Advance(S.Wanted&&!S.Young?180:30);
                S.Wanted+=2; S.Reputation(3,-1);
            }
            if(N==3)
            {
                // The whole hour at the camp must fit before first light.
                if(S.Daylight() || (S.Minute<DawnMinute && S.Minute+60>DawnMinute))
                    S.AdvanceTo(SunsetMinute);
                if(S.Wanted>=2&&!Clue)
                {
                    Search=2; S.AdvanceTo(DawnMinute-30);
                    return 3;
                }
                S.Advance(60); S.Bread++;
            }
            Lamb=N;
            S.Practice.Gain(N==1?FExperience::Fellowship:N==3?FExperience::Insight:FExperience::Trade);
            Tamar+=N==4?-2:N==1?2:1;
            return 3;
        case 4:
            if(Visits<3)
            {
                if(N==2)return 0;
                if(Visits==1)S.AdvanceTo(SunsetMinute);
                else S.Advance(30);
                S.Practice.Gain(Visits==2?FExperience::Insight:FExperience::Fellowship);
                Visits+=!Visits&&Clerk?2:1;
                return 4;
            }
            if(Corrections||N==3)
            {
                if(N==2)return 0;
                // Commit each evening separately so an interrupted evening
                // cannot grant the convoy option before the signatures.
                if(Corrections || S.Period()!=12 || S.Minute+30>=Periods[13].Start)
                    S.AdvanceTo(SunsetMinute);
                S.Advance(S.Traits.Learned()?15:30);
                S.Practice.Gain(FExperience::Insight);
                if(++Corrections==3)
                {
                    Ledger=3;
                    S.Debt-=S.Debt/2;
                    S.Reputation(6,1);
                }
                return 4;
            }
            Ledger=N;
            if(N<3)S.Practice.Gain(N==1?FExperience::Insight:FExperience::Trade);
            if(N==1)
            {
                if(S.Debt>1)S.Debt-=S.Debt>3?3:S.Debt-1;
                S.Honor++; S.Reputation(6,-2);
            }
            if(N==2){Boat=1; S.Debt=0; S.Reputation(6,-1);}
            S.Advance(25);
            return 4;
        case 5:return N==4?50:50+N;
        case 50:return N==4?5:53+N;
        case 6:
            if(N==2)return 0;
            S.Coins-=S.Debt; S.Debt=0; Boat=1;
            S.Practice.Gain(FExperience::Trade);
            S.Advance(20);
            return 6;
        case 7:
            if(N==1)
            {
                S.AdvanceTo(DawnMinute+20); Unclean=0; return 7;
            }
            if(N==2&&!Gossip){Gossip=1;S.Reputation(2,-1);}
            return 0;
        default:
            if(N==Count)return 0;
            if(WorkedDay!=S.DayAtSunset()){WorkedDay=S.DayAtSunset();JobsDone=0;}
            JobsDone|=JobBit(Scene);
            {
                const int Wages[]={3,2,3,5,3,4};
                const FExperience::ESkill Skills[]={FExperience::Fellowship,FExperience::Craft,FExperience::Trade,
                    FExperience::Craft,FExperience::Trade,FExperience::Craft};
                S.Coins+=Wages[Scene-51];
                S.Practice.Gain(Skills[Scene-51],2);
                if(Scene!=53 && !S.Train())S.Traits.Exert(0,2);
                if(Scene==53 && S.Traits.Learned())++S.Coins;
                S.Jobs++;
                S.Advance(120);
                if(Scene==51)Crewing=1;
                if(Scene==54){Hauled=1; S.Reputation(4,1); S.Reputation(2,-1);}
                if(Scene==55&&N==2){S.Coins+=2; S.Wanted++;}
            }
            return WorkedDay==S.DayAtSunset()?Scene:0;
        }
    }
    const TCHAR* Echo(int K) const
    {
        switch(K)
        {
        case 0:
            if(Leper==4)return TEXT("You saw the Nazarene take your friend's hand. Now your friend is home, whistling the old tune without his shawl.");
            if(Leper==3)return TEXT("The girl with the jars came for you. You watched the Nazarene touch your old friend. He came home with you that night.");
            if(Leper==2)return TEXT("Your old friend's mother brought back a loaf. She says he came home well.");
            if(Leper==1)return TEXT("They say the Nazarene took a sick man's hand. You remember the silence at the milestone.");
            break;
        case 1:
            return Boat?TEXT("It is Hanan's boat under your feet again. His patch still holds where the mast meets the deck."):
                TEXT("You are sailing for wages. Hanan's boat still lies at the customs quay.");
        case 2:
            if(SoundRoof())return TEXT("Natan took one corner of a stranger's mat. 'Give us a hand,' he called. Four of you opened the roof you built.");
            if(Roof)return TEXT("You carried Natan with three friends. You opened the roof where he fell. He took his mat home on his own two feet.");
            if(Hauled)return TEXT("You recognize the officer. His silver paid for the synagogue stones you carried.");
            break;
        case 3:
            if(Friend())return TEXT("Avtalion's son asked you to walk with him the day Levi left the next booth. 'What could make a man leave the key?'");
            if(Ledger==1||Ledger==2)return TEXT("Levi left his booth in broad daylight. Avtalion's son stood beside you, silent, until the street was empty.");
            break;
        case 4:
            if(Crewing)return TEXT("Simon and Andrew, the brothers who used to hire you, are here handing out bread. Both have left their nets.");
            break;
        case 5:
            if(Hauled)return TEXT("You remember the mason who paid you to carry stone for the centurion. You search for his name among the eighteen.");
            break;
        case 8:
            if(Network())return TEXT("The friend who once slept beside the milestone opens his door to you. 'Stay as long as you need.'");
            break;
        case 10:
            if(OwnLamb())return TEXT("At the temple Tamar gives up the lamb she raised. She keeps her hand over the dark ear until the last moment.");
            if(Lamb==4)return TEXT("In Jerusalem Tamar hears a lamb bleat. She turns and searches the flock for one dark ear.");
            break;
        case 13:
            if(Tamar>0)return TEXT("You turn in the press of people and find Tamar a pace behind you. She has followed you all the way from the gate.");
            if(Tamar<0)return TEXT("Tamar stays close to Miriam. You call once but she does not turn.");
            break;
        }
        return TEXT("");
    }
};
