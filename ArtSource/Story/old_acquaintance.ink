// ACT 2 MAIN MISSION (Thread 1: Who Talked?): OLD ACQUAINTANCE
// Opens after Behind Closed Doors. Starts when the player notices the same man behind him for the third time in a day.
// The follower is the friendly soldier from the morning after the search in Mission 2, now out of uniform.
// Uses player_name, salome_story, btl_choice, yose_trust, touched_yose, nq_choice.
VAR oa_follower = ""

=== oa_notice ===
// The market. A man in a plain brown cloak, buying figs he doesn't eat. The player has seen him twice already today.
"Him again. That's three times since morning." #speaker:player #whisper #tone:uneasy, to himself
// The player can lose him, or lead him somewhere quiet. At dusk, he leads him into the olive groves above town.
-> DONE

=== oa_grove ===
// Night in the olive grove. The player circles back and comes up behind the man.
"Three days you've been on my heels. Who are you?" #speaker:player #tone:low, hard
// The man turns. A face the player knows.
"...Hanan's boy. Hard work, fishing." #speaker:kastor #tone:caught, trying for easy
~ add_clue("oa_face", "The man following me is the soldier who chatted at the boat the morning after the search. His father fished, back in Scythopolis.")
* ["You. You said your father fished."]
    "You. You said your father fished." #speaker:player #tone:cold
    "He did. He also starved. I like silver better." #speaker:kastor #tone:flat
* ["Turn around and walk away. Now."]
    "Turn around and walk away. Now." #speaker:player #tone:warning
    "Can't. I'm paid by the name, and you're worth a good one." #speaker:kastor #tone:regretful, drawing a knife
* [Draw your knife.]
    "So it's that way. All right." #speaker:kastor #tone:tired, drawing his own
- // A knife fight among the olive trees. When it's over, the follower is on the ground, disarmed.
-> oa_down

=== oa_down ===
"Enough. Enough. You've won." #speaker:kastor #tone:breathless, hands up
-> oa_down_talk

= oa_down_talk
* ["Who pays you?"]
    "Who pays you?" #speaker:player #tone:hard
    "Dositheos. By the name. More than a soldier's wage, for less walking." #speaker:kastor #tone:bitter
    -> oa_down_talk
* ["Why me?"]
    "Why me?" #speaker:player #tone:low
    "You were seen. Talking to a stranger at the harbor. These days that's enough." #speaker:kastor #tone:plain
    -> oa_down_talk
* ["Did you give them Abiud's name?"]
    "Did you give them Abiud's name?" #speaker:player #tone:angry
    "Not me. Someone closer to you than me. Someone from your own town." #speaker:kastor #tone:quiet, almost sorry
    ~ add_clue("oa_closer", "The follower says he didn't give Abiud's name. \"Someone closer to you than me. Someone from your own town.\"")
    -> oa_down_talk
* [Search his cloak.]
    // A folded sheet of names, in a careful hand.
    -> oa_list
+ [Decide what to do with him.]
    -> oa_choose

= oa_list
"Go on. Read it. You'll see your friends in there." #speaker:kastor #tone:dry
~ add_clue("oa_list", "The follower carries a list of everyone I've talked to this summer.")
{ salome_story != "":
    ~ add_clue("oa_list_salome", "On the follower's list: Salome, the net-maker's wife, at the well.")
}
{ btl_choice != "":
    ~ add_clue("oa_list_yair", "On the follower's list: Yair, Avtalion's son.")
}
{ yose_trust > 0 || touched_yose:
    ~ add_clue("oa_list_yose", "On the follower's list: Yose, the leper on the Bethsaida road.")
}
{ nq_choice != "":
    ~ add_clue("oa_list_gidon", "On the follower's list: Gidon, the smuggler at the reeds.")
}
-> oa_down_talk

= oa_choose
* [Kill him.]
    ~ oa_follower = "killed"
    // On camera, in the player's control. The follower grabs for his knife in the grass, and the player has to finish it himself. Afterward, the grove is very quiet.
    -> END
* [Tie him to a tree and leave him for morning.]
    ~ oa_follower = "tied"
    "They'll find me. And they'll ask who tied the knots." #speaker:kastor #tone:resigned
    "Let them ask." #speaker:player #tone:flat
    -> END
* ["Go back to Scythopolis. Tonight. Don't come back."]
    "Go back to Scythopolis. Tonight. Don't come back." #speaker:player #tone:low, shaking
    ~ oa_follower = "spared"
    "...Scythopolis. My mother will be surprised." #speaker:kastor #tone:stunned, getting up slowly
    // He goes down the hill without looking back.
    -> END
