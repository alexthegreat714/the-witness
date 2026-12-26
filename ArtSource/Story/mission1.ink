VAR player_name = "Yosef"
VAR trust_hanan = 0
VAR trust_eleazar = 0

// The journal. The game adds each clue to the player's journal so he can look back over what he's learned.
EXTERNAL add_clue(id, text)
// raise_wanted(authority): tells the game that one authority now wants the player ("antipas", "philip", "hippos", "rome"). Each keeps its own wanted level.
EXTERNAL raise_wanted(authority)

-> m1_harbor

=== m1_harbor ===
// Dusk at the harbor. Hanan and Eleazar wait at the boat.
"There he is! Nets are on the wall, {player_name}. Oars too. And bring the lamp, it'll be a long night." #speaker:hanan #tone:warm, calling across the harbor
"Abba thinks the fish are waiting for us by the springs." #speaker:eleazar #tone:teasing, a little sour
"The fish are always by the springs this time of year. Your grandfather fished them, and his father." #speaker:hanan #tone:patient, proud
"And none of them ever paid off a debt." #speaker:eleazar #tone:bitter, under his breath
"Eleazar." #speaker:hanan #tone:a quiet warning
-> m1_harbor_talk

= m1_harbor_talk
* ["What debt, Abba? How much do we owe?"]
    "What debt, Abba? How much do we owe?" #speaker:player #tone:careful
    "Twenty denarii to Avtalion. From the bad winter." #speaker:hanan #tone:reluctant, quiet
    "It's in hand. A good season and it's gone. Don't you worry about it." #speaker:hanan #tone:forced cheer
    "Twenty, he says. Ask Avtalion what it says on his side." #speaker:eleazar #tone:dry, low
    -> m1_harbor_talk
* ["Why the springs, Abba?"]
    "Why the springs, Abba?" #speaker:player #tone:curious
    "Warm water. The fish come in close for it when the nights get cold. My father showed me, and I'm showing you." #speaker:hanan #tone:fond, teaching
    -> m1_harbor_talk
* ["What's eating you tonight, Eleazar?"]
    "What's eating you tonight, Eleazar?" #speaker:player #tone:teasing
    "Every fish we catch, the booth takes a cut. Every basket we sell, the booth takes a cut. Then Avtalion lends it back to us." #speaker:eleazar #tone:bitter
    "Some night I'd like to fish for us. Just us." #speaker:eleazar #tone:quieter, wistful
    -> m1_harbor_talk
* ["Is Tamar coming down to see us off?"]
    "Is Tamar coming down to see us off?" #speaker:player #tone:smiling
    "She's asleep. She'll be up at dawn, asking how many fish." #speaker:hanan #tone:fond
    "And then why it wasn't more." #speaker:eleazar #tone:dry, grinning
    -> m1_harbor_talk
+ [Pick up the nets.]
    -> m1_harbor_load

= m1_harbor_load
// The player carries the nets, oars and lamp to the boat.
"Top up the lamp before we go. The juglet's under the bench. If it runs dry out there, we fish blind." #speaker:hanan #tone:matter-of-fact
// The player fills the lamp.
"Come on, come on! Every boat in Capernaum is out tonight." #speaker:eleazar #tone:impatient, eager
-> m1_row

=== m1_row ===
"Keep her straight past the breakwater. Easy... easy... good. Now pull!" #speaker:hanan #tone:steady, coaching
// Past the breakwater.
"See where the water steams? The springs run into the lake there. The fish come for the warmth." #speaker:hanan #tone:quiet, fond
"Avtalion's men will count our catch before we've even landed it." #speaker:eleazar #tone:resentful
* ["Let them count. It's still our catch."]
    "Let them count. It's still our catch." #speaker:player #tone:steady
    "Then let's give them something to count." #speaker:hanan #tone:dry, cheerful
* ["He's right, Abba. They take more every year."]
    "He's right, Abba. They take more every year." #speaker:player #tone:frustrated
    ~ trust_eleazar += 1
    "Ha! You see? Even the little one sees it." #speaker:eleazar #tone:pleased
    "Row, both of you." #speaker:hanan #tone:tired, firm
* ["Can we fish first and complain after?"]
    "Can we fish first and complain after?" #speaker:player #tone:joking
    "Ha! He's got you there." #speaker:hanan #tone:laughing
    "...Fine. Fish first." #speaker:eleazar #tone:grudging smile
- -> m1_cast

