// ANYTIME SIDE QUEST: LABOR OF LOVE (teacher: healing)
// Starts on a stormy night, when a farmer from the far farmsteads comes pounding on doors in Capernaum.

=== lb_call ===
// Rain and wind. Elkanah, a soaked farmer, at the edge of town.
"The midwife! Where's Old Yohana's house? My wife, the baby's coming wrong, it's been all day!" #speaker:elkanah #tone:panicked, shouting over the rain
* ["I'll take you. This way!"]
    "I'll take you. This way!" #speaker:player #tone:urgent
* ["By the well! Follow me!"]
    "By the well! Follow me!" #speaker:player #tone:shouting, already running
* [Grab his arm and run.]
- -> DONE

=== lb_yohana ===
// Old Yohana's door by the well. She's already pulling on her cloak.
"I heard. The whole street heard. Where?" #speaker:yohana #tone:brisk, calm
"The farmsteads past the wadi." #speaker:elkanah #tone:desperate
"Past the wadi, in this? It'll be running like a river." #speaker:yohana #tone:grim
"Then you'll carry me, boy. My legs won't take that water." #speaker:yohana #tone:matter-of-fact, to the player
* ["Carry you? Through that?"]
    "Carry you? Through that?" #speaker:player #tone:alarmed
    "I've seen you haul nets. I weigh less than a wet net. Mostly." #speaker:yohana #tone:dry
* ["Climb on."]
    "Climb on." #speaker:player #tone:steady, crouching
    "Good boy. Don't drop my bag. Drop me if you must, but not my bag." #speaker:yohana #tone:brisk, climbing on
* [Turn and crouch down.]
    "Ha. A boy who doesn't argue. Your mother did something right." #speaker:yohana #tone:approving
- -> DONE

=== lb_wadi ===
// The wadi, roaring brown floodwater. The player carries Yohana on his back.
"Slowly! Feel with your feet before you lean on them!" #speaker:yohana #tone:shouting in his ear
"Don't you drop me, boy! I'm old, I'm not dead yet!" #speaker:yohana #tone:yelling, half laughing
// If the player falls, they're swept downstream and have to fight back to the bank.
-> DONE

=== lb_birth ===
// Elkanah's farmhouse. A lamp, his wife Huldah on a mat, crying with pain. Yohana takes over at once.
"Hot water. Clean cloths. Oil. You, hold the lamp, and don't faint on me." #speaker:yohana #tone:commanding, steady
{shuffle:
- "Breathe, girl. Breathe with me. In. Out." #speaker:yohana #tone:low, soothing
- "Hold her shoulders. Gently. Like a basket of eggs." #speaker:yohana #tone:instructing, calm
- "The child's turned. I'll turn it back. You keep her still." #speaker:yohana #tone:focused, quiet
}
-> DONE

=== lb_worst ===
// Deep in the night. Huldah grips the player's wrist.
"Am I dying? Tell me the truth. Am I dying?" #speaker:huldah #tone:frightened, exhausted
* ["No. Yohana's here. You're going to be fine."]
    "No. Yohana's here. You're going to be fine." #speaker:player #tone:steady, gentle
    "...All right. All right." #speaker:huldah #tone:clinging to it
* ["I don't know. But I'm not leaving."]
    "I don't know. But I'm not leaving." #speaker:player #tone:honest, quiet
    "...Good. Stay." #speaker:huldah #tone:faint
* [Hold her hand and say nothing.]
- "She's not dying tonight. Not while I'm in the room. Now push, girl!" #speaker:yohana #tone:fierce
-> DONE

=== lb_dawn ===
// Dawn. The storm is over. A baby is crying, loud and angry.
"A son. Loud as his father." #speaker:yohana #tone:exhausted, smiling
"Thank you. Thank you, both of you. Adonai bless you." #speaker:elkanah #tone:weeping, overjoyed
// Outside, Yohana sits on a stone and looks at the player's hands, cut by rocks in the wadi.
-> DONE

=== lb_teach ===
"Look at your hands. You've been bleeding all night and didn't notice." #speaker:yohana #tone:scolding, kind
"Come to my house tomorrow. If you're going to keep throwing yourself in rivers, you'd better learn to stitch yourself up." #speaker:yohana #tone:dry, warm
* ["How long have you been doing this?"]
    "How long have you been doing this?" #speaker:player #tone:curious
    "Fifty years. Half of Capernaum came into the world in my hands. Including you, and you screamed the whole time." #speaker:yohana #tone:amused
* ["Will they name him after you?"]
    "Will they name him after you?" #speaker:player #tone:teasing
    "Yohana? For a boy? He'd never forgive them." #speaker:yohana #tone:laughing
* ["I'll come."]
    "I'll come." #speaker:player #tone:tired, smiling
    "Bring clean cloth. And your hands. Washed." #speaker:yohana #tone:brisk
- -> DONE

=== lb_lessons ===
// Lessons at Yohana's house.
{shuffle:
- "Wash it first. Wine or vinegar. Then oil. Then the bandage. Always in that order." #speaker:yohana #tone:teaching, firm
- "A wound that smells sweet is a wound that's dying. Cut it clean." #speaker:yohana #tone:serious
- "Not so tight! You want him to keep the arm, don't you?" #speaker:yohana #tone:sharp, teaching
- "Honey on a burn. Not butter, never butter. Who taught you butter?" #speaker:yohana #tone:scandalized
}
-> DONE
