// Uses player_name, trust_hanan and trust_eleazar from Mission 1.
VAR trust_miriam = 0
VAR sold_to_cook = false
VAR salome_story = ""
VAR hiding_place = ""
VAR ezra_alive = true
VAR dositheos_suspicion = 0


// MISSION 2: NOTHING TO SEE HERE
// The game diverts to the hiding, diversion and fight knots based on what the player does in the world.

=== m2_sort ===
// Dawn on the shore. The player sorts the catch.
"Big ones in this basket, small ones in that. Anything without scales goes back in the lake." #speaker:hanan #tone:tired, routine
// During sorting, if the player keeps an unclean fish:
// "Not that one. No fins, no scales. Back in the water." #speaker:hanan #tone:mildly scolding
"Did he wake up?" #speaker:player #whisper #tone:low, worried
"Not yet. Your brother's with him. Act normal." #speaker:hanan #whisper #tone:tense, keeping his face calm
-> m2_sort_talk

= m2_sort_talk
* ["What if he dies in the shed?"]
    "What if he dies in the shed?" #speaker:player #whisper #tone:uneasy
    "Then we bury a stranger and say a prayer for him. It's been done before." #speaker:hanan #whisper #tone:grim, quiet
    -> m2_sort_talk
* ["Does Imma know?"]
    "Does Imma know?" #speaker:player #whisper #tone:worried
    "Not yet. And not from you, not here on the shore." #speaker:hanan #whisper #tone:sharp
    -> m2_sort_talk
* ["Did Eleazar sleep at all?"]
    "Did Eleazar sleep at all?" #speaker:player #whisper #tone:curious
    "He sat up with him all night. Talking to him, when he woke for a moment. I couldn't hear what." #speaker:hanan #whisper #tone:uneasy
    -> m2_sort_talk
+ [Get back to sorting.]
    -> m2_cook

=== m2_cook ===
// The centurion's cook comes down the shore with a slave carrying a basket.
"Fresh from the night? I'll take the big ones. The centurion has guests tonight, and he likes the fat ones from the springs." #speaker:phoebus #tone:brisk, friendly
"Two denarii for the basket. That's a good price, boy, and you know it." #speaker:phoebus #tone:cheerful haggling
-> m2_cook_talk

= m2_cook_talk
* ["Who are the centurion's guests?"]
    "Who are the centurion's guests?" #speaker:player #tone:casual, curious
    "Men up from Tiberias. Herod's people, all very important. They eat like oxen." #speaker:phoebus #tone:gossipy, eyes rolling
    -> m2_cook_talk
* ["Two denarii. It's yours."]
    "Two denarii. It's yours." #speaker:player #tone:pleased
    ~ sold_to_cook = true
    "Good lad." #speaker:phoebus #tone:warm, offhand
* ["Two and a half, and I'll carry it up for you."]
    "Two and a half, and I'll carry it up for you." #speaker:player #tone:bargaining, friendly
    ~ sold_to_cook = true
    "Ha! You've got your father's nerve. Two and a half, and mind you don't drop it." #speaker:phoebus #tone:amused
* ["It's promised at the market. Sorry."]
    "It's promised at the market. Sorry." #speaker:player #tone:polite, firm
    "Your loss. The market won't earn you two." #speaker:phoebus #tone:shrugging
- -> m2_well

=== m2_well ===
// At the well. Salome, the net-maker's wife, is filling her jar.
"{player_name}! You look like you haven't slept." #speaker:salome #tone:bright, nosy
"Your brother was out all night too. I heard him come in after the cocks crowed. Him and your father, carrying something." #speaker:salome #tone:sweet, fishing for gossip
-> m2_well_talk

= m2_well_talk
* ["What else did you hear?"]
    "What else did you hear?" #speaker:player #tone:carefully light
    "Oh, nothing. A groan, maybe. Like a man who'd had too much wine." #speaker:salome #tone:innocent, watching him
    -> m2_well_talk
* ["He was with us. We were out fishing all night, that's all."]
    "He was with us. We were out fishing all night, that's all." #speaker:player #tone:casual, a little too quick
    ~ salome_story = "fishing"
    "Fishing. Of course." #speaker:salome #tone:unconvinced, smiling
