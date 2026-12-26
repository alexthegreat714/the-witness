// RANDOM EVENTS: what happens on the roads, in the towns and on the shore, whether or not he steps in.
// Each has its own day and its own hours. hp_way is what he did about it.
VAR hp_way = ""
VAR hp_wanted = false

=== hp_mud ===
// The shore road after rain. A pilgrim family's cart is in it to the axle.
~ hp_way = ""
"Push, I said. Not lean." #speaker:pilgrim #tone:red in the face
"I am pushing. The mud is pushing back." #speaker:wife #tone:dry
"You there! You've a back on you. Would you?" #speaker:pilgrim #tone:hopeful
+ ["Get the boy down off it first."]
    "Get the boy down off it first." #speaker:player #tone:practical
    "The boy! I knew it was heavier than yesterday." #speaker:wife #tone:laughing
    ~ hp_way = "help"
    -> DONE
+ ["Count me in."]
    "Count me in." #speaker:player #tone:easy
    ~ hp_way = "help"
    -> DONE
+ ["I'm expected somewhere."]
    "I'm expected somewhere." #speaker:player #tone:apologetic
    "So are we. Since the day before yesterday." #speaker:wife #tone:dry
    ~ hp_way = "no"
    -> DONE

=== hp_mud_out ===
"Out! Blessed be He who made dry ground on the third day." #speaker:pilgrim #tone:out of breath
"He might have put some of it here." #speaker:wife #tone:dry
"Take the figs. No, take them. We packed for nine, and there are three of us." #speaker:wife #tone:warm
+ ["Where are you going?"]
    "Where are you going?" #speaker:player #tone:curious
    "Up to Jerusalem. He vowed it when the boy had the fever." #speaker:wife #tone:quiet
    "And the boy got well. So here we are, in the mud." #speaker:pilgrim #tone:proud
    -> DONE
+ ["Go in peace. Keep to the stones."]
    "Go in peace. Keep to the stones." #speaker:player #tone:friendly
    "He says that now." #speaker:wife #tone:laughing
    -> DONE

=== hp_loads ===
// Antipas's men are looking into everybody's bags on the Magdala road.
~ hp_way = ""
{hp_wanted: -> hp_loads_known}
"You. Stand there. What's in the bag?" #speaker:soldier #tone:bored
+ ["See for yourself."]
    "See for yourself." #speaker:player #tone:easy
    "Bread. String. Is this a stone?" #speaker:soldier #tone:puzzled
    "I liked it." #speaker:player #tone:honest
    -> hp_loads_fee
+ ["By whose order?"]
    "By whose order?" #speaker:player #tone:level
    "The tetrarch's. The tax farmer's. And my feet's, which hurt." #speaker:soldier #tone:tired
    "The toll is on goods for sale. That's a man's dinner." #speaker:player #tone:careful
    {
    - good_name >= 1:
        "You're the fisherman's son, from Capernaum. I've heard of you. Go on, then." #speaker:soldier #tone:grudging
        ~ hp_way = "argued"
        -> DONE
    - else:
        "The law isn't standing out here in the sun. I am." #speaker:soldier #tone:flat
        -> hp_loads_fee
    }
+ [Run.]
    "Hey!" #speaker:soldier #tone:shouting
    ~ hp_way = "ran"
    -> DONE

= hp_loads_fee
{
- purse >= 1:
    "One issar, for the looking." #speaker:soldier #tone:yawning
    ~ hp_way = "fee"
- else:
    "And not one coin. I've searched beggars who did better." #speaker:soldier #tone:sorry for him
    ~ hp_way = "looked"
}
"Walk on. Slowly. It's been a long day." #speaker:soldier #tone:tired
-> DONE

=== hp_loads_known ===
// The same, when Antipas's men have his description.
~ hp_way = ""
"Wait. Turn around. That's him. That's the one they read out to us!" #speaker:soldier #tone:waking up
+ {purse >= 16} ["That was another man. And this is a denarius."]
    "That was another man. And this is a denarius." #speaker:player #tone:quiet
    "So it was. He had a different nose." #speaker:soldier #tone:thoughtful
    ~ hp_way = "paid"
    -> DONE
+ [Run.]
    "After him!" #speaker:soldier #tone:shouting
    ~ hp_way = "ran"
    -> DONE

