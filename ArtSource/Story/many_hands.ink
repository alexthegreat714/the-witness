// SIDE QUEST: MANY HANDS (the olive press)
// Starts at Benjamin's olive press at the edge of town.
// Sets natan_hurt (declared in Neck and Neck).
VAR mh_choice = ""

=== mh_start ===
// The press house. A huge old beam lies on the floor, split along its length.
"The great beam's finished. Forty years it pressed my olives, and now look at it." #speaker:benjamin #tone:sad, businesslike
"New beam in before the pressing season. Cut it, shape it, haul it up, set the stones. You and Natan, a denarius a day each." #speaker:benjamin #tone:brisk
"A denarius a day! We'll be rich men." #speaker:natan #tone:grinning, nudging the player
-> mh_start_talk

= mh_start_talk
* ["Why not hire a carpenter?"]
    "Why not hire a carpenter?" #speaker:player #tone:curious
    "Carpenters cost three denarii a day and drink my oil. You two only eat my bread." #speaker:benjamin #tone:dry
    -> mh_start_talk
* ["How do two men lift a beam like that?"]
    "How do two men lift a beam like that?" #speaker:player #tone:doubtful, looking at it
    "Ropes, levers, and young backs. Mostly young backs." #speaker:benjamin #tone:cheerful
    "Mostly your back. I'll do the levers." #speaker:natan #tone:grinning
    -> mh_start_talk
* ["What happened to the old one?"]
    "What happened to the old one?" #speaker:player #tone:interested
    "Forty years of olives happened. Everything splits in the end, boy. Wood, stone, men." #speaker:benjamin #tone:philosophical, patting it
    -> mh_start_talk
+ ["We'll do it."]
    "We'll do it." #speaker:player #tone:easy
    "Rich men, {player_name}. Rich men." #speaker:natan #tone:delighted
    -> DONE
+ ["Not this week."]
    "Not this week." #speaker:player #tone:apologetic
    "The olives won't wait forever. Neither will I." #speaker:benjamin #tone:grumbling
    -> DONE

=== mh_crack ===
// While the player and Natan are working, Benjamin drags out a second old beam from behind the press house.
"Here's the thing. This one's sound enough. From my father's press. Use it, and we save the price of new timber." #speaker:benjamin #tone:persuasive, a little guilty
// The player looks closely. A thin crack runs deep along the grain.
"There's a crack in it. Here, along the grain." #speaker:player #tone:frowning
"A little crack. Oak holds. Finish by the Sabbath and there's an extra denarius for each of you." #speaker:benjamin #tone:dismissive, smiling
"An extra denarius!" #speaker:natan #tone:delighted
* ["Fine. We'll use it."]
    "Fine. We'll use it." #speaker:player #tone:uneasy, giving in
    ~ mh_choice = "cut_corners"
    -> mh_snap
* ["It'll snap under the stones. Buy new timber. Take it out of my pay."]
    "It'll snap under the stones. Buy new timber. Take it out of my pay." #speaker:player #tone:firm
    ~ mh_choice = "replaced"
    "...Out of your pay? You're serious." #speaker:benjamin #tone:surprised, grudging
    "Fine. New timber. Your pay, not mine." #speaker:benjamin #tone:sour
    -> mh_sound
* [Say nothing. Swap in the new beam at night.]
    ~ mh_choice = "swapped"
    // The player swaps the beams in the dark without Benjamin seeing. Being caught means a scolding and docked pay.
    -> mh_sound
* ["I'm not putting that beam up. Find someone else."]
    "I'm not putting that beam up. Find someone else." #speaker:player #tone:angry, walking out
    ~ mh_choice = "walked_off"
    "There's always someone else! Natan, you staying?" #speaker:benjamin #tone:annoyed
    "...A denarius is a denarius. Sorry, {player_name}." #speaker:natan #tone:embarrassed, staying
    -> mh_walked

=== mh_snap ===
// The test. The stones are lowered onto the beam. Natan is underneath, checking the pegs.
"Lower! Lower! Good!" #speaker:benjamin #tone:shouting directions
// A crack like a thunderclap. The beam splits and falls.
"Natan! NATAN!" #speaker:player #tone:screaming
"I can't... I can't feel my legs. {player_name}, I can't feel my legs." #speaker:natan #tone:shock, very quiet
~ natan_hurt = true
* [Throw your weight against the beam.]
    "Help me! Lift! Lift!" #speaker:player #tone:straining, desperate
    "I... the beam... oak holds. Oak always holds." #speaker:benjamin #tone:dazed, frozen
* [Kneel and hold his hand.]
    "Don't move. Don't move, Natan. I'm here." #speaker:player #tone:shaking, gentle
    "Where else would I go?" #speaker:natan #tone:faint, trying to joke
* ["Benjamin! Get help! Run!"]
    "Benjamin! Get help! Run!" #speaker:player #tone:screaming
    // Benjamin stares at the broken beam, then stumbles out the door.
- -> DONE

=== mh_sound ===
// The test. The stones come down on the new beam. It groans and holds.
"She holds! Listen to her. Like the old days." #speaker:benjamin #tone:proud, relieved
"Rich men, I told you." #speaker:natan #tone:laughing, wiping sweat
-> DONE

=== mh_walked ===
// A week later. News runs through town before the player even reaches the press.
"The beam at Benjamin's press broke. It came down on Natan." #speaker:townsfolk #tone:shocked, hushed
~ natan_hurt = true
-> DONE

=== mh_mother ===
// Only if the player cut corners. Natan's mother, at her door.
"You put him under that beam. You knew. Everyone says you saw the crack." #speaker:shiphrah #tone:shaking with grief and anger
"He won't hear a word against you. So I'll say it. Don't come to this house again." #speaker:shiphrah #tone:cold, final
* ["You're right. I saw it."]
    "You're right. I saw it." #speaker:player #tone:quiet, not looking away
    "...Then you know why." #speaker:shiphrah #tone:trembling, closing the door
* ["I'm sorry. I'm so sorry."]
    "I'm sorry. I'm so sorry." #speaker:player #tone:broken
    "Sorry won't carry him to the boat." #speaker:shiphrah #tone:bitter, closing the door
* [Say nothing and go.]
- -> DONE

=== mh_natan_after ===
// Natan, carried out to sit in the sun by his door.
{ natan_hurt:
    -> mh_natan_hurt
- else:
    "Pressing season starts next week. Benjamin says we can work the stones. Rich men, {player_name}." #speaker:natan #tone:cheerful
}
-> DONE

= mh_natan_hurt
"Don't look like that. It was the beam. Nobody did it." #speaker:natan #tone:tired, trying to smile
* {mh_choice == "cut_corners"} ["It was me. I saw the crack, and I let it go."]
    "It was me. I saw the crack, and I let it go." #speaker:player #tone:low, heavy
    "I saw it too. I wanted the denarius. So did you. That's all." #speaker:natan #tone:quiet, honest
* {mh_choice == "walked_off"} ["I should have stayed."]
    "I should have stayed." #speaker:player #tone:heavy
    "And then there'd be two of us in the sun. Sit down, you're blocking it." #speaker:natan #tone:wry
* ["Does it hurt?"]
    "Does it hurt?" #speaker:player #tone:gentle
    "Not where it should. That's the trouble." #speaker:natan #tone:flat, then a small laugh
* [Sit down beside him in the sun.]
    "That's better. Now we're both lazy." #speaker:natan #tone:warm
- -> DONE
