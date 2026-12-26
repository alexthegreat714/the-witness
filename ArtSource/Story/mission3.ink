// MISSION 3: TO THE LAST PENNY
// Starts when the player goes to the harbor.
// Uses player_name, trust_hanan, trust_eleazar, trust_miriam and ezra_alive from Missions 1 and 2.
VAR m3_stance = ""
VAR eleazar_marked = false
VAR joined_eleazar = false
VAR saved_from_boat = ""
VAR m3_knew_paper = false

=== m3_harbor ===
// The harbor. Avtalion's steward stands by the family's boat with the debt record and two soldiers. Hanan and Eleazar are already there.
{ezra_alive:
    "Ah. The other son. Good, the whole family." #speaker:pedaiah #tone:smooth, pleased with himself
- else:
    "Ah. The other son. Your father's had a hard week, hasn't he?" #speaker:pedaiah #tone:smooth, mock sympathy
}
"Hanan owes my master thirty-two denarii. It's all written here." #speaker:pedaiah #tone:formal, reading aloud
"Thirty-two? It was twenty! I borrowed twenty!" #speaker:hanan #tone:shocked, rising anger
"The record says thirty-two. The record doesn't forget, Hanan." #speaker:pedaiah #tone:calm, cold
{ezra_alive:
    "And while we're here. A stranger came out of the lake two nights ago. Boats talk. Anyone in this family know anything about that?" #speaker:pedaiah #tone:light, watching their faces
    "Nobody knows anything about a stranger." #speaker:hanan #tone:stiff, too quick
- else:
    "After yesterday, nobody in this town will lend you a quadrans. So." #speaker:pedaiah #tone:flat, final
}
"The boat is taken against the debt. Today." #speaker:pedaiah #tone:matter-of-fact
-> m3_harbor_talk

= m3_harbor_talk
* ["Show me where it says thirty-two."]
    "Show me where it says thirty-two." #speaker:player #tone:hard
    // The steward holds the record up, close to his face.
    "There. Read it yourself." #speaker:pedaiah #tone:smooth
    "...Oh. Of course. You can't." #speaker:pedaiah #tone:mock regret, smiling
    ~ add_clue("m3_record", "The steward's record says thirty-two denarii. Abba says he borrowed twenty.")
    -> m3_harbor_talk
* ["Whose mark is on it?"]
    "Whose mark is on it?" #speaker:player #tone:suspicious
    "Your father's. Right here. Made with his own hand." #speaker:pedaiah #tone:patient, pleased
    "I made my mark on twenty! On twenty!" #speaker:hanan #tone:desperate
    -> m3_harbor_talk
* ["Abba. Did you sign anything else?"]
    "Abba. Did you sign anything else?" #speaker:player #tone:low, afraid
    ~ m3_knew_paper = true
    "...There was a second bond. Everyone signs it. It's only words. It never comes to that." #speaker:hanan #tone:quiet, not meeting his eyes
    "What words?" #speaker:eleazar #tone:sharp
    // Hanan doesn't answer.
    -> m3_harbor_talk
+ [Face the steward.]
    -> m3_harbor_stand

= m3_harbor_stand
* ["You're taking his boat? How is he supposed to pay you back?"]
    "You're taking his boat? How is he supposed to pay you back?" #speaker:player #tone:angry, desperate
    ~ m3_stance = "argue"
    "That's a question your father should have asked himself before he borrowed." #speaker:pedaiah #tone:bored
* ["Here. It's everything we have."]
    "Here. It's everything we have." #speaker:player #tone:pleading, holding out coins
    ~ m3_stance = "pay"
    // The steward counts it.
    "Six denarii. Against thirty-two." #speaker:pedaiah #tone:dry, almost amused
    "I'll write it down. The boat still goes." #speaker:pedaiah #tone:indifferent
* ["Give us until the end of the season. You'll have every coin."]
    "Give us until the end of the season. You'll have every coin." #speaker:player #tone:earnest, pleading
    ~ m3_stance = "plead"
    "My master has heard that from your father for two seasons. He's tired of hearing it." #speaker:pedaiah #tone:weary, final
* ["Get your hands off our boat!"]
    "Get your hands off our boat!" #speaker:player #tone:shouting, furious
    ~ m3_stance = "resist"
    // The soldiers beat the player down. He's now wanted in Capernaum.
    "Hold him!" #speaker:soldier #tone:barking
    "Stop, stop! He's a boy, he's just a boy!" #speaker:hanan #tone:begging, frantic
- -> m3_knife

=== m3_knife ===
// Eleazar's hand goes to the knife in his belt.
* ["Eleazar, no! Let it go!"]
    "Eleazar, no! Let it go!" #speaker:player #tone:sharp, grabbing his arm
    ~ trust_hanan += 1
    "Let go of me! Let go!" #speaker:eleazar #tone:furious, struggling
    "... Fine." #speaker:eleazar #tone:shaking, humiliated
* ["Not here. Not with soldiers watching."]
    "Not here. Not with soldiers watching." #speaker:player #whisper #tone:low, urgent
    "...Then when?" #speaker:eleazar #whisper #tone:bitter, letting go of the knife
* [Say nothing.]
    // The player does nothing. Eleazar draws and cuts one of the soldiers across the arm before Hanan pulls him back.
    ~ eleazar_marked = true
    "My arm! He cut me!" #speaker:soldier #tone:shocked, in pain
    "Get him! Get him!" #speaker:soldier #tone:yelling, furious
