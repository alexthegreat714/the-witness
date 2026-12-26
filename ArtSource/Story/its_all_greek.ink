// ANYTIME SIDE QUEST: IT'S ALL GREEK (teacher: Greek)
// Starts at the gate of the centurion's house, where a Greek tutor is being dragged out by the household's steward.
VAR ig_greek_lessons = false

=== ig_gate ===
// The centurion's gate. The steward shoves a thin, grey-bearded Greek into the street.
"Thief! A silver cup, gone from the master's table, and only you were in the room!" #speaker:philon #tone:shouting, theatrical
"I teach the master's sons Homer! What would I do with a cup?" #speaker:theodotos #tone:indignant, frightened
"The master is away until the new moon. When he's back, you'll answer to him." #speaker:philon #tone:cold, final
// The steward goes back inside. Theodotos sits on the step, head in his hands.
-> DONE

=== ig_tutor ===
"You're a Jew. You won't even come inside a Gentile's house, so you can't help me." #speaker:theodotos #tone:bitter, tired
-> ig_tutor_talk

= ig_tutor_talk
* ["Tell me what happened first."]
    "Tell me what happened first." #speaker:player #tone:calm
    "The master's feast. I left the room before the cups were cleared. The stable boy came in with the lamps. That's all I know." #speaker:theodotos #tone:remembering, careful
    ~ add_clue("ig_lamps", "Theodotos: he left before the cups were cleared. The stable boy came in with the lamps.")
    -> ig_tutor_talk
* ["Why would they blame you?"]
    "Why would they blame you?" #speaker:player #tone:curious
    "Because I'm a slave who reads. Nobody trusts a slave who reads. They're right not to, mostly." #speaker:theodotos #tone:wry
    -> ig_tutor_talk
* ["What's Homer?"]
    "What's Homer?" #speaker:player #tone:honest
    "A blind man who sang about men who argued for ten years over one woman. Very educational. The boys love the fighting." #speaker:theodotos #tone:dry, warming up
    -> ig_tutor_talk
* ["What happens to you when the master's back?"]
    "What happens to you when the master's back?" #speaker:player #tone:quiet
    "Sold. If he's in a good mood. Tyre, maybe, or the mines." #speaker:theodotos #tone:flat, frightened
    -> ig_tutor_talk
+ ["I'll come inside if that's what it takes."]
    "I'll come inside if that's what it takes." #speaker:player #tone:steady
    "...You would? Then the gods sent a fisherman. Of all things." #speaker:theodotos #tone:astonished, hopeful
    -> DONE
+ ["I can't go in there."]
    "I can't go in there." #speaker:player #tone:uncomfortable
    "No. Of course. Nobody can." #speaker:theodotos #tone:tired, not blaming him
    -> DONE

=== ig_search ===
// Inside the house. No quest marker and no spoken hints. The player looks around while the servants are busy and finds clues for himself:
// horse hair on the dining room floor by the table; new sandals of good leather under the stable boy's bed;
// and, if he asks the cook, the cook mentions that a trader from Tiberias came by yesterday and only talked to the stable boy.
-> DONE

=== ig_clue_hair ===
// The game runs this when the player finds the horse hair.
~ add_clue("ig_hair", "Horse hair on the dining room floor, by the master's table.")
-> DONE

=== ig_clue_sandals ===
// The game runs this when the player finds the sandals.
~ add_clue("ig_sandals", "New sandals of good leather under the stable boy's bed.")
-> DONE

=== ig_cook ===
// If the player asks the cook about the night of the feast.
"The feast? I was up to my elbows in fish sauce all night. Ask the stable boy, he was in and out with the lamps." #speaker:phoebus #tone:harried, busy
"And there was a trader from Tiberias here yesterday. Didn't buy a thing from me. Only wanted the stable boy." #speaker:phoebus #tone:offhand, gossiping
~ add_clue("ig_trader", "The cook: a trader from Tiberias came yesterday and only wanted to talk to the stable boy.")
-> DONE

