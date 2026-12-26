// ACT 2 ROAD JOB (outlaw road): CLEAN HOUSE
// Starts at the customs booth, where the player overhears soldiers planning a sweep.
// Uses player_name and trust_eleazar.
VAR ch_moved = false
// The game says which of the three he mutters.
VAR ch_line = 0
=== ch_overhear ===
// The booth at midday. Two soldiers lounge in the shade, bored.
"Tomorrow at first light. The old winepress on the Chorazin road. Dositheos says there's iron under it." #speaker:soldier #tone:low, bored
"Iron under a winepress. Next he'll say there's wine under the synagogue." #speaker:soldier #tone:yawning
~ add_clue("ch_sweep", "Soldiers at the booth: a sweep at first light tomorrow, at the old winepress on the Chorazin road. \"Dositheos says there's iron under it.\"")
-> DONE
=== ch_eleazar ===
// Evening. Eleazar mending a net on the shore, alone. He doesn't look up.
"If you've come to talk, talk to someone else." #speaker:eleazar #tone:cold
-> ch_eleazar_talk
= ch_eleazar_talk
* ["They're sweeping the old winepress at first light."]
"They're sweeping the old winepress at first light." #speaker:player #tone:low, urgent
// Eleazar's hands stop on the net.
"...Who told you there was anything at the winepress?" #speaker:eleazar #tone:very quiet, dangerous
    -> ch_eleazar_talk
* ["I didn't give anyone's name. Not Abiud's. Not anyone's."]
"I didn't give anyone's name. Not Abiud's. Not anyone's." #speaker:player #tone:steady
"Everyone says that. Abiud's in a cell in Tiberias, and everyone says that." #speaker:eleazar #tone:bitter
    -> ch_eleazar_talk
* ["You used to trust me."]
"You used to trust me." #speaker:player #tone:hurt
"I used to trust a lot of people." #speaker:eleazar #tone:flat
    -> ch_eleazar_talk
+ ["Then I'll move it myself."]
"Then I'll move it myself." #speaker:player #tone:decided
"...You do that. And if soldiers are waiting for you, I'll know why." #speaker:eleazar #tone:hard, turning back to the net
    -> DONE
+ [Walk away.]
    -> DONE
=== ch_cache ===
// Night. The ruined winepress on the Chorazin road. Under the treading floor, a cistern full of wrapped blades.
// The player moves the bundles to a new hiding place: a cistern, a dry well, a roof, a grain pit, or the lake. A borrowed donkey helps, and makes noise.
{ ch_line:
- 0: "Quiet. Quiet, you stupid animal." #speaker:player #whisper #tone:tense, to the donkey
- 1: "Two more. Two more and done." #speaker:player #whisper #tone:straining
- 2: "Lamp on the road. Down. Get down." #speaker:player #whisper #tone:sharp
}
-> DONE
=== ch_sweep ===
// First light, from a hill above the road. Soldiers tear up the treading floor of the winepress. Nothing.
"Empty! Dust and rats!" #speaker:soldier #tone:shouting, disgusted
"Somebody moved it. Somebody knew." #speaker:kallias #tone:cold, looking around the hills
~ ch_moved = true
-> DONE
=== ch_after ===
// That evening. Eleazar finds the player behind the salting shed.
"The winepress was empty this morning. Soldiers everywhere, and nothing to find." #speaker:eleazar #tone:quiet, wary
"Where is it?" #speaker:eleazar #tone:low
* ["Safe. I'll show you when I know you trust me."]
"Safe. I'll show you when I know you trust me." #speaker:player #tone:steady
"...That's fair. That's more than fair." #speaker:eleazar #tone:grudging, ashamed
* [Tell him where.]
"Where?" #speaker:eleazar #tone:urgent
"Come. I'll show you." #speaker:player #whisper #tone:low
"...Good place. Better than mine." #speaker:eleazar #tone:surprised
* ["Ask me if I talked to the soldiers."]
"Ask me if I talked to the soldiers." #speaker:player #tone:bitter
"...I'm not asking. Not anymore." #speaker:eleazar #tone:quiet
- ~ trust_eleazar += 1
"I was wrong about you. I'll say it once, so listen." #speaker:eleazar #tone:rough, not looking at him
-> END
