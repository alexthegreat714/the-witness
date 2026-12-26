// ACT 1 MAIN MISSION (outlaw road): WORTH ITS SALT
// Starts when the player meets Eleazar on the shore road west of town, at dawn.
// Uses player_name, ezra_alive, trust_eleazar. Ezra's tablet is with the player only if ezra_alive is true (if he was found in Mission 2, the soldiers took it).
VAR gave_menahem_tablet = false
VAR ws_cover = ""
VAR ws_gave_water = false
VAR ws_failed = false
VAR ws_killed_informer = false
VAR ws_spared_avner = false
VAR ws_lied_menahem = false

=== ws_start ===
// The shore road at dawn. Eleazar is waiting, with a bundle on his back.
"Someone wants to meet you. Don't ask who until we're there." #speaker:eleazar #tone:low, excited, serious
"Where's there?" #speaker:player #tone:wary
"Arbel." #speaker:eleazar #tone:flat, final
-> ws_start_talk

= ws_start_talk
* ["Who is it?"]
    "Who is it?" #speaker:player #tone:pushing
    "I said don't ask. You'll see his face soon enough." #speaker:eleazar #tone:impatient, half smiling
    -> ws_start_talk
* ["Does Abba know where you're taking me?"]
    "Does Abba know where you're taking me?" #speaker:player #tone:uneasy
    "Abba knows what he wants to know." #speaker:eleazar #tone:dry
    -> ws_start_talk
* ["How far is it?"]
    "How far is it?" #speaker:player #tone:practical
    "Half a day, if you keep up. And then the climb." #speaker:eleazar #tone:brisk
    -> ws_start_talk
+ ["Lead on."]
    "Lead on." #speaker:player #tone:steady
    -> DONE
+ ["Not today."]
    "Not today." #speaker:player #tone:reluctant
    "Then I'll be here tomorrow. And the day after." #speaker:eleazar #tone:stubborn, not angry
    -> END

=== ws_climb ===
// The cliff path at Arbel. A narrow ledge, a long drop to the valley.
"Hands on the rock. Don't look at the valley, look at my heels." #speaker:eleazar #tone:calm, coaching
"Men have hidden in these caves since the Maccabees." #speaker:eleazar #tone:proud, quiet
* ["How long have you been coming up here?"]
    "How long have you been coming up here?" #speaker:player #tone:breathless, curious
    "Since the winter. Since the debt." #speaker:eleazar #tone:quiet
* ["What happens to men who fall?"]
    "What happens to men who fall?" #speaker:player #tone:nervous
    "They don't climb again. So don't." #speaker:eleazar #tone:dry
* [Keep climbing. Say nothing.]
- -> DONE

=== ws_menahem ===
// A cave mouth high on the cliff. Men with knives, a cooking fire, and Menahem: older, scarred, very still.
"So this is the brother. He's thinner than you said." #speaker:menahem #tone:dry, measuring
-> ws_menahem_talk

= ws_menahem_talk
* ["Who are you?"]
    "Who are you?" #speaker:player #tone:wary
    "Menahem. Ask about me in Gamla. Quietly." #speaker:menahem #tone:even
    -> ws_menahem_talk
* ["What do you want with my brother?"]
    "What do you want with my brother?" #speaker:player #tone:protective
    "Your brother came to me. Ask him what he wants." #speaker:menahem #tone:faintly amused
    -> ws_menahem_talk
+ [Wait for him to speak.]
    { ezra_alive:
        -> ws_tablet
    - else:
        "Ezra had something of ours when they took him. Now Dositheos has it." #speaker:menahem #tone:bitter, controlled
        "So you'll have to be useful some other way." #speaker:menahem #tone:dry
        -> ws_test
    }

=== ws_tablet ===
"Ezra says you pulled him out of the lake. And that you have something of his." #speaker:menahem #tone:quiet, direct
"The tablet. I want it." #speaker:menahem #tone:calm, not asking
-> ws_tablet_talk

= ws_tablet_talk
* ["What will you do with it?"]
    "What will you do with it?" #speaker:player #tone:careful
    "Use it. Against a man who has used every family on that shore." #speaker:menahem #tone:cold
    -> ws_tablet_talk
* ["Ezra gave it to me to keep. Ask him."]
    "Ezra gave it to me to keep. Ask him." #speaker:player #tone:stubborn
    "Ezra is lying in a cave with a fever. I'm asking you." #speaker:menahem #tone:flat
    -> ws_tablet_talk
+ [Decide.]
    -> ws_tablet_choose

= ws_tablet_choose
* ["Here. It's yours."]
    "Here. It's yours." #speaker:player #tone:steady, handing it over
    ~ gave_menahem_tablet = true
    "Good. A man who can let go of things. Rare." #speaker:menahem #tone:approving