=== ig_stable_boy ===
// If the player talks to the stable boy. He's brushing a horse that doesn't need brushing.
"I don't know anything about any cup." #speaker:syros #tone:quick, nervous
-> ig_stable_boy_talk

= ig_stable_boy_talk
* ["I didn't ask about a cup."]
    "I didn't ask about a cup." #speaker:player #tone:mild
    "...Everyone's asking about the cup." #speaker:syros #tone:caught, brushing harder
    -> ig_stable_boy_talk
* ["Where were you during the feast?"]
    "Where were you during the feast?" #speaker:player #tone:casual
    "With the horses. Then the lamps. Then the horses again." #speaker:syros #tone:rattling it off
    -> ig_stable_boy_talk
* ["Nice sandals. New?"]
    "Nice sandals. New?" #speaker:player #tone:friendly
    "They were a gift. From my uncle. In Tiberias." #speaker:syros #tone:too fast
    ~ add_clue("ig_uncle", "The stable boy says the new sandals were a gift from his uncle in Tiberias.")
    -> ig_stable_boy_talk
+ [Leave him to his horse.]
    -> DONE

=== ig_reveal ===
// The courtyard. The steward, the stable boy, the cook and Theodotos are all there.
"Well? You've been poking around my master's house all day. Who took it?" #speaker:philon #tone:impatient, skeptical
* ["The stable boy. Search under his bed."]
    "The stable boy. Search under his bed." #speaker:player #tone:steady
    -> ig_right
* ["The cook."]
    "The cook." #speaker:player #tone:uncertain
    "Me? I can't even reach the table over my own belly!" #speaker:phoebus #tone:outraged
    -> ig_wrong
* ["Theodotos. You were right."]
    "Theodotos. You were right." #speaker:player #tone:flat
    -> ig_wrong
* ["I don't know yet."]
    "I don't know yet." #speaker:player #tone:honest
    "Then stop wasting my afternoon." #speaker:philon #tone:dismissive
    -> DONE

=== ig_right ===
// A servant comes back from the stable with the new sandals and a handful of coins.
"Please! Please, he said nobody would know!" #speaker:syros #tone:terrified, crying
"...Theodotos. It seems I owe you an apology. Don't expect a second one." #speaker:philon #tone:stiff, embarrassed
* ["Go easy on the boy. Someone paid him to do it."]
    "Go easy on the boy. Someone paid him to do it." #speaker:player #tone:quiet
    "...The master will decide. But I'll tell him that." #speaker:philon #tone:grudging
* ["Who's he? Who said nobody would know?"]
    "Who's he? Who said nobody would know?" #speaker:player #tone:sharp, to the stable boy
    "The trader. From Tiberias. He said a cup wouldn't be missed in a house this rich." #speaker:syros #tone:sobbing
* [Say nothing.]
- -> DONE

=== ig_wrong ===
"Nonsense. Get out of this house before I have you thrown out too." #speaker:philon #tone:scornful
// Theodotos stays accused. The player can keep looking and try again.
-> DONE

=== ig_lessons ===
// Theodotos, back in his small room in the house.
"You can read a little Greek already, can't you? Numbers, a few signs." #speaker:theodotos #tone:curious, kindly
"Then let's start properly. Alpha. Beta. Gamma. Say it after me." #speaker:theodotos #tone:warm, teacherly
~ ig_greek_lessons = true
"Alpha. Beta. Gamma." #speaker:player #tone:careful, concentrating
"Terrible accent. Wonderful. Again." #speaker:theodotos #tone:delighted
* ["Why are you teaching me?"]
    "Why are you teaching me?" #speaker:player #tone:curious
    "Because you came inside." #speaker:theodotos #tone:simple, warm
* ["Alpha. Beta. Gamma."]
    "Alpha. Beta. Gamma." #speaker:player #tone:trying hard
    "Worse. Somehow worse. We have a lot of work to do." #speaker:theodotos #tone:laughing
* ["Teach me Homer next. The fighting part."]
    "Teach me Homer next. The fighting part." #speaker:player #tone:grinning
    "Ha! You and the master's sons. Letters first, then Achilles." #speaker:theodotos #tone:amused
- -> DONE
