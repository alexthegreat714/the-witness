// ANYTIME SIDE QUEST (around the lake): STICKS AND STONES (teacher: sling)
// Starts in the hills above Capernaum, where a shepherd's flock is being harried by jackals the drought has driven down.
VAR sst_lessons = false
=== sst_start ===
// A hillside fold. A wiry old shepherd, Ehud, stands over a dead lamb. He holds his sling in his left hand.
"Jackals. The drought's driven them out of the wadis. Three lambs this week." #speaker:ehud #tone:grim, flat
"I can hit one. I can't hit a pack, at night, by myself." #speaker:ehud #tone:matter-of-fact
-> sst_start_talk
= sst_start_talk
* ["You sling left-handed."]
"You sling left-handed." #speaker:player #tone:curious
"So did the best of Benjamin. Seven hundred of them, and every one could split a hair. My grandfather said so, and his grandfather." #speaker:ehud #tone:proud, dry
    -> sst_start_talk
* ["How many are there?"]
"How many are there?" #speaker:player #tone:practical
"Six. Maybe seven. One with a torn ear leads them. Kill him and the rest go back to the wadis." #speaker:ehud #tone:certain
    ~ add_clue("sst_ear", "Ehud: six or seven jackals. The leader has a torn ear.")
    -> sst_start_talk
* ["Can you teach me to sling?"]
"Can you teach me to sling?" #speaker:player #tone:interested
"I can teach anyone to sling. Teaching them to hit something takes longer." #speaker:ehud #tone:amused
    -> sst_start_talk
+ ["I'll help you."]
"I'll help you." #speaker:player #tone:steady
"Good. Tonight. Bring stones. Round ones, from the stream. Not those sharp things you fishermen throw at gulls." #speaker:ehud #tone:brisk
    -> DONE
=== sst_lesson ===
// Between nights, Ehud teaches the player on the hillside.
~ sst_lessons = true
{stopping:
- "Not your arm. Your hips. The arm only finishes what the hips started." #speaker:ehud #tone:teaching, patient
- "Let go when the stone is looking at him. Not before. Not after." #speaker:ehud #tone:intent
- "You hit the sheep. You hit my sheep. Again." #speaker:ehud #tone:flat, long-suffering
- "Ha! There! That's a stone that meant it." #speaker:ehud #tone:pleased
}
-> DONE
=== sst_hunt ===
// Night on the hillside. Eyes in the dark around the fold.
{stopping:
- "They know we're here. They're testing us." #speaker:ehud #whisper #tone:grim
- "Two on the left. Don't move. Let them come closer." #speaker:player #whisper #tone:tense
- "There. By the rocks. Wait for the torn ear." #speaker:ehud #whisper #tone:focused
}
-> DONE
=== sst_end ===
// Dawn after the last night. The torn-eared jackal lies in the grass. The rest of the pack is gone.
"Gone back to the wadis. They'll stay there now." #speaker:ehud #tone:tired, satisfied
"Here. Your own sling. My grandfather's wool, my braiding. Don't hit any more sheep with it." #speaker:ehud #tone:gruff, handing it over
* ["I'll take care of it."]
"I'll take care of it." #speaker:player #tone:sincere
"Take care of your aim. The sling can look after itself." #speaker:ehud #tone:dry
* ["Seven hundred of Benjamin, and now one fisherman."]
"Seven hundred of Benjamin, and now one fisherman." #speaker:player #tone:grinning
"Seven hundred and a half. You're not there yet." #speaker:ehud #tone:amused
* [Bow your head and take it.]
// Ehud nods once, and goes back to counting his sheep.
- -> END
