// What the town says outside the missions, from the storyboard's World Dialogue. A question can be asked of everyone, so the
// questions stay open. The game sets these:
VAR town_rep = 0
VAR is_wanted = false
// Whether Salome is one of the two being overheard.
VAR salome_near = false
// What he carries, and what the household has been given, both in issar (16 to the denarius).
VAR purse = 0
VAR pot = 0
// What a day's work or a night's fishing leaves him with, how many days he has worked, which day it is, and the work he has taken.
VAR fish = 0
VAR days_worked = 0
VAR good_name = 0
VAR day = 0
VAR job = ""
VAR errand = ""
// How many times he has stood with the town and heard the scroll read to the end.
VAR readings = 0

=== greet ===
{
- is_wanted: -> greet_wanted
- town_rep >= 1: -> greet_good
- town_rep <= -1: -> greet_bad
- else: -> greet_neutral
}

// On the Sabbath, on the afternoon before it, and on market days, in every town that keeps it.
=== greet_sabbath ===
{shuffle:
- "A peaceful Sabbath, {player_name}." #speaker:townsfolk #tone:warm, unhurried
- "Sabbath peace. Sit down somewhere. Nothing needs you today." #speaker:townsfolk #tone:kind, slow
- "Not one oven smoking. I like the smell of the town on this day." #speaker:townsfolk #tone:content
- "Come for the reading. Stand at the back if you want to." #speaker:townsfolk #tone:friendly
- "Peace on you, and on your house, and on the one who isn't in it." #speaker:townsfolk #tone:quiet, sincere
- "If it's work you want, ask me after sundown." #speaker:townsfolk #tone:amused
}
-> DONE

=== greet_eve ===
{shuffle:
- "Hurry home. The sun won't wait for you." #speaker:townsfolk #tone:brisk, friendly
- "Is there oil in your mother's lamps? Before sundown, tell her." #speaker:townsfolk #tone:helpful, hurried
- "Boats are staying in tonight. Even Nebat's." #speaker:townsfolk #tone:satisfied
- "I've two loaves in and one still to knead. Don't stop me." #speaker:townsfolk #tone:harried, good-natured
}
-> DONE

=== greet_market ===
{shuffle:
- "Watch your toes. Every farmer in the hills has come down." #speaker:townsfolk #tone:cheerful, jostled
- "Buy late, {player_name}. They won't want to carry it home again." #speaker:townsfolk #tone:sly, friendly
- "Two days a week I can't hear myself think." #speaker:townsfolk #tone:grumbling
- "The men from Chorazin are asking a denarius for that. A denarius!" #speaker:townsfolk #tone:outraged, passing
}
-> DONE

// The scroll, read to the town in the morning. Another part of it each week.
=== reading ===
{ (day / 7) % 6:
- 1: -> reading_hear
- 2: -> reading_cloak
- 3: -> reading_fast
- 4: -> reading_land
- 5: -> reading_scales
- else: -> reading_road
}

=== reading_hear ===
"Hear, Israel. Adonai is our God. Adonai is one." #speaker:townsfolk #tone:reading aloud, measured
"Love him with your whole heart, and your whole life, and everything you have." #speaker:townsfolk #tone:reading aloud, steady
"Say these words to your children. Say them at home and on the road, when you lie down and when you get up." #speaker:townsfolk #tone:reading aloud, slower
"Tie them on your hand. Write them on the posts of your door." #speaker:townsfolk #tone:closing the scroll, quiet
-> DONE

=== reading_cloak ===
"Do no wrong to a stranger, and do not crush him. You were strangers in Egypt." #speaker:townsfolk #tone:reading aloud, measured
"If you lend silver to one of my people who is poor, do not stand over him like a lender." #speaker:townsfolk #tone:reading aloud, looking up at the crowd
"If you take his cloak for the debt, give it back before the sun goes down. It is all he has to sleep in." #speaker:townsfolk #tone:reading aloud, firm
"When he cries out to me I will hear him, for I am kind." #speaker:townsfolk #tone:closing the scroll, quiet
-> DONE

=== reading_fast ===
"Is this the fast I want? A man bending his head down like a reed?" #speaker:townsfolk #tone:reading aloud, sharp
"This is the fast I want. Undo the ropes of the yoke. Let the crushed go free." #speaker:townsfolk #tone:reading aloud, rising
"Break your bread with the hungry, and bring the homeless into your house." #speaker:townsfolk #tone:reading aloud, steady
"Then you will call, and Adonai will answer. You will shout, and he will say, here I am." #speaker:townsfolk #tone:closing the scroll, moved
-> DONE

=== reading_land ===
"Make the fiftieth year holy. Cry freedom through the whole land, to everyone who lives in it." #speaker:townsfolk #tone:reading aloud, measured
"In that year each of you goes home to his own ground, and to his own family." #speaker:townsfolk #tone:reading aloud, slower
"If your brother grows poor and is sold, his kinsman may buy him back." #speaker:townsfolk #tone:reading aloud, not looking at anyone
"The land is not to be sold for ever. It is mine. You are guests in it." #speaker:townsfolk #tone:closing the scroll, quiet
-> DONE

=== reading_scales ===
"Hear this, you who walk over the poor, and ask when the Sabbath will be done so you can sell your wheat." #speaker:townsfolk #tone:reading aloud, sharp
"You make the measure small and the price great, and you lean on the scales." #speaker:townsfolk #tone:reading aloud, eyes on the page
"You buy the poor for silver, and the needy for a pair of sandals." #speaker:townsfolk #tone:reading aloud, his voice catching
"Let justice roll like water, and what is right like a river that never runs dry." #speaker:townsfolk #tone:closing the scroll, firm
-> DONE

=== reading_road ===
"Comfort my people, says your God. Speak to her heart, and tell her that her war is over." #speaker:townsfolk #tone:reading aloud, gentle
"A voice is calling. Clear a road in the desert for Adonai." #speaker:townsfolk #tone:reading aloud, rising
"Every valley will be lifted, every hill brought low, and the rough ground made level." #speaker:townsfolk #tone:reading aloud, steady
"Grass dries up and flowers fall. The word of our God stands." #speaker:townsfolk #tone:closing the scroll, quiet
-> DONE

=== greet_neutral ===
{shuffle:
- "Peace, {player_name}." #speaker:townsfolk #tone:friendly, passing
- "Sorry about your sister. That's a cruel thing." #speaker:townsfolk #tone:sympathetic, low
- "Any word on your father's boat?" #speaker:townsfolk #tone:curious, kind
- "Your father's a good man. He didn't deserve that." #speaker:townsfolk #tone:quiet, sincere
- "Shalom." #speaker:townsfolk #tone:polite, brief
}
-> DONE

=== greet_good ===
{shuffle:
- "There he is! Give your mother my greetings." #speaker:townsfolk #tone:warm, cheerful
- "Peace to you, {player_name}. Adonai keep your sister." #speaker:townsfolk #tone:warm, sincere
- "If you need a meal, our door's open. You hear me?" #speaker:townsfolk #tone:kind, insistent
- "Good lad. Your father raised you right." #speaker:townsfolk #tone:approving
}
-> DONE

=== greet_bad ===
{ eleazar_marked:
    {shuffle:
    - "That's the brother. The one with the knife." #speaker:townsfolk #tone:muttering, to someone else
    - -> greet_bad_general
    }
    -> DONE
}
-> greet_bad_general

=== greet_bad_general ===
{shuffle:
- "Keep walking." #speaker:townsfolk #tone:cold
- "Don't bring your trouble near my door." #speaker:townsfolk #tone:hostile, low
- "Hanan's boy. Shame." #speaker:townsfolk #tone:disapproving, shaking his head
- "Watch your purse. Hanan's family is desperate." #speaker:townsfolk #tone:snide, to a neighbor
}
-> DONE

=== greet_wanted ===
{
- town_rep >= 1:
    {shuffle:
    - "Soldiers were asking about you. Go! I didn't see you." #speaker:townsfolk #whisper #tone:urgent, frightened
    - "Get off the street, {player_name}. Now." #speaker:townsfolk #whisper #tone:urgent, protective
    }
- town_rep <= -1:
    {shuffle:
    - "Here! He's here! The one they're looking for!" #speaker:townsfolk #tone:shouting, pointing
    - "Soldiers! Over here!" #speaker:townsfolk #tone:yelling
    }
- else:
    {shuffle:
    - "I don't want trouble. Just go." #speaker:townsfolk #tone:nervous, backing away
    - "They're looking for you. Everyone knows it." #speaker:townsfolk #whisper #tone:uneasy
    }
}
-> DONE

// ---------------------------------------------------------------
// TALKING TO ANYONE
// The game diverts here when the player stops to talk to a townsperson.
// Every townsperson has a home, a routine and their own standing with the player; the game fills
// their own lines where it has them and falls back on these.
// ---------------------------------------------------------------

=== talk ===
{ town_rep <= -1:
    "What do you want?" #speaker:townsfolk #tone:guarded
- else:
    "{player_name}. What can I do for you?" #speaker:townsfolk #tone:friendly
}
-> talk_hub