* ["It's staying with me."]
    "It's staying with me." #speaker:player #tone:firm
    "...Is it." #speaker:menahem #tone:cold, quiet
    "He found it, Menahem. Let him keep it for now." #speaker:eleazar #tone:quick, smoothing it over
    "For now." #speaker:menahem #tone:flat
* ["Earn it. Then we'll talk."]
    "Earn it. Then we'll talk." #speaker:player #tone:bold
    "...Ha. Earn it." #speaker:menahem #tone:surprised, not quite amused
    "Then we'll see who earns what." #speaker:menahem #tone:quiet
- -> ws_test

=== ws_test ===
// Deeper in the cave, by the fire. Menahem's men stand back.
"Before I trust you with anything, you do something for me." #speaker:menahem #tone:quiet, serious
"A man named Avner sold three of our men to Dositheos. Two of them are on the hill outside Tiberias right now." #speaker:menahem #tone:cold, matter-of-fact
"He's in Magdala. Find him, and kill him." #speaker:menahem #tone:flat
"Alone. Your brother stays here with me." #speaker:menahem #tone:even
"{player_name}..." #speaker:eleazar #whisper #tone:tense, unsure
-> ws_test_talk

= ws_test_talk
* ["How do you know it was him?"]
    "How do you know it was him?" #speaker:player #tone:shaken
    "He was paid in Tiberias silver the day after they were taken. Half of Magdala saw him spend it." #speaker:menahem #tone:patient, cold
    -> ws_test_talk
* ["Who is he?"]
    "Who is he?" #speaker:player #tone:quiet
    "A salt worker with a big mouth." #speaker:menahem #tone:flat
    -> ws_test_talk
* ["Why me?"]
    "Why me?" #speaker:player #tone:wary
    "Because I need to know what you are before I trust you with anything else." #speaker:menahem #tone:simple
    -> ws_test_talk
* [Look at Eleazar.]
    "...I can't tell you what to do." #speaker:eleazar #whisper #tone:pale, quiet
    -> ws_test_talk
+ [Take the knife Menahem holds out.]
    -> DONE

=== ws_magdala ===
// Magdala at dusk. Salt in the air, fish racks, the sheds by the water. The player asks around for Avner.
// Avner's house is in Magdala, with his wife and two small daughters living there. Nothing points the player to it; he finds it only if he explores the town.
* ["I'm looking for Avner. He works the salt."]
    "I'm looking for Avner. He works the salt." #speaker:player #tone:casual
    "Avner? He's not been home in three days." #speaker:jether #tone:gossipy
    ~ add_clue("ws_avner_home", "Magdala: Avner hasn't been home in three days.")
    -> ws_magdala
* ["Where do the salt men sleep when they work late?"]
    "Where do the salt men sleep when they work late?" #speaker:player #tone:offhand
    "In the sheds, on the sacks. Smells like the sea, but it's dry." #speaker:jether #tone:shrugging
    ~ add_clue("ws_sheds", "Magdala: salt men who work late sleep in the sheds, on the sacks.")
    -> ws_magdala
* ["Has anyone seen a man with new silver?"]
    "Has anyone seen a man with new silver?" #speaker:player #tone:low
    "Ha! In Magdala? Only the salt merchants. And Avner, last week, buying wine for the whole shed." #speaker:jether #tone:laughing
    -> ws_magdala
+ [Go.]
    -> DONE

=== ws_avner ===
// Night. The last salt shed by the water. A man asleep on the sacks, a knife in his belt. He wakes when the door creaks.
"Who's there? Who is it?" #speaker:avner #tone:startled, groping for his knife
"...You're from Arbel. Menahem sent you." #speaker:avner #tone:terrified, quiet
"Please. Please, don't." #speaker:avner #tone:begging
-> ws_avner_talk

= ws_avner_talk
* ["Did you sell them? The three men?"]
    "Did you sell them? The three men?" #speaker:player #tone:hard
    "...They came to my house. They said they'd take everything I have." #speaker:avner #tone:broken
    "What would you have done?" #speaker:avner #tone:desperate
    -> ws_avner_talk
* ["Why are you hiding here?"]
    "Why are you hiding here?" #speaker:player #tone:low
    "Because I knew someone would come. I didn't think it would be a boy." #speaker:avner #tone:hollow
    -> ws_avner_talk
+ [Kill him.]
    ~ ws_killed_informer = true
    // On camera, in the player's control: Avner draws his knife and the player has to finish it himself. No cutscene. Afterward, the shed is very quiet.
    -> DONE
+ ["Run. Leave Galilee tonight, and don't come back."]
    "Run. Leave Galilee tonight, and don't come back." #speaker:player #tone:low, shaking
    ~ ws_spared_avner = true
    "...Adonai bless you. Adonai bless you." #speaker:avner #tone:weeping
    // Avner runs into the dark.
    -> DONE
