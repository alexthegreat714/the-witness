// ANYTIME SIDE QUEST (around the lake): GILDED CAGE (unique gear)
// Starts in Tiberias, when a servant girl from Antipas's palace stops the player in the fish market.
VAR gc_girl_out = false
=== gc_start ===
// The Tiberias fish market. A girl of fifteen with a palace kitchen apron and a bruised wrist.
"You're from Capernaum? You bring fish to the palace kitchens?" #speaker:noa #tone:quick, frightened, low
"Please. The steward, Glaphyros. He... I can't stay there. I have an aunt in Cana. Please." #speaker:noa #whisper #tone:begging, whispering
-> gc_start_talk
= gc_start_talk
* ["Who are you?"]
"Who are you?" #speaker:player #tone:gentle
"Noa. I scrub pots. My father sold my work for three years. It's been four." #speaker:noa #tone:bitter, quiet
    -> gc_start_talk
* ["Why can't you just walk out?"]
"Why can't you just walk out?" #speaker:player #tone:careful
"The gate guards know every face in the kitchen. Glaphyros told them to watch for mine." #speaker:noa #tone:frightened
    -> gc_start_talk
* ["What's the palace like inside?"]
"What's the palace like inside?" #speaker:player #tone:curious
"Gold everywhere. And animals painted on the walls. Lions, birds. The cook spits when she passes them." #speaker:noa #tone:matter-of-fact
    ~ add_clue("gc_animals", "Noa: Antipas's palace in Tiberias has animals painted on the walls. The cook spits when she passes them.")
    -> gc_start_talk
+ ["Tomorrow. When I bring the fish."]
"Tomorrow. When I bring the fish." #speaker:player #tone:low, decided
"The kitchen door, at the bottom of the hill. After the noon meal, when they sleep." #speaker:noa #tone:urgent, hopeful
    -> DONE
=== gc_kitchens ===
// The palace kitchens, after the noon meal. Cooks asleep on sacks. The player carries in a basket of fish and doesn't carry it out.
"Fish man! Put it on the cold slab, not the floor!" #speaker:kallisto #tone:sleepy, irritated
"Through there. Past the lions. Quiet." #speaker:noa #whisper #tone:tense
-> DONE
=== gc_steward ===
// Glaphyros's room off the kitchens. A chest under the window, a ledger on the table. Noa stands at the door, watching the corridor.
"His chest. He keeps what he steals from the master in there. Take something. Take everything." #speaker:noa #whisper #tone:fierce
// Inside the chest: silver cups, and a gilded dagger with Herod's eagle on the hilt.
* [Take the dagger.]
    ~ add_clue("gc_dagger", "A gilded Herodian dagger from the chest of Glaphyros, steward of Antipas's palace.")
// The player slides it into his belt.
* [Take nothing. Just get her out.]
"Leave it. We're going." #speaker:player #whisper #tone:firm
* [Leave his ledger open on the table, for the master to find.]
// The ledger lies open at a column of silver cups that never reached the master's table.
- -> gc_out
=== gc_out ===
// The kitchen door, the hill, the road. Noa doesn't stop running until the palace is out of sight.
~ gc_girl_out = true
"Cana is that way. Isn't it? Isn't it that way?" #speaker:noa #tone:breathless, laughing, crying
* ["That way. Three hours, if you walk fast."]
"That way. Three hours, if you walk fast." #speaker:player #tone:warm
"I'll run." #speaker:noa #tone:fierce
* ["I'll walk you as far as the hills."]
"I'll walk you as far as the hills." #speaker:player #tone:steady
"...Thank you. I don't know your name." #speaker:noa #tone:shy
"{player_name}." #speaker:player #tone:gentle
* [Point the way, and say nothing.]
// She goes, and looks back once, at the top of the road.
- -> END