= talk_hub
+ ["Any news?"]
    "Any news?" #speaker:player #tone:casual
    {shuffle:
    - "The tax men are counting sheaves before the barley's even cut." #speaker:townsfolk #tone:grumbling
    - {
      - act <= 2:
        "They say there's a prophet at the Jordan. My cousin went to hear him." #speaker:townsfolk #tone:curious
      - act <= 5:
        "Everyone's talking about the teacher from Nazareth. Nobody agrees on what he is." #speaker:townsfolk #tone:curious
      - else:
        "The teacher's people still meet in each other's houses. Even now." #speaker:townsfolk #tone:quiet
      }
    - "Half the street's going up to Jerusalem after the harvest." #speaker:townsfolk #tone:cheerful
    - "The centurion's synagogue is going up faster than anyone thought." #speaker:townsfolk #tone:impressed
    }
    -> talk_hub
+ ["How's your family?"]
    "How's your family?" #speaker:player #tone:polite
    { town_rep <= -1:
        "Well enough. No thanks to yours." #speaker:townsfolk #tone:cold
    - else:
        {shuffle:
        - "The little one has a cough. It'll pass, Adonai willing." #speaker:townsfolk #tone:worried, warm
        - "My son's courting. Heaven help the girl." #speaker:townsfolk #tone:laughing
        - "Fed and fighting. So, well." #speaker:townsfolk #tone:dry, fond
        }
    }
    -> talk_hub
+ ["Know anyone who needs work done?"]
    "Know anyone who needs work done?" #speaker:player #tone:hopeful
    {shuffle:
    - "The net-maker's always behind. Try him." #speaker:townsfolk #tone:helpful
    - "The foreman at the synagogue takes anyone with a back." #speaker:townsfolk #tone:helpful
    - "Ask at the harbor at dusk. Somebody's always a man short." #speaker:townsfolk #tone:helpful
    }
    -> talk_hub
+ ["Peace to you."]
    "Peace to you." #speaker:player #tone:warm
    { town_rep <= -1:
        "Mm." #speaker:townsfolk #tone:curt
    - else:
        "And to you." #speaker:townsfolk #tone:warm
    }
    -> DONE
+ [Walk on.]
    -> DONE

// ---------------------------------------------------------------
// OVERHEARD GOSSIP
// Two townsfolk talking. The game diverts here when the player walks near a pair.
// ---------------------------------------------------------------

=== gossip ===
{shuffle:
- -> gossip_harvest
- -> gossip_tamar
- -> gossip_thief
- -> gossip_prophet
- -> gossip_synagogue
- -> gossip_pilgrims
- -> gossip_eleazar
- { salome_near:
    -> gossip_salome
  - else:
    -> gossip_harvest
  }
- -> capernaum_news
}

=== gossip_harvest ===
"The tax men are counting barley sheaves before they're even cut." #speaker:townsman #tone:grumbling
"And next year they'll count the ones we haven't planted." #speaker:townswoman #tone:dry, bitter laugh
-> DONE

=== gossip_tamar ===
"Hanan's girl went into Avtalion's house." #speaker:townswoman #tone:low, sad
"For a debt of twenty, they say. Written as thirty-two." #speaker:townsman #tone:angry, quiet
"Hush. His men are everywhere." #speaker:townswoman #tone:nervous, glancing around
-> DONE

=== gossip_thief ===
{ ezra_alive:
    "They never found the thief from the booth." #speaker:townsman #tone:curious
    "The lake took him, I'd say." #speaker:townswoman #tone:shrugging
    "Or somebody's hiding him." #speaker:townsman #tone:sly
- else:
    "They took the thief from the booth to Tiberias in chains." #speaker:townsman #tone:grim
    "Poor fool. Nobody comes back from there." #speaker:townswoman #tone:quiet, pitying
}
-> DONE

=== gossip_prophet ===
{ act > 2: -> gossip_pilgrims }
"My cousin went down to the Jordan to hear the prophet." #speaker:townsman #tone:amazed
"And?" #speaker:townswoman #tone:skeptical
"He came back and paid back everything he owed. Everything!" #speaker:townsman #tone:still amazed
"Then send the prophet to Avtalion." #speaker:townswoman #tone:dry
-> DONE

=== gossip_synagogue ===
"A Gentile soldier building us a synagogue. What next?" #speaker:townsman #tone:uneasy
"He pays the haulers well. That's next." #speaker:townswoman #tone:practical
"Money from his hands is still money from his hands." #speaker:townsman #tone:stubborn
-> DONE

=== gossip_pilgrims ===
"Half the street's leaving for Jerusalem after the barley's in." #speaker:townswoman #tone:busy, cheerful
"Not me. Somebody has to mind the boats." #speaker:townsman #tone:grumpy
-> DONE

=== gossip_eleazar ===
{ eleazar_marked:
    "Hanan's eldest cut a soldier at the harbor. In front of everyone." #speaker:townsman #tone:shocked, hushed
    "That boy will end up on a cross." #speaker:townswoman #tone:grim, certain
- else:
    -> gossip_harvest
}
-> DONE

=== gossip_salome ===
{
- salome_story == "asleep":
    "Hanan's younger boy looked me in the eye and lied. Said his brother was asleep." #speaker:salome #tone:offended, relishing it
    "Why would he lie about that?" #speaker:townswoman #tone:curious
    "Why indeed." #speaker:salome #tone:knowing
- salome_story == "rude":
    "Hanan's boy told me to mind my own business. At the well!" #speaker:salome #tone:indignant
    "Young men today." #speaker:townswoman #tone:sighing
- else:
    -> gossip_pilgrims
}
-> DONE

// ---------------------------------------------------------------
// TRADERS
// The market and the shore. The game diverts here when the player opens a trade.
// ---------------------------------------------------------------

=== trade_greet ===
{
- town_rep <= -1:
    {shuffle:
    - "Coins first. Then we talk." #speaker:trader #tone:suspicious
    - "I'll sell to you. Don't touch anything." #speaker:trader #tone:cold
    }
- else:
    {shuffle:
    - "Figs from Gennesaret, sweet as honey! Look, look." #speaker:trader #tone:cheerful, selling
    - "What do you need? I've got it, or I'll get it." #speaker:trader #tone:brisk, friendly
    - "For you, a fair price. Mostly fair." #speaker:trader #tone:joking
    }
}
-> DONE

=== trade_ask ===
// The player asks the trader about his goods before buying.
+ ["Where's this from?"]
    "Where's this from?" #speaker:player #tone:curious
    {shuffle:
    - "Gennesaret. The best orchards on the lake." #speaker:trader #tone:proud
    - "Magdala. Salted this week, I swear it." #speaker:trader #tone:earnest
    - "A caravan from Damascus. Don't ask me how." #speaker:trader #tone:sly
    }
    -> trade_ask
+ ["Why is everything so dear this year?"]
    "Why is everything so dear this year?" #speaker:player #tone:frustrated
    "Ask the tax men. Ask the weather. Don't ask me, I only sell it." #speaker:trader #tone:weary
    -> trade_ask
+ [Get on with it.]
    -> DONE

=== trade_haggle_up ===
// The player asks for more when selling.
{shuffle:
- "More? For these? They're still flapping, I'll give you that." #speaker:trader #tone:amused, giving in
- "You're robbing me. Fine. Fine!" #speaker:trader #tone:mock outrage
}
-> DONE

=== trade_haggle_down ===
// The player asks for less when buying.
{shuffle:
- "That price would starve my children. Meet me halfway." #speaker:trader #tone:pleading, theatrical
- "Ha! No. But nice try." #speaker:trader #tone:laughing
}
-> DONE

=== trade_deal ===
{shuffle:
- "Done. Adonai bless the trade." #speaker:trader #tone:satisfied
- "Pleasure. Come back tomorrow." #speaker:trader #tone:friendly
}
-> DONE

=== trade_no_money ===
{shuffle:
- "I don't sell on promises, boy." #speaker:trader #tone:flat
- "Come back when your purse is heavier." #speaker:trader #tone:not unkind
}
-> DONE

=== trade_no_deal ===
{shuffle:
- "Then go. Someone else will buy." #speaker:trader #tone:annoyed
- "Your loss." #speaker:trader #tone:shrugging
}
-> DONE

// ---------------------------------------------------------------
// JOBS
// The game diverts to the job-giver's knot when the player asks for work.
// ---------------------------------------------------------------

=== job_crew ===
// A neighbor with a boat needs an extra pair of hands.
{ eleazar_marked && town_rep <= -1:
    "Not you. Not after what your brother did at the harbor." #speaker:nebat #tone:firm, uncomfortable
    -> DONE
}
"I'm a man short tonight. Half a share if you pull your weight." #speaker:nebat #tone:businesslike
-> job_crew_talk

= job_crew_talk
+ ["Where are you fishing tonight?"]
    "Where are you fishing tonight?" #speaker:player #tone:curious
    "Off the springs, like everyone else. If the wind holds." #speaker:nebat #tone:dry
    -> job_crew_talk
+ ["What happened to your man?"]
    "What happened to your man?" #speaker:player #tone:curious
    "Wedding in Cana. He'll be drunk till the Sabbath." #speaker:nebat #tone:sour, amused
    -> job_crew_talk
+ ["I'll pull my weight."]
    "I'll pull my weight." #speaker:player #tone:eager
    "Dusk, at my boat. Don't be late." #speaker:nebat #tone:approving
+ ["Not tonight."]
    "Not tonight." #speaker:player #tone:polite
    "Suit yourself." #speaker:nebat #tone:shrugging
- -> DONE

=== job_crew_paid ===
"Half a share, as promised. You earned it." #speaker:nebat #tone:tired, satisfied
-> DONE

=== job_nets ===
// Shallum the net-maker, Salome's husband, needs nets mended.
"Torn nets, a whole pile of them. Mend them and I'll pay by the net." #speaker:shallum #tone:weary, practical
-> job_nets_talk

