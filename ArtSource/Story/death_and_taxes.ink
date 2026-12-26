// ACT 1 MAIN MISSION (climax): DEATH AND TAXES
// Opens once the player has finished at least one road mission. Starts when Eleazar finds him on the shore the evening before the convoy.
// There is no menu. The outcome comes from where the player goes that night and the next morning:
//   the ridge with Eleazar (dt_ridge), Avtalion's gate (dt_avtalion), Yair's door (dt_yair, only if he played Between the Lines),
//   or nowhere: he goes to work at the harbor (dt_harbor).
// Uses player_name and btl_choice. Tells the game that Antipas's men now want the player (raise_wanted).
VAR dt_choice = ""
VAR dt_seen = false
VAR dt_ledger_burned = false
VAR dt_warned_eleazar = false

=== dt_evening ===
// Evening on the shore. Eleazar sits down beside the player, keeping his voice low.
"Tomorrow at midday. The harvest tax goes to Tiberias, four carts and a dozen guards." #speaker:eleazar #tone:low, excited
"Abba's debt record is in one of those carts. Thirty-two denarii, in the steward's own hand." #speaker:eleazar #tone:bitter
"Menahem's men wait where the road bends under the ridge. Somebody has to watch from the top and whistle when the carts come." #speaker:eleazar #tone:urgent
"I want it to be you." #speaker:eleazar #tone:serious, looking at him
-> dt_evening_talk

= dt_evening_talk
* ["How many men does Menahem have?"]
    "How many men does Menahem have?" #speaker:player #tone:low
    "Enough. Twelve, with me." #speaker:eleazar #tone:confident, too quick
    -> dt_evening_talk
* ["What if they're waiting for you?"]
    "What if they're waiting for you?" #speaker:player #tone:worried
    "Then you'll whistle twice, and we'll run. That's why I want you up there." #speaker:eleazar #tone:serious
    -> dt_evening_talk
* ["Does Abba know?"]
    "Does Abba know?" #speaker:player #tone:uneasy
    "No. And he won't. Not from you." #speaker:eleazar #tone:hard, pleading underneath
    -> dt_evening_talk
+ [Answer him.]
    -> dt_evening_answer

= dt_evening_answer
* ["Tell me where."]
    "Tell me where." #speaker:player #tone:steady
    "The big rock above the bend. Before the sun's high." #speaker:eleazar #tone:relieved, grinning
* ["Eleazar, men are going to die on that road."]
    "Eleazar, men are going to die on that road." #speaker:player #tone:worried
    "Men are dying already. Slowly. One debt at a time." #speaker:eleazar #tone:hard
    "The big rock above the bend. Before the sun's high. If you come." #speaker:eleazar #tone:quieter
* ["Don't go. Please. Stay home tomorrow."]
    "Don't go. Please. Stay home tomorrow." #speaker:player #tone:pleading
    "...And do what? Watch strangers fish from Abba's boat?" #speaker:eleazar #tone:tired, sad
    "The big rock above the bend. Before the sun's high. If you come." #speaker:eleazar #tone:quiet
* [Say nothing.]
    "...The big rock above the bend. Before the sun's high. If you come." #speaker:eleazar #tone:quiet, hurt
- -> DONE

// ---------- RIDE WITH ELEAZAR ----------
=== dt_ridge ===
// Late morning. The big rock above the bend. Below, Menahem's men lie flat in the scrub.
~ dt_choice = "ride"
"There. Dust on the road." #speaker:eleazar #whisper #tone:tense
"Four carts. Guards in front and behind. Whistle when the first cart passes the white stone." #speaker:eleazar #whisper #tone:focused
// The player whistles. The rebels rise out of the scrub.
-> DONE

=== dt_ambush ===
// The fight on the road. The player fights alongside the rebels.
{shuffle:
- "Rebels! Rebels on the road!" #speaker:soldier #tone:screaming
- "Hold the carts! Hold them!" #speaker:soldier #tone:shouting
- "Now! All of you, now!" #speaker:eleazar #tone:roaring
- "Cut the mules loose!" #speaker:menahem #tone:shouting, cold
}
-> DONE

