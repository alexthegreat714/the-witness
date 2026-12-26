// ACT 1 MAIN MISSION (outlaw road): NO QUESTIONS ASKED
// Starts at the reeds of the inlet east of town, on a night with no moon, where the lake smugglers land.
// Only open if the player still has Ezra's tablet (ezra_alive and not gave_menahem_tablet).
VAR nq_choice = ""
VAR nq_told_buyer = false

=== nq_reeds ===
// The reeds. A flat-bottomed boat, four men and a mule. Their leader, Gidon, is wiry and missing two fingers.
"You're the fisherman's boy. Word is you've got something with the booth's mark on it." #speaker:gidon #tone:low, amused
"Let's see it." #speaker:gidon #tone:casual, hand out
// The player shows him the tablet, without letting go of it.
"Mm. Greek. Numbers. I can't read it, but I know a man in Hippos who can, and he pays for anything with the tetrarch's name on it." #speaker:gidon #tone:interested
"So. I give you four denarii now, and it's mine. Or you come across with us tonight and sell it to him yourself. He pays more. The lake takes a cut." #speaker:gidon #tone:businesslike
-> nq_reeds_talk

= nq_reeds_talk
* ["How did you hear about it?"]
    "How did you hear about it?" #speaker:player #tone:suspicious
    "Boats talk. Fishermen talk more than boats." #speaker:gidon #tone:dry
    -> nq_reeds_talk
* ["Who's the man in Hippos?"]
    "Who's the man in Hippos?" #speaker:player #tone:wary
    "A Greek with a lot of money and no questions. That's all you need to know about him." #speaker:gidon #tone:flat
    -> nq_reeds_talk
* ["How big is the lake's cut?"]
    "How big is the lake's cut?" #speaker:player #tone:practical
    "Three. From whatever he pays you. Fair's fair." #speaker:gidon #tone:grinning
    -> nq_reeds_talk
* ["What happened to your fingers?"]
    "What happened to your fingers?" #speaker:player #tone:curious
    "A toll man in Philip's country asked too many questions. I answered him." #speaker:gidon #tone:light, not a joke
    -> nq_reeds_talk
+ [Decide.]
    -> nq_reeds_choose

= nq_reeds_choose
* ["Four denarii. Take it."]
    "Four denarii. Take it." #speaker:player #tone:flat
    ~ nq_choice = "sold"
    "Smart. A bird in the hand." #speaker:gidon #tone:pleased, pocketing it
    ~ add_clue("nq_sold", "Sold the tablet to Gidon the smuggler for four denarii. He said a man in Hippos pays for anything with the tetrarch's name on it.")
    -> END
* ["Six, not four."]
    "Six, not four." #speaker:player #tone:bargaining
    "Five. And only because I like your face." #speaker:gidon #tone:amused
    ~ nq_choice = "sold"
    ~ add_clue("nq_sold", "Sold the tablet to Gidon the smuggler for five denarii. He said a man in Hippos pays for anything with the tetrarch's name on it.")
    -> END
* ["I'll come across."]
    "I'll come across." #speaker:player #tone:steady
    ~ nq_choice = "run"
    "Then get in and keep your head down." #speaker:gidon #tone:brisk
    -> DONE
+ ["Neither. It stays with me."]
    "Neither. It stays with me." #speaker:player #tone:firm
    ~ nq_choice = "kept"
    "Suit yourself. We land here when there's no moon. If you change your mind." #speaker:gidon #tone:shrugging
    -> END

=== nq_crossing ===
// The crossing in the dark, oars muffled with rags. The smugglers talk low.
{shuffle:
- "Hippos lights. Steer for the second one, not the first." #speaker:pallu #whisper #tone:low, steady
- "No moon, no patrol. Herod's men don't like rowing blind." #speaker:pallu #whisper #tone:dry
- "Quiet. Sound carries on still water." #speaker:gidon #whisper #tone:sharp
}
-> DONE

=== nq_buyer ===
// A cove under Hippos. A man in a good Greek cloak waits with a shuttered lamp and a slave holding a box.
"The fisherman. Show me." #speaker:zimri #tone:cultured, impatient
// He reads the tablet by the lamp, for a long time, and says nothing about what it says.
"Where did you get this?" #speaker:zimri #tone:sharp, looking up
* ["Out of the lake."]
    "Out of the lake." #speaker:player #tone:flat, giving nothing
    "...Of course you did." #speaker:zimri #tone:dry
* ["From a rebel we pulled out of the water. He stole it from the booth."]
    "From a rebel we pulled out of the water. He stole it from the booth." #speaker:player #tone:honest
    ~ nq_told_buyer = true
    "Then your rebel did good work." #speaker:zimri #tone:interested
* ["Does it matter to the price?"]
    "Does it matter to the price?" #speaker:player #tone:cool
    "To the price? No. To me, a little." #speaker:zimri #tone:faintly amused
- -> nq_buyer_talk

= nq_buyer_talk
* ["Who are you?"]
    "Who are you?" #speaker:player #tone:wary
    "A man who buys things. Tonight, from you." #speaker:zimri #tone:smooth
    -> nq_buyer_talk
* ["What will you do with it?"]
    "What will you do with it?" #speaker:player #tone:careful
    "Read it again. Slowly. In better light." #speaker:zimri #tone:dry
    -> nq_buyer_talk
+ ["Name your price."]
    "Name your price." #speaker:player #tone:steady
    -> nq_buyer_pay

= nq_buyer_pay
"Ten denarii." #speaker:zimri #tone:businesslike
// The slave opens the box. Gidon takes three before the coins reach the player's hand.
"The lake takes its share." #speaker:gidon #tone:grinning
~ add_clue("nq_buyer", "A Greek buyer under Hippos paid ten denarii for the tablet, more than Gidon offered. He read it a long time before he paid.")
-> DONE

=== nq_home ===
// Back in the reeds before dawn.
"Not bad for a fisherman. If you ever want to row for us again, we land here when there's no moon." #speaker:gidon #tone:friendly, offhand
* ["Maybe I will."]
    "Maybe I will." #speaker:player #tone:tired, half smiling
    "Ha! They all say maybe." #speaker:gidon #tone:laughing
* ["Once was enough."]
    "Once was enough." #speaker:player #tone:flat
    "That's what I said. Twenty years ago." #speaker:gidon #tone:amused
* [Nod and walk home.]
- -> END