= job_nets_talk
+ ["How do they all get torn?"]
    "How do they all get torn?" #speaker:player #tone:curious
    "Rocks, mostly. The basalt off the point eats nets. And fools who drag them over the gunwale." #speaker:shallum #tone:weary
    -> job_nets_talk
+ ["How much by the net?"]
    "How much by the net?" #speaker:player #tone:practical
    "Two issar a net. Three if it's a big tear and you do it right." #speaker:shallum #tone:businesslike
    -> job_nets_talk
+ ["Show me the pile."]
    "Show me the pile." #speaker:player #tone:ready
    "Fingers, not teeth. You're not a dog." #speaker:shallum #tone:dry humor
+ ["Maybe later."]
    "Maybe later." #speaker:player #tone:polite
    "They'll still be torn." #speaker:shallum #tone:resigned
- -> DONE

=== job_nets_paid ===
"Neat work. Your grandfather would be proud." #speaker:shallum #tone:approving
-> DONE

=== job_synagogue ===
// The synagogue building site. The foreman hires haulers for the centurion's money.
"Strong back? The centurion pays a full day for a full day's hauling." #speaker:asher #tone:loud, busy
-> job_synagogue_talk

= job_synagogue_talk
+ ["Why is a centurion building us a synagogue?"]
    "Why is a centurion building us a synagogue?" #speaker:player #tone:curious, wary
    "He says he loves this people. Paid for the stone himself. I don't ask a man why he's generous." #speaker:asher #tone:gruff
    -> job_synagogue_talk
+ ["When will it be finished?"]
    "When will it be finished?" #speaker:player #tone:curious
    "When the basalt stops being heavy. A few years." #speaker:asher #tone:dry
    -> job_synagogue_talk
+ ["I'll haul."]
    "I'll haul." #speaker:player #tone:determined
    "Basalt's heavy, boy. Lift with your legs." #speaker:asher #tone:gruff, helpful
+ ["Not for a Gentile's money."]
    "Not for a Gentile's money." #speaker:player #tone:stiff
    "His money builds Adonai's house. But please yourself." #speaker:asher #tone:unbothered
- -> DONE

=== job_synagogue_paid ===
"A denarius. A full day, a full day's pay." #speaker:asher #tone:fair, tired
-> DONE

=== job_cargo ===
// A boatman carries cargo across the lake. Some loads are honest and some aren't.
"Cargo to Hippos. Don't open the sacks and don't ask what's in them." #speaker:raddai #tone:low, flat
-> job_cargo_talk

= job_cargo_talk
+ ["Who's it for, in Hippos?"]
    "Who's it for, in Hippos?" #speaker:player #tone:careful
    "Someone who pays. Same as you." #speaker:raddai #tone:flat
    -> job_cargo_talk
+ ["How much?"]
    "How much?" #speaker:player #tone:practical
    "Two denarii. More than a day's hauling, for a night's rowing." #speaker:raddai #tone:short
    -> job_cargo_talk
+ ["I don't ask."]
    "I don't ask." #speaker:player #tone:even
    "Good. Leave at dark." #speaker:raddai #tone:short
+ ["What's in them?"]
    "What's in them?" #speaker:player #tone:suspicious
    "Grain. If anyone asks you, it's grain." #speaker:raddai #tone:cold, warning
+ ["Find someone else."]
    "Find someone else." #speaker:player #tone:firm
    "There's always someone else." #speaker:raddai #tone:indifferent
- -> DONE

=== job_cargo_paid ===
"Here. Forget my face." #speaker:raddai #tone:curt
-> DONE

// ---- the other towns ----

=== magdala_greet ===
{ is_wanted:
    {shuffle:
    - "Soldiers on the quay this morning. Asking about a Capernaum man." #speaker:townsfolk #whisper #tone:low, watching him
    - "Keep your head down. Dositheos's men are at the works." #speaker:townsfolk #whisper #tone:uneasy
    }
    -> DONE
}
{ town_rep <= -1:
    {shuffle:
    - "That's the Capernaum one. Watch your baskets." #speaker:townsfolk #tone:cold, to a neighbor
    - "Keep walking." #speaker:townsfolk #tone:hostile, low
    }
    -> DONE
}
{ town_rep >= 1:
    {shuffle:
    - "Peace, {player_name}! Back for the salting?" #speaker:townsfolk #tone:warm, passing
    - "{player_name}. Come and eat with us sometime." #speaker:townsfolk #tone:friendly
    }
    -> DONE
}
{shuffle:
- "Capernaum boat? You're late. The buyers took the best of it at dawn." #speaker:townsfolk #tone:brisk, passing
- "Mind the baskets!" #speaker:townsfolk #tone:shouting, hurrying by with a load
- "Peace. You smell of the lake. So do we all." #speaker:townsfolk #tone:friendly, wry
- "Shalom." #speaker:townsfolk #tone:polite, brief
- "Salt in your eyes yet? Give it an hour." #speaker:townsfolk #tone:amused
}
-> DONE

=== magdala_talk ===
{
- town_rep <= -1:
    "What do you want now?" #speaker:townsfolk #tone:cold
- town_rep >= 1:
    "{player_name}. What is it?" #speaker:townsfolk #tone:friendly
- else:
    "You're not from here. What is it?" #speaker:townsfolk #tone:busy, not unfriendly
}
-> magdala_talk_hub

= magdala_talk_hub
+ ["Any news?"]
    "Any news?" #speaker:player #tone:casual
    {shuffle:
    - "Prices on the quay are down again. The Tiberias buyers have the tetrarch behind them." #speaker:townsfolk #tone:grumbling
    - "A cart of jars went off to the coast yesterday. Salted fish for Rome. Rome!" #speaker:townsfolk #tone:proud
    - "The east wind's been blowing three days. Nobody sensible goes out in it." #speaker:townsfolk #tone:wary
    - "There's a man reading the Law in the synagogue who gets through a whole portion without stopping for breath." #speaker:townsfolk #tone:amused, admiring
    }
    -> magdala_talk_hub
+ ["What's this town like?"]
    "What's this town like?" #speaker:player #tone:curious
    "Fish comes in at one end and goes out in jars at the other. Everything in between smells of it." #speaker:townsfolk #tone:dry
    "We had a synagogue before Capernaum thought of one. Tell your people that." #speaker:townsfolk #tone:pleased with himself
    -> magdala_talk_hub
+ ["Know anyone who needs work done?"]
    "Know anyone who needs work done?" #speaker:player #tone:hopeful
    {shuffle:
    - "The salt works. Zabud takes anyone who can lift a basket. He'll work you to the bone." #speaker:townsfolk #tone:frank
    - "Hyrcanus is on the quay at dawn, buying. Bring him fish, not questions." #speaker:townsfolk #tone:helpful
    - "Old Jarib on the quay always has seams to pitch." #speaker:townsfolk #tone:helpful
    }
    -> magdala_talk_hub
+ ["Peace to you."]
    "Peace to you." #speaker:player #tone:warm
    { town_rep <= -1:
        "Mm." #speaker:townsfolk #tone:curt
    - else:
        "And you. Mind the gutters." #speaker:townsfolk #tone:friendly
    }
    -> DONE
+ [Walk on.]
    -> DONE

=== magdala_gossip ===
{shuffle:
- -> magdala_gossip_prices
- -> magdala_gossip_rome
- -> magdala_gossip_avner
- -> magdala_gossip_dan
- -> magdala_gossip_asa
- -> magdala_gossip_tower
- -> magdala_news
}

=== magdala_gossip_prices ===
"Hyrcanus paid four issars a basket today. Four!" #speaker:jether #tone:outraged
"And sold it on for eight. That's how a man gets a house by the synagogue." #speaker:hashum #tone:dry, wiping a cup
-> DONE

=== magdala_gossip_rome ===
"Shealtiel's jars go all the way to Rome, he says." #speaker:jashub #tone:impressed
"Then Rome can come and gut the fish." #speaker:shelesh #tone:tired, sour
-> DONE

=== magdala_gossip_avner ===
{
- ws_killed_informer:
    "They found Avner in the last shed by the water. Dead." #speaker:jether #tone:hushed
    "Adonai have mercy on Nympha and the little ones." #speaker:theodosia #tone:quiet, grieving
    "Avner owed half of Galilee. Could've been anyone." #speaker:jether #tone:low, uneasy
- ws_spared_avner:
    "Avner's gone. Took his knife and nothing else." #speaker:jether #tone:puzzled
    "And left Nympha to feed two girls on her own." #speaker:theodosia #tone:bitter
- else:
    "Avner hasn't been home in days. Sleeping in the sheds." #speaker:jether #tone:gossipy
    "Hiding from someone, if you ask me." #speaker:theodosia #tone:knowing
}
-> DONE

=== magdala_gossip_dan ===
{
- ps_way == "partner":
    "Dan buys for Hyrcanus now. Can you believe it?" #speaker:jether #tone:amazed
    "Two fish-sellers in one stall. One of them will drown the other." #speaker:hashum #tone:laughing
- ps_way == "run_off":
    "The new buyer's gone. Packed his scales and left." #speaker:jashub #tone:flat
    "Hyrcanus is happy. Hyrcanus is always happy when someone else goes hungry." #speaker:shelesh #tone:sour
- else:
    "There's a new buyer on the quay, Dan. Pays a quadrans over Hyrcanus." #speaker:jether #tone:interested
    "He won't last. Nobody outbids Hyrcanus for long." #speaker:hashum #tone:certain
}
-> DONE

