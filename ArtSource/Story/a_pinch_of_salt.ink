// ANYTIME SIDE QUEST: A PINCH OF SALT (better prices)
// Starts at Hyrcanus's fish stall on the Magdala waterfront.
VAR ps_way = ""

=== ps_start ===
// Hyrcanus, the big Magdala fish buyer, stands at an empty stall.
"Look at this. Empty! Every boat from here to Capernaum is selling to the new man down the quay." #speaker:hyrcanus #tone:outraged, theatrical
"He pays a quadrans more for every basket. A quadrans more! He'll ruin himself in a month, and me in two." #speaker:hyrcanus #tone:anxious, sputtering
"Find out who he is. Get rid of him, buy him out, I don't care. Do it, and I'll pay you better than anyone on this lake." #speaker:hyrcanus #tone:urgent, dealmaking
-> ps_start_talk

= ps_start_talk
* ["Why not just pay a quadrans more yourself?"]
    "Why not just pay a quadrans more yourself?" #speaker:player #tone:innocent
    "Because then I'd be paying a quadrans more! Are you mad?" #speaker:hyrcanus #tone:aghast
    -> ps_start_talk
* ["How long have you bought fish here?"]
    "How long have you bought fish here?" #speaker:player #tone:curious
    "Thirty years. My father before me. His father before him. And now some nobody with a borrowed scale!" #speaker:hyrcanus #tone:wounded pride
    -> ps_start_talk
* ["What does 'get rid of him' mean?"]
    "What does 'get rid of him' mean?" #speaker:player #tone:careful
    "It means get rid of him! I'm a fish buyer, not a bandit. Talk to him. Scare him. Whatever fishermen do." #speaker:hyrcanus #tone:flustered
    -> ps_start_talk
+ ["I'll go see him."]
    "I'll go see him." #speaker:player #tone:easy
    "Good! Go! And don't sell him anything on the way!" #speaker:hyrcanus #tone:shouting after him
    -> DONE
+ ["Not my fight."]
    "Not my fight." #speaker:player #tone:shrugging
    "Everything's your fight when you sell fish!" #speaker:hyrcanus #tone:despairing
    -> DONE

=== ps_rival ===
// Down the quay. A young man with a borrowed scale and a stack of baskets, buying fish as fast as boats come in.
"Fresh? I'll take it. A quadrans over Hyrcanus. Next!" #speaker:dan #tone:fast, eager, strained
// Between boats, the player talks to him.
"I owe a man in Tiberias for these baskets and this scale. If I don't buy fast, I don't eat. Neither does my wife." #speaker:dan #tone:tired, honest
"I'm not trying to ruin anyone. I'm trying not to drown." #speaker:dan #tone:quiet, desperate
-> ps_rival_talk

= ps_rival_talk
* ["How long can you keep paying more?"]
    "How long can you keep paying more?" #speaker:player #tone:practical
    "Until the rains. Maybe. If my wife stops eating." #speaker:dan #tone:dark joke, tired
    -> ps_rival_talk
* ["Who do you sell to?"]
    "Who do you sell to?" #speaker:player #tone:curious
    "Anyone. The salters, when they'll have me. Tiberias, when I can carry it there before it turns." #speaker:dan #tone:worn
    -> ps_rival_talk
+ ["Pack up and leave Magdala. Today."]
    "Pack up and leave Magdala. Today." #speaker:player #tone:hard
    ~ ps_way = "run_off"
    "...You're Hyrcanus's man. Fine. Fine. I'll go." #speaker:dan #tone:bitter, defeated
    -> DONE
+ ["Hyrcanus can't buy every boat himself. Work for him, not against him."]
    "Hyrcanus can't buy every boat himself. Work for him, not against him." #speaker:player #tone:reasonable
    ~ ps_way = "partner"
    "Hyrcanus? He'd sooner spit on me." #speaker:dan #tone:doubtful
    "Let me ask him." #speaker:player #tone:confident
    -> DONE
+ [Haggle him down on every basket until he can't keep up.]
    ~ ps_way = "outhaggle"
    "You again? A quadrans less? You're killing me!" #speaker:dan #tone:frustrated, worn down
    -> DONE

=== ps_partner ===
// Back at Hyrcanus's stall, with Dan.
"Him? Work for me? The thief who stole my boats?" #speaker:hyrcanus #tone:outraged
"He buys at the far end of the quay when you can't. You salt it all. You both eat." #speaker:player #tone:patient, persuasive
"...Hmph. A quadrans less than me, and he carries his own baskets." #speaker:hyrcanus #tone:grudging, already calculating
"Done!" #speaker:dan #tone:relieved, overjoyed
"And you don't smile at me like that. It's unsettling." #speaker:hyrcanus #tone:gruff
-> DONE

=== ps_end ===
// Hyrcanus, with his stall full again.
"Look at it! Full! You've got a head on you, Capernaum boy." #speaker:hyrcanus #tone:delighted, booming
"From now on you sell to me, and you get the best price on this lake. And tell the salters I said so." #speaker:hyrcanus #tone:generous, slapping his shoulder
* ["The best price? Say it in front of witnesses."]
    "The best price? Say it in front of witnesses." #speaker:player #tone:grinning
    "The best price! Everyone hear that? ...Within reason." #speaker:hyrcanus #tone:booming, then quieter
* ["What happened to Dan?"]
    "What happened to Dan?" #speaker:player #tone:quiet
    { ps_way == "partner":
        "Down the quay, carrying my baskets and grinning like a fool. He's not bad, that boy." #speaker:hyrcanus #tone:grudging
    - else:
        "Gone. Tiberias, they say. Not my business." #speaker:hyrcanus #tone:shrugging, not looking at him
    }
* [Shake his hand.]
    "Ha! A fisherman's grip. Good. I like a man who means it." #speaker:hyrcanus #tone:pleased
- -> DONE
