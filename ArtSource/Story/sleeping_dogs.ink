// ACT 2 MAIN MISSION (Thread 1: Who Talked?): SLEEPING DOGS
// Opens after Old Acquaintance and Drinks Are on Me. The informer is Shiphrah, Natan's mother, if natan_hurt; otherwise Judah the tanner.
// Uses player_name and natan_hurt.

=== sd_money ===
// The player follows the money: whoever has new silver this summer.
{ natan_hurt:
    // Shiphrah at the market, buying oil and a new shawl with silver coins. Last month she sold her loom.
    "Two jugs. The good oil. And the blue one." #speaker:shiphrah #tone:brisk, not meeting the seller's eyes
    "Paying in silver, Shiphrah? Business must be better." #speaker:merab #tone:surprised, curious
    "My sister in Bethsaida sent it. Not that it's your concern." #speaker:shiphrah #tone:sharp
    ~ add_clue("sd_shiphrah", "Shiphrah, Natan's mother, paid in silver at the market. Last month she sold her loom. She says her sister sent it.")
- else:
    // Judah's tannery. A new donkey in the yard, new hides on the beams, and Judah paying his boys in silver.
    "Here. And here. Don't spend it all on wine." #speaker:judah #tone:gruff, generous for once
    "Silver, Judah? Did the hides start growing on trees?" #speaker:zeri #tone:surprised, grinning
    "Get back to work." #speaker:judah #tone:flat
    ~ add_clue("sd_judah", "Judah the tanner has a new donkey and pays his boys in silver this summer.")
}
-> DONE

=== sd_tombs ===
// Night. The tombs cut into the hillside outside town. The player waits among the rocks. Two figures meet by the oldest tomb.
"You're late." #speaker:alkimos #tone:cold, low
{ natan_hurt:
    "My son needed turning in his bed. He can't do it himself anymore." #speaker:shiphrah #tone:bitter, low
    "Names." #speaker:alkimos #tone:bored
    "Abiud is done. Now... the fisherman's boy. Hanan's son. He was with the rebels. Everyone knows it." #speaker:shiphrah #tone:hard, shaking
    "His name's already written. I need new ones." #speaker:alkimos #tone:impatient
    "Then write it twice." #speaker:shiphrah #tone:quiet, venomous
- else:
    "I had a man in the shop. I don't leave the shop with a man in it." #speaker:judah #tone:gruff, low
    "Names." #speaker:alkimos #tone:bored
    "Zebulun the carter. He carried water to the ridge for Menahem's men. And there's a boy from Magdala who sleeps in my drying shed." #speaker:judah #tone:flat, businesslike
    "And Hanan's sons?" #speaker:alkimos #tone:interested
    "...Not them. Not yet. The older one's useful where he is." #speaker:judah #tone:careful
}
~ add_clue("sd_tombs", "At the tombs at night: the informer met Dositheos's man and gave him names.")
* [Stay hidden and listen.]
    "Same place, next new moon." #speaker:alkimos #tone:pocketing a sheet, turning away
* [Back away into the dark.]
    // A loose stone rolls under his heel. Both figures turn.
    "Who's there?!" #speaker:alkimos #tone:sharp
    // A chase through the tombs in the dark. If he's caught, he has to fight free.
- -> sd_after

=== sd_heard ===
// They find him out before they have finished.
"Who's there?!" #speaker:alkimos #tone:sharp
~ add_clue("sd_tombs", "At the tombs at night: the informer met Dositheos's man and gave him names.")
-> sd_after

=== sd_after ===
// Later, alone, on the hill above Capernaum. The lamps of the town below.
{ natan_hurt:
    "Shiphrah. Natan's mother." #speaker:player #whisper #tone:stunned, sick
- else:
    "Judah. All this time." #speaker:player #whisper #tone:cold, quiet
}
* [Look down at the lamps of Capernaum.]
* ["Adonai help me. What do I do with this?"]
    "Adonai help me. What do I do with this?" #speaker:player #whisper #tone:lost
- -> END