+ [Lower the knife and walk out.]
    ~ ws_spared_avner = true
    // The player leaves him there on the sacks.
    -> DONE

=== ws_report ===
// Back at the caves of Arbel.
{ ws_killed_informer:
    "It's done?" #speaker:menahem #tone:quiet
    // Menahem looks at his face, not his hands.
    "Now I know what you are." #speaker:menahem #tone:quiet, satisfied
    // Eleazar won't look at his brother.
    -> ws_load
}
"It's done?" #speaker:menahem #tone:quiet
* ["No. I let him go."]
    "No. I let him go." #speaker:player #tone:steady
    "Then you're no use to me with a blade. You'll carry fish." #speaker:menahem #tone:contemptuous
* ["It's done."]
    "It's done." #speaker:player #tone:flat, lying
    ~ ws_lied_menahem = true
    "...Good." #speaker:menahem #tone:watching him a long moment
- -> ws_load

=== ws_load ===
// Menahem's men pack blades into baskets under layers of salted fish and load a borrowed donkey.
"Tiberias. A contact by the dyers' quarter. He'll ask you a question and you'll answer it right." #speaker:menahem #tone:businesslike
"He'll say, 'Is the salt from Magdala?' You say, 'Then it will keep.' Nothing else." #speaker:menahem #tone:slow, making him remember
~ add_clue("ws_phrase", "Menahem's contact in Tiberias, by the dyers' quarter. He asks: \"Is the salt from Magdala?\" The answer: \"Then it will keep.\"")
-> ws_load_talk

= ws_load_talk
* ["What if he isn't there?"]
    "What if he isn't there?" #speaker:player #tone:practical
    "Then you wait. If he hasn't come by dark, you bring it back. You don't sell it, and you don't leave it." #speaker:menahem #tone:firm
    -> ws_load_talk
* ["Why send me? Why not one of your men?"]
    "Why send me? Why not one of your men?" #speaker:player #tone:suspicious
    "Because nobody in Tiberias knows your face." #speaker:menahem #tone:simple
    -> ws_load_talk
* ["Whose donkey is this?"]
    "Whose donkey is this?" #speaker:player #tone:wary
    "A friend's. Bring it back." #speaker:menahem #tone:dry
    -> ws_load_talk
+ ["I'm ready."]
    "I'm ready." #speaker:player #tone:steady
    -> ws_load_cover

= ws_load_cover
"What are you, at the gate? Decide now and stick to it." #speaker:menahem #tone:sharp
* ["A fish seller, bringing salt fish to market."]
    "A fish seller, bringing salt fish to market." #speaker:player #tone:thinking
    ~ ws_cover = "fish_seller"
* ["A salter's boy, delivering for my master."]
    "A salter's boy, delivering for my master." #speaker:player #tone:thinking
    ~ ws_cover = "salters_boy"
* ["Carrying a pilgrim's goods ahead of him to Jerusalem."]
    "Carrying a pilgrim's goods ahead of him to Jerusalem." #speaker:player #tone:thinking
    ~ ws_cover = "pilgrim"
* ["Just a donkey driver. Paid to walk, not to know what's in the baskets."]
    "Just a donkey driver. Paid to walk, not to know what's in the baskets." #speaker:player #tone:thinking
    ~ ws_cover = "driver"
- "Then be that. All the way to the gate and through it." #speaker:menahem #tone:firm
-> DONE

=== ws_hill ===
// The road below Tiberias. On the hill beside it, three men hang on crosses. One of them lifts his head.
"Water... please... water..." #speaker:kenaz #whisper #tone:cracked, barely a whisper
// Soldiers sit dicing at the foot of the hill.
-> ws_hill_talk

= ws_hill_talk
* ["What did they do?"]
    "What did they do?" #speaker:player #tone:low, to the soldiers
    "Robbed a tax wagon. Or stood too near one. Who remembers?" #speaker:soldier #tone:bored, rolling the dice
    -> ws_hill_talk
* ["What's your name?"]
    "What's your name?" #speaker:player #tone:quiet, looking up
    "...Yohanan... of Cana..." #speaker:kenaz #whisper #tone:whisper
    -> ws_hill_talk
+ [Give him water.]
    ~ ws_gave_water = true
    // The player holds a waterskin up on a stick. A soldier looks up and shrugs.
    "Waste of water. He'll be dead by tonight." #speaker:soldier #tone:bored
    "...Thank you." #speaker:kenaz #whisper #tone:whisper
    -> DONE
+ [Walk on.]
    -> DONE