=== hp_robbers ===
// The plain of Gennesaret, late in the day. Two men have a trader down on the road.
~ hp_way = ""
"Keep walking, friend. This is between him and us." #speaker:robber #tone:low, dangerous
"It's between them and my purse!" #speaker:trader #tone:frightened
+ ["Let him up."]
    "Let him up." #speaker:player #tone:cold
    "There are two of us." #speaker:robber #tone:amused
    "I can count. Let him up." #speaker:player #tone:steady
    ~ hp_way = "fight"
    -> DONE
+ {purse >= 8} ["Eight issar, and you both go home."]
    "Eight issar, and you both go home." #speaker:player #tone:even
    "Give it here. Quick, before I get proud." #speaker:robber #tone:ashamed
    ~ hp_way = "paid"
    -> DONE
+ ["I saw nothing."]
    "I saw nothing." #speaker:player #tone:looking away
    "I saw you see!" #speaker:trader #tone:despairing
    ~ hp_way = "no"
    -> DONE

=== hp_robbers_after ===
"Have they gone? Are you sure? Look again." #speaker:trader #tone:shaking
"They've gone." #speaker:player #tone:gentle
"Twenty years on this road. I used to sing on it." #speaker:trader #tone:low
{
- hp_way == "paid":
    "You gave them your own money? Here. That, and some over. What kind of man are you?" #speaker:trader #tone:bewildered
- else:
    "Here. Don't say no. I'm not brave enough to be generous twice." #speaker:trader #tone:pressing coins on him
}
+ ["Who were they?"]
    "Who were they?" #speaker:player #tone:quiet
    "Farmers, by their hands. Whoever goes hungry up there comes down to this road in the end." #speaker:trader #tone:tired
    -> DONE
+ ["Keep the lake on your left, and you'll be in Magdala by dark."]
    "Keep the lake on your left, and you'll be in Magdala by dark." #speaker:player #tone:friendly
    "And my hand on my purse." #speaker:trader #tone:wry
    -> DONE

=== hp_mile ===
// The Bethsaida road. A soldier has made an old man carry his pack.
~ hp_way = ""
"Pick it up, grandfather. The law says a mile, and that was ten steps." #speaker:soldier #tone:impatient
"My knees are older than your law, son." #speaker:oldman #tone:worn out
-> hp_mile_choose

= hp_mile_choose
+ ["Give it here. I'll carry it."]
    "Give it here. I'll carry it." #speaker:player #tone:quiet
    "Did anybody ask you?" #speaker:soldier #tone:suspicious
    "No." #speaker:player #tone:plain
    ~ hp_way = "carry"
    -> DONE
* ["Look at him. He's seventy."]
    "Look at him. He's seventy." #speaker:player #tone:angry
    "He was the one on the road. You're on it too, now I come to look." #speaker:soldier #tone:slow
    -> hp_mile_choose
+ [Walk on.]
    "Adonai sees you, boy. I only mention it." #speaker:oldman #tone:mild
    ~ hp_way = "no"
    -> DONE

=== hp_mile_walk ===
"Heavy? That's the hand mill. One man in eight has to carry the mill." #speaker:soldier #tone:conversational
"And the other seven?" #speaker:player #tone:out of breath
"Complain about the flour." #speaker:soldier #tone:deadpan
-> DONE

=== hp_mile_end ===
"There's your mile. Put it down." #speaker:soldier #tone:fair
+ ["I'll take it the next one, too."]
    "I'll take it the next one, too." #speaker:player #tone:simple
    "What for?" #speaker:soldier #tone:suspicious
    "Yours is the same road." #speaker:player #tone:shrugging
    ~ hp_way = "two"
    -> DONE
+ [Put it down.]
    "Good legs. If you ever get tired of being poor, we're hiring." #speaker:soldier #tone:amused
    ~ hp_way = "one"
    -> DONE

=== hp_mile_two ===
"Nobody has ever done that. I don't know what a man says to it." #speaker:soldier #tone:at a loss
"Is it a trick? No. Here. It's bread. It's only bread. Take it." #speaker:soldier #tone:awkward
"Next time I'll pick somebody meaner." #speaker:soldier #tone:almost smiling
-> DONE

=== hp_unpaid ===
// The farm road. A tax farmer's men have a farmer's donkey by the rope.
~ hp_way = ""
"That donkey is my plow. You can't take a man's plow." #speaker:farmer #tone:desperate
"It's a donkey. And it owes a denarius for the road it walked in on." #speaker:collector #tone:pleasant
-> hp_unpaid_choose