=== m1_cast ===
"Wait for it... wait... now! Let it open wide." #speaker:hanan #tone:low, then sharp on "now"
// A bad cast plays: "Too soon. Gather it up and try again." #speaker:hanan #tone:patient
// The first good haul:
"Ha! Look at that! Hand over hand, don't let it slip!" #speaker:eleazar #tone:delighted, laughing
"Wait for it, I said. Ten years I've been telling him to wait for it." #speaker:hanan #tone:laughing, to the player
"And ten years I've been catching fish anyway!" #speaker:eleazar #tone:delighted
"One more like that and we eat well this week." #speaker:hanan #tone:pleased, smiling
// The second good haul ends the scene.
-> m1_squall

=== m1_squall ===
"Abba. Abba, look west." #speaker:eleazar #tone:uneasy, rising
"Wind off the hills. Get the sail down. Now!" #speaker:hanan #tone:urgent, shouting over the wind
"Bail! Keep the bow into the waves, {player_name}! Into them!" #speaker:hanan #tone:yelling, straining
// A capsize restarts the squall. When it passes:
"That's this lake. Calm as a bowl, then it tries to kill you." #speaker:hanan #tone:out of breath, shaky laugh
* ["Is everyone all right?"]
    "Is everyone all right?" #speaker:player #tone:breathless
    "Wet. Alive. That's all right." #speaker:hanan #tone:shaky, warm
* ["I thought we were going over!"]
    "I thought we were going over!" #speaker:player #tone:shaken, laughing
    "So did I! Don't tell Imma." #speaker:eleazar #tone:laughing, pale
* [Say nothing. Keep bailing.]
- -> m1_body

=== m1_body ===
"The net's caught. Something heavy." #speaker:eleazar #tone:straining, puzzled
"Timber. A wreck, maybe." #speaker:hanan #tone:tired, unconcerned
"That's not timber... That's a man! Abba, it's a man!" #speaker:eleazar #tone:shocked, shouting
"Cut him loose! Careful of his arm!" #speaker:hanan #tone:urgent, commanding
// The player cuts him free and drags him aboard.
"No lamps... no..." #speaker:ezra #whisper #tone:delirious, barely audible
"He's breathing. Barely." #speaker:hanan #tone:relieved, quiet
// The player finds the oilcloth bundle in his belt.
"There's something in his belt. A wax tablet." #speaker:player #tone:curious, uneasy
"It's Greek. I can make out numbers... and that's the mark from the customs booth." #speaker:player #tone:slow, working it out
"Avtalion's booth?" #speaker:hanan #tone:alarmed
~ add_clue("m1_tablet", "Ezra's wax tablet: Greek numbers, and the mark of the customs booth.")
// Eleazar takes a long look at the man's face.
"I know him. Ezra, from Gamla. He runs with men who don't pay Herod's taxes." #speaker:eleazar #tone:low, careful
"Then he's a thief. In the morning we take him to the elders." #speaker:hanan #tone:firm, final
"The elders hand him to Antipas, Antipas hangs him on the hill, and then asks who pulled him out of the water!" #speaker:eleazar #tone:angry, hissing
"We pulled a drowning man out of the lake. That's all we did." #speaker:hanan #tone:stubborn, a little afraid
"Tell that to Dositheos." #speaker:eleazar #tone:cold
-> m1_body_talk

= m1_body_talk
* ["How do you know a man like him, Eleazar?"]
    "How do you know a man like him, Eleazar?" #speaker:player #tone:suspicious
    "...I've seen him around. At the harbor. People talk." #speaker:eleazar #tone:evasive, not looking at him
    "People talk." #speaker:hanan #tone:flat, looking at Eleazar
    -> m1_body_talk
* ["Who's Dositheos?"]
    "Who's Dositheos?" #speaker:player #tone:uneasy
    "Antipas's man. He hunts the ones who don't pay. And the ones who help them." #speaker:eleazar #tone:low
    -> m1_body_talk
* ["What happens to us if we're caught with him?"]
    "What happens to us if we're caught with him?" #speaker:player #tone:quiet, afraid
    "Nothing good." #speaker:hanan #tone:heavy
    "They'd take the boat first. Then they'd take us." #speaker:eleazar #tone:blunt
    -> m1_body_talk
* [Lean down to the man. "Who did this to you?"]
    "Who did this to you?" #speaker:player #tone:gentle, close to his ear
    "...the booth... they saw me..." #speaker:ezra #whisper #tone:delirious
    -> m1_body_talk
* ["We could put him back over the side. Nobody would know."]
    "We could put him back over the side. Nobody would know." #speaker:player #tone:cold, testing
    "No. Not in my boat. Not while I'm in it." #speaker:hanan #tone:shocked, hard
    "...He's not wrong, Abba." #speaker:eleazar #tone:quiet, uneasy
    "I said no!" #speaker:hanan #tone:angry
    -> m1_body_talk