* ["Do it."]
    "Do it." #speaker:player #tone:cold, quiet
    ~ joined_eleazar = true
    ~ eleazar_marked = true
    ~ trust_eleazar += 1
    // The brothers fight the soldiers. The player is now wanted alongside Eleazar.
    "Run! Run!" #speaker:eleazar #tone:yelling, wild
- -> m3_chase

=== m3_chase ===
// The steward's men tow the family's boat out across the water. The player takes a borrowed skiff and goes after it.
"My son! Don't lose your life for a boat!" #speaker:hanan #tone:anguished, shouting from the shore
// The player catches up. There's only time to save one thing.
-> DONE

=== m3_saved_nets ===
// The player hauls Hanan's nets into the skiff.
~ saved_from_boat = "nets"
"Your grandfather's nets! You got them!" #speaker:hanan #tone:choked, relieved
-> m3_tamar

=== m3_saved_savings ===
// The player prises up the stern board and grabs the family's hidden savings.
~ saved_from_boat = "savings"
"The money! It was still there?" #speaker:miriam #tone:disbelieving, hoping
"It's all here, Imma." #speaker:player #tone:breathless
-> m3_tamar

=== m3_tamar ===
// Back on the shore. The steward unrolls one more sheet.
"The boat covers part of it. The rest..." #speaker:pedaiah #tone:unhurried
// He looks at Tamar.
"The girl comes into my master's house. She serves until the debt is paid." #speaker:pedaiah #tone:businesslike
"No. No, not her. Take me. Take me instead!" #speaker:miriam #tone:screaming, holding Tamar
"It's the law, woman. Your husband signed it." #speaker:pedaiah #tone:impatient
// Hanan can't look at his wife.
* ["Take me instead. I'm stronger. I'll work harder."]
    "Take me instead. I'm stronger. I'll work harder." #speaker:player #tone:desperate, stepping forward
    "You? My master has men to carry things. He needs a girl for the kitchen." #speaker:pedaiah #tone:dismissive
* ["She's nine years old!"]
    "She's nine years old!" #speaker:player #tone:shouting, breaking
    "Then she'll learn young." #speaker:pedaiah #tone:flat
* [Say nothing. Go to Tamar.]
- // Tamar pulls free and runs to the player.
"You'll come for me? You promise?" #speaker:tamar #tone:scared, trying to be brave
* ["I'll come for you, Tamar. I promise."]
    "I'll come for you, Tamar. I promise." #speaker:player #tone:steady, holding back tears
* ["Be brave. I'll bring you home. I swear it."]
    "Be brave. I'll bring you home. I swear it." #speaker:player #tone:fierce, holding back tears
* [Hold her tight. Say nothing.]
    "...Say it. Say you'll come." #speaker:tamar #tone:small, muffled
    "I'll come. I promise." #speaker:player #whisper #tone:barely a whisper
- // The soldiers lead her away.
-> m3_meal

=== m3_meal ===
// That night. The family eats in silence. Miriam sets out a bowl for Tamar, then stops, and puts it back.
"We'll work it off. Every catch, every day, until she's home." #speaker:hanan #tone:hollow, trying to sound strong
"On what? We don't have a boat!" #speaker:eleazar #tone:bitter, loud
"Eleazar." #speaker:miriam #tone:tired, warning
"He wrote thirty-two where it was twenty. Next year he'll write forty. You can't work off a lie, Abba." #speaker:eleazar #tone:angry, close to breaking
"All I want is this family at one table. All of us. That's all I want." #speaker:miriam #tone:quiet, broken
-> m3_meal_talk

= m3_meal_talk
* {m3_knew_paper} ["Imma, did you know about the second bond?"]
    "Imma, did you know about the second bond?" #speaker:player #tone:quiet
    "...No." #speaker:miriam #tone:very still, looking at Hanan
    "Every man signs it. Every man. I thought..." #speaker:hanan #tone:broken, trailing off
    -> m3_meal_talk
* ["How long until we can buy her back?"]
    "How long until we can buy her back?" #speaker:player #tone:low
    "A year. If the fish come. If the booth is fair." #speaker:hanan #tone:hollow
    "So never." #speaker:eleazar #tone:flat
    -> m3_meal_talk
* [Put Tamar's bowl back on the table.]
    // Miriam looks at the bowl for a long time. She leaves it there.
    -> m3_meal_talk
+ [Look at Abba.]
    -> m3_meal_answer

= m3_meal_answer
"{player_name}?" #speaker:hanan #tone:searching, small
* ["We work it off, like Abba says. We do this the right way."]
    "We work it off, like Abba says. We do this the right way." #speaker:player #tone:firm, gentle
    ~ trust_hanan += 1
    "Thank you, son." #speaker:hanan #tone:grateful, worn out
* ["We keep this family together. Whatever it takes."]
    "We keep this family together. Whatever it takes." #speaker:player #tone:quiet, determined
    ~ trust_miriam += 1
    // Miriam takes his hand.
    "Whatever it takes." #speaker:miriam #tone:soft, tearful
* ["Eleazar's right. Avtalion won't give her back. We take her back."]
    "Eleazar's right. Avtalion won't give her back. We take her back." #speaker:player #tone:hard, angry
    ~ trust_eleazar += 1
    "Now you're talking." #speaker:eleazar #tone:fierce, relieved
    "Not in my house. Not that talk." #speaker:hanan #tone:shaken, angry
* ["I made her a promise. That's all I know."]
    "I made her a promise. That's all I know." #speaker:player #tone:quiet, steady
    // Nobody answers. Hanan nods.
- "Eat. Tomorrow we start." #speaker:hanan #tone:heavy, final
// Mission 3 ends. The world opens. New objective: Bring Tamar home.
-> END