= hp_unpaid_choose
+ {purse >= 16} ["Here's your denarius."]
    "Here's your denarius." #speaker:player #tone:flat
    "And who are you?" #speaker:collector #tone:interested
    "Somebody with a denarius." #speaker:player #tone:flat
    "At the harvest. I'll bring it to your door. I swear it." #speaker:farmer #tone:overcome
    ~ hp_way = "paid"
    -> DONE
* ["Show him where it's written."]
    "Show him where it's written." #speaker:player #tone:calm
    "It's in my book." #speaker:collector #tone:careless
    "Then read it out. We'd all like to hear it." #speaker:player #tone:louder
    {
    - good_name >= 1:
        "Let me see. Eight issar. A quarter each hoof. I must have read it wrong." #speaker:collector #tone:looking at the people on the road
        "Eight! I have eight!" #speaker:farmer #tone:laughing with relief
        ~ hp_way = "half"
        -> DONE
    - else:
        "He can't read, you can't read, and I'm not your teacher." #speaker:collector #tone:bored
        -> hp_unpaid_choose
    }
+ [Stand aside.]
    "I'll remember who stood there." #speaker:farmer #tone:bitter
    ~ hp_way = "no"
    -> DONE

=== hp_lost ===
// Where the hill track leaves the shore road. A small boy, by himself.
~ hp_way = ""
"I'm not crying." #speaker:boy #tone:crying
"I can see that." #speaker:player #tone:grave
"I went after a hoopoe. It went up there, and then it was a different road." #speaker:boy #tone:sniffing
-> hp_lost_choose

= hp_lost_choose
* ["What does your mother look like?"]
    "What does your mother look like?" #speaker:player #tone:gentle
    "Like my mother." #speaker:boy #tone:certain
    -> hp_lost_choose
+ ["Come on. We'll find her."]
    "Come on. We'll find her." #speaker:player #tone:gentle
    "I'm not to go with people." #speaker:boy #tone:doubtful
    "Quite right. So walk behind me, and shout if I go wrong." #speaker:player #tone:serious
    ~ hp_way = "help"
    -> DONE
+ ["Stay here. Somebody will come."]
    "Stay here. Somebody will come." #speaker:player #tone:in a hurry
    "You came." #speaker:boy #tone:very small
    ~ hp_way = "no"
    -> DONE

=== hp_lost_mother ===
"Elon! Where were you? Where was he?" #speaker:mother #tone:frantic
"I found this man." #speaker:boy #tone:proud
"I looked away for one breath. One. Thank you." #speaker:mother #tone:shaking
+ ["He was following a king."]
    "He was following a king." #speaker:player #tone:solemn
    "With a crown. And feathers." #speaker:boy #tone:solemn
    -> DONE
+ ["He kept his head."]
    "He kept his head." #speaker:player #tone:kind
    "He'll keep it tied to my belt." #speaker:mother #tone:laughing, crying
    -> DONE

=== hp_turn ===
// The springs. A shepherd and a goatherd, and one trough.
~ hp_way = ""
"My sheep were here before the sun was." #speaker:shepherd #tone:shouting
"Your sheep were asleep before the sun was. So were you." #speaker:goatherd #tone:shouting
"You, fisherman. Who was first?" #speaker:shepherd #tone:sure of himself
+ ["The sheep were."]
    "The sheep were." #speaker:player #tone:offhand
    "He's your cousin!" #speaker:goatherd #tone:outraged
    "I never saw him in my life." #speaker:shepherd #tone:delighted
    ~ hp_way = "sheep"
    -> DONE
+ ["The goats were."]
    "The goats were." #speaker:player #tone:offhand
    "A man with eyes!" #speaker:goatherd #tone:delighted
    "A man with fish for brains!" #speaker:shepherd #tone:outraged
    ~ hp_way = "goats"
    -> DONE
+ ["Nobody drinks while you shout. Give me the jar."]
    "Nobody drinks while you shout. Give me the jar." #speaker:player #tone:short
    "What, for both?" #speaker:goatherd #tone:suspicious
    "Sheep on that side. Goats on this." #speaker:player #tone:short
    ~ hp_way = "both"
    -> DONE
+ [Leave them to it.]
    ~ hp_way = "no"
    -> DONE

=== hp_turn_after ===
"My father and his father fought over this water." #speaker:shepherd #tone:quieter now
"Who won?" #speaker:player #tone:curious
"The water did. It's still here." #speaker:goatherd #tone:dry
"Your goat has a bad foot, you know." #speaker:shepherd #tone:gruff
"I know. Would you look at it?" #speaker:goatherd #tone:gruff
-> DONE

