// ANYTIME SIDE QUEST: HOG WILD (the boar)
// Starts in the fields outside Capernaum, where two neighbors are shouting at each other.
VAR hw_sold_to_garrison = false

=== hw_feud ===
// A torn-up field. Yehiel the farmer and Gera the goatherd, nose to nose.
"Look at it! My barley, rooted up from end to end! Your goats did this!" #speaker:yehiel #tone:furious, shouting
"My goats were penned all night! You want to blame someone, blame your own drunk sons!" #speaker:gera #tone:outraged
// They turn on the player.
"You! You're Hanan's boy. You tell him. Goats did this, didn't they?" #speaker:yehiel #tone:demanding
* ["I'll watch the field tonight and see what comes."]
    "I'll watch the field tonight and see what comes." #speaker:player #tone:calm, reasonable
    "Watch all you like. You'll see goats." #speaker:yehiel #tone:grumbling
* ["Goats don't dig that deep."]
    "Goats don't dig that deep." #speaker:player #tone:looking at the ground
    "Ha! You hear that?" #speaker:gera #tone:triumphant
    "What would a fisherman know about goats?" #speaker:yehiel #tone:sulky
* ["Are your sons drunk?"]
    "Are your sons drunk?" #speaker:player #tone:innocent
    "...Only on feast days." #speaker:yehiel #tone:offended, caught
    "It's always a feast day at your house!" #speaker:gera #tone:crowing
* [Crouch and look at the tracks.]
    // Split hooves pressed deep in the soft earth, far bigger than a goat's.
    ~ add_clue("hw_tracks", "Tracks in the barley: split hooves, much bigger and deeper than a goat's.")
    "Well? What is it? Goats?" #speaker:yehiel #tone:impatient
- -> DONE

=== hw_night ===
// Night in the field. Something big crashes through the barley.
"That's no goat." #speaker:player #whisper #tone:tense, staring into the dark
// A wild boar, huge and scarred, crosses the moonlight and vanishes toward the reeds.
~ add_clue("hw_boar", "At night a huge, scarred wild boar crossed the barley and went toward the reeds.")
-> DONE

=== hw_child ===
// The next morning. A crowd at Yehiel's house. His small son, Ozni, lies on a mat with a bandaged leg.
"It came out of the reeds when he was fetching water. It just came at him." #speaker:naamah #tone:shaking, crying
-> hw_child_talk

= hw_child_talk
* ["A boar. It was a boar. I saw it last night."]
    "A boar. It was a boar. I saw it last night." #speaker:player #tone:grim
    "...Then I owe my neighbor an apology. And that animal owes me a son's leg." #speaker:yehiel #tone:ashamed, then hard
    -> hw_child_talk
* ["Is he badly hurt?"]
    "Is he badly hurt?" #speaker:player #tone:quiet
    "The tusk went in deep. The healer says he'll walk. She says." #speaker:naamah #tone:wanting to believe it
    -> hw_child_talk
* [Kneel by the boy.]
    "Was it as big as a donkey? Benaiah says it was as big as a donkey." #speaker:ozni #tone:small, feverish, excited
    "Bigger." #speaker:player #tone:gentle, smiling
    "I knew it." #speaker:ozni #tone:satisfied, drowsy
    -> hw_child_talk
+ ["I'll find it."]
    "I'll find it." #speaker:player #tone:low, decided
    "Take my sons. Sober ones." #speaker:yehiel #tone:gruff, almost a joke
    -> DONE

=== hw_hunt ===
// The hunt takes several nights. The tracks lead into the reeds by the inlet.
{shuffle:
- "Fresh tracks. It was here an hour ago." #speaker:player #whisper #tone:focused
- "The reeds are moving. Steady. Steady." #speaker:player #whisper #tone:tense
- "Gone again. It knows I'm here." #speaker:player #tone:frustrated, tired
}
-> DONE

=== hw_kill ===
// The last night, deep in the reeds. The boar charges. The fight is short and terrifying.
"Come on! Come on, then!" #speaker:player #tone:yelling, terrified
// It's over. The boar lies in the mud.
"...It's done. It's done." #speaker:player #tone:shaking, breathless
-> DONE

=== hw_after ===
// Dawn. Yehiel, Gera and half the village come to see the carcass.
"Look at the size of it. Look at those tusks." #speaker:gera #tone:awed
"What do we do with it? We can't eat it. Nobody here will touch it." #speaker:yehiel #tone:disgusted
// A soldier from the garrison has wandered over to look.
"The men at the post would pay well for that. Two denarii, maybe three." #speaker:bassus #tone:interested, offhand
* ["Three denarii and it's yours."]
    "Three denarii and it's yours." #speaker:player #tone:businesslike
    ~ hw_sold_to_garrison = true
    "Done. I'll send men with a pole." #speaker:bassus #tone:pleased
    -> hw_sold
* ["Four. Look at the size of it."]
    "Four. Look at the size of it." #speaker:player #tone:bargaining
    "...Four. You fish like a fisherman and haggle like a Greek." #speaker:bassus #tone:amused
    ~ hw_sold_to_garrison = true
    -> hw_sold
* ["Help me drag it off and burn it."]
    "Help me drag it off and burn it." #speaker:player #tone:tired, firm
    "Burn three denarii? Your choice." #speaker:bassus #tone:shrugging
    "Good lad. Bless you." #speaker:yehiel #tone:grateful
* ["Ask him. It was his field."]
    "Ask him. It was his field." #speaker:player #tone:nodding at the farmer
    "Me? ...Burn it. I don't want a coin that smells of pig." #speaker:yehiel #tone:surprised, then firm
    "Your loss." #speaker:bassus #tone:shrugging
- -> hw_tusk

= hw_sold
// Some of the villagers turn away, muttering.
"Selling pig to the Gentiles. Hanan's boy." #speaker:townsfolk #tone:disapproving, low
-> hw_tusk

= hw_tusk
* [Cut a tusk free for the boy.]
    "He'll sleep with that under his pillow till he's an old man." #speaker:naamah #tone:laughing through tears
* [Leave it.]
- // Yehiel and Gera stand side by side, looking at the torn barley.
"...I'm sorry I blamed your goats." #speaker:yehiel #tone:gruff, not looking at him
"Say it again. Louder. So the goats can hear." #speaker:gera #tone:dry, delighted
-> DONE