* ["Eleazar? He was asleep when I got home."]
    "Eleazar? He was asleep when I got home." #speaker:player #tone:flat, lying
    ~ salome_story = "asleep"
    ~ dositheos_suspicion += 1
    "Was he? Then who did I hear?" #speaker:salome #tone:sharp, delighted
* ["Is that a new jar, Salome? It's beautiful."]
    "Is that a new jar, Salome? It's beautiful." #speaker:player #tone:warm, changing the subject
    ~ salome_story = "dodged"
    "This old thing? My sister brought it from Cana. Do you really think so?" #speaker:salome #tone:flattered, distracted
* ["Ask him yourself."]
    "Ask him yourself." #speaker:player #tone:curt
    ~ salome_story = "rude"
    "Well! I only asked. Your mother raised you better than that." #speaker:salome #tone:offended, storing it away
- -> m2_riders

=== m2_riders ===
// Hoofbeats. Dositheos's men ride into the street by the well.
"By order of Dositheos, servant of the tetrarch!" #speaker:kallias #tone:loud, proclaiming
"A thief broke into the customs booth. He was wounded and seen near the lake. Every house, every shed, every boat will be searched!" #speaker:kallias #tone:loud, threatening
"Anyone who hides him hangs beside him!" #speaker:kallias #tone:shouting, final
* ["What did he steal?"]
    "What did he steal?" #speaker:player #tone:innocent, a little too interested
    "Never you mind what he stole. Have you seen him?" #speaker:kallias #tone:sharp, looking at him
    "No, sir." #speaker:player #tone:quick
* [Slip away down the alley.]
* [Stand still with the crowd and watch.]
- // The player has to get home through the alleys before the soldiers reach his street.
// If Ezra is found at any point, the game diverts to m2_fail. If he stays hidden, the next morning is m2_morning.
-> m2_home

=== m2_home ===
// The salting shed. Eleazar and Hanan are already there with Ezra.
"They're searching! Every house!" #speaker:player #whisper #tone:breathless, urgent
"I heard. Everyone heard." #speaker:eleazar #whisper #tone:tight, scared
"He can't walk. Where do we put him?" #speaker:hanan #whisper #tone:desperate, thinking fast
"Here, behind the jars. Nobody wants to dig through salted fish." #speaker:eleazar #whisper #tone:quick
"They'll search this shed first, it's the best place to hide something!" #speaker:hanan #whisper #tone:frustrated
"Then the roof." #speaker:eleazar #whisper #tone:urgent
"Your mother is on the roof." #speaker:hanan #whisper #tone:grim
-> m2_home_talk

= m2_home_talk
* [Kneel by Ezra. "Can you walk at all?"]
    "Can you walk at all?" #speaker:player #whisper #tone:urgent, gentle
    "...Give me a stick. And a day." #speaker:ezra #whisper #tone:weak, wry
    "We don't have a day." #speaker:eleazar #whisper #tone:tight
    -> m2_home_talk
* ["Do his friends know he's here, Eleazar?"]
    "Do his friends know he's here, Eleazar?" #speaker:player #whisper #tone:sharp
    "...Not yet." #speaker:eleazar #whisper #tone:evasive
    "Not yet?" #speaker:hanan #whisper #tone:alarmed
    -> m2_home_talk
* ["We could just let him go. Point him at the hills."]
    "We could just let him go. Point him at the hills." #speaker:player #whisper #tone:tempted
    "He'd be on a cross by noon. And they'd ask whose door he came out of." #speaker:hanan #whisper #tone:flat
    -> m2_home_talk
+ ["All right. Let me think."]
    "All right. Let me think." #speaker:player #tone:resigned
    -> m2_home_choose

= m2_home_choose
"{player_name}. You found him. You choose." #speaker:hanan #whisper #tone:tense, handing it over
* ["Behind the jars. The smell will keep them back."]
    "Behind the jars. The smell will keep them back." #speaker:player #whisper #tone:decided
    ~ hiding_place = "shed"
    ~ trust_eleazar += 1
    "Then bury him deep." #speaker:hanan #whisper #tone:reluctant