=== hp_snake ===
// The shepherds' track. One man on the ground, and another who is no help.
~ hp_way = ""
"Don't move him! No, move him! I don't know!" #speaker:brother #tone:in a panic
"It was a viper. It was this long. Is my leg going black?" #speaker:man #tone:gray in the face
+ [Look at the bite.]
    "Two marks. How long ago?" #speaker:player #tone:kneeling
    "The sun was on that rock." #speaker:man #tone:faint
    "That's an hour. And no swelling. It bit you dry." #speaker:player #tone:slowly
    "It can do that?" #speaker:brother #tone:amazed
    ~ hp_way = "look"
    -> DONE
+ ["Give me your belt. We'll tie it off."]
    "Give me your belt. We'll tie it off." #speaker:player #tone:quick
    ~ hp_way = "bind"
    -> DONE
+ ["Say your prayers, then."]
    "Say your prayers, then." #speaker:player #tone:helpless
    "That isn't helping!" #speaker:brother #tone:shrill
    ~ hp_way = "no"
    -> DONE

=== hp_snake_after ===
"I can feel my foot. Is that good?" #speaker:man #tone:faint
"That's good." #speaker:player #tone:steady
"He screamed so loud that the snake ran." #speaker:brother #tone:weak with relief
"You ran before the snake did." #speaker:man #tone:getting better
"Go and see Yohana, in Capernaum, whatever happens. She'll want to look at it." #speaker:player #tone:firm
-> DONE

=== hp_short ===
// The market in Bethsaida. A crowd around one stall.
~ hp_way = ""
"She paid for a full measure, and her loaf came out like a button!" #speaker:buyer #tone:shouting
"Bread shrinks. Ask any baker." #speaker:merchant #tone:smooth
"So does my patience." #speaker:woman #tone:dangerous
+ ["Let me see that weight."]
    "Let me see that weight." #speaker:player #tone:mild
    "It's a weight. It weighs." #speaker:merchant #tone:less smooth
    ~ hp_way = "weigh"
    -> DONE
+ ["It's only flour."]
    "It's only flour." #speaker:player #tone:careless
    "Only flour, he says. Somebody else bakes for him." #speaker:woman #tone:withering
    ~ hp_way = "no"
    -> DONE

=== hp_short_weigh ===
"It's hollow. There's wax in the bottom of it." #speaker:player #whisper #tone:to himself
"Young man. Eight issar, and it's a good heavy stone." #speaker:merchant #whisper #tone:sweating
+ ["It's hollow. Look at it, all of you."]
    "It's hollow. Look at it, all of you." #speaker:player #tone:loud
    "Hollow!" #speaker:buyer #tone:triumphant
    "It was my father's! I'm as surprised as anybody!" #speaker:merchant #tone:backing away
    "Then your father owes me bread, too." #speaker:woman #tone:rolling up her sleeves
    ~ hp_way = "shown"
    -> DONE
+ ["Sixteen."]
    "Sixteen." #speaker:player #whisper #tone:cold
    "Sixteen. You'd have made a trader." #speaker:merchant #whisper #tone:bitter
    ~ hp_way = "bribed"
    -> DONE

=== hp_wedding ===
// Evening, by the well in Capernaum. Lamps, a drum, and everybody at once.
~ hp_way = ""
"Is that a long face? At a wedding? Somebody give that man a lamp!" #speaker:friend #tone:roaring
"I don't know anybody here." #speaker:player #tone:taken aback
"Neither does the bride! Come on!" #speaker:friend #tone:roaring
+ ["As far as the door."]
    "As far as the door." #speaker:player #tone:smiling
    "That's what the groom said." #speaker:friend #tone:delighted
    ~ hp_way = "go"
    -> DONE
+ ["I smell of fish."]
    "I smell of fish." #speaker:player #tone:embarrassed
    "So does the groom! Take the lamp!" #speaker:friend #tone:delighted
    ~ hp_way = "go"
    -> DONE
+ ["Not tonight. Joy to the house."]
    "Not tonight. Joy to the house." #speaker:player #tone:warm
    "And to yours!" #speaker:friend #tone:already moving on
    ~ hp_way = "no"
    -> DONE

=== hp_wedding_walk ===
"Open the door, for the bridegroom is late!" #speaker:friend #tone:singing
"He stopped for a lamp, and he stopped for a plate!" #speaker:sister #tone:singing
"That's my sister he's getting. He has a boat and no sense. She has the sense." #speaker:friend #tone:confiding
-> DONE