=== magdala_gossip_asa ===
{ lw_asa_freed:
    "Zabud lost one of his boys. A grandmother came and took him home." #speaker:jashub #tone:amused
    "Good. That boy was too small for the baskets." #speaker:theodosia #tone:firm
- else:
    -> magdala_gossip_prices
}
-> DONE

=== magdala_gossip_tower ===
"My grandfather said the tower was here before the Greeks came." #speaker:hashum #tone:wistful
"Your grandfather said a great many things." #speaker:jether #tone:teasing
-> DONE

// ===============================================================
// TIBERIAS
// ===============================================================

=== tiberias_greet ===
{ is_wanted:
    {shuffle:
    - "They're stopping every Galilean at the gate today. Every one." #speaker:townsfolk #whisper #tone:nervous
    - "You'd do better on the hill road than the cardo, friend." #speaker:townsfolk #whisper #tone:low, meaningful
    }
    -> DONE
}
{ town_rep <= -1:
    {shuffle:
    - "Move along, Galilean." #speaker:townsfolk #tone:cold
    - "That one. Don't let him near the stalls." #speaker:townsfolk #tone:muttering, to someone else
    }
    -> DONE
}
{ town_rep >= 1:
    {shuffle:
    - "{player_name}. Peace to you." #speaker:townsfolk #tone:friendly, passing
    - "Good to see a face I know in this city." #speaker:townsfolk #tone:warm
    }
    -> DONE
}
{shuffle:
- "Out of the road! The steward's litter is coming through!" #speaker:townsfolk #tone:shouting
- "Fresh from the lake? The fish market's down by the shore." #speaker:townsfolk #tone:helpful, brisk
- "Peace." #speaker:townsfolk #tone:polite, brief
- "Mind the drains. They still haven't finished half of them." #speaker:townsfolk #tone:grumbling
- "Greetings, fisherman." #speaker:townsfolk #tone:Greek, offhand
}
-> DONE

=== tiberias_talk ===
{
- town_rep <= -1:
    "I've nothing to say to you." #speaker:townsfolk #tone:cold
- town_rep >= 1:
    "{player_name}. Walk with me, I've an errand for the palace." #speaker:townsfolk #tone:friendly, hurried
- else:
    "Yes? Be quick, I've an errand for the palace." #speaker:townsfolk #tone:hurried
}
-> tiberias_talk_hub

= tiberias_talk_hub
+ ["Any news?"]
    "Any news?" #speaker:player #tone:casual
    {shuffle:
    - "The tetrarch is back from Sepphoris. You can tell: the guards stand up straight." #speaker:townsfolk #tone:dry
    - "They've opened another row of shops on the cardo. Nobody to buy, but they've opened them." #speaker:townsfolk #tone:wry
    - "Another family ran off in the night. Back to their village. The magistrate is furious." #speaker:townsfolk #tone:low
    - "The bathhouse is finished at last. Hot water from the springs, right into the city." #speaker:townsfolk #tone:impressed
    }
    -> tiberias_talk_hub
+ ["Why do people say Jews won't live here?"]
    "Why do people say Jews won't live here?" #speaker:player #tone:careful
    "The graves. They built the city right over the old ones." #speaker:townsfolk #tone:quiet
    "My wife won't let the children dig in the yard. Who knows what they'd find." #speaker:townsfolk #tone:uneasy
    "The tetrarch gave us houses to come. Some of us had no choice in it." #speaker:townsfolk #tone:flat
    -> tiberias_talk_hub
+ ["Know anyone who needs work done?"]
    "Know anyone who needs work done?" #speaker:player #tone:hopeful
    {shuffle:
    - "The building sites take anyone. The tetrarch's always building." #speaker:townsfolk #tone:helpful
    - "Ziza the dyer needs hands at the vats. You'll go home blue." #speaker:townsfolk #tone:amused
    - "Onias at the docks pays by the load. Not well. But he pays." #speaker:townsfolk #tone:frank
    }
    -> tiberias_talk_hub
+ ["Peace to you."]
    "Peace to you." #speaker:player #tone:warm
    { town_rep <= -1:
        "Mm." #speaker:townsfolk #tone:curt
    - else:
        "And to you. Watch your purse on the cardo." #speaker:townsfolk #tone:friendly, warning
    }
    -> DONE
+ [Walk on.]
    -> DONE

=== tiberias_gossip ===
{shuffle:
- -> tiberias_gossip_graves
- -> tiberias_gossip_palace
- -> tiberias_gossip_gate
- -> tiberias_gossip_noa
- -> tiberias_gossip_dye
- -> tiberias_gossip_baths
- -> tiberias_news
}

=== tiberias_gossip_graves ===
"Nephthalim says he heard digging under his floor last night." #speaker:jeiel #tone:hushed
"Nephthalim hears things every night. Tell him to sleep on the roof." #speaker:rebekah #tone:impatient, but uneasy
-> DONE

=== tiberias_gossip_palace ===
"They say the palace has a horse made of bronze in the courtyard. Life-size." #speaker:machir #tone:amazed
"Painted animals on every wall, too. Good Jews shouldn't look." #speaker:gilead #tone:disapproving
"You've never been inside." #speaker:machir #tone:laughing
"Neither have you." #speaker:gilead #tone:stung
-> DONE

=== tiberias_gossip_gate ===
{ ws_failed:
    "They caught a Galilean at the gate with blades under his salted fish." #speaker:theudas #tone:low, excited
    "And the donkey too. They kept the donkey." #speaker:theophila #tone:dry
- else:
    "Sosias turned back three carts this morning. Three!" #speaker:theudas #tone:weary
    "He's looking for something. Or someone told him to look." #speaker:theophila #tone:knowing
}
-> DONE

=== tiberias_gossip_noa ===
{ gc_girl_out:
    "One of the palace kitchen girls ran off. Gone, in the middle of the day." #speaker:hazelelponi #tone:hushed
    "Good for her. That steward's a beast." #speaker:sheshan #tone:low, approving
- else:
    "The palace kitchen girl was in for fish again. Her wrist was bruised." #speaker:hazelelponi #tone:worried
    "Not our business, woman. Weigh the fish." #speaker:sheshan #tone:uncomfortable
}
-> DONE

=== tiberias_gossip_dye ===
"A whole bolt of purple went to the palace yesterday. Do you know what that costs?" #speaker:ziza #tone:proud
"More than your house." #speaker:prima #tone:dry
"More than your house too." #speaker:ziza #tone:laughing
-> DONE

=== tiberias_gossip_baths ===
"The new baths are open to anyone. Greek, Jew, settler, anyone." #speaker:elzabad #tone:proud
"And the anyone sits in the same water. No, thank you." #speaker:isidora #tone:firm
-> DONE

// ===============================================================
// BETHSAIDA
// ===============================================================

=== bethsaida_greet ===
{ is_wanted:
    {shuffle:
    - "Philip's men were at the landing asking for you. Don't stay long." #speaker:townsfolk #whisper #tone:low, urgent
    - "Philotas has your description at the toll post. Go round by the fields." #speaker:townsfolk #whisper #tone:worried
    }
    -> DONE
}
{
- town_rep <= -1:
    {shuffle:
    - "Row home, Capernaum." #speaker:townsfolk #tone:cold
    - "We don't need your kind of trouble up here." #speaker:townsfolk #tone:hostile, low
    }
- bh_way != "":
    {shuffle:
    - "{player_name}! Gaddi's friend. Peace to you!" #speaker:townsfolk #tone:warm, waving
    - "There's the Capernaum boy who rows like one of ours." #speaker:townsfolk #tone:teasing, friendly
    }
- town_rep >= 1:
    {shuffle:
    - "{player_name}! Come up for a cup!" #speaker:townsfolk #tone:warm, waving
    - "Peace, {player_name}." #speaker:townsfolk #tone:friendly
    }
- ns_threw_race:
    {shuffle:
    - "The Capernaum crew. You lost well, I'll give you that." #speaker:townsfolk #tone:friendly, knowing
    - "Peace, Capernaum." #speaker:townsfolk #tone:easy
    }
- else:
    {shuffle:
    - "Capernaum, is it? Paid the toll, I hope." #speaker:townsfolk #tone:teasing
    - "Peace. Mind the mud on the landing road." #speaker:townsfolk #tone:friendly
    - "Shalom." #speaker:townsfolk #tone:polite, brief
    - "You row over or walk round? Walking round's for old men." #speaker:townsfolk #tone:amused
    }
}
-> DONE

=== bethsaida_talk ===
{
- town_rep <= -1:
    "What?" #speaker:townsfolk #tone:curt
- town_rep >= 1:
    "{player_name}! Sit, sit. What is it?" #speaker:townsfolk #tone:warm
- else:
    "Peace. What brings Capernaum up the hill?" #speaker:townsfolk #tone:friendly
}
-> bethsaida_talk_hub

= bethsaida_talk_hub
+ ["Any news?"]
    "Any news?" #speaker:player #tone:casual
    {shuffle:
    - "The masons are still at the temple up top. For the emperor's mother, they say. In Bethsaida!" #speaker:townsfolk #tone:bewildered
    - "Philip came through last month with his judges. He sits in the road and hears anyone who stops him." #speaker:townsfolk #tone:approving
    - {
      - act <= 2:
        "My brother walked down to the Jordan to hear the prophet. Came back and gave his second cloak away." #speaker:townsfolk #tone:amazed
      - act <= 5:
        "Philip the fisherman's out on the roads with the Nazareth teacher. His father still sets a place for him." #speaker:townsfolk #tone:fond
      - else:
        "Philip sends word from Jerusalem now and then. He's well, he says." #speaker:townsfolk #tone:warm
      }
    - "The vines look good this year. If the hail stays away." #speaker:townsfolk #tone:hopeful
    }
    -> bethsaida_talk_hub