+ ["Abba. What do you want to do?"]
    "Abba. What do you want to do?" #speaker:player #tone:steady
    -> m1_body_decide

= m1_body_decide
"{player_name}. What do you say?" #speaker:hanan #tone:tired, searching
* ["Eleazar's right. Nobody can know he's here."]
    "Eleazar's right. Nobody can know he's here." #speaker:player #tone:quiet, decided
    ~ trust_eleazar += 1
    "Good." #speaker:eleazar #tone:relieved
    "Then may Adonai protect this family." #speaker:hanan #tone:heavy, hurt
* ["Abba's right. We take him to the elders."]
    "Abba's right. We take him to the elders." #speaker:player #tone:steady
    ~ trust_hanan += 1
    "Thank you." #speaker:hanan #tone:soft, grateful
    "You'll see." #speaker:eleazar #tone:bitter
* ["He needs a roof before he needs a judge. We decide in the morning."]
    "He needs a roof before he needs a judge. We decide in the morning." #speaker:player #tone:calm, peacemaking
    "Fine. In the morning." #speaker:eleazar #tone:grudging
* ["It's your boat, Abba. Whatever you say, I'll do."]
    "It's your boat, Abba. Whatever you say, I'll do." #speaker:player #tone:respectful
    ~ trust_hanan += 1
    "...Then we decide in the morning. With clear heads." #speaker:hanan #tone:touched, tired
    "Clear heads. Right." #speaker:eleazar #tone:sour
- "Either way, he doesn't die in my boat." #speaker:hanan #tone:firm, gentle
-> m1_patrol

=== m1_patrol ===
"Lamp! Out there!" #speaker:eleazar #whisper #tone:sharp, panicked
"Herod's patrol. Put ours out. Now." #speaker:hanan #whisper #tone:tense, urgent
// The player puts out the lamp. Being seen restarts from here.
"Nobody move. Let the current take us." #speaker:hanan #whisper #tone:barely breathing
"If they board us..." #speaker:eleazar #whisper #tone:scared
* [Grip Eleazar's arm.]
    // Eleazar goes still.
* ["Breathe. They can't see us."]
    "Breathe. They can't see us." #speaker:player #whisper #tone:calm
* [Say nothing.]
- "They won't. Not if you keep quiet." #speaker:hanan #whisper #tone:stern
// From the patrol boat, in Greek: Ouden. Apelthomen. ("Nothing. Let's go.")
"Ouden. Apelthomen." #speaker:soldier #tone:bored, distant
// The patrol turns away.
"Light it again once we're past the point. Not before." #speaker:hanan #whisper #tone:shaky relief
-> m1_shed

=== m1_shed ===
// The harbor, before dawn.
"Up to the salting shed. Quietly. Your mother sleeps light." #speaker:hanan #whisper #tone:exhausted, careful
"Take his legs." #speaker:eleazar #whisper #tone:strained
// The player carries Ezra up to the shed.
"Lay him by the jars. The smell keeps the neighbors out." #speaker:hanan #tone:low, practical
"And the tablet?" #speaker:eleazar #tone:eager, too quick
* ["I'll keep it. I found it."]
    "I'll keep it. I found it." #speaker:player #tone:firm
    "{player_name} found it. {player_name} keeps it, until we know what it is." #speaker:hanan #tone:firm, a look at Eleazar
* ["Why do you want it so badly?"]
    "Why do you want it so badly?" #speaker:player #tone:suspicious
    "I don't. I just... it should be somewhere safe." #speaker:eleazar #tone:caught out
    "It's safe with your brother. {player_name} keeps it, until we know what it is." #speaker:hanan #tone:firm, a look at Eleazar
* ["Maybe we should just burn it."]
    "Maybe we should just burn it." #speaker:player #tone:uneasy
    "No!" #speaker:eleazar #tone:too loud
    "Not tonight. {player_name} keeps it, until we know what it is." #speaker:hanan #tone:firm, a look at Eleazar
- // Ezra stirs.
"Don't let him... burn it..." #speaker:ezra #whisper #tone:feverish, pleading
~ add_clue("m1_burn", "Ezra, half conscious: \"Don't let him... burn it...\"")
"Burn what? Who? Who?!" #speaker:eleazar #tone:urgent, leaning in
// Ezra is out again.
"Get some sleep, both of you. The catch still has to be sold in the morning." #speaker:hanan #tone:weary, final
// Mission 1 ends. Mission 2 starts when the player goes to the family's boat on the shore.
-> END

// Fallback so the story runs without the game (for testing). The game replaces it.
=== function add_clue(id, text) ===
~ return