=== hp_wedding_feast ===
"You carried it the whole way, and it's still lit. Sit. Eat." #speaker:groom #tone:dazed with joy
+ ["May your house be full."]
    "May your house be full." #speaker:player #tone:warm
    "It's full now. I don't know half of them." #speaker:groom #tone:happy
    -> hp_wedding_last
+ ["What's it like?"]
    "What's it like?" #speaker:player #tone:curious
    "Like standing up in a boat." #speaker:groom #tone:honest
    -> hp_wedding_last

= hp_wedding_last
"And you? Are we coming to yours?" #speaker:sister #tone:teasing
{
- tamar_home:
    "Ask my sister. She has opinions." #speaker:player #tone:laughing
- else:
    "There's a sister I have to bring home first." #speaker:player #tone:quiet
    "Then we'll dance when she comes." #speaker:sister #tone:gentle
}
-> DONE

=== hp_fire ===
// Capernaum, after dark. An oil lamp has gone over into the straw.
~ hp_way = ""
"Water! The lamp went over! Water!" #speaker:woman #tone:screaming
+ ["Where are the jars?"]
    "Where are the jars?" #speaker:player #tone:already running
    "At the well! They're all at the well!" #speaker:woman #tone:screaming
    ~ hp_way = "help"
    -> DONE
+ [Keep out of it.]
    ~ hp_way = "no"
    -> DONE

=== hp_fire_out ===
"It's out. It's out. Sit down before you fall down." #speaker:neighbor #tone:coughing
"I turned around for one loaf of bread." #speaker:woman #tone:shaking
+ ["Nobody's hurt."]
    "Nobody's hurt." #speaker:player #tone:gentle
    "No. Nobody's hurt. Blessed be He, and blessed be whoever dug that well." #speaker:woman #tone:crying
    -> DONE
+ ["Hang the lamp higher."]
    "Hang the lamp higher." #speaker:player #tone:out of breath
    "I'll hang it on the moon." #speaker:woman #tone:shaking
    -> DONE

=== hp_bier ===
// The track to the tombs, late in the day. A bier on the ground, and three men where there should be four.
~ hp_way = ""
"We're one short. My uncle's knees have gone, and the sun won't wait." #speaker:mourner #tone:low
"It's our mother. She always said that she'd be late to it." #speaker:son #tone:hollow
+ ["I'll take a corner."]
    "I'll take a corner." #speaker:player #tone:quiet
    "You'd be unclean for seven days. You know that." #speaker:mourner #tone:fair
    "I know." #speaker:player #tone:quiet
    ~ hp_way = "help"
    -> DONE
+ ["I can't touch the dead. Not this week."]
    "I can't touch the dead. Not this week." #speaker:player #tone:sorry
    "No. Go in peace. Somebody will come." #speaker:son #tone:gentle
    ~ hp_way = "no"
    -> DONE

=== hp_bier_tomb ===
"She counted us at the door. Every night. All nine." #speaker:son #tone:low
"Gently, now. There." #speaker:mourner #tone:low
+ ["What was her name?"]
    "What was her name?" #speaker:player #tone:gentle
    "Yiskah. You're the first who's asked today." #speaker:son #tone:undone
    -> hp_bier_last
+ [Stand with them a while.]
    -> hp_bier_last

= hp_bier_last
"And yours?" #speaker:mourner #tone:quiet
"Yosef. Hanan's son, the fisherman." #speaker:player #tone:quiet
"Then there's a house that owes yours." #speaker:mourner #tone:quiet
-> DONE

=== hp_drowned ===
// Early morning, on the shore west of the town. A boy stands very still.
~ hp_way = ""
"I thought he was asleep." #speaker:boy #tone:very quiet
-> hp_drowned_choose

= hp_drowned_choose
* [Look at him.]
    "Two days in the water. A fisherman's hands. That's a Magdala knot in his belt." #speaker:player #whisper #tone:heavy
    -> hp_drowned_choose
+ ["Go and stand over there. I'll see to him."]
    "Go and stand over there. I'll see to him." #speaker:player #tone:gentle
    "You're going to touch him?" #speaker:boy #tone:afraid
    "Somebody has to." #speaker:player #tone:plain
    ~ hp_way = "tend"
    -> DONE