+ ["What's it like, living under Philip?"]
    "What's it like, living under Philip?" #speaker:player #tone:curious
    "Quieter than living under his brother. He leaves us be, mostly." #speaker:townsfolk #tone:measured
    "The toll's the toll. Every side of the water has one." #speaker:townsfolk #tone:shrugging
    -> bethsaida_talk_hub
+ ["Know anyone who needs work done?"]
    "Know anyone who needs work done?" #speaker:player #tone:hopeful
    {shuffle:
    - "Gaham needs feet for the winepress at harvest. Clean feet." #speaker:townsfolk #tone:amused
    - "The drying yards at the landing always want hands at dawn." #speaker:townsfolk #tone:helpful
    - "Zabbai the net-maker is always behind. Like every net-maker on the lake." #speaker:townsfolk #tone:dry
    }
    -> bethsaida_talk_hub
+ ["Peace to you."]
    "Peace to you." #speaker:player #tone:warm
    { town_rep <= -1:
        "Mm." #speaker:townsfolk #tone:curt
    - else:
        "And to you. Tell Capernaum we're still faster." #speaker:townsfolk #tone:grinning
    }
    -> DONE
+ [Walk on.]
    -> DONE

=== bethsaida_gossip ===
{shuffle:
- -> bethsaida_gossip_race
- -> bethsaida_gossip_temple
- -> bethsaida_gossip_nets
- -> bethsaida_gossip_hanameel
- -> bethsaida_gossip_toll
- -> bethsaida_news
}

=== bethsaida_gossip_race ===
{
- ns_threw_race:
    "Gaddi says the Capernaum boy let us win the springs." #speaker:jamlech #tone:low, doubtful
    "Gaddi says a lot of things. We won. Leave it." #speaker:lucilla #tone:firm
- else:
    "We'll take the springs back next year. Gaddi's sure of it." #speaker:jamlech #tone:determined
    "Gaddi's always sure." #speaker:lucilla #tone:fond, dry
}
-> DONE

=== bethsaida_gossip_temple ===
"A temple for a Roman woman, on our hill." #speaker:zebina #tone:troubled
"Philip pays the masons in good silver, and nobody asks us to bow to it." #speaker:sabbatis #tone:practical
"Not yet." #speaker:zebina #tone:quiet
-> DONE

=== bethsaida_gossip_nets ===
{
- fk_ending == "exposed":
    "Half the nets on Shimshai's pile were stolen. Nahor found his own float on one!" #speaker:zabbai #tone:angry
    "And Shimshai swearing on his mother he paid good money." #speaker:bathshua #tone:scornful
- fk_ending != "":
    "Shimshai had a Capernaum man in his store, asking after nets." #speaker:zabbai #tone:curious
    "Shimshai always has someone in his store asking after nets." #speaker:bathshua #tone:dry
- else:
    "Shimshai's selling nets cheaper than I can make them." #speaker:zabbai #tone:suspicious
    "Then where's he getting them?" #speaker:bathshua #tone:pointed
}
-> DONE

=== bethsaida_gossip_hanameel ===
"How is Hanameel?" #speaker:kassia #tone:concerned
"Worse. Gaddi rows for the whole house now, and Rhoda's worn to a thread." #speaker:ethni #tone:heavy
"I'll send bread over." #speaker:kassia #tone:resolved
-> DONE

=== bethsaida_gossip_toll ===
{
- bh_way == "sprung":
    "Philotas lost a prisoner out of his pen, they say. Out from under his nose." #speaker:jamlech #tone:delighted
    "Don't laugh where the toll men can hear you." #speaker:lucilla #tone:warning, smiling
- else:
    "Philotas charged my cousin a quadrans to cross. For himself! Not the boat, himself!" #speaker:jamlech #tone:indignant
    "A man's a cargo too, to a toll man." #speaker:lucilla #tone:dry
}
-> DONE

// ===============================================================
// HIPPOS
// The Greek city. Most voices here are Greek; the Jewish lane is its own small world.
// ===============================================================

=== hippos_greet ===
{ is_wanted:
    {shuffle:
    - "The watch has your name, Jew. Go back down the hill." #speaker:townsfolk #tone:Greek, low
    - "The watch was in the lane asking for a Galilean. Go, quickly." #speaker:townsfolk #whisper #tone:quiet, frightened
    }
    -> DONE
}
{ town_rep <= -1:
    {shuffle:
    - "The Jew who makes trouble. Keep walking." #speaker:townsfolk #tone:Greek, cold
    - "Not in my doorway, Galilean." #speaker:townsfolk #tone:Greek, hostile
    }
    -> DONE
}
{ town_rep >= 1:
    {shuffle:
    - "{player_name}, isn't it? Greetings." #speaker:townsfolk #tone:Greek, polite
    - "Peace, {player_name}. Come and eat with us in the lane." #speaker:townsfolk #tone:quiet, kind
    }
    -> DONE
}
{ wir_way != "":
    {shuffle:
    - "That's the Jew who took the boy out of the gymnasium." #speaker:townsfolk #tone:Greek, muttering
    - "By the gods, it's him again." #speaker:townsfolk #tone:Greek, half amused
    }
    -> DONE
}
{shuffle:
- "Lost, fisherman? The road down to the lake is that way." #speaker:townsfolk #tone:Greek, condescending
- "Pork, fresh off the spit! Oh. Not for you, I suppose." #speaker:townsfolk #tone:Greek, mocking
- "Greetings." #speaker:townsfolk #tone:Greek, cool
- "Peace, brother. You'll want the Jewish lane, by the west end." #speaker:townsfolk #tone:quiet, kind
}
-> DONE

=== hippos_talk ===
{
- town_rep <= -1:
    "You. What now?" #speaker:townsfolk #tone:Greek, cold
- town_rep >= 1:
    "{player_name}. What can I do for you?" #speaker:townsfolk #tone:Greek, polite
- else:
    "Yes? Speak Greek, if you can manage it." #speaker:townsfolk #tone:Greek, impatient
}
-> hippos_talk_hub

= hippos_talk_hub
+ ["Any news?"]
    "Any news?" #speaker:player #tone:casual
    {shuffle:
    - "The cisterns are low. The water sellers are richer than the councillors this summer." #speaker:townsfolk #tone:Greek, sour
    - "A caravan in from Damascus last night. Silk, they say, and Syrian guards who drink like fish." #speaker:townsfolk #tone:Greek, gossipy
    - "The games are next month. Kleon's betting on himself again." #speaker:townsfolk #tone:Greek, amused
    - "The sculptor finished the new statue at the temple gate. Apollo, with a better nose than the last one." #speaker:townsfolk #tone:Greek, approving
    }
    -> hippos_talk_hub
+ ["Why does everyone look at me like that?"]
    "Why does everyone look at me like that?" #speaker:player #tone:uncomfortable
    "You don't eat what we eat, you don't bathe where we bathe, and you think our gods are stones. Why wouldn't they look?" #speaker:townsfolk #tone:Greek, blunt
    "Your money's as good as anyone's, though. Remember that and you'll do fine." #speaker:townsfolk #tone:Greek, practical
    -> hippos_talk_hub
+ ["Know anyone who needs work done?"]
    "Know anyone who needs work done?" #speaker:player #tone:hopeful
    {shuffle:
    - "The porters on the west path. Chares will hire you if your back holds." #speaker:townsfolk #tone:Greek, helpful
    - "Abgar at the caravan inn needs hands when the camels come in." #speaker:townsfolk #tone:Greek, offhand
    - "Mnason the potter takes anyone who won't drop things." #speaker:townsfolk #tone:Greek, dry
    }
    -> hippos_talk_hub
+ ["Peace to you."]
    "Peace to you." #speaker:player #tone:polite
    { town_rep <= -1:
        "Hm." #speaker:townsfolk #tone:Greek, curt
    - else:
        "And to you, Jew. Mind the steps on the way down." #speaker:townsfolk #tone:Greek, not quite unkind
    }
    -> DONE
+ [Walk on.]
    -> DONE

=== hippos_gossip ===
{shuffle:
- -> hippos_gossip_kleon
- -> hippos_gossip_water
- -> hippos_gossip_jews
- -> hippos_gossip_caravan
- -> hippos_gossip_lane
- -> hippos_news
}

=== hippos_gossip_kleon ===
{
- wir_way == "dice":
    "Kleon lost twelve denarii to a Jew. At bones! A Jew!" #speaker:polemon #tone:Greek, gleeful
    "Don't say that where he can hear you." #speaker:nysa #tone:Greek, giggling
- wir_way != "":
    "Some Galilean walked into the gymnasium and walked out with Bani. Just like that." #speaker:polemon #tone:Greek, indignant
    "Kleon was furious. By the gods, it was wonderful." #speaker:nysa #tone:Greek, delighted
- else:
    "Kleon's got that Jewish boy owing him again." #speaker:polemon #tone:Greek, bored
    "Kleon always has someone owing him." #speaker:nysa #tone:Greek, dismissive
}
-> DONE

