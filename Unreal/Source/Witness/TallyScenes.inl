// Included from namespace Banks after FStory. IDs are persisted in mission checkpoints.
// Keep response order stable. Branch costs and state changes belong to the story rules.
struct FTallyBeat
{
    const TCHAR *Title,*Speaker,*Body;
    const TCHAR* Pick[4];
    const TCHAR* Result[4];
    int Count;
};

static const FTallyBeat Tally[]={
    // II    The Booth
    {   // 0
        TEXT("Scales"),TEXT("HANAN   /   THE BOOTH"),
        TEXT("The last fish is still alive. Tamar runs her thumb down its side. \"Where are the scales?\" Father rinses his hands. \"We don't eat that one. The centurion's cook will.\""),
        {
            TEXT("Slip the catfish back into the lake."),
            TEXT("Keep it apart for the cook.")
        },
        {
            TEXT("It lies on its side a moment, then disappears between your ankles. Tamar wipes her wet thumb on you."),
            TEXT("Father moves his basket over to give you room. \"Use the other bowl.\"")
        },2
    },
    {   // 1
        TEXT("The first price"),TEXT("MIRIAM   /   MARKET"),
        TEXT("The basket leaves a red stripe across your shoulder. Mother rubs it with her thumb. \"Your father's gone to see about the boat. You set the price today. How much for a string?\""),
        {
            TEXT("Two coppers. Same as yesterday."),
            TEXT("Three. We were out all night."),
            TEXT("One. I want to sell out by noon.")
        },
        {
            TEXT("Mother sets two pebbles on the table. The basket beside yours goes out at the same price."),
            TEXT("Mother puts down three pebbles. \"You can tell them about the rain if they ask.\""),
            TEXT("Mother holds up a finger. The man at the next table looks at his own catch and sighs.")
        },3
    },
    {   // 2
        TEXT("A small pot"),TEXT("THE WIDOW   /   MARKET"),
        TEXT("The widow taps a string of small fish. \"These. My pot won't take the big ones.\" She puts a copper in your hand. There is a round green stain where she has held it all morning."),
        {
            TEXT("\"One copper will do.\" Take it."),
            TEXT("\"I need a full order. Two strings at least.\""),
            TEXT("Give her the string and return the coin.")
        },
        {
            TEXT("She counts the fish again before she goes, to be sure you haven't slipped one off the string."),
            TEXT("She cups her hand under yours for the coin. You see her again in the line for barley."),
            TEXT("\"Then give me your torn shirt,\" she says. \"I can still put a sleeve on straight.\"")
        },3
    },
    {   // 3
        TEXT("Before the brine turns"),TEXT("SALTERS' AGENT   /   MAGDALA"),
        TEXT("A man with salt up to his elbows looks under the gills. \"Good enough. I'll pay what you're asking. Unless you want a place at the vats. Then we can talk.\""),
        {
            TEXT("Take the price on the table."),
            TEXT("\"A copper now and work in Magdala.\""),
            TEXT("\"Four. You just told me how good they are.\"")
        },
        {
            TEXT("He counts out the price in front of Mother. \"I wish your father would let you do this every day.\""),
            TEXT("He gives you a coin. \"Ask for Ezra at the vats. Wear something you can throw away.\""),
            TEXT("He buys from the next table. Mother reaches past you to turn the fish out of the sun.")
        },3
    },
    {   // 4
        TEXT("The cook's purse"),TEXT("THE CENTURION'S COOK   /   MARKET"),
        TEXT("\"Three for a catfish. One for a mullet.\" The cook has a loaf tucked under his arm. \"My master pays for a synagogue and still I have to come all this way to buy his supper.\""),
        {
            TEXT("Sell the catfish if I have it. Otherwise, a mullet."),
            TEXT("Offer a mullet for the loaf."),
            TEXT("\"Tell your master to buy elsewhere.\"")
        },
        {
            TEXT("The money smells of onions. He asks for a little mint, too. Mother shrugs and gives him a whole handful."),
            TEXT("He tears the heel off first. \"My breakfast,\" he says. \"The rest is yours.\""),
            TEXT("He looks behind him at the stonemasons waiting to be paid. \"I'll tell him what you said.\"")
        },3
    },
    {   // 5
        TEXT("Two lines for one boat"),TEXT("AVTALION'S SON   /   CUSTOMS"),
        TEXT("The clerk takes the toll. On his tablet, Hanan's boat appears twice. You lean closer. A hand falls on the boy's shoulder. \"The next name, son,\" says Avtalion."),
        {
            TEXT("\"You still eat by yourself? Come sit with us.\""),
            TEXT("\"I hope he pays you well for this.\"")
        },
        {
            TEXT("He starts to say something. His father is still there. He folds a scrap of bread back into his sleeve."),
            TEXT("\"I eat at his table.\" He wipes the end of his pen. \"You eat at yours.\"")
        },2
    },
    {   // 6
        TEXT("The bread line"),TEXT("MIRIAM   /   THE BOOTH"),
        TEXT("Mother gives you the empty oil jar. At the oven a woman calls to the baker, \"My boy saw them on the road. Dositheos himself. They say one man got away in the storm.\""),
        {
            TEXT("Get bread and oil. Put any shortfall on our account.")
        },
        {
            TEXT("The baker fills the jar to the old scratch in its neck. Outside, a man on horseback is reading out a name.")
        },1
    },
    // III   Hide Him
    {   // 7
        TEXT("A voice at the well"),TEXT("DOSITHEOS   /   HIDE HIM"),
        TEXT("The captain repeats the name in Greek. Someone translates. \"A wounded man came ashore here last night.\" Mother takes the jar from you. \"I left Tamar alone with him.\""),
        {
            TEXT("Run home ahead of Mother."),
            TEXT("Stay beside Mother on the way home.")
        },
        {
            TEXT("Tamar has dragged a stool to the latch. \"He woke up,\" she says before you can ask."),
            TEXT("Every third step the jar knocks against her knee. By the time you reach the house, Tamar is at the door.")
        },2
    },
    {   // 8
        TEXT("Where can he go?"),TEXT("ELEAZAR   /   THE SHED"),
        TEXT("The stranger is awake. Eleazar kneels to hear him. \"He says he can walk.\" He tries to stand and takes half a shelf of jars down with him. From the street, someone calls for Father."),
        {
            TEXT("Clear a place by the barrels in the salting shed."),
            TEXT("Take him to the nets on the neighbor's boat."),
            TEXT("Ask Simon for a place on his roof.")
        },
        {
            TEXT("Mother puts her hand over the cracked mouths of the jars to keep them from rattling."),
            TEXT("Eleazar glances at the mooring beside ours. \"Andrew lent us that boat once. I hope he remembers.\""),
            TEXT("Simon's little boy comes down the outside stairs with a bowl. \"Father's up there. He's eating.\"")
        },3
    },
    {   // 9
        TEXT("Simon's breakfast"),TEXT("SIMON   /   THE ROOF"),
        TEXT("Simon takes a mouthful of olives and spits the stones in his hand. \"I have a wife. Her mother lives under this roof. What do I tell them when you bring a stranger up here?\""),
        {
            TEXT("\"Tell them Hanan's boy asked you for help.\""),
            TEXT("\"A copper for the trouble.\""),
            TEXT("\"Forget I asked.\" Go back to Eleazar.")
        },
        {
            TEXT("He studies your face. \"You'll tell her yourself.\" He calls down for another blanket."),
            TEXT("He weighs the offer in his palm. \"This pays for the washing,\" he says. \"The favor, you owe me.\""),
            TEXT("Simon nods. He is still standing at the top of the stairs when you look back.")
        },3
    },
    {   // 10
        TEXT("His weight"),TEXT("THE WOUNDED MAN   /   HIDE HIM"),
        TEXT("He can put one foot down. The other drags. \"I'm sorry,\" he says, over and over. He is about the age of your brother."),
        {
            TEXT("Ask Eleazar to take his other arm."),
            TEXT("\"Lean on me. I've got you.\"")
        },
        {
            TEXT("Your brother's hand closes around your wrist behind the man's back. For a moment you have the same stride."),
            TEXT("His fingers leave white marks in your shoulder. By the time you set him down you can't feel your hand.")
        },2
    },
    {   // 11
        TEXT("A small commotion"),TEXT("MIRIAM   /   THE LANE"),
        TEXT("Father is talking to the captain. A soldier has broken off from the group. Mother says your name once, very softly. Tamar is watching you."),
        {
            TEXT("Ask Tamar to cry out in the street."),
            TEXT("Offer the men the last of the fish."),
            TEXT("Get into a quarrel down the lane.")
        },
        {
            TEXT("You meant her to pretend. When she sees Father between the two men, she doesn't have to."),
            TEXT("A man takes the fish and asks, almost politely, if you have any bread to go with it."),
            TEXT("A pot falls. A dog starts barking. By evening three people will swear it was their pot.")
        },3
    },
    {   // 12
        TEXT("Your father's answer"),TEXT("DOSITHEOS   /   HIDE HIM"),
        TEXT("\"Your father says you saw nothing last night.\" Dositheos turns Hanan's weathered hands over, palm up. \"I should like to hear it from you.\""),
        {
            TEXT("\"Only a piece of timber. We left it there.\""),
            TEXT("Hold Father's gaze. Say nothing."),
            TEXT("\"You ought to ask at the house next door.\"")
        },
        {
            TEXT("Father looks straight ahead. \"That was what I told you,\" he says."),
            TEXT("The captain waits. You can hear your mother put the oil jar down inside the house."),
            TEXT("The door next door opens. A woman you have known all your life hears every word.")
        },3
    },
    // IV    Fish Baskets
    {   // 13
        TEXT("The borrowed halter"),TEXT("ELEAZAR   /   FISH BASKETS"),
        TEXT("Before dawn Eleazar brushes straw out of your hair. He has already saddled the donkey. \"I want you to meet a man at Arbel.\" Mother is at the door with two bundles of bread."),
        {
            TEXT("Take the halter and follow the shore road.")
        },
        {
            TEXT("The donkey stops to drink at every trickle. When the sun clears the lake, the cliffs are red.")
        },1
    },
    {   // 14
        TEXT("The cliff path"),TEXT("ELEAZAR   /   ARBEL"),
        TEXT("You leave the donkey with a boy at the foot of the cliffs. Halfway up you can see the roofs of Magdala. Eleazar points to a mouth of black rock above you. There is smoke inside."),
        {
            TEXT("Climb the last stretch to the cave.")
        },
        {
            TEXT("A man moves his cup so you can sit. He has your father's gray eyes and a stranger's smile.")
        },1
    },
    {   // 15
        TEXT("Why did you come?"),TEXT("MENAHEM   /   ARBEL"),
        TEXT("\"When Rome asks for a fish, Herod asks for two. Your father gives them three and thanks God he came home.\" Menahem pours you some wine. \"Does Hanan know you're here? Why did you come?\""),
        {
            TEXT("\"There's a debt on our boat. We need the money.\""),
            TEXT("\"I'm tired of asking leave to fish our own lake.\""),
            TEXT("\"My brother asked me. I came.\"")
        },
        {
            TEXT("\"So does every house on the lake.\" He pours a little more into your cup."),
            TEXT("\"Good.\" Menahem glances at Eleazar. \"Now I have two of you.\""),
            TEXT("For the first time since you sat down, your brother looks at you.")
        },3
    },
    {   // 16
        TEXT("The order at the caves"),TEXT("MENAHEM   /   ARBEL"),
        TEXT("The consignment is sealed. The order bears a mark like the rising moon. Menahem says, \"At the market they'll ask what the lake owes you. Say, 'A day's light.' Say it back to me.\""),
        {
            TEXT("\"A day's light.\" Choose the sheaf."),
            TEXT("\"A day's light.\" Choose the crescent."),
            TEXT("\"A day's light.\" Choose the column.")
        },
        {
            TEXT("The clerk turns the order round. The mark and the basket disagree."),
            TEXT("The two marks agree. The clerk ties off the order and calls for the boy with the donkey."),
            TEXT("The clerk frowns. \"That one's for the builders.\" He adds a note to the order.")
        },3
    },
    {   // 17
        TEXT("On the hill"),TEXT("THE ROAD TO TIBERIAS"),
        TEXT("Three crosses on the hill. A sandal lies in the dust. You have nearly passed the last man when he lifts his head. \"Water.\""),
        {
            TEXT("Stop and give him water."),
            TEXT("Walk on.")
        },
        {
            TEXT("He swallows once. A soldier on the other side of the road turns to look."),
            TEXT("The donkey catches up with you. The empty buckle on its halter taps against the ring.")
        },2
    },
    {   // 18
        TEXT("The queue"),TEXT("THE GATE   /   TIBERIAS"),
        TEXT("A guard takes the order from you. The donkey noses the back of his tunic. \"You've come a long way to sell fish to a town full of fishermen.\""),
        {
            TEXT("Offer a coin."),
            TEXT("\"We salt ours better.\" Keep up the sales talk."),
            TEXT("Turn back toward the fields."),
            TEXT("Appeal to the impatient crowd.")
        },
        {
            TEXT("His fingers close over yours for a moment. The man behind you starts to complain."),
            TEXT("He laughs. Then he calls the next man over to hear what you said."),
            TEXT("The donkey smells barley and pulls hard. You look back at the gate."),
            TEXT("An old woman calls out that her figs have aged a year since she got in line.")
        },4
    },
    {   // 19
        TEXT("A question at the stall"),TEXT("THE FISH MARKET   /   TIBERIAS"),
        TEXT("The man at the stall unties the string around a parcel. Without looking up, he asks, \"What does the lake owe you?\""),
        {
            TEXT("\"Three good fish.\""),
            TEXT("\"A day's light.\""),
            TEXT("\"One more night.\"")
        },
        {
            TEXT("The string parts. He turns his back on you to serve the next customer."),
            TEXT("He looks up at last. \"I knew your brother when he was smaller than you.\""),
            TEXT("\"Then I wish you good fishing.\" He holds out a hand for the next man's money.")
        },3
    },
    {   // 20
        TEXT("A name in the crowd"),TEXT("THE FISH MARKET   /   TIBERIAS"),
        TEXT("\"That one!\" A voice carries across the market. Two guards turn. A basket rolls down the steps and breaks against a post."),
        {
            TEXT("Run for the end of the street."),
            TEXT("Stay and answer for the load.")
        },
        {
            TEXT("Someone calls after you. You reach the corner with the taste of salt in your mouth."),
            TEXT("A man in a clean tunic asks you to repeat your father's name. He already knows your brother's.")
        },2
    },
    // V     Seizure
    {   // 21
        TEXT("The line comes loose"),TEXT("MIRIAM   /   SEIZURE"),
        TEXT("Mother meets you at the turn in the lane. She is barefoot. \"I sent Tamar for your brother. Go down to the landing. Quickly.\" You can see one end of the mooring line hanging in the water."),
        {
            TEXT("Go to Father at the landing.")
        },
        {
            TEXT("Two soldiers stand beside him. Avtalion has the tablet under his arm. Your father still has the oar in his hand.")
        },1
    },
    {   // 22
        TEXT("What we owe"),TEXT("AVTALION   /   THE LANDING"),
        TEXT("\"You had till sundown,\" Father says. \"I have till sundown,\" says Avtalion. \"You had till I came to collect.\" The men behind him start to ease the boat away."),
        {
            TEXT("\"Read us the account. All of it.\""),
            TEXT("Empty my purse into his hand."),
            TEXT("Stand between the men and the boat.")
        },
        {
            TEXT("Avtalion looks past you at the gathering crowd. \"At the gate,\" he says. \"Everyone can hear it there.\""),
            TEXT("He counts twice. \"That wouldn't buy you the oar.\" The coins fall back into your palm."),
            TEXT("The next thing you hear is Mother shouting. Your cheek is against the planks. A soldier is asking your name.")
        },3
    },
    {   // 23
        TEXT("My brother's hand"),TEXT("ELEAZAR   /   SEIZURE"),
        TEXT("Eleazar pushes through the crowd. You know that look. He had it the day a boy held Tamar's head under the water. This time you see the glint at his belt."),
        {
            TEXT("\"Look at me, Eleazar. Look at me.\" Stop him."),
            TEXT("Step aside and let him through."),
            TEXT("Stand with Eleazar against the men.")
        },
        {
            TEXT("He turns. His hands close on your shoulders instead. You feel him shaking long after the soldiers have gone."),
            TEXT("A soldier goes down. A woman screams your brother's name. Somewhere behind you a clerk repeats it."),
            TEXT("Someone stumbles and a soldier falls. The crowd scatters. You find your brother's sandal in the mud.")
        },3
    },
    {   // 24
        TEXT("Before the whole town"),TEXT("HANAN   /   THE GATE"),
        TEXT("They tow the boat stern first. At the gate Avtalion reads out every missed payment, even the little one from the winter Tamar was born. Hanan takes his cap off and waits for him to finish."),
        {
            TEXT("Walk home beside Father.")
        },
        {
            TEXT("Halfway home he passes you the oar. \"Tell your mother,\" he says, \"I remembered to bring this.\"")
        },1
    },
    {   // 25
        TEXT("The place by the door"),TEXT("TAMAR   /   THE FAMILY MEAL"),
        TEXT("\"I'll hire on with Simon,\" Father says. Eleazar laughs. \"I can bring it home tonight.\" Mother sets the bread down hard. \"I want both my sons at this table.\" Tamar asks, \"Are we poor now?\""),
        {
            TEXT("\"Father and I will earn it back.\""),
            TEXT("\"Mother's right. Nobody leaves tonight.\""),
            TEXT("\"It's ours. I'm with Eleazar.\""),
            TEXT("\"Come here, little lamb. I'm still here.\"")
        },
        {
            TEXT("Father breaks his bread in half and gives you the larger piece. \"You get up when I do, then.\""),
            TEXT("Mother passes the bowl to Eleazar. For a moment you think he will refuse it. He takes it."),
            TEXT("Your brother moves along the bench to make room. Father gets up to bar the door."),
            TEXT("Tamar rests her head in your lap. She falls asleep before the men have finished talking.")
        },4
    },
    {   // 26
        TEXT("Get the boat back"),TEXT("CAPERNAUM   /   MORNING"),
        TEXT("Simon has a place on his crew. The boy at the booth knows how the debt was counted. And your brother has left a piece of red thread on the oar, the kind the men at Arbel wear."),
        {
            TEXT("Take the oar down to the shore.")
        },
        {
            TEXT("A woman at the market says a man at the Jordan is calling people into the water. He wears a belt of leather.")
        },1
    },
    //       The Convoy
    {   // 27
        TEXT("The convoy"),TEXT("ELEAZAR   /   THE FIRST LOYALTY"),
        TEXT("\"Our debt goes south with the taxes tomorrow. Menahem means to burn the books.\" Eleazar sets a cup in front of you. \"If you want a place beside me, say so now.\""),
        {
            TEXT("Ride with Eleazar."),
            TEXT("Warn Avtalion."),
            TEXT("Stay home. Work off what we owe."),
            TEXT("Ask the clerk to send the convoy another way.")
        },
        {
            TEXT("The books burn. By noon the boat is home. Father takes the oar from your hands without looking at you."),
            TEXT("The convoy changes course. Your brother gets out by a hair. The family account is struck through."),
            TEXT("The convoy goes without you. That night Eleazar passes the house without coming in."),
            TEXT("Two parties wait on an empty road. Every man comes home. Your friend has to look away when you pass the booth.")
        },4
    },
    {   // 28
        TEXT("South to the river"),TEXT("THE JORDAN ROAD   /   ACT I"),
        TEXT("Dositheos has your brother's name. Mother has mended the hem of your tunic. At the last bend before the lake disappears, you turn to see if she is still at the gate. She is."),
        {
            TEXT("Take the road south.")
        },
        {
            TEXT("At the river, a crowd presses down the bank. A stranger slips off his sandals. He stands there, waiting his turn.")
        },1
    },
};
static_assert(sizeof(Tally)/sizeof(*Tally)==29);