=== dt_ledger ===
// The fight is over. The cart with the chest of records is on its side. Eleazar breaks it open.
"Here! Here it is! Every debt in Capernaum!" #speaker:eleazar #tone:triumphant, breathless
"Burn it. All of it." #speaker:menahem #tone:flat
// The player throws the scrolls on the burning cart.
~ dt_ledger_burned = true
"Thirty-two denarii. Look at it burn!" #speaker:eleazar #tone:laughing, wild
// On the hill across the road, a rider sits very still, watching. Then he turns and is gone.
~ dt_seen = true
~ raise_wanted("antipas")
-> DONE

=== dt_after_ride ===
// That night, at home. Hanan has heard.
"Abba..." #speaker:eleazar #tone:hopeful, uncertain
"Don't. Don't speak to me." #speaker:hanan #tone:quiet, shaking
"Either of you." #speaker:hanan #tone:quiet, turning away
* ["Abba, it was for Tamar."]
    "Abba, it was for Tamar." #speaker:player #tone:pleading
    // Hanan stops in the doorway. He doesn't turn around. Then he goes out.
* ["I'd do it again."]
    "I'd do it again." #speaker:player #tone:hard, shaking
    // Hanan goes out without a word. Eleazar puts a hand on his brother's shoulder.
* [Say nothing.]
- -> dt_name

// ---------- WARN AVTALION ----------
=== dt_avtalion ===
// Night. Avtalion's gate. A servant lets the player into the courtyard. Avtalion comes out with a lamp, in his night robe.
~ dt_choice = "warn"
"The fisherman's son. At my gate, in the dark." #speaker:avtalion #tone:cool, curious
"Tomorrow. The convoy. They're waiting for it where the road bends under the ridge." #speaker:player #tone:low, fast
"...Who is?" #speaker:avtalion #tone:sharp
* ["I don't know their names."]
    "I don't know their names." #speaker:player #tone:flat
* [Say nothing.]
- "Why would you tell me this?" #speaker:avtalion #tone:suspicious, studying him
* ["Because I want my family left alone."]
    "Because I want my family left alone." #speaker:player #tone:tired, honest
    "That's a sensible thing to want." #speaker:avtalion #tone:dry
* ["Because I'd rather you owed me."]
    "Because I'd rather you owed me." #speaker:player #tone:cold
    "...Would you, now." #speaker:avtalion #tone:amused, wary
* ["Promise me no one dies."]
    "Promise me no one dies." #speaker:player #tone:desperate
    "I promise my convoy arrives. That's all I ever promise." #speaker:avtalion #tone:smooth, cold
- "Your sister is in my house. She can have visitors. Tell the steward I said so." #speaker:avtalion #tone:smooth, closing the gate
-> DONE

=== dt_warned_road ===
// Midday. The player hears it from the harbor: shouting from the hills, then nothing.
"Soldiers came up behind them on the ridge road. They were waiting for them!" #speaker:townsman #tone:breathless, frightened
"The carts went round by the lake. Not a coin lost." #speaker:townswoman #tone:low, amazed
-> DONE

=== dt_after_warn ===
// That night. Eleazar comes in late, his arm bound in a bloody rag.
"They knew. They were up on the ridge before we were." #speaker:eleazar #tone:hoarse, shaking
"Somebody told them." #speaker:eleazar #tone:flat, looking at him
"Where were you last night, {player_name}?" #speaker:eleazar #tone:quiet, cold
* ["Asleep. Where else?"]
    "Asleep. Where else?" #speaker:player #tone:too casual
* ["Maybe one of Menahem's men talked."]
    "Maybe one of Menahem's men talked." #speaker:player #tone:careful
    "...Maybe." #speaker:eleazar #tone:flat, not believing it
* [Say nothing.]
- "...Right." #speaker:eleazar #tone:cold, turning away
-> dt_name