=== hippos_gossip_water ===
"Lampon wants two issars a jar now. Two!" #speaker:sosibios #tone:Greek, outraged
"Then drink wine. You do anyway." #speaker:ianthe #tone:Greek, dry
-> DONE

=== hippos_gossip_jews ===
"The Jews in the lane won't buy from my stall." #speaker:sosibios #tone:Greek, offended
"You sell pork, Sosibios." #speaker:ianthe #tone:Greek, patient
"Only some of the time!" #speaker:sosibios #tone:Greek, wounded
-> DONE

=== hippos_gossip_caravan ===
"Abgar says the Damascus caravan paid in Tyrian silver. All of it." #speaker:taimu #tone:impressed
"Abgar says that about every caravan. Fetch the water." #speaker:nanaia #tone:brisk
-> DONE

=== hippos_gossip_lane ===
{ wir_way == "":
    "Another Galilean in the agora today. They come up to stare at the statues." #speaker:hezekiel #tone:wry
    "Let them stare. Better than staring at us." #speaker:sabbataia #tone:tired
- else:
    "Bani's father came all the way from Capernaum, they say. Or sent someone." #speaker:hezekiel #tone:interested
    "Adonai bless whoever brought that boy home. This city eats boys like him." #speaker:sabbataia #tone:sincere
}
-> DONE

// ===============================================================
// CHORAZIN
// ===============================================================

=== chorazin_greet ===
{ is_wanted:
    "Lysias was asking about Capernaum faces this morning. He'll sell anyone." #speaker:townsfolk #whisper #tone:low, warning
    -> DONE
}
{ town_rep <= -1:
    {shuffle:
    - "Not you. Go back to the lake." #speaker:townsfolk #tone:cold
    - "Keep walking, fisherman." #speaker:townsfolk #tone:hostile, low
    }
    -> DONE
}
{ town_rep >= 1:
    {shuffle:
    - "{player_name}! Peace. How's the lake?" #speaker:townsfolk #tone:warm, passing
    - "Come in out of the sun, {player_name}." #speaker:townsfolk #tone:friendly
    }
    -> DONE
}
{shuffle:
- "Down from the lake? Come for wheat, or come for Ishmael?" #speaker:townsfolk #tone:wry
- "Peace. Mind the stones, they're loose on the slope." #speaker:townsfolk #tone:friendly
- "Shalom." #speaker:townsfolk #tone:polite, brief
- "A fisherman, up here? The fish must be scarce." #speaker:townsfolk #tone:amused
}
-> DONE

=== chorazin_talk ===
{
- town_rep <= -1:
    "Make it quick." #speaker:townsfolk #tone:cold
- town_rep >= 1:
    "{player_name}. Peace. What is it?" #speaker:townsfolk #tone:warm
- else:
    "Peace. Say what you need; I've a field waiting." #speaker:townsfolk #tone:plain, busy
}
-> chorazin_talk_hub

= chorazin_talk_hub
+ ["Any news?"]
    "Any news?" #speaker:player #tone:casual
    {shuffle:
    - "Ishmael bought another field. That's the third this year." #speaker:townsfolk #tone:bitter
    - "The wheat's thin. The rain came late and left early." #speaker:townsfolk #tone:worried
    - "Bezalel's sending basalt down to Capernaum for the centurion's synagogue. Good money, for once." #speaker:townsfolk #tone:pleased
    - "Jehiah says we'll have our own synagogue one day. In black stone, finer than Capernaum's." #speaker:townsfolk #tone:proud
    }
    -> chorazin_talk_hub
+ ["What's it like up here?"]
    "What's it like up here?" #speaker:player #tone:curious
    "Wheat, stone, and Ishmael. In that order, if you're lucky. Ishmael first, if you're not." #speaker:townsfolk #tone:dry
    "Best wheat in Galilee, though. They grind it for the Temple. Ask anyone." #speaker:townsfolk #tone:proud
    -> chorazin_talk_hub
+ ["Know anyone who needs work done?"]
    "Know anyone who needs work done?" #speaker:player #tone:hopeful
    {shuffle:
    - "Bezalel's always short a pair of hands in the quarry." #speaker:townsfolk #tone:helpful
    - "At harvest, anyone with a sickle eats. Come back then." #speaker:townsfolk #tone:frank
    - "Shobach needs strong arms at the press when the olives come in." #speaker:townsfolk #tone:helpful
    }
    -> chorazin_talk_hub
+ ["Peace to you."]
    "Peace to you." #speaker:player #tone:warm
    { town_rep <= -1:
        "Mm." #speaker:townsfolk #tone:curt
    - else:
        "And to you. Adonai send you rain." #speaker:townsfolk #tone:sincere
    }
    -> DONE
+ [Walk on.]
    -> DONE

=== chorazin_gossip ===
{shuffle:
- -> chorazin_gossip_ishmael
- -> chorazin_gossip_lysias
- -> chorazin_gossip_amram
- -> chorazin_gossip_wheat
- -> chorazin_gossip_shaphat
- -> chorazin_news
}

=== chorazin_gossip_ishmael ===
"Pelet's signed his field over to Ishmael. The whole of it." #speaker:jehallel #tone:low, grim
"Then Pelet will reap it for Ishmael next year. Same field, same sweat, less bread." #speaker:olympias #tone:bitter
-> DONE

=== chorazin_gossip_lysias ===
{
- tt_lysias_way != "":
    "Lysias has stopped coming round to Shaphat's door. Stopped dead." #speaker:jeriah #tone:wondering
    "Good. Whatever kept him away, I'd pour it a cup." #speaker:hagar #tone:pleased
- else:
    "Lysias drank three cups on credit last night and called it his due." #speaker:jeriah #tone:sour
    "Write it on the wall with the others." #speaker:hagar #tone:weary
}
-> DONE

=== chorazin_gossip_amram ===
{
- ss_way != "":
    "Amram's home! Bezalel was crying in the yard like a child." #speaker:uriel #tone:glad
    "Adonai be thanked. That boy was born to cut stone, not to die on a hillside." #speaker:theodote #tone:moved
- else:
    "Bezalel's boy is still missing. Went up into the hills and didn't come down." #speaker:uriel #tone:worried
    "Everyone knows what's up in those hills. Nobody goes." #speaker:theodote #tone:fearful
}
-> DONE

=== chorazin_gossip_wheat ===
"Ithmah says the threshing floor's the best place in Galilee to sleep in summer. The wind." #speaker:noadiah #tone:amused
"Ithmah would sleep anywhere he isn't working." #speaker:bela_el #tone:dry
-> DONE

=== chorazin_gossip_shaphat ===
"Old Shaphat had a visitor from the lake again. Young man, in a hurry." #speaker:malkah #tone:curious
"Old Shaphat has a lot of visitors who don't stay long." #speaker:medad #tone:knowing
-> DONE

// ---- the news, by act ----

=== capernaum_news ===
{
- act <= 1:
    {shuffle:
    - "The new prefect marched his standards into Jerusalem by night. Faces of Caesar, right by the Temple." #speaker:townsman #tone:low, angry
      "And took them out again, after the crowd lay down in the stadium at Caesarea and bared their necks." #speaker:townswoman #tone:fierce, proud
    - "My cousin says the prophet at the Jordan calls the priests a brood of snakes. To their faces." #speaker:townsman #tone:half shocked, half delighted
      "Then he won't last long." #speaker:townswoman #tone:worried
    }
- act == 2:
    {shuffle:
    - "The tetrarch's sent his wife away. The Arab king's daughter. For his brother's wife!" #speaker:townswoman #tone:scandalized, hushed
      "Herodias. And the prophet says so, loudly, to anyone at the river." #speaker:townsman #tone:low
    - "Half the men who went to the Jordan came back talking about someone else. A man from Nazareth." #speaker:townsman #tone:puzzled
      "What about him?" #speaker:townswoman #tone:curious
      "That's the thing. Nobody tells it the same way twice." #speaker:townsman #tone:uneasy
    }
- act == 3:
    {shuffle:
    - "They've taken the prophet. Antipas's men, at the river. He's in chains at Machaerus." #speaker:townsman #tone:grim
      "For telling the truth about Herodias." #speaker:townswoman #tone:bitter, quiet
    - "The centurion's servant was dying. Now he's up and carrying water. The centurion sent elders to the teacher, they say." #speaker:townswoman #tone:amazed
      "A Gentile, asking a Jew for help?" #speaker:townsman #tone:doubtful
      "He built us a synagogue. Why not?" #speaker:townswoman #tone:practical
    - "Simon and his brother left their boats on the beach. Just left them." #speaker:townsman #tone:baffled
      "And Zebedee's sons. Their father's still mending nets alone." #speaker:townswoman #tone:sympathetic
    - "They dug through a roof on the street to lower a lame man down. Through the roof!" #speaker:townsman #tone:half laughing
      "And he walked out the door with his mat. I saw it. Or my sister did." #speaker:townswoman #tone:insistent
    }
- act == 4:
    {shuffle:
    - "They killed the prophet. At Antipas's birthday feast. His head on a dish, they say, for a dancing girl." #speaker:townsman #tone:sick, low
      "Adonai have mercy. And Antipas sleeps fine, I'm sure." #speaker:townswoman #tone:bitter
    - "The teacher said things in the synagogue that drove half the crowd away. About eating his flesh." #speaker:townsman #tone:troubled
      "I heard it different. I heard he meant something else by it." #speaker:townswoman #tone:unsure
      "Then why did they leave?" #speaker:townsman #tone:stubborn
    }
- act == 5:
    {shuffle:
    - "Pilate's soldiers cut down Galileans in the Temple court. While they were sacrificing. Their blood ran in with the offerings." #speaker:townsman #tone:shaking, angry
      "Men from the villages. Someone's sons." #speaker:townswoman #tone:grieving
    - "A tower fell at Siloam in Jerusalem. Eighteen dead under it." #speaker:townswoman #tone:hushed
      "People say they must have been sinners." #speaker:townsman #tone:uncertain
      "Eighteen sinners all standing in one place? Don't be a fool." #speaker:townswoman #tone:sharp
    - "The teacher's going up to Jerusalem for Passover, they say. With all of them." #speaker:townsman #tone:uneasy
      "With Pilate in the city? Antipas too?" #speaker:townswoman #tone:worried
    }
- act == 6:
    {shuffle:
    - "Do you remember the day the sun went dark? At noon?" #speaker:townswoman #tone:quiet
      "And the ground shook at the ninth hour. I'll never forget it." #speaker:townsman #tone:low
    - "My cousin came back from Jerusalem. He says the curtain in the Temple tore that same day. Top to bottom." #speaker:townsman #tone:hushed
      "And the tomb. They still say the tomb was empty." #speaker:townswoman #tone:wondering
      "The priests say his men stole him." #speaker:townsman #tone:doubtful
      "Simon? Simon couldn't steal a fish." #speaker:townswoman #tone:dry
    - "The teacher's people in Jerusalem share everything they own, they say. Nobody among them goes hungry." #speaker:townswoman #tone:wondering
      "And now a young man from Tarsus is dragging them out of their houses." #speaker:townsman #tone:grim
    }
- else:
    {shuffle:
    - "Antipas's army is gone. Aretas cut it to pieces." #speaker:townsman #tone:stunned
      "Payment for the prophet. Everyone says so." #speaker:townswoman #tone:certain
    - "The old emperor is dead. The new one's young. Gaius." #speaker:townsman #tone:uneasy
      "Young emperors are worse than old ones." #speaker:townswoman #tone:grim
    - "The man from Tarsus who dragged the teacher's people out of their houses? He's on the road to Damascus, after more of them." #speaker:townsman #tone:grim
      "Adonai keep them." #speaker:townswoman #tone:quiet
    }
}
-> DONE

