// ANYTIME SIDE QUEST: SET IN STONE (companion)
// Starts in Chorazin, at a stonecutter's yard full of half-finished basalt blocks.
VAR ss_way = ""

=== ss_start ===
// The stonecutter sits among his blocks, not working.
"My son, Amram. Gone four days. Took his hammer and his cloak and nothing else." #speaker:bezalel #tone:hollow, frightened
"I owe money to men in the hills. Bad men. Last summer the harvest failed, and they lent when nobody else would." #speaker:bezalel #tone:ashamed, low
"I think he went to pay them. With his hands, since we've no coin." #speaker:bezalel #tone:breaking
-> ss_start_talk

= ss_start_talk
* ["How much do you owe them?"]
    "How much do you owe them?" #speaker:player #tone:practical
    "Fifteen denarii. It was eight. Then the rains came late." #speaker:bezalel #tone:bitter
    -> ss_start_talk
* ["Where in the hills?"]
    "Where in the hills?" #speaker:player #tone:focused
    "Up past the ridge. Follow the goat track and your nose. They burn green wood." #speaker:bezalel #tone:low
    ~ add_clue("ss_track", "The stonecutter: the men in the hills are up past the ridge above Chorazin, along the goat track. They burn green wood.")
    -> ss_start_talk
* ["What's Amram like?"]
    "What's Amram like?" #speaker:player #tone:gentle
    "Big. Slow to talk, quick to work. He'd carry a block up a hill sooner than ask for help with it." #speaker:bezalel #tone:fond, aching
    -> ss_start_talk
+ ["I'll bring him back."]
    "I'll bring him back." #speaker:player #tone:steady
    "...Adonai go with you. And with him." #speaker:bezalel #tone:barely holding on
    -> DONE
+ ["I'm sorry. I can't."]
    "I'm sorry. I can't." #speaker:player #tone:apologetic
    // The stonecutter nods and doesn't look up from his hands.
    -> DONE

=== ss_track ===
// The hills above Chorazin. A goat track, a broken sandal strap, the smell of smoke.
"Smoke. Up there, past the ridge." #speaker:player #whisper #tone:focused
-> DONE

=== ss_camp ===
// A bandit camp in a rocky hollow. A big young man is splitting stone for a wall, watched by two armed men.
"Who's this? Lost, fisherman?" #speaker:hezron #tone:lazy, dangerous
"I've come for Amram. The stonecutter's son." #speaker:player #tone:steady
"He's working off his father's debt. Another year, maybe two. He's useful. Walls don't build themselves." #speaker:hezron #tone:amused, unmoved
-> ss_camp_talk

= ss_camp_talk
* ["Amram. Do you want to go home?"]
    "Amram. Do you want to go home?" #speaker:player #tone:calm
    // Amram looks at the chief, then at the player. He doesn't answer. He grips his hammer a little tighter.
    -> ss_camp_talk
* ["Fifteen denarii, for eight borrowed. That's a good business."]
    "Fifteen denarii, for eight borrowed. That's a good business." #speaker:player #tone:dry
    "Better than fishing." #speaker:hezron #tone:grinning
    -> ss_camp_talk
+ ["Then I'll take him by force."]
    "Then I'll take him by force." #speaker:player #tone:cold, drawing
    ~ ss_way = "fight"
    "Ha! Brave. Stupid, but brave." #speaker:hezron #tone:laughing, standing up
    // A fight. Amram joins in with his hammer.
    -> DONE
+ {purse >= 120} ["What's the debt? I'll pay part now, and the rest from Capernaum."]
    "What's the debt? I'll pay part now, and the rest from Capernaum." #speaker:player #tone:businesslike
    ~ ss_way = "bargain"
    "...Half now. The rest by the new moon." #speaker:hezron #tone:considering, threatening
    -> DONE
+ [Wait until dark, and get Amram out while they sleep.]
    ~ ss_way = "trick"
    "Suit yourself. Enjoy the view." #speaker:hezron #tone:dismissive
    -> DONE

=== ss_escape ===
// On the way down the hill. Amram walks beside the player, hammer on his shoulder.
"Nobody ever came for me before. Not ever." #speaker:amram #tone:slow, wondering
* ["Your father's waiting."]
    "Your father's waiting." #speaker:player #tone:kind
    "...Is he angry?" #speaker:amram #tone:worried
    "He's frightened. It looks the same on fathers." #speaker:player #tone:gentle
* ["Why did you go up there alone?"]
    "Why did you go up there alone?" #speaker:player #tone:curious
    "Abba was crying at night. I don't like it when he cries." #speaker:amram #tone:simple
* [Clap him on the shoulder.]
    // Amram stumbles a step, surprised, then grins.
- -> DONE

=== ss_home ===
// The stonecutter's yard.
"Amram! Amram!" #speaker:bezalel #tone:sobbing, running to him
"I'm sorry, Abba. I thought I could fix it." #speaker:amram #tone:ashamed, quiet
"You great stupid ox. You great stupid, wonderful ox." #speaker:bezalel #tone:weeping, laughing, holding him
-> DONE

=== ss_joins ===
// Later. Amram finds the player.
"Abba says I owe you my life. I don't know how to pay that back. So I'll just come with you. Wherever." #speaker:amram #tone:simple, sincere
"I can carry things. I can break things. I'm good with a hammer." #speaker:amram #tone:earnest, a little shy
* ["Then come."]
    "Then come." #speaker:player #tone:warm
    "Good. Where are we going?" #speaker:amram #tone:pleased
* ["Your father needs you here."]
    "Your father needs you here." #speaker:player #tone:careful
    "Abba says he's got stone enough to keep him busy till he dies. He says go." #speaker:amram #tone:plain
* ["Can you swim?"]
    "Can you swim?" #speaker:player #tone:teasing
    "...Like a stone." #speaker:amram #tone:serious, then a slow grin
- -> DONE