+ ["Run for the elders. I'll stay with him."]
    "Run for the elders. I'll stay with him." #speaker:player #tone:gentle
    "I'm fast." #speaker:boy #tone:glad to go
    ~ hp_way = "elders"
    -> DONE
+ [Take the purse from his belt.]
    "I saw that." #speaker:boy #tone:very quiet
    ~ hp_way = "purse"
    -> DONE

=== hp_drowned_after ===
{
- hp_way == "tend":
    "You've made yourself unclean, for a stranger." #speaker:elder #tone:not a reproach
    "He'd have gone out again with the wind." #speaker:player #tone:tired
- else:
    "The boy says that you stayed with him." #speaker:elder #tone:approving
}
"There's a woman in Magdala who has asked at every landing for two days. Now she can stop asking." #speaker:elder #tone:heavy
-> DONE

=== hp_fingers ===
// The market in Magdala.
~ hp_way = ""
"My purse! Stop that boy! Stop him!" #speaker:woman #tone:shrieking
-> DONE

=== hp_fingers_caught ===
"Let go! It's empty! There's a button in it!" #speaker:thief #tone:kicking
-> hp_fingers_choose

= hp_fingers_choose
* ["Who sent you?"]
    "Who sent you?" #speaker:player #tone:stern
    "My belly." #speaker:thief #tone:furious
    -> hp_fingers_choose
+ ["Give it here, and I never saw you."]
    "Give it here, and I never saw you." #speaker:player #tone:low
    "What do you want for it?" #speaker:thief #tone:disbelieving
    "Run." #speaker:player #tone:low
    ~ hp_way = "let"
    -> DONE
+ ["You can tell her yourself."]
    "You can tell her yourself." #speaker:player #tone:firm
    ~ hp_way = "brought"
    -> DONE

=== hp_fingers_woman ===
"That's it. One button and a fishhook. It was my mother's." #speaker:woman #tone:out of breath
{
- hp_way == "brought":
    "How old are you? You're all elbows. Can you carry water?" #speaker:woman #tone:looking him over
    "Who wants to know?" #speaker:thief #tone:wary
    "Somebody with soup." #speaker:woman #tone:gruff
- else:
    "And the thief?" #speaker:woman #tone:looking about
    "Too quick for me." #speaker:player #tone:innocent
    "Good. I'd have had to shout at somebody that thin." #speaker:woman #tone:gruff
}
-> DONE

=== hp_image ===
// The market in Tiberias. A painted goddess comes through it on a cart.
~ hp_way = ""
"Way! Way for the Fortune of the city!" #speaker:priest #tone:chanting
"Heads down, everybody. It's only good manners." #speaker:steward #tone:brisk
"Painted wood. Somebody carved it, and now they're afraid of it." #speaker:player #whisper #tone:uneasy
+ [Turn your back.]
    "That one! What's wrong with that one?" #speaker:steward #tone:sharp
    "He's a Jew. They do that. Walk on, my feet hurt." #speaker:priest #tone:weary
    ~ hp_way = "back"
    -> DONE
+ [Bow with the others.]
    "There. That didn't hurt." #speaker:steward #tone:satisfied
    "It did, though." #speaker:player #whisper #tone:ashamed
    ~ hp_way = "bowed"
    -> DONE
+ [Step into the colonnade until it has gone by.]
    "I stand here for it too. Every year. It's a good pillar." #speaker:woman #tone:dry
    ~ hp_way = "pillar"
    -> DONE

=== hp_drunk ===
// Tiberias at night. Two soldiers off duty.
~ hp_way = ""
"Halt! Who goes? You go. Who are you?" #speaker:soldier #tone:drunk, official
"It's a fish." #speaker:other #tone:drunk, certain
+ ["A fish, on his way home."]
    "A fish, on his way home." #speaker:player #tone:solemn
    "I told you! Pass, fish." #speaker:other #tone:triumphant
    ~ hp_way = "fish"
    -> DONE
+ {purse >= 2} ["Two issar, for the next jar."]
    "Two issar, for the next jar." #speaker:player #tone:friendly
    "This is the best man in Galilee." #speaker:soldier #tone:moved to tears
    ~ hp_way = "paid"
    -> DONE
+ ["Get out of the road."]
    "Get out of the road." #speaker:player #tone:cold
    "Say that again." #speaker:soldier #tone:much less drunk
    ~ hp_way = "fight"
    -> DONE

=== hp_drunk_after ===
"He hit you." #speaker:other #tone:sitting down
"I noticed that." #speaker:soldier #tone:lying down
-> DONE
