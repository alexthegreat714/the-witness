// ACT 2 MAIN MISSION (Thread 1: Who Talked?): DRINKS ARE ON ME
// Starts at the harbor wine stall, where a friendly stranger has been buying drinks all summer.
// Uses player_name and ig_greek_lessons.
VAR dam_woke_agent = false
VAR dam_own_name = false
=== dam_harbor ===
// The wine stall at the harbor. A well-dressed, easy-smiling man calls himself Nikanor and buys for anyone who sits.
"Sit, sit! A fisherman with a dry throat in a dry summer. Wine for my friend!" #speaker:nikanor #tone:warm, expansive
-> dam_harbor_talk
= dam_harbor_talk
* ["What brings a wine trader to Capernaum?"]
"What brings a wine trader to Capernaum?" #speaker:player #tone:casual
"Thirsty fishermen. Where else would a wine trader go?" #speaker:nikanor #tone:laughing
    -> dam_harbor_talk
* ["You buy a lot of wine for a man selling it."]
"You buy a lot of wine for a man selling it." #speaker:player #tone:dry
"A man who buys makes friends. A man with friends sells. Simple." #speaker:nikanor #tone:smooth
    -> dam_harbor_talk
* [Let him do the talking.]
"Tell me, do the men here go down to the Jordan? To hear this prophet everyone talks about?" #speaker:nikanor #tone:light, too light
"Some do, I hear. Who, I wonder? Just curious." #speaker:nikanor #tone:casual, watching him
    ~ add_clue("dam_jordan", "Nikanor the wine trader asked which Capernaum men go down to the Jordan to hear the prophet.")
    -> dam_harbor_talk
+ ["Thanks for the wine."]
"Thanks for the wine." #speaker:player #tone:easy, getting up
"Anytime, friend. I'm always here." #speaker:nikanor #tone:warm
    -> DONE
=== dam_road ===
// Dusk. Nikanor leaves the harbor on foot, south toward Tiberias. The player follows at a distance.
{shuffle:
- "Not too close. Let him think he's alone." #speaker:player #whisper #tone:focused
- "He's turning off. The inn at the crossroads." #speaker:player #whisper #tone:low
}
-> DONE
=== dam_inn ===
// A crowded inn. Travelers sleep in rows on the floor of the big room. Nikanor sleeps against the wall with a satchel under his head.
// The player has to step between sleepers in the dark and slide the satchel out without waking anyone. He only wakes if the player makes a mistake.
"...Mm." #speaker:nikanor #tone:asleep, stirring
-> DONE
=== dam_woken ===
// If the player makes a noise.
~ dam_woke_agent = true
"Thief! Thief! My satchel!" #speaker:nikanor #tone:shouting, scrambling up
// The inn erupts. The player has to get out through the yard and away into the dark.
-> DONE
=== dam_list ===
// Outside, by moonlight, the player opens the satchel. Sheets of names. Capernaum names. Abiud's is struck through.
{ig_greek_lessons:
"Greek. 'Men of Capernaum who go out to the Jordan.' Abiud. Zebulun the carter. ...{player_name}, son of Hanan." #speaker:player #whisper #tone:reading slowly, going cold
- else:
"Names. I can read names. Abiud. Zebulun the carter. ...{player_name}, son of Hanan." #speaker:player #whisper #tone:reading slowly, going cold
}
~ dam_own_name = true
~ add_clue("dam_list", "Nikanor's satchel: lists of Capernaum men. Abiud's name is struck through. My own name is on it.")
// Under the sheets, a sealed letter. The wax seal isn't the tetrarch's.
~ add_clue("dam_seal", "A sealed letter in Nikanor's satchel. The seal isn't Antipas's. It's one I haven't seen before.")
* [Take the lists.]
// Nikanor will wake to an empty satchel.
* [Strike your own name from the list with a burnt stick.]
// A black line through his own name. It won't fool anyone who reads closely.
* [Put everything back exactly as it was.]
// If he hasn't woken, Nikanor will never know.
- -> END
