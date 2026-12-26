// ANYTIME SIDE QUEST: TALL TALES (Old Malluch's wreck)
// Starts at the harbor, where Old Malluch mends nets all day.
VAR tt_told_malluch = false
VAR tt_gave_coin = false

=== tt_story1 ===
// Old Malluch, mending nets. He talks to whoever sits down.
"Sit, sit. Did I ever tell you about my brother Shimon? Best boatman on this lake." #speaker:malluch #tone:warm, rambling
"Went down in a storm the year old Herod died. Just off the point past the springs, where the black rock looks like a sleeping dog." #speaker:malluch #tone:fond, sad
"Never found him. Never found the boat." #speaker:malluch #tone:quiet
~ add_clue("tt_story1", "Old Malluch: his brother Shimon went down in a storm the year old Herod died, off the point past the springs, by the black rock shaped like a sleeping dog.")
-> tt_story1_talk

= tt_story1_talk
* ["What was he like?"]
    "What was he like?" #speaker:player #tone:gentle
    "Loud. Laughed with his whole chest. He could smell a storm a day away, and he'd sing at it anyway." #speaker:malluch #tone:smiling, far away
    -> tt_story1_talk
* ["Why would he go out in a storm, if he could smell one coming?"]
    "Why would he go out in a storm, if he could smell one coming?" #speaker:player #tone:curious
    "...That's a good question. You ask good questions." #speaker:malluch #tone:distracted, pulling at a knot
    -> tt_story1_talk
* ["Do you still look for him?"]
    "Do you still look for him?" #speaker:player #tone:soft
    "Every morning. I look out there before I look at my nets." #speaker:malluch #tone:plain, quiet
    -> tt_story1_talk
+ ["I'll let you get back to your nets."]
    "I'll let you get back to your nets." #speaker:player #tone:kind
    "Come back. I've got more stories than nets." #speaker:malluch #tone:warm
    -> DONE

=== tt_story2 ===
// Another day. The same story, told differently.
"My brother Shimon. Did I tell you? Went down on a calm night, not a cloud in the sky." #speaker:malluch #tone:dreamy
~ add_clue("tt_story2", "Old Malluch, another day: it was a calm night, and you could see the lamps of Magdala.")
* ["A calm night? You said it was a storm."]
    "A calm night? You said it was a storm." #speaker:player #tone:puzzled, gentle
    "Did I? No. Calm. You could see the lamps of Magdala. He was halfway to the reeds." #speaker:malluch #tone:confused, then certain
* ["How far out was he?"]
    "How far out was he?" #speaker:player #tone:curious
    "Far enough to see the lamps of Magdala. He was halfway to the reeds." #speaker:malluch #tone:dreamy, certain
* [Let him tell it.]
    "You could see the lamps of Magdala that night. He was halfway to the reeds." #speaker:malluch #tone:dreamy, pleased to be listened to
- "The lake was like oil. Like oil." #speaker:malluch #tone:quiet
-> DONE

=== tt_story3 ===
// Another day.
"Shimon went out at night. He never fished at night, you know. Never. That night he did." #speaker:malluch #tone:troubled
"He said, Malluch, don't wait up. Don't tell Abba where I've gone." #speaker:malluch #tone:quiet, remembering
~ add_clue("tt_story3", "Old Malluch: Shimon never fished at night, but that night he did. He told Malluch not to tell their father where he'd gone.")
-> tt_story3_talk

= tt_story3_talk
* ["Where had he gone?"]
    "Where had he gone?" #speaker:player #tone:curious
    "...Fishing. Where else?" #speaker:malluch #tone:evasive, looking away
    -> tt_story3_talk
* ["Did your father ever find out?"]
    "Did your father ever find out?" #speaker:player #tone:careful
    "Abba asked me every day until he died. I never told him. I kept my word to Shimon." #speaker:malluch #tone:heavy, proud and sorry at once
    -> tt_story3_talk
* ["Did he go out alone?"]
    "Did he go out alone?" #speaker:player #tone:thoughtful
    "Alone? ...Yes. Yes, alone. Sitting low in the water, he was. Heavy." #speaker:malluch #tone:slow, as if hearing it for the first time
    -> tt_story3_talk
+ [Sit with him a while.]
    // They sit. Malluch mends. Neither speaks.
    "You're a good boy, sitting with an old man." #speaker:malluch #tone:soft
    -> DONE

// No quest marker and no spoken hints. The player works out where the wreck lies from the three stories: past the springs, by the sleeping dog rock, far enough out to see Magdala's lamps.

=== tt_dive ===
// Night. The player dives off the point. The wreck lies half buried in the lake bed.
// Inside: a sealed jar of Herod the Great's coins, and under the rotten planks, bundles of rusted swords and spearheads.
// With them, a scrap of leather the player can pick up and read, with a name burned into it: Judas son of Hezekiah. Nothing explains who he was; the player can learn it in the world (he raided the armory at Sepphoris the year Herod died).
// The character says nothing here. The player sees it for himself.
~ add_clue("tt_wreck", "The wreck: a jar of old Herod's coins, and bundles of rusted swords and spearheads.")
~ add_clue("tt_leather", "A scrap of leather from the wreck, with a name burned into it: Judas son of Hezekiah.")
-> DONE

=== tt_return ===
// Back at the harbor. Old Malluch is mending nets.
"You've got a look on you. Did the lake talk to you last night?" #speaker:malluch #tone:curious, half joking
* ["I found Shimon's boat. It was full of swords."]
    "I found Shimon's boat. It was full of swords." #speaker:player #tone:gentle, honest
    ~ tt_told_malluch = true
    // A long silence.
    "...I knew. Adonai help me, I always knew. I just wanted someone to find him first." #speaker:malluch #tone:broken, relieved
    "Thank you, boy. Now I can stop telling it wrong." #speaker:malluch #tone:quiet, tearful
* ["I found his boat. It's resting quiet, off the point."]
    "I found his boat. It's resting quiet, off the point." #speaker:player #tone:soft, careful
    "...Resting. Good. That's good." #speaker:malluch #tone:shaky, grateful
    "Was there anything... no. No. Don't tell me. Let him rest." #speaker:malluch #tone:afraid, then firm
* [Put one of Herod's coins from the jar in his hand.]
    ~ tt_gave_coin = true
    // Malluch turns the coin over, slowly.
    "Old Herod. The year he died, these were in every purse." #speaker:malluch #whisper #tone:whisper-quiet
    "Shimon had a jar of them. Said he was keeping them for a friend." #speaker:malluch #tone:remembering, then understanding
    "...Thank you, boy." #speaker:malluch #tone:tearful, closing his hand around it
* ["Nothing. Just the dark and the cold."]
    "Nothing. Just the dark and the cold." #speaker:player #tone:soft, covering
    "Ah. Well. The lake keeps what it wants." #speaker:malluch #tone:wistful
    "Did I ever tell you about my brother Shimon? Best boatman on this lake." #speaker:malluch #tone:warm, starting again
- -> DONE