* ["Under the nets in Salome's boat. Nobody searches a net-maker's boat."]
    "Under the nets in Salome's boat. Nobody searches a net-maker's boat." #speaker:player #whisper #tone:quick, risky
    ~ hiding_place = "boat"
    "In broad daylight? Then be fast." #speaker:eleazar #whisper #tone:doubtful
* ["The roof. I'll talk to Imma."]
    "The roof. I'll talk to Imma." #speaker:player #whisper #tone:determined
    ~ hiding_place = "roof"
    ~ trust_hanan += 1
    "Good luck." #speaker:eleazar #whisper #tone:dry, nervous
- "Two neighbors seeing is a charge. One is just talk. Don't let two see you." #speaker:hanan #whisper #tone:serious, low
{hiding_place == "roof": -> m2_miriam}
-> m2_move

=== m2_miriam ===
// On the roof. Miriam is spreading flax to dry.
"What are you doing up here? Why do you look like that?" #speaker:miriam #tone:suspicious, worried
* ["Imma, there's a man downstairs. He'll die if they find him."]
    "Imma, there's a man downstairs. He'll die if they find him." #speaker:player #tone:honest, pleading
    ~ trust_miriam += 1
    "... Bring him up. Under the flax. And then you tell me everything." #speaker:miriam #tone:shaken, decided
    -> m2_move
* ["It's just for one day, Imma. Please don't ask."]
    "It's just for one day, Imma. Please don't ask." #speaker:player #tone:pleading, evasive
    "Don't ask? With soldiers in the street?" #speaker:miriam #tone:angry, frightened
    "... One day. Under the flax." #speaker:miriam #tone:tight, unhappy
    -> m2_move
* ["Eleazar wants him here."]
    "Eleazar wants him here." #speaker:player #tone:unsure
    "Eleazar's friends will put this whole family on a cross. No. Not on my roof." #speaker:miriam #tone:furious, final
    // She refuses. The player has to sneak him up past her and the family, or choose the shed or the boat.
    -> m2_move
* [Say nothing. Just look at her.]
    // Miriam looks at his face for a long moment, then down at the street, where the soldiers are.
    "...Bring him up. Then you tell me everything." #speaker:miriam #tone:quiet, frightened, decided
    -> m2_move

=== m2_move ===
// The player moves Ezra, keeping out of the soldiers' sight and the neighbors' view.
"Slowly... slowly... I can carry myself..." #speaker:ezra #whisper #tone:weak, proud
* ["You can't. Be quiet."]
    "You can't. Be quiet." #speaker:player #whisper #tone:strained
* ["Then carry yourself quietly."]
    "Then carry yourself quietly." #speaker:player #whisper #tone:dry, straining
    "...Ha." #speaker:ezra #whisper #tone:pained, amused
* [Say nothing. Keep moving.]
- // When the soldiers turn down the family's street, the player picks a diversion in the world.
-> DONE

=== m2_divert_tamar ===
"Tamar. I need you to cry. Loud. Right in the street." #speaker:player #whisper #tone:urgent, kind
"Why?" #speaker:tamar #tone:confused, small
* ["Because it'll help Abba. Can you do that?"]
    "Because it'll help Abba. Can you do that?" #speaker:player #whisper #tone:gentle, rushed
* ["It's a game. Whoever cries loudest wins."]
    "It's a game. Whoever cries loudest wins." #speaker:player #whisper #tone:playful, rushed
    "I always win crying." #speaker:tamar #tone:proud, small
- // Tamar runs into the street, wailing.
"Imma! I lost my doll! Someone took my doll!" #speaker:tamar #tone:loud wailing, a little overacted
"Get that child out of the road!" #speaker:kallias #tone:irritated, distracted
-> DONE

=== m2_divert_fish ===
"You've been riding since dawn, sir. Take some fish for your men, fresh from the springs." #speaker:player #tone:friendly, nervous
// The soldiers gather around the basket.
"Now that's a fish. Who's paying for it?" #speaker:kallias #tone:amused, greedy
* ["Nobody. A gift."]
    "Nobody. A gift." #speaker:player #tone:forced smile
