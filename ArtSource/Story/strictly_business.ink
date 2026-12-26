// SIDE QUEST: STRICTLY BUSINESS (Judah's night runs)
// Starts at Judah's tannery, past the east edge of town.
// Uses player_name and trust_eleazar.
VAR sb_choice = ""

=== sb_offer ===
// The tannery. The smell hits before the door does. Judah is scraping a hide over a beam.
"Eleazar says you can row and keep your mouth shut. Can you?" #speaker:judah #tone:gruff, not looking up
"Depends what I'm rowing." #speaker:player #tone:wary
"Hides. Good leather, for a buyer near Hippos who doesn't like paying Herod's tolls. Neither do I." #speaker:judah #tone:dry, matter-of-fact
"A night's rowing, a cove under the cliffs, and a denarius in your hand by morning." #speaker:judah #tone:businesslike
-> sb_offer_talk

= sb_offer_talk
* ["Why me?"]
    "Why me?" #speaker:player #tone:wary
    "Eleazar vouches for you. And you're poor enough to be careful." #speaker:judah #tone:blunt
    -> sb_offer_talk
* ["What if a patrol stops me?"]
    "What if a patrol stops me?" #speaker:player #tone:practical
    "You're a fisherman out late. Act like one. And don't row like you're running." #speaker:judah #tone:dry
    -> sb_offer_talk
* ["How long have you known my brother?"]
    "How long have you known my brother?" #speaker:player #tone:curious
    "Since he was this high and stealing scraps of leather off my floor." #speaker:judah #tone:gruff, almost fond
    -> sb_offer_talk
+ ["I'll do it."]
    "I'll do it." #speaker:player #tone:steady
    "Good. My skiff's on the shore below the tannery. Go after moonset." #speaker:judah #tone:satisfied, brief
+ ["Only hides?"]
    "Only hides?" #speaker:player #tone:suspicious
    "Only hides. Open one if you like. Then fold it back the way you found it." #speaker:judah #tone:flat, unbothered
    "...Fine. After moonset." #speaker:player #tone:reluctant
- -> DONE

=== sb_run1 ===
// The first run. A dark cove under the cliffs below Hippos. A man waits with a shuttered lamp.
"Who sent you?" #speaker:lemuel #whisper #tone:low, cautious
"The tanner." #speaker:player #whisper #tone:low
"Then the leather's good. Here. Tell him the same night next week." #speaker:lemuel #whisper #tone:brisk, relieved
// The player rows home. Back at the tannery at dawn.
"No trouble? Good. Here's your denarius. Same night next week." #speaker:judah #tone:pleased, gruff
-> DONE

=== sb_run2 ===
// The second run. Halfway across, a lamp swings toward the skiff out of the dark.
"Patrol boat. Herod's." #speaker:player #whisper #tone:tense, to himself
// The player has to lose them in the dark. Being caught ends the run.
"Who's out there? Show yourself!" #speaker:soldier #tone:shouting across the water
// When the player escapes:
"Too close. Way too close." #speaker:player #whisper #tone:shaky, breathing hard
-> DONE

=== sb_run2_after ===
// Back at the tannery at dawn.
"A patrol boat? On the Hippos side? Bad luck, that's all. They go where they like." #speaker:judah #tone:calm, too calm
"You don't seem surprised." #speaker:player #tone:watching him
"Nothing about Herod surprises me anymore. Same night next week." #speaker:judah #tone:shrugging, turning back to his hides
* ["Someone knew we'd be out there."]
    "Someone knew we'd be out there." #speaker:player #tone:low
    "Someone always knows something. That's Galilee." #speaker:judah #tone:not looking up
* [Let it go.]
- ~ add_clue("sb_patrol", "Second run: a patrol boat on the Hippos side. Judah didn't seem surprised.")
-> DONE

=== sb_run3 ===
// The third run. The cove. No lamp is waiting. The buyer lies face down at the waterline.
"Hello? ...Oh, No." #speaker:player #whisper #tone:uneasy, then horrified
// Torches flare along the cliff path. Herodian soldiers come down to the beach.
"Right where we were told. Drop the oars!" #speaker:kallias #tone:loud, satisfied, commanding
~ add_clue("sb_cove", "Third run: the buyer dead at the cove. The officer said, \"Right where we were told.\"")
// The player escapes by water or fights his way out. Being caught ends the run.
-> DONE

=== sb_aftermath ===
// Back at the tannery. Judah looks up from his work, and for a moment he doesn't move.
"You're... back. Good. Good." #speaker:judah #tone:startled, covering it fast
~ add_clue("sb_judah", "Judah looked startled to see me come back.")
"The buyer's dead. Herodians were waiting at the cove. They said they'd been told where." #speaker:player #tone:cold, angry
"Then someone in Hippos has a loose mouth. Not my business." #speaker:judah #tone:dismissive, careful
// The player decides what to do with what he knows: tell Eleazar (sb_tell_eleazar), confront Judah (sb_confront_judah), or keep quiet (the game runs sb_keep_quiet when the quest closes without either).
-> DONE

=== sb_tell_eleazar ===
// The player finds Eleazar and tells him.
"Judah's been selling us out. The Herodians knew where the buyer would be. Only Judah knew." #speaker:player #tone:urgent, low
~ sb_choice = "told_eleazar"
{ trust_eleazar >= 1:
    "...Judah. He's been with us since before you could walk." #speaker:eleazar #tone:shaken, quiet
    "I'll watch him. Don't tell anyone else." #speaker:eleazar #tone:hard, decided
    -> sb_tell_after
- else:
    "Judah? He's fought for us for years. What have you done?" #speaker:eleazar #tone:angry, dismissive
    "Watch your mouth, little brother. That kind of talk gets men killed." #speaker:eleazar #tone:warning, cold
}
-> DONE

= sb_tell_after
* ["What will you do to him?"]
    "What will you do to him?" #speaker:player #tone:uneasy
    "Watch him. For now. That's all you need to know." #speaker:eleazar #tone:closed
* [Nod.]
- -> DONE

=== sb_confront_judah ===
// The player confronts Judah at the tannery.
"You told them. The patrol boat, the cove. You sold him to Herod." #speaker:player #tone:furious, quiet
~ sb_choice = "confronted_judah"
"Herodians get lucky, boy. Same as fishermen." #speaker:judah #tone:calm, scraping a hide
"Be careful who you accuse in a small town. Everyone here has a brother, and every brother has a knife." #speaker:judah #tone:soft, dangerous
* ["Is that a threat?"]
    "Is that a threat?" #speaker:player #tone:hard
    "It's a proverb. Write it down, if you can write." #speaker:judah #tone:mild, contemptuous
* ["I also have a brother."]
    "I also have a brother." #speaker:player #tone:cold
    // Judah's scraper stops, just for a moment.
    "...So you do." #speaker:judah #tone:quiet
* [Walk out.]
- -> DONE

=== sb_keep_quiet ===
// The player says nothing to anyone.
~ sb_choice = "kept_quiet"
-> DONE