// ---------- SEND THE CONVOY THE WRONG WAY (hidden) ----------
=== dt_yair ===
// Only if the player played Between the Lines. Night, at the back of the storehouse, where Yair works late.
~ dt_choice = "misdirect"
"{player_name}? What are you doing here? It's the middle of the night." #speaker:yair #whisper #tone:startled
"The convoy tomorrow. Who tells the drivers which road to take?" #speaker:player #whisper #tone:urgent
"The order does. My father seals it, and I copy it out for the drivers. Why?" #speaker:yair #whisper #tone:puzzled
"Write the lake road." #speaker:player #whisper #tone:steady
"...The lake road? It's half a day longer." #speaker:yair #whisper #tone:confused
* ["If it goes by the ridge, men die. Both sides."]
    "If it goes by the ridge, men die. Both sides." #speaker:player #whisper #tone:grave
* ["Please, Yair. Don't ask me why."]
    "Please, Yair. Don't ask me why." #speaker:player #whisper #tone:pleading
* ["My brother will be on that ridge."]
    "My brother will be on that ridge." #speaker:player #whisper #tone:quiet, honest
    "...Oh." #speaker:yair #whisper #tone:understanding
- // Yair looks at him for a long moment. Then he takes up the pen.
"The lake road. My father never reads the copies." #speaker:yair #whisper #tone:shaky, resolved
-> DONE

=== dt_empty_road ===
// Midday. The player is up on the ridge with the rebels. The road below stays empty.
"Where are they? The sun's past the top." #speaker:eleazar #whisper #tone:restless
"Patience." #speaker:menahem #tone:still
// Hours later.
"Nothing. Not a cart, not a mule." #speaker:eleazar #tone:frustrated, standing up
"Somebody changed the road." #speaker:menahem #tone:quiet, suspicious, looking at each of them in turn
-> DONE

=== dt_after_misdirect ===
// Evening. Yair finds the player on the shore.
"It went by the lake road. Not a blade drawn." #speaker:yair #tone:low, relieved, still frightened
"My father thinks the drivers misread the order. He's shouting at them, not at me." #speaker:yair #tone:shaky laugh
* ["Thank you, Yair."]
    "Thank you, Yair." #speaker:player #tone:sincere
    "Don't. Just... sit with me a while." #speaker:yair #tone:tired, warm
* ["Are the drivers in trouble?"]
    "Are the drivers in trouble?" #speaker:player #tone:guilty
    "A day's wages docked. They'll live. Everyone will live." #speaker:yair #tone:quiet
* [Sit beside him and say nothing.]
- -> dt_name

// ---------- STAY OUT OF IT ----------
=== dt_harbor ===
// Midday. The player is at the harbor, hauling for another man's boat. Smoke rises from the hills.
~ dt_choice = "stay"
"Look! Smoke, up on the Tiberias road!" #speaker:townsman #tone:alarmed, pointing
"Adonai help whoever's under that." #speaker:townswoman #tone:quiet, afraid
-> DONE

=== dt_after_stay ===
// Evening. Yoezer stops on his way past the harbor.
"You were here all day. Working." #speaker:yoezer #tone:measured
"Good." #speaker:yoezer #tone:approving, moving on
// Later. Eleazar comes in smelling of smoke.
"You weren't there." #speaker:eleazar #tone:flat
* ["No."]
    "No." #speaker:player #tone:quiet
* ["Somebody had to keep working."]
    "Somebody had to keep working." #speaker:player #tone:defensive
* ["Are you hurt?"]
    "Are you hurt?" #speaker:player #tone:worried
    "...No. Not a scratch." #speaker:eleazar #tone:surprised, softening for a moment
- "...No. You weren't." #speaker:eleazar #tone:distant, turning away
-> dt_name

// ---------- EVERY ROAD ----------
=== dt_name ===
// The next morning. Dositheos at the booth, a wax tablet in his hand. The player passes in the street.
"The fisherman's elder son. Eleazar, son of Hanan." #speaker:dositheos #tone:quiet, pleased
"Write it down." #speaker:dositheos #tone:soft, to the officer
~ add_clue("dt_name", "Heard Dositheos at the booth: \"Eleazar, son of Hanan.\" He told the officer to write it down.")
* [Walk on.]
    -> END
* [Run to find Eleazar.]
    ~ dt_warned_eleazar = true
    // The player finds him at the house.
    "Dositheos has your name. I heard him say it." #speaker:player #tone:breathless
    "...Then he has it." #speaker:eleazar #tone:pale, steady
    -> END
