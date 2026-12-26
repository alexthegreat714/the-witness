// ANYTIME SIDE QUEST: THICK AS THIEVES (teacher: locks)
// Starts in the Capernaum market, when a girl picks the player's pocket.
VAR tt_lysias_way = ""

=== tht_pickpocket ===
// A girl bumps into the player in the market crowd and is gone.
"Hey! My purse! Stop her!" #speaker:player #tone:shouting, already running
// The chase runs out of town and up the road to Chorazin.
-> DONE

=== tht_fence ===
// Chorazin. The girl ducks into a black basalt house. Inside, an old man with soft hands sits by a lamp, and the player's purse sits on his table.
"Ah. The fish boy. Mira says you run like a goat." #speaker:shaphat #tone:amused, unhurried
"That's my purse." #speaker:player #tone:angry, out of breath
"So it is. Take it. Mira, apologize to the young man." #speaker:shaphat #tone:mild, waving a hand
"Sorry." #speaker:mira #tone:not sorry at all
-> tht_fence_talk

= tht_fence_talk
* ["Who are you?"]
    "Who are you?" #speaker:player #tone:wary
    "An old man who was young in Sepphoris. Everyone here calls me Grandfather. You may too." #speaker:shaphat #tone:pleasant
    -> tht_fence_talk
* ["Is she your granddaughter?"]
    "Is she your granddaughter?" #speaker:player #tone:curious
    "Yes." #speaker:shaphat #tone:fond
    "No." #speaker:mira #tone:flat, at the same moment
    -> tht_fence_talk
* ["Why rob me? I'm a fisherman."]
    "Why rob me? I'm a fisherman." #speaker:player #tone:indignant
    "You had your purse on a string. Anyone would have." #speaker:mira #tone:pitying
    -> tht_fence_talk
+ [Take your purse and go.]
    "Wait. Since you're here, and you're stubborn." #speaker:shaphat #tone:interested, stopping him
    -> DONE

=== tht_test ===
// The old man sets a small wooden lock box on the table, with a bronze key lock.
"You followed her all the way up the hill. Stubborn. Stubborn is good." #speaker:shaphat #tone:considering
"Open that, without the key, and I'll tell you something worth more than your purse." #speaker:shaphat #tone:sly, challenging
// The lockpicking test.
-> DONE

=== tht_test_pass ===
"Ha! Clumsy, but open. I broke into the houses of rich men in Sepphoris for thirty years with hands like yours." #speaker:shaphat #tone:pleased, nostalgic
"I did it faster." #speaker:mira #tone:unimpressed
-> tht_request

=== tht_test_fail ===
"No. You're forcing it. A lock is a door that wants to be asked. Try again tomorrow." #speaker:shaphat #tone:patient, teaching
"Bring your purse. I'll need something to practice on." #speaker:mira #tone:sweet, wicked
-> DONE

=== tht_request ===
"Now. The thing worth more than your purse is this: I need help, and I'll pay in teaching." #speaker:shaphat #tone:serious now
"There's a guard here called Lysias. He takes a cut from everyone in this town who does anything in the dark. I've paid him for ten years. Now he wants double, or he gives my name to the magistrate." #speaker:shaphat #tone:tired, bitter
"Get Lysias off my back, and I'll teach you locks that rich men think nobody can open." #speaker:shaphat #tone:earnest
-> tht_request_talk

= tht_request_talk
* ["Why not just pay him double?"]
    "Why not just pay him double?" #speaker:player #tone:practical
    "Double this year. Triple next. Men like Lysias only ever learn to want more." #speaker:shaphat #tone:weary
    -> tht_request_talk
* ["What does he have on you?"]
    "What does he have on you?" #speaker:player #tone:low
    "Thirty years of doors in Sepphoris. Enough to hang me twice." #speaker:shaphat #tone:dry
    -> tht_request_talk
* ["What happens to Mira if he talks?"]
    "What happens to Mira if he talks?" #speaker:player #tone:quiet
    // The old man looks at the girl. She looks at the floor.
    "...That's why I'm asking a fisherman for help." #speaker:shaphat #tone:quiet
    -> tht_request_talk
+ ["Where do I find him?"]
    "Where do I find him?" #speaker:player #tone:decided
    "The wine shop by the synagogue. He counts his coins there every evening, like a miser in a play." #speaker:shaphat #tone:pleased
    -> DONE
+ ["Not my trouble."]
    "Not my trouble." #speaker:player #tone:flat
    "No. Not yet. The door's open if you change your mind." #speaker:shaphat #tone:unbothered
    -> DONE

=== tht_lysias ===
// Lysias, off duty in a wine shop, counting coins.
"Who are you? Another one of the old man's rats?" #speaker:lysias #tone:drunk, suspicious
-> tht_lysias_talk

= tht_lysias_talk
* ["How long have you known the old man?"]
    "How long have you known the old man?" #speaker:player #tone:casual
    "Since I was a recruit with no boots and he was the best thief in Galilee. Now look at us. I've got boots." #speaker:lysias #tone:smug, sloshing his cup
    -> tht_lysias_talk
* ["Counting a lot of coins for a guard."]
    "Counting a lot of coins for a guard." #speaker:player #tone:dry
    "Guarding's hard work. Everyone pays a little. I write it all down. I'm very honest." #speaker:lysias #tone:drunk, pleased with himself, patting his belt
    ~ add_clue("tht_tally", "Lysias keeps a written tally of who pays him. He keeps it on his belt.")
    -> tht_lysias_talk
+ ["Leave the old man alone, or the magistrate hears who you've been taking bribes from."]
    "Leave the old man alone, or the magistrate hears who you've been taking bribes from." #speaker:player #tone:cold, quiet
    ~ tt_lysias_way = "threat"
    "...You've got no proof." #speaker:lysias #tone:uncertain, sobering
    "Ten years of names say otherwise." #speaker:player #tone:steady
    "...Fine. Tell him we're square." #speaker:lysias #tone:sullen, defeated
    -> DONE
+ [Lift his tally of payments from his belt while he counts.]
    ~ tt_lysias_way = "stole_tally"
    // A pickpocketing moment. If it works, the old man's name is gone from Lysias's tally.
    -> DONE
+ {purse >= 48} ["Here. That's his debt, paid. Now forget his name."]
    "Here. That's his debt, paid. Now forget his name." #speaker:player #tone:resigned, handing over coins
    ~ tt_lysias_way = "paid"
    "Forgotten. For now." #speaker:lysias #tone:greedy, pleased
    -> DONE

=== tht_teacher ===
// Back at the old man's house.
"Lysias? Gone quiet? Ha! Then sit down, fish boy. We start with the bronze locks from Tyre." #speaker:shaphat #tone:delighted, rubbing his hands
"Mira, fetch the good box." #speaker:shaphat #tone:calling
"He's going to be slow, isn't he?" #speaker:mira #tone:sly, grinning
* ["Slower than you. Faster than him."]
    "Slower than you. Faster than him." #speaker:player #tone:grinning
    "Ha! He's learning already." #speaker:shaphat #tone:laughing
* ["Fetch the box, Mira."]
    "Fetch the box, Mira." #speaker:player #tone:dry
    "...Fine." #speaker:mira #tone:sulky, going
* [Say nothing. Hold out your hand for the pick.]
    // Mira puts the pick in his hand, and doesn't let go of it straight away.
    "Don't break it. It's mine." #speaker:mira #tone:serious, for once
- -> DONE