// ===============================================================
// MAGDALA
// ===============================================================

=== magdala_news ===
{
- act <= 1:
    {shuffle:
    - "The buyers say the emperor hasn't left his island in a year. Capri. Rome runs itself." #speaker:hashum #tone:amused
      "Rome doesn't run itself. Sejanus runs it." #speaker:jether #tone:knowing
    - "Some of the salters walked down to the Jordan to hear the prophet." #speaker:jashub #tone:curious
      "And came back still owing Zabud. Prophets don't pay debts." #speaker:shelesh #tone:sour
    }
- act == 2:
    "The tetrarch's first wife ran home to her father in Petra. They say Aretas will never forgive it." #speaker:jether #tone:low
    "Kings remember. Fishermen pay." #speaker:hashum #tone:grim
- act == 3:
    {shuffle:
    - "Mariam, the one in the big house by the water? She's well. Quite well. After years." #speaker:theodosia #tone:amazed, hushed
      "The teacher, they say. Seven spirits. And now she's gone off with his people, paying their bread out of her own purse." #speaker:jether #tone:scandalized and impressed at once
    - "They've arrested the prophet." #speaker:jashub #tone:grim
      "Then they'll arrest the next one too." #speaker:shelesh #tone:bitter
    }
- act == 4:
    {shuffle:
    - "A boatman swears he saw a man walking on the water in the storm last night. Out past the point." #speaker:jashub #tone:wide-eyed
      "Boatmen see all sorts in a storm. Mostly wine." #speaker:hashum #tone:dry
      "He was sober. That's what frightens me." #speaker:jashub #tone:quiet
    - "Thousands fed, up past Bethsaida, from a boy's basket. The whole shore's talking." #speaker:theodosia #tone:excited
      "And some of them wanted to make him king. And he walked off into the hills." #speaker:jether #tone:puzzled
    }
- act == 5:
    {shuffle:
    - "Sejanus is dead. Strangled in Rome, and his children with him." #speaker:hashum #tone:shocked
      "Then every man who bought his favor is sweating tonight. Pilate too." #speaker:jether #tone:knowing
    - "Pilate killed pilgrims at the altar. Galileans." #speaker:theodosia #tone:grieving
      "And the tetrarch did nothing. Nothing!" #speaker:jashub #tone:angry
    }
- act == 6:
    {shuffle:
    - "Mariam came back for a while. She says she saw him. After." #speaker:theodosia #tone:hushed, uncertain
      "After what?" #speaker:jether #tone:wary
      "After the tomb." #speaker:theodosia #tone:quiet
    - "The old tetrarch Philip is dead, over the water. Thirty-seven years he ruled." #speaker:jether #tone:respectful
      "And never once came to buy fish here." #speaker:hashum #tone:dry
    }
- else:
    {shuffle:
    - "Aretas's men broke the tetrarch's army. Antipas has written to Rome begging for help." #speaker:jether #tone:low
      "Rome will help Rome. Not him." #speaker:hashum #tone:dry
    - "There's a new emperor. Gaius. Rome loves him, they say." #speaker:hashum #tone:hopeful
      "Give it time." #speaker:jether #tone:dry
    }
}
-> DONE

// ===============================================================
// TIBERIAS
// ===============================================================

=== tiberias_news ===
{
- act <= 1:
    {shuffle:
    - "The tetrarch's new coins have a reed on them. No faces. He knows his Galileans." #speaker:theudas #tone:approving
      "He knows what they'll throw at him, you mean." #speaker:theophila #tone:dry
    - "The tetrarch's sailing to Rome. Business with Caesar." #speaker:machir #tone:interested
      "Business with his brother's wife, I heard." #speaker:gilead #tone:sly, low
    }
- act == 2:
    {shuffle:
    - "Herodias has moved into the palace. With her daughter." #speaker:hazelelponi #tone:hushed
      "And the Arab princess slipped away to Machaerus and then over the border to her father." #speaker:sheshan #tone:low
      "That will cost us all, one day." #speaker:hazelelponi #tone:worried
    - "There's a wild man at the Jordan saying the tetrarch's marriage is unlawful." #speaker:jeiel #tone:nervous
      "Don't say that here. Not here." #speaker:rebekah #tone:frightened
    }
- act == 3:
    {shuffle:
    - "Joanna. Chuza's wife. The steward's own wife has gone off with the Nazareth teacher's people." #speaker:ziza #tone:scandalized
      "With her husband's money, they say." #speaker:prima #tone:amused
      "With his blessing?" #speaker:ziza #tone:doubtful
      "Ask him. I won't." #speaker:prima #tone:dry
    - "They brought the prophet through in chains, south to Machaerus." #speaker:theudas #tone:low
      "The tetrarch likes to listen to him, they say. Locks him up and then goes down to hear him." #speaker:theophila #tone:baffled
    }
- act == 4:
    {shuffle:
    - "It was Herodias's girl who danced. And Herodias who asked for the head." #speaker:hazelelponi #tone:sick, hushed
      "The tetrarch was sorry, they say. But he'd sworn in front of everyone." #speaker:sheshan #tone:low
    - "A servant at the palace says the tetrarch wakes at night shouting that the prophet's come back. Risen." #speaker:jeiel #tone:frightened
      "Because of the teacher from Nazareth. Doing what the prophet did, and more." #speaker:rebekah #tone:hushed
    }
- act == 5:
    {shuffle:
    - "Pilate hung gold shields in Herod's palace in Jerusalem. The tetrarch and his brothers wrote to Caesar against it." #speaker:elzabad #tone:interested
      "And Caesar made Pilate take them down. Imagine his face." #speaker:isidora #tone:pleased
    - "Sejanus is dead. And every Roman in this city is suddenly very polite." #speaker:theudas #tone:dry
      "Polite and frightened. I like them better this way." #speaker:theophila #tone:amused
    }
- act == 6:
    {shuffle:
    - "Philip's dead. The tetrarch's brother, over the water. And his land goes to Syria, not to us." #speaker:machir #tone:surprised
      "Antipas wanted it. He won't get it." #speaker:gilead #tone:pleased
    - "The teacher's people in Jerusalem are being dragged before the council. One of them stoned outside the walls." #speaker:jeiel #tone:low
      "And they still won't stop talking about him." #speaker:rebekah #tone:wondering
    }
- else:
    {shuffle:
    - "The army's gone. Aretas broke it in the east. Men are saying it's because of what was done to the prophet." #speaker:sheshan #tone:very low
      "Not in the market, they're not. Hush." #speaker:hazelelponi #tone:frightened
    - "Agrippa's got Philip's lands from the new emperor. And the title of king." #speaker:elzabad #tone:astonished
      "King! Herodias will never let Antipas rest until he's one too." #speaker:isidora #tone:knowing
    }
}
-> DONE

// ===============================================================
// BETHSAIDA
// ===============================================================

