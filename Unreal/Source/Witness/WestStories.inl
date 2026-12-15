// Each set of three runs in order within its town. The routes themselves are independent.
// Copper *is* the payment here, so all nine jobs can be used to settle the family tally.
struct FTask
{
    const TCHAR *Speaker,*Prompt,*Title,*Body;
    FOption Reply[3];
    int Copper[3];
};
static const FTask Work[]={
    {TEXT("MIRIAM   /   SALT DEALER"),TEXT("Find the blue awning"),TEXT("The light measure"),
     TEXT("Miriam sets a sack on the scale. The iron weight is light. Twelve families have been paying for salt that never reached their vats. The owner offers a copper to keep the line moving."),
     {{TEXT("Weigh the sacks again in front of everyone."),TEXT("Miriam cuts a notch in the proper weight. She pays for the extra work."),6,2,1},
      {TEXT("Let the owner finish the morning's sales."),TEXT("The owner pays you twice. Miriam sweeps a line of salt between you."),3,1,-1},
      {TEXT("Carry the weight to a teacher for judgment."),TEXT("He asks for two witnesses. Miriam sends her son with you."),2,2,1}},{1,2,0}},
    {TEXT("EZRA   /   SALTER"),TEXT("Inspect the salting vats"),TEXT("A split in the rim"),
     TEXT("Brine has run out of the last jar. The driver wants to load it before the smell turns. Ezra's sister is waiting for the money to buy flour."),
     {{TEXT("Repack the fish in one of your sound jars."),TEXT("Ezra seals the replacement. The family keeps its place on tomorrow's cart."),6,1,1},
      {TEXT("Sell it locally at a discount tonight."),TEXT("A cook buys the fish while it is fresh. The waiting driver loses a load."),7,1,0},
      {TEXT("Insist the workshop pay for the broken jar."),TEXT("The workshop takes the loss. Its owner copies your name into the margin."),3,-1,1}},{1,2,0}},
    {TEXT("DAN   /   POTTER"),TEXT("Choose the shipment"),TEXT("A mark in wet clay"),
     TEXT("Dan can spare one cart. Two households have already paid in advance. He holds out three little seals and asks which one to press into the clay."),
     {{TEXT("Send provisions to the crews at Tiberias."),TEXT("Dan presses the shape of a column into the seal. The workers will know who sent it."),3,2,0},
      {TEXT("Send the jars uphill to Cana."),TEXT("The seal bears a grape leaf. Dan gives you a broken handle as a receipt."),6,2,0},
      {TEXT("Divide the load at the spring."),TEXT("The first driver grumbles. A second agrees to take half in exchange for a meal."),7,2,1}},{2,2,1}},
    {TEXT("HAGGAI   /   FOREMAN"),TEXT("Visit the scaffold"),TEXT("The seventh basket"),
     TEXT("Six names appear on a board beside seven baskets of broken stone. The youngest carrier points across the street. His mother has been working since dawn."),
     {{TEXT("Write the missing worker's name on the board."),TEXT("The boy carries the seventh basket to the clerk. The foreman gives you a half day's wages."),3,-1,1},
      {TEXT("Ask the whole crew to witness the count."),TEXT("Every carrier leaves a mark on the tally. The foreman rolls it tightly."),2,2,1},
      {TEXT("Carry the board as it stands."),TEXT("The foreman pays for speed. One empty basket stays behind."),3,2,-1}},{1,1,3}},
    {TEXT("LEAH   /   PAY CLERK"),TEXT("Take the count to the clerk"),TEXT("Under the red lintel"),
     TEXT("Leah has a purse for the crew and a separate purse for the overseer. The builder wants a clean account before sunset. A carrier waits behind you."),
     {{TEXT("Open the count where the carriers can see."),TEXT("Leah lays out the money on the table. The carrier stays to check every pile."),6,2,1},
      {TEXT("Keep the steward's private tally."),TEXT("A wax tablet disappears behind the lintel. You have work here if you return."),3,2,0},
      {TEXT("Ask the household to cover the shortfall."),TEXT("The payment comes from the house stores. The cook asks you to explain it."),3,-1,1}},{1,3,1}},
    {TEXT("DINAH   /   HOUSEHOLD RUNNER"),TEXT("Meet Joanna's courier"),TEXT("An unmarked parcel"),
     TEXT("Dinah sets a plain basket beside the provision stall. A woman in the steward's house has put food aside. Dinah needs someone who can carry it through the gate without boasting about the giver."),
     {{TEXT("Take it to the families on the hill road."),TEXT("Dinah ties the basket shut with a blue cord. Someone at Cana will recognize it."),5,2,1},
      {TEXT("Deliver it openly on the household's account."),TEXT("The gate clerk writes down the household name. The basket goes through."),3,2,0},
      {TEXT("Give it to the unpaid carriers here."),TEXT("The workers break the bread beside the painted wall. Dinah keeps the cord."),6,2,1}},{1,2,0}},
    {TEXT("ASAPH   /   VINTNER"),TEXT("Find the grape press"),TEXT("The cost of a feast"),
     TEXT("The press has been washed out. A family has ordered more wine than it can pay for. Asaph turns a broken cup in his hands and asks what he should charge."),
     {{TEXT("Offer a morning at the press against the debt."),TEXT("The vintner washes the last bowl with you. One line comes off the bill."),6,1,1},
      {TEXT("Bring the empty tally back to the family."),TEXT("Asaph follows you to the court. He wants a promise before he leaves."),3,1,0},
      {TEXT("Invite the neighbors to split the cost."),TEXT("Two growers take the bill between them. Asaph marks three small shares."),2,2,1}},{1,2,0}},
    {TEXT("THE HOST   /   WEDDING COURT"),TEXT("Look for six stone jars"),TEXT("The servants' account"),
     TEXT("A servant shows you six stone jars. His sleeves are wet. The steward is praising the wine, but no one in the courtyard can agree who brought it. A girl asks what you will tell the village."),
     {{TEXT("Ask the servants what they drew."),TEXT("A boy points from the water to the steward's cup. He never mentions a cart."),5,1,1},
      {TEXT("Repeat the steward's compliment alone."),TEXT("The host smiles. The servant turns the ladle over in his hand."),6,1,0},
      {TEXT("Say the family had put some aside."),TEXT("The story spreads faster than you can walk. The servants fall quiet when you pass."),3,1,-1}},{0,1,2}},
    {TEXT("TIRZAH   /   GROWER"),TEXT("Walk up to the vineyard"),TEXT("What travels home"),
     TEXT("A grower cuts the last bunch and sets it in your basket. Three travelers want to know what happened in the court. One already has a price for the story."),
     {{TEXT("Take the witnesses' words to the lake."),TEXT("You leave with two names and a question. At the fork you hear your own words behind you."),5,2,1},
      {TEXT("Stay to help the family clean the court."),TEXT("The benches are dry when you leave. A loaf for the road lies under your cloak."),6,1,1},
      {TEXT("Take payment for a story you cannot prove."),TEXT("Three coins buy a crowd. Later, someone else tells you the same story as fact."),3,1,-1}},{1,0,3}},
    {TEXT("A DRIVER   /   COAST ROAD"),TEXT("Meet the waiting driver"),TEXT("One wheel short"),
     TEXT("A driver is unloading jars while his son walks back for help. The sun is on the fish. He offers you the last place on the cart if you can spare a moment."),
     {{TEXT("Help carry the load to the shade."),TEXT("He gives you a copper and chalks a mark on the jars now safe in the shade."),6,1,1},
      {TEXT("Ask the travelers to split the load."),TEXT("The company agrees. A Samaritan driver takes the heaviest jar."),7,2,0},
      {TEXT("Pay for a porter out of the driver's purse."),TEXT("The work is finished quickly. The driver watches you count your share."),6,-1,-1}},{1,0,2}},
    {TEXT("A DRAWER OF WATER   /   CANA ROAD"),TEXT("Stop beside the spring"),TEXT("The last skin"),
     TEXT("A woman has one filled skin and a line of people waiting. A child is carrying an empty one uphill. You can lift a bucket or send someone on."),
     {{TEXT("Draw for everyone in turn."),TEXT("You leave with wet hands and a piece of bread for the climb."),5,1,1},
      {TEXT("Let the child go first."),TEXT("He accepts the skin with both hands. He waits for you at the bend."),2,1,1},
      {TEXT("Fill the merchant's jar for a fee."),TEXT("The merchant pays in full. The last family must wait for the next bucket."),6,1,-1}},{0,1,2}},
    {TEXT("THE MASON   /   RIDGE ROAD"),TEXT("Find the ridge shelter"),TEXT("A borrowed day"),
     TEXT("A mason from the city has been promised two days' pay for a single load. A second laborer turns up carrying the other end of the beam."),
     {{TEXT("Have both names written down."),TEXT("The mason signs first. The second man makes the same mark on the other side."),6,1,1},
      {TEXT("Let the mason settle the account."),TEXT("He counts out your fee and puts the rest away."),3,1,0},
      {TEXT("Find witnesses at the rest stop."),TEXT("Two shepherds remember the men setting off together."),2,2,1}},{1,2,0}},
    {TEXT("A PILGRIM   /   ORCHARD ROAD"),TEXT("Visit the orchard shelter"),TEXT("The grove keeper"),
     TEXT("A traveler from Sychar is waiting outside the grove. He has paid for a meal. The keeper says the bench is full, though there is a place beside you."),
     {{TEXT("Make room beside you."),TEXT("The traveler unfolds a cloth. You share figs all the way down the hill."),7,2,1},
      {TEXT("Ask the keeper to return his money."),TEXT("The traveler gets his coins back and chooses another road."),6,1,0},
      {TEXT("Trade your place for the rest of his figs."),TEXT("You eat alone under the trees. He stays on the bench until sundown."),7,-1,-1}},{0,1,2}}
};
struct FValley
{
    int Area=0, Done[13]={},Learned=0,Visited=0;
    template<class V> void Values(V Visit)
    {
        Visit(Area); for(int& D:Done)Visit(D);
        Visit(Learned); Visit(Visited);
    }
    bool Valid()const
    {
        if(Area<0||Area>7 || Learned<0 || Learned>1 || (Learned&&!Done[7]) || Visited<0 || Visited>127)return false;
        for(int I=0;I<13;I++)
            if(Done[I]<0||Done[I]>3 || (I<9 && I%3!=0 && Done[I] && !Done[I-1]))return false;
        return true;
    }
    int Next(int Place)const
    {
        if(Place<1||Place>7)return -1;
        if(Place>=4)return Done[Place+5]?-1:Place+5;
        for(int I=3*Place-3;I<3*Place;I++)if(!Done[I])return I;
        return -1;
    }
    int Count() const {int N=0;for(int D:Done)if(D)N++;return N;}
    bool Decide(FStory& S,int I,int N)
    {
        if(I<0||I>=13||N<1||N>3||Done[I]||Next(Area)!=I)return false;
        Done[I]=N; const auto& Task=Work[I];const auto& Reply=Task.Reply[N-1];
        S.Practice.Gain(FExperience::Western(I,N,I==7?!S.Testimony:!Learned),2);
        S.Reputation(Reply.Group,Reply.Delta);S.Honor+=Reply.Honor;S.Coins+=Task.Copper[N-1];S.Advance(15);
        if((I==8&&N==2)||(I==10&&N==1))S.Bread++;
        // A return visit must recall the version of the feast the player saw.
        if(I==7)Learned=S.Testimony?1:0;
        if(I==3&&Done[2]==1)S.Coins++;
        if(I==6&&Done[2]==2)S.Coins++;
        if(I==0||I==3||I==6)S.Jobs++;
        return true;
    }
};
