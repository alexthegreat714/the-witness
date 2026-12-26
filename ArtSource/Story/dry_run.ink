// ACT 2 ROAD JOB (outlaw road): DRY RUN
// Starts at the reeds on a moonless night, where Gidon the smuggler is loading grain.
// Uses player_name.
VAR dr_way = ""
=== dr_gidon ===
"The fisherman's boy! Back for more? Good. Grain this time. Hippos is dry and rich, Galilee is dry and poor. The lake makes up the difference." #speaker:gidon #tone:cheerful, low
"Twenty sacks, one crossing, three denarii for your back. Interested?" #speaker:gidon #tone:businesslike
-> dr_gidon_talk
= dr_gidon_talk
* ["Whose grain is it?"]
"Whose grain is it?" #speaker:player #tone:suspicious
"A farmer who'd rather sell to Hippos at four than to Capernaum at two. Can you blame him?" #speaker:gidon #tone:shrugging
"Yes." #speaker:player #tone:flat
"Ha! An honest smuggler. Rare as rain this year." #speaker:gidon #tone:laughing
    -> dr_gidon_talk
* ["People here are going hungry."]
"People here are going hungry." #speaker:player #tone:quiet
"People there pay better. That's the whole of it. I don't make the weather." #speaker:gidon #tone:not unkind
    -> dr_gidon_talk
* ["What if a patrol stops us?"]
"What if a patrol stops us?" #speaker:player #tone:practical
"Then we're fishermen with very heavy fish. And we row fast." #speaker:gidon #tone:dry
    -> dr_gidon_talk
+ ["Three denarii. I'll row."]
"Three denarii. I'll row." #speaker:player #tone:decided
    -> DONE
+ ["Not this time."]
"Not this time." #speaker:player #tone:steady
"Suit yourself. No moon, every month. We'll be here." #speaker:gidon #tone:easy
    -> END
=== dr_crossing ===
// The crossing. The boat sits low with grain. Halfway, a patrol lamp swings out of the dark toward them.
"Lamp. Herod's boat. Down, all of you." #speaker:gidon #whisper #tone:sharp
* ["Dump four sacks. We'll be faster."]
"Dump four sacks. We'll be faster." #speaker:player #whisper #tone:urgent
    ~ dr_way = "dumped"
"Four sacks of my money in the lake. ...Do it." #speaker:gidon #whisper #tone:pained
* [Ship oars and drift in the dark.]
    ~ dr_way = "drifted"
// Long seconds. The lamp passes close enough to hear the soldiers talking.
* ["Let me take the skiff and lead them off."]
"Let me take the skiff and lead them off." #speaker:player #whisper #tone:bold
    ~ dr_way = "decoy"
"...You're mad. Go." #speaker:gidon #whisper #tone:half laughing
// The player rows away loudly, and the patrol follows him into the dark.
- -> DONE
=== dr_hippos ===
// The cove under Hippos. A merchant's men unload the grain by lamplight.
"Twenty sacks? I count sixteen." #speaker:demetrios #tone:cold
{ dr_way == "dumped":
    "The lake was hungry too." #speaker:gidon #tone:dry
- else:
"Then count again. Slowly." #speaker:gidon #tone:hard
}
"Your share, fisherman." #speaker:gidon #tone:counting coins into his hand
* [Take it.]
* ["Keep one. For the sacks we lost."]
"Keep one. For the sacks we lost." #speaker:player #tone:fair
"Ha! Honest and generous. You'll never be rich." #speaker:gidon #tone:amused, touched
* ["Next time, the grain goes to Capernaum."]
"Next time, the grain goes to Capernaum." #speaker:player #tone:flat
"Next time, Capernaum can pay four." #speaker:gidon #tone:shrugging
- -> END