* ["The tetrarch, if he likes. Otherwise, nobody."]
    "The tetrarch, if he likes. Otherwise, nobody." #speaker:player #tone:joking, nervous
    "Ha! Cheeky. I like him." #speaker:kallias #tone:laughing
- -> DONE

=== m2_divert_scuffle ===
// Two streets over, the player knocks over a cart of pots.
"Thief! Thief, there!" #speaker:zakkai #tone:outraged, yelling
"That way! Move!" #speaker:kallias #tone:shouting, running
-> DONE

=== m2_shed_fight ===
// If a soldier comes too close to the hiding place. If the player loses, -> m2_fail.
"What's behind there?" #speaker:soldier #tone:suspicious, stepping closer
// A close fight, or a quick knockout before he calls the others.
-> DONE

=== m2_fail ===
// The soldiers find Ezra and the tablet.
"Here! He's here!" #speaker:soldier #tone:triumphant, shouting
"Please, we pulled him out of the lake, we didn't know!" #speaker:hanan #tone:begging, terrified
// The soldiers beat Hanan in the street. Ezra is dragged away.
~ ezra_alive = false
~ trust_eleazar -= 1
"You should have listened to me." #speaker:eleazar #tone:shaking with anger, close to tears
// Mission 2 ends. Mission 3 starts when the player goes to the harbor.
-> END

=== m2_morning ===
// The next morning. The player unloads the boat. A soldier from yesterday wanders over, friendly.
"Hard work, fishing. My father fished, back in Scythopolis." #speaker:soldier #tone:easy, chatty
"That search yesterday. Waste of a day. The thief's probably in the lake by now." #speaker:soldier #tone:casual, watching
-> m2_morning_talk

= m2_morning_talk
* ["Scythopolis? You're not from here, then."]
    "Scythopolis? You're not from here, then." #speaker:player #tone:polite
    "Syrian, on my father's side. The pay's the same wherever they send you." #speaker:soldier #tone:easy, shrugging
    -> m2_morning_talk
* ["What did he steal, anyway?"]
    "What did he steal, anyway?" #speaker:player #tone:offhand
    "Some tablet of the collector's. The way Dositheos carries on, you'd think it was gold." #speaker:soldier #tone:amused, watching him
    ~ add_clue("m2_tablet", "The soldier: Dositheos is hunting for a tablet of the collector's. \"You'd think it was gold.\"")
    -> m2_morning_talk
+ [Keep unloading.]
    -> m2_morning_ask

= m2_morning_ask
"Seen anyone new in town? Strangers? Anyone limping?" #speaker:soldier #tone:light, too light
* ["Nobody. Just pilgrims passing through for Passover."]
    "Nobody. Just pilgrims passing through for Passover." #speaker:player #tone:steady, careful
    { salome_story == "asleep":
        ~ dositheos_suspicion += 1
    }
    "Pilgrims. Right." #speaker:soldier #tone:mild, filing it away
* ["Some men were talking about a stranger near Bethsaida."]
    "Some men were talking about a stranger near Bethsaida." #speaker:player #tone:helpful, casual
    "Bethsaida? Is that so." #speaker:soldier #tone:interested
    // A false lead. It buys time, but Dositheos will learn it was nothing.
    ~ dositheos_suspicion += 1
* [Shrug and keep working.]
    "...Not much of a talker, are you." #speaker:soldier #tone:mild
* ["My brother brought a stranger home. He's hidden at our house."]
    "My brother brought a stranger home. He's hidden at our house." #speaker:player #tone:quiet, ashamed
    ~ ezra_alive = false
    ~ trust_eleazar -= 2
    "... You did the right thing." #speaker:soldier #tone:surprised, pleased
    // The soldiers take Ezra and the tablet. Eleazar learns who told.
- "Good fishing to you." #speaker:soldier #tone:friendly, a little too friendly
// Mission 2 ends. Mission 3 starts when the player goes to the harbor.
-> END