=== bethsaida_news ===
{
- act <= 1:
    {shuffle:
    - "Philip's minting coins with the emperor's face again. And his own." #speaker:zebina #tone:uneasy
      "Up here nobody minds. Down in Capernaum they'd spit on them." #speaker:sabbatis #tone:dry
    - "Philip the fisherman's gone down to the Jordan with Andrew and some of the others. To hear the prophet." #speaker:jamlech #tone:curious
      "In the middle of the season? His father will skin him." #speaker:lucilla #tone:laughing
    }
- act == 2:
    "Philip's back from the Jordan, and he's not talking about the prophet. He's talking about a man from Nazareth." #speaker:jamlech #tone:puzzled
    "Nazareth? Can anything good come out of Nazareth?" #speaker:lucilla #tone:joking
- act == 3:
    {shuffle:
    - "Philip's gone. Left his nets and followed the Nazareth teacher, with Simon and Andrew." #speaker:zabbai #tone:baffled
      "Three of our own boys, gone like that. Their fathers are furious." #speaker:bathshua #tone:sympathetic
    - "They say the teacher stood in Capernaum and cried woe on Chorazin and on us. On Bethsaida!" #speaker:kassia #tone:stung
      "What did we do?" #speaker:ethni #tone:indignant
      "Saw too much and changed too little, he said." #speaker:kassia #tone:quiet
    }
- act == 4:
    {shuffle:
    - "Five thousand men, out on the grass past the town. Fed from five loaves and two fish. Gaddi was there." #speaker:jamlech #tone:awed
      "Gaddi says a lot of things." #speaker:lucilla #tone:fond, dry
      "Not this time. He won't stop shaking." #speaker:jamlech #tone:serious
    - "The emperor's mother is dead. Philip's naming the town Julias, after her." #speaker:zebina #tone:grave
      "Julias. Like a Roman city. My grandmother would weep." #speaker:sabbatis #tone:wry
    }
- act == 5:
    "The blind man they led out of the village? He can see now. He says the teacher spat on his eyes." #speaker:zabbai #tone:disbelieving
    "My Eshek says he saw it. Trees walking first, he said, then men." #speaker:bathshua #tone:wondering
- act == 6:
    {shuffle:
    - "Philip's dead. Buried in the tomb he built himself at Julias." #speaker:zebina #tone:grieving
      "Thirty-seven years and never a war. We'll miss him." #speaker:sabbatis #tone:sincere
      "Now it's the Syrian governor. Adonai help us." #speaker:zebina #tone:worried
    - "Our Philip's in Jerusalem with the teacher's people. They share everything, he says. Every coin." #speaker:jamlech #tone:wondering
      "Then he hasn't changed. He never had any coin." #speaker:lucilla #tone:amused
    }
- else:
    "Philip's lands have a king now. Agrippa. The new emperor's friend." #speaker:zebina #tone:uneasy
    "A king who owed half of Rome money. Wonderful." #speaker:sabbatis #tone:dry
}
-> DONE

// ===============================================================
// HIPPOS
// Greek voices take the Jewish rumors as curiosities. The Jewish lane hears them differently.
// ===============================================================

=== hippos_news ===
{
- act <= 1:
    {shuffle:
    - "The emperor's on Capri with his astrologers, and Sejanus has the keys to Rome." #speaker:sosibios #tone:Greek, gossipy
      "Then pray to the gods Sejanus likes the Decapolis." #speaker:ianthe #tone:Greek, dry
    - "There's a Jewish holy man dunking people in the Jordan. Crowds from everywhere." #speaker:polemon #tone:Greek, amused
      "The Jews and their water. They wash more than we do." #speaker:nysa #tone:Greek, laughing
    }
- act == 2:
    "Aretas's daughter went home to Petra. Her husband threw her over for his brother's wife." #speaker:taimu #tone:interested
    "Abgar says the caravans will pay for that before Antipas does." #speaker:nanaia #tone:worried
- act == 3:
    {shuffle:
    - "A whole herd of pigs ran off the cliff down the east shore. Two thousand, they say. The herders are ruined." #speaker:sosibios #tone:Greek, horrified
      "They say a Jewish teacher did it. Drove some madman's demons into them." #speaker:ianthe #tone:Greek, uneasy
      "Then keep him away from my stall!" #speaker:sosibios #tone:Greek, panicked
    - "The madman from the tombs down the shore is walking the Ten Cities, telling everyone what was done for him." #speaker:hezekiel #tone:wondering
      "Clothed and sane, they say. I'd like to hear him." #speaker:sabbataia #tone:quiet
    }
- act == 4:
    "Antipas cut the head off his prophet. At a feast. By the gods, even we don't do that at dinner." #speaker:polemon #tone:Greek, shocked
    "Speak for yourself. Have you met Kleon's father?" #speaker:nysa #tone:Greek, dark joke
- act == 5:
    {shuffle:
    - "Sejanus fell. Half the officials in Syria are packing their bags." #speaker:sosibios #tone:Greek, pleased
      "And the other half are unpacking his enemies'." #speaker:ianthe #tone:Greek, dry
    - "Pilate slaughtered Galileans at their own altar. Even the councillors say he's a fool." #speaker:hezekiel #tone:grim
      "A fool with soldiers is still a fool with soldiers." #speaker:sabbataia #tone:weary
    }
- act == 6:
    {shuffle:
    - "The Jews in Jerusalem are stoning each other over the crucified teacher. One of his men is dead already." #speaker:polemon #tone:Greek, curious
      "Some of the lane folk say he's alive. The teacher, I mean." #speaker:nysa #tone:Greek, puzzled
    }
- else:
    {shuffle:
    - "Aretas destroyed Antipas's army. They say some of Philip's old soldiers went over to the Arabs." #speaker:taimu #tone:excited
      "And now Vitellius marches from Antioch. Fetch the water, the caravans will be early." #speaker:nanaia #tone:brisk
    - "Vitellius was halfway to Petra when word came the old emperor was dead. He turned the whole army round." #speaker:sosibios #tone:Greek, amazed
      "So Antipas never gets his revenge. The gods have a sense of humor." #speaker:ianthe #tone:Greek, amused
    }
}
-> DONE

// ===============================================================
// CHORAZIN
// ===============================================================

=== chorazin_news ===
{
- act <= 1:
    {shuffle:
    - "Jehiah says this is the seventh year. Debts are meant to be let go." #speaker:jehallel #tone:hopeful
      "Not Ishmael's. He has a prozbul for that." #speaker:olympias #tone:bitter
    - "Ishmael sent his son to hear the prophet at the Jordan. To see if he's dangerous to business." #speaker:jeriah #tone:dry
      "Is he?" #speaker:hagar #tone:amused
      "He told the tax men to take only what's owed. So yes." #speaker:jeriah #tone:laughing
    }
- act == 2:
    "The prophet told the soldiers at the river to be content with their pay." #speaker:uriel #tone:amused
    "Pity Lysias wasn't there to hear it." #speaker:theodote #tone:dry
- act == 3:
    {shuffle:
    - "The teacher from Nazareth healed a leper on the road below the village. Touched him with his own hand." #speaker:noadiah #tone:hushed
      "Touched him? Then he's unclean." #speaker:bela_el #tone:startled
      "That's the strange part. The leper isn't. He went to show himself to the priest." #speaker:noadiah #tone:wondering
    - "He cried woe on us, did you hear? Chorazin. Said Tyre and Sidon would have repented quicker." #speaker:jehallel #tone:stung
      "Tyre! We're not Tyre!" #speaker:olympias #tone:indignant
    }
- act == 4:
    "They killed the prophet in Machaerus." #speaker:uriel #tone:grim
    "And the teacher's gone up into the hills. The rebels wanted him for king and he wouldn't." #speaker:theodote #tone:puzzled
    "A man who won't be king. Never heard of one." #speaker:uriel #tone:dry
- act == 5:
    {shuffle:
    - "Jehallel's cousin was in the Temple court when Pilate's men came for the Galileans. He hasn't spoken since." #speaker:olympias #tone:quiet
      "He came home. That's more than the others did." #speaker:jehallel #tone:grim
    - "Pilate's taken the Temple money to build an aqueduct, they say. Sacred money!" #speaker:jehallel #tone:outraged
      "Water for Jerusalem, paid from Adonai's own treasury. No good will come of it." #speaker:olympias #tone:grim
    }
- act == 6:
    {shuffle:
    - "Ishmael's buying Pelet's neighbor's field now. That's the whole slope." #speaker:jeriah #tone:bitter
      "Then Ishmael can reap it himself." #speaker:hagar #tone:sour
    - "Philip's dead over the water, and his lands go to Syria. The Bethsaida folk are frightened." #speaker:noadiah #tone:worried
      "Syria's governor won't care about wheat from Chorazin." #speaker:bela_el #tone:dry
    }
- else:
    {shuffle:
    - "The rebels are back in the hills now the army's gone. Aretas has Antipas on his knees." #speaker:jeriah #tone:nervous
      "Lysias has stopped wearing his badge in the street. That tells you everything." #speaker:hagar #tone:knowing
    - "Pilate's been sent to Rome. For killing Samaritans on their mountain." #speaker:noadiah #tone:astonished
      "Samaritans. He killed our people too, and nobody sent him anywhere." #speaker:bela_el #tone:bitter
    - "Vitellius took Caiaphas out of the high priesthood. At Passover, in front of everyone." #speaker:medad #tone:amazed
      "Eighteen years he held it. Pilate gone and Caiaphas gone, in one year." #speaker:malkah #tone:wondering
    }
}
-> DONE

// ---- added for the game: what he does about the sacks once he has asked what is in them ----

=== cargo_after ===
+ [Take them across.]
    -> DONE
+ [Leave them lie.]
    -> DONE