=== ws_gate ===
// The gate of Tiberias. Two guards check every load.
{
- ws_cover == "fish_seller":
    "Fish? There's a fish market in Magdala. Why bring it here?" #speaker:sosias #tone:suspicious, bored
- ws_cover == "salters_boy":
    "Who's your master? Which salter?" #speaker:sosias #tone:sharp
- ws_cover == "pilgrim":
    "Pilgrims go south, boy. This is north of the road." #speaker:sosias #tone:skeptical
- else:
    "What's in the baskets, driver?" #speaker:sosias #tone:bored, poking one
}
* [Bribe him.]
    // The player slips a coin into his hand.
    "...Go on, then." #speaker:sosias #tone:pocketing it
* [Bluff.]
    {
    - ws_cover == "fish_seller":
        "Magdala's buyers pay in issars. The palace kitchens pay in silver." #speaker:player #tone:confident, easy
    - ws_cover == "salters_boy":
        "Hyrcanus of Magdala. Ask him yourself, if you want to walk that far." #speaker:player #tone:cocky
    - ws_cover == "pilgrim":
        "My master stops here first. He has family in the city." #speaker:player #tone:smooth
    - else:
        "Salt fish, they told me. Dig through it if you like. You'll stink all day." #speaker:player #tone:bored, shrugging
    }
    "...Fine. Move along." #speaker:sosias #tone:losing interest
* [Distract him.]
    // The player lets the donkey shy and knock over a merchant's jars behind him.
    "Hey! Watch that animal! Somebody pay for these!" #speaker:heber #tone:outraged
    "Get that mess out of my gate! Go, go!" #speaker:sosias #tone:irritated, waving him through
* [Go around, through the fishermen's beach below the walls.]
- -> DONE

=== ws_contact ===
// The dyers' quarter. Vats of blue and red, a man with stained hands.
"Is the salt from Magdala?" #speaker:igal #tone:casual, eyes watchful
-> ws_contact_answer

= ws_contact_answer
* [Say nothing. Wait for him to say more.]
    "...I asked you a question. Is the salt from Magdala?" #speaker:igal #tone:sharper, impatient
    -> ws_contact_answer
+ ["Then it will keep."]
    "Then it will keep." #speaker:player #tone:low, steady
    "Good. Bring it round the back. Quickly." #speaker:igal #tone:relieved, brisk
    -> ws_informer
+ ["Yes, from Magdala."]
    "Yes, from Magdala." #speaker:player #tone:uncertain
    "...Then go and sell it in Magdala." #speaker:igal #tone:cold, turning away
    // The wrong answer. The contact walks off and the player has to find another way to hand over the load, or fail.
    -> DONE
+ ["Who's asking?"]
    "Who's asking?" #speaker:player #tone:wary
    "...Nobody. Nobody's asking." #speaker:igal #tone:cold, turning away
    // Also the wrong answer. The contact walks off.
    -> DONE

=== ws_informer ===
// As the baskets come off the donkey, a man across the lane points and shouts.
"Blades! He's got blades in the fish! Guards! Guards!" #speaker:sheva #tone:shrill, shouting
"Run! Leave it, run!" #speaker:igal #tone:panicked
// The escape through the streets of Tiberias.
-> DONE

=== ws_fail ===
// If the guards catch the load. The blades are seized and the borrowed donkey with them.
~ ws_failed = true
// In the crowd behind the soldiers, a man in a good cloak watches the player's face. Dositheos.
-> DONE

=== ws_return ===
// Back at the caves of Arbel.
{ ws_failed:
    "The blades are gone. The donkey's gone." #speaker:menahem #tone:cold, quiet
    "Go home, fisherman." #speaker:menahem #tone:dismissive
    "It wasn't his fault. The informer..." #speaker:eleazar #tone:defending him, uneasy
    "It's always somebody's fault." #speaker:menahem #tone:flat
- else:
    "The blades are in Tiberias. The contact is alive. And so are you." #speaker:menahem #tone:satisfied, dry
    "Your brother was right about you." #speaker:menahem #tone:approving
    "Told you." #speaker:eleazar #tone:grinning, proud
}
-> ws_return_talk

= ws_return_talk
* ["What happens to the blades now?"]
    "What happens to the blades now?" #speaker:player #tone:quiet
    { ws_failed:
        "Now Herod's men use them. Thank you for that." #speaker:menahem #tone:bitter
    - else:
        "Men use them. That's what blades are for." #speaker:menahem #tone:even
    }
    -> ws_return_talk
* ["Will you send me again?"]
    "Will you send me again?" #speaker:player #tone:uncertain
    { ws_failed:
        "Not soon." #speaker:menahem #tone:flat
    - else:
        "When I need you. Your brother will know where to find you." #speaker:menahem #tone:dry
    }
    -> ws_return_talk
* [Walk down the cliff path with Eleazar.]
    { ws_killed_informer:
        // Halfway down the cliff path, Eleazar stops.
        "You won't sleep tonight. I didn't, the first time." #speaker:eleazar #tone:very quiet, not looking at him
    - else:
        "You did all right. Better than I did, my first time." #speaker:eleazar #tone:quiet, warm
    }
    -> END
