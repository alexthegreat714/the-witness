// ACT 2 MAIN MISSION (opening): BEHIND CLOSED DOORS
// Starts at the back gate of Avtalion's house, where Shelamzion lets the player in for a visit with Tamar.
// Uses player_name, salome_story and dt_choice.
VAR bcd_heard_price = false

=== bcd_gate ===
// The back gate. Shelamzion, a lean woman in her fifties with keys at her belt, looks him over.
{ dt_choice == "warn":
    "The master says your door is open. Go on. Not long." #speaker:shelamzion #tone:flat, stepping aside
- else:
    "Water first. The big jars, all four. Then you can see her." #speaker:shelamzion #tone:brisk, unmoved
    // The player fills the jars from the cistern.
    "Good. Not long." #speaker:shelamzion #tone:a shade softer
}
-> bcd_tamar

=== bcd_tamar ===
// The kitchen yard. Tamar, ten now, is scrubbing pots. She drops the brush and runs to him.
"{player_name}! You came! Shelamzion said you might!" #speaker:tamar #tone:overjoyed
-> bcd_tamar_talk

= bcd_tamar_talk
* ["Are they feeding you?"]
    "Are they feeding you?" #speaker:player #tone:teasing, worried underneath
    "Lentils. Every day lentils. I dream about fish. Big ones, from the springs." #speaker:tamar #tone:dramatic
    -> bcd_tamar_talk
* ["Is anyone unkind to you?"]
    "Is anyone unkind to you?" #speaker:player #tone:quiet
    "Shelamzion shouts. But she doesn't hit. She gave me her old shawl when it got cold." #speaker:tamar #tone:matter-of-fact
    -> bcd_tamar_talk
* ["Abba got hurt at the synagogue."]
    "Abba got hurt at the synagogue." #speaker:player #tone:careful
    "Hurt? Is he... is he going to..." #speaker:tamar #tone:frightened, small
    "He's going to be all right. He broke his leg, that's all. He'll be grumpy for a while." #speaker:player #tone:gentle, quick
    "He's always grumpy." #speaker:tamar #tone:relieved, wiping her nose
    -> bcd_tamar_talk
* ["You're taller."]
    "You're taller." #speaker:player #tone:soft
    "I'm a whole finger taller than the cook's girl now. She's angry about it." #speaker:tamar #tone:proud
    -> bcd_tamar_talk
+ ["I have to go soon."]
    "I have to go soon." #speaker:player #tone:reluctant
    "Already? ...Then bring a fish next time. A big one." #speaker:tamar #tone:brave, disappointed
    -> bcd_overhear

=== bcd_overhear ===
// On his way out, the player passes under an open window off the courtyard. Avtalion's voice, and another man's.
"Ten years of service left in her, and healthy. Forty denarii." #speaker:avtalion #tone:smooth, businesslike
"Thirty-five. My cook is old, and I need a girl who can be trained, not a girl who's already learned your kitchen's bad habits." #speaker:theron #tone:cultured, bored
"Thirty-five. She comes to you at summer's end." #speaker:avtalion #tone:satisfied
~ bcd_heard_price = true
~ add_clue("bcd_sale", "Overheard at Avtalion's house: he's selling Tamar's debt to a buyer from Tiberias for thirty-five denarii. She goes at summer's end.")
* [Stay still under the window.]
    "And the brother? The fisherman's boy?" #speaker:theron #tone:idle
    "Will hear about it when it's done." #speaker:avtalion #tone:cold
* [Move toward the door.]
    // A hand closes on his arm. Shelamzion.
* [Turn and look for Tamar.]
    // Across the yard, Tamar is scrubbing pots again, singing to herself. She didn't hear.
- -> bcd_shelamzion

=== bcd_shelamzion ===
// Shelamzion steers him out through the back gate.
"Not here. Not like this. If he knows you heard, it happens sooner, not later." #speaker:shelamzion #tone:low, urgent
-> bcd_shelamzion_talk

= bcd_shelamzion_talk
* ["Can you stop it?"]
    "Can you stop it?" #speaker:player #tone:desperate
    "I'm a servant. I stop nothing. I was sold the same way, once. I'm still here." #speaker:shelamzion #tone:flat, not looking at him
    -> bcd_shelamzion_talk
* ["Who is he? The buyer?"]
    "Who is he? The buyer?" #speaker:player #tone:hard
    "A Greek with a big house in Tiberias and an old cook. That's all I know, and all I want to." #speaker:shelamzion #tone:tired
    -> bcd_shelamzion_talk
* ["Does Tamar know?"]
    "Does Tamar know?" #speaker:player #tone:quiet
    "No. And she won't hear it from me. Let her sing while she can." #speaker:shelamzion #tone:soft, for the first time
    -> bcd_shelamzion_talk
+ ["Then I'll stop it."]
    "Then I'll stop it." #speaker:player #tone:low, decided
    "...Then be quick. Summer's short." #speaker:shelamzion #tone:quiet, closing the gate
    -> bcd_dawn
+ [Walk away.]
    -> bcd_dawn

=== bcd_dawn ===
// The next dawn. Shouting in the street. Soldiers drag a man out of his house in his nightshirt: Abiud the rope-maker.
"Abiud! What's he done? He makes rope!" #speaker:townsman #tone:outraged
"He was on the ridge road the day of the convoy. That's what he's done." #speaker:soldier #tone:flat
"Who told them? Who told them his name?" #speaker:hodiah #tone:screaming
// Heads turn. Several of them turn toward the player.
{
- salome_story == "rude" || salome_story == "asleep":
    "Ask the fisherman's boy. He's always talking to strangers at the harbor." #speaker:salome #tone:sharp, loud
- else:
    "The fisherman's boy was drinking with a stranger at the harbor last week. I saw it." #speaker:townsman #tone:low, ugly
}
* ["I didn't tell anyone anything!"]
    "I didn't tell anyone anything!" #speaker:player #tone:shouting, stung
    "Then who did?" #speaker:hodiah #tone:sobbing
* ["Who says I did?"]
    "Who says I did?" #speaker:player #tone:cold
    // Nobody answers. Nobody looks away, either.
* [Say nothing. Help Abiud's wife up off the ground.]
    // She lets him help her up. Then she pulls her arm away.
* [Walk away.]
- -> bcd_door

=== bcd_door ===
// That afternoon. Avtalion's back gate. Shelamzion opens it a hand's width.
"No visits. Not until people stop saying your name with that look in their eyes." #speaker:shelamzion #tone:flat, final
* ["Please. Just a moment with her."]
    "Please. Just a moment with her." #speaker:player #tone:pleading
    "If the master hears your name in the street, he'll hear it in his house next. For her sake. No." #speaker:shelamzion #tone:hard, not unkind
* ["I didn't do it. I didn't tell anyone."]
    "I didn't do it. I didn't tell anyone." #speaker:player #tone:tired, honest
    "Then prove it. Somewhere else." #speaker:shelamzion #tone:quiet
* [Leave without a word.]
- // The gate closes. New goals open: get the boat back before summer's end, and clear your name.
-> END
